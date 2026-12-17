#include "field/intent_ir.h"
#include "field/live_hierarchy.h"
#include "field/retained_growth.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>
#include <stdexcept>
#include "engine/transfer.h"
#ifdef HCP_WITH_CUDA_QUALIFICATION
#include "engine/device.h"
#endif
#include "field/activity.h"
#include "field/centroid_cascade.h"
#include "field/cascade_source.h"
#include "field/contact_math.h"
#include "field/field.h"
#include "field/numeric_ir.h"
#include "field/prepared_storage.h"

namespace field::detail {
namespace {
using namespace taichi::lang;
enum Config {
  Parent,
  ChildBegin,
  ChildCount,
  SourceBegin,
  SourceCount,
  Field,
  CoverBegin,
  CoverCount,
  MultipleBodies,
  Complement,
  Columns,
  InteractionUnits = Columns
};
constexpr int response_source_column = 4;
constexpr int peer_mass_column = 2;
constexpr int packet_relative_column = 16;
enum RefreshPlan {
  PriorSlot,
  Repair,
  LogicalOrder,
  Present,
  PacketChanged,
  PlanRows
};
// The installed table is sorted by the recipient's native record. Only
// declared recipients occupy a row. The ordered passes start at depth zero.
enum FrameBinding { FrameMember, FrameParent, FramePacket, FrameDepth, FramePinned, FrameColumns };
bool reserves_frames(const PreparedCapacity &capacity) {
  return capacity.owned_positions() &&
         (capacity.composed_objects() || capacity.limits()[Budget::CascadeLinks]);
}
enum Count {
  Errors,
  Visits,
  Publications,
  SourceReads,
  ChildReads,
  ResponseReads,
  RecipientChecks,
  ConservativeWakes,
  WakeInfluenceReads,
  WakeContactReads,
  Counts
};
std::size_t physical(std::uint64_t n) {
  return std::max<std::uint64_t>(n, 1);
}
std::size_t child_capacity(const PreparedCapacity &capacity) {
  return capacity.independent_fields() ? 1 : physical(capacity.limits()[Budget::CascadeLinks]);
}
int config_columns(bool distance) { return Columns + int(distance); }
int response_columns(bool separates) { return 4 + int(separates); }
int weight_columns(bool separates) { return 2 + int(separates); }
int packet_rows(bool composed) { return composed ? 24 : 8; }
ArgLoadStmt *array(IRBuilder &b, int i, DataType t, int rank = 1) {
  return b.create_ndarray_arg_load({i}, t, rank, 0);
}
Stmt *read(IRBuilder &b, ArgLoadStmt *a, std::vector<Stmt *> at) {
  return b.create_global_load(b.create_external_ptr(a, at));
}
void write(IRBuilder &b, ArgLoadStmt *a, std::vector<Stmt *> at, Stmt *v) {
  b.create_global_store(b.create_external_ptr(a, at), v);
}
std::vector<Stmt *> cell(IRBuilder &b, int f, Stmt *n) {
  return {b.get_int32(f), n};
}
Stmt *find_member_frame(IRBuilder &b, ArgLoadStmt *frames, Stmt *count, Stmt *member) {
  auto *first = b.create_local_var(PrimitiveType::i32);
  auto *end = b.create_local_var(PrimitiveType::i32);
  auto *result = b.create_local_var(PrimitiveType::i32);
  b.create_local_store(first, b.get_int32(0));
  b.create_local_store(end, count);
  b.create_local_store(result, b.get_int32(-1));
  {
    auto search = b.get_loop_guard(b.create_while_true());
    auto *low = b.create_local_load(first), *high = b.create_local_load(end);
    {
      auto exhausted = b.get_if_guard(b.create_if(b.create_cmp_ge(low, high)), true);
      b.create_break();
    }
    auto *mid = b.create_add(low, b.create_shr(b.create_sub(high, low), b.get_int32(1)));
    auto *record = read(b, frames, cell(b, FrameMember, mid));
    {
      auto found = b.get_if_guard(b.create_if(b.create_cmp_eq(record, member)), true);
      b.create_local_store(result, mid);
      b.create_break();
    }
    auto *lower = b.create_if(b.create_cmp_lt(record, member));
    {
      auto right = b.get_if_guard(lower, true);
      b.create_local_store(first, b.create_add(mid, b.get_int32(1)));
    }
    {
      auto left = b.get_if_guard(lower, false);
      b.create_local_store(end, mid);
    }
  }
  return b.create_local_load(result);
}
void count(IRBuilder &b, ArgLoadStmt *a, int c) {
  b.create_atomic_add(b.create_external_ptr(a, {b.get_int32(c)}),
                      b.get_int64(1));
}
struct Args {
  ArgLoadStmt *values, *selector, *cfg, *children, *sources, *ratios, *masks,
      *bodies, *groups, *coverage, *influences, *weights, *offsets, *old,
      *stats, *activity, *group_delta, *movement, *owners, *pairs, *a_offsets,
      *a_order, *b_offsets, *b_order;
  Stmt *nodes, *gravity, *op, *stiffness;
  ArgLoadStmt *visits, *group_flags;
  const bool wide, composed;
  Args(IRBuilder &b, bool wide, bool point, bool composed = false) : wide(wide), composed(composed) {
    const auto d = real_type(wide), i = PrimitiveType::i32,
               u = PrimitiveType::u64;
    values = array(b, 0, d, 2);
    selector = array(b, 1, i);
    cfg = array(b, 2, i, 2);
    children = array(b, 3, i);
    sources = array(b, 4, i, 2);
    ratios = array(b, 5, u, 2);
    masks = array(b, 6, u);
    bodies = array(b, 7, d, 2);
    groups = array(b, 8, d, 2);
    coverage = array(b, 9, i);
    influences = array(b, 10, i, 2);
    weights = array(b, 11, u, 2);
    offsets = array(b, 12, i, 2);
    old = array(b, 13, d, 2);
    stats = array(b, 14, PrimitiveType::i64);
    activity = array(b, 15, PrimitiveType::i64);
    group_delta = array(b, 16, d, 2);
    movement = array(b, 17, i);
    owners = array(b, 18, i);
    pairs = point ? nullptr : array(b, 19, i, 2);
    a_offsets = point ? nullptr : array(b, 20, i, 2);
    a_order = point ? nullptr : array(b, 21, i);
    b_offsets = point ? nullptr : array(b, 22, i, 2);
    b_order = point ? nullptr : array(b, 23, i);
    nodes = b.create_arg_load({point ? 19 : 24}, i, false, 0);
    gravity = point ? nullptr : b.create_arg_load({25}, d, false, 0);
    op = b.create_arg_load({point ? 20 : 26}, i, false, 0);
    stiffness = point ? nullptr : b.create_arg_load({27}, d, false, 0);
    visits = array(b, point ? 21 : 28, PrimitiveType::i64, 2);
    group_flags = array(b, point ? 22 : 29, PrimitiveType::i32, 2);
  }
  Stmt *real(IRBuilder &b, double value) const { return real_constant(b,wide,value); }
};
std::vector<engine::Param> signature(bool wide, bool point) {
  using engine::Param;
  const auto d = real_type(wide), i = PrimitiveType::i32,
             u = PrimitiveType::u64, l = PrimitiveType::i64;
  std::vector<Param> params{Param::array(d, 2), Param::array(i),    Param::array(i, 2),
          Param::array(i),    Param::array(i, 2), Param::array(u, 2),
          Param::array(u),    Param::array(d, 2), Param::array(d, 2),
          Param::array(i),    Param::array(i, 2), Param::array(u, 2),
          Param::array(i, 2), Param::array(d, 2), Param::array(l),
          Param::array(l),    Param::array(d, 2), Param::array(i),
          Param::array(i)};
  if (!point)
    params.insert(params.end(),{Param::array(i,2),Param::array(i,2),
                               Param::array(i),Param::array(i,2),Param::array(i)});
  params.push_back(Param::scalar(i));
  if (!point) params.push_back(Param::scalar(d));
  params.push_back(Param::scalar(i));
  if (!point) params.push_back(Param::scalar(d));
  params.insert(params.end(),{Param::array(l,2),Param::array(i,2)});
  return params;
}
std::array<Stmt *, 4> packet(IRBuilder &b, const Args &a, Stmt *node) {
  auto *s = b.create_atomic_or(b.create_external_ptr(a.selector, {node}),
                               b.get_int32(0));
  std::array<Stmt *, 4> out{};
  for (int k = 0; k < 4; ++k)
    out[k] = read(
        b, a.values,
        {b.create_add(b.create_mul(s, b.get_int32(4)), b.get_int32(k)), node});
  return out;
}
using AxisValues = std::array<Stmt *,3>;
struct LocalPoint {
  AxisValues anchor{}, offset{};
  Stmt *scoped{};
  AxisValues relative{};
};
Stmt *packet_row(IRBuilder &b, Stmt *selector, int column) {
  return b.create_add(b.create_mul(selector,b.get_int32(4)),b.get_int32(column));
}
LocalPoint packet_position(IRBuilder &b, ArgLoadStmt *values, Stmt *node,
                           Stmt *selector, bool composed) {
  LocalPoint out;
  for (int k=0;k<3;++k) {
    out.anchor[k]=read(b,values,{packet_row(b,selector,k),node});
    if (composed) {
      out.offset[k]=read(b,values,{packet_row(b,selector,8+k),node});
      out.relative[k]=read(b,values,{packet_row(b,selector,packet_relative_column+k),node});
    }
  }
  if (composed) out.scoped=read(b,values,{packet_row(b,selector,11),node});
  return out;
}
LocalPoint body_position(IRBuilder &b, ArgLoadStmt *values, Stmt *body, bool composed) {
  LocalPoint out;
  for (int k=0;k<3;++k) {
    out.anchor[k]=read(b,values,cell(b,kPosX+k,body));
    if (composed) out.offset[k]=read(b,values,cell(b,kLocalX+k,body));
  }
  if (composed) out.scoped=read(b,values,cell(b,kLocalPosition,body));
  return out;
}
Stmt *local_delta(IRBuilder &b, const LocalPoint &to, const LocalPoint &from, int axis) {
  auto *base=b.create_sub(to.anchor[axis],from.anchor[axis]);
  if (!to.offset[axis] && !from.offset[axis]) return base;
  auto *zero=b.get_float32(0);
  auto *tail=b.create_sub(to.offset[axis] ? to.offset[axis] : zero,
                          from.offset[axis] ? from.offset[axis] : zero);
  return b.create_select(b.create_cmp_ne(tail,zero),b.create_add(base,tail),base);
}
Stmt *common_coordinate(IRBuilder &b, const LocalPoint &point, int axis) {
  if (!point.offset[axis]) return point.anchor[axis];
  return b.create_select(b.create_cmp_ne(point.offset[axis],b.get_float32(0)),
      b.create_add(point.anchor[axis],point.offset[axis]),point.anchor[axis]);
}
#include "field/live_spatial_addresses.inc"
#include "field/live_composed_coordinates.inc"

// The first source is the reduction origin. Each source contributes exactly
// once in that frame, even if its own anchor differs.
class PositionReduction {
 public:
  PositionReduction(IRBuilder &b, bool wide, bool composed,
                    const ComposedCoordinates *geometry = nullptr, Stmt *reference = nullptr)
      : b_(b), wide_(wide), composed_(composed), geometry_(geometry), reference_(reference) {
    for (int k=0;k<3;++k) {
      anchor_[k]=initial();
      sum_[k]=initial();
      if (composed_) offset_[k]=initial();
    }
    if (composed_) scoped_=initial();
  }
  void select_working_unit(ArgLoadStmt *cfg, ArgLoadStmt *sources,
                           ArgLoadStmt *shares, Stmt *node) {
    if (!geometry_) return;

    // Size this field in its shared connector frame. A coarse FP32 probe keeps
    // even the largest connector words and exact 64-bit shares in range. Its
    // sum of absolute terms bounds every axis of every ordered subtotal.
    auto *bound = initial();
    auto *begin = read(b_, cfg, cell(b_, SourceBegin, node));
    auto *length = read(b_, cfg, cell(b_, SourceCount, node));
    {
      // The first source is the reference and has zero displacement.
      auto *loop = b_.create_range_for(b_.get_int32(1), length, false, 1, 0, true);
      auto member = b_.get_loop_guard(loop);
      auto *row = b_.create_add(begin, b_.get_loop_index(loop));
      auto *body = read(b_, sources, cell(b_, 0, row));
      auto *share = b_.create_cast(read(b_, shares, cell(b_, 0, row)), PrimitiveType::f32);
      const auto delta = geometry_->delta(body, reference_, b_.get_float32(0x1p-126f));
      auto *extent = b_.create_max(b_.create_abs(delta[0]),
          b_.create_max(b_.create_abs(delta[1]), b_.create_abs(delta[2])));
      b_.create_local_store(bound,
          b_.create_add(b_.create_local_load(bound), b_.create_mul(share, extent)));
    }

    // Undo the probe's exponent and reserve a bit for peer subtraction.
    // Choose a power of two so conversion itself does not round normal words.
    auto *bits = b_.create_bit_cast(b_.create_local_load(bound), PrimitiveType::u32);
    auto *exponent = b_.create_cast(b_.create_shr(bits, b_.get_uint32(23)), PrimitiveType::i32);
    auto *shift = b_.create_min(b_.create_max(b_.create_sub(exponent, b_.get_int32(127)),
                                           b_.get_int32(0)), b_.get_int32(126));
    const auto power_of_two = [&](Stmt *biased) {
      return b_.create_bit_cast(b_.create_shl(b_.create_cast(biased, PrimitiveType::u32),
                                            b_.get_uint32(23)), PrimitiveType::f32);
    };
    unit_ = power_of_two(b_.create_add(b_.get_int32(127), shift));
    inverse_unit_ = power_of_two(b_.create_sub(b_.get_int32(127), shift));
  }

  void add(Stmt *index, const LocalPoint &position, Stmt *mass, Stmt *body = nullptr) {
    {
      auto first=b_.get_if_guard(b_.create_if(b_.create_cmp_eq(index,b_.get_int32(0))),true);
      for (int k=0;k<3;++k) {
        b_.create_local_store(anchor_[k],position.anchor[k]);
        if (composed_) b_.create_local_store(offset_[k],position.offset[k]);
      }
    }
    if (composed_)
      b_.create_local_store(scoped_,
          b_.create_max(b_.create_local_load(scoped_),position.scoped));
    const auto difference = delta_from_origin(position, body);
    for (int k=0;k<3;++k)
      b_.create_local_store(sum_[k],b_.create_add(b_.create_local_load(sum_[k]),
          b_.create_mul(mass,difference[k])));
  }
  LocalPoint origin() const {
    LocalPoint out;
    for (int k=0;k<3;++k) {
      out.anchor[k]=b_.create_local_load(anchor_[k]);
      if (composed_) out.offset[k]=b_.create_local_load(offset_[k]);
    }
    if (composed_) out.scoped=b_.create_local_load(scoped_);
    return out;
  }
  AxisValues delta_from_origin(const LocalPoint &position, Stmt *body) const {
    if (geometry_ && body) return geometry_->delta(body, reference_, inverse_unit_);
    const auto first = origin();
    AxisValues difference{};
    for (int axis = 0; axis < 3; ++axis)
      difference[axis] = local_delta(b_, position, first, axis);
    return difference;
  }
  bool scoped_geometry() const { return geometry_ != nullptr; }
  Stmt *working_unit() const { return unit_; }
  Stmt *base_units(Stmt *offset) const {
    return unit_ ? b_.create_mul(offset, unit_) : offset;
  }
  AxisValues sum() const {
    return {b_.create_local_load(sum_[0]),b_.create_local_load(sum_[1]),b_.create_local_load(sum_[2])};
  }
  LocalPoint mean(Stmt *mass) const {
    return at_offset(origin(),sum(),mass);
  }
  LocalPoint at_offset(const LocalPoint &origin, const AxisValues &weighted, Stmt *mass) const {
    auto out=origin;
    for (int k=0;k<3;++k) {
      auto *relative=base_units(b_.create_div(weighted[k],mass));
      if (geometry_) out.relative[k]=relative;
      auto *global=b_.create_add(origin.anchor[k],relative);
      out.anchor[k]=global;
      if (composed_) {
        auto *preserve=b_.create_cmp_ne(origin.scoped,b_.get_float32(0));
        out.anchor[k]=b_.create_select(preserve,origin.anchor[k],global);
        out.offset[k]=b_.create_select(preserve,
            b_.create_add(origin.offset[k],relative),b_.get_float32(0));
      }
    }
    return out;
  }
 private:
  AllocaStmt *initial() {
    auto *value=b_.create_local_var(real_type(wide_));
    b_.create_local_store(value,real_constant(b_,wide_,0));
    return value;
  }
  IRBuilder &b_;
  bool wide_, composed_;
  const ComposedCoordinates *geometry_;
  Stmt *reference_;
  Stmt *unit_{}, *inverse_unit_{};
  std::array<AllocaStmt *,3> anchor_{}, offset_{}, sum_{};
  AllocaStmt *scoped_{};
};
std::array<Stmt *, 4> substitute(IRBuilder &b,
                                 Stmt *node,
                                 Stmt *changed,
                                 const std::array<Stmt *, 4> &current,
                                 const std::array<Stmt *, 4> &replacement) {
  std::array<Stmt *, 4> out{};
  for (int k = 0; k < 4; ++k)
    out[k] = b.create_select(b.create_cmp_eq(node, changed), replacement[k],
                             current[k]);
  return out;
}
// One influence is evaluated at a time, with explicit force units. No force
// cache or centroid integration exists. All paired checks share acquired
// inputs.
std::array<Stmt *, 3> contribution(IRBuilder &b,
                                   const Args &a,
                                   Stmt *body,
                                   Stmt *ref,
                                   const std::array<Stmt *, 4> &child,
                                   const std::array<Stmt *, 4> &parent,
                                   bool physical_work = false,
                                   bool scoped_responses = false) {
  std::array<AllocaStmt *, 3> result{};
  for (auto &v : result) {
    v = b.create_local_var(PrimitiveType::f64);
    b.create_local_store(v, b.get_float64(0));
  }
  auto *kind = read(b, a.influences, cell(b, 3, ref));
  auto *inherited = scoped_responses ? b.create_cmp_ne(kind,b.get_int32(0)) : kind;
  auto *node = read(b, a.influences, cell(b, 1, ref));
  auto *pnode = read(b, a.influences, cell(b, 2, ref));
  auto *source_node = b.create_select(inherited, pnode, node);
  Stmt *eligible = b.create_logical_and(
      read(b, a.cfg, cell(b, MultipleBodies, source_node)),
      b.create_logical_or(b.create_cmp_eq(kind, b.get_int32(0)),
                          read(b, a.cfg, cell(b, Complement, node))));
  auto *scoped = scoped_responses
      ? b.create_cmp_eq(kind,b.get_int32(int(LiveResponseKind::ScopedInherited))) : nullptr;
  if (scoped)
    eligible = b.create_select(scoped,
        b.create_logical_and(read(b,a.cfg,cell(b,MultipleBodies,pnode)),
            b.create_cmp_gt(read(b,a.cfg,cell(b,ChildCount,pnode)),b.get_int32(1))),eligible);
  {
    auto nonzero = b.get_if_guard(
        b.create_if(b.create_logical_and(
            eligible, b.create_cmp_ne(a.gravity, b.get_float64(0)))),
        true);
    if (physical_work)
      count(b, a.activity, Forces);
    std::array<Stmt *, 3> delta{};
    Stmt *d2 = b.get_float64(0);
    for (int k = 0; k < 3; ++k) {
      delta[k] = b.create_select(
          inherited, b.create_sub(parent[k], child[k]),
          b.create_sub(child[k], read(b, a.bodies, cell(b, kPosX + k, body))));
      if (scoped)
        delta[k] = b.create_select(scoped,
            b.create_sub(parent[k],read(b,a.bodies,cell(b,kPosX+k,body))),delta[k]);
      d2 = b.create_add(d2, b.create_mul(delta[k], delta[k]));
    }
    auto live = b.get_if_guard(
        b.create_if(b.create_cmp_gt(d2, b.get_float64(0))), true);
    auto *inv = b.create_rsqrt(d2);
    auto *weight = b.create_mul(
        read(b, a.bodies, cell(b, kMass, body)),
        b.create_div(b.create_cast(read(b, a.weights, cell(b, 0, ref)),
                                   PrimitiveType::f64),
                     b.create_cast(read(b, a.weights, cell(b, 1, ref)),
                                   PrimitiveType::f64)));
    auto *mass = b.create_select(inherited, parent[3], child[3]);
    auto *scale = b.create_mul(
        b.create_mul(a.gravity, weight),
        b.create_mul(mass, b.create_mul(inv, b.create_mul(inv, inv))));
    for (auto *v : std::array<Stmt *, 5>{d2, inv, weight, mass, scale})
      mark_nonfinite(b, a.stats, v, Errors);
    for (int k = 0; k < 3; ++k) {
      auto *v = b.create_mul(scale, delta[k]);
      mark_nonfinite(b, a.stats, v, Errors);
      b.create_local_store(result[k], v);
    }
  }
  std::array<Stmt *, 3> out{};
  for (int k = 0; k < 3; ++k)
    out[k] = b.create_local_load(result[k]);
  return out;
}

// Subtract the occurrence's exact share from the completed, anchored position
// sum before division. The inclusive centre has already lost the sum's low bits.
Stmt *return_peer(IRBuilder &b, const Args &a, ArgLoadStmt *peers, Stmt *ref,
                 const PositionReduction &reduction, const LocalPoint &source, Stmt *body = nullptr) {
  const auto type = real_type(a.wide);
  auto *mass = read(b, a.weights, cell(b, peer_mass_column, ref));
  auto *has_peer = b.create_cmp_gt(mass, b.get_uint64(0));
  auto *divisor = b.create_cast(b.create_select(has_peer, mass, b.get_uint64(1)), type);
  auto *share = b.create_cast(read(b, a.weights, cell(b, 0, ref)), type);
  Stmt *changed = b.get_int32(0);
  const auto origin=reduction.origin();
  auto sum=reduction.sum();
  const auto source_delta=reduction.delta_from_origin(source,body);
  for (int k=0;k<3;++k)
    sum[k]=b.create_sub(sum[k],b.create_mul(share,source_delta[k]));
  const bool scoped = reduction.scoped_geometry();
  const auto peer = scoped ? origin : reduction.at_offset(origin, sum, divisor);
  for (int k = 0; k < 3; ++k) {
    auto *point = scoped ? origin.anchor[k] : b.create_select(has_peer, peer.anchor[k], source.anchor[k]);
    mark_nonfinite(b,a.stats,point,Errors,a.wide);
    changed = b.create_logical_or(changed,b.create_cmp_ne(point,read(b,peers,cell(b,k,ref))));
    write(b,peers,cell(b,k,ref),point);
    if (a.composed) {
      auto *local = scoped ? origin.offset[k] : b.create_select(has_peer, peer.offset[k], source.offset[k]);
      mark_nonfinite(b,a.stats,local,Errors,false);
      changed=b.create_logical_or(changed,
          b.create_cmp_ne(local,read(b,peers,cell(b,3+k,ref))));
      write(b,peers,cell(b,3+k,ref),local);
      if (scoped) {
        auto *relative = b.create_select(has_peer, b.create_div(sum[k], divisor), source_delta[k]);
        mark_nonfinite(b,a.stats,relative,Errors,false);
        changed=b.create_logical_or(changed,
            b.create_cmp_ne(relative,read(b,peers,cell(b,kPeerRelative+k,ref))));
        write(b,peers,cell(b,kPeerRelative+k,ref),relative);
      }
    }
  }
  if (scoped) {
    auto *unit = reduction.working_unit();
    changed = b.create_logical_or(changed, b.create_cmp_ne(unit, read(b, peers, cell(b, kPeerUnit, ref))));
    write(b, peers, cell(b, kPeerUnit, ref), unit);
  }
  return b.create_logical_and(has_peer,changed);
}

LocalPoint completed_source_position(IRBuilder &b, const Args &a,
    Stmt *body, ArgLoadStmt *accepted, ArgLoadStmt *position_work) {
  if (!accepted) return body_position(b,a.bodies,body,a.composed);
  LocalPoint xyz;
  std::array<AllocaStmt *, 3> position{};
  std::array<AllocaStmt *, 3> local{};
  for (auto &axis : position) axis=b.create_local_var(PrimitiveType::f32);
  if (a.composed) {
    for (auto &axis : local) axis=b.create_local_var(PrimitiveType::f32);
    xyz.scoped=read(b,accepted,cell(b,kLocalPosition,body));
  }
  auto *written=b.create_if(read(b,position_work,cell(b,0,body)));
  for (bool candidate : {true,false}) {
    auto guard=b.get_if_guard(written,candidate);
    for (int k=0; k<3; ++k)
      b.create_local_store(position[k],read(b,candidate ? a.bodies : accepted,cell(b,kPosX+k,body)));
    if (a.composed)
      for (int k=0;k<3;++k)
        b.create_local_store(local[k],read(b,candidate ? a.bodies : accepted,cell(b,kLocalX+k,body)));
  }
  for (int k=0; k<3; ++k) {
    xyz.anchor[k]=b.create_local_load(position[k]);
    if (a.composed) xyz.offset[k]=b.create_local_load(local[k]);
  }
  return xyz;
}

void publish_target(IRBuilder &b, const Args &a, Stmt *body,
                    NativeSet pending_points, NativeSet dirty_fields,
                    NumericalProfile profile, bool distance, ArgLoadStmt *peers, ArgLoadStmt *accepted,
                    ArgLoadStmt *position_work, ArgLoadStmt *evaluated,
                    ArgLoadStmt *frames, Stmt *frame, Stmt *frame_count,
                    const SpatialRead *spatial) {
  const auto type = real_type(a.wide);
  const auto position=body_position(b,accepted ? accepted : a.bodies,body,a.composed);
  std::optional<ComposedCoordinates> geometry;
  if (a.composed && frames)
    geometry.emplace(b, frames, frame_count, [&](Stmt *record) {
      return body_position(b, accepted, record, true);
    }, spatial);
  AxisValues next_position{}, next_local{};
  std::array<AllocaStmt *, 3> sum{};
  auto *weight = b.create_local_var(distance ? PrimitiveType::u64 : type);
  auto *pinned = frames ? b.create_local_var(PrimitiveType::i32) : nullptr;
  auto *feedback = frames ? b.create_local_var(PrimitiveType::i32) : nullptr;
  if (frames) {
    b.create_local_store(pinned,b.get_int32(0));
    b.create_local_store(feedback,b.get_int32(0));
  }
  auto *advancing = b.create_cmp_gt(a.op, b.get_int32(0));
  auto *share_carry = distance ? b.create_local_var(PrimitiveType::u64) : nullptr;
  b.create_local_store(weight, distance ? b.get_uint64(0) : a.real(b,0));
  if (share_carry) b.create_local_store(share_carry,b.get_uint64(0));
  for (int axis = 0; axis < 3; ++axis) {
    sum[axis] = b.create_local_var(type);
    b.create_local_store(sum[axis], a.real(b,0));
  }
  {
    auto *refs = b.create_range_for(read(b, a.offsets, cell(b, 0, body)),
                                    read(b, a.offsets, cell(b, 1, body)), false,
                                    1, 0, true);
    auto rows = b.get_loop_guard(refs);
    auto *ref = b.get_loop_index(refs);
    auto *node = read(b, a.influences, cell(b, 1, ref));
    const auto target = packet(b, a, node);
    // Use the exact receiving numerator for both membership and preferred points.
    // Each ordered share participates even at zero displacement.
    auto *exact_share = read(b, a.weights, cell(b, 0, ref));
    auto *share = b.create_cast(exact_share, type);
    auto *previous_weight = b.create_local_load(weight);
    auto *next_weight = b.create_add(previous_weight, distance ? exact_share : share);
    if (share_carry) {
      auto *carry = b.create_cast(b.create_cmp_lt(next_weight, previous_weight), PrimitiveType::u64);
      b.create_local_store(share_carry,b.create_add(b.create_local_load(share_carry),carry));
    }
    b.create_local_store(weight,next_weight);
    std::array<Stmt *, 3> offsets{};
    auto centre=LocalPoint{{target[0],target[1],target[2]}, {}, nullptr};
    if (a.composed)
      centre=packet_position(b,a.values,node,read(b,a.selector,{node}),true);
    auto *reference = geometry ? reference_body(b, a.cfg, a.sources, node) : nullptr;
    const auto reference_delta = geometry ? geometry->delta(reference, body) : AxisValues{};
    for (int axis=0;axis<3;++axis)
      offsets[axis]=geometry ? b.create_add(reference_delta[axis],centre.relative[axis])
                             : local_delta(b,centre,position,axis);
    auto *kind = read(b,a.influences,cell(b,3,ref));
    if (frames) {
      auto pin=b.get_if_guard(b.create_if(b.create_cmp_eq(kind,
          b.get_int32(int(LiveResponseKind::PinnedPoint)))),true);
      b.create_local_store(pinned,b.get_int32(1));
      Stmt *nonzero=b.get_int32(0);
      for (int axis=0; axis<3; ++axis)
        nonzero=b.create_logical_or(nonzero,b.create_cmp_ne(common_coordinate(b,centre,axis),a.real(b,0)));
      b.create_local_store(feedback,b.create_logical_and(advancing,nonzero));
    }
    if (distance) {
      std::array<AllocaStmt *, 3> response{};
      for (int axis = 0; axis < 3; ++axis) {
        response[axis] = b.create_local_var(type);
        b.create_local_store(response[axis],offsets[axis]);
      }
      {
        auto attraction = b.get_if_guard(b.create_if(b.create_logical_and(
            b.create_cmp_ne(kind,b.get_int32(int(LiveResponseKind::PreferredPoint))),
            b.create_cmp_ne(kind,b.get_int32(int(LiveResponseKind::PinnedPoint))))),true);
        auto inward = centroid_distance_response(b, offsets, target[3], centroid_stream_strength, a.wide);
        if (peers) {
          auto *remaining = read(b,a.weights,cell(b,peer_mass_column,ref));
          AxisValues peer_delta{};
          Stmt *unit = nullptr;
          if (geometry) {
            unit = read(b, peers, cell(b, kPeerUnit, ref));
            std::array<AllocaStmt *, 3> reference_in_unit{};
            for (int axis = 0; axis < 3; ++axis) {
              reference_in_unit[axis] = b.create_local_var(PrimitiveType::f32);
              b.create_local_store(reference_in_unit[axis], reference_delta[axis]);
            }
            {
              const auto scaled = b.get_if_guard(b.create_if(b.create_cmp_ne(unit, b.get_float32(1))), true);
              const auto delta = geometry->delta(reference, body, b.create_div(b.get_float32(1), unit));
              for (int axis = 0; axis < 3; ++axis)
                b.create_local_store(reference_in_unit[axis], delta[axis]);
            }
            for (int axis = 0; axis < 3; ++axis)
              peer_delta[axis] = b.create_add(b.create_local_load(reference_in_unit[axis]),
                  read(b, peers, cell(b, kPeerRelative + axis, ref)));
          } else {
            LocalPoint peer;
            for (int axis = 0; axis < 3; ++axis) {
              peer.anchor[axis] = read(b, peers, cell(b, axis, ref));
              if (a.composed) peer.offset[axis] = read(b, peers, cell(b, 3 + axis, ref));
              peer_delta[axis] = local_delta(b, peer, position, axis);
            }
          }
          const auto outward = centroid_distance_response(b, peer_delta, b.create_cast(remaining,type),
                                                         centroid_stream_strength, a.wide, unit);
          for (int axis = 0; axis < 3; ++axis)
            inward[axis] = b.create_sub(inward[axis],outward[axis]);
        }
        for (int axis = 0; axis < 3; ++axis)
          b.create_local_store(response[axis],inward[axis]);
      }
      for (int axis = 0; axis < 3; ++axis)
        offsets[axis] = b.create_local_load(response[axis]);
    }
    for (int axis = 0; axis < 3; ++axis) {
      b.create_local_store(sum[axis], b.create_add(b.create_local_load(sum[axis]),
                                                  b.create_mul(share, offsets[axis])));
    }
    count(b, a.stats, ResponseReads);
    count(b, a.activity, ForceRequests);
  }
  Stmt *total = b.create_local_load(weight);
  if (share_carry)
    total=b.create_add(b.create_cast(total,type),b.create_mul(a.real(b,0x1p64),
        b.create_cast(b.create_local_load(share_carry),type)));
  auto *divisor = b.create_select(b.create_cmp_gt(total, a.real(b,0)), total, a.real(b,1));
  std::array<AllocaStmt *, 3> shifts{}, local_shifts{}, anchor_projection{};
  AllocaStmt *parent_moved = nullptr;
  AllocaStmt *pinned_frame = nullptr;
  if (geometry) {
    parent_moved=b.create_local_var(PrimitiveType::i32);
    pinned_frame=b.create_local_var(PrimitiveType::i32);
    b.create_local_store(parent_moved,b.get_int32(0));
    b.create_local_store(pinned_frame,b.get_int32(0));
    for (int axis=0;axis<3;++axis) {
      anchor_projection[axis]=b.create_local_var(type);
      b.create_local_store(anchor_projection[axis],position.anchor[axis]);
    }
  }
  if (frames) {
    for (auto &shift : shifts) {
      shift = b.create_local_var(type);
      b.create_local_store(shift, a.real(b, 0));
    }
    if (a.composed)
      for (auto &shift : local_shifts) {
        shift=b.create_local_var(type);
        b.create_local_store(shift,a.real(b,0));
      }
    auto framed = b.get_if_guard(b.create_if(b.create_cmp_ge(frame, b.get_int32(0))), true);
    auto *parent = read(b, frames, cell(b, FrameParent, frame));
    auto *pinned_parent=b.create_if(read(b,frames,cell(b,FramePinned,frame)));
    {
      auto recenter=b.get_if_guard(pinned_parent,true);
      if (geometry) b.create_local_store(pinned_frame,b.get_int32(1));
      // The construct stays at the origin. Return the correction to that
      // origin through the family frames from the completed member packet.
      auto *node=read(b,frames,cell(b,FramePacket,frame));
      const auto centre=packet_position(b,a.values,node,read(b,a.selector,{node}),a.composed);
      for (int axis=0; axis<3; ++axis) {
        b.create_local_store(shifts[axis],b.create_sub(a.real(b,0),centre.anchor[axis]));
        if (a.composed)
          b.create_local_store(local_shifts[axis],b.create_sub(a.real(b,0),centre.offset[axis]));
      }
    }
    {
      auto transport=b.get_if_guard(pinned_parent,false);
      if (geometry) {
        const auto accepted_parent=completed_source_position(b,a,parent,accepted,position_work);
        for (int axis=0;axis<3;++axis)
          b.create_local_store(anchor_projection[axis],common_coordinate(b,accepted_parent,axis));
        b.create_local_store(parent_moved,b.create_cmp_gt(
            read(b,position_work,cell(b,0,parent)),b.get_int32(1)));
      }
      auto evaluated_parent = b.get_if_guard(b.create_if(b.create_cmp_gt(
          read(b, position_work, cell(b, 0, parent)), b.get_int32(0))), true);
      for (int axis = 0; axis < 3; ++axis) {
        const auto coordinate = cell(b, kPosX + axis, parent);
        b.create_local_store(shifts[axis],
            b.create_sub(read(b, a.bodies, coordinate), read(b, accepted, coordinate)));
        if (a.composed) {
          const auto local=cell(b,kLocalX+axis,parent);
          b.create_local_store(local_shifts[axis],
              b.create_sub(read(b,a.bodies,local),read(b,accepted,local)));
        }
      }
    }
  }
  Stmt *changed = b.get_int32(0), *attempted = b.get_int32(0);
  Stmt *valid = b.get_int32(1);
  const bool directional = profile.retained_rounding == RetainedRounding::Directional;
  const auto moved_coordinate = [&](Stmt *next, Stmt *previous) {
    return directional ? b.create_cmp_ne(b.create_bit_cast(next, PrimitiveType::u32),
                                         b.create_bit_cast(previous, PrimitiveType::u32))
                       : b.create_cmp_ne(next, previous);
  };
  for (int axis = 0; axis < 3; ++axis) {
    Stmt *correction = b.create_div(b.create_local_load(sum[axis]), divisor);
    Stmt *anchor_shift=a.real(b,0);
    Stmt *is_local=a.composed ? b.create_cmp_ne(position.scoped,b.get_float32(0)) : nullptr;
    if (frames) {
      Stmt *shift = b.create_local_load(shifts[axis]);
      if (a.composed) {
        auto *fine=b.create_local_load(local_shifts[axis]);
        auto *whole=b.create_select(b.create_cmp_ne(fine,b.get_float32(0)),
                                     b.create_add(shift,fine),shift);
        if (geometry) {
          // A connector's coordinate is relative to its immediate parent.
          // Only the pinned construct supplies an explicit origin correction.
          auto *own_frame=b.create_logical_and(is_local,
              b.create_logical_not(b.create_local_load(pinned_frame)));
          shift=b.create_select(own_frame,a.real(b,0),whole);
        } else {
          anchor_shift=b.create_select(is_local,shift,a.real(b,0));
          shift=b.create_select(is_local,fine,whole);
        }
      }
      // Target differences already use a common frame. Compose the local
      // correction and the one accepted parent displacement before rounding.
      correction = b.create_select(b.create_cmp_ne(shift, a.real(b, 0)),
                                   b.create_add(correction, shift), correction);
      correction = b.create_select(b.create_local_load(pinned),a.real(b,0),correction);
    }
    Stmt *start=position.anchor[axis];
    if (a.composed)
      start=b.create_select(is_local,position.offset[axis],start);
    auto *target = b.create_add(start, correction);
    if (!accepted)
      mark_nonfinite(b, a.stats, target, Errors, a.wide);
    auto *rounded = !profile.retained_float() ? publish_position(b, target, profile.body_fraction_bits)
        : directional ? publish_retained_directional(b, start, correction, target)
                      : publish_retained_float(b, target);
    Stmt *next = b.create_select(advancing, rounded, start);
    if (a.composed) {
      next_local[axis]=b.create_select(is_local,next,position.offset[axis]);
      Stmt *anchor=b.create_select(b.create_cmp_ne(anchor_shift,b.get_float32(0)),
          b.create_add(position.anchor[axis],anchor_shift),position.anchor[axis]);
      if (geometry) anchor=b.create_local_load(anchor_projection[axis]);
      anchor=b.create_select(advancing,anchor,position.anchor[axis]);
      next=b.create_select(is_local,anchor,next);
      valid=b.create_logical_and(valid,supported_real(b,next_local[axis],false));
    }
    if (accepted) {
      valid = b.create_logical_and(valid, supported_real(b,target,false));
      valid = b.create_logical_and(valid, supported_real(b,next,false));
    } else {
      mark_nonfinite(b, a.stats, next, Errors, a.wide);
      changed = b.create_logical_or(changed, moved_coordinate(next, position.anchor[axis]));
    }
    if (!directional)
      attempted = b.create_logical_or(attempted,
          b.create_logical_and(advancing, b.create_cmp_ne(target, start)));
    if (accepted)
      next_position[axis] = next;
    else
      write(b, a.bodies, cell(b, kPosX + axis, body), next);
  }
  if (accepted) {
    auto *ordinal = b.create_atomic_add(b.create_external_ptr(evaluated,{b.get_int32(0)}),
                                        b.get_int32(1));
    write(b,position_work,cell(b,1,ordinal),body);
    for (int axis = 0; axis < 3; ++axis) {
      auto *next = b.create_select(valid,next_position[axis],position.anchor[axis]);
      changed = b.create_logical_or(changed, moved_coordinate(next, position.anchor[axis]));
      write(b, a.bodies, cell(b, kPosX + axis, body), next);
      if (a.composed) {
        auto *local=b.create_select(valid,next_local[axis],position.offset[axis]);
        changed=b.create_logical_or(changed,moved_coordinate(local,position.offset[axis]));
        write(b,a.bodies,cell(b,kLocalX+axis,body),local);
      }
    }
  }
  if (geometry)
    changed=b.create_logical_or(changed,b.create_logical_and(valid,
        b.create_logical_and(advancing,b.create_local_load(parent_moved))));
  if (accepted) {
    // Valid candidates publish even when the projected word stays fixed.
    auto *state=b.create_select(changed,b.get_int32(2),b.get_int32(1));
    write(b,position_work,cell(b,0,body),b.create_select(valid,state,b.get_int32(-1)));
  }
  if (directional)
    attempted = changed;
  count(b, a.activity, Evaluated);
  {
    auto transition = b.get_if_guard(b.create_if(attempted), true);
    count(b, a.activity, TrialAttempts);
  }
  auto *movement = b.create_if(frames ? b.create_logical_or(changed,b.create_local_load(feedback)) : changed);
  {
    auto moved = b.get_if_guard(movement, true);
    {
      auto accepted_move=b.get_if_guard(b.create_if(changed),true);
      count(b, a.activity, Moved);
    }
    auto *refs = b.create_range_for(read(b, a.offsets, cell(b, 0, body)),
                                    read(b, a.offsets, cell(b, 1, body)), false, 1, 0, true);
    auto rows = b.get_loop_guard(refs);
    auto *ref = b.get_loop_index(refs);
    const auto invalidate_source = [&] {
      auto *node = read(b, a.influences, cell(b, 1, ref));
      dirty_fields.activate(b, read(b, a.cfg, cell(b, Field, node)));
    };
    if (profile.retained_float()) {
      auto *kind = read(b, a.influences, cell(b, 3, ref));
      {
        auto source = b.get_if_guard(b.create_if(b.create_cmp_eq(kind,
            b.get_int32(int(LiveResponseKind::Local)))), true);
        invalidate_source();
      }
      if (frames) {
        auto organizer = b.get_if_guard(b.create_if(b.create_logical_or(
            b.create_cmp_eq(kind,b.get_int32(int(LiveResponseKind::PreferredPoint))),
            b.create_cmp_eq(kind,b.get_int32(int(LiveResponseKind::PinnedPoint))))),true);
        auto *node = read(b, a.influences, cell(b, 1, ref));
        auto *first = read(b, a.cfg, cell(b, CoverBegin, node));
        auto *end = b.create_add(first, read(b, a.cfg, cell(b, CoverCount, node)));
        auto *members = b.create_range_for(first, end, false, 1, 0, true);
        auto coverage = b.get_loop_guard(members);
        auto *member = read(b, a.coverage, {b.get_loop_index(members)});
        count(b, a.activity, AdjacencyVisits);
        auto *binding = find_member_frame(b, frames, frame_count, member);
        auto framed = b.get_if_guard(b.create_if(b.create_cmp_ge(binding, b.get_int32(0))), true);
        auto carried = b.get_if_guard(b.create_if(b.create_cmp_eq(
            read(b, frames, cell(b, FramePacket, binding)), node)), true);
        pending_points.activate(b, member);
      }
    } else {
      invalidate_source();
    }
    count(b, a.activity, AdjacencyVisits);
  }
  {
    auto unchanged = b.get_if_guard(movement, false);
    pending_points.deactivate(b, body);
    count(b, a.activity, Rejected);
  }
}
}  // namespace

void LiveHierarchy::append_layout(const PreparedCapacity &capacity,
                                  std::vector<StorageExtent> &out) {
  const auto &l = capacity.limits();
  const auto &profile = capacity.profile();
  const bool distance = capacity.distance_targets(), separates = capacity.separates_peers();
  if (!l[Budget::LiveResponses])
    return;
  const auto h = physical(l[Budget::CascadeNodes]),
             s = physical(l[Budget::CascadeReferences]),
             u = physical(l[Budget::CascadeCoverage]),
             r = physical(l[Budget::LiveResponses]),
             p = physical(l[Budget::Particles]),
             g = physical(l[Budget::Fields]);
  const auto add = [&](const char *name, std::size_t n, std::size_t bytes,
                       std::size_t copies = 2) {
    if (n > SIZE_MAX / bytes / copies)
      throw std::overflow_error("live hierarchy workspace overflow");
    out.push_back({name, n, bytes, copies, n * bytes * copies});
  };
  add("live-publication-slots", packet_rows(capacity.composed_objects()) * h, profile.bytes(), 1);
  add("live-publication-inspection", packet_rows(capacity.composed_objects()) * h, profile.bytes(), 1);
  add("live-publication-selectors", h, 4);
  add("live-previous-publication", 4 * h, profile.bytes(), 1);
  add("live-previous-inspection", 4 * h, profile.bytes(), 1);
  add("live-node-controls", config_columns(distance) * h, 4);
  add("live-children", child_capacity(capacity), sizeof(int));
  add("live-source-records", 2 * s, 4);
  add("live-source-ratios", 2 * s, 8);
  add("live-fraction-masks", h, 8);
  add("live-coverage-bodies", (1 + separates) * u, 4);
  add("live-response-controls", response_columns(separates) * r, 4);
  add("live-response-ratios", weight_columns(separates) * r, 8);
  if (separates) {
    add("live-peer-centres", live_peer_rows(capacity.composed_objects()) * r, sizeof(float));
    add("live-peer-descriptor", 1, sizeof(Ndarray) + 4 * sizeof(int), 1);
  }
  add("live-response-offsets", 2 * p, 4);
  if (reserves_frames(capacity)) {
    const auto links = physical(l[Budget::CascadeLinks]);
    add("live-member-frames", FrameColumns * links, sizeof(int));
    if (capacity.composed_objects()) {
      add("refresh-composed-frames", FrameColumns * links, sizeof(int), 1);
      add("refresh-composed-frame-descriptor", 1, sizeof(Ndarray)+4*sizeof(int), 1);
      LiveSpatialAddresses::append_layout(out, l[Budget::Particles], links);
    }
    add("refresh-member-frames", FrameColumns * links, sizeof(int), 1);
    add("live-member-frame-descriptor", 1, sizeof(Ndarray) + 4 * sizeof(int), 1);
  }
  add("live-movement-fields", g, 4);
  add("live-field-owners", g, 4);
  add("live-field-inspection", h, 4, 1);
  add("live-response-observation", 10 * r, sizeof(double));
  if (!capacity.direct_targets())
    add("live-intent-observation", 13 * p, sizeof(double));
  add("live-response-identities", 4 * r, sizeof(int), 1);
  add("live-response-fractions", 2 * r, sizeof(std::uint64_t), 1);
  add("live-counters", Counts, 8);
  add("live-node-observations", 2 * h, 8);
  add("live-node-identities", h, sizeof(CascadeNode), 1);
  add("live-source-identities", s, sizeof(CascadeSourceRow), 1);
  add("live-logical-order", h, sizeof(int), 1);
  add("refresh-slots", packet_rows(capacity.composed_objects()) * h, profile.bytes(), 1);
  add("refresh-selectors", h, sizeof(int), 1);
  add("refresh-history", 4 * h, profile.bytes(), 1);
  add("refresh-node-controls", config_columns(distance) * h, sizeof(int));
  add("refresh-children", child_capacity(capacity), sizeof(int));
  add("refresh-sources", 2 * s, sizeof(int));
  add("refresh-source-ratios", 2 * s, sizeof(std::uint64_t));
  add("refresh-masks", h, sizeof(std::uint64_t));
  add("refresh-plan", PlanRows * h, sizeof(int));
  add("refresh-ranks", h, sizeof(int), 1);
  add("refresh-node-identities", 2 * h, sizeof(CascadeNode), 1);
  add("refresh-source-identities", s, sizeof(CascadeSourceRow), 1);
  add("refresh-exact-coverage", u, sizeof(CascadeCoverage), 1);
  add("refresh-coverage-sums", u, sizeof(std::uint64_t), 1);
  add("refresh-coverage-bodies", (1 + separates) * u, sizeof(int), 1);
  add("refresh-response-controls", response_columns(separates) * r, sizeof(int), 1);
  add("refresh-response-ratios", weight_columns(separates) * r, sizeof(std::uint64_t), 1);
  if (separates) {
    add("refresh-field-mass", h, sizeof(std::uint64_t), 1);
    add("refresh-recipient-sources", u, sizeof(int), 1);
  }
  add("refresh-response-offsets", 2 * p, sizeof(int), 1);
  add("refresh-movement-fields", g, sizeof(int), 1);
  add("refresh-owners", g, sizeof(int), 1);
}

struct LiveHierarchy::Impl {
  Harness &h;
  const int H, S, U, R, P, G, L;
  const int frame_capacity;
  const bool distance, separates, composed;
  bool bound{};
  bool scoped_nibble_rows{};
  // Local qualification only; normal builds continue to refuse CUDA C3.
  bool cuda_qualification_device{};
  std::uint64_t generation{}, nodes{}, responses{}, references{};
  std::size_t frame_count{};
  int frame_depth{};
  LiveHierarchyInspection inspection;
  LiveResponseInspection response_inspection;
  std::unique_ptr<Ndarray> response_observation;
  engine::CompiledKernel response_kernel;
  LiveIntentInspection intent_inspection;
  std::unique_ptr<Ndarray> intent_observation;
  engine::CompiledKernel intent_kernel;
  std::vector<int> cfg, children, sources, coverage, influences, offsets, movement,
      owners, frames;
  std::vector<std::uint64_t> ratios, masks, weights;
  std::vector<CascadeSourceRow> source_headers;
  std::array<std::unique_ptr<Ndarray>, 20> owned;
  std::array<Ndarray *, 19> arrays{};
  std::unique_ptr<Ndarray> frame_array, peer_points;
  std::unique_ptr<LiveSpatialAddresses> spatial;
  struct Refresh {
    std::vector<int> cfg, children, sources, coverage, influences, offsets,
        movement, owners, plan, rank, frames, recipient_sources;
    std::vector<std::uint64_t> ratios, masks, weights, coverage_sum, field_mass;
    std::vector<CascadeNode> nodes, proposed;
    std::vector<CascadeSourceRow> source_headers;
    std::vector<CascadeCoverage> exact;
    std::array<std::unique_ptr<Ndarray>, 9> arrays;
    std::unique_ptr<Ndarray> frame_candidates;
    engine::CompiledKernel candidate, commit;
    std::size_t count{}, responses{}, frame_count{};
    int outer_count{};
    int frame_depth{};
    std::uint64_t reference_peak{};
    bool scoped_nibble_rows{}, relative_starts{};
    explicit Refresh(Impl &a)
        : cfg(config_columns(a.distance) * a.H),
          children(a.L),
          sources(2 * a.S),
          coverage((1 + a.separates) * a.U),
          influences(response_columns(a.separates) * a.R),
          offsets(2 * std::max(a.P, 1)),
          movement(std::max(a.G, 1)),
          owners(std::max(a.G, 1), -1),
          plan(PlanRows * a.H),
          rank(a.H),
          frames(a.frames.size()),
          recipient_sources(a.separates ? a.U : 0),
          ratios(2 * a.S),
          masks(a.H),
          weights(weight_columns(a.separates) * a.R),
          coverage_sum(a.U),
          field_mass(a.separates ? a.H : 0),
          nodes(a.H),
          proposed(a.H),
          source_headers(a.S),
          exact(a.U) {
    }
  };
  std::unique_ptr<Refresh> refresh;
  engine::CompiledKernel force_kernel, poll_kernel, command_kernel, initialize_peers;
  Impl(Harness &owner, const PreparedCapacity &capacity, bool source_only = false)
      : h(owner),
        H(int(physical(capacity.limits()[Budget::CascadeNodes]))),
        S(int(physical(
            capacity.limits()[Budget::CascadeReferences]))),
        U(int(
            physical(capacity.limits()[Budget::CascadeCoverage]))),
        R(int(physical(capacity.limits()[Budget::LiveResponses]))),
        P(int(capacity.limits()[Budget::Particles])),
        G(int(capacity.limits()[Budget::Fields])),
        L(int(child_capacity(capacity))),
        frame_capacity(reserves_frames(capacity) ? int(physical(capacity.limits()[Budget::CascadeLinks])) : 0),
        distance(capacity.distance_targets()), separates(capacity.separates_peers()),
        composed(capacity.composed_objects()),
        cfg(config_columns(distance) * H),
        children(L),
        sources(2 * S),
        coverage((1 + separates) * U),
        influences(response_columns(separates) * R),
        offsets(2 * std::max(P, 1)),
        movement(std::max(G, 1)),
        owners(std::max(G, 1), -1),
        frames(FrameColumns * std::size_t(frame_capacity)),
        ratios(2 * S),
        masks(H),
        weights(weight_columns(separates) * R),
        source_headers(S) {
    inspection.nodes.resize(H);
    inspection.order.resize(H);
    inspection.fields.resize(H);
    if (source_only) {
      refresh = std::make_unique<Refresh>(*this);
      return;
    }
#ifdef HCP_WITH_CUDA_QUALIFICATION
    if (h.runtime_->on_cuda()) {
      const auto device = engine::bound_cuda_device();
      cuda_qualification_device =
          device.name == "NVIDIA GeForce GTX 1070" &&
          device.compute_capability_major == 6 &&
          device.compute_capability_minor == 1;
    }
#endif
    if (h.profile_.wide()) {
      inspection.slots.resize(8 * H);
      inspection.previous.resize(4 * H);
    } else {
      inspection.slots32.resize(packet_rows(composed) * H);
      inspection.previous32.resize(4 * H);
    }
    inspection.selectors.resize(H);
    inspection.visits.resize(2 * H);
    response_inspection.values.resize(std::size_t(10) * R);
    response_inspection.identities.resize(std::size_t(4) * R);
    response_inspection.fractions.resize(std::size_t(2) * R);
    response_observation = std::make_unique<Ndarray>(
        &h.runtime_->program(), PrimitiveType::f64, std::vector<int>{10, R});
    h.runtime_->program().fill_ndarray_fast_u32(response_observation.get(), 0);
    if (!h.prepared_->capacity.direct_targets()) {
      intent_inspection.values.resize(std::size_t(13) * std::max(P, 1));
      intent_observation = std::make_unique<Ndarray>(
          &h.runtime_->program(), PrimitiveType::f64, std::vector<int>{13, std::max(P, 1)});
      h.runtime_->program().fill_ndarray_fast_u32(intent_observation.get(), 0);
    }
    const auto real = h.real_type();
    const std::array<DataType, 19> types{
        real, PrimitiveType::i32, PrimitiveType::i32,
        PrimitiveType::i32, PrimitiveType::i32, PrimitiveType::u64,
        PrimitiveType::u64, real, real,
        PrimitiveType::i32, PrimitiveType::i32, PrimitiveType::u64,
        PrimitiveType::i32, real, PrimitiveType::i64,
        PrimitiveType::i64, real, PrimitiveType::i32,
        PrimitiveType::i32};
    const std::array<std::vector<int>, 19> shapes{
        {{packet_rows(composed), H},
         {H},
         {config_columns(distance), H},
         {L},
         {2, S},
         {2, S},
         {H},
         {h.particle_components(), std::max(P, 1)},
         {kGroupFieldCount, std::max(G, 1)},
         {(1 + separates) * U},
         {response_columns(separates), R},
         {weight_columns(separates), R},
         {2, std::max(P, 1)},
         {4, H},
         {Counts},
         {TrialCounterCount},
         {6, std::max(G, 1)},
         {std::max(G, 1)},
         {std::max(G, 1)}}};
    for (int i = 0; i < 19; ++i) {
      if (i == 7 || i == 8 || i == 15 || i == 16)
        continue;
      owned[i] = std::make_unique<Ndarray>(&h.runtime_->program(), types[i],
                                           shapes[i]);
      arrays[i] = owned[i].get();
      h.runtime_->program().fill_ndarray_fast_u32(arrays[i], 0);
    }
    if (!frames.empty()) {
      frame_array = std::make_unique<Ndarray>(&h.runtime_->program(), PrimitiveType::i32,
                                              std::vector<int>{FrameColumns, frame_capacity});
      h.runtime_->program().fill_ndarray_fast_u32(frame_array.get(), 0);
      if (composed)
        spatial = std::make_unique<LiveSpatialAddresses>(*h.runtime_, P, frame_capacity);
    }
    if (separates) {
      peer_points = std::make_unique<Ndarray>(&h.runtime_->program(), PrimitiveType::f32,
                                             std::vector<int>{live_peer_rows(composed),R});
      h.runtime_->program().fill_ndarray_fast_u32(peer_points.get(), 0);
      prepare_initial_peers();
    }
    owned[19] = std::make_unique<Ndarray>(
        &h.runtime_->program(), PrimitiveType::i64, std::vector<int>{2, H});
    h.runtime_->program().fill_ndarray_fast_u32(owned[19].get(), 0);
    auto kernels =
        build_kernels(h.activity_->particle_activity, h.activity_->centroids);
    force_kernel = std::move(kernels[0]);
    poll_kernel = std::move(kernels[1]);
    command_kernel = std::move(kernels[2]);
    prepare_refresh_execution();
    prepare_response_observation();
    observe_responses(0);
    if (intent_observation) {
      prepare_intent_observation();
      observe_intent(0, 0);
    }
    launch(command_kernel, 0, 0);
    launch(force_kernel, 0, -1);
    launch(poll_kernel, 0, -1);
    h.runtime_->synchronize();
  }
  int &config(int c, int n) {
    return cfg[c * H + n];
  }
  std::array<engine::CompiledKernel, 3> build_kernels(NativeSet, NativeSet,
      bool owned_positions = false);
  void prepare_refresh_execution();
  void copy_retained_ledger_from(const Impl &);
  UpdateStatus plan_refresh(PreparedSourceStorage &, const LiveRefreshSpec &, const PreparedCounts &,
      const int *group_begins, const int *group_ends, std::size_t commands, bool changed,
      UpdateResult &, std::uint64_t work_limit);
  void prepare_response_observation();
  void prepare_intent_observation();
  void prepare_initial_peers();
  void seed_peer_points();
  void build_spatial(int count, const Ndarray *candidate = nullptr, const Ndarray *work = nullptr) {
    spatial->build([&](taichi::lang::LaunchContextBuilder &ctx, int argument) {
      h.bind(ctx, argument, h.particle_array_.get(), h.particle_values_,
             {h.particle_components(), std::max(P, 1)});
    }, *frame_array, count, candidate, work);
  }
  void observe_intent(double gravity, int count) {
    auto invocation = intent_kernel.invocation(true);
    auto &c = invocation.get();
    if (!c.prepared) {
      c.set_arg_ndarray({0}, *response_observation);
      c.set_arg_ndarray({1}, *arrays[11]);
      c.set_arg_ndarray({2}, *arrays[12]);
      c.set_arg_ndarray({3}, *intent_observation);
    }
    engine::argument_float(c, 4, gravity);
    engine::argument_int(c, 5, count);
    intent_kernel.launch(c);
  }
  void observe_responses(int count) {
    auto invocation = response_kernel.invocation(!spatial);
    auto &c = invocation.get();
    const bool point = h.prepared_->capacity.direct_targets();
    if (!c.prepared)
      c.set_arg_ndarray({point ? 23 : 30}, *response_observation);
    if (composed && frame_array) {
      if (!c.prepared) c.set_arg_ndarray({25},*frame_array);
      engine::argument_int(c,26,frame_count);
    }
    if (spatial) spatial->bind(c, 27, false);
    bind_execution(c,0,0,0);
    engine::argument_int(c, point ? 24 : 31, count);
    response_kernel.launch(c);
  }
  void launch_refresh(bool commit);
  Ndarray *input_array(int input) const {
    switch (input) {
      case 7:
        return h.particle_array_.get();
      case 8:
        return h.group_array_.get();
      case 15:
        return h.activity_->counters.get();
      case 16:
        return h.activity_->group_delta.get();
      case 19:
        return h.contact_int_array_.get();
      case 20:
        return h.activity_->contact_a_offsets.get();
      case 21:
        return h.activity_->contact_a_edges.get();
      case 22:
        return h.activity_->contact_b_offsets.get();
      case 23:
        return h.activity_->contact_b_edges.get();
      case 28:
        return owned[19].get();
      case 29:
        return h.activity_->group_flags.get();
      default:
        return arrays.at(input);
    }
  }
  void bind_input(LaunchContextBuilder &c, int argument, int input) const {
    if (input == 7)
      h.bind(c, argument, h.particle_array_.get(), h.particle_values_,
             {h.particle_components(), std::max(P, 1)});
    else if (input == 8)
      h.bind(c, argument, h.group_array_.get(), h.group_values_,
             {kGroupFieldCount, std::max(G, 1)});
    else if (input == 19)
      h.bind(c, argument, h.contact_int_array_.get(), h.contact_int_data,
             {kContactIntFieldCount, std::max(h.contacts_, 1)});
    else
      c.set_arg_ndarray({argument}, *input_array(input));
  }
  void launch(engine::CompiledKernel &kernel,
              double gravity,
              int op,
              double stiffness = 0) {
    auto call = kernel.invocation(true);
    auto &c = call.get();
    if (!c.prepared && separates && (&kernel == &force_kernel || &kernel == &poll_kernel))
      c.set_arg_ndarray({23}, *peer_points);
    bind_execution(c,gravity,op,stiffness);
    kernel.launch(c);
  }
  void bind_execution(LaunchContextBuilder &c,double gravity,int op,double stiffness) const {
    const bool point = h.prepared_->capacity.direct_targets();
    if (!c.prepared) {
      for (int i = 0; i < (point ? 19 : 24); ++i)
        bind_input(c, i, i);
      bind_input(c,point ? 21 : 28,28);
      bind_input(c,point ? 22 : 29,29);
    }
    engine::argument_int(c,point ? 19 : 24,nodes);
    engine::argument_int(c,point ? 20 : 26,op);
    if (!point) {
      engine::argument_float(c,25,gravity);
      engine::argument_float(c,27,stiffness);
    }
  }
};

void LiveHierarchy::Impl::prepare_initial_peers() {
  IRBuilder b;
  Args a(b,false,true,composed);
  auto *peers=array(b,23,PrimitiveType::f32,2);
  std::optional<SpatialRead> addresses;
  if (spatial) addresses.emplace(b, 26, P);
  std::optional<ComposedCoordinates> geometry;
  if (composed && frame_array)
    geometry.emplace(b,array(b,24,PrimitiveType::i32,2),
        b.create_arg_load({25},PrimitiveType::i32,false,0),
        [&](Stmt *body) { return body_position(b,a.bodies,body,true); },
        addresses ? &*addresses : nullptr);
  write(b,a.stats,{b.get_int32(Errors)},b.get_int64(0));
  {
    auto *loop=b.create_range_for(b.get_int32(0),b.get_int32(H),false,h.runtime_->cpu_threads());
    auto scope=b.get_loop_guard(loop);
    auto *node=b.get_loop_index(loop);
    auto *cover_count=read(b,a.cfg,cell(b,CoverCount,node));
    auto present=b.get_if_guard(b.create_if(cover_count),true);
    const auto real=PrimitiveType::f32;
    PositionReduction reduction(b,false,a.composed,geometry ? &*geometry : nullptr,
        geometry ? reference_body(b,a.cfg,a.sources,node) : nullptr);
    reduction.select_working_unit(a.cfg, a.sources, a.ratios, node);
    {
      // Centroid streams use independent fields with a direct source ledger.
      auto *begin=read(b,a.cfg,cell(b,SourceBegin,node));
      auto *length=read(b,a.cfg,cell(b,SourceCount,node));
      auto *rows=b.create_range_for(b.get_int32(0),length,false,1,0,true);
      auto row=b.get_loop_guard(rows);
      auto *index=b.get_loop_index(rows);
      auto *source=b.create_add(begin,index);
      auto *body=read(b,a.sources,cell(b,0,source));
      const auto position=completed_source_position(b,a,body,nullptr,nullptr);
      auto *mass=b.create_cast(read(b,a.ratios,cell(b,0,source)),real);
      reduction.add(index,position,mass,body);
    }
    auto *begin=read(b,a.cfg,cell(b,CoverBegin,node));
    auto *recipients=b.create_range_for(b.get_int32(0),cover_count,false,1,0,true);
    auto recipient=b.get_loop_guard(recipients);
    auto *index=b.create_add(begin,b.get_loop_index(recipients));
    auto *ref=read(b,a.coverage,{b.create_add(b.get_int32(U),index)});
    auto *source=read(b,a.influences,cell(b,response_source_column,ref));
    return_peer(b,a,peers,ref,reduction,completed_source_position(b,a,source,nullptr,nullptr),source);
  }
  auto signature_args=signature(false,true);
  signature_args.push_back(engine::Param::array(PrimitiveType::f32,2));
  if (geometry) {
    signature_args.push_back(engine::Param::array(PrimitiveType::i32,2));
    signature_args.push_back(engine::Param::scalar(PrimitiveType::i32));
  }
  if (addresses) SpatialRead::parameters(signature_args);
  initialize_peers=engine::CompiledKernel(*h.runtime_,"live_hierarchy_seed_peers",b.extract_ir(),
                                            signature_args,engine::MathMode::Strict);
}

void LiveHierarchy::Impl::seed_peer_points() {
  auto call=initialize_peers.invocation(!spatial);
  auto &ctx=call.get();
  if (!ctx.prepared) ctx.set_arg_ndarray({23},*peer_points);
  if (composed && frame_array) {
    if (!ctx.prepared) ctx.set_arg_ndarray({24},*frame_array);
    // Membership claims are installed before the refresh ledger is swapped.
    engine::argument_int(ctx,25,refresh->frame_count);
  }
  if (spatial) spatial->bind(ctx, 26, false);
  bind_execution(ctx,0,0,0);
  initialize_peers.launch(ctx);
  h.runtime_->synchronize();
  std::array<std::int64_t, Counts> stats{};
  engine::readback(*arrays[14],stats.data(),sizeof(stats));
  if (stats[Errors]) throw std::runtime_error("nonfinite initial peer centre");
}

void LiveHierarchy::Impl::prepare_intent_observation() {
  IRBuilder b;
  auto *source = array(b, 0, PrimitiveType::f64, 2);
  auto *fractions = array(b, 1, PrimitiveType::u64, 2);
  auto *ranges = array(b, 2, PrimitiveType::i32, 2);
  auto *out = array(b, 3, PrimitiveType::f64, 2);
  auto *gravity = b.create_arg_load({4}, PrimitiveType::f64, false, 0);
  auto *count = b.create_arg_load({5}, PrimitiveType::i32, false, 0);
  auto *loop = b.create_range_for(b.get_int32(0), count, false, h.runtime_->cpu_threads());
  {
    auto scope = b.get_loop_guard(loop);
    auto *body = b.get_loop_index(loop);
    auto *begin = read(b, ranges, cell(b, 0, body));
    auto *end = read(b, ranges, cell(b, 1, body));
    IntentAccumulator candidate(b);
    std::array<AllocaStmt *, 3> position{};
    for (auto &v : position) v = candidate.variable(PrimitiveType::f64, b.get_float64(0));
    auto *rows = b.create_range_for(begin, end, false, 1, 0, true);
    {
      auto row_scope = b.get_loop_guard(rows);
      auto *ref = b.get_loop_index(rows);
      std::array<Stmt *, 3> d{};
      for (int k = 0; k < 3; ++k) {
        d[k] = read(b, source, cell(b, k, ref));
        b.create_local_store(position[k], read(b, source, cell(b, 3+k, ref)));
      }
      candidate.fail(b.create_cmp_eq(read(b, source, cell(b, 9, ref)), b.get_float64(0)));
      auto *g = candidate.checked(gravity);
      auto *mass = candidate.checked(read(b, source, cell(b, 6, ref)));
      auto *field_mass = candidate.checked(read(b, source, cell(b, 7, ref)));
      auto *numerator = read(b, fractions, cell(b, 0, ref));
      auto *denominator = read(b, fractions, cell(b, 1, ref));
      candidate.fail(b.create_cmp_lt(g, b.get_float64(0)));
      candidate.fail(b.create_cmp_le(mass, b.get_float64(0)));
      candidate.fail(b.create_cmp_le(field_mass, b.get_float64(0)));
      candidate.fail(b.create_cmp_eq(numerator, b.get_uint64(0)));
      auto *den_ok = b.create_cmp_ne(denominator, b.get_uint64(0));
      candidate.fail(b.create_logical_not(den_ok));
      auto *share = candidate.divide(b.create_cast(numerator, PrimitiveType::f64),
          b.create_cast(b.create_select(den_ok, denominator, b.get_uint64(1)), PrimitiveType::f64));
      // Inactive structural rows still validate inputs; do not evaluate a
      // coupling product for them (nor reinterpret them as coincident sources).
      auto *coupling = candidate.variable(PrimitiveType::f64, b.get_float64(0));
      {
        auto active = b.get_if_guard(b.create_if(b.create_cmp_ne(
            read(b, source, cell(b, 8, ref)), b.get_float64(0))), true);
        b.create_local_store(coupling, candidate.mul(candidate.mul(g, candidate.mul(mass, share)), field_mass));
      }
      candidate.append(d, b.create_local_load(coupling));
    }
    std::array<Stmt *, 3> x{};
    for (int k = 0; k < 3; ++k) x[k] = b.create_local_load(position[k]);
    const auto values = candidate.finish(x);
    for (int k = 0; k < 13; ++k)
      write(b, out, cell(b, k, body), b.create_cast(values[k], PrimitiveType::f64));
  }
  intent_kernel = engine::CompiledKernel(*h.runtime_,
      "live_intent_observation_" + std::to_string(h.activity_->centroids.cells->id), b.extract_ir(),
      {engine::Param::array(PrimitiveType::f64, 2), engine::Param::array(PrimitiveType::u64, 2),
       engine::Param::array(PrimitiveType::i32, 2), engine::Param::array(PrimitiveType::f64, 2),
       engine::Param::scalar(PrimitiveType::f64), engine::Param::scalar(PrimitiveType::i32)},
      engine::MathMode::Strict);
}
void LiveHierarchy::Impl::prepare_response_observation() {
  IRBuilder b;
  const bool scoped_responses = h.prepared_->capacity.scoped_responses();
  const bool point = h.prepared_->capacity.direct_targets();
  Args a(b, h.profile_.wide(),point,composed);
  auto *out = array(b, point ? 23 : 30, PrimitiveType::f64, 2);
  auto *n = b.create_arg_load({point ? 24 : 31}, PrimitiveType::i32, false, 0);
  std::optional<SpatialRead> addresses;
  if (spatial) addresses.emplace(b, 27, P);
  std::optional<ComposedCoordinates> geometry;
  if (composed && frame_array)
    geometry.emplace(b,array(b,25,PrimitiveType::i32,2),
        b.create_arg_load({26},PrimitiveType::i32,false,0),
        [&](Stmt *body) { return body_position(b,a.bodies,body,true); },
        addresses ? &*addresses : nullptr);
  auto *loop = b.create_range_for(b.get_int32(0), n, false, h.runtime_->cpu_threads());
  {
    auto scope = b.get_loop_guard(loop);
    auto *ref = b.get_loop_index(loop);
    auto *body = read(b, a.influences, cell(b, 0, ref));
    auto *node = read(b, a.influences, cell(b, 1, ref));
    auto *parent = read(b, a.influences, cell(b, 2, ref));
    auto *kind = read(b, a.influences, cell(b, 3, ref));
    auto *inherited = point ? b.get_int32(0) :
        scoped_responses ? b.create_cmp_ne(kind,b.get_int32(0)) : kind;
    auto *scoped = scoped_responses
        ? b.create_cmp_eq(kind,b.get_int32(int(LiveResponseKind::ScopedInherited))) : nullptr;
    auto child = packet(b, a, node), ancestor = packet(b, a, parent);
    const auto recipient=body_position(b,a.bodies,body,a.composed);
    const auto centre=a.composed ?
        packet_position(b,a.values,node,read(b,a.selector,{node}),true) : LocalPoint{};
    const auto relative=geometry ? field_delta(b,a,*geometry,node,body,centre.relative) : AxisValues{};
    Stmt *valid = b.get_int32(1);
    for (auto *v : child) valid = b.create_logical_and(valid, supported_real(b, v, a.wide));
    for (auto *v : ancestor) valid = b.create_logical_and(valid, supported_real(b, v, a.wide));
    for (int k = 0; k < 3; ++k) {
      auto *position = common_coordinate(b,recipient,k);
      auto *left = b.create_select(inherited, ancestor[k], child[k]);
      auto *right = b.create_select(inherited, child[k], position);
      if (scoped) right = b.create_select(scoped,position,right);
      auto *d = geometry ? relative[k]
          : a.composed ? local_delta(b,centre,recipient,k) : b.create_sub(left,right);
      valid = b.create_logical_and(valid, supported_real(b, position, a.wide));
      valid = b.create_logical_and(valid, supported_real(b, d, a.wide));
      if (!a.composed)
        valid = b.create_logical_and(valid, b.create_logical_not(
            b.create_logical_and(b.create_cmp_eq(d, a.real(b,0)),
                                 b.create_cmp_ne(left, right))));
      write(b, out, cell(b, k, ref), b.create_cast(d, PrimitiveType::f64));
      write(b, out, cell(b, 3 + k, ref), b.create_cast(position, PrimitiveType::f64));
    }
    auto *mass = h.prepared_->capacity.direct_targets()
        ? b.create_cast(read(b, a.weights, cell(b, 1, ref)), PrimitiveType::f64)
        : b.create_cast(read(b, a.bodies, cell(b, kMass, body)), PrimitiveType::f64);
    valid = b.create_logical_and(valid, supported_real(b, mass));
    write(b, out, cell(b, 6, ref), mass);
    write(b, out, cell(b, 7, ref),
          b.create_cast(b.create_select(inherited, ancestor[3], child[3]), PrimitiveType::f64));
    auto *source_node = b.create_select(inherited, parent, node);
    Stmt *eligible = b.create_logical_and(read(b, a.cfg, cell(b, MultipleBodies, source_node)),
        b.create_logical_or(b.create_cmp_eq(kind, b.get_int32(0)),
                            read(b, a.cfg, cell(b, Complement, node))));
    if (point)
      eligible = b.create_logical_or(eligible,b.create_logical_or(
          b.create_cmp_eq(kind,b.get_int32(int(LiveResponseKind::PreferredPoint))),
          b.create_cmp_eq(kind,b.get_int32(int(LiveResponseKind::PinnedPoint)))));
    if (scoped)
      eligible = b.create_select(scoped,
          b.create_logical_and(read(b,a.cfg,cell(b,MultipleBodies,parent)),
              b.create_cmp_gt(read(b,a.cfg,cell(b,ChildCount,parent)),b.get_int32(1))),eligible);
    write(b, out, cell(b, 8, ref), b.create_select(eligible, b.get_float64(1), b.get_float64(0)));
    write(b, out, cell(b, 9, ref), b.create_select(valid, b.get_float64(1), b.get_float64(0)));
  }
  auto params = signature(h.profile_.wide(),point);
  params.push_back(engine::Param::array(PrimitiveType::f64, 2));
  params.push_back(engine::Param::scalar(PrimitiveType::i32));
  if (geometry) {
    params.push_back(engine::Param::array(PrimitiveType::i32,2));
    params.push_back(engine::Param::scalar(PrimitiveType::i32));
  }
  if (addresses) SpatialRead::parameters(params);
  response_kernel = engine::CompiledKernel(*h.runtime_,
      "live_response_observation_" + std::to_string(h.activity_->centroids.cells->id),
      b.extract_ir(), params, engine::MathMode::Strict);
}

std::array<engine::CompiledKernel, 3> LiveHierarchy::Impl::build_kernels(
    NativeSet particle_selection,
    NativeSet centroid_selection, bool owned_positions) {
  std::array<engine::CompiledKernel, 3> kernels;
  const auto suffix = std::to_string(centroid_selection.cells->id);
  const int threads = h.runtime_->cpu_threads();
  const bool scoped_rows = h.prepared_->capacity.scoped_rows();
  const bool scoped_responses = h.prepared_->capacity.scoped_responses();
  const bool direct_targets = h.prepared_->capacity.direct_targets();
  auto position_signature = signature(h.profile_.wide(),direct_targets);
  if (owned_positions) {
    position_signature.push_back(engine::Param::array(PrimitiveType::f32,2));
    position_signature.push_back(engine::Param::array(PrimitiveType::i32,2));
  }
  {
    IRBuilder b;
    Args a(b, h.profile_.wide(),direct_targets,composed);
    auto *reset = b.create_if(b.create_cmp_eq(a.op, b.get_int32(0)));
    {
      auto guard = b.get_if_guard(reset, true);
      for (int k = 0; k < Counts; ++k)
        write(b, a.stats, {b.get_int32(k)}, b.get_int64(0));
    }
    {
      auto guard = b.get_if_guard(reset, false);
      auto *loop = b.create_range_for(b.get_int32(0), a.nodes, false, threads);
      auto row_scope = b.get_loop_guard(loop);
      auto *node = b.get_loop_index(loop);
      auto *f = read(b, a.cfg, cell(b, Field, node));
      write(b, a.group_flags, cell(b, Flagged, f), b.get_int32(0));
      write(b, a.group_flags, cell(b, Changed, f), b.get_int32(0));
      for (int k = kAccX; k <= kAccM; ++k)
        write(b, a.groups, cell(b, k, f), a.real(b,0));
      for (int k = 0; k < 4; ++k) {
        auto *previous = read(b, a.groups, cell(b, k, f));
        write(b, a.old, cell(b, k, node), previous);
        write(b, a.groups, cell(b, k, f), read(b, a.values, cell(b, k, node)));
        if (k < 3) {
          write(b, a.group_delta, cell(b, 3 + k, f), previous);
          write(b, a.group_delta, cell(b, k, f), a.real(b,0));
        }
      }
    }
    kernels[2] = engine::CompiledKernel(
        *h.runtime_, "live_hierarchy_control_" + suffix, b.extract_ir(),
        signature(h.profile_.wide(),direct_targets), engine::MathMode::Strict);
  }
  {
    IRBuilder b;
    Args a(b, h.profile_.wide(),direct_targets,composed);
    auto *accepted = owned_positions ? array(b,23,PrimitiveType::f32,2) : nullptr;
    auto *position_work = owned_positions ? array(b,24,PrimitiveType::i32,2) : nullptr;
    auto *evaluated = owned_positions ? array(b,25,PrimitiveType::i32) : nullptr;
    auto *frames = owned_positions && frame_array ? array(b,26,PrimitiveType::i32,2) : nullptr;
    auto *depth = frames ? b.create_arg_load({27}, PrimitiveType::i32, false, 0) : nullptr;
    auto *frame_count = frames ? b.create_arg_load({28}, PrimitiveType::i32, false, 0) : nullptr;
    auto *peers = separates ? array(b,frames ? 29 : owned_positions ? 26 : 23,PrimitiveType::f32,2) : nullptr;
    std::optional<SpatialRead> addresses;
    if (frames && spatial) addresses.emplace(b, 29 + int(separates), P);
    auto *loop = b.create_struct_for(particle_selection.cells, false, threads);
    auto scope = b.get_loop_guard(loop);
    auto *body = b.get_loop_index(loop);
    if (direct_targets) {
      const auto publish = [&](Stmt *frame) {
        publish_target(b, a, body, particle_selection, centroid_selection, h.profile_,
                       distance, peers, accepted, position_work, evaluated, frames, frame, frame_count,
                       addresses ? &*addresses : nullptr);
      };
      if (frames) {
        auto *frame = find_member_frame(b, frames, frame_count, body);
        auto *body_depth = b.create_local_var(PrimitiveType::i32);
        b.create_local_store(body_depth, b.get_int32(0));
        {
          auto framed = b.get_if_guard(b.create_if(b.create_cmp_ge(frame, b.get_int32(0))), true);
          b.create_local_store(body_depth, read(b, frames, cell(b, FrameDepth, frame)));
        }
        auto pass = b.get_if_guard(b.create_if(b.create_cmp_eq(
            b.create_local_load(body_depth), depth)), true);
        publish(frame);
      } else {
        publish(nullptr);
      }
    } else {
      auto *refs = b.create_range_for(read(b, a.offsets, cell(b, 0, body)),
                                      read(b, a.offsets, cell(b, 1, body)), false,
                                      1, 0, true);
      auto ref_scope = b.get_loop_guard(refs);
      auto *ref = b.get_loop_index(refs);
      auto *node = read(b, a.influences, cell(b, 1, ref));
      auto child = packet(b, a, node);
      // A local row uses its own node as the harmless second packet. This keeps
      // the reader path uniform and never indexes a negative root parent.
      auto parent = packet(b, a, read(b, a.influences, cell(b, 2, ref)));
      auto f = contribution(b, a, body, ref, child, parent, true, scoped_responses);
      count(b, a.stats, ResponseReads);
      count(b, a.activity, ForceRequests);
      for (int k = 0; k < 3; ++k)
        write(b, a.bodies, cell(b, kForceX + k, body),
              b.create_add(read(b, a.bodies, cell(b, kForceX + k, body)), f[k]));
    }
    auto target_signature = position_signature;
    if (owned_positions)
      target_signature.push_back(engine::Param::array(PrimitiveType::i32));
    if (frames) {
      target_signature.push_back(engine::Param::array(PrimitiveType::i32, 2));
      target_signature.push_back(engine::Param::scalar(PrimitiveType::i32));
      target_signature.push_back(engine::Param::scalar(PrimitiveType::i32));
    }
    if (peers) target_signature.push_back(engine::Param::array(PrimitiveType::f32,2));
    if (addresses) SpatialRead::parameters(target_signature);
    kernels[0] = engine::CompiledKernel(
        *h.runtime_, (direct_targets ? "live_hierarchy_target_" : "live_hierarchy_force_") + suffix,
        b.extract_ir(),
        target_signature, engine::MathMode::Strict);
  }
  {
    IRBuilder b;
    Args a(b, h.profile_.wide(),direct_targets,composed);
    auto *accepted = owned_positions ? array(b,23,PrimitiveType::f32,2) : nullptr;
    auto *position_work = owned_positions ? array(b,24,PrimitiveType::i32,2) : nullptr;
    const int peer_index=int(position_signature.size());
    auto *peers = separates ? array(b,peer_index,PrimitiveType::f32,2) : nullptr;
    const int frame_index=peer_index+int(separates);
    std::optional<SpatialRead> addresses;
    if (spatial && owned_positions) addresses.emplace(b, frame_index + 2, P);
    std::optional<ComposedCoordinates> geometry;
    if (composed && owned_positions && frame_array)
      geometry.emplace(b,array(b,frame_index,PrimitiveType::i32,2),
          b.create_arg_load({frame_index+1},PrimitiveType::i32,false,0),
          [&](Stmt *body) { return completed_source_position(b,a,body,accepted,position_work); },
          addresses ? &*addresses : nullptr);
    auto *loop =
        b.create_struct_for(centroid_selection.cells, false, threads, 1);
    auto scope = b.get_loop_guard(loop);
    auto *field = b.get_loop_index(loop);
    auto *node = read(b, a.owners, {field});
    auto target = b.get_if_guard(
        b.create_if(b.create_logical_and(
            b.create_cmp_ge(node, b.get_int32(0)),
            b.create_logical_or(b.create_cmp_lt(a.op, b.get_int32(0)),
                                b.create_cmp_eq(node, a.op)))),
        true);
    centroid_selection.deactivate(b, field);
    write(b, a.group_flags, cell(b, Flagged, field), b.get_int32(1));
    write(b, a.group_flags, cell(b, Changed, field), b.get_int32(0));
    for (int k = kAccX; k <= kAccM; ++k)
      write(b, a.groups, cell(b, k, field), a.real(b, 0));
    b.create_atomic_add(b.create_external_ptr(a.visits, cell(b, 0, node)),
                        b.get_int64(1));
    count(b, a.stats, Visits);
    count(b, a.activity, Recomputed);
    count(b, a.activity, GroupGateEntries);
    count(b, a.activity, Flags);
    auto *selector = b.create_atomic_or(
        b.create_external_ptr(a.selector, {node}), b.get_int32(0));
    std::array<Stmt *, 4> old{};
    for (int k = 0; k < 4; ++k)
      old[k] = read(
          b, a.values,
          {b.create_add(b.create_mul(selector, b.get_int32(4)), b.get_int32(k)),
           node});
    auto *mass = b.create_local_var(h.real_type());
    b.create_local_store(mass, a.real(b,0));
    PositionReduction reduction(b,a.wide,a.composed,geometry ? &*geometry : nullptr,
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
        source_body=body;
        position=completed_source_position(b,a,body,accepted,position_work);
        std::copy(position.anchor.begin(),position.anchor.end(),value.begin());
        value[3] = direct_targets || !a.wide
            ? static_cast<Stmt *>(b.create_cast(read(b, a.ratios, cell(b, 0, source)), h.real_type()))
            : b.create_mul(
            read(b, a.bodies, cell(b, kMass, body)),
            b.create_div(b.create_cast(read(b, a.ratios, cell(b, 0, source)),
                                       PrimitiveType::f64),
                         b.create_cast(read(b, a.ratios, cell(b, 1, source)),
                                       PrimitiveType::f64)));
        count(b, a.stats, SourceReads);
        return value;
      };
      std::array<Stmt *, 4> value{};
      if (parent && !scoped_rows) {
        auto *child=read(b,a.children,{ref});
        value = packet(b, a, child);
        if (a.composed)
          position=packet_position(b,a.values,child,read(b,a.selector,{child}),true);
        count(b, a.stats, ChildReads);
      } else if (parent) {
        auto *child = read(b, a.children, {ref});
        std::array<AllocaStmt *,4> term{};
        for (auto &v : term) v = b.create_local_var(PrimitiveType::f64);
        auto *whole = b.create_if(b.create_cmp_ge(child,b.get_int32(0)));
        {
          auto packet_scope = b.get_if_guard(whole,true);
          const auto v = packet(b,a,child);
          for (int k=0; k<4; ++k) b.create_local_store(term[k],v[k]);
          count(b,a.stats,ChildReads);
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
      count(b, a.activity, ReducedEdges);
      for (auto *v : value)
        mark_nonfinite(b, a.stats, v, Errors, a.wide);
      {
        auto bad = b.get_if_guard(
            b.create_if(b.create_cmp_le(value[3], a.real(b,0))), true);
        count(b, a.stats, Errors);
      }
      if (!a.composed) position={{value[0],value[1],value[2]}, {}, nullptr};
      reduction.add(index,position,value[3],parent ? nullptr : source_body);
      b.create_local_store(mass,
                           b.create_add(b.create_local_load(mass), value[3]));
    }
    std::array<Stmt *, 4> next{};
    next[3] = b.create_local_load(mass);
    const auto centre=reduction.mean(next[3]);
    Stmt *changed = b.create_cmp_ne(next[3], old[3]);
    for (int k = 0; k < 3; ++k) {
      auto *trial=centre.anchor[k];
      next[k] = !a.wide ? static_cast<Stmt *>(trial) : b.create_bit_cast(
          b.create_and(b.create_bit_cast(trial, PrimitiveType::u64),
                       read(b, a.masks, {node})),
          PrimitiveType::f64);
      mark_nonfinite(b, a.stats, trial, Errors, a.wide);
      mark_nonfinite(b, a.stats, next[k], Errors, a.wide);
      changed = b.create_logical_or(changed, b.create_cmp_ne(next[k], old[k]));
      if (a.composed) {
        mark_nonfinite(b,a.stats,centre.offset[k],Errors,false);
        if (geometry) {
          mark_nonfinite(b,a.stats,centre.relative[k],Errors,false);
          changed=b.create_logical_or(changed,b.create_cmp_ne(
              centre.relative[k],read(b,a.values,{packet_row(b,selector,packet_relative_column+k),node})));
        }
        changed=b.create_logical_or(changed,b.create_cmp_ne(
            centre.offset[k],read(b,a.values,{packet_row(b,selector,8+k),node})));
      }
    }
    if (a.composed)
      changed=b.create_logical_or(changed,b.create_cmp_ne(
          centre.scoped,read(b,a.values,{packet_row(b,selector,11),node})));
    mark_nonfinite(b, a.stats, next[3], Errors, a.wide);
    {
    auto publish = b.get_if_guard(b.create_if(changed), true);
    write(b, a.group_flags, cell(b, Changed, field), b.get_int32(1));
    auto *slot = b.create_xor(selector, b.get_int32(1));
    for (int k = 0; k < 4; ++k) {
      write(b, a.old, cell(b, k, node), old[k]);
      write(b, a.values,
            {b.create_add(b.create_mul(slot, b.get_int32(4)), b.get_int32(k)),
             node},
            next[k]);
      write(b, a.groups, cell(b, k, field),
            a.composed && k<3 ? common_coordinate(b,centre,k) : next[k]);
      if (k < 3)
        write(b, a.group_delta, cell(b, 3 + k, field), old[k]);
    }
    if (a.composed) {
      for (int k=0;k<3;++k) {
        write(b,a.values,{packet_row(b,slot,8+k),node},centre.offset[k]);
        if (geometry) write(b,a.values,{packet_row(b,slot,packet_relative_column+k),node},centre.relative[k]);
      }
      write(b,a.values,{packet_row(b,slot,11),node},centre.scoped);
    }
    b.create_atomic_xor(b.create_external_ptr(a.selector, {node}),
                        b.get_int32(1));
    b.create_atomic_add(b.create_external_ptr(a.visits, cell(b, 1, node)),
                        b.get_int64(1));
    count(b, a.stats, Publications);
    {
      auto *parent = read(b, a.cfg, cell(b, Parent, node));
      auto has_parent = b.get_if_guard(
          b.create_if(b.create_cmp_ge(parent, b.get_int32(0))), true);
      centroid_selection.activate(b, read(b, a.cfg, cell(b, Field, parent)));
    }
    }
    auto return_to_recipients=b.get_if_guard(b.create_if(peers ? b.get_int32(1) : changed),true);
    auto *begin = read(b, a.cfg, cell(b, CoverBegin, node));
    auto *recipients = b.create_range_for(
        b.get_int32(0), read(b, a.cfg, cell(b, CoverCount, node)), false, 1, 0,
        true);
    auto recipient = b.get_loop_guard(recipients);
    auto *body = read(b, a.coverage,
                      {b.create_add(begin, b.get_loop_index(recipients))});
    count(b, a.stats, RecipientChecks);
    count(b, a.activity, GeometryChecks);
    count(b, a.activity, AdjacencyVisits);
    if (direct_targets) {
      if (peers) {
        auto *index=b.create_add(begin,b.get_loop_index(recipients));
        auto *ref=read(b,a.coverage,{b.create_add(b.get_int32(U),index)});
        auto *source=read(b,a.influences,cell(b,response_source_column,ref));
        auto *peer_changed=return_peer(b,a,peers,ref,reduction,
            completed_source_position(b,a,source,accepted,position_work),source);
        auto wake=b.get_if_guard(b.create_if(b.create_logical_or(changed,peer_changed)),true);
        particle_selection.activate(b,body);
      } else {
        particle_selection.activate(b, body);
      }
    } else {
      std::array<AllocaStmt *, 3> before{}, after{};
      for (int k = 0; k < 3; ++k) {
        before[k] = b.create_local_var(PrimitiveType::f64);
        after[k] = b.create_local_var(PrimitiveType::f64);
        b.create_local_store(before[k], b.get_float64(0));
        b.create_local_store(after[k], b.get_float64(0));
      }
      {
        auto *refs = b.create_range_for(read(b, a.offsets, cell(b, 0, body)),
                                        read(b, a.offsets, cell(b, 1, body)),
                                        false, 1, 0, true);
        auto refs_scope = b.get_loop_guard(refs);
        auto *ref = b.get_loop_index(refs);
        count(b, a.stats, WakeInfluenceReads);
        auto *cn = read(b, a.influences, cell(b, 1, ref)),
             *pn = read(b, a.influences, cell(b, 2, ref));
        auto c = packet(b, a, cn), p = packet(b, a, pn);
        auto f0 = contribution(b, a, body, ref, substitute(b, cn, node, c, old),
                               substitute(b, pn, node, p, old), false, scoped_responses);
        auto f1 = contribution(b, a, body, ref, substitute(b, cn, node, c, next),
                               substitute(b, pn, node, p, next), false, scoped_responses);
        for (int k = 0; k < 3; ++k) {
          b.create_local_store(
              before[k], b.create_add(b.create_local_load(before[k]), f0[k]));
          b.create_local_store(
              after[k], b.create_add(b.create_local_load(after[k]), f1[k]));
        }
      }
      Stmt *different = b.create_cmp_ne(next[3], old[3]);
      for (int k = 0; k < 3; ++k)
        different = b.create_logical_or(
            different, b.create_cmp_ne(b.create_local_load(before[k]),
                                       b.create_local_load(after[k])));
      // Pairwise deletion from a mixed publication set cannot by itself certify
      // that the cumulative input equals the body's last evaluated input. Retain
      // the existing kForce baseline and compare a fresh complete combined force,
      // with canonical contacts. No new force cache or activity registry is
      // needed.
      for (int side = 0; side < 2; ++side) {
        auto *off = side ? a.b_offsets : a.a_offsets,
             *order = side ? a.b_order : a.a_order;
        auto *contacts =
            b.create_range_for(read(b, off, cell(b, 0, body)),
                               read(b, off, cell(b, 1, body)), false, 1, 0, true);
        auto contact = b.get_loop_guard(contacts);
        count(b, a.stats, WakeContactReads);
        auto *pair = read(b, order, {b.get_loop_index(contacts)});
        auto *pa = read(b, a.pairs, cell(b, kContactA, pair));
        auto *pb = read(b, a.pairs, cell(b, kContactB, pair));
        std::array<Stmt *, 3> delta{};
        for (int k = 0; k < 3; ++k)
          delta[k] = b.create_sub(read(b, a.bodies, cell(b, kPosX + k, pb)),
                                  read(b, a.bodies, cell(b, kPosX + k, pa)));
        const auto geom =
            contact_geometry(b, delta, read(b, a.bodies, cell(b, kRadius, pa)),
                             read(b, a.bodies, cell(b, kRadius, pb)), true);
        auto *scale =
            b.create_neg(b.create_mul(b.create_mul(a.stiffness, geom.penetration),
                                      b.create_mul(geom.live, geom.inverse)));
        for (int k = 0; k < 3; ++k) {
          Stmt *force = b.create_mul(scale, delta[k]);
          if (side)
            force = b.create_neg(force);
          b.create_local_store(
              after[k], b.create_add(b.create_local_load(after[k]), force));
        }
      }
      Stmt *baseline_changed = b.get_int32(0);
      for (int k = 0; k < 3; ++k) {
        auto *current = b.create_local_load(after[k]);
        mark_nonfinite(b, a.stats, current, Errors);
        baseline_changed = b.create_logical_or(
            baseline_changed,
            b.create_cmp_ne(current,
                            read(b, a.bodies, cell(b, kForceX + k, body))));
      }
      {
        auto conservative = b.get_if_guard(
            b.create_if(b.create_logical_and(b.create_logical_not(different),
                                             baseline_changed)),
            true);
        count(b, a.stats, ConservativeWakes);
      }
      auto wake = b.get_if_guard(
          b.create_if(b.create_logical_or(different, baseline_changed)), true);
      particle_selection.activate(b, body);
    }
    auto poll_signature=position_signature;
    if (peers) poll_signature.push_back(engine::Param::array(PrimitiveType::f32,2));
    if (geometry) {
      poll_signature.push_back(engine::Param::array(PrimitiveType::i32,2));
      poll_signature.push_back(engine::Param::scalar(PrimitiveType::i32));
    }
    if (addresses) SpatialRead::parameters(poll_signature);
    kernels[1] = engine::CompiledKernel(
        *h.runtime_, "live_hierarchy_poll_" + suffix, b.extract_ir(),
        poll_signature, engine::MathMode::Strict);
  }
  return kernels;
}

LiveHierarchy::LiveHierarchy(Harness &h) : impl_(std::make_unique<Impl>(h,h.prepared_->capacity)) {
}
LiveHierarchy::~LiveHierarchy() = default;
bool LiveHierarchy::installed() const {
  return impl_->bound;
}

void LiveHierarchy::Impl::copy_retained_ledger_from(const Impl &source) {
  copy_retained_rows(source.cfg, cfg, config_columns(distance));
  copy_retained_rows(source.children, children);
  copy_retained_rows(source.sources, sources, 2);
  copy_retained_rows(source.ratios, ratios, 2);
  copy_retained_rows(source.masks, masks);
  copy_retained_rows(source.coverage, coverage, 1 + separates);
  copy_retained_rows(source.influences, influences, response_columns(separates));
  copy_retained_rows(source.weights, weights, weight_columns(separates));
  copy_retained_rows(source.offsets, offsets, 2);
  copy_retained_rows(source.frames, frames, FrameColumns);
  copy_retained_rows(source.movement, movement);
  copy_retained_rows(source.owners, owners);
  copy_retained_rows(source.source_headers, source_headers);
  copy_retained_rows(source.inspection.order, inspection.order);
  copy_retained_rows(source.inspection.nodes, inspection.nodes);
  copy_retained_rows(source.inspection.fields, inspection.fields);

  bound = source.bound;
  generation = source.generation;
  nodes = source.nodes;
  references = source.references;
  responses = source.responses;
  frame_count = source.frame_count;
  frame_depth = source.frame_depth;
  scoped_nibble_rows = source.scoped_nibble_rows;
  inspection.node_count = source.inspection.node_count;
}

void LiveHierarchy::copy_retained_state_from(const LiveHierarchy &old) {
  const auto &source = *old.impl_;
  auto &next = *impl_;
  old.validate();
  next.copy_retained_ledger_from(source);
  // Packet banks, selectors and history belong to the live hierarchy. Copy
  // installed arrays into the previously bound destinations, leaving refresh
  // and observation scratch fresh in the staged execution.
  for (std::size_t i = 0; i < source.owned.size(); ++i)
    if (source.owned[i]) copy_retained_array(*source.owned[i], *next.owned[i]);
  if (source.frame_array) copy_retained_array(*source.frame_array, *next.frame_array);
  if (source.peer_points) copy_retained_array(*source.peer_points, *next.peer_points);
  if (next.spatial) {
    if (const auto failure = next.spatial->reserve(*next.h.prepared_, source.spatial->count());
        failure.exhausted())
      throw CapacityError(failure);
    next.spatial->copy_records(*source.spatial);
    next.build_spatial(int(next.frame_count));
  }
  validate();
}

std::uint64_t LiveHierarchy::response_count() const {
  return impl_->responses;
}
void LiveHierarchy::validate() const {
  if (impl_->bound && impl_->generation != impl_->h.prepared_->generation)
    throw std::logic_error("live hierarchy source generation changed");
}
std::size_t LiveHierarchy::binding_bytes() const {
  return impl_->force_kernel.prepared_bytes() +
         impl_->poll_kernel.prepared_bytes() +
         impl_->command_kernel.prepared_bytes() +
         impl_->response_kernel.prepared_bytes() +
         impl_->intent_kernel.prepared_bytes() +
         impl_->initialize_peers.prepared_bytes() +
         impl_->refresh->candidate.prepared_bytes() +
         impl_->refresh->commit.prepared_bytes();
}
std::array<const engine::CompiledKernel *, 3> LiveHierarchy::kernels() const {
  return {&impl_->force_kernel, &impl_->poll_kernel, &impl_->command_kernel};
}
std::array<engine::CompiledKernel, 3> LiveHierarchy::build_kernels(
    NativeSet particles,
    NativeSet centroids, bool owned_positions) {
  return impl_->build_kernels(particles, centroids,owned_positions);
}
void LiveHierarchy::bind_input(LaunchContextBuilder &c,
                               int argument,
                               int input) const {
  impl_->bind_input(c, argument, input);
}
Ndarray *LiveHierarchy::input_array(int input) const {
  return impl_->input_array(input);
}
std::size_t LiveHierarchy::fixed_object_bytes() const {
  return sizeof(Impl) + sizeof(Impl::Refresh);
}
void LiveHierarchy::poll_target(double gravity, int target, double stiffness) {
  validate();
  impl_->launch(impl_->poll_kernel, gravity, target, stiffness);
}
const Ndarray &LiveHierarchy::movement_fields() const {
  return *impl_->arrays[17];
}
std::uint64_t LiveHierarchy::node_count() const {
  return impl_->nodes;
}
std::uint64_t LiveHierarchy::reference_count() const {
  return impl_->bound ? impl_->references : 0;
}
const Ndarray *LiveHierarchy::frame_bindings() const {
  return impl_->frame_array.get();
}
Ndarray *LiveHierarchy::peer_returns() const {
  return impl_->peer_points.get();
}
int LiveHierarchy::frame_depth() const {
  return impl_->frame_depth;
}

void LiveHierarchy::inspect_frame_parents(std::vector<int> &parents) const {
  const auto &a=*impl_;
  if (!a.composed || !a.frame_count) return;
  parents.assign(a.P,-1);
  const auto width=std::size_t(a.frame_capacity);
  for (std::size_t row=0;row<a.frame_count;++row)
    parents[a.frames[FrameMember*width+row]]=a.frames[FrameParent*width+row];
}
void LiveHierarchy::check_ordered_byte_weights(const std::vector<int> &parents,
                                               std::uint64_t mass) const {
  const auto &a=*impl_;
  if (!a.separates || a.responses!=parents.size())
    throw std::logic_error("ordered trace requires one two-centroid response per occurrence");
  std::vector<std::uint64_t> weights(a.weights.size());
  engine::readback(*a.arrays[11],weights.data(),weights.size()*sizeof(weights.front()));
  std::vector<bool> seen(parents.size());
  for (std::size_t i=0;i<a.responses;++i) {
    const auto body=a.influences[i];
    const bool leaf=parents.at(body)>=0;
    const auto full_share=leaf ? mass : 2*mass;
    const auto kind=leaf ? LiveResponseKind::Local : LiveResponseKind::PreferredPoint;
    if (seen[body] || a.influences[3*a.R+i]!=int(kind) || weights[i]!=full_share ||
        weights[a.R+i]!=full_share || weights[peer_mass_column*a.R+i]!=(leaf ? mass : 0))
      throw std::logic_error("ordered trace lost a full receiving share or self-excluded mass");
    seen[body]=true;
  }
}
int LiveHierarchy::frame_count() const {
  return int(impl_->frame_count);
}
SpatialAddresses LiveHierarchy::inspect_spatial_addresses() const {
  validate();
  const auto &a = *impl_;
  return a.spatial ? a.spatial->inspect(a.frames, a.frame_count) : SpatialAddresses{};
}
bool LiveHierarchy::has_spatial_addresses() const {
  return bool(impl_->spatial);
}
std::size_t LiveHierarchy::outer_growth_bytes() const {
  const auto count = impl_->spatial ? impl_->spatial->count() : 0;
  return count > 1 ? count * outer_address_row_bytes : 0;
}
std::uint64_t LiveHierarchy::spatial_copy_values() const {
  return impl_->spatial ? impl_->spatial->copy_values() : 0;
}
std::uint64_t LiveHierarchy::outer_search_steps() const {
  return impl_->spatial ? impl_->spatial->search_steps() : 0;
}
void LiveHierarchy::bind_spatial(taichi::lang::LaunchContextBuilder &ctx, int argument,
                                bool candidate) const {
  impl_->spatial->bind(ctx, argument, candidate);
}
void LiveHierarchy::stage_spatial(const Ndarray &candidate, const Ndarray &work) {
  impl_->build_spatial(frame_count(), &candidate, &work);
}
void LiveHierarchy::publish_spatial() {
  impl_->spatial->publish();
}
std::uint64_t LiveHierarchy::refresh_reference_peak() const {
  return impl_->refresh->reference_peak;
}
void LiveHierarchy::retag_generation(std::uint64_t generation) {
  if (!impl_->bound)
    return;
  for (std::size_t logical = 0; logical < impl_->nodes; ++logical) {
    const auto slot = impl_->inspection.order[logical];
    for (int j = impl_->config(SourceBegin, slot);
         j <
         impl_->config(SourceBegin, slot) + impl_->config(SourceCount, slot);
         ++j)
      impl_->source_headers[j].generation = generation;
  }
  impl_->generation = generation;
}

void LiveHierarchy::force(double gravity) {
  validate();
  impl_->launch(impl_->command_kernel, gravity, 0);
  impl_->launch(impl_->force_kernel, gravity, -1);
}
void LiveHierarchy::poll(double gravity, double stiffness) {
  validate();
  impl_->launch(impl_->poll_kernel, gravity, -1, stiffness);
  engine::readback(*impl_->arrays[14], impl_->inspection.counters.data(),
                   sizeof(impl_->inspection.counters));
  if (impl_->inspection.counters[Errors])
    throw std::runtime_error("live hierarchy numerical invariant failed");
}
const LiveHierarchyInspection &LiveHierarchy::inspect() {
  auto &a = *impl_;
  a.h.runtime_->synchronize();
  const auto read_reals = [&](int index, auto &out) {
    engine::readback(*a.arrays[index], out.data(), out.size() * sizeof(out[0]));
  };
  if (a.h.profile_.wide()) {
    read_reals(0, a.inspection.slots);
    read_reals(13, a.inspection.previous);
  } else {
    read_reals(0, a.inspection.slots32);
    read_reals(13, a.inspection.previous32);
  }
  engine::readback(*a.arrays[1], a.inspection.selectors.data(),
                   a.inspection.selectors.size() * 4);
  engine::readback(*a.arrays[14], a.inspection.counters.data(),
                   sizeof(a.inspection.counters));
  engine::readback(*a.owned[19], a.inspection.visits.data(),
                   a.inspection.visits.size() * 8);
  return a.inspection;
}

const LiveIntentInspection &LiveHierarchy::inspect_intent(double gravity, std::uint64_t limit) {
  auto &a = *impl_;
  auto &out = a.intent_inspection;
  out.status = CascadeStatus::CapacityExhausted;
  out.failure = {};
  out.work_used = out.readback_bytes = 0;
  out.generation = a.generation;
  out.completed_ticks = a.h.prepared_->completed_ticks;
  out.capacity = std::max(a.P, 1);
  out.responses = a.responses;
  out.frame_anchor = a.h.frame_anchor_;
  out.gravity = gravity;
  // Two dispatches, two response visits, one body visit and 13 readback scalars.
  out.work_required = 2 + 2 * a.responses + 14 * out.capacity;
  limit = std::min(limit, a.h.prepared_->capacity.limits()[Budget::CascadeWork]);
  if (limit < out.work_required) {
    out.failure = {Budget::CascadeWork, out.work_required, limit};
    return out;
  }
  validate();
  a.h.runtime_->synchronize();
  a.observe_responses(int(a.responses));
  a.observe_intent(gravity, a.P);
  a.h.runtime_->synchronize();
  engine::readback(*a.intent_observation, out.values.data(), out.values.size() * sizeof(double));
  out.readback_bytes = out.values.size() * sizeof(double);
  out.work_used = out.work_required;
  out.status = CascadeStatus::Ok;
  return out;
}
const LiveResponseInspection &LiveHierarchy::inspect_responses(std::uint64_t limit) {
  auto &a = *impl_;
  auto &out = a.response_inspection;
  out.status = CascadeStatus::CapacityExhausted;
  out.failure = {};
  out.work_used = out.readback_bytes = 0;
  out.generation = a.generation;
  out.completed_ticks = a.h.prepared_->completed_ticks;
  out.responses = a.responses;
  out.capacity = a.R;
  out.frame_anchor = a.h.frame_anchor_;
  // One fixed dispatch unit, one response evaluation, and one unit per scalar
  // transferred (including padding). This is not an instruction/time bound.
  out.work_required = 1 + a.responses + 16 * std::uint64_t(a.R);
  out.connector_work = 0;
  if (a.composed && (a.frame_count || a.spatial)) {
    std::uint64_t search_steps=1;
    for (auto rows=a.frame_count;rows;rows>>=1) ++search_steps;
    const auto steps=2*(std::uint64_t(a.frame_depth)+1)*search_steps + 4 * outer_search_steps();
    const auto room=UINT64_MAX-out.work_required;
    out.connector_work=a.responses > room/steps ? room : a.responses*steps;
    out.work_required+=out.connector_work;
  }
  limit = std::min(limit, a.h.prepared_->capacity.limits()[Budget::CascadeWork]);
  if (limit < out.work_required) {
    out.failure = {Budget::CascadeWork, out.work_required, limit};
    return out;
  }
  validate();
  a.h.runtime_->synchronize();
  a.observe_responses(int(a.responses));
  a.h.runtime_->synchronize();
  engine::readback(*a.response_observation, out.values.data(), out.values.size() * sizeof(double));
  engine::readback(*a.arrays[10], out.identities.data(), out.identities.size() * sizeof(int));
  engine::readback(*a.arrays[11], out.fractions.data(), out.fractions.size() * sizeof(std::uint64_t));
  out.readback_bytes = out.values.size() * sizeof(double) +
      out.identities.size() * sizeof(int) + out.fractions.size() * sizeof(std::uint64_t);
  out.work_used = out.work_required;
  out.status = CascadeStatus::Ok;
  return out;
}

LiveHierarchyResult LiveHierarchy::install(std::uint64_t expected,
                                           const WeightedCascadeSpec &spec,
                                           std::uint64_t work_limit) {
  auto &a = *impl_;
  auto &h = a.h;
  auto &s = *h.prepared_;
  LiveHierarchyResult out;
  out.generation = s.generation;
  if (!h.ready_) {
    out.status = CascadeStatus::Unready;
    return out;
  }
  if (a.bound || !h.profile_.wide() ||
      s.capacity.hierarchy_mode()!=PreparedHierarchyMode::ExpressedTree ||
      (h.runtime_->arch() != taichi::Arch::x64 && !a.cuda_qualification_device))
    return out;
  if (expected != s.generation) {
    out.status = CascadeStatus::Stale;
    return out;
  }
  if (spec.node_count != s.live.fields || !spec.node_count) {
    out.status = CascadeStatus::InvalidHierarchy;
    return out;
  }
  const auto binding =
      h.centroid_cascade_->bind_weighted(expected, spec, work_limit, true);
  out.status = binding.status;
  out.failure = binding.failure;
  out.preparation_visits = binding.preparation_visits;
  out.upload_bytes = binding.uploaded_bytes;
  out.readback_bytes = binding.readback_bytes;
  out.synchronizations = binding.synchronizations;
  if (binding.status != CascadeStatus::Ok)
    return out;
  const auto budget = work_limit == UINT64_MAX
                          ? s.capacity.limits()[Budget::CascadeWork]
                          : work_limit;
  const auto query =
      h.query_centroid_cascade(expected, budget - out.preparation_visits);
  out.reference_work = query.required_work;
  out.readback_bytes += query.readback_bytes;
  out.synchronizations += query.synchronizations;
  if (query.status != CascadeStatus::Ok) {
    out.status = query.status;
    out.failure = query.failure;
    if (out.failure.budget == Budget::CascadeWork) {
      out.failure.required += out.preparation_visits;
      out.failure.capacity = budget;
    }
    return out;
  }
  out.preparation_visits += query.required_work;
  const auto &v = h.centroid_cascade_->inspect_descriptors(query);
  std::fill(a.owners.begin(), a.owners.end(), -1);
  std::fill(a.movement.begin(), a.movement.end(), 0);
  std::fill(a.cfg.begin(), a.cfg.end(), 0);
  std::fill_n(a.cfg.begin(), a.H, -1);
  const auto charge = [&]() {
    if (out.preparation_visits >= budget) {
      out.status = CascadeStatus::CapacityExhausted;
      out.failure = {Budget::CascadeWork, out.preparation_visits + 1, budget};
      return false;
    }
    ++out.preparation_visits;
    return true;
  };
  for (std::size_t n = 0; n < spec.node_count; ++n) {
    const auto &node = v.nodes[n];
    int f = node.field.record;
    a.inspection.nodes[n] = node;
    if (!node.publish || a.owners[f] >= 0) {
      out.status = CascadeStatus::Unsupported;
      return out;
    }
    a.owners[f] = int(n);
    a.inspection.fields[n] = f;
    std::size_t full = 0;
    for (std::size_t e = 0; e < s.live.edges; ++e) {
      if (!charge())
        return out;
      if (s.edges[e].second.record == f)
        ++full;
    }
    if (full != node.cohort_count) {
      out.status = CascadeStatus::Unsupported;
      return out;
    }
    a.config(ChildBegin, n) = int(node.child_begin);
    a.config(ChildCount, n) = int(node.child_count);
    a.config(SourceBegin, n) = int(node.cohort_begin);
    a.config(SourceCount, n) = int(node.cohort_count);
    a.config(Field, n) = f;
    a.config(CoverBegin, n) = v.coverage_offsets[n];
    a.config(CoverCount, n) = v.coverage_offsets[n + 1] - v.coverage_offsets[n];
    a.config(MultipleBodies, n) = a.config(CoverCount, n) > 1;
    a.movement[f] = node.child_count == 0;
    a.masks[n] = engine::numeric::Precision(node.calculation, node.storage,
                                            node.retained_fraction_bits)
                     .fraction_mask();
    for (std::size_t j = 0; j < node.child_count; ++j) {
      if (!charge())
        return out;
      int child = v.children[node.child_begin + j];
      a.children[node.child_begin + j] = child;
      a.config(Parent, child) = int(n);
    }
    for (std::size_t j = 0; j < node.cohort_count; ++j) {
      if (!charge())
        return out;
      auto q = node.cohort_begin + j;
      auto row = v.source_rows[q].row;
      a.source_headers[q] = v.source_rows[q];
      a.sources[q] = v.cohorts[q].record;
      a.sources[a.S + q] = int(row);
      a.ratios[q] = s.source_counts[row];
      a.ratios[a.S + q] = s.source_masses[v.cohorts[q].record];
    }
    for (int j = v.coverage_offsets[n]; j < v.coverage_offsets[n + 1]; ++j)
      a.coverage[j] = v.coverage[j].occurrence.record;
  }
  for (int f = 0; f < h.groups_; ++f)
    if (s.field_headers[f].record >= 0 && a.owners[f] < 0) {
      out.status = CascadeStatus::Unsupported;
      return out;
    }
  for (std::size_t n = 0; n + 1 < spec.node_count; ++n) {
    auto p = a.config(Parent, n);
    // Exact parent coverage is the sum of children; any sibling contribution
    // supplies a complement. A unary aggregation has none, irrespective of Q.
    a.config(Complement, n) = a.config(ChildCount, p) > 1;
  }
  std::size_t nr = 0;
  for (int body = 0; body < h.particles_; ++body) {
    a.offsets[body] = int(nr);
    bool local = false;
    for (std::size_t n = 0; n < spec.node_count; ++n) {
      const auto &node = v.nodes[n];
      const auto add = [&](int kind, int parent, std::uint64_t c,
                           std::uint64_t d) {
        if (nr == std::size_t(a.R)) {
          out.status = CascadeStatus::CapacityExhausted;
          out.failure = {Budget::LiveResponses, nr + 1, std::uint64_t(a.R)};
          return false;
        }
        a.influences[nr] = body;
        a.influences[a.R + nr] = int(n);
        a.influences[2 * a.R + nr] = parent;
        a.influences[3 * a.R + nr] = kind;
        a.weights[nr] = c;
        a.weights[a.R + nr] = d;
        ++nr;
        return true;
      };
      if (!node.child_count)
        for (std::size_t j = node.cohort_begin;
             j < node.cohort_begin + node.cohort_count; ++j) {
          if (!charge())
            return out;
          if (v.cohorts[j].record == body) {
            local = true;
            if (!add(0, int(n), a.ratios[j], a.ratios[a.S + j]))
              return out;
          }
        }
      if (n + 1 < spec.node_count)
        for (int j = v.coverage_offsets[n]; j < v.coverage_offsets[n + 1];
             ++j) {
          if (!charge())
            return out;
          const auto &c = v.coverage[j];
          if (c.occurrence.record == body &&
              !add(1, a.config(Parent, n), c.count, c.denominator))
            return out;
        }
    }
    a.offsets[h.particles_ + body] = int(nr);
    if (s.particle_headers[body].record >= 0 && !local) {
      out.status = CascadeStatus::Unsupported;
      return out;
    }
  }
  // No committed publication is touched until every structural/work check above
  // succeeds. Native/backend failures from here make the execution unready.
  try {
    // Establish inactive rows on actual storage, including after a refused
    // attempt. This is a native 64H-byte zero fill, not a host seed upload.
    h.runtime_->program().fill_ndarray_fast_u32(a.arrays[0], 0);
    h.centroid_cascade_->copy_published(query, *a.arrays[0]);
    std::fill(a.inspection.selectors.begin(), a.inspection.selectors.end(), 0);
    const auto upload = [&](int i, const auto &x) {
      const auto bytes = x.size() * sizeof(x[0]);
      engine::upload(*a.arrays[i], x.data(), bytes);
      out.upload_bytes += bytes;
    };
    upload(1, a.inspection.selectors);
    upload(2, a.cfg);
    upload(3, a.children);
    upload(4, a.sources);
    upload(5, a.ratios);
    upload(6, a.masks);
    upload(9, a.coverage);
    upload(10, a.influences);
    upload(11, a.weights);
    upload(12, a.offsets);
    upload(17, a.movement);
    upload(18, a.owners);
    a.inspection.node_count = spec.node_count;
    for (std::size_t i = 0; i < spec.node_count; ++i)
      a.inspection.order[i] = int(i);
    a.nodes = spec.node_count;
    a.references = nr + spec.node_count;
    for (std::size_t node = 0; node < spec.node_count; ++node)
      a.references += a.config(ChildCount, node) + a.config(SourceCount, node) +
                      a.config(CoverCount, node);
    a.responses = nr;
    a.generation = s.generation;
    a.launch(a.command_kernel, 0, 1);
    h.runtime_->synchronize();
    ++out.synchronizations;
    a.bound = true;
    h.invalidated_ = true;
    out.status = CascadeStatus::Ok;
    out.nodes = a.nodes;
    out.responses = nr;
    return out;
  } catch (...) {
    h.ready_ = false;
    throw;
  }
}
#include "live_hierarchy_refresh.inc"
}  // namespace field::detail
