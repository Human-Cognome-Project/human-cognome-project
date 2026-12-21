#include "field/field.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include "engine/transfer.h"
#include "field/activity.h"
#include "field/centroid_math.h"
#include "field/prepared_storage.h"
#include "field/placement.h"
#include "field/admission_contacts.h"
#include "field/tick_execution.h"

namespace field {
namespace {
using namespace taichi::lang;
using detail::RelationshipHeader;
using engine::RecordHandle;
bool same(RecordHandle a, RecordHandle b) {
  return a.context == b.context && a.incarnation == b.incarnation &&
         a.address == b.address && a.record == b.record;
}
bool same(const RelationshipHeader &a, const RelationshipHeader &b) {
  return same(a.first, b.first) && same(a.second, b.second) &&
         a.ordinal == b.ordinal && a.share == b.share;
}
ArgLoadStmt *array(IRBuilder &b, int id, DataType t, int rank = 1) {
  return b.create_ndarray_arg_load({id}, t, rank, 0);
}
Stmt *read(IRBuilder &b, ArgLoadStmt *a, std::vector<Stmt *> at) {
  return b.create_global_load(b.create_external_ptr(a, at));
}
void write(IRBuilder &b, ArgLoadStmt *a, std::vector<Stmt *> at, Stmt *v) {
  b.create_global_store(b.create_external_ptr(a, at), v);
}
std::vector<Stmt *> cell(IRBuilder &b, int f, Stmt *i) {
  return {b.get_int32(f), i};
}
Stmt *get(IRBuilder &b, ArgLoadStmt *a, int n) {
  return read(b, a, {b.get_int32(n)});
}
void put(IRBuilder &b, ArgLoadStmt *a, int n, Stmt *v) {
  write(b, a, {b.get_int32(n)}, v);
}
Stmt *plus(IRBuilder &b, Stmt *i, int n) {
  return b.create_add(i, b.get_int32(n));
}
// Read a current survivor or a new fixture row. The guarded branch prevents
// speculative out-of-bounds reads of either input on CPU and CUDA.
Stmt *body(IRBuilder &b, ArgLoadStmt *particles, ArgLoadStmt *starts,
           ArgLoadStmt *validation, int f, Stmt *row, DataType type,
           NumericalProfile profile, bool point = false) {
  auto *v = b.create_local_var(type);
  auto *state = read(b, validation, {row});
  auto *branch = b.create_if(b.create_cmp_gt(state, b.get_int32(1)));
  {
    auto guard = b.get_if_guard(branch, true);
    auto *command = b.create_sub(state, b.get_int32(2));
    auto *value = read(b, starts, point ? std::vector<Stmt *>{command,b.get_int32(f)}
                                       : cell(b,f,command));
    b.create_local_store(
        v,
        profile.wide() && f <= kPosZ
            ? detail::publish_position(
                  b,
                  value,
                  profile.body_fraction_bits)
            : b.create_cast(value,type));
  }
  {
    auto guard = b.get_if_guard(branch, false);
    b.create_local_store(v, read(b, particles, cell(b, f, row)));
  }
  return b.create_local_load(v);
}
void finite(IRBuilder &b, ArgLoadStmt *status, Stmt *v, bool wide,
            int error = 1) {
  auto guard = b.get_if_guard(
      b.create_if(b.create_logical_not(
          wide ? detail::supported_real(b, v)
               : b.create_cmp_le(
                     b.create_abs(v),
                     detail::real_constant(
                         b, wide,
                         wide ? std::numeric_limits<double>::max()
                              : std::numeric_limits<float>::max())))),
      true);
  b.create_atomic_or(b.create_external_ptr(status, {b.get_int32(0)}),
                     b.get_int32(error));
}
}  // namespace

void Harness::prepare_update_execution() {
  auto &s = *prepared_;
  const auto f = real_type(), i = PrimitiveType::i32;
  const bool point = s.capacity.direct_targets();
  const auto input_type = point ? f : detail::real_type(profile_.transactional());
  const auto fixture = engine::Param::array(input_type, 2);
  const auto fv = engine::Param::array(f), fa = engine::Param::array(f, 2),
             iv = engine::Param::array(i), ia = engine::Param::array(i, 2),
             integer = engine::Param::scalar(i);
  const bool live = s.capacity.limits()[Budget::LiveResponses] != 0;
  const int p = particles_, g = groups_, gs = std::max(g, 1), n = p + g,
            threads = runtime_->cpu_threads();
  // Validation: [P state | G state | P wake | E edits | C edits].
  // State 0 absent, -1 retired, P=1 survivor/>=2 command+2.
  // P wake bit 0 schedules the body. Bit 1 marks a staged survivor.
  // G=1 untouched/2 changed/>=3 command+3. Scratch row names are remapped to
  // actual NodeManager results only after numerical preflight succeeds.
  {
    IRBuilder b;
    auto *particles = array(b, 0, f, 2), *groups = array(b, 1, f, 2),
         *edges = array(b, 2, i, 2), *shares = array(b, 3, PrimitiveType::f32),
         *out = array(b, 4, f), *v = array(b, 5, i),
         *starts = array(b, 6, input_type, 2), *offsets = array(b, 7, i, 2),
         *order = array(b, 8, i), *status = array(b, 9, i),
         *selected = array(b, 10, i), *focus = array(b, 11, f),
         *delta = array(b, 13, f, 2);
    auto *ratios =
        profile_.transactional() ? array(b, 14, PrimitiveType::u64, 1) : nullptr;
    auto *fcount = b.create_arg_load({12}, i, false, 0);
    auto *hierarchy =
        live ? static_cast<Stmt *>(b.create_arg_load({15}, i, false, 0))
             : b.get_int32(0);
    put(b, status, 0, b.get_int32(0));
    {
      auto flat = b.get_if_guard(
          b.create_if(b.create_cmp_eq(hierarchy, b.get_int32(0))), true);
      auto *loop =
          b.create_range_for(b.get_int32(0), b.get_int32(g), false, threads);
      auto guard = b.get_loop_guard(loop);
      Stmt *row = b.get_loop_index(loop),
           *state = read(b, v, {plus(b, row, p)});
      auto present = b.get_if_guard(
          b.create_if(b.create_cmp_gt(state, b.get_int32(0))), true);
      auto *repair = b.create_if(b.create_cmp_ge(state, b.get_int32(2)));
      {
        auto changed = b.get_if_guard(repair, true);
        auto *mass = b.create_local_var(f);
        b.create_local_store(mass, real(b, 0));
        std::array<AllocaStmt *, 3> anchor, weighted;
        for (int axis = 0; axis < 3; ++axis) {
          anchor[axis] = b.create_local_var(f);
          weighted[axis] = b.create_local_var(f);
          b.create_local_store(anchor[axis], real(b, 0));
          b.create_local_store(weighted[axis], real(b, 0));
          auto *existing = b.create_if(
              profile_.transactional() ? static_cast<Stmt *>(b.get_int32(0))
                              : b.create_cmp_eq(state, b.get_int32(2)));
          {
            auto old = b.get_if_guard(existing, true);
            b.create_local_store(anchor[axis],
                                 read(b, groups, cell(b, kCenX + axis, row)));
          }
          {
            auto fresh = b.get_if_guard(existing, false);
            auto nonempty = b.get_if_guard(
                b.create_if(b.create_cmp_lt(read(b, offsets, cell(b, 0, row)),
                                            read(b, offsets, cell(b, 1, row)))),
                true);
            auto *first = read(b, order, {read(b, offsets, cell(b, 0, row))});
            auto *member = read(b, edges, cell(b, kEdgeParticle, first));
            b.create_local_store(anchor[axis],
                                 body(b, particles, starts, v, kPosX + axis,
                                      member, f, profile_, point));
          }
        }
        {
          auto *members = b.create_range_for(read(b, offsets, cell(b, 0, row)),
                                             read(b, offsets, cell(b, 1, row)),
                                             false, 1, 0, true);
          auto member_guard = b.get_loop_guard(members);
          auto *edge = read(b, order, {b.get_loop_index(members)});
          auto *member = read(b, edges, cell(b, kEdgeParticle, edge));
          auto *m = point
              ? static_cast<Stmt *>(b.create_cast(read(b,ratios,{edge}),f))
              : b.create_mul(
              body(b, particles, starts, v, kMass, member, f, profile_),
              profile_.transactional()
                  ? detail::source_ratio(b, ratios, edge, std::max(edges_, 1), f)
                  : read(b, shares, {edge}));
          if (profile_.transactional()) {
            auto bad = b.get_if_guard(
                b.create_if(b.create_cmp_le(m, real(b, 0))), true);
            b.create_atomic_or(b.create_external_ptr(status, {b.get_int32(0)}),
                               b.get_int32(1));
          }
          b.create_local_store(mass,
                               b.create_add(b.create_local_load(mass), m));
          for (int axis = 0; axis < 3; ++axis)
            b.create_local_store(
                weighted[axis],
                b.create_add(
                    b.create_local_load(weighted[axis]),
                    b.create_mul(
                        m, b.create_sub(body(b, particles, starts, v,
                                             kPosX + axis, member, f, profile_, point),
                                        b.create_local_load(anchor[axis])))));
        }
        auto *m = b.create_local_load(mass);
        finite(b, status, m, profile_.wide());
        write(b, out, {plus(b, row, kCenM * gs)}, m);
        write(b, out, {plus(b, row, kAccM * gs)}, m);
        for (int axis = 0; axis < 3; ++axis) {
          auto *before = b.create_local_load(anchor[axis]);
          auto *offset = b.create_local_load(weighted[axis]);
          const auto result =
              detail::centroid_coordinate(b, before, offset, m, profile_);
          finite(b, status, result.trial, profile_.wide());
          finite(b, status, result.value, profile_.wide());
          finite(b, status, result.residue, profile_.wide());
          write(b, out, {plus(b, row, (kCenX + axis) * gs)}, result.value);
          write(b, out, {plus(b, row, (kAccX + axis) * gs)}, offset);
          // A fresh reduction already includes old pending member motion.
          write(b, out, {plus(b, row, (8 + axis) * gs)}, result.residue);
          write(b, out, {plus(b, row, (11 + axis) * gs)},
                profile_.transactional()
                    ? static_cast<Stmt *>(b.create_select(
                          b.create_cmp_eq(state, b.get_int32(2)),
                          read(b, groups, cell(b, kCenX + axis, row)),
                          result.value))
                    : before);
        }
      }
      {
        auto unchanged = b.get_if_guard(repair, false);
        for (int field = 0; field < 8; ++field)
          write(b, out, {plus(b, row, field * gs)},
                read(b, groups, cell(b, field, row)));
        for (int field = 0; field < 6; ++field)
          write(b, out, {plus(b, row, (8 + field) * gs)},
                read(b, delta, cell(b, field, row)));
      }
    }
    // Focal computation has the same source order and relative arithmetic as
    // Activity::begin. Selection is prospective; the coordinate frame is fixed.
    for (int j = 0; j < 11; ++j)
      put(b, out, 14 * gs + 1 + j, get(b, focus, j));
    for (int j = 3; j < 8; ++j) put(b, out, 14 * gs + 1 + j, real(b, 0));
    {
      auto *loop =
          b.create_range_for(b.get_int32(0), fcount, false, 1, 0, true);
      auto guard = b.get_loop_guard(loop);
      auto *row = read(b, selected, {b.get_loop_index(loop)});
      auto *mass = read(b, out, {plus(b, row, kCenM * gs)});
      {
        auto bad = b.get_if_guard(
            b.create_if(b.create_cmp_le(mass, real(b, 0))), true);
        b.create_atomic_or(b.create_external_ptr(status, {b.get_int32(0)}),
                           b.get_int32(2));
      }
      for (int axis = 0; axis < 3; ++axis)
        put(b, out, 14 * gs + 4 + axis,
            b.create_add(
                get(b, out, 14 * gs + 4 + axis),
                b.create_mul(
                    mass, b.create_sub(
                              read(b, out, {plus(b, row, (kCenX + axis) * gs)}),
                              get(b, focus, axis)))));
      put(b, out, 14 * gs + 7, b.create_add(get(b, out, 14 * gs + 7), mass));
    }
    auto *mass = get(b, out, 14 * gs + 7);
    auto *denom =
        b.create_add(mass, b.create_sub(real(b, 1), b.create_sgn(mass)));
    finite(b, status, mass, profile_.wide());
    for (int axis = 0; axis < 3; ++axis) {
      auto *next = b.create_select(
          b.create_cmp_gt(mass, real(b, 0)),
          b.create_add(get(b, focus, axis),
                       b.create_div(get(b, out, 14 * gs + 4 + axis), denom)),
          get(b, focus, 8 + axis));
      finite(b, status, next, profile_.wide());
      put(b, out, 14 * gs + 1 + axis, next);
      auto change = b.get_if_guard(
          b.create_if(b.create_cmp_ne(next, get(b, focus, axis))), true);
      put(b, out, 14 * gs + 8, real(b, 1));
    }
    put(b, out, 14 * gs, real(b, 0));
    if (!point) {
      auto *loop =
          b.create_range_for(b.get_int32(0), b.get_int32(p), false, 1, 0, true);
      auto guard = b.get_loop_guard(loop);
      auto *row = b.get_loop_index(loop);
      auto live = b.get_if_guard(
          b.create_if(b.create_cmp_gt(read(b, v, {row}), b.get_int32(0))),
          true);
      put(b, out, 14 * gs,
          b.create_add(get(b, out, 14 * gs),
                       body(b, particles, starts, v, kMass, row, f, profile_)));
    }
    finite(b, status, get(b, out, 14 * gs), profile_.wide());
    auto candidate_parameters = detail::ratio_parameters(
        {fa, fa, ia, engine::Param::array(PrimitiveType::f32), fv, iv, fixture, ia,
         iv, iv, iv, fv, integer, fa},
        profile_.transactional());
    if (live)
      candidate_parameters.push_back(integer);
    update_candidate_ = engine::CompiledKernel(
        *runtime_,
        "prepared_candidate_" +
            std::to_string(s.particles.bindings().presence->id),
        b.extract_ir(), candidate_parameters, engine::MathMode::Strict);
  }
  {
    IRBuilder b;
    auto *particles = array(b, 0, f, 2), *groups = array(b, 1, f, 2),
         *determined = point ? nullptr : array(b, 2, f),
         *universal = point ? nullptr : array(b, 3, f),
         *ps = point ? nullptr : array(b, 4, i, 2),
         *pd = point ? nullptr : array(b, 5, f, 2),
         *flags = array(b, point ? 2 : 6, i, 2), *gd = array(b, point ? 3 : 7, f, 2),
         *focus = array(b, point ? 4 : 8, f), *derived = array(b, point ? 5 : 9, f),
         *v = array(b, point ? 6 : 10, i), *starts = array(b, point ? 7 : 11, input_type, 2),
         *dest = array(b, point ? 8 : 12, i);
    auto *hierarchy =
        live ? static_cast<Stmt *>(b.create_arg_load({point ? 9 : 15}, i, false, 0))
             : b.get_int32(0);
    {
      auto *loop =
          b.create_range_for(b.get_int32(0), b.get_int32(p), false, threads);
      auto guard = b.get_loop_guard(loop);
      Stmt *row = b.get_loop_index(loop), *state = read(b, v, {row}),
           *target = read(b, dest, {row});
      {
        auto retired = b.get_if_guard(
            b.create_if(b.create_cmp_eq(state, b.get_int32(-1))), true);
        for (int field = 0; field < particle_components_; ++field)
          write(b, particles, cell(b, field, row), real(b, 0));
        if (!point) {
          write(b, determined, {row}, real(b, 0));
          for (int j = 0; j < 2; ++j)
            write(b, ps, cell(b, j, row), b.get_int32(0));
          for (int j = 0; j < 3; ++j) write(b, pd, cell(b, j, row), real(b, 0));
        }
        activity_->particle_activity.deactivate(b, row);
      }
      {
        auto fresh = b.get_if_guard(
            b.create_if(b.create_cmp_gt(state, b.get_int32(1))), true);
        auto *command = b.create_sub(state, b.get_int32(2));
        for (int field = 0; field < (point ? kPositionComponents : kForceX); ++field) {
          auto *value = read(b, starts, point ? std::vector<Stmt *>{command,b.get_int32(field)}
                                             : cell(b,field,command));
          write(b, particles, cell(b, field, target),
                profile_.wide() && field <= kPosZ
                    ? detail::publish_position(
                          b, value,
                          profile_.body_fraction_bits)
                    : b.create_cast(value, f));
        }
        if (!point) {
          auto new_claim = b.get_if_guard(b.create_if(b.create_cmp_lt(
              read(b,v,{plus(b,row,n)}),b.get_int32(2))),true);
          for (int field = kForceX; field < kParticleFieldCount; ++field)
            write(b,particles,cell(b,field,target),
                  b.create_cast(read(b,starts,cell(b,field,command)),f));
          // Test adapter supplies a validated initial determiner.
          write(b, determined, {target}, b.create_cast(read(b, starts, cell(b, 11, command)), f));
          for (int j = 0; j < 2; ++j)
            write(b, ps, cell(b, j, target), b.get_int32(0));
          for (int j = 0; j < 3; ++j)
            write(b, pd, cell(b, j, target), real(b, 0));
        }
        activity_->particle_activity.activate(b, target);
      }
    }
    {
      auto *loop =
          b.create_range_for(b.get_int32(0), b.get_int32(g), false, threads);
      auto guard = b.get_loop_guard(loop);
      Stmt *row = b.get_loop_index(loop),
           *state = read(b, v, {plus(b, row, p)}),
           *target = read(b, dest, {plus(b, row, p)});
      {
        auto retired = b.get_if_guard(
            b.create_if(b.create_cmp_eq(state, b.get_int32(-1))), true);
        for (int j = 0; j < 8; ++j)
          write(b, groups, cell(b, j, row), real(b, 0));
        for (int j = 0; j < 6; ++j) write(b, gd, cell(b, j, row), real(b, 0));
        for (int j = 0; j < 2; ++j)
          write(b, flags, cell(b, j, row), b.get_int32(0));
        activity_->centroids.deactivate(b, row);
      }
      {
        auto changed =
            b.get_if_guard(b.create_if(b.create_logical_and(
                               b.create_cmp_ge(state, b.get_int32(2)),
                               b.create_cmp_eq(hierarchy, b.get_int32(0)))),
                           true);
        for (int j = 0; j < 8; ++j)
          write(b, groups, cell(b, j, target),
                read(b, derived, {plus(b, row, j * gs)}));
        for (int j = 0; j < 6; ++j)
          write(b, gd, cell(b, j, target),
                read(b, derived, {plus(b, row, (8 + j) * gs)}));
        for (int j = 0; j < 2; ++j)
          write(b, flags, cell(b, j, target), b.get_int32(0));
        activity_->centroids.deactivate(b, target);
      }
    }
    // Rebuild U in actual native record order, after retired rows are zeroed.
    // Keep old U in scratch to decide global radial invalidation.
    Stmt *global = b.get_int32(0);
    if (!point) {
      put(b, derived, 14 * gs, get(b, universal, 0));
      put(b, universal, 0, real(b, 0));
      {
        auto *loop =
            b.create_range_for(b.get_int32(0), b.get_int32(p), false, 1, 0, true);
        auto guard = b.get_loop_guard(loop);
        auto *row = b.get_loop_index(loop);
        auto present = b.get_if_guard(
            b.create_if(detail::NativeSet{s.particles.bindings().presence}.active(
                b, row)),
            true);
        put(b, universal, 0,
            b.create_add(get(b, universal, 0),
                         read(b, particles, cell(b, kMass, row))));
      }
      finite(b, array(b,14,i), get(b, universal, 0), profile_.wide());
      global = b.create_logical_and(
          b.create_arg_load({13},i,false,0),
          b.create_logical_or(
              b.create_cmp_ne(get(b, universal, 0), get(b, derived, 14 * gs)),
              b.create_cmp_ne(get(b, derived, 14 * gs + 8), real(b, 0))));
    }
    {
      auto *loop =
          b.create_range_for(b.get_int32(0), b.get_int32(p), false, threads);
      auto guard = b.get_loop_guard(loop);
      auto *row = b.get_loop_index(loop);
      auto live = b.get_if_guard(
          b.create_if(b.create_cmp_gt(read(b, v, {row}), b.get_int32(0))),
          true);
      auto wake = b.get_if_guard(b.create_if(b.create_logical_or(
                                     global, read(b, v, {plus(b, row, n)}))),
                                 true);
      activity_->particle_activity.activate(b, read(b, dest, {row}));
    }
    for (int j = 0; j < 11; ++j)
      put(b, focus, j, get(b, derived, 14 * gs + 1 + j));
    auto commit_parameters = point
        ? std::vector<engine::Param>{fa,fa,ia,fa,fv,fv,iv,fixture,iv}
        : std::vector<engine::Param>{fa,fa,fv,fv,ia,fa,ia,fa,fv,fv,iv,fixture,iv,integer,iv};
    if (live)
      commit_parameters.push_back(integer);
    update_commit_ = engine::CompiledKernel(
        *runtime_,
        "prepared_commit_" +
            std::to_string(s.particles.bindings().presence->id),
        b.extract_ir(), commit_parameters, engine::MathMode::Strict);
  }
  if (live && s.capacity.limits()[Budget::TickWork]) {
    IRBuilder b;
    auto *derived = array(b, 0, f), *focus = array(b, 1, f),
         *validation = array(b, 2, i);
    {
    auto enabled = b.get_if_guard(
        b.create_if(b.create_arg_load({4}, i, false, 0)), true);
    auto *wake = b.create_logical_and(
        b.create_arg_load({3}, i, false, 0),
        b.create_cmp_ne(get(b, derived, 14 * gs + 8), real(b, 0)));
    {
      auto global = b.get_if_guard(b.create_if(wake), true);
      auto *loop = b.create_range_for(b.get_int32(0), b.get_int32(p), false, threads);
      auto scope = b.get_loop_guard(loop);
      auto *row = b.get_loop_index(loop);
      auto present = b.get_if_guard(b.create_if(
          b.create_cmp_gt(read(b, validation, {row}), b.get_int32(0))), true);
      activity_->particle_activity.activate(b, row);
    }
    for (int k = 0; k < 11; ++k)
      put(b, focus, k, get(b, derived, 14 * gs + 1 + k));
    }
    focus_commit_ = engine::CompiledKernel(
        *runtime_, "prepared_focus_commit_" +
            std::to_string(activity_->particle_activity.cells->id),
        b.extract_ir(), {fv, fv, iv, integer, integer}, engine::MathMode::Strict);
  }
  // Empty, but actual bindings and all offloaded families are prepared here.
  launch_update_candidate();
  launch_update_commit();
  if (live && s.capacity.limits()[Budget::TickWork])
    launch_focus_commit(false);
  runtime_->synchronize();
}

void Harness::launch_update_candidate(bool hierarchy) {
  auto &s = *prepared_;
  auto call = update_candidate_.invocation(true);
  auto &ctx = call.get();
  if (!ctx.prepared) {
    bind(ctx, 0, particle_array_.get(), particle_values_,
         {particle_components_, std::max(particles_, 1)});
    bind(ctx, 1, group_array_.get(), group_values_,
         {kGroupFieldCount, std::max(groups_, 1)});
    ctx.set_arg_ndarray({2}, *s.candidate_edges_array);
    ctx.set_arg_ndarray({3}, *s.candidate_shares_array);
    ctx.set_arg_ndarray({4}, *s.derived_array);
    ctx.set_arg_ndarray({5}, *s.validation_array);
    ctx.set_arg_ndarray({6}, *s.new_rows_array);
    ctx.set_arg_ndarray({7}, *s.candidate_offsets_array);
    ctx.set_arg_ndarray({8}, *s.candidate_order_array);
    ctx.set_arg_ndarray({9}, *s.candidate_status_array);
    ctx.set_arg_ndarray({10}, *s.candidate_focus_array);
    ctx.set_arg_ndarray({11}, *activity_->focus);
    ctx.set_arg_ndarray({13}, *activity_->group_delta);
  }
  engine::argument_int(ctx, 12, int(s.candidate_focus_count));
  if (profile_.transactional() && !ctx.prepared)
    ctx.set_arg_ndarray({14}, *s.candidate_ratios_array);
  if (s.capacity.limits()[Budget::LiveResponses])
    engine::argument_int(ctx, 15, hierarchy);
  update_candidate_.launch(ctx);
}
void Harness::launch_update_commit(bool hierarchy) {
  auto &s = *prepared_;
  const bool point = s.capacity.direct_targets();
  auto call = update_commit_.invocation(true);
  auto &ctx = call.get();
  if (!ctx.prepared) {
    bind(ctx, 0, particle_array_.get(), particle_values_,
         {particle_components_, std::max(particles_, 1)});
    bind(ctx, 1, group_array_.get(), group_values_,
         {kGroupFieldCount, std::max(groups_, 1)});
    if (!point) {
      auto &d = particles_ ? determined_values_ : empty_determined_values_;
      bind(ctx, 2, determined_array_.get(), d, {std::max(particles_, 1)});
      bind(ctx, 3, universal_array_.get(), universal_values_, {1});
      ctx.set_arg_ndarray({4}, *activity_->particle_flags);
      ctx.set_arg_ndarray({5}, *activity_->particle_delta);
      ctx.set_arg_ndarray({14}, *s.candidate_status_array);
    }
    const int first = point ? 2 : 6;
    ctx.set_arg_ndarray({first}, *activity_->group_flags);
    ctx.set_arg_ndarray({first+1}, *activity_->group_delta);
    ctx.set_arg_ndarray({first+2}, *activity_->focus);
    ctx.set_arg_ndarray({first+3}, *s.derived_array);
    ctx.set_arg_ndarray({first+4}, *s.validation_array);
    ctx.set_arg_ndarray({first+5}, *s.new_rows_array);
    ctx.set_arg_ndarray({first+6}, *s.destinations_array);
  }
  if (!point)
    engine::argument_int(ctx, 13, previous_parameters_.reach_strength != 0);
  if (s.capacity.limits()[Budget::LiveResponses])
    engine::argument_int(ctx, point ? 9 : 15, hierarchy);
  update_commit_.launch(ctx);
}

void Harness::launch_focus_commit(bool enabled) {
  auto call = focus_commit_.invocation(true);
  auto &ctx = call.get();
  if (!ctx.prepared) {
    ctx.set_arg_ndarray({0}, *prepared_->derived_array);
    ctx.set_arg_ndarray({1}, *activity_->focus);
    ctx.set_arg_ndarray({2}, *prepared_->validation_array);
  }
  engine::argument_int(ctx, 3, previous_parameters_.reach_strength != 0);
  engine::argument_int(ctx, 4, enabled);
  focus_commit_.launch(ctx);
}

UpdateResult Harness::replace_current_focus(
    std::uint64_t expected, const RecordHandle *fields, std::size_t count,
    std::uint64_t work) {
  UpdateResult out;
  if (!prepared_ || !ready_) {
    out.status = UpdateStatus::Unready;
    return out;
  }
  auto &s = *prepared_;
  out.generation = s.generation;
  const auto reject = [&](UpdateStatus status) { out.status = status; return out; };
  const auto &l = s.capacity.limits();
  const auto exhausted = [&](Budget budget, std::uint64_t need, std::uint64_t cap) {
    out.failure = {budget, need, cap};
    return reject(UpdateStatus::CapacityExhausted);
  };
  if (expected != s.generation)
    return reject(UpdateStatus::Stale);
  if (!profile_.transactional() || !tick_execution_ || !live_hierarchy_installed())
    return reject(UpdateStatus::Unsupported);
  if (count > l[Budget::Focus])
    return exhausted(Budget::Focus, count, l[Budget::Focus]);
  if (!count || !fields)
    return reject(UpdateStatus::InvalidInput);
  if (work == UINT64_MAX)
    work = l[Budget::CascadeWork];
  if (work > l[Budget::CascadeWork])
    return exhausted(Budget::CascadeWork, work, l[Budget::CascadeWork]);
  std::uint64_t charged = 0;
  const auto reserve = [&](std::uint64_t n, std::uint64_t per) {
    if (n && per > (work - charged) / n) return false;
    charged += n * per;
    return true;
  };
  const auto hierarchy_refs = live_hierarchy_->reference_count();
  if (!reserve(l[Budget::Particles] + l[Budget::Fields] +
                   l[Budget::Participation] + l[Budget::Contacts] +
                   l[Budget::Focus] + 1, 64) ||
      !reserve(count, count + s.live.edges + 1) ||
      !reserve(hierarchy_refs, 4))
    return exhausted(Budget::CascadeWork, work == UINT64_MAX ? work : work + 1, work);
  out.structural_visits = charged;
  const auto references = s.live.references() + count + hierarchy_refs +
      2 * tick_execution_->installed_contact_count();
  if (references > l[Budget::References])
    return exhausted(Budget::References, references, l[Budget::References]);
  bool unchanged = count == s.live.focus;
  for (std::size_t i = 0; i < count; ++i) {
    const auto selected = fields[i];
    if (selected.record < 0 || selected.record >= groups_ ||
        !selected.context || !same(selected, s.field_headers[selected.record]))
      return reject(UpdateStatus::Stale);
    for (std::size_t j = 0; j < i; ++j)
      if (same(selected, fields[j]))
        return reject(UpdateStatus::InvalidInput);
    bool participates = false;
    for (std::size_t edge = 0; edge < s.live.edges; ++edge)
      participates |= same(selected, s.edges[edge].second);
    if (!participates)
      return reject(UpdateStatus::InvalidInput);
    unchanged &= i < s.live.focus && same(selected, s.focal[i]);
  }
  try {
    validate_prepared_bindings();
    live_hierarchy_->validate();
    std::fill(s.validation.begin(), s.validation.end(), 0);
    for (int row = 0; row < particles_; ++row)
      s.validation[row] = s.particle_headers[row].record >= 0;
    for (int row = 0; row < groups_; ++row)
      s.validation[particles_ + row] = s.field_headers[row].record >= 0;
    std::fill(s.candidate_focus.begin(), s.candidate_focus.end(), 0);
    for (std::size_t i = 0; i < count; ++i)
      s.candidate_focus[i] = fields[i].record;
    s.candidate_focus_count = count;
    engine::upload(*s.validation_array, s.validation.data(), s.validation.size() * sizeof(int));
    engine::upload(*s.candidate_focus_array, s.candidate_focus.data(),
                   s.candidate_focus.size() * sizeof(int));
    out.upload_bytes = (s.validation.size() + s.candidate_focus.size()) * sizeof(int);
    // Every field is unchanged: the shared candidate builder reads published
    // centres and retained history, never repairs or consumes dirty packets.
    launch_update_candidate(false);
    runtime_->synchronize();
    ++out.synchronizations;
    engine::readback(*s.candidate_status_array, s.candidate_status.data(),
                     sizeof(s.candidate_status));
    out.readback_bytes += sizeof(s.candidate_status);
    if (s.candidate_status[0])
      return reject(UpdateStatus::InvalidNumerics);
    if (s.failure_point == 400)
      return reject(UpdateStatus::InvalidInput);
    if (unchanged)
      return reject(UpdateStatus::NoChange);
    if (s.generation == UINT64_MAX) {
      ready_ = false;
      return reject(UpdateStatus::Unready);
    }
    // Mutation starts here. No particle payload, universal value, comparison
    // packet, source ledger or contact view is republished for a focus change.
    launch_focus_commit(true);
    if (s.failure_point == 401)
      throw std::runtime_error("injected failure after focal publication");
    activity_->set_focus(s.candidate_focus.data(), count);
    runtime_->synchronize();
    out.synchronizations += 2;
    out.upload_bytes += s.candidate_focus.size() * sizeof(int);
    for (std::size_t i = 0; i < count; ++i)
      s.focal[i] = s.field_headers[s.candidate_focus[i]];
    for (std::size_t i = count; i < s.live.focus; ++i) s.focal[i] = {};
    s.live.focus = count;
    if (s.failure_point == 402)
      throw std::runtime_error("injected failure after focal selection publication");
    out.generation = ++s.generation;
    live_hierarchy_->retag_generation(s.generation);
    s.geometry_valid = false;
    return reject(UpdateStatus::Ok);
  } catch (...) {
    ready_ = false;
    throw;
  }
}

UpdateResult Harness::update_prepared(std::uint64_t expected,
                                      const UpdateCommand *input,
                                      std::size_t count) {
  return update_prepared_impl(expected, input, count, nullptr, UINT64_MAX);
}
UpdateResult Harness::refresh_live_hierarchy(std::uint64_t expected,
                                             const UpdateCommand *input,
                                             std::size_t count,
                                             const LiveRefreshSpec &spec,
                                             std::uint64_t work_limit) {
  return update_prepared_impl(expected, input, count, &spec, work_limit);
}
namespace {
UpdateStatus admission_status(PlacementStatus status) {
  switch (status) {
    case PlacementStatus::Ok: return UpdateStatus::Ok;
    case PlacementStatus::Stale: return UpdateStatus::Stale;
    case PlacementStatus::Unready: return UpdateStatus::Unready;
    case PlacementStatus::Unsupported: return UpdateStatus::Unsupported;
    case PlacementStatus::CapacityExhausted: return UpdateStatus::CapacityExhausted;
    case PlacementStatus::InvalidNumerics: return UpdateStatus::InvalidNumerics;
    default: return UpdateStatus::InvalidInput;
  }
}
// Reserve the shared source preflight before its scans and sort. The hierarchy
// validator subsequently charges its visits and native repair against this budget.
BudgetFailure reserve_refresh_work(const BudgetDemand &limits, std::size_t count,
    std::uint64_t work_limit, std::size_t focus_count, bool replace_focus,
    bool generated_commit, std::uint64_t &reserved) {
  const auto capacity = limits[Budget::CascadeWork];
  const auto budget = work_limit == UINT64_MAX ? capacity : work_limit;
  if (budget > capacity) return {Budget::CascadeWork,budget,capacity};
  const auto reserve = [&](std::uint64_t items, std::uint64_t per_item) {
    if (items && per_item > (budget - reserved) / items) return false;
    reserved += items * per_item;
    return true;
  };
  const auto p = limits[Budget::Particles], g = limits[Budget::Fields],
             e = limits[Budget::Participation], c = limits[Budget::Contacts];
  std::uint64_t logarithm = 1;
  for (auto n = e; n > 1; n >>= 1) ++logarithm;
  if (!reserve(p + g + e + c + count + 1, 16) ||
      !reserve(count, 4 * (p + g + limits[Budget::Focus] + 12)) ||
      !reserve(e + c, 4 * (count + 1)) || !reserve(g, 4 * e) ||
      !reserve(e, 64 * logarithm) ||
      (replace_focus && !reserve(focus_count, e + focus_count + 1)) ||
      (generated_commit && !reserve(p + g + count, 4)))
    return {Budget::CascadeWork,budget == UINT64_MAX ? budget : budget + 1,budget};
  return {};
}
}  // namespace

UpdateResult Harness::check_insertion_request(const PreparedCapacity &capacity,
    const UpdateCommand *commands, std::size_t count, const PlacementIntrinsic *intrinsics,
    std::size_t bodies, const FrameAnchor *starts, const LiveRefreshSpec &hierarchy,
    std::uint64_t placement_work, std::uint64_t hierarchy_work) {
  UpdateResult out;
  out.generation = prepared_->generation;
  const auto placement = detail::Placement::check_starts(capacity,false,commands,count,intrinsics,bodies,
                                                         starts,placement_work);
  out.status = admission_status(placement.status);
  out.failure = placement.failure;
  if (out.status != UpdateStatus::Ok) return out;
  if (&capacity == &prepared_->capacity) {
    prepared_->staged_points = bodies;
    return update_prepared_impl(out.generation,commands,count,&hierarchy,hierarchy_work,
        nullptr,PreparedUpdateMode::InsertionPreflight);
  }

  // Refuse an exhausted source reservation before allocating candidate scratch.
  out.failure = reserve_refresh_work(capacity.limits(),count,hierarchy_work,0,false,true,
                                     out.structural_visits);
  out.status = UpdateStatus::CapacityExhausted;
  if (out.failure.exhausted()) return out;
  try {
    prepared_->check_growth_overlap(capacity, runtime_->on_cuda());
    detail::PreparedSourceStorage candidate(capacity,true);
    candidate.copy_retained_ledger_from(*prepared_);
    candidate.staged_points = bodies;
    return update_prepared_impl(out.generation,commands,count,&hierarchy,hierarchy_work,
        nullptr,PreparedUpdateMode::InsertionPreflight,nullptr,0,&candidate);
  } catch (const HostAllocationError &error) {
    out.failure = error.failure;
  } catch (const std::bad_alloc &) {
    out.failure = {Budget::HostAllocationBytes,0,0,"retained-insertion-preflight",false,false};
  }
  return out;
}
// Resolve edited paths against the actual native donor results before the
// candidate hierarchy reads them. Survivors never leave study coordinates.
bool Harness::stage_composed_points(ComposedPoint *points, std::size_t count,
    std::size_t bodies, PlacementResult &placed) {
  auto &s=*prepared_;
  const auto bytes=kPositionComponents*bodies*sizeof(float);
  try {
    if (path_==HostPath::BulkCopy) {
      runtime_->synchronize();
      ++placed.synchronizations;
      particle_values_.readback(*particle_array_);
      placed.readback_bytes+=particle_values_.bytes();
    }
    if (bytes) {
      engine::readback(*s.new_rows_array,s.new_rows.data(),bytes);
      placed.readback_bytes+=bytes;
    }
    bool changed=false;
    for (std::size_t i=0;i<count;++i) {
      auto &point=points[i];
      if (!point.needed) continue;
      const auto *parent=point.parent<0 ? nullptr : &points[point.parent];
      const bool anchored=parent && parent->anchored;
      point.anchored=anchored || point.record>=0 || point.command>=0;
      for (int axis=0;axis<kPositionComponents;++axis) {
        const float origin=anchored ? parent->position[axis] : 0.f;
        auto &value=point.position[axis];
        if (point.record>=0) {
          value=particle(kPosX+axis,point.record);
          if (point.save && anchored) {
            auto &offset=(*point.save)[axis];
            offset=value-origin;
            if (!std::isfinite(offset)) return false;
          }
        } else if (point.restore && anchored) {
          value=origin+(*point.restore)[axis];
          if (!std::isfinite(value)) return false;
          if (point.command>=0) {
            s.new_rows[kPositionComponents*std::size_t(point.command)+axis]=value;
            changed=true;
          }
        } else {
          value=point.command<0 ? origin :
              s.new_rows[kPositionComponents*std::size_t(point.command)+axis];
        }
      }
    }
    if (changed) {
      engine::upload(*s.new_rows_array,s.new_rows.data(),bytes);
      runtime_->synchronize();
      placed.upload_bytes+=bytes;
      ++placed.synchronizations;
    }
    return true;
  } catch (...) {
    ready_=false;
    throw;
  }
}

UpdateResult Harness::stage_current_admission(
    std::uint64_t expected, const UpdateCommand *commands, std::size_t count,
    const PlacementIntrinsic *intrinsics, std::size_t bodies,
    const LiveRefreshSpec &hierarchy, std::uint64_t placement_work,
    std::uint64_t placement_cells, std::uint64_t hierarchy_work, bool commit,
    bool bootstrap, const UpdateRef *focus, std::size_t focus_count,
    const engine::RecordHandle *outgoing, std::size_t outgoing_count,
    const PlacementExchangeGroup *exchange_groups, std::size_t exchange_group_count,
    const FrameAnchor *starts, bool branch_anchor, const std::uint64_t *transfer_counts,
    ComposedPoint *points, std::size_t point_count) {
  UpdateResult out;
  if (!prepared_ || !ready_) {
    out.status = UpdateStatus::Unready;
    return out;
  }
  out.generation = prepared_->generation;
  if (expected != out.generation) {
    out.status = UpdateStatus::Stale;
    return out;
  }
  if (!placement_ || !live_hierarchy_ ||
      (!bootstrap && !live_hierarchy_installed()) ||
      (commit && !tick_execution_)) {
    out.status = UpdateStatus::Unsupported;
    return out;
  }
  const bool independent = prepared_->capacity.independent_fields();
  if (branch_anchor && (!independent || bootstrap || !commit || starts ||
                        (bodies && (!outgoing || !transfer_counts)))) return out;
  if (bootstrap && (prepared_->populated || prepared_->live.references() ||
                    live_hierarchy_installed() || (!independent && !focus_count) ||
                    (focus_count && !focus))) {
    out.status = UpdateStatus::InvalidInput;
    return out;
  }
  if ((outgoing || outgoing_count) && (bootstrap || !outgoing || !outgoing_count))
    return out;
  if ((exchange_groups || exchange_group_count) &&
      (!outgoing || !exchange_groups || !exchange_group_count)) return out;
  if (starts && ((bootstrap && !commit) || (!bootstrap && !independent) || outgoing)) return out;
  for (std::size_t i=0;commands && i<count;++i)
    if (commands[i].operation==UpdateOp::ReweightParticle && (!branch_anchor || i>=bodies)) return out;
  PlacementResult empty;
  empty.status=PlacementStatus::Ok;
  if (point_count && (!points || !branch_anchor || !prepared_->capacity.owned_positions() ||
                      !prepared_->capacity.direct_targets() || !profile_.retained_float())) return out;
  auto placed = branch_anchor && !bodies ? empty : (starts || (bootstrap && independent))
      ? placement_->stage_starts(bootstrap,commands,count,intrinsics,bodies,starts,placement_work)
      : outgoing
      ? placement_->stage_exchange(expected, commands, count, intrinsics, bodies,
                                    outgoing, outgoing_count, placement_work, placement_cells,
                                    exchange_groups, exchange_group_count,transfer_counts)
      : placement_->stage(expected, commands, count, intrinsics,
                                         bodies, placement_work, placement_cells,
                                         bootstrap, focus, focus_count);
  out.failure = placed.failure;
  out.status = admission_status(placed.status);
  if (out.status != UpdateStatus::Ok) return out;
  // This mode is never exposed on update/refresh: the immediately preceding
  // successful native producer is its only source of initialized rows.
  auto mode=commit ? PreparedUpdateMode::GeneratedCommit : PreparedUpdateMode::GeneratedPreflight;
  if (bootstrap)
    mode=commit ? PreparedUpdateMode::BootstrapCommit : PreparedUpdateMode::BootstrapPreflight;
  if (branch_anchor) mode=PreparedUpdateMode::ComposedCommit;
  if (point_count && !stage_composed_points(points,point_count,bodies,placed)) {
    prepared_->staged_points=0;
    out.status=UpdateStatus::InvalidNumerics;
  } else {
    out = update_prepared_impl(expected, commands, count, &hierarchy,
                               hierarchy_work, nullptr, mode, focus, focus_count);
  }
  out.upload_bytes += placed.upload_bytes;
  out.readback_bytes += placed.readback_bytes;
  out.synchronizations += placed.synchronizations;
  if (outgoing && independent) {
    out.exchange_record_visits=placed.exchange_record_visits;
    out.placement_synchronizations=placed.synchronizations;
  }
  return out;
}
UpdateResult Harness::update_prepared_impl(
    std::uint64_t expected,
    const UpdateCommand *input,
    std::size_t count,
    const LiveRefreshSpec *refresh,
    std::uint64_t work_limit,
    detail::SourceProjection *projection,
    PreparedUpdateMode mode, const UpdateRef *focus, std::size_t focus_count,
    detail::PreparedSourceStorage *detached_source) {
  UpdateResult answer;
  if (!prepared_ || !ready_) {
    answer.status = UpdateStatus::Unready;
    return answer;
  }
  auto &s = detached_source ? *detached_source : *prepared_;
  const bool insertion_preflight = mode == PreparedUpdateMode::InsertionPreflight;
  const bool independent = s.capacity.independent_fields();
  const bool point = s.capacity.direct_targets();
  const bool bootstrap = mode == PreparedUpdateMode::BootstrapProjection ||
                         mode == PreparedUpdateMode::BootstrapPreflight ||
                         mode == PreparedUpdateMode::BootstrapCommit;
  const bool replace_focus = bootstrap || (independent && focus);
  const bool composed_commit = mode == PreparedUpdateMode::ComposedCommit;
  const bool generated_commit = insertion_preflight || composed_commit || mode == PreparedUpdateMode::GeneratedCommit ||
                                mode == PreparedUpdateMode::BootstrapCommit;
  answer.generation = s.generation;
  // New starts have a single call lifetime, including rejected batches.
  struct StartsGuard {
    detail::PreparedSourceStorage &storage;
    ~StartsGuard() {
      if (storage.capacity.direct_targets())
        storage.staged_points = 0;
      else
        for (std::size_t i=0;i<storage.new_row_values.size();++i)
          storage.new_row_values[i] = 0;
    }
  } starts_guard{s};
  const auto reject = [&](UpdateStatus status) {
    answer.status = status;
    return answer;
  };
  const auto exhausted = [&](Budget budget, std::size_t required) {
    answer.failure = {budget, required, s.capacity.limits()[budget]};
    return reject(UpdateStatus::CapacityExhausted);
  };
  const auto &limits = s.capacity.limits();
  if (expected != s.generation)
    return reject(UpdateStatus::Stale);
  if (bootstrap && (s.populated || s.live.references() ||
                    live_hierarchy_installed() || (!independent && !focus_count) ||
                    (focus_count && !focus)))
    return reject(UpdateStatus::InvalidInput);
  if (refresh && !live_hierarchy_installed() && !bootstrap)
    return reject(UpdateStatus::Unsupported);
  if (!refresh && !projection && count && live_hierarchy_installed())
    return reject(UpdateStatus::Unsupported);
  const auto command_budget = bootstrap ? Budget::BootstrapCommands : Budget::Batch;
  if (count > limits[command_budget])
    return exhausted(command_budget, count);
  if (replace_focus && focus_count > limits[Budget::Focus])
    return exhausted(Budget::Focus, focus_count);
  if (!count && !refresh)
    return reject(UpdateStatus::NoChange);
  if (count && !input)
    return reject(UpdateStatus::InvalidInput);
  if (refresh) {
    answer.failure = reserve_refresh_work(limits,count,work_limit,focus_count,
                                          replace_focus,generated_commit,answer.structural_visits);
    if (answer.failure.exhausted()) return reject(UpdateStatus::CapacityExhausted);
  }
  try {
    validate_prepared_bindings();
  } catch (...) {
    ready_ = false;
    throw;
  }
  if (detached_source && count > s.commands.size())
    throw std::logic_error("retained insertion command scratch was not reserved");
  if (!detached_source && !prepared_->prepare_commands(count, answer.failure))
    return reject(UpdateStatus::CapacityExhausted);
  std::copy_n(input, count, s.commands.begin());
  const int p = int(limits[Budget::Particles]), g = int(limits[Budget::Fields]), n = p + g,
            edges = int(limits[Budget::Participation]), es = std::max(edges, 1),
            gs = std::max(g, 1),
            bs = int(std::max(s.capacity.command_capacity(), std::uint64_t{1}));
  std::fill(s.validation.begin(), s.validation.end(), 0);
  std::fill_n(s.resolved.begin(), count, RecordHandle{});
  std::copy(s.particle_headers.begin(), s.particle_headers.end(),
            s.prospective_particles.begin());
  std::copy(s.source_masses.begin(), s.source_masses.end(),
            s.prospective_source_masses.begin());
  std::fill(s.prospective_source_counts.begin(),
            s.prospective_source_counts.end(), 0);
  std::copy(s.field_headers.begin(), s.field_headers.end(),
            s.prospective_fields.begin());
  for (int row = 0; row < p; ++row) {
    s.validation[row] = s.particle_headers[row].record >= 0;
    s.destinations[row] = row;
  }
  for (int row = 0; row < g; ++row) {
    s.validation[p + row] = s.field_headers[row].record >= 0;
    s.destinations[p + row] = row;
  }
  detail::PreparedCounts candidate = s.live;
  if (replace_focus)
    candidate.focus = focus_count;
  std::size_t pclaims = 0, gclaims = 0;
  for (std::size_t c = 0; c < count; ++c) {
    const auto &cmd = s.commands[c];
    if ((cmd.exact_mass &&
         ((cmd.operation != UpdateOp::DefineParticle && cmd.operation != UpdateOp::ReweightParticle) ||
          !*cmd.exact_mass)) ||
        (cmd.exact_count &&
         ((cmd.operation != UpdateOp::InsertParticipation &&
           cmd.operation != UpdateOp::ReplaceParticipation) ||
          !*cmd.exact_count)))
      return reject(UpdateStatus::InvalidInput);
    switch (cmd.operation) {
      case UpdateOp::DefineParticle:
        ++pclaims;
        ++candidate.particles;
        break;
      case UpdateOp::ReweightParticle: {
        if (!composed_commit || !independent || !refresh || !cmd.exact_mass ||
            (point && c>=s.staged_points))
          return reject(UpdateStatus::Unsupported);
        const auto h=cmd.first.handle;
        if (cmd.first.command>=0 || !h.context || h.record<0 || h.record>=p ||
            !same(s.particle_headers[h.record],h) || s.validation[h.record]!=1)
          return reject(UpdateStatus::Stale);
        s.validation[h.record]=int(c)+2;
        s.validation[n+h.record]=3;
        s.prospective_source_masses[h.record]=*cmd.exact_mass;
        break;
      }
      case UpdateOp::DefineField:
        ++gclaims;
        ++candidate.fields;
        break;
      case UpdateOp::RetireParticle:
      case UpdateOp::RetireField: {
        const bool particle = cmd.operation == UpdateOp::RetireParticle;
        const auto &headers = particle ? s.particle_headers : s.field_headers;
        const int offset = particle ? 0 : p, end = particle ? p : g;
        const auto h = cmd.first.handle;
        if (cmd.first.command >= 0 || h.record < 0 || h.record >= end ||
            !same(headers[h.record], h) || s.validation[offset + h.record] != 1)
          return reject(UpdateStatus::Stale);
        if (!particle && !replace_focus)
          for (std::size_t f = 0; f < s.live.focus; ++f)
            if (same(s.focal[f], h))
              return reject(UpdateStatus::InvalidInput);
        s.validation[offset + h.record] = -1;
        (particle ? s.prospective_particles
                  : s.prospective_fields)[h.record] = {};
        if (particle) {
          s.prospective_source_masses[h.record] = 0;
          --candidate.particles;
        } else
          --candidate.fields;
        break;
      }
      case UpdateOp::InsertParticipation:
        ++candidate.edges;
        break;
      case UpdateOp::InsertContact:
        ++candidate.contacts;
        break;
      case UpdateOp::ReplaceParticipation:
      case UpdateOp::RemoveParticipation:
      case UpdateOp::RemoveContact: {
        const bool edge = cmd.operation != UpdateOp::RemoveContact;
        const auto live = edge ? s.live.edges : s.live.contacts;
        const int offset = 2 * p + g + (edge ? 0 : edges);
        if (cmd.generation != s.generation || cmd.row >= live)
          return reject(UpdateStatus::Stale);
        if (s.validation[offset + cmd.row])
          return reject(UpdateStatus::InvalidInput);
        s.validation[offset + cmd.row] = int(c + 1);
        if (cmd.operation == UpdateOp::RemoveParticipation)
          --candidate.edges;
        if (!edge)
          --candidate.contacts;
        break;
      }
      case UpdateOp::ReplaceFocus:
        return reject(UpdateStatus::Unsupported);
      default:
        return reject(UpdateStatus::InvalidInput);
    }
  }
  if (s.live.particles + pclaims > limits[Budget::Particles])
    return exhausted(Budget::Particles, s.live.particles + pclaims);
  if (s.live.fields + gclaims > limits[Budget::Fields])
    return exhausted(Budget::Fields, s.live.fields + gclaims);
  if (const auto failure = s.check(candidate, count, bootstrap); failure.exhausted()) {
    answer.failure = failure;
    return reject(UpdateStatus::CapacityExhausted);
  }
  const auto peak = s.live.particles + pclaims + s.live.fields + gclaims +
                    2 * std::max(s.live.edges, candidate.edges) +
                    2 * std::max(s.live.contacts, candidate.contacts) +
                    candidate.focus;
  if (peak > limits[Budget::References])
    return exhausted(Budget::References, peak);
  // Allocate only scratch names here. Native ownership stays in NodeManager.
  for (std::size_t c = 0; c < count; ++c) {
    const auto &cmd = s.commands[c];
    const bool particle = cmd.operation == UpdateOp::DefineParticle;
    if (!particle && cmd.operation != UpdateOp::DefineField)
      continue;
    const auto &old = particle ? s.particle_headers : s.field_headers;
    auto &headers = particle ? s.prospective_particles : s.prospective_fields;
    const int offset = particle ? 0 : p, end = particle ? p : g;
    const auto potential =
        particle ? limits[Budget::Potential] : s.capacity.field_potential();
    if (cmd.address < 0 || std::uint64_t(cmd.address) >= potential ||
        cmd.kind < 1 || cmd.kind > 255)
      return reject(UpdateStatus::InvalidInput);
    for (int row = 0; row < end; ++row) {
      ++answer.structural_visits;
      if ((old[row].record >= 0 && old[row].address == cmd.address) ||
          (headers[row].record >= 0 && headers[row].address == cmd.address))
        return reject(UpdateStatus::InvalidInput);
    }
    if (particle && point && c>=s.staged_points)
      return reject(UpdateStatus::InvalidInput);
    if (particle && !point && mode == PreparedUpdateMode::FixtureCommit) {
      for (int field = 0; field < 12; ++field)
        if (!std::isfinite(s.new_row_values[field * std::size_t(bs) + c]) ||
            (profile_.transactional() &&
             !NumericalProfile::supported_real(
                 s.new_row_values[field * std::size_t(bs) + c])))
          return reject(UpdateStatus::InvalidNumerics);
      if (!(s.new_row_values[kMass * std::size_t(bs) + c] > 0) ||
          s.new_row_values[kRadius * std::size_t(bs) + c] < 0)
        return reject(UpdateStatus::InvalidNumerics);
    }
    int row = 0;
    while (row < end && s.validation[offset + row] != 0)
      ++row;
    if (row == end)
      throw std::logic_error("preflight scratch name invariant");
    s.resolved[c] = {0, c + 1, cmd.address, row};
    headers[row] = s.resolved[c];
    s.validation[offset + row] = int(c) + (particle ? 2 : 3);
    if (particle) {
      s.prospective_source_masses[row] = cmd.exact_mass.value_or(0);
      s.validation[n + row] = 1;
    }
  }
  const auto resolve = [&](const UpdateRef &ref, bool particle,
                           RecordHandle &out) {
    const auto &headers =
        particle ? s.prospective_particles : s.prospective_fields;
    if (ref.command >= 0) {
      if (std::size_t(ref.command) >= count ||
          s.commands[ref.command].operation !=
              (particle ? UpdateOp::DefineParticle : UpdateOp::DefineField))
        return false;
      out = s.resolved[ref.command];
      return true;
    }
    out = ref.handle;
    return out.context && out.record >= 0 && out.record < (particle ? p : g) &&
           same(out, headers[out.record]);
  };
  const auto ledger = [&](bool edge) {
    const auto &old = edge ? s.edges : s.contacts;
    auto &next = edge ? s.prospective_edges : s.prospective_contacts;
    const auto live = edge ? s.live.edges : s.live.contacts;
    const auto final = edge ? candidate.edges : candidate.contacts;
    const auto insert =
        edge ? UpdateOp::InsertParticipation : UpdateOp::InsertContact;
    const int offset = 2 * p + g + (edge ? 0 : edges);
    for (std::size_t c = 0; c < count; ++c)
      if (s.commands[c].operation == insert && s.commands[c].position >= final)
        return false;
    std::size_t source = 0;
    for (std::size_t row = 0; row < final; ++row) {
      const UpdateCommand *command = nullptr;
      for (std::size_t c = 0; c < count; ++c) {
        ++answer.structural_visits;
        if (s.commands[c].operation == insert &&
            s.commands[c].position == row) {
          if (command)
            return false;
          command = &s.commands[c];
        }
      }
      if (!command) {
        while (source < live) {
          const int edit = s.validation[offset + source];
          if (!edit ||
              s.commands[edit - 1].operation == UpdateOp::ReplaceParticipation)
            break;
          ++source;
        }
        if (source == live)
          return false;
        const int edit = s.validation[offset + source];
        if (edit)
          command = &s.commands[edit - 1];
        else {
          next[row] = old[source];
          if (edge) {
            s.prospective_source_counts[row] = s.source_counts[source];
            if (refresh)
              s.refresh_origins[row] = int(source);
          }
        }
        ++source;
      }
      if (command) {
        RelationshipHeader value;
        if (!resolve(command->first, true, value.first) ||
            !resolve(command->second, !edge, value.second))
          return false;
        value.ordinal = command->ordinal;
        value.share = edge ? command->share : 0;
        if (edge) {
          s.prospective_source_counts[row] = command->exact_count.value_or(0);
          if (refresh)
            s.refresh_origins[row] = -int(command - s.commands.data()) - 1;
        }
        if ((edge && (!std::isfinite(value.share) || !(value.share > 0) ||
                      value.share > 1)) ||
            (!edge && same(value.first, value.second)))
          return false;
        next[row] = value;
      }
      // Every retained endpoint must still exist, including unedited rows.
      const auto a = next[row].first, b = next[row].second;
      const auto &second_headers =
          edge ? s.prospective_fields : s.prospective_particles;
      if (a.record < 0 || a.record >= p ||
          !same(a, s.prospective_particles[a.record]) || b.record < 0 ||
          b.record >= (edge ? g : p) || !same(b, second_headers[b.record]))
        return false;
      if (edge && s.prospective_source_counts[row]) {
        const auto denominator = s.prospective_source_masses[a.record];
        const auto numerator = s.prospective_source_counts[row];
        if (!denominator || numerator > denominator ||
            next[row].share !=
                static_cast<float>(static_cast<double>(numerator) /
                                   static_cast<double>(denominator)))
          return false;
      }
    }
    return true;
  };
  if (!ledger(true) || !ledger(false))
    return reject(UpdateStatus::InvalidInput);
  s.candidate_focus_count = candidate.focus;
  std::fill(s.candidate_focus.begin(), s.candidate_focus.end(), 0);
  for (std::size_t i = 0; i < candidate.focus; ++i) {
    RecordHandle selected;
    if (replace_focus) {
      if ((bootstrap && (focus[i].command < 0 || !same(focus[i].handle, RecordHandle{}))) ||
          !resolve(focus[i], false, selected))
        return reject(UpdateStatus::InvalidInput);
    } else {
      selected = s.focal[i];
    }
    if (replace_focus &&
        std::find(s.candidate_focus.begin(), s.candidate_focus.begin() + i,
                  selected.record) != s.candidate_focus.begin() + i)
      return reject(UpdateStatus::InvalidInput);
    if (replace_focus) {
      bool member = false;
      for (std::size_t edge = 0; edge < candidate.edges; ++edge)
        member |= s.prospective_edges[edge].second.record == selected.record;
      if (!member)
        return reject(UpdateStatus::InvalidInput);
    }
    s.candidate_focus[i] = selected.record;
  }
  if (profile_.transactional() &&
      !s.prepare_ratios(true, candidate.edges, answer.structural_visits))
    return reject(UpdateStatus::InvalidInput);
  if (projection) {
    // B2 borrows the existing fully checked prospective source ledger, before
    // any numerical staging, native claim, hierarchy repair or publication.
    // This validates occupancy exclusions, not B3 admission/readiness.
    *projection = {candidate, pclaims, gclaims};
    return reject(UpdateStatus::Ok);
  }
  // A composed selection may add or remove zero-residual genealogy while
  // retaining the same native ledger. Publish that selection at a new generation.
  bool changed =
      composed_commit || pclaims || gclaims || candidate.particles != s.live.particles ||
      candidate.fields != s.live.fields || candidate.edges != s.live.edges ||
      candidate.contacts != s.live.contacts;
  for (std::size_t row = 0; row < std::min(candidate.edges, s.live.edges);
       ++row)
    changed |= !same(s.edges[row], s.prospective_edges[row]) ||
               s.source_counts[row] != s.prospective_source_counts[row];
  for (std::size_t row = 0; row < std::min(candidate.contacts, s.live.contacts);
       ++row)
    changed |= !same(s.contacts[row], s.prospective_contacts[row]);
  if (!changed && !refresh)
    return reject(UpdateStatus::NoChange);
  if (!refresh && s.generation == std::numeric_limits<std::uint64_t>::max()) {
    ready_ = false;
    return reject(UpdateStatus::Unready);
  }
  // Compare each field's logical contribution sequence, not compact ledger
  // indexes. Metadata-only edits and unrelated compaction do not reseed
  // history.
  for (int row = 0; row < g; ++row) {
    if (s.validation[p + row] != 1)
      continue;
    std::size_t a = 0, b = 0;
    for (;;) {
      while (a < s.live.edges && s.edges[a].second.record != row) {
        ++a;
        ++answer.structural_visits;
      }
      while (b < candidate.edges &&
             s.prospective_edges[b].second.record != row) {
        ++b;
        ++answer.structural_visits;
      }
      if (a == s.live.edges && b == candidate.edges)
        break;
      if (a == s.live.edges || b == candidate.edges ||
          !same(s.edges[a].first, s.prospective_edges[b].first) ||
          s.edges[a].share != s.prospective_edges[b].share ||
          (profile_.transactional() &&
           s.source_counts[a] != s.prospective_source_counts[b])) {
        s.validation[p + row] = 2;
        break;
      }
      ++a;
      ++b;
      answer.structural_visits += 2;
    }
  }
  for (const auto &pair :
       {std::make_pair(s.edges.data(), s.live.edges),
        std::make_pair(s.prospective_edges.data(), candidate.edges)})
    for (std::size_t row = 0; row < pair.second; ++row) {
      const auto &edge = pair.first[row];
      const int state = s.validation[p + edge.second.record];
      if (state != 1 && s.validation[edge.first.record] > 0)
        s.validation[n + edge.first.record] |= 1;
    }
  for (std::size_t c = 0; c < count; ++c) {
    const auto &cmd = s.commands[c];
    if (cmd.operation == UpdateOp::InsertContact ||
        cmd.operation == UpdateOp::RemoveContact) {
      RecordHandle a, b;
      if (cmd.operation == UpdateOp::RemoveContact) {
        a = s.contacts[cmd.row].first;
        b = s.contacts[cmd.row].second;
      } else {
        resolve(cmd.first, true, a);
        resolve(cmd.second, true, b);
      }
      if (s.validation[a.record] > 0)
        s.validation[n + a.record] |= 1;
      if (s.validation[b.record] > 0)
        s.validation[n + b.record] |= 1;
    }
  }
  // Candidate group CSR: source order preserved, no numerical-slot sorting.
  auto *offsets = s.prospective_csr.data(), *order = offsets + 2 * gs;
  std::fill_n(offsets, 2 * gs, 0);
  std::fill_n(order, es, 0);
  std::fill(s.counts.begin(), s.counts.end(), 0);
  std::fill(s.candidate_edges.begin(), s.candidate_edges.end(), 0);
  std::fill(s.candidate_shares.begin(), s.candidate_shares.end(), 0);
  for (std::size_t row = 0; row < candidate.edges; ++row) {
    const auto &edge = s.prospective_edges[row];
    s.candidate_edges[row] = edge.first.record;
    s.candidate_edges[es + row] = edge.second.record;
    s.candidate_shares[row] = edge.share;
    ++s.counts[edge.second.record];
  }
  int cursor = 0;
  for (int row = 0; row < g; ++row) {
    offsets[row] = cursor;
    s.cursors[row] = cursor;
    cursor += s.counts[row];
    offsets[gs + row] = cursor;
  }
  for (std::size_t row = 0; row < candidate.edges; ++row)
    order[s.cursors[s.prospective_edges[row].second.record]++] = int(row);
  answer.index_visits += 2 * candidate.edges + g;
  if (refresh) {
    const auto status = live_hierarchy_->prepare_refresh(
        *refresh, candidate, offsets, offsets + gs, count, changed, answer, work_limit, detached_source);
    if (status != UpdateStatus::Ok)
      return reject(status);
    if (s.generation == UINT64_MAX) {
      if (!insertion_preflight) ready_ = false;
      return reject(UpdateStatus::Unready);
    }
  }
  if (insertion_preflight) return reject(UpdateStatus::Ok);
  try {
    auto &s = *prepared_;
    if (refresh) {
      runtime_->synchronize();  // Drain every old packet reader before staging.
      ++answer.synchronizations;
    }
    const auto upload = [&](Ndarray &array, const void *data,
                            std::size_t bytes) {
      engine::upload(array, data, bytes);
      answer.upload_bytes += bytes;
    };
    upload(*s.validation_array, s.validation.data(),
           s.validation.size() * sizeof(int));
    upload(*s.candidate_focus_array, s.candidate_focus.data(),
           s.candidate_focus.size() * sizeof(int));
    upload(*s.candidate_edges_array, s.candidate_edges.data(),
           s.candidate_edges.size() * sizeof(int));
    upload(*s.candidate_shares_array, s.candidate_shares.data(),
           s.candidate_shares.size() * sizeof(float));
    if (!point && mode == PreparedUpdateMode::FixtureCommit)
      upload(*s.new_rows_array, s.new_row_values.data(),
             s.new_row_values.bytes());
    upload(*s.candidate_offsets_array, offsets, 2 * gs * sizeof(int));
    upload(*s.candidate_order_array, order, es * sizeof(int));
    if (profile_.transactional())
      upload(*s.candidate_ratios_array, s.candidate_ratios.data(),
             s.candidate_ratios.size() * sizeof(std::uint64_t));
    if (refresh && !live_hierarchy_->stage_refresh(answer))
      return reject(UpdateStatus::InvalidNumerics);
    launch_update_candidate(refresh != nullptr);
    runtime_->synchronize();
    ++answer.synchronizations;
    engine::readback(*s.candidate_status_array, s.candidate_status.data(),
                     sizeof(s.candidate_status));
    answer.readback_bytes += sizeof(s.candidate_status);
    if (s.candidate_status[0])
      return reject(UpdateStatus::InvalidNumerics);
    if (s.failure_point == 1)
      return reject(UpdateStatus::InvalidInput);
    if (mode != PreparedUpdateMode::FixtureCommit && !independent) {
      if (!placement_->contacts_)
        return reject(UpdateStatus::Unsupported);
      const auto geometry = placement_->contacts_->validate(
          candidate, limits[Budget::GeometryWork]);
      answer.contact_pairs = geometry.contacts;
      answer.contact_work = geometry.required_work;
      answer.readback_bytes += geometry.readback_bytes;
      answer.synchronizations += geometry.synchronizations;
      answer.upload_bytes += placement_->contacts_->upload_bytes();
      answer.failure = geometry.failure;
      if (geometry.status != GeometryStatus::Ok)
        return reject(geometry.status == GeometryStatus::CapacityExhausted
                          ? UpdateStatus::CapacityExhausted
                          : UpdateStatus::InvalidNumerics);
    }
    if (mode == PreparedUpdateMode::GeneratedPreflight ||
        mode == PreparedUpdateMode::BootstrapPreflight)
      return reject(UpdateStatus::Ok);
    // Claims begin mutation, even though no numerical survivor has been
    // written.
    answer.claims.particles_before = s.particles.size();
    answer.claims.fields_before = s.fields.size();
    for (bool particle : {true, false}) {
      std::size_t size = 0;
      for (std::size_t c = 0; c < count; ++c)
        if (s.commands[c].operation ==
            (particle ? UpdateOp::DefineParticle : UpdateOp::DefineField)) {
          s.claim_addresses[size] = s.commands[c].address;
          s.claim_kinds[size] = s.commands[c].kind;
          s.command_indexes[size++] = int(c);
        }
      auto &map = particle ? s.particles : s.fields;
      if (map.define_batch(s.claim_addresses.data(), s.claim_kinds.data(), size,
                           s.results.data()) != engine::RecordStatus::Ok)
        throw std::runtime_error("validated cross-family native claim failed");
      if (size) {
        ++answer.synchronizations;
        answer.upload_bytes += (2 + 5 * size) * sizeof(std::int64_t);
        answer.readback_bytes += (1 + 5 * size) * sizeof(std::int64_t);
      }
      for (std::size_t j = 0; j < size; ++j) {
        const int c = s.command_indexes[j];
        const auto provisional = s.resolved[c];
        const auto &claimed = s.results[j];
        if (generated_commit &&
            (claimed.status != engine::RecordStatus::Ok ||
             claimed.handle.context != map.context() || !claimed.handle.incarnation ||
             claimed.kind != s.commands[c].kind ||
             claimed.handle.address != s.commands[c].address ||
             claimed.handle.record < 0 || claimed.handle.record >= (particle ? p : g) ||
             (particle ? s.particle_headers : s.field_headers)[claimed.handle.record].record >= 0))
          throw std::runtime_error("invalid admission native claim destination");
        s.destinations[(particle ? 0 : p) + provisional.record] =
            s.results[j].handle.record;
        s.resolved[c] = s.results[j].handle;
      }
      if (generated_commit) {
        std::fill(s.counts.begin(), s.counts.end(), 0);
        for (int row = 0; row < (particle ? p : g); ++row) {
          ++answer.structural_visits;
          const int index = (particle ? 0 : p) + row;
          if (s.validation[index] > 0 && ++s.counts[s.destinations[index]] != 1)
            throw std::runtime_error("non-bijective admission claim destinations");
        }
      }
    }
    // Both native families have claimed incoming records; outgoing ownership
    // remains live until the later retirement loop. Read the actual map counts.
    answer.claims.particles_peak = s.particles.size();
    answer.claims.fields_peak = s.fields.size();
    if (s.failure_point == 2)
      throw std::runtime_error("injected failure after native claims");
    upload(*s.destinations_array, s.destinations.data(),
           s.destinations.size() * sizeof(int));
    launch_update_commit(refresh != nullptr);
    if (refresh)
      live_hierarchy_->commit_refresh(answer);
    runtime_->synchronize();
    ++answer.synchronizations;
    engine::readback(*s.candidate_status_array, s.candidate_status.data(),
                     sizeof(s.candidate_status));
    answer.readback_bytes += sizeof(s.candidate_status);
    if (s.candidate_status[0])
      throw std::runtime_error("post-claim numerical invariant failed");
    if (s.failure_point == 3)
      throw std::runtime_error("injected failure after numerical writes");
    const auto actual = [&](RecordHandle h) {
      return h.context ? h : s.resolved[h.incarnation - 1];
    };
    for (std::size_t row = 0; row < candidate.edges; ++row) {
      auto &edge = s.prospective_edges[row];
      edge.first = actual(edge.first);
      edge.second = actual(edge.second);
    }
    for (std::size_t row = 0; row < candidate.contacts; ++row) {
      auto &contact = s.prospective_contacts[row];
      contact.first = actual(contact.first);
      contact.second = actual(contact.second);
    }
    // Commit metadata under the same exclusive owner boundary. An exception
    // below cannot leave a healthy partial generation.
    for (std::size_t c = 0; c < count; ++c) {
      const auto &cmd = s.commands[c];
      if (cmd.operation == UpdateOp::RetireParticle) {
        s.particle_headers[cmd.first.handle.record] = {};
        s.source_masses[cmd.first.handle.record] = 0;
      }
      if (cmd.operation == UpdateOp::RetireField)
        s.field_headers[cmd.first.handle.record] = {};
      if (cmd.operation == UpdateOp::DefineParticle) {
        s.particle_headers[s.resolved[c].record] = s.resolved[c];
        s.source_masses[s.resolved[c].record] = cmd.exact_mass.value_or(0);
      }
      if (cmd.operation == UpdateOp::ReweightParticle)
        s.source_masses[cmd.first.handle.record]=*cmd.exact_mass;
      if (cmd.operation == UpdateOp::DefineField)
        s.field_headers[s.resolved[c].record] = s.resolved[c];
    }
    s.edges.swap(s.prospective_edges);
    s.source_counts.swap(s.prospective_source_counts);
    s.contacts.swap(s.prospective_contacts);
    s.live = candidate;
    if (profile_.transactional()) {
      std::copy_n(s.candidate_ratios.begin(), 2 * es, s.live_ratios.begin());
      std::fill(s.live_ratios.begin() + 2 * es, s.live_ratios.end(), 0);
      for (int row = 0; row < g; ++row)
        if (s.validation[p + row] > 0)
          s.live_ratios[2 * es + s.destinations[p + row]] =
              s.candidate_ratios[2 * es + row];
      upload(*s.live_ratios_array, s.live_ratios.data(),
             s.live_ratios.size() * sizeof(std::uint64_t));
    }
    std::fill(edge_int_data.begin(), edge_int_data.end(), 0);
    std::fill(edge_float_data.begin(), edge_float_data.end(), 0);
    std::fill(contact_int_data.begin(), contact_int_data.end(), 0);
    for (std::size_t row = 0; row < candidate.edges; ++row) {
      edge_int(kEdgeParticle, int(row)) = s.edges[row].first.record;
      edge_int(kEdgeGroup, int(row)) = s.edges[row].second.record;
      edge_float(kShare, int(row)) = s.edges[row].share;
    }
    for (std::size_t row = 0; row < candidate.contacts; ++row) {
      contact_int(kContactA, int(row)) = s.contacts[row].first.record;
      contact_int(kContactB, int(row)) = s.contacts[row].second.record;
    }
    if (path_ == HostPath::BulkCopy) {
      upload(*edge_int_array_, edge_int_data.data(),
             edge_int_data.size() * sizeof(int));
      upload(*edge_float_array_, edge_float_data.data(),
             edge_float_data.size() * sizeof(float));
      if (!point)
        upload(*contact_int_array_, contact_int_data.data(),
               contact_int_data.size() * sizeof(int));
    }
    activity_->index(edge_int_data, contact_int_data);
    answer.index_visits +=
        4 * candidate.edges + 4 * candidate.contacts + 3 * p + g;
    answer.upload_bytes += s.prospective_csr.size() * sizeof(int);
    if (s.failure_point == 4)
      throw std::runtime_error("injected failure after topology writes");
    for (bool particle : {true, false}) {
      std::size_t size = 0;
      for (std::size_t c = 0; c < count; ++c)
        if (s.commands[c].operation ==
            (particle ? UpdateOp::RetireParticle : UpdateOp::RetireField))
          s.retired[size++] = s.commands[c].first.handle;
      auto &map = particle ? s.particles : s.fields;
      if (map.release_batch(s.retired.data(), size, s.results.data()) !=
          engine::RecordStatus::Ok)
        throw std::runtime_error(
            "validated cross-family native retirement failed");
      if (size) {
        ++answer.collections;
        ++answer.synchronizations;
        answer.upload_bytes += (2 + 5 * size) * sizeof(std::int64_t);
        answer.readback_bytes += (1 + 5 * size) * sizeof(std::int64_t);
      }
    }
    answer.claims.particles_after = s.particles.size();
    answer.claims.fields_after = s.fields.size();
    runtime_->synchronize();
    ++answer.synchronizations;
    exposed_ = candidate.particles;
    exposed_fields_ = 0;
    std::fill(s.counts.begin(), s.counts.end(), 0);
    for (std::size_t row = 0; row < candidate.edges; ++row)
      s.counts[s.edges[row].second.record] = 1;
    for (int row = 0; row < g; ++row)
      exposed_fields_ += s.counts[row];
    s.populated = true;
    if (s.failure_point == 5)
      throw std::runtime_error(
          "injected failure before generation publication");
    if (replace_focus) {
      for (std::size_t i = 0; i < candidate.focus; ++i) {
        s.candidate_focus[i] = s.destinations[p + s.candidate_focus[i]];
        s.focal[i] = s.field_headers[s.candidate_focus[i]];
      }
      activity_->set_focus(s.candidate_focus.data(), candidate.focus);
      for (std::size_t i=candidate.focus;i<s.focal.size();++i) s.focal[i]={};
      answer.upload_bytes += s.candidate_focus.size() * sizeof(int);
      ++answer.synchronizations;
    }
    if (generated_commit && !independent) {
      placement_->contacts_->publish(answer);
      if (s.failure_point == 6)
        throw std::runtime_error("injected failure after admission contact publication");
    }
    answer.generation = ++s.generation;
    if (refresh)
      live_hierarchy_->finish_refresh(s.generation);
    answer.claims.sampled = true;
    return reject(UpdateStatus::Ok);
  } catch (...) {
    // Backend failure is never advertised as ordinary invalid input. Mutation
    // includes provisional native ownership, not only numerical writes.
    ready_ = false;
    throw;
  }
}
#include "field/prepared_rebase.inc"
}  // namespace field
