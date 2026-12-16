// The frame ledger supplies ownership. These arrays contain spatial keys and
// the fractional placement at each outer anchor for the same generation.
constexpr char outer_address_extent[] = "live-spatial-outer-anchors";
constexpr std::size_t outer_address_row_bytes = 4 * sizeof(int) +
    2 * (sizeof(std::uint64_t) + 3 * sizeof(float));

Stmt *cell_exponent(IRBuilder &b, Stmt *extent, int bits) {
  auto *biased = b.create_cast(b.create_shr(extent, b.get_uint32(23)), PrimitiveType::i32);
  auto *scaled = b.create_sub(biased, b.get_int32(127 + bits - 2));
  return b.create_select(b.create_cmp_eq(extent, b.get_uint32(0)), b.get_int32(0),
                         b.create_max(b.get_int32(-126), scaled));
}

Stmt *cell_width(IRBuilder &b, Stmt *exponent) {
  auto *biased = b.create_cast(b.create_add(exponent, b.get_int32(127)), PrimitiveType::u32);
  return b.create_bit_cast(b.create_shl(biased, b.get_uint32(23)), PrimitiveType::f32);
}

Stmt *cell_index(IRBuilder &b, Stmt *position, Stmt *width, Stmt *exponent, int bits) {
  const int bias = 1 << (bits - 1);
  auto *scaled = b.create_div(position, width);
  auto *floor = b.create_floor(scaled);
  auto *lower = b.create_cast(floor, PrimitiveType::i32);
  auto *fraction = b.create_sub(scaled, floor);
  auto *ties_to_even = b.create_logical_and(b.create_cmp_eq(fraction, b.get_float32(0.5f)),
                                           b.create_and(lower, b.get_int32(1)));
  auto *up = b.create_logical_or(b.create_cmp_gt(fraction, b.get_float32(0.5f)), ties_to_even);
  auto *index = b.create_add(lower, b.create_cast(up, PrimitiveType::i32));
  auto *minimum = static_cast<Stmt *>(b.get_int32(-bias));
  if (bits == outer_address_bits) {
    // The most-negative cell at width 2^108 has its centre at -2^128.
    // Use the next finite centre and retain the difference in the residual.
    auto *edge = b.create_cmp_eq(exponent, b.get_int32(108));
    minimum = b.create_add(minimum, b.create_cast(edge, PrimitiveType::i32));
  }
  return b.create_min(b.get_int32(bias - 1), b.create_max(minimum, index));
}

Stmt *pack_cell(IRBuilder &b, Stmt *key, Stmt *index, int axis, int bits) {
  const bool outer = bits == outer_address_bits;
  const auto type = outer ? PrimitiveType::u64 : PrimitiveType::u32;
  const auto word = [&](unsigned value) -> Stmt * {
    if (outer) return b.get_uint64(value);
    return b.get_uint32(value);
  };
  auto *lane = b.create_and(b.create_cast(index, type), word((1U << bits) - 1));
  return b.create_or(key, b.create_shl(lane, word(axis * bits)));
}

struct SpatialRead {
  ArgLoadStmt *records, *keys, *residuals, *extents;
  Stmt *count;
  int extent_index;

  SpatialRead(IRBuilder &b, int index, int particles)
      : records(array(b, index, PrimitiveType::i32, 2)),
        keys(array(b, index + 1, PrimitiveType::u64)),
        residuals(array(b, index + 2, PrimitiveType::f32, 2)),
        extents(array(b, index + 3, PrimitiveType::u32)),
        count(b.create_arg_load({index + 4}, PrimitiveType::i32, false, 0)),
        extent_index(particles) {}

  static void parameters(std::vector<engine::Param> &signature) {
    using engine::Param;
    signature.insert(signature.end(), {Param::array(PrimitiveType::i32, 2),
        Param::array(PrimitiveType::u64), Param::array(PrimitiveType::f32, 2),
        Param::array(PrimitiveType::u32), Param::scalar(PrimitiveType::i32)});
  }

  AxisValues placement(IRBuilder &b, Stmt *record, const AxisValues &fallback) const {
    std::array<AllocaStmt *, 3> components{};
    for (int axis = 0; axis < 3; ++axis) {
      components[axis] = b.create_local_var(PrimitiveType::f32);
      b.create_local_store(components[axis], fallback[axis]);
    }
    auto *row = find_member_frame(b, records, count, record);
    {
      const auto present = b.get_if_guard(b.create_if(b.create_cmp_ge(row, b.get_int32(0))), true);
      const auto mask = (1U << outer_address_bits) - 1;
      const auto sign = 1U << (outer_address_bits - 1);
      auto *key = read(b, keys, {row});
      auto *width = cell_width(b, cell_exponent(b, read(b, extents, {b.get_int32(extent_index)}),
                                               outer_address_bits));
      for (int axis = 0; axis < 3; ++axis) {
        auto *lane = b.create_and(b.create_shr(key, b.get_uint64(axis * outer_address_bits)), b.get_uint64(mask));
        auto *index = b.create_sub(b.create_cast(b.create_xor(lane, b.get_uint64(sign)), PrimitiveType::i32),
                                   b.get_int32(sign));
        auto *centre = b.create_mul(b.create_cast(index, PrimitiveType::f32), width);
        auto *residual = read(b, residuals, cell(b, axis, row));
        auto *value = b.create_select(b.create_cmp_eq(index, b.get_int32(0)), residual,
                                      b.create_add(centre, residual));
        b.create_local_store(components[axis], value);
      }
    }
    return {b.create_local_load(components[0]), b.create_local_load(components[1]),
            b.create_local_load(components[2])};
  }
};

class LiveSpatialAddresses {
 public:
  LiveSpatialAddresses(engine::Runtime &runtime, int particle_count, int frame_capacity)
      : runtime_(runtime), particles_(particle_count), frame_capacity_(frame_capacity), records_(2) {
    native_records_ = allocate(PrimitiveType::i32, {2, 1});
    for (auto &bank : banks_) {
      bank.extents = allocate(PrimitiveType::u32, {particles_ + 1});
      bank.local = allocate(PrimitiveType::u32, {frame_capacity_});
      bank.outer = allocate(PrimitiveType::u64, {1});
      bank.residuals = allocate(PrimitiveType::f32, {3, 1});
    }
    compile();
  }

  static void append_layout(std::vector<StorageExtent> &out, std::size_t particles, std::size_t frames) {
    out.push_back({outer_address_extent, 1, outer_address_row_bytes, 1, outer_address_row_bytes});
    const auto fixed = 2 * sizeof(std::uint32_t) * (particles + 1 + frames);
    out.push_back({"live-spatial-local-keys-and-extents", fixed, 1, 1, fixed});
    const auto control = sizeof(LiveSpatialAddresses) + 9 * (sizeof(Ndarray) + 4 * sizeof(int));
    out.push_back({"live-spatial-array-control", control, 1, 1, control});
  }

  BudgetFailure reserve(PreparedStorage &storage, int needed) {
    if (needed <= capacity_) return {};
    if (const auto failure = storage.check_workspace_overlap(needed * outer_address_row_bytes,
                                                            outer_address_extent);
        failure.exhausted())
      return failure;
    std::vector<int> records;
    resize_host(records, 2 * std::size_t(needed), outer_address_extent);
    auto native_records = allocate(PrimitiveType::i32, {2, needed});
    std::array<std::unique_ptr<Ndarray>, 2> outer, residuals;
    for (std::size_t i = 0; i < banks_.size(); ++i) {
      outer[i] = allocate(PrimitiveType::u64, {needed});
      residuals[i] = allocate(PrimitiveType::f32, {3, needed});
    }
    copy_retained_rows(records_, records, 2);
    copy_retained_array(*native_records_, *native_records);
    copy_retained_array(*banks_[0].outer, *outer[0]);
    copy_retained_array(*banks_[0].residuals, *residuals[0]);
    runtime_.synchronize();
    records_.swap(records);
    native_records_.swap(native_records);
    for (std::size_t i = 0; i < banks_.size(); ++i) {
      banks_[i].outer.swap(outer[i]);
      banks_[i].residuals.swap(residuals[i]);
    }
    capacity_ = needed;
    storage.grow_workspace_extent(outer_address_extent, capacity_);
    return {};
  }

  void clear_records() { count_ = 0; }
  void add_record(int record, int component) {
    if (count_ == capacity_ || (count_ && records_[count_ - 1] >= record))
      throw std::logic_error("outer anchor ledger disagrees with its prepared layout");
    records_[count_] = record;
    records_[capacity_ + count_] = component;
    ++count_;
  }
  int count() const { return count_; }
  std::uint64_t copy_values() const {
    return std::uint64_t(particles_) + 1 + frame_capacity_ + 4 * std::uint64_t(capacity_);
  }
  std::uint64_t search_steps() const {
    std::uint64_t steps = 1;
    for (int rows = count_; rows; rows >>= 1) ++steps;
    return steps;
  }
  std::size_t install_records() {
    if (!count_) return 0;
    const auto bytes = records_.size() * sizeof(int);
    engine::upload(*native_records_, records_.data(), bytes);
    return bytes;
  }
  void copy_records(const LiveSpatialAddresses &source) {
    clear_records();
    for (int row = 0; row < source.count_; ++row)
      add_record(source.records_[row], source.records_[source.capacity_ + row]);
    install_records();
  }

  using BindAccepted = std::function<void(taichi::lang::LaunchContextBuilder &, int)>;
  void build(const BindAccepted &accepted, const Ndarray &frames, int frame_count,
             const Ndarray *candidate = nullptr, const Ndarray *work = nullptr) {
    const auto &bank = banks_[candidate != nullptr];
    auto invocation = encode_.invocation(false);
    auto &ctx = invocation.get();
    accepted(ctx, 0);
    if (candidate) ctx.set_arg_ndarray({1}, *candidate);
    else accepted(ctx, 1);
    ctx.set_arg_ndarray({2}, work ? *work : frames);
    ctx.set_arg_ndarray({3}, frames);
    ctx.set_arg_ndarray({4}, *native_records_);
    ctx.set_arg_ndarray({5}, *bank.extents);
    ctx.set_arg_ndarray({6}, *bank.outer);
    ctx.set_arg_ndarray({7}, *bank.residuals);
    ctx.set_arg_ndarray({8}, *bank.local);
    engine::argument_int(ctx, 9, count_);
    engine::argument_int(ctx, 10, frame_count);
    engine::argument_int(ctx, 11, candidate != nullptr);
    encode_.launch(ctx);
  }
  void bind(taichi::lang::LaunchContextBuilder &ctx, int index, bool candidate) const {
    const auto &bank = banks_[candidate];
    ctx.set_arg_ndarray({index}, *native_records_);
    ctx.set_arg_ndarray({index + 1}, *bank.outer);
    ctx.set_arg_ndarray({index + 2}, *bank.residuals);
    ctx.set_arg_ndarray({index + 3}, *bank.extents);
    engine::argument_int(ctx, index + 4, count_);
  }
  void publish() {
    copy_retained_array(*banks_[1].extents, *banks_[0].extents);
    copy_retained_array(*banks_[1].local, *banks_[0].local);
    copy_retained_array(*banks_[1].outer, *banks_[0].outer);
    copy_retained_array(*banks_[1].residuals, *banks_[0].residuals);
  }
  SpatialAddresses inspect(const std::vector<int> &frames, std::size_t frame_count) const {
    SpatialAddresses out;
    const auto &bank = banks_[0];
    out.host_bytes = records_.capacity() * sizeof(int);
    out.backend_bytes = capacity_ * (outer_address_row_bytes - 2 * sizeof(int)) +
                        2 * sizeof(std::uint32_t) * (particles_ + 1 + frame_capacity_);
    if (!count_) return out;
    std::vector<std::uint64_t> keys(count_);
    std::vector<float> residuals(3 * std::size_t(capacity_));
    std::vector<std::uint32_t> extents(std::size_t(particles_) + 1), local_keys(frame_count);
    engine::readback(*bank.outer, keys.data(), keys.size() * sizeof(keys[0]));
    engine::readback(*bank.residuals, residuals.data(), residuals.size() * sizeof(float));
    engine::readback(*bank.extents, extents.data(), extents.size() * sizeof(extents[0]));
    if (frame_count)
      engine::readback(*bank.local, local_keys.data(), local_keys.size() * sizeof(local_keys[0]));
    out.readback_bytes = keys.size() * sizeof(keys[0]) + residuals.size() * sizeof(float) +
                         (extents.size() + local_keys.size()) * sizeof(std::uint32_t);
    out.outer_cell_exponent = spatial_cell_exponent(extents.back(), outer_address_bits);
    out.outer.reserve(count_);
    for (int row = 0; row < count_; ++row)
      out.outer.push_back({records_[row], keys[row],
          {residuals[row], residuals[capacity_ + row], residuals[2 * capacity_ + row]}});
    out.local.reserve(frame_count);
    for (std::size_t row = 0; row < frame_count; ++row) {
      if (frames[FrameDepth * std::size_t(frame_capacity_) + row] == 1 &&
          frames[FramePinned * std::size_t(frame_capacity_) + row])
        continue;
      const auto owner = frames[FrameParent * std::size_t(frame_capacity_) + row];
      out.local.push_back({owner, frames[row], local_keys[row],
                           spatial_cell_exponent(extents[owner], local_address_bits)});
    }
    return out;
  }

 private:
  struct Bank {
    std::unique_ptr<Ndarray> extents, local, outer, residuals;
  };
  engine::Runtime &runtime_;
  const int particles_, frame_capacity_;
  int capacity_{1}, count_{};
  std::vector<int> records_;
  std::unique_ptr<Ndarray> native_records_;
  std::array<Bank, 2> banks_;
  engine::CompiledKernel encode_;

  std::unique_ptr<Ndarray> allocate(DataType type, std::vector<int> shape) {
    return std::make_unique<Ndarray>(&runtime_.program(), type, shape);
  }

  void compile() {
    using engine::Param;
    IRBuilder b;
    const auto f = PrimitiveType::f32, i = PrimitiveType::i32, u = PrimitiveType::u32;
    auto *accepted = array(b, 0, f, 2), *candidate = array(b, 1, f, 2);
    auto *work = array(b, 2, i, 2), *frames = array(b, 3, i, 2);
    auto *records = array(b, 4, i, 2), *extents = array(b, 5, u);
    auto *keys = array(b, 6, PrimitiveType::u64), *residuals = array(b, 7, f, 2);
    auto *locals = array(b, 8, u);
    auto *outer_count = b.create_arg_load({9}, i, false, 0);
    auto *frame_count = b.create_arg_load({10}, i, false, 0);
    auto *staged = b.create_arg_load({11}, i, false, 0);
    const int threads = runtime_.cpu_threads();
    {
      auto *loop = b.create_range_for(b.get_int32(0), b.get_int32(particles_ + 1), false, threads);
      const auto clear = b.get_loop_guard(loop);
      write(b, extents, {b.get_loop_index(loop)}, b.get_uint32(0));
    }
    const auto coordinate = [&](Stmt *record, Stmt *component) {
      auto *value = b.create_local_var(f);
      b.create_local_store(value, read(b, accepted, {component, record}));
      {
        const auto use_staged = b.get_if_guard(b.create_if(staged), true);
        auto *state = read(b, work, cell(b, 0, record));
        const auto evaluated = b.get_if_guard(b.create_if(b.create_cmp_gt(state, b.get_int32(0))), true);
        b.create_local_store(value, read(b, candidate, {component, record}));
      }
      return b.create_local_load(value);
    };
    for (bool pack : {false, true}) {
      for (bool outer : {true, false}) {
        auto *loop = b.create_range_for(b.get_int32(0), outer ? outer_count : frame_count, false, threads);
        const auto rows = b.get_loop_guard(loop);
        auto *row = b.get_loop_index(loop);
        if (!outer) {
          auto *depth = read(b, frames, cell(b, FrameDepth, row));
          auto *pinned = read(b, frames, cell(b, FramePinned, row));
          const auto anchored = b.get_if_guard(b.create_if(b.create_logical_and(
              b.create_cmp_eq(depth, b.get_int32(1)), pinned)), true);
          if (pack) write(b, locals, {row}, b.get_uint32(0));
          b.create_continue();
        }
        auto *record = read(b, outer ? records : frames, cell(b, 0, row));
        Stmt *first = outer ? read(b, records, cell(b, 1, row)) : b.get_int32(kLocalX);
        Stmt *owner = outer ? b.get_int32(particles_) : read(b, frames, cell(b, FrameParent, row));
        if (!pack) {
          Stmt *extent = b.get_uint32(0);
          for (int axis = 0; axis < 3; ++axis) {
            auto *v = coordinate(record, b.create_add(first, b.get_int32(axis)));
            extent = b.create_max(extent, b.create_bit_cast(b.create_abs(v), u));
          }
          b.create_atomic_max(b.create_external_ptr(extents, {owner}), extent);
          continue;
        }
        const int bits = outer ? outer_address_bits : local_address_bits;
        auto *exponent = cell_exponent(b, read(b, extents, {owner}), bits);
        auto *width = cell_width(b, exponent);
        Stmt *key = outer ? static_cast<Stmt *>(b.get_uint64(0)) : b.get_uint32(0);
        for (int axis = 0; axis < 3; ++axis) {
          auto *v = coordinate(record, b.create_add(first, b.get_int32(axis)));
          auto *index = cell_index(b, v, width, exponent, bits);
          key = pack_cell(b, key, index, axis, bits);
          if (outer) {
            auto *centre = b.create_mul(b.create_cast(index, f), width);
            auto *residue = b.create_select(b.create_cmp_eq(index, b.get_int32(0)), v, b.create_sub(v, centre));
            write(b, residuals, cell(b, axis, row), residue);
          }
        }
        write(b, outer ? keys : locals, {row}, key);
      }
    }
    encode_ = engine::CompiledKernel(runtime_, "live_spatial_addresses", b.extract_ir(),
        {Param::array(f, 2), Param::array(f, 2), Param::array(i, 2), Param::array(i, 2),
         Param::array(i, 2), Param::array(u), Param::array(PrimitiveType::u64), Param::array(f, 2),
         Param::array(u), Param::scalar(i), Param::scalar(i), Param::scalar(i)}, engine::MathMode::Strict);
  }
};
