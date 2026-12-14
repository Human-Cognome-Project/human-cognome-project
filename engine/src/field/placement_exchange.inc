// D7 outgoing-state reduction. No live writers, claims or publication.
void Placement::build_exchange_balance() {
  IRBuilder b;
  auto *rows = b.create_ndarray_arg_load({0}, PrimitiveType::f64, 2, 0),
       *requests = b.create_ndarray_arg_load({1}, PrimitiveType::f64, 2, 0),
       *state = b.create_ndarray_arg_load({2}, PrimitiveType::f64, 1, 0),
       *report = b.create_ndarray_arg_load({3}, PrimitiveType::f64, 1, 0);
  auto *number = b.create_arg_load({4}, PrimitiveType::i32, false, 0);
  auto *status = b.create_local_var(PrimitiveType::i32);
  b.create_local_store(status, b.get_int32(0));
  placement::Math m(b, status);
  const auto read = [&](ArgLoadStmt *a, int k) {
    return b.create_global_load(b.create_external_ptr(a, {b.get_int32(k)}));
  };
  const auto write = [&](int k, Stmt *v) {
    b.create_global_store(b.create_external_ptr(report, {b.get_int32(k)}), v);
  };
  for (int k = 6; k < 32; ++k) write(k, m.f(0));
  m.invalid(b.create_cmp_ne(read(state, 7), m.f(0)));
  std::array<AllocaStmt *, 10> sum;
  for (auto &v : sum) {
    v = b.create_local_var(PrimitiveType::f64);
    b.create_local_store(v, m.f(0));
  }
  auto *begin = b.create_arg_load({6}, PrimitiveType::i32, false, 0);
  auto *loop = b.create_range_for(begin, b.create_add(begin, number), false, 1, 0, true);
  {
    auto guard = b.get_loop_guard(loop);
    auto *rank = b.get_loop_index(loop);
    auto *command = b.create_cast(b.create_global_load(b.create_external_ptr(requests,
        {b.get_int32(2), rank})), PrimitiveType::i32);
    const auto value = [&](int k) {
      return b.create_global_load(b.create_external_ptr(rows, {b.get_int32(k), command}));
    };
    const auto accumulate = [&](int k, Stmt *v) {
      b.create_local_store(sum[k], b.create_add(b.create_local_load(sum[k]), v));
    };
    auto *mass = m.checked(value(kMass), 0, 53);
    m.invalid(b.create_cmp_le(mass, m.f(0)));
    m.invalid(b.create_cmp_ne(mass, b.create_global_load(b.create_external_ptr(requests,
        {b.get_int32(0), rank}))));
    accumulate(0, mass);
    for (int k = 0; k < 3; ++k) {
      auto *x = m.checked(value(kPosX + k), -256, 128);
      auto *v = m.checked(value(kVelX + k), -768, 288);
      m.invalid(b.create_cmp_ne(v, read(state, 3 + k)));
      accumulate(1 + k, b.create_mul(mass, x));
      accumulate(4 + k, b.create_mul(mass, v));
      accumulate(7 + k, b.create_mul(mass, b.create_abs(v)));
    }
  }
  auto *mass = b.create_local_load(sum[0]);
  m.invalid(b.create_cmp_le(mass, m.f(0)));
  m.invalid(b.create_cmp_ne(mass, read(state, 6)));
  write(6, mass);
  auto *denominator = b.create_select(b.create_cmp_gt(mass, m.f(0)), mass, m.f(1));
  auto *terms = b.create_add(b.create_add(b.create_cast(number, PrimitiveType::f64),
      b.create_cast(b.create_arg_load({5}, PrimitiveType::i32, false, 0), PrimitiveType::f64)), m.f(4));
  auto *factor = b.create_mul(terms, m.f(0x1p-49)); // 16*(P+N+4)*u, u=2^-53.
  for (int k = 0; k < 3; ++k) {
    auto *centre = b.create_div(b.create_local_load(sum[1 + k]), denominator);
    auto *offset = b.create_sub(centre, read(state, k));
    auto *momentum = b.create_local_load(sum[4 + k]);
    auto *old = read(report, k);
    auto *difference = b.create_sub(momentum, old);
    auto *scale = b.create_add(b.create_add(read(report, 3 + k),
        b.create_local_load(sum[7 + k])), b.create_add(b.create_abs(old), b.create_abs(momentum)));
    auto *tolerance = b.create_mul(factor, scale);
    for (auto *v : std::array<Stmt *, 5>{centre, offset, momentum, difference, tolerance})
      m.invalid(b.create_logical_not(m.supported(v, -900, 400)));
    m.invalid(b.create_cmp_gt(b.create_abs(difference), tolerance));
    write(7 + k, centre);
    write(10 + k, offset);
    write(13 + k, momentum);
    write(16 + k, difference);
    write(19 + k, tolerance);
  }
  write(22, b.create_cast(b.create_local_load(status), PrimitiveType::f64));
  exchange_balance_kernel_ = engine::CompiledKernel(*h_.runtime_, "placement_exchange_balance",
      b.extract_ir(), {Param::array(PrimitiveType::f64, 2), Param::array(PrimitiveType::f64, 2),
                       Param::array(PrimitiveType::f64), Param::array(PrimitiveType::f64),
                       Param::scalar(PrimitiveType::i32), Param::scalar(PrimitiveType::i32),
                       Param::scalar(PrimitiveType::i32)},
      engine::MathMode::Strict);
}

void Placement::balance_exchange(int bodies, int begin) {
  auto call = exchange_balance_kernel_.invocation(true);
  auto &c = call.get();
  if (!c.prepared) {
    c.set_arg_ndarray({0}, *h_.prepared_->new_rows_array);
    c.set_arg_ndarray({1}, *requests_);
    c.set_arg_ndarray({2}, *exchange_state_);
    c.set_arg_ndarray({3}, *exchange_balance_);
  }
  engine::argument_int(c, 4, bodies);
  engine::argument_int(c, 5, h_.particles_);
  engine::argument_int(c, 6, begin);
  exchange_balance_kernel_.launch(c);
}

namespace {
using ExchangeMoments = std::array<AllocaStmt *,7>;

ExchangeMoments exchange_moments(IRBuilder &b,placement::Math &math) {
  ExchangeMoments sum;
  for (auto &value : sum) {
    value=b.create_local_var(PrimitiveType::f64);
    b.create_local_store(value,math.f(0));
  }
  return sum;
}

void accumulate_exchange(IRBuilder &b,placement::Math &math,const ExchangeMoments &sum,
    ArgLoadStmt *body,Stmt *row,Stmt *mass,const std::array<AllocaStmt *,3> *magnitude=nullptr,
    int components=6) {
  b.create_local_store(sum[6],b.create_add(b.create_local_load(sum[6]),mass));
  for (int k=0;k<components;++k) {
    const int column=k<3 ? kPosX+k : kVelX+k-3;
    auto *value=math.checked(b.create_cast(b.create_global_load(b.create_external_ptr(body,{b.get_int32(column),row})),PrimitiveType::f64),
                             -256,128);
    b.create_local_store(sum[k],b.create_add(b.create_local_load(sum[k]),b.create_mul(mass,value)));
    if (magnitude && k>=3) {
      auto *absolute=(*magnitude)[k-3];
      b.create_local_store(absolute,b.create_add(b.create_local_load(absolute),
                                                b.create_mul(mass,b.create_abs(value))));
    }
  }
}

std::array<Stmt *,7> finish_exchange(IRBuilder &b,placement::Math &math,const ExchangeMoments &sum) {
  std::array<Stmt *,7> state;
  auto *mass=b.create_local_load(sum[6]);
  math.invalid(b.create_cmp_le(mass,math.f(0)));
  auto *denominator=b.create_select(b.create_cmp_gt(mass,math.f(0)),mass,math.f(1));
  for (int k=0;k<7;++k) {
    state[k]=k==6 ? static_cast<Stmt *>(mass) : b.create_div(b.create_local_load(sum[k]),denominator);
    // Bounded operands keep the reduction out of the FTZ domain.
    math.invalid(b.create_logical_not(math.supported(state[k],-768,288)));
  }
  return state;
}
}

void Placement::build_exchange() {
  IRBuilder b;
  auto *body = b.create_ndarray_arg_load({0}, h_.real_type(), 2, 0),
       *selected = b.create_ndarray_arg_load({1}, PrimitiveType::i32, 1, 0),
       *output = b.create_ndarray_arg_load({2}, PrimitiveType::f64, 1, 0),
       *balance = b.create_ndarray_arg_load({4}, PrimitiveType::f64, 1, 0);
  auto *source = b.create_ndarray_arg_load({5}, PrimitiveType::u64, 1, 0);
  auto *status = b.create_local_var(PrimitiveType::i32);
  b.create_local_store(status, b.get_int32(0));
  placement::Math m(b, status);
  const auto sum=exchange_moments(b,m);
  std::array<AllocaStmt *, 3> magnitude;
  for (auto &v : magnitude) {
    v = b.create_local_var(PrimitiveType::f64);
    b.create_local_store(v, m.f(0));
  }
  // Canonical physical-record order, independent of caller handle order.
  auto *loop = b.create_range_for(b.get_int32(0),
      b.create_arg_load({3}, PrimitiveType::i32, false, 0), false, 1, 0, true);
  {
    auto guard = b.get_loop_guard(loop);
    auto *row = b.get_loop_index(loop);
    auto chosen = b.get_if_guard(b.create_if(b.create_cmp_ne(
        b.create_global_load(b.create_external_ptr(selected, {row})), b.get_int32(0))), true);
    const auto value = [&](int k) {
      return b.create_cast(b.create_global_load(b.create_external_ptr(body, {b.get_int32(k), row})), PrimitiveType::f64);
    };
    auto *mass = m.checked(value(kMass), -128, 128);
    m.invalid(b.create_cmp_le(mass, m.f(0)));
    {
      auto reconcile = b.get_if_guard(b.create_if(
          b.create_arg_load({6}, PrimitiveType::i32, false, 0)), true);
      auto *expected = b.create_global_load(b.create_external_ptr(source, {row}));
      m.invalid(b.create_cmp_ne(mass, b.create_cast(expected, PrimitiveType::f64)));
    }
    accumulate_exchange(b,m,sum,body,row,mass,&magnitude);
  }
  const auto state=finish_exchange(b,m,sum);
  for (int k=0;k<7;++k)
    b.create_global_store(b.create_external_ptr(output,{b.get_int32(k)}),state[k]);
  b.create_global_store(b.create_external_ptr(output, {b.get_int32(7)}),
      b.create_cast(b.create_local_load(status), PrimitiveType::f64));
  for (int k = 0; k < 3; ++k) {
    b.create_global_store(b.create_external_ptr(balance, {b.get_int32(k)}), b.create_local_load(sum[3 + k]));
    b.create_global_store(b.create_external_ptr(balance, {b.get_int32(3 + k)}), b.create_local_load(magnitude[k]));
  }
  exchange_reduce_ = engine::CompiledKernel(*h_.runtime_,
      h_.profile_.retained_float() ? "placement_exchange_state_f32" : "placement_exchange_state",
      b.extract_ir(), {Param::array(h_.real_type(), 2), Param::array(PrimitiveType::i32),
                       Param::array(PrimitiveType::f64), Param::scalar(PrimitiveType::i32),
                       Param::array(PrimitiveType::f64), Param::array(PrimitiveType::u64),
                       Param::scalar(PrimitiveType::i32)},
      engine::MathMode::Strict);
  IRBuilder target;
  auto *target_state = target.create_ndarray_arg_load({0}, PrimitiveType::f64, 1, 0),
       *focal = target.create_ndarray_arg_load({1}, PrimitiveType::f64, 1, 0);
  for (int k = 0; k < 4; ++k)
    target.create_global_store(target.create_external_ptr(focal, {target.get_int32(k)}),
        target.create_global_load(target.create_external_ptr(target_state,
            {target.get_int32(k == 3 ? 6 : k)})));
  auto *requests = target.create_ndarray_arg_load({2}, PrimitiveType::f64, 2, 0);
  auto *copy_loop = target.create_range_for(target.create_arg_load({3}, PrimitiveType::i32, false, 0),
      target.create_arg_load({4}, PrimitiveType::i32, false, 0), false, h_.runtime_->cpu_threads());
  {
    auto guard = target.get_loop_guard(copy_loop);
    for (int k = 0; k < 6; ++k)
      target.create_global_store(target.create_external_ptr(requests,
          {target.get_int32(3+k),target.get_loop_index(copy_loop)}),
          target.create_global_load(target.create_external_ptr(target_state,{target.get_int32(k)})));
  }
  exchange_target_ = engine::CompiledKernel(*h_.runtime_, "placement_exchange_target",
      target.extract_ir(), {Param::array(PrimitiveType::f64), Param::array(PrimitiveType::f64),
        Param::array(PrimitiveType::f64,2),Param::scalar(PrimitiveType::i32),Param::scalar(PrimitiveType::i32)},
      engine::MathMode::Strict);
}

void Placement::target_exchange(int begin, int end) {
  auto call = exchange_target_.invocation(true);
  auto &c = call.get();
  if (!c.prepared) {
    c.set_arg_ndarray({0}, *exchange_state_);
    c.set_arg_ndarray({1}, *focal_);
    c.set_arg_ndarray({2}, *requests_);
  }
  engine::argument_int(c, 3, begin);
  engine::argument_int(c, 4, end);
  exchange_target_.launch(c);
}

void Placement::build_point_exchange() {
  IRBuilder b;
  const bool point=h_.prepared_->capacity.direct_targets();
  const bool scoped=h_.prepared_->capacity.composed_objects();
  const int components=point ? 3 : 6;
  const auto output_type=point ? h_.real_type() : PrimitiveType::f64;
  auto *bodies=b.create_ndarray_arg_load({0},h_.real_type(),2,0);
  auto *rows=b.create_ndarray_arg_load({1},PrimitiveType::u64,2,0);
  auto *requests=b.create_ndarray_arg_load({2},output_type,2,0);
  auto *counters=b.create_ndarray_arg_load({3},PrimitiveType::u64,1,0);
  auto *group_count=b.create_arg_load({4},PrimitiveType::i32,false,0);
  auto *branch_anchor=b.create_arg_load({5},PrimitiveType::i32,false,0);
  const auto counter=[&](int i) { return b.create_external_ptr(counters,{b.get_int32(i)}); };
  const auto input=[&](int column,Stmt *index) {
    return b.create_global_load(b.create_external_ptr(rows,{b.get_int32(column),index}));
  };
  for (int i=0;i<2;++i)
    b.create_global_store(counter(i),b.create_cast(b.get_int32(0),PrimitiveType::u64));
  auto *groups=b.create_range_for(b.get_int32(0),group_count,false,h_.runtime_->cpu_threads());
  {
    auto guard=b.get_loop_guard(groups);
    auto *group=b.get_loop_index(groups);
    auto *next=b.create_add(group,b.get_int32(1));
    auto *first=b.create_cast(input(2,group),PrimitiveType::i32);
    auto *end=b.create_cast(input(2,next),PrimitiveType::i32);
    auto *status=b.create_local_var(PrimitiveType::i32);
    b.create_local_store(status,b.get_int32(0));
    placement::Math math(b,status);
    const auto sum=exchange_moments(b,math);
    std::array<AllocaStmt *,3> local_sum{};
    AllocaStmt *local{};
    if (scoped) {
      local=b.create_local_var(PrimitiveType::f32);
      b.create_local_store(local,b.get_float32(0));
      for (auto &term : local_sum) {
        term=b.create_local_var(PrimitiveType::f64);
        b.create_local_store(term,math.f(0));
      }
    }
    auto *outgoing=b.create_range_for(first,end,false,1,0,true);
    {
      auto group_guard=b.get_loop_guard(outgoing);
      auto *i=b.get_loop_index(outgoing);
      auto *row=b.create_cast(input(0,i),PrimitiveType::i32);
      auto *exact=b.create_cast(input(1,i),PrimitiveType::f64);
      if (point) {
        accumulate_exchange(b,math,sum,bodies,row,exact,nullptr,components);
        if (scoped) {
          const auto part=[&](int column) {
            return b.create_global_load(b.create_external_ptr(bodies,{b.get_int32(column),row}));
          };
          b.create_local_store(local,b.create_add(b.create_local_load(local),part(kLocalPosition)));
          for (int k=0;k<3;++k)
            b.create_local_store(local_sum[k],b.create_add(b.create_local_load(local_sum[k]),
                b.create_mul(exact,b.create_cast(part(kLocalX+k),PrimitiveType::f64))));
        }
      } else {
        auto *mass=math.checked(b.create_cast(b.create_global_load(
            b.create_external_ptr(bodies,{b.get_int32(kMass),row})),PrimitiveType::f64),-128,128);
        math.invalid(b.create_cmp_le(mass,math.f(0)));
        auto *represented=b.create_cast(b.create_cast(exact,h_.real_type()),PrimitiveType::f64);
        math.invalid(b.create_select(branch_anchor,b.create_cmp_lt(mass,represented),
                                     b.create_cmp_ne(mass,exact)));
        accumulate_exchange(b,math,sum,bodies,row,b.create_select(branch_anchor,exact,mass));
      }
    }
    const auto state=finish_exchange(b,math,sum);
    b.create_atomic_or(counter(0),b.create_cast(b.create_local_load(status),PrimitiveType::u64));
    b.create_atomic_add(counter(1),b.create_cast(b.create_sub(end,first),PrimitiveType::u64));
    auto *incoming=b.create_range_for(b.create_cast(input(3,group),PrimitiveType::i32),
                                      b.create_cast(input(3,next),PrimitiveType::i32),false,1,0,true);
    {
      auto group_guard=b.get_loop_guard(incoming);
      auto *rank=b.get_loop_index(incoming);
      const auto write_start = [&] {
        const auto direct=b.create_if(b.create_logical_and(branch_anchor,
            b.create_cmp_eq(b.create_sub(end,first),b.get_int32(1))));
        for (bool copy : {true,false}) {
          auto use=b.get_if_guard(direct,copy);
          auto *row=copy ? b.create_cast(input(0,first),PrimitiveType::i32) : nullptr;
          for (int k=0;k<components;++k) {
            auto *value=copy ? b.create_cast(b.create_global_load(
                b.create_external_ptr(bodies,{b.get_int32(kPosX+k),row})),PrimitiveType::f64) : state[k];
            if (point)
              b.create_global_store(b.create_external_ptr(requests,{rank,b.get_int32(k)}),
                                    b.create_cast(value,output_type));
            else
              b.create_global_store(b.create_external_ptr(requests,{b.get_int32(3+k),rank}),value);
          }
        }
        if (scoped) {
          auto *count=b.create_local_load(sum[6]);
          for (int k=0;k<3;++k)
            b.create_global_store(b.create_external_ptr(requests,{rank,b.get_int32(kLocalX+k)}),
                b.create_cast(b.create_div(b.create_local_load(local_sum[k]),count),output_type));
          b.create_global_store(b.create_external_ptr(requests,{rank,b.get_int32(kLocalPosition)}),
              b.create_cast(b.create_cmp_gt(b.create_local_load(local),b.get_float32(0)),output_type));
        }
      };
      if (scoped) {
        auto *restored=b.create_global_load(
            b.create_external_ptr(requests,{rank,b.get_int32(kLocalPosition)}));
        auto fresh=b.get_if_guard(b.create_if(b.create_cmp_eq(restored,b.get_float32(0))),true);
        write_start();
      } else {
        write_start();
      }
    }
  }
  point_exchange_=engine::CompiledKernel(*h_.runtime_,
      point ? (h_.profile_.wide() ? "point_exchange_xyz_f64" : "point_exchange_xyz_f32")
            : "placement_point_exchange",
      b.extract_ir(),
      {Param::array(h_.real_type(),2),Param::array(PrimitiveType::u64,2),
       Param::array(output_type,2),Param::array(PrimitiveType::u64),
       Param::scalar(PrimitiveType::i32),Param::scalar(PrimitiveType::i32)},
      engine::MathMode::Strict);
}

void Placement::reduce_point_exchange(int groups, bool branch_anchor) {
  auto call=point_exchange_.invocation(true);
  auto &c=call.get();
  if (!c.prepared) {
    h_.bind(c,0,h_.particle_array_.get(),h_.particle_values_,
            {h_.particle_components(),std::max(h_.particles_,1)});
    c.set_arg_ndarray({1},*point_exchange_rows_);
    const auto &s=*h_.prepared_;
    c.set_arg_ndarray({2},s.capacity.direct_targets() ? *s.new_rows_array : *requests_);
    c.set_arg_ndarray({3},*counts_);
  }
  engine::argument_int(c,4,groups);
  engine::argument_int(c,5,branch_anchor);
  point_exchange_.launch(c);
}

PlacementResult Placement::stage_exchange(std::uint64_t expected,
    const UpdateCommand *commands, std::size_t command_count,
    const PlacementIntrinsic *inputs, std::size_t body_count,
    const engine::RecordHandle *outgoing, std::size_t outgoing_count,
    std::uint64_t work, std::uint64_t cells,
    const PlacementExchangeGroup *groups, std::size_t group_count, const std::uint64_t *transfer_counts,
    const ScopedStart *scoped_starts) {
  if (h_.prepared_->capacity.independent_fields())
    return stage_point_exchange(expected,commands,command_count,inputs,body_count,
                                outgoing,outgoing_count,work,groups,group_count,transfer_counts,scoped_starts);
  if (!outgoing || !outgoing_count) {
    PlacementResult result;
    result.status = PlacementStatus::InvalidInput;
    result.generation = h_.prepared_->generation;
    return result;
  }
  return attempt(expected, commands, command_count, inputs, body_count, work, cells,
                 false, false, nullptr, 0, outgoing, outgoing_count, groups, group_count);
}

PlacementResult Placement::stage_point_exchange(std::uint64_t expected,
    const UpdateCommand *commands, std::size_t count, const PlacementIntrinsic *inputs,
    std::size_t bodies, const engine::RecordHandle *outgoing, std::size_t outgoing_count,
    std::uint64_t work, const PlacementExchangeGroup *groups, std::size_t group_count,
    const std::uint64_t *transfer_counts, const ScopedStart *scoped_starts) {
  auto &s=*h_.prepared_;
  const auto &limits=s.capacity.limits();
  const bool branch_anchor=transfer_counts!=nullptr;
  const bool point=s.capacity.direct_targets();
  PlacementResult out;
  out.generation=s.generation;
  if (!h_.ready_) return out;
  if (expected!=s.generation) { out.status=PlacementStatus::Stale;return out; }
  if (std::fegetround()!=FE_TONEAREST) { out.status=PlacementStatus::Unsupported;return out; }
  out.status=PlacementStatus::InvalidInput;
  if (!commands || !inputs || !outgoing || !groups || !group_count ||
      group_count>bodies || group_count>outgoing_count || bodies>count ||
      (!branch_anchor && outgoing_count!=s.live.particles)) return out;
  const auto exhaust=[&](Budget budget,std::uint64_t required,std::uint64_t allowed) {
    out.status=PlacementStatus::CapacityExhausted;
    out.failure={budget,required,allowed};
    return out;
  };
  if (count>limits[Budget::Batch]) return exhaust(Budget::Batch,count,limits[Budget::Batch]);
  std::size_t fresh=0;
  constexpr auto exact_double_limit=UINT64_C(1)<<53;
  for (std::size_t i=0;i<bodies;++i) {
    const auto &in=inputs[i];
    const auto op=commands[i].operation;
    if (in.command!=i || in.order!=i ||
        (op!=UpdateOp::DefineParticle && !(branch_anchor && op==UpdateOp::ReweightParticle)) ||
        (!point && (!in.geometry.complete || !in.geometry.definition ||
                    !in.geometry.revision || !radius_supported(in.radius))) ||
        !commands[i].exact_mass || !*commands[i].exact_mass ||
        (!branch_anchor && *commands[i].exact_mass>exact_double_limit) ||
        in.mass!=double(*commands[i].exact_mass)) return out;
    fresh+=op==UpdateOp::DefineParticle;
  }
  if (s.live.particles+fresh>limits[Budget::Particles])
    return exhaust(Budget::Particles,s.live.particles+fresh,limits[Budget::Particles]);
  // Each recipient can use a subset of a source claim. Page the groups
  // through the reserved native input when a donor supplies several groups.
  const auto row_limit=std::size_t(h_.particles_);
  std::size_t old_end=0,new_end=0,page_count=1,page_rows=0;
  for (std::size_t i=0;i<group_count;++i) {
    const auto &group=groups[i];
    if (group.outgoing_begin!=old_end || group.incoming_begin!=new_end ||
        !group.outgoing_count || !group.incoming_count ||
        (branch_anchor && group.incoming_count!=1) ||
        group.outgoing_count>row_limit || group.outgoing_count>outgoing_count-old_end ||
        group.incoming_count>bodies-new_end) return out;
    if (group.outgoing_count>row_limit-page_rows) {
      ++page_count;
      page_rows=0;
    }
    page_rows+=group.outgoing_count;
    old_end+=group.outgoing_count;
    new_end+=group.incoming_count;
  }
  if (old_end!=outgoing_count || new_end!=bodies) return out;
  if (work==UINT64_MAX) work=limits[Budget::PlacementWork];
  std::uint64_t sort_width=0;
  for (auto width=std::min(outgoing_count,row_limit); width>1; width>>=1) ++sort_width;
  const auto required=(point ? h_.particle_components()*bodies : s.new_row_values.size())+request_values_.size()+
      page_count*point_exchange_values_.size()+keep_values_.size()+
      8*count+(64+4*sort_width)*outgoing_count+64*(bodies+group_count);
  if (work>limits[Budget::PlacementWork] || required>work)
    return exhaust(Budget::PlacementWork,std::max(work,required),std::min(work,limits[Budget::PlacementWork]));
  out.work=required;

  std::fill(keep_values_.begin(),keep_values_.end(),0);
  std::uint64_t total_mass=0;
  for (std::size_t i=0;i<group_count;++i) {
    const auto &group=groups[i];
    std::uint64_t old_mass=0;
    auto new_mass=branch_anchor ? *commands[group.incoming_begin].exact_mass : std::uint64_t{0};
    for (auto j=group.outgoing_begin;j<group.outgoing_begin+group.outgoing_count;++j) {
      const auto &claim=outgoing[j];
      const auto row=claim.record;
      if (row<0 || row>=h_.particles_ || !claim.context || !same_handle(claim,s.particle_headers[row])) {
        out.status=PlacementStatus::Stale;
        return out;
      }
      const int marker=branch_anchor ? int(i)+1 : 1;
      if (keep_values_[row]==marker) return out;
      keep_values_[row]=marker;
      const auto mass=s.source_masses[row];
      if (branch_anchor) {
        const auto share=transfer_counts[j];
        if (!share || share>mass || share>new_mass-old_mass) return out;
        old_mass+=share;
      } else {
        if (!mass || mass>exact_double_limit-total_mass) {
          out.status=PlacementStatus::Unsupported;
          return out;
        }
        total_mass+=mass;
        old_mass+=mass;
      }
    }
    for (auto j=group.incoming_begin;!branch_anchor && j<group.incoming_begin+group.incoming_count;++j) {
      const auto mass=*commands[j].exact_mass;
      if (mass>exact_double_limit-new_mass) return out;
      new_mass+=mass;
    }
    if (old_mass!=new_mass) return out;
  }
  std::size_t retired=0;
  for (std::size_t i=0;!branch_anchor && i<count;++i) if (commands[i].operation==UpdateOp::RetireParticle) {
    const auto &ref=commands[i].first;
    const auto row=ref.handle.record;
    if (ref.command>=0 || row<0 || row>=h_.particles_ || !keep_values_[row] ||
        !same_handle(ref.handle,s.particle_headers[row])) return out;
    keep_values_[row]=0;
    ++retired;
  }
  if (!branch_anchor && retired!=outgoing_count) return out;
  const auto stride=s.capacity.command_capacity();
  try {
    h_.validate_prepared_bindings();
    if (s.capacity.composed_objects()) {
      auto &values=s.new_row_values.legacy();
      const auto width=h_.particle_components();
      std::fill_n(values.begin(),bodies*width,0.f);
      for (std::size_t row=0;scoped_starts && row<bodies;++row) {
        const auto &start=scoped_starts[row];
        if (!start.established) continue;
        for (int k=0;k<3;++k) {
          if (!std::isfinite(start.anchor[k]) || !std::isfinite(start.offset[k])) {
            out.status=PlacementStatus::InvalidNumerics;
            return out;
          }
          values[row*width+k]=start.anchor[k];
          values[row*width+kLocalX+k]=start.offset[k];
        }
        values[row*width+kLocalPosition]=1.f;
      }
      const auto bytes=bodies*width*sizeof(float);
      engine::upload(*s.new_rows_array,values.data(),bytes);
      out.upload_bytes+=bytes;
    }
    if (!point) {
      std::fill(request_values_.begin(),request_values_.end(),0);
      for (std::size_t i=0;i<bodies;++i) {
        request_values_[i]=inputs[i].mass;
        request_values_[stride+i]=inputs[i].radius;
        request_values_[2*stride+i]=double(i);
      }
      engine::upload(*requests_,request_values_.data(),request_values_.size()*sizeof(double));
      out.upload_bytes=request_values_.size()*sizeof(double);
    }
    auto *records=point_exchange_values_.data();
    const auto row_stride=row_limit+1;
    auto *masses=records+row_stride;
    auto *old_offsets=masses+row_stride;
    auto *new_offsets=old_offsets+row_stride;
    for (std::size_t begin=0;begin<group_count;) {
      std::size_t end=begin,used=0;
      old_offsets[0]=0;
      new_offsets[0]=groups[begin].incoming_begin;
      while (end<group_count && groups[end].outgoing_count<=row_limit-used) {
        const auto &group=groups[end];
        for (std::size_t j=0;j<group.outgoing_count;++j) {
          const auto row=outgoing[group.outgoing_begin+j].record;
          records[used+j]=row;
          keep_values_[row]=int(j);
        }
        // Use the same native-record order for each exact weighted reduction.
        std::sort(records+used,records+used+group.outgoing_count);
        for (auto j=used;j<used+group.outgoing_count;++j)
          masses[j]=branch_anchor ? transfer_counts[group.outgoing_begin+keep_values_[records[j]]] :
                                    s.source_masses[records[j]];
        used+=group.outgoing_count;
        old_offsets[end-begin+1]=used;
        new_offsets[end-begin+1]=group.incoming_begin+group.incoming_count;
        ++end;
      }
      const auto bytes=point_exchange_values_.size()*sizeof(std::uint64_t);
      engine::upload(*point_exchange_rows_,records,bytes);
      out.upload_bytes+=bytes;
      reduce_point_exchange(int(end-begin),branch_anchor);
      // Stage completed anchor reductions in the existing transient rows.
      if (!point && end==group_count) initialize(int(bodies),point_exchange_mode);
      h_.runtime_->synchronize();
      ++out.synchronizations;
      std::array<std::uint64_t,2> diagnostics{};
      engine::readback(*counts_,diagnostics.data(),sizeof(diagnostics));
      out.readback_bytes+=sizeof(diagnostics);
      out.exchange_record_visits+=diagnostics[1];
      if (diagnostics[0] || diagnostics[1]!=used) {
        out.status=PlacementStatus::InvalidNumerics;
        return out;
      }
      begin=end;
    }
    out.placements=bodies;
    if (point) s.staged_points=bodies;
    out.status=PlacementStatus::Ok;
    return out;
  } catch (...) {
    h_.ready_=false;
    throw;
  }
}

void Placement::reduce_exchange(bool reconcile) {
  auto call = exchange_reduce_.invocation(true);
  auto &c = call.get();
  if (!c.prepared) {
    h_.bind(c, 0, h_.particle_array_.get(), h_.particle_values_,
            {kParticleFieldCount, std::max(h_.particles_, 1)});
    c.set_arg_ndarray({1}, *keep_);
    c.set_arg_ndarray({2}, *exchange_state_);
    c.set_arg_ndarray({4}, *exchange_balance_);
    c.set_arg_ndarray({5}, *exchange_masses_);
  }
  engine::argument_int(c, 3, h_.particles_);
  engine::argument_int(c, 6, reconcile);
  exchange_reduce_.launch(c);
}

UpdateResult Placement::stage_exchange_state(std::uint64_t expected,
    const engine::RecordHandle *outgoing, std::size_t count, std::uint64_t work, bool reconcile) {
  auto &h = h_;
  auto &s = *h.prepared_;
  UpdateResult out;
  out.generation = s.generation;
  const auto reject = [&](UpdateStatus status) { out.status = status; return out; };
  const auto &l = s.capacity.limits();
  if (!h.ready_) return reject(UpdateStatus::Unready);
  if (expected != s.generation) return reject(UpdateStatus::Stale);
  if (std::fegetround() != FE_TONEAREST) return reject(UpdateStatus::Unsupported);
  if (count > l[Budget::Particles]) {
    out.failure = {Budget::Particles, count, l[Budget::Particles]};
    return reject(UpdateStatus::CapacityExhausted);
  }
  if (!count || !outgoing) return reject(UpdateStatus::InvalidInput);
  if (work == UINT64_MAX) work = l[Budget::PlacementWork];
  const auto required = 64 * (l[Budget::Particles] + 1);
  if (work > l[Budget::PlacementWork] || work < required) {
    out.failure = {Budget::PlacementWork, work > l[Budget::PlacementWork] ? work : required,
                   std::min(work, l[Budget::PlacementWork])};
    return reject(UpdateStatus::CapacityExhausted);
  }
  out.structural_visits = required;
  std::fill(keep_values_.begin(), keep_values_.end(), 0);
  std::uint64_t total = 0;
  for (std::size_t i = 0; i < count; ++i) {
    const auto &v = outgoing[i];
    if (v.record < 0 || v.record >= h.particles_ || !v.context)
      return reject(UpdateStatus::Stale);
    const auto &stored = s.particle_headers[v.record];
    if (v.context != stored.context || v.incarnation != stored.incarnation ||
        v.address != stored.address || v.record != stored.record)
      return reject(UpdateStatus::Stale);
    if (keep_values_[v.record]) return reject(UpdateStatus::InvalidInput);
    keep_values_[v.record] = 1;
    if (reconcile) {
      const auto mass = s.source_masses[v.record];
      if (!mass || mass > (UINT64_C(1) << 53) || total > (UINT64_C(1) << 53) - mass)
        return reject(UpdateStatus::Unsupported);
      total += mass;
    }
  }
  try {
    h.validate_prepared_bindings();
    engine::upload(*keep_, keep_values_.data(), keep_values_.size() * sizeof(int));
    out.upload_bytes = keep_values_.size() * sizeof(int);
    if (reconcile) {
      engine::upload(*exchange_masses_, s.source_masses.data(), s.source_masses.size() * sizeof(std::uint64_t));
      out.upload_bytes += s.source_masses.size() * sizeof(std::uint64_t);
    }
    reduce_exchange(reconcile);
    h.runtime_->synchronize();
    ++out.synchronizations;
    // Diagnostic status only; numerical scratch is never a host authority.
    std::array<double, 8> result{};
    engine::readback(*exchange_state_, result.data(), sizeof(result));
    out.readback_bytes = sizeof(result);
    return reject(result[7] == 0 ? UpdateStatus::Ok : UpdateStatus::InvalidNumerics);
  } catch (...) {
    h.ready_ = false;
    throw;
  }
}
