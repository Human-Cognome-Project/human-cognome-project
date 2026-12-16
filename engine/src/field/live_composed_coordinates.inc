// Native object connectors. World projections serve observation; source
// differences consume the connector coordinates in their owning frames.
class ComposedCoordinates {
 public:
  using ReadPosition = std::function<LocalPoint(Stmt *)>;

  ComposedCoordinates(IRBuilder &builder, ArgLoadStmt *links, Stmt *count,
                      ReadPosition position, const SpatialRead *spatial = nullptr)
      : b_(builder), links_(links), count_(count), position_(std::move(position)),
        spatial_(spatial) {}

  Stmt *frame(Stmt *body) const {
    return find_member_frame(b_, links_, count_, body);
  }

  Stmt *parent(Stmt *frame) const {
    return read(b_, links_, cell(b_, FrameParent, frame));
  }

  Stmt *depth(Stmt *frame) const {
    auto *value = variable(b_.get_int32(0), PrimitiveType::i32);
    {
      auto framed = b_.get_if_guard(b_.create_if(b_.create_cmp_ge(frame, b_.get_int32(0))), true);
      b_.create_local_store(value, read(b_, links_, cell(b_, FrameDepth, frame)));
    }
    return b_.create_local_load(value);
  }

  // Compare two paths up to their first common connector. Subtract connectors
  // at the same depth before adding their difference to the finer terms.
  AxisValues delta(Stmt *to, Stmt *from, Stmt *inverse_unit = nullptr) const {
    std::array<AllocaStmt *, 3> sum{};
    for (auto &axis : sum) axis=variable(b_.get_float32(0),PrimitiveType::f32);
    {
      auto different=b_.get_if_guard(b_.create_if(b_.create_cmp_ne(to,from)),true);
      const std::array<Stmt *, 2> endpoints{to, from};
      std::array<AllocaStmt *, 2> current{}, depths{}, links{};
      for (int leg = 0; leg < 2; ++leg) {
        current[leg] = variable(endpoints[leg], PrimitiveType::i32);
        auto *initial_link=frame(endpoints[leg]);
        links[leg]=variable(initial_link,PrimitiveType::i32);
        depths[leg]=variable(depth(initial_link),PrimitiveType::i32);
      }
      {
        auto walk = b_.get_loop_guard(b_.create_while_true());
        auto *left = b_.create_local_load(current[0]);
        auto *right = b_.create_local_load(current[1]);
        {
          auto shared = b_.get_if_guard(b_.create_if(b_.create_cmp_eq(left, right)), true);
          b_.create_break();
        }
        const std::array<Stmt *, 2> records{left, right};
        const std::array<Stmt *, 2> height{b_.create_local_load(depths[0]),
                                            b_.create_local_load(depths[1])};
        std::array<std::array<AllocaStmt *, 3>, 2> term{};
        for (auto &leg : term)
          for (auto &axis : leg) axis = variable(b_.get_float32(0), PrimitiveType::f32);
        for (int leg = 0; leg < 2; ++leg) {
          auto higher = b_.get_if_guard(b_.create_if(
              b_.create_cmp_ge(height[leg], height[1 - leg])), true);
          const auto point = position_(records[leg]);
          auto *use_outer = spatial_ ? variable(b_.get_int32(0), PrimitiveType::i32) : nullptr;
          auto *is_link = b_.create_if(b_.create_cmp_gt(height[leg], b_.get_int32(0)));
          {
            auto linked = b_.get_if_guard(is_link, true);
            auto *link = b_.create_local_load(links[leg]);
            auto *parent_record=parent(link);
            b_.create_local_store(current[leg],parent_record);
            b_.create_local_store(depths[leg],b_.create_sub(height[leg],b_.get_int32(1)));
            b_.create_local_store(links[leg],frame(parent_record));
            for (int axis = 0; axis < 3; ++axis)
              b_.create_local_store(term[leg][axis], point.offset[axis]);
            if (use_outer)
              b_.create_local_store(use_outer, b_.create_logical_and(
                  b_.create_cmp_eq(height[leg], b_.get_int32(1)), read(b_, links_, cell(b_, FramePinned, link))));
          }
          {
            auto root = b_.get_if_guard(is_link, false);
            // The common reference above two distinct roots is the world.
            b_.create_local_store(current[leg], b_.get_int32(-1));
            for (int axis = 0; axis < 3; ++axis)
              b_.create_local_store(term[leg][axis], point.anchor[axis]);
            if (use_outer) b_.create_local_store(use_outer, b_.get_int32(1));
          }
          if (use_outer) {
            const auto outer = b_.get_if_guard(b_.create_if(b_.create_local_load(use_outer)), true);
            AxisValues fallback{};
            for (int axis = 0; axis < 3; ++axis)
              fallback[axis] = b_.create_local_load(term[leg][axis]);
            const auto placement = spatial_->placement(b_, records[leg], fallback);
            for (int axis = 0; axis < 3; ++axis)
              b_.create_local_store(term[leg][axis], placement[axis]);
          }
        }
        for (int axis = 0; axis < 3; ++axis) {
          Stmt *left = b_.create_local_load(term[0][axis]);
          Stmt *right = b_.create_local_load(term[1][axis]);
          if (inverse_unit) {
            left = b_.create_mul(left, inverse_unit);
            right = b_.create_mul(right, inverse_unit);
          }
          auto *difference = b_.create_sub(left, right);
          b_.create_local_store(sum[axis], b_.create_add(b_.create_local_load(sum[axis]), difference));
        }
      }
    }
    return {b_.create_local_load(sum[0]), b_.create_local_load(sum[1]), b_.create_local_load(sum[2])};
  }

 private:
  AllocaStmt *variable(Stmt *value, DataType type) const {
    auto *out = b_.create_local_var(type);
    b_.create_local_store(out, value);
    return out;
  }

  IRBuilder &b_;
  ArgLoadStmt *links_;
  Stmt *count_;
  ReadPosition position_;
  const SpatialRead *spatial_;
};

Stmt *reference_body(IRBuilder &b, ArgLoadStmt *cfg, ArgLoadStmt *sources, Stmt *node) {
  return read(b, sources, cell(b, 0, read(b, cfg, cell(b, SourceBegin, node))));
}

AxisValues field_delta(IRBuilder &b, const Args &a, const ComposedCoordinates &geometry,
                       Stmt *node, Stmt *recipient, const AxisValues &relative) {
  auto difference = geometry.delta(reference_body(b, a.cfg, a.sources, node), recipient);
  for (int axis = 0; axis < 3; ++axis)
    difference[axis] = b.create_add(difference[axis], relative[axis]);
  return difference;
}
