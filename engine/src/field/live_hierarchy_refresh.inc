// Private implementation fragment of live_hierarchy.cpp. All numerical work
// stays in prepared native kernels; host tables describe source/ownership only.
namespace {
std::uint64_t refresh_clear_work(std::uint64_t slots, std::uint64_t fields) {
  return (int(Columns) + int(PlanRows) + 1) * slots + 2 * physical(fields);
}
std::uint64_t refresh_native_work(std::uint64_t slots, std::uint64_t nodes,
                                  std::uint64_t bodies, std::uint64_t fields) {
  return 24 * nodes + 32 * slots + 4 * (bodies + fields);
}
struct RefreshReject {
  UpdateStatus status;
  BudgetFailure failure{};
};
bool same_comparison(const CascadeNode &a, const CascadeNode &b) {
  return same_handle(a.field, b.field) && a.comparison == b.comparison &&
         a.level == b.level;
}
bool within(std::uint64_t first, std::uint64_t length, std::uint64_t size) {
  return first <= size && length <= size - first;
}
struct RefreshArgs {
  ArgLoadStmt *live, *selector, *history, *values, *selected, *previous, *cfg,
      *children, *sources, *ratios, *masks, *plan, *bodies, *starts,
      *validation, *derived, *status, *groups, *delta, *flags, *dest, *visits;
  Stmt *count;
  const bool wide;
  RefreshArgs(IRBuilder &b, bool wide, bool point) : wide(wide) {
    const auto d = real_type(wide), i = PrimitiveType::i32,
               u = PrimitiveType::u64;
    live = array(b, 0, d, 2);
    selector = array(b, 1, i);
    history = array(b, 2, d, 2);
    values = array(b, 3, d, 2);
    selected = array(b, 4, i);
    previous = array(b, 5, d, 2);
    cfg = array(b, 6, i, 2);
    children = array(b, 7, i);
    sources = array(b, 8, i, 2);
    ratios = array(b, 9, u, 2);
    masks = array(b, 10, u);
    plan = array(b, 11, i, 2);
    bodies = array(b, 12, d, 2);
    starts = array(b, 13, point ? d : PrimitiveType::f64, 2);
    validation = array(b, 14, i);
    derived = array(b, 15, d);
    status = array(b, 16, i);
    groups = array(b, 17, d, 2);
    delta = array(b, 18, d, 2);
    flags = array(b, 19, i, 2);
    dest = array(b, 20, i);
    visits = array(b, 21, PrimitiveType::i64, 2);
    count = b.create_arg_load({22}, i, false, 0);
  }
  Stmt *real(IRBuilder &b, double value) const { return real_constant(b,wide,value); }
};
std::vector<engine::Param> refresh_signature(bool wide, bool point) {
  using engine::Param;
  const auto d = real_type(wide), i = PrimitiveType::i32,
             u = PrimitiveType::u64;
  return {Param::array(d, 2), Param::array(i),
          Param::array(d, 2), Param::array(d, 2),
          Param::array(i),    Param::array(d, 2),
          Param::array(i, 2), Param::array(i),
          Param::array(i, 2), Param::array(u, 2),
          Param::array(u),    Param::array(i, 2),
          Param::array(d, 2), Param::array(point ? d : PrimitiveType::f64, 2),
          Param::array(i),    Param::array(d),
          Param::array(i),    Param::array(d, 2),
          Param::array(d, 2), Param::array(i, 2),
          Param::array(i),    Param::array(PrimitiveType::i64, 2),
          Param::scalar(i)};
}
// The refresh arrays address prospective records. Existing claims remain
// readable while a new row is still stored by its placement command.
Stmt *candidate_component(IRBuilder &b, const RefreshArgs &a, Stmt *body, int lane,
                          bool point, int fraction_bits) {
  const auto type=real_type(a.wide);
  auto *result=b.create_local_var(type);
  auto *state=read(b,a.validation,{body});
  auto *placed=b.create_if(b.create_cmp_gt(state,b.get_int32(1)));
  {
    auto incoming=b.get_if_guard(placed,true);
    auto *command=b.create_sub(state,b.get_int32(2));
    auto *value=read(b,a.starts,point
        ? std::vector<Stmt *>{command,b.get_int32(lane)} : cell(b,lane,command));
    if (a.wide && lane <= kPosZ) value=publish_position(b,value,fraction_bits);
    b.create_local_store(result,b.create_cast(value,type));
  }
  {
    auto retained=b.get_if_guard(placed,false);
    b.create_local_store(result,read(b,a.bodies,cell(b,lane,body)));
  }
  return b.create_local_load(result);
}

LocalPoint candidate_point(IRBuilder &b, const RefreshArgs &a, Stmt *body, int fraction_bits) {
  LocalPoint position;
  for (int axis=0;axis<3;++axis) {
    position.anchor[axis]=candidate_component(b,a,body,kPosX+axis,true,fraction_bits);
    position.offset[axis]=candidate_component(b,a,body,kLocalX+axis,true,fraction_bits);
  }
  position.scoped=candidate_component(b,a,body,kLocalPosition,true,fraction_bits);
  return position;
}

void refresh_finite(IRBuilder &b, const RefreshArgs &a, Stmt *v) {
  auto bad = b.get_if_guard(
      b.create_if(b.create_logical_not(supported_real(b, v, a.wide))), true);
  b.create_atomic_or(b.create_external_ptr(a.status, {b.get_int32(0)}),
                     b.get_int32(1));
}
}  // namespace

void LiveHierarchy::Impl::prepare_refresh_execution() {
  refresh = std::make_unique<Refresh>(*this);
  auto &r = *refresh;
  const bool scoped_rows = h.prepared_->capacity.scoped_rows();
  const bool point = h.prepared_->capacity.direct_targets();
  const auto real = h.real_type();
  const std::array<DataType, 9> types{
      real, PrimitiveType::i32, real,
      PrimitiveType::i32, PrimitiveType::i32, PrimitiveType::i32,
      PrimitiveType::u64, PrimitiveType::u64, PrimitiveType::i32};
  const std::array<std::vector<int>, 9> shapes{{{packet_rows(composed), H},
                                                {H},
                                                {4, H},
                                                {config_columns(distance), H},
                                                {L},
                                                {2, S},
                                                {2, S},
                                                {H},
                                                {PlanRows, H}}};
  for (int i = 0; i < 9; ++i) {
    r.arrays[i] =
        std::make_unique<Ndarray>(&h.runtime_->program(), types[i], shapes[i]);
    h.runtime_->program().fill_ndarray_fast_u32(r.arrays[i].get(), 0);
  }
  if (composed && frame_array) {
    r.frame_candidates=std::make_unique<Ndarray>(&h.runtime_->program(),PrimitiveType::i32,
        std::vector<int>{FrameColumns,frame_capacity});
    h.runtime_->program().fill_ndarray_fast_u32(r.frame_candidates.get(),0);
  }
  {
    IRBuilder b;
    RefreshArgs a(b, h.profile_.wide(), point);
    write(b, a.status, {b.get_int32(0)}, b.get_int32(0));
    const int fraction_bits=h.profile_.body_fraction_bits;
    std::optional<ComposedCoordinates> geometry;
    if (r.frame_candidates) {
      auto *links=array(b,23,PrimitiveType::i32,2);
      auto *count=b.create_arg_load({24},PrimitiveType::i32,false,0);
      auto *depth=b.create_arg_load({25},PrimitiveType::i32,false,0);
      auto *relative=b.create_arg_load({26},PrimitiveType::i32,false,0);
      const auto read_position=[&](Stmt *body) { return candidate_point(b,a,body,fraction_bits); };
      geometry.emplace(b,links,count,read_position);
      // Ordinary refresh still converts descendants first. A seeded row
      // starts relative to its parent, so resolve those candidates from the
      // outermost organizer inward before the field pass sees their positions.
      auto *levels=b.create_range_for(b.get_int32(0),depth,false,1,0,true);
      auto by_depth=b.get_loop_guard(levels);
      auto *index=b.get_loop_index(levels);
      auto *level=b.create_select(relative,b.create_add(index,b.get_int32(1)),
                                 b.create_sub(depth,index));
      auto *rows=b.create_range_for(b.get_int32(0),count,false,1,0,true);
      auto by_record=b.get_loop_guard(rows);
      auto *link=b.get_loop_index(rows);
      auto *body=read(b,links,cell(b,FrameMember,link));
      auto *state=read(b,a.validation,{body});
      auto fresh=b.get_if_guard(b.create_if(b.create_logical_and(
          b.create_cmp_eq(read(b,links,cell(b,FrameDepth,link)),level),
          b.create_cmp_gt(state,b.get_int32(1)))),true);
      auto *row=b.create_sub(state,b.get_int32(2));
      auto *mode=read(b,a.starts,{row,b.get_int32(kLocalPosition)});
      auto *seeded=b.create_cmp_eq(mode,b.get_float32(float(ScopedStartKind::Relative)));
      auto needs_frame=b.get_if_guard(b.create_if(
          b.create_cmp_ne(mode,b.get_float32(float(ScopedStartKind::Anchored)))),true);
      const auto child=read_position(body);
      const auto parent=read_position(geometry->parent(link));
      for (int axis=0;axis<3;++axis) {
        auto *offset=b.create_select(seeded,child.offset[axis],local_delta(b,child,parent,axis));
        auto *anchor=common_coordinate(b,parent,axis);
        refresh_finite(b,a,offset);
        refresh_finite(b,a,anchor);
        write(b,a.starts,{row,b.get_int32(kPosX+axis)},anchor);
        write(b,a.starts,{row,b.get_int32(kLocalX+axis)},offset);
      }
      write(b,a.starts,{row,b.get_int32(kLocalPosition)},b.get_float32(1));
    }
    // One edit-time ordered pass. Unchanged child packets are copied, never
    // solved from bodies to hide their pending native publication lag.
    auto *loop = b.create_range_for(b.get_int32(0), a.count, false, 1, 0, true);
    auto scope = b.get_loop_guard(loop);
    auto *node = read(b, a.plan, cell(b, LogicalOrder, b.get_loop_index(loop)));
    auto *prior = read(b, a.plan, cell(b, PriorSlot, node));
    auto *exists = b.create_cmp_ge(prior, b.get_int32(0));
    auto *sel = b.create_local_var(PrimitiveType::i32);
    b.create_local_store(sel, b.get_int32(0));
    {
      auto old = b.get_if_guard(b.create_if(exists), true);
      b.create_local_store(sel, read(b, a.selector, {prior}));
    }
    write(b, a.selected, {node}, b.create_local_load(sel));
    write(b, a.plan, cell(b, PacketChanged, node), b.get_int32(0));
    for (int k = 0; k < packet_rows(composed); ++k) {
      auto *v = b.create_local_var(real);
      b.create_local_store(v, a.real(b,0));
      {
        auto old = b.get_if_guard(b.create_if(exists), true);
        b.create_local_store(v, read(b, a.live, cell(b, k, prior)));
      }
      write(b, a.values, cell(b, k, node), b.create_local_load(v));
    }
    for (int k = 0; k < 4; ++k) {
      auto *v = b.create_local_var(real);
      b.create_local_store(v, a.real(b,0));
      {
        auto old = b.get_if_guard(b.create_if(exists), true);
        b.create_local_store(v, read(b, a.history, cell(b, k, prior)));
      }
      write(b, a.previous, cell(b, k, node), b.create_local_load(v));
    }
    {
      auto repair = b.get_if_guard(
          b.create_if(read(b, a.plan, cell(b, Repair, node))), true);
      auto *mass = b.create_local_var(real);
      b.create_local_store(mass, a.real(b,0));
      PositionReduction reduction(b,a.wide,composed,geometry ? &*geometry : nullptr,
          geometry ? reference_body(b,a.cfg,a.sources,node) : nullptr);
      reduction.select_working_unit(a.cfg, a.sources, a.ratios, node);
      auto *branch = b.create_if(read(b, a.cfg, cell(b, ChildCount, node)));
      for (int parent = 0; parent < 2; ++parent) {
        auto mode = b.get_if_guard(branch, parent == 1);
        auto *begin =
            read(b, a.cfg, cell(b, parent ? ChildBegin : SourceBegin, node));
        auto *length =
            read(b, a.cfg, cell(b, parent ? ChildCount : SourceCount, node));
        auto *members =
            b.create_range_for(b.get_int32(0), length, false, 1, 0, true);
        auto member = b.get_loop_guard(members);
        auto *index = b.get_loop_index(members);
        auto *ref = b.create_add(begin, index);
        LocalPoint position;
        Stmt *source_body=nullptr;
        const auto from_body = [&](Stmt *source) {
          std::array<Stmt *, 4> value{};
          auto *body = read(b, a.sources, cell(b, 0, source));
          const bool exact_weight = h.prepared_->capacity.direct_targets() || !a.wide;
          source_body=body;
          const auto body_component=[&](int lane) {
            return candidate_component(b,a,body,lane,point,fraction_bits);
          };
          for (int k=0;k<3;++k) {
            value[k]=position.anchor[k]=body_component(kPosX+k);
            if (composed) position.offset[k]=body_component(kLocalX+k);
          }
          if (!exact_weight) value[3]=body_component(kMass);
          if (composed) position.scoped=body_component(kLocalPosition);
          value[3] = exact_weight
              ? static_cast<Stmt *>(b.create_cast(read(b, a.ratios, cell(b, 0, source)), real))
              : b.create_mul(
              value[3],
              b.create_div(b.create_cast(read(b, a.ratios, cell(b, 0, source)),
                                         PrimitiveType::f64),
                           b.create_cast(read(b, a.ratios, cell(b, 1, source)),
                                         PrimitiveType::f64)));
          return value;
        };
        std::array<Stmt *, 4> value{};
        if (parent && !scoped_rows) {
          auto *child = read(b, a.children, {ref});
          auto *slot = read(b, a.selected, {child});
          if (composed) position=packet_position(b,a.values,child,slot,true);
          for (int k = 0; k < 4; ++k)
            value[k] = read(b, a.values,
                            {b.create_add(b.create_mul(slot, b.get_int32(4)),
                                          b.get_int32(k)),
                             child});
        } else if (parent) {
          auto *child = read(b, a.children, {ref});
          std::array<AllocaStmt *,4> term{};
          for (auto &v : term) v = b.create_local_var(real);
          auto *whole = b.create_if(b.create_cmp_ge(child,b.get_int32(0)));
          {
            auto packet_scope = b.get_if_guard(whole,true);
            auto *slot = read(b, a.selected, {child});
            for (int k=0; k<4; ++k)
              b.create_local_store(term[k],read(b,a.values,
                  {b.create_add(b.create_mul(slot,b.get_int32(4)),b.get_int32(k)),child}));
          }
          {
            auto scoped = b.get_if_guard(whole,false);
            const auto v = from_body(b.create_sub(b.get_int32(-1),child));
            for (int k=0; k<4; ++k) b.create_local_store(term[k],v[k]);
          }
          for (int k=0; k<4; ++k) value[k] = b.create_local_load(term[k]);
        } else {
          value = from_body(ref);
        }
        for (auto *v : value)
          refresh_finite(b, a, v);
        {
          auto bad = b.get_if_guard(
              b.create_if(b.create_cmp_le(value[3], a.real(b,0))), true);
          b.create_atomic_or(b.create_external_ptr(a.status, {b.get_int32(0)}),
                             b.get_int32(1));
        }
        if (!composed) position={{value[0],value[1],value[2]}, {}, nullptr};
        reduction.add(index,position,value[3],parent ? nullptr : source_body);
        b.create_local_store(mass,
                             b.create_add(b.create_local_load(mass), value[3]));
      }
      std::array<Stmt *, 4> next{};
      next[3] = b.create_local_load(mass);
      const auto centre=reduction.mean(next[3]);
      for (int k = 0; k < 3; ++k) {
        auto *trial=centre.anchor[k];
        refresh_finite(b, a, trial);
        next[k] = !a.wide ? static_cast<Stmt *>(trial) : b.create_bit_cast(
            b.create_and(b.create_bit_cast(trial, PrimitiveType::u64),
                         read(b, a.masks, {node})),
            PrimitiveType::f64);
      }
      Stmt *different = b.create_logical_not(exists);
      for (int k = 0; k < 4; ++k) {
        refresh_finite(b, a, next[k]);
        different = b.create_logical_or(
            different,
            b.create_cmp_ne(
                next[k],
                read(b, a.values,
                     {b.create_add(b.create_mul(b.create_local_load(sel),
                                                b.get_int32(4)),
                                   b.get_int32(k)),
                      node})));
      }
      if (composed) {
        for (int k=0;k<3;++k) {
          refresh_finite(b,a,centre.offset[k]);
          if (geometry) {
            refresh_finite(b,a,centre.relative[k]);
            different=b.create_logical_or(different,b.create_cmp_ne(centre.relative[k],
                read(b,a.values,{packet_row(b,b.create_local_load(sel),packet_relative_column+k),node})));
          }
          different=b.create_logical_or(different,b.create_cmp_ne(centre.offset[k],
              read(b,a.values,{packet_row(b,b.create_local_load(sel),8+k),node})));
        }
        different=b.create_logical_or(different,b.create_cmp_ne(centre.scoped,
            read(b,a.values,{packet_row(b,b.create_local_load(sel),11),node})));
      }
      auto changed = b.get_if_guard(b.create_if(different), true);
      write(b, a.plan, cell(b, PacketChanged, node), b.get_int32(1));
      for (int k = 0; k < 4; ++k) {
        write(b, a.previous, cell(b, k, node),
              b.create_select(
                  exists,
                  read(b, a.values,
                       {b.create_add(b.create_mul(b.create_local_load(sel),
                                                  b.get_int32(4)),
                                     b.get_int32(k)),
                        node}),
                  next[k]));
        for (int slot = 0; slot < 2; ++slot)
          write(b, a.values, cell(b, slot * 4 + k, node), next[k]);
      }
      if (composed)
        for (int slot=0;slot<2;++slot) {
          for (int k=0;k<3;++k) {
            write(b,a.values,cell(b,8+slot*4+k,node),centre.offset[k]);
            if (geometry) write(b,a.values,cell(b,packet_relative_column+slot*4+k,node),centre.relative[k]);
          }
          write(b,a.values,cell(b,11+slot*4,node),centre.scoped);
        }
    }
    auto *field = read(b, a.cfg, cell(b, Field, node));
    const auto position=packet_position(b,a.values,node,b.create_local_load(sel),composed);
    for (int k = 0; k < 4; ++k)
      write(b, a.derived,
            {b.create_add(field, b.get_int32(k * std::max(G, 1)))},
            k<3 ? common_coordinate(b,position,k) : read(b, a.values,
                 {b.create_add(
                      b.create_mul(b.create_local_load(sel), b.get_int32(4)),
                      b.get_int32(k)),
                  node}));
    auto candidate_signature=refresh_signature(h.profile_.wide(),point);
    if (geometry) {
      candidate_signature.push_back(engine::Param::array(PrimitiveType::i32,2));
      candidate_signature.push_back(engine::Param::scalar(PrimitiveType::i32));
      candidate_signature.push_back(engine::Param::scalar(PrimitiveType::i32));
      candidate_signature.push_back(engine::Param::scalar(PrimitiveType::i32));
    }
    r.candidate = engine::CompiledKernel(
        *h.runtime_,
        "live_refresh_candidate_" +
            std::to_string(h.activity_->centroids.cells->id),
        b.extract_ir(), candidate_signature, engine::MathMode::Strict);
  }
  {
    IRBuilder b;
    RefreshArgs a(b, h.profile_.wide(), point);
    auto *loop = b.create_range_for(b.get_int32(0), b.get_int32(H), false,
                                    h.runtime_->cpu_threads());
    auto scope = b.get_loop_guard(loop);
    auto *node = b.get_loop_index(loop);
    auto *present = b.create_if(read(b, a.plan, cell(b, Present, node)));
    {
      auto yes = b.get_if_guard(present, true);
      auto *field = read(
          b, a.dest,
          {b.create_add(b.get_int32(P), read(b, a.cfg, cell(b, Field, node)))});
      auto *fresh = b.create_cmp_lt(read(b, a.plan, cell(b, PriorSlot, node)),
                                    b.get_int32(0));
      {
        auto changed = b.get_if_guard(
            b.create_if(read(b, a.plan, cell(b, PacketChanged, node))), true);
        for (int k = 0; k < packet_rows(composed); ++k)
          write(b, a.live, cell(b, k, node),
                read(b, a.values, cell(b, k, node)));
        write(b, a.selector, {node}, read(b, a.selected, {node}));
        auto *sel = read(b, a.selected, {node});
        const auto position=packet_position(b,a.values,node,sel,composed);
        for (int k = 0; k < 4; ++k) {
          write(b, a.history, cell(b, k, node),
                read(b, a.previous, cell(b, k, node)));
          write(b, a.groups, cell(b, k, field),
                k<3 ? common_coordinate(b,position,k) : read(b, a.values,
                     {b.create_add(b.create_mul(sel, b.get_int32(4)),
                                   b.get_int32(k)),
                      node}));
          write(b, a.groups, cell(b, k + 4, field), a.real(b,0));
          if (k < 3) {
            write(b, a.delta, cell(b, k, field), a.real(b,0));
            write(b, a.delta, cell(b, k + 3, field),
                  read(b, a.previous, cell(b, k, node)));
          }
        }
        for (int k = 0; k < 2; ++k)
          write(b, a.flags, cell(b, k, field), b.get_int32(0));
      }
      {
        auto repair = b.get_if_guard(
            b.create_if(read(b, a.plan, cell(b, Repair, node))), true);
        h.activity_->centroids.activate(b, field);
      }
      {
        auto init = b.get_if_guard(b.create_if(fresh), true);
        for (int k = 0; k < 2; ++k)
          write(b, a.visits, cell(b, k, node), b.get_int64(0));
      }
    }
    {
      auto no = b.get_if_guard(present, false);
      for (int k = 0; k < packet_rows(composed); ++k)
        write(b, a.live, cell(b, k, node), a.real(b,0));
      for (int k = 0; k < 4; ++k)
        write(b, a.history, cell(b, k, node), a.real(b,0));
      write(b, a.selector, {node}, b.get_int32(0));
      for (int k = 0; k < 2; ++k)
        write(b, a.visits, cell(b, k, node), b.get_int64(0));
    }
    r.commit = engine::CompiledKernel(
        *h.runtime_,
        "live_refresh_commit_" +
            std::to_string(h.activity_->centroids.cells->id),
        b.extract_ir(), refresh_signature(h.profile_.wide(),point), engine::MathMode::Strict);
  }
  launch_refresh(false);
  launch_refresh(true);
  h.runtime_->synchronize();
}

void LiveHierarchy::Impl::launch_refresh(bool commit) {
  auto &r = *refresh;
  auto &s = *h.prepared_;
  auto &kernel = commit ? r.commit : r.candidate;
  auto call = kernel.invocation(true);
  auto &c = call.get();
  if (!c.prepared) {
    c.set_arg_ndarray({0}, *arrays[0]);
    c.set_arg_ndarray({1}, *arrays[1]);
    c.set_arg_ndarray({2}, *arrays[13]);
    for (int i = 0; i < 9; ++i)
      c.set_arg_ndarray({i + 3}, *r.arrays[i]);
    h.bind(c, 12, h.particle_array_.get(), h.particle_values_,
           {h.particle_components(), std::max(P, 1)});
    c.set_arg_ndarray({13}, *s.new_rows_array);
    c.set_arg_ndarray({14}, *s.validation_array);
    c.set_arg_ndarray({15}, *s.derived_array);
    c.set_arg_ndarray({16}, *s.candidate_status_array);
    h.bind(c, 17, h.group_array_.get(), h.group_values_,
           {kGroupFieldCount, std::max(G, 1)});
    c.set_arg_ndarray({18}, *h.activity_->group_delta);
    c.set_arg_ndarray({19}, *h.activity_->group_flags);
    c.set_arg_ndarray({20}, *s.destinations_array);
    c.set_arg_ndarray({21}, *owned[19]);
  }
  if (!commit && r.frame_candidates) {
    if (!c.prepared) c.set_arg_ndarray({23},*r.frame_candidates);
    engine::argument_int(c,24,r.frame_count);
    engine::argument_int(c,25,r.frame_depth);
    engine::argument_int(c,26,r.relative_starts);
  }
  engine::argument_int(c, 22, r.count);
  kernel.launch(c);
}

std::array<const engine::CompiledKernel *, 2> LiveHierarchy::refresh_kernels()
    const {
  return {&impl_->refresh->candidate, &impl_->refresh->commit};
}
const std::vector<int> &LiveHierarchy::child_links() const {
  return impl_->children;
}

UpdateStatus LiveHierarchy::prepare_refresh(const LiveRefreshSpec &spec,
                                            const PreparedCounts &candidate,
                                            const int *group_begins,
                                            const int *group_ends,
                                            std::size_t commands,
                                            bool changed,
                                            UpdateResult &out,
                                            std::uint64_t work_limit,
                                            PreparedSourceStorage *detached_source) {
  auto &installed = *impl_;
  if (detached_source) {
    Impl candidate_layout(installed.h,detached_source->capacity,true);
    candidate_layout.copy_retained_ledger_from(installed);
    return candidate_layout.plan_refresh(*detached_source,spec,candidate,
        group_begins,group_ends,commands,changed,out,work_limit);
  }
  return installed.plan_refresh(*installed.h.prepared_,spec,candidate,
      group_begins,group_ends,commands,changed,out,work_limit);
}

UpdateStatus LiveHierarchy::Impl::plan_refresh(PreparedSourceStorage &s,
    const LiveRefreshSpec &spec, const PreparedCounts &candidate,
    const int *group_begins, const int *group_ends, std::size_t commands,
    bool changed, UpdateResult &out, std::uint64_t work_limit) {
  auto &a = *this;
  auto &r = *a.refresh;
  const auto &limits = s.capacity.limits();
  const bool scoped_responses = s.capacity.scoped_responses();
  const bool editable_scopes = s.capacity.editable_scopes();
  const bool separate_memberships = s.capacity.separate_membership_roots();
  const bool independent = s.capacity.independent_fields();
  const auto cap = limits[Budget::CascadeWork];
  const auto budget = work_limit == UINT64_MAX ? cap : work_limit;
  const auto reject = [&](UpdateStatus status) -> void {
    throw RefreshReject{status};
  };
  const auto exhaust = [&](Budget kind, std::uint64_t required,
                           std::uint64_t capacity) -> void {
    throw RefreshReject{UpdateStatus::CapacityExhausted,
                        {kind, required, capacity}};
  };
  std::uint64_t work = out.structural_visits;
  const auto charge = [&](std::uint64_t n = 1) {
    if (work > budget || n > budget - work)
      exhaust(Budget::CascadeWork, work + n, budget);
    work += n;
  };
  try {
    if (budget > cap)
      exhaust(Budget::CascadeWork, budget, cap);
    charge(0);
    if (!editable_scopes && spec.scoped_nibble_rows != s.capacity.scoped_rows())
      reject(UpdateStatus::Unsupported);
    if ((!editable_scopes && (a.scoped_nibble_rows || (spec.scoped_nibble_rows && a.bound))) ||
        (spec.scoped_nibble_rows && a.h.actual_arch()!=taichi::Arch::x64))
      reject(UpdateStatus::Unsupported);
    for (auto item :
         {std::pair{Budget::CascadeNodes, std::uint64_t(spec.node_count)},
          {Budget::CascadeLinks, std::uint64_t(spec.child_count)},
          {Budget::CascadeReferences, std::uint64_t(spec.contribution_count)}})
      if (item.second > limits[item.first])
        exhaust(item.first, item.second, limits[item.first]);
    if (!spec.node_count || spec.node_count != candidate.fields ||
        !spec.nodes || (spec.child_count && (independent || !spec.children)) ||
        (spec.contribution_count && !spec.contributions) ||
        spec.organizer_count > spec.node_count || (spec.organizer_count && !spec.organizers) ||
        (spec.frame_count && !spec.frames) || (spec.recipient_count && !spec.recipients))
      reject(UpdateStatus::InvalidInput);
    if ((spec.organizer_count || spec.recipient_count) && !a.h.profile_.retained_float())
      reject(UpdateStatus::Unsupported);
    if (spec.recipient_count && (!independent || !s.capacity.direct_targets()))
      reject(UpdateStatus::Unsupported);
    if (spec.frame_count && !s.capacity.owned_positions())
      reject(UpdateStatus::Unsupported);
    if (spec.frame_count && r.frames.empty())
      exhaust(Budget::CascadeLinks, spec.frame_count, limits[Budget::CascadeLinks]);
    if (a.distance && (!independent || spec.child_count))
      reject(UpdateStatus::Unsupported);
    for (std::size_t i = 0; i < spec.organizer_count; ++i) {
      charge();
      if (spec.organizers[i].member_node >= spec.node_count ||
          (i && spec.organizers[i - 1].member_node >= spec.organizers[i].member_node))
        reject(UpdateStatus::InvalidInput);
    }
    for (std::size_t i = 0; i < spec.recipient_count; ++i) {
      charge();
      if (spec.recipients[i].node >= spec.node_count ||
          (i && spec.recipients[i-1].node > spec.recipients[i].node))
        reject(UpdateStatus::InvalidInput);
    }
    charge(refresh_clear_work(a.H,a.G) + a.distance * a.H);
    std::fill(r.cfg.begin(), r.cfg.end(), 0);
    std::fill_n(r.cfg.begin(), a.H, -1);
    std::fill(r.plan.begin(), r.plan.end(), 0);
    std::fill_n(r.plan.begin(), a.H, -1);
    std::fill(r.owners.begin(), r.owners.end(), -1);
    std::fill(r.movement.begin(), r.movement.end(), 0);
    std::fill(r.rank.begin(), r.rank.end(), 0);
    const auto ref = [&](UpdateRef input, bool particle) {
      const auto &headers =
          particle ? s.prospective_particles : s.prospective_fields;
      engine::RecordHandle result = input.handle;
      if (input.command >= 0) {
        if (!same_handle(input.handle, engine::RecordHandle{}) ||
            std::size_t(input.command) >= commands ||
            s.commands[input.command].operation !=
                (particle ? UpdateOp::DefineParticle : UpdateOp::DefineField))
          reject(UpdateStatus::InvalidInput);
        result = s.resolved[input.command];
      } else if (!result.context)
        reject(UpdateStatus::Stale);
      if (result.record < 0 || std::size_t(result.record) >= headers.size() ||
          !same_handle(result, headers[result.record]))
        reject(UpdateStatus::Stale);
      return result;
    };
    // Reserve every surviving packet location before assigning new identities.
    for (std::size_t i = 0; i < spec.node_count; ++i) {
      charge();
      auto node = static_cast<CascadeNode>(spec.nodes[i]);
      node.field = ref({node.field, spec.nodes[i].field_command}, false);
      if (!node.publish)
        reject(UpdateStatus::Unsupported);
      if (!node.comparison || node.level < 0 || !node.cohort_count ||
          (independent && node.child_count) ||
          !within(node.cohort_begin, node.cohort_count,
                  spec.contribution_count) ||
          !within(node.child_begin, node.child_count, spec.child_count))
        reject(UpdateStatus::InvalidInput);
      const auto format = a.h.profile_.wide() ? engine::numeric::Real::F64 : engine::numeric::Real::F32;
      if (node.calculation != format || node.storage != format ||
          node.retained_fraction_bits < 0 ||
          node.retained_fraction_bits > engine::numeric::fraction_bits(format))
        reject(UpdateStatus::Unsupported);
      for (std::size_t j = 0; j < i; ++j) {
        charge();
        if (r.proposed[j].comparison == node.comparison ||
            same_handle(r.proposed[j].field, node.field))
          reject(UpdateStatus::InvalidInput);
      }
      r.proposed[i] = node;
      int slot = -1;
      for (std::size_t j = 0; j < a.inspection.node_count; ++j) {
        charge();
        int old = a.inspection.order[j];
        if (same_comparison(node, a.inspection.nodes[old])) {
          slot = old;
          break;
        }
      }
      r.plan[LogicalOrder * a.H + i] = slot;
      if (slot >= 0) {
        r.plan[Present * a.H + slot] = 1;
        r.plan[PriorSlot * a.H + slot] = slot;
      }
    }
    for (std::size_t i = 0; i < spec.node_count; ++i) {
      int &slot = r.plan[LogicalOrder * a.H + i];
      if (slot < 0) {
        slot = 0;
        while (slot < a.H && r.plan[Present * a.H + slot]) {
          charge();
          ++slot;
        }
        if (slot == a.H)
          reject(UpdateStatus::InvalidInput);
        r.plan[Present * a.H + slot] = 1;
        changed = true;
      }
    }
    const CascadeSourceView view{
        s.prospective_edges, s.prospective_source_counts,
        s.prospective_source_masses, candidate.edges, s.generation};
    std::size_t ns = 0, nl = 0, nc = 0, organizer_index = 0, recipient_index = 0;
    std::size_t scoped_count = 0;
    const auto config = [&](int column, int node) -> int & {
      return r.cfg[column * a.H + node];
    };
    for (std::size_t logical = 0; logical < spec.node_count; ++logical) {
      charge();
      int slot = r.plan[LogicalOrder * a.H + logical];
      auto node = r.proposed[logical];
      if (a.distance) {
        const float units=spec.nodes[logical].units;
        if (!std::isfinite(units) || units <= 0)
          reject(UpdateStatus::InvalidInput);
        static_assert(sizeof(int)==sizeof(float));
        std::memcpy(&config(InteractionUnits,slot),&units,sizeof(units));
      }
      if (a.separates) r.field_mass[slot]=0;
      const auto source_begin = ns, cover_begin = nc;
      int last = -1;
      for (std::size_t j = 0; j < node.cohort_count; ++j) {
        charge();
        const auto &input = spec.contributions[node.cohort_begin + j];
        auto occurrence = ref(input.occurrence, true);
        int origin;
        if (input.source_command >= 0) {
          if (std::size_t(input.source_command) >= commands ||
              (s.commands[input.source_command].operation !=
                   UpdateOp::InsertParticipation &&
               s.commands[input.source_command].operation !=
                   UpdateOp::ReplaceParticipation))
            reject(UpdateStatus::InvalidInput);
          origin = -input.source_command - 1;
        } else {
          if (input.source.generation != s.generation ||
              input.source.row >= s.live.edges ||
              input.source.ordinal != s.edges[input.source.row].ordinal)
            reject(UpdateStatus::Stale);
          origin = int(input.source.row);
        }
        std::size_t row = 0;
        for (; row < candidate.edges; ++row) {
          charge();
          if (s.refresh_origins[row] == origin)
            break;
        }
        if (row == candidate.edges)
          reject(UpdateStatus::Stale);
        CascadeSourceRow source{s.generation, row,
                                s.prospective_edges[row].ordinal};
        std::uint64_t c, d;
        if (view.contribution(occurrence, node.field, source, c, d) !=
            CascadeStatus::Ok)
          reject(UpdateStatus::InvalidInput);
        bool duplicate = false;
        for (auto k = source_begin; k < ns; ++k) {
          charge();
          duplicate |= r.source_headers[k].row == row;
        }
        if (duplicate)
          continue;
        if (int(row) <= last)
          reject(UpdateStatus::InvalidInput);
        last = int(row);
        r.sources[ns] = occurrence.record;
        r.sources[a.S + ns] = int(row);
        r.ratios[ns] = c;
        r.ratios[a.S + ns] = d;
        r.source_headers[ns++] = source;
        if (a.separates) {
          if (c > UINT64_MAX-r.field_mass[slot]) reject(UpdateStatus::InvalidInput);
          r.field_mass[slot]+=c;
        }
        auto k = cover_begin;
        for (; k < nc; ++k) {
          charge();
          if (same_handle(r.exact[k].occurrence, occurrence))
            break;
        }
        if (k == nc) {
          if (nc == limits[Budget::CascadeCoverage])
            exhaust(Budget::CascadeCoverage, nc + 1,
                    limits[Budget::CascadeCoverage]);
          r.exact[nc] = {occurrence, 0, d};
          r.coverage_sum[nc++] = 0;
        }
        if (!add_coverage(r.exact[k], c, d))
          reject(UpdateStatus::InvalidInput);
        r.coverage[k] = occurrence.record;
      }
      // The candidate ledger validates each endpoint against its full
      // prospective handle before grouping rows by field record.
      charge();
      const auto field = node.field.record;
      const auto full = std::size_t(group_ends[field] - group_begins[field]);
      if (full != ns - source_begin)
        reject(UpdateStatus::Unsupported);
      const auto child_begin = nl;
      const auto scope_begin = scoped_count;
      for (std::size_t j = 0; j < node.child_count; ++j) {
        charge();
        int input = spec.children[node.child_begin + j];
        if (input < 0) {
          if (!spec.scoped_nibble_rows || node.retained_fraction_bits!=52)
            reject(UpdateStatus::InvalidInput);
          const auto selected = std::uint64_t(-1-input);
          int source = -1, publisher = -1;
          for (std::size_t k=0; k<logical; ++k) {
            charge();
            const auto &origin = spec.nodes[k];
            if (selected<origin.cohort_begin || selected-origin.cohort_begin>=origin.cohort_count)
              continue;
            const int owner = r.plan[LogicalOrder*a.H+k];
            if (publisher>=0 || (!separate_memberships && config(ChildCount,owner)) ||
                std::size_t(config(SourceCount,owner))!=origin.cohort_count ||
                origin.retained_fraction_bits!=52 || origin.level>node.level)
              reject(UpdateStatus::InvalidInput);
            publisher = owner;
            source = config(SourceBegin,owner)+int(selected-origin.cohort_begin);
          }
          if (source<0)
            reject(UpdateStatus::InvalidInput);
          const int link = -1-source;
          for (std::size_t k=0; k<nl; ++k) {
            charge();
            if (r.children[k]==link) reject(UpdateStatus::InvalidInput);
          }
          auto k = cover_begin;
          for (; k<nc; ++k) {
            charge();
            if (r.sources[source]==r.exact[k].occurrence.record) break;
          }
          if (k==nc)
            reject(UpdateStatus::InvalidInput);
          const CascadeCoverage row{r.exact[k].occurrence,r.ratios[source],r.ratios[a.S+source]};
          if (!account_child(r.exact[k],row,r.coverage_sum[k]))
            reject(UpdateStatus::InvalidInput);
          ++scoped_count;
          r.children[nl++] = link;
          r.rank[slot] = std::max(r.rank[slot],r.rank[publisher]+1);
          continue;
        }
        if (std::size_t(input) >= logical)
          reject(UpdateStatus::InvalidInput);
        bool duplicate = false;
        for (auto k = child_begin; k < nl; ++k) {
          charge();
          duplicate |= r.children[k] == r.plan[LogicalOrder * a.H + input];
        }
        if (duplicate)
          continue;
        int child = r.plan[LogicalOrder * a.H + input];
        if (r.proposed[input].level > node.level || config(Parent, child) >= 0)
          reject(UpdateStatus::InvalidInput);
        config(Parent, child) = slot;
        r.children[nl++] = child;
        r.rank[slot] = std::max(r.rank[slot], r.rank[child] + 1);
        for (int k = config(CoverBegin, child);
             k < config(CoverBegin, child) + config(CoverCount, child); ++k) {
          auto p = cover_begin;
          for (; p < nc; ++p) {
            charge();
            if (same_handle(r.exact[p].occurrence, r.exact[k].occurrence))
              break;
          }
          if (p == nc ||
              !account_child(r.exact[p], r.exact[k], r.coverage_sum[p]))
            reject(UpdateStatus::InvalidInput);
        }
      }
      const bool reads_scoped_bodies = scoped_count != scope_begin;
      if (nl != child_begin)
        for (auto k = cover_begin; k < nc; ++k) {
          charge();
          if (r.coverage_sum[k] != r.exact[k].count)
            reject(UpdateStatus::InvalidInput);
          if (reads_scoped_bodies) {
            // The whole-byte comparison gets motion notifications through
            // its existing body-to-field participation edges. Each covered
            // occurrence must have a direct read in this comparison.
            const auto direct = std::any_of(r.children.begin()+child_begin,
                                           r.children.begin()+nl,[&](int child) {
              charge();
              return child < 0 && r.sources[-1-child] == r.coverage[k];
            });
            if (!direct)
              reject(UpdateStatus::InvalidInput);
          }
        }
      if (std::uint64_t(r.rank[slot] + 1) > limits[Budget::CascadeLevels])
        exhaust(Budget::CascadeLevels, r.rank[slot] + 1,
                limits[Budget::CascadeLevels]);
      node.child_begin = child_begin;
      node.child_count = nl - child_begin;
      node.cohort_begin = source_begin;
      node.cohort_count = ns - source_begin;
      r.nodes[slot] = node;
      config(ChildBegin, slot) = int(child_begin);
      config(ChildCount, slot) = int(node.child_count);
      config(SourceBegin, slot) = int(source_begin);
      config(SourceCount, slot) = int(node.cohort_count);
      config(Field, slot) = node.field.record;
      config(CoverBegin, slot) = int(cover_begin);
      config(MultipleBodies, slot) = nc - cover_begin > 1;
      const auto add_recipient = [&](UpdateRef input, std::uint64_t count,
                                    LiveResponseKind kind, UpdateRef source) {
        charge();
        const auto particle = ref(input, true);
        if (!count || count > s.prospective_source_masses[particle.record])
          reject(UpdateStatus::InvalidInput);
        for (auto k = cover_begin; k < nc; ++k) {
          charge();
          if (same_handle(r.exact[k].occurrence, particle))
            reject(UpdateStatus::InvalidInput);
        }
        if (nc == limits[Budget::CascadeCoverage])
          exhaust(Budget::CascadeCoverage, nc + 1, limits[Budget::CascadeCoverage]);
        if (a.distance) {
          auto represented=particle;
          if (kind==LiveResponseKind::ContextualTarget) {
            represented=ref(source,true);
            auto k=cover_begin;
            for (; k<nc; ++k) {
              charge();
              if (r.exact[k].denominator && same_handle(r.exact[k].occurrence,represented)) break;
            }
            if (k==nc || count>r.exact[k].count-r.coverage_sum[k])
              reject(UpdateStatus::InvalidInput);
            r.coverage_sum[k]+=count;
          }
          if (a.separates) r.recipient_sources[nc]=represented.record;
        }
        // Target-only recipients follow source coverage. Their zero source
        // denominator leaves the coverage scratch available for the response kind.
        r.exact[nc] = {particle, count, 0};
        r.coverage_sum[nc] = static_cast<int>(kind);
        r.coverage[nc++] = particle.record;
      };
      while (recipient_index < spec.recipient_count &&
             spec.recipients[recipient_index].node == logical) {
        const auto &recipient = spec.recipients[recipient_index++];
        add_recipient(recipient.particle,recipient.receiving_count,LiveResponseKind::ContextualTarget,recipient.source);
      }
      if (organizer_index < spec.organizer_count &&
          spec.organizers[organizer_index].member_node == logical) {
        const auto &organizer = spec.organizers[organizer_index++];
        add_recipient(organizer.particle,organizer.receiving_count,
            organizer.pinned ? LiveResponseKind::PinnedPoint : LiveResponseKind::PreferredPoint,{});
      }
      config(CoverCount, slot) = int(nc - cover_begin);
      r.owners[node.field.record] = slot;
      r.movement[node.field.record] = !node.child_count || reads_scoped_bodies;
      r.masks[slot] = engine::numeric::Precision(node.calculation, node.storage,
                                                 node.retained_fraction_bits)
                          .fraction_mask();
      bool repair = r.plan[PriorSlot * a.H + slot] < 0;
      if (!repair) {
        const auto same_source = [&](int old, int next) {
          return s.validation[a.P+a.G+r.sources[next]]<2 &&
                 same_handle(s.particle_headers[a.sources[old]],
                             s.prospective_particles[r.sources[next]]) &&
                 a.ratios[old] == r.ratios[next] &&
                 a.ratios[a.S + old] == r.ratios[a.S + next] &&
                 a.source_headers[old].ordinal == r.source_headers[next].ordinal;
        };
        repair = a.masks[slot] != r.masks[slot] ||
                 a.config(SourceCount, slot) != config(SourceCount, slot) ||
                 a.config(ChildCount, slot) != config(ChildCount, slot) ||
                 (a.distance && a.config(InteractionUnits,slot)!=config(InteractionUnits,slot));
        for (std::size_t j = 0; !repair && j < node.cohort_count; ++j) {
          charge();
          auto old = a.config(SourceBegin, slot) + j, next = source_begin + j;
          repair = !same_source(old,next);
        }
        for (std::size_t j = 0; !repair && j < node.child_count; ++j) {
          charge();
          const int child = r.children[child_begin + j];
          const int old = a.children[a.config(ChildBegin, slot) + j];
          if (old<0 && child<0) repair = !same_source(-1-old,-1-child);
          else repair = old != child || r.plan[PriorSlot * a.H + child] < 0 ||
                        r.plan[Repair * a.H + child];
        }
      }
      r.plan[Repair * a.H + slot] = repair;
      changed |= repair;
    }
    if (separate_memberships) {
      charge(a.P);
      std::fill_n(r.offsets.begin(),a.P,0);
    }
    for (std::size_t logical = 0; logical < spec.node_count; ++logical) {
      charge();
      int slot = r.plan[LogicalOrder * a.H + logical],
          parent = config(Parent, slot);
      bool scoped_publisher = false;
      if (scoped_count && (separate_memberships || !config(ChildCount,slot))) {
        const int begin = config(SourceBegin,slot), count = config(SourceCount,slot);
        int selected = 0, branches = 0;
        for (std::size_t branch=0; branch<spec.node_count; ++branch) {
          charge();
          const int owner = r.plan[LogicalOrder*a.H+branch];
          const auto &node = r.nodes[owner];
          const int previous = selected;
          for (std::size_t j=node.child_begin; j<node.child_begin+node.child_count; ++j) {
            charge();
            const int link = r.children[j];
            if (link < 0 && -1-link >= begin && -1-link-begin < count)
              ++selected;
          }
          branches += selected != previous;
        }
        scoped_publisher = selected != 0;
        if (scoped_publisher && (selected != count || branches < 2))
          reject(UpdateStatus::InvalidInput);
      }
      if (separate_memberships) {
        if (scoped_publisher && parent>=0) reject(UpdateStatus::InvalidInput);
        if (parent<0 && !scoped_publisher)
          for (int i=config(CoverBegin,slot); i<config(CoverBegin,slot)+config(CoverCount,slot); ++i) {
            charge();
            if (r.exact[i].count!=r.exact[i].denominator || r.offsets[r.coverage[i]]++)
              reject(UpdateStatus::InvalidInput);
          }
      } else if (!independent &&
                 (parent<0) != (logical+1==spec.node_count || scoped_publisher))
        reject(UpdateStatus::InvalidInput);
      config(Complement, slot) = parent >= 0 && config(ChildCount, parent) > 1;
      if (r.plan[PriorSlot * a.H + slot] >= 0)
        changed |= a.config(Parent, slot) != parent ||
                   a.config(Complement, slot) != config(Complement, slot);
    }
    if (spec.scoped_nibble_rows && !scoped_count)
      reject(UpdateStatus::InvalidInput);
    for (int field = 0; field < a.G; ++field) {
      charge();
      if (s.prospective_fields[field].record >= 0 && r.owners[field] < 0)
        reject(UpdateStatus::InvalidInput);
    }
    r.frame_count = 0;
    r.frame_depth = 0;
    if (a.frame_capacity) {
      const auto width = std::size_t(a.frame_capacity);
      const auto frame = [&](int column, int row) -> int & {
        return r.frames[column * width + row];
      };
      // Borrow the response-span scratch before assembling the spans below.
      // One-based indexes leave zero available for a body without a frame.
      charge(2 * std::uint64_t(a.P) + r.frames.size());
      std::fill_n(r.offsets.begin(), a.P, 0);
      for (std::size_t i = 0; i < spec.frame_count; ++i) {
        charge();
        const auto &input = spec.frames[i];
        if (input.member_node >= spec.node_count)
          reject(UpdateStatus::InvalidInput);
        const auto &node = spec.nodes[input.member_node];
        if (input.contribution < node.cohort_begin ||
            input.contribution - node.cohort_begin >= node.cohort_count)
          reject(UpdateStatus::InvalidInput);
        const int slot = r.plan[LogicalOrder * a.H + input.member_node];
        const auto member = ref(spec.contributions[input.contribution].occurrence, true);
        const int organizer = config(CoverBegin, slot) + config(CoverCount, slot) - 1;
        const bool pinned=r.coverage_sum[organizer]==static_cast<int>(LiveResponseKind::PinnedPoint);
        if (r.exact[organizer].denominator ||
            (!pinned && r.coverage_sum[organizer] != static_cast<int>(LiveResponseKind::PreferredPoint)))
          reject(UpdateStatus::InvalidInput);
        auto &index = r.offsets[member.record];
        if (index) {
          if (frame(FramePacket, index - 1) != slot)
            reject(UpdateStatus::InvalidInput);
          continue;
        }
        if (r.frame_count == limits[Budget::CascadeLinks])
          exhaust(Budget::CascadeLinks, r.frame_count + 1, limits[Budget::CascadeLinks]);
        const auto row = int(r.frame_count++);
        index = row + 1;
        frame(FrameMember, row) = member.record;
        frame(FrameParent, row) = r.coverage[organizer];
        frame(FramePacket, row) = slot;
        frame(FrameDepth, row) = 0;
        frame(FramePinned, row) = pinned;
      }
      // Memoize the depth of each path without recursive calls. A path longer
      // than the graph contains a cycle and cannot supply a completed frame.
      for (int row = 0; row < int(r.frame_count); ++row) {
        charge();
        int parent = row, length = 0;
        while (parent >= 0 && !frame(FrameDepth, parent)) {
          charge();
          if (std::size_t(++length) > r.frame_count)
            reject(UpdateStatus::InvalidInput);
          parent = r.offsets[frame(FrameParent, parent)] - 1;
        }
        int depth = (parent < 0 ? 0 : frame(FrameDepth, parent)) + length;
        r.frame_depth = std::max(r.frame_depth, depth);
        for (int member = row; member >= 0 && !frame(FrameDepth, member);
             member = r.offsets[frame(FrameParent, member)] - 1) {
          charge();
          frame(FrameDepth, member) = depth--;
        }
        const auto body = frame(FrameMember, row);
        const auto old_end = a.frames.begin() + a.frame_count;
        const auto old = std::lower_bound(a.frames.begin(), old_end, body, [&](int member, int wanted) {
          charge();
          return member < wanted;
        });
        const auto index = old - a.frames.begin();
        if (old == old_end || *old != body ||
            frame(FrameParent, row) != a.frames[FrameParent * width + index] ||
            frame(FramePacket, row) != a.frames[FramePacket * width + index] ||
            frame(FramePinned, row) != a.frames[FramePinned * width + index]) {
          changed = true;
          s.validation[a.P + a.G + body] |= 1;
        }
      }
      for (std::size_t row = 0; row < a.frame_count; ++row) {
        charge();
        const auto body = a.frames[FrameMember * width + row];
        if (!r.offsets[body]) {
          changed = true;
          if (s.prospective_particles[body].record >= 0)
            s.validation[a.P + a.G + body] |= 1;
        }
      }
    }
    if (a.composed && r.frame_count) {
      // The candidate and live readers both search in native record order.
      // The prospective frame index already in response-span scratch makes
      // it possible to permute the compact table in place.
      int destination=0;
      const auto width=std::size_t(a.frame_capacity);
      for (int body=0;body<a.P;++body) {
        charge();
        const int row=r.offsets[body]-1;
        if (row < 0) continue;
        if (row != destination) {
          charge(FrameColumns);
          const auto displaced=r.frames[destination];
          for (int column=0;column<FrameColumns;++column)
            std::swap(r.frames[column*width+row],r.frames[column*width+destination]);
          r.offsets[displaced]=row+1;
          r.offsets[body]=destination+1;
        }
        ++destination;
      }
      charge(std::uint64_t(r.frame_depth)*r.frame_count);
    }
    // Stable packet-slot order preserves the producer summation order across
    // serialization-only permutations. Local ordered rows precede that node's
    // inherited edge, exactly as in C3-1 installation.
    std::size_t nr = 0;
    for (int body = 0; body < a.P; ++body) {
      charge();
      if (separate_memberships && (s.prospective_particles[body].record>=0) != (r.offsets[body]==1))
        reject(UpdateStatus::InvalidInput);
      r.offsets[body] = int(nr);
      bool local = false;
      const auto add = [&](int kind, int slot, int parent, std::uint64_t c,
                           std::uint64_t d, int source=-1, std::uint64_t remaining=0) {
        charge();
        if (nr == limits[Budget::LiveResponses])
          exhaust(Budget::LiveResponses, nr + 1, limits[Budget::LiveResponses]);
        r.influences[nr] = body;
        r.influences[a.R + nr] = slot;
        r.influences[2 * a.R + nr] = parent;
        r.influences[3 * a.R + nr] = kind;
        if (a.separates) {
          r.influences[response_source_column*a.R+nr]=source;
          r.weights[peer_mass_column*a.R+nr]=remaining;
        }
        r.weights[nr] = c;
        r.weights[a.R + nr++] = d;
      };
      for (int slot = 0; slot < a.H; ++slot) {
        charge();
        if (!r.plan[Present * a.H + slot])
          continue;
        if (a.distance) {
          const auto begin=config(CoverBegin,slot);
          for (int j=begin; j<begin+config(CoverCount,slot); ++j) {
            charge();
            const auto &receiving=r.exact[j];
            if (receiving.occurrence.record!=body) continue;
            const auto kind=receiving.denominator ? LiveResponseKind::Local
                                                : LiveResponseKind(r.coverage_sum[j]);
            int source=-1;
            std::uint64_t remaining=0;
            if (a.separates) {
              source=receiving.denominator ? body : r.recipient_sources[j];
              if (kind!=LiveResponseKind::PreferredPoint && kind!=LiveResponseKind::PinnedPoint)
                remaining=r.field_mass[slot]-receiving.count;
              r.coverage[a.U+j]=int(nr);
            }
            local=true;
            add(int(kind),slot,slot,receiving.count,s.prospective_source_masses[body],source,remaining);
          }
          continue;
        }
        if (spec.organizer_count || spec.recipient_count) {
          const auto begin = config(CoverBegin, slot);
          for (int j = begin + config(CoverCount, slot) - 1;
                   j >= begin && !r.exact[j].denominator; --j) {
            charge();
            const auto &recipient = r.exact[j];
            if (recipient.occurrence.record != body) continue;
            local = true;
            add(int(r.coverage_sum[j]), slot, slot, recipient.count, s.prospective_source_masses[body]);
          }
        }
        if (!config(ChildCount, slot))
          for (int j = config(SourceBegin, slot);
               j < config(SourceBegin, slot) + config(SourceCount, slot); ++j) {
            charge();
            if (r.sources[j] == body) {
              local = true;
              add(0, slot, slot, r.ratios[j], r.ratios[a.S + j]);
            }
          }
        if (config(Parent, slot) >= 0)
          for (int j = config(CoverBegin, slot);
               j < config(CoverBegin, slot) + config(CoverCount, slot); ++j) {
            charge();
            if (r.coverage[j] == body && r.exact[j].denominator)
              add(1, slot, config(Parent, slot), r.exact[j].count,
                  r.exact[j].denominator);
          }
      }
      if (scoped_responses)
        for (std::size_t logical=0; logical<spec.node_count; ++logical) {
          charge();
          const int branch = r.plan[LogicalOrder*a.H+logical];
          const auto &node = r.nodes[branch];
          for (std::size_t j=node.child_begin; j<node.child_begin+node.child_count; ++j) {
            charge();
            const int link = r.children[j];
            if (link >= 0 || r.sources[-1-link] != body) continue;
            const int source = -1-link;
            for (std::size_t k=0; k<logical; ++k) {
              charge();
              const int publisher = r.plan[LogicalOrder*a.H+k];
              const int begin = config(SourceBegin,publisher);
              if (source < begin || source-begin >= config(SourceCount,publisher)) continue;
              add(int(LiveResponseKind::ScopedInherited),publisher,branch,
                  r.ratios[source],r.ratios[a.S+source]);
              break;
            }
          }
        }
      r.offsets[a.P + body] = int(nr);
      if (s.prospective_particles[body].record >= 0 && !local)
        reject(UpdateStatus::InvalidInput);
      bool different =
          a.offsets[a.P + body] - a.offsets[body] != int(nr) - r.offsets[body];
      for (int j = r.offsets[body]; !different && j < int(nr); ++j) {
        charge();
        int old = a.offsets[body] + j - r.offsets[body];
        for (int k = 1; k < response_columns(a.separates); ++k)
          different |= a.influences[k * a.R + old] != r.influences[k * a.R + j];
        for (int k = 0; k < weight_columns(a.separates); ++k)
          different |= a.weights[k*a.R+old] != r.weights[k*a.R+j];
      }
      if (different) {
        changed = true;
        s.validation[a.P + a.G + body] |= 1;
      }
    }
    for (int slot = 0; slot < a.H; ++slot) {
      charge();
      bool present = r.plan[Present * a.H + slot],
           repair = r.plan[Repair * a.H + slot];
      bool old = a.inspection.nodes[slot].field.record >= 0 &&
                 a.inspection.nodes[slot].field.record < a.G &&
                 a.owners[a.inspection.nodes[slot].field.record] == slot;
      bool retired = old && (!present || r.plan[PriorSlot * a.H + slot] < 0);
      if (retired)
        changed = true;
      if (repair || retired) {
        if (old)
          for (int j = a.config(CoverBegin, slot);
               j < a.config(CoverBegin, slot) + a.config(CoverCount, slot);
               ++j) {
            charge();
            s.validation[a.P + a.G + a.coverage[j]] |= 1;
          }
        if (present)
          for (int j = config(CoverBegin, slot);
               j < config(CoverBegin, slot) + config(CoverCount, slot); ++j) {
            charge();
            s.validation[a.P + a.G + r.coverage[j]] |= 1;
          }
      }
      if (present && repair) {
        ++out.repair_fields;
        out.repair_visits +=
            1 + (config(ChildCount, slot) ? config(ChildCount, slot)
                                          : config(SourceCount, slot));
      }
    }
    // Both structural generations and both hierarchy descriptors coexist.
    std::uint64_t old_refs = a.responses + a.inspection.node_count + a.frame_count;
    for (std::size_t j = 0; j < a.inspection.node_count; ++j) {
      charge();
      int slot = a.inspection.order[j];
      old_refs += a.config(ChildCount, slot) + a.config(SourceCount, slot) +
                  a.config(CoverCount, slot);
    }
    std::uint64_t claims = 0;
    for (std::size_t j = 0; j < commands; ++j) {
      charge();
      claims += s.commands[j].operation == UpdateOp::DefineParticle ||
                s.commands[j].operation == UpdateOp::DefineField;
    }
    const auto peak = s.live.particles + s.live.fields + claims +
                      2 * std::max(s.live.edges, candidate.edges) +
                      2 * std::max(s.live.contacts, candidate.contacts) +
                      candidate.focus + old_refs + spec.node_count + ns + nl + nc +
                      nr + r.frame_count;
    r.reference_peak = peak;
    if (peak > limits[Budget::References])
      exhaust(Budget::References, peak, limits[Budget::References]);
    // Charge complete native candidate/copy/focus/U/commit/invalidation loops
    // before dispatch, including unchanged snapshots and unused slot cleanup.
    charge(refresh_native_work(a.H,spec.node_count,a.P,a.G) +
           8 * out.repair_visits + candidate.focus * 8);
    if (a.separates) charge(a.H+ns+nc);
    if (a.composed && a.frame_capacity) {
      r.outer_count = int(candidate.particles - r.frame_count);
      const auto width = std::size_t(a.frame_capacity);
      for (std::size_t row = 0; row < r.frame_count; ++row) {
        if (r.frames[FrameDepth * width + row] == 1 && r.frames[FramePinned * width + row])
          ++r.outer_count;
      }
      charge(2 * std::uint64_t(a.P) + 32 * (r.frame_count + std::uint64_t(r.outer_count)));
      charge(16*std::uint64_t(a.H));
      std::uint64_t search_steps=1;
      for (auto rows=r.frame_count;rows;rows>>=1) ++search_steps;
      const auto steps=2*(std::uint64_t(r.frame_depth)+1)*search_steps;
      // Sizing and reduction each read the source connectors. Peer
      // returns reuse that unit and walk the recipient's connector once.
      const auto source_pass = out.repair_visits + (a.separates ? ns : 0);
      const auto paths = 2 * source_pass + (a.separates ? nc : 0);
      charge(source_pass * 8);
      charge(paths > UINT64_MAX/steps ? UINT64_MAX : paths*steps);
      std::uint64_t outer_steps = 1;
      for (int rows = r.outer_count; rows; rows >>= 1) ++outer_steps;
      // The live seed also resolves the sparse outer placements.
      if (a.separates) charge(4 * outer_steps * (2 * std::uint64_t(ns) + nc));
    }
    r.count = spec.node_count;
    r.responses = nr;
    r.scoped_nibble_rows = spec.scoped_nibble_rows;
    r.relative_starts = spec.relative_starts;
    out.hierarchy_nodes = r.count;
    out.responses = nr;
    out.structural_visits = work;
    return changed ? UpdateStatus::Ok : UpdateStatus::NoChange;
  } catch (const RefreshReject &e) {
    out.failure = e.failure;
    out.structural_visits = work;
    return e.status;
  }
}

UpdateStatus LiveHierarchy::stage_refresh(UpdateResult &out) {
  auto &a = *impl_;
  auto &r = *a.refresh;
  auto &s = *a.h.prepared_;
  if (a.spatial) {
    try {
      out.failure = a.spatial->reserve(s, r.outer_count);
    } catch (const HostAllocationError &error) {
      out.failure = error.failure;
    }
    if (out.failure.exhausted()) return UpdateStatus::CapacityExhausted;
  }
  const auto upload = [&](int index, const auto &values) {
    auto bytes = values.size() * sizeof(values[0]);
    engine::upload(*r.arrays[index], values.data(), bytes);
    out.upload_bytes += bytes;
  };
  upload(3, r.cfg);
  upload(4, r.children);
  upload(5, r.sources);
  upload(6, r.ratios);
  upload(7, r.masks);
  upload(8, r.plan);
  if (r.frame_candidates && r.frame_count) {
    const auto bytes=r.frames.size()*sizeof(int);
    engine::upload(*r.frame_candidates,r.frames.data(),bytes);
    out.upload_bytes+=bytes;
  }
  a.launch_refresh(false);
  a.h.runtime_->synchronize();
  ++out.synchronizations;
  engine::readback(*s.candidate_status_array, s.candidate_status.data(),
                   sizeof(s.candidate_status));
  out.readback_bytes += sizeof(s.candidate_status);
  return s.candidate_status[0] ? UpdateStatus::InvalidNumerics : UpdateStatus::Ok;
}

void LiveHierarchy::commit_refresh(UpdateResult &out) {
  auto &a = *impl_;
  auto &r = *a.refresh;
  auto &s = *a.h.prepared_;
  // Claims have succeeded. Convert structural scratch names to actual native
  // records without reading/writing survivors' numerical host staging.
  std::fill(a.movement.begin(), a.movement.end(), 0);
  for (std::size_t logical = 0; logical < r.count; ++logical) {
    int slot = r.plan[LogicalOrder * a.H + logical];
    int &field = r.cfg[Field * a.H + slot];
    const int destination = s.destinations[a.P + field];
    a.movement[destination] = r.movement[field];
    field = destination;
  }
  for (std::size_t logical = 0; logical < r.count; ++logical) {
    int slot = r.plan[LogicalOrder * a.H + logical];
    for (int j = r.cfg[SourceBegin * a.H + slot];
         j < r.cfg[SourceBegin * a.H + slot] + r.cfg[SourceCount * a.H + slot];
         ++j)
      r.sources[j] = s.destinations[r.sources[j]];
    for (int j = r.cfg[CoverBegin * a.H + slot];
         j < r.cfg[CoverBegin * a.H + slot] + r.cfg[CoverCount * a.H + slot];
         ++j)
      r.coverage[j] = s.destinations[r.coverage[j]];
  }
  // Rebuild the field-owner map in actual record order.
  std::fill(r.owners.begin(), r.owners.end(), -1);
  for (std::size_t logical = 0; logical < r.count; ++logical) {
    int slot = r.plan[LogicalOrder * a.H + logical],
        field = r.cfg[Field * a.H + slot];
    r.owners[field] = slot;
  }
  // The response list remains grouped in scratch body order; offsets remap
  // each span independently, preserving its exact summation order.
  std::fill(a.offsets.begin(), a.offsets.end(), 0);
  for (int body = 0; body < a.P; ++body) {
    int target = s.destinations[body];
    if (s.validation[body] <= 0)
      continue;
    a.offsets[target] = r.offsets[body];
    a.offsets[a.P + target] = r.offsets[a.P + body];
  }
  for (std::size_t j = 0; j < r.responses; ++j) {
    r.influences[j] = s.destinations[r.influences[j]];
    if (a.separates) {
      auto &source=r.influences[response_source_column*a.R+j];
      source=s.destinations[source];
    }
  }
  const auto publish = [&](int index, const auto &values) {
    auto bytes = values.size() * sizeof(values[0]);
    engine::upload(*a.arrays[index], values.data(), bytes);
    out.upload_bytes += bytes;
  };
  const auto copy = [&](int staged, int live, const auto &values) {
    const auto &source = *r.arrays[staged];
    const auto &target = *a.arrays[live];
    const auto from = source.get_device_allocation();
    const auto to = target.get_device_allocation();
    const auto bytes = values.size() * sizeof(values[0]);
    if (!from.device || from.device != to.device || from == to ||
        source.dtype != target.dtype || source.shape != target.shape ||
        bytes != source.get_nelement() * source.get_element_size() ||
        bytes != target.get_nelement() * target.get_element_size())
      throw std::logic_error("incompatible refresh metadata destination");
    // Both staged kernels keep these inputs read-only. Copy the entire reserved
    // extent, including padding, into the same live allocations/bindings.
    from.device->memcpy_internal(to.get_ptr(), from.get_ptr(), bytes);
    out.native_copy_bytes += bytes;
  };
  publish(2, r.cfg);
  copy(4, 3, r.children);
  publish(4, r.sources);
  copy(6, 5, r.ratios);
  copy(7, 6, r.masks);
  publish(9, r.coverage);
  publish(10, r.influences);
  publish(11, r.weights);
  publish(12, a.offsets);
  publish(17, a.movement);
  publish(18, r.owners);
  if (r.frame_count) {
    // The response spans have been remapped. Reuse their scratch to write
    // the compact frame table in native record order after the new claims.
    const auto width = std::size_t(a.frame_capacity);
    std::fill_n(r.offsets.begin(), a.P, 0);
    for (std::size_t row = 0; row < r.frame_count; ++row)
      r.offsets[s.destinations[r.frames[FrameMember * width + row]]] = int(row + 1);
    std::size_t destination = 0;
    for (int body = 0; body < a.P; ++body) {
      const int row = r.offsets[body] - 1;
      if (row < 0) continue;
      a.frames[FrameMember * width + destination] = body;
      a.frames[FrameParent * width + destination] = s.destinations[r.frames[FrameParent * width + row]];
      a.frames[FramePacket * width + destination] = r.frames[FramePacket * width + row];
      a.frames[FrameDepth * width + destination] = r.frames[FrameDepth * width + row];
      a.frames[FramePinned * width + destination] = r.frames[FramePinned * width + row];
      ++destination;
    }
    const auto bytes = a.frames.size() * sizeof(int);
    engine::upload(*a.frame_array, a.frames.data(), bytes);
    out.upload_bytes += bytes;
  }
  a.launch_refresh(true);
  if (a.spatial) {
    // Use scratch body names until claims are installed. The installed frame
    // ledger and the spatial rows both end up sorted by actual native record.
    std::fill_n(r.offsets.begin(), a.P, 0);
    for (int body = 0; body < a.P; ++body)
      if (s.validation[body] > 0) r.offsets[s.destinations[body]] = 1;
    const auto width = std::size_t(a.frame_capacity);
    a.spatial->clear_records();
    std::size_t row = 0;
    for (int body = 0; body < a.P; ++body) {
      if (row < r.frame_count && a.frames[row] == body) {
        if (a.frames[FrameDepth * width + row] == 1 && a.frames[FramePinned * width + row])
          a.spatial->add_record(body, kLocalX);
        ++row;
      } else if (r.offsets[body]) {
        a.spatial->add_record(body, kPosX);
      }
    }
    if (a.spatial->count() != r.outer_count)
      throw std::logic_error("admitted outer anchors differ from the prepared count");
    out.upload_bytes += a.spatial->install_records();
    a.build_spatial(int(r.frame_count));
  }
  if (a.separates) {
    a.seed_peer_points();
    out.readback_bytes += Counts*sizeof(std::int64_t);
  } else {
    a.h.runtime_->synchronize();
  }
  ++out.synchronizations;
}

void LiveHierarchy::finish_refresh(std::uint64_t generation) {
  auto &a = *impl_;
  auto &r = *a.refresh;
  auto &s = *a.h.prepared_;
  a.cfg.swap(r.cfg);
  a.children.swap(r.children);
  a.sources.swap(r.sources);
  a.ratios.swap(r.ratios);
  a.masks.swap(r.masks);
  a.coverage.swap(r.coverage);
  a.influences.swap(r.influences);
  a.weights.swap(r.weights);
  a.owners.swap(r.owners);
  std::fill(a.inspection.fields.begin(), a.inspection.fields.end(), -1);
  std::fill(a.inspection.nodes.begin(), a.inspection.nodes.end(),
            CascadeNode{});
  a.references = r.responses + r.count + r.frame_count;
  a.frame_count = r.frame_count;
  a.frame_depth = r.frame_depth;
  for (std::size_t logical = 0; logical < r.count; ++logical) {
    int slot = r.plan[LogicalOrder * a.H + logical],
        field = a.config(Field, slot);
    a.references += a.config(ChildCount, slot) + a.config(SourceCount, slot) +
                    a.config(CoverCount, slot);
    a.inspection.order[logical] = slot;
    a.inspection.nodes[slot] = r.nodes[slot];
    a.inspection.nodes[slot].field = s.field_headers[field];
    a.inspection.fields[slot] = field;
    for (int j = a.config(SourceBegin, slot);
         j < a.config(SourceBegin, slot) + a.config(SourceCount, slot); ++j)
      r.source_headers[j].generation = generation;
  }
  a.source_headers.swap(r.source_headers);
  a.responses = r.responses;
  a.inspection.node_count = r.count;
  a.nodes = r.count;
  a.generation = generation;
  a.bound = true;
  a.scoped_nibble_rows = r.scoped_nibble_rows;
  s.geometry_valid = false;
}
