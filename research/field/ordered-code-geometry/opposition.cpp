#include "opposition.h"

#include "engine/transfer.h"
#include "field/field.h"
#include "field/numeric_ir.h"

namespace ordered_codes {
namespace {
using namespace taichi::lang;
using Vec = std::array<Stmt *,3>;

ExternalPtrStmt *at(IRBuilder &b, ArgLoadStmt *array, int row, int column) {
  return b.create_external_ptr(array,{b.get_int32(row),b.get_int32(column)});
}

struct Packet {
  Stmt *mass;
  Vec centre;
};

Packet side(IRBuilder &b, const std::array<OrderedSlot,3> &slots,
            const std::array<Vec,3> &positions, int first, int end) {
  if (first==end) {
    auto *zero=b.get_float32(0);
    return {zero,{zero,zero,zero}};
  }
  Packet result{b.get_float32(float(slots[first].weight)),positions[first]};
  if (end-first==2) {
    const auto total=slots[first].weight+slots[first+1].weight;
    result.mass=b.get_float32(float(total));
    auto *share=b.create_div(b.get_float32(float(slots[first+1].weight)),result.mass);
    for (int axis=0;axis<3;++axis)
      result.centre[axis]=b.create_add(positions[first][axis],b.create_mul(share,
          b.create_sub(positions[first+1][axis],positions[first][axis])));
  }
  return result;
}

Vec response(IRBuilder &b, const Packet &packet, const Vec &position,
             ArgLoadStmt *trace, int ordinal, int column) {
  Vec delta{};
  for (int axis=0;axis<3;++axis)
    delta[axis]=b.create_sub(packet.centre[axis],position[axis]);
  auto toward=field::detail::centroid_distance_response(
      b,delta,packet.mass,field::centroid_stream_strength,false);
  b.create_global_store(at(b,trace,ordinal,column),packet.mass);
  for (int axis=0;axis<3;++axis) {
    b.create_global_store(at(b,trace,ordinal,column+1+axis),packet.centre[axis]);
    b.create_global_store(at(b,trace,ordinal,column+4+axis),toward[axis]);
  }
  return toward;
}
}

OrderedOpposition::OrderedOpposition(engine::Runtime &runtime,
    const std::array<OrderedSlot,3> &slots, int field_record)
    : trace_(&runtime.program(),PrimitiveType::f32,{int(slots.size()),row_words}) {
  IRBuilder b;
  const auto f=PrimitiveType::f32, i=PrimitiveType::i32;
  auto *accepted=b.create_ndarray_arg_load({0},f,2,0);
  auto *candidate=b.create_ndarray_arg_load({1},f,2,0);
  auto *work=b.create_ndarray_arg_load({2},i,2,0);
  auto *group=b.create_ndarray_arg_load({3},f,2,0);
  auto *trace=b.create_ndarray_arg_load({4},f,2,0);
  auto *sideways=b.create_arg_load({5},f,false,0);
  const int count=slots.size();
  Packet inclusive{b.create_global_load(at(b,group,field::kCenM,field_record)),{}};
  for (int axis=0;axis<3;++axis)
    inclusive.centre[axis]=b.create_global_load(at(b,group,field::kCenX+axis,field_record));
  std::array<Vec,3> positions{};
  std::uint64_t total=0;
  for (int slot=0;slot<count;++slot) {
    total+=slots[slot].weight;
    for (int axis=0;axis<3;++axis)
      positions[slot][axis]=b.create_global_load(at(b,accepted,field::kPosX+axis,slots[slot].record));
  }
  auto *mass_ok=b.create_cmp_eq(inclusive.mass,b.get_float32(float(total)));
  for (int slot=0;slot<count;++slot) {
    const auto inward=response(b,inclusive,positions[slot],trace,slot,0);
    const auto before=response(b,side(b,slots,positions,0,slot),positions[slot],trace,slot,7);
    const auto after=response(b,side(b,slots,positions,slot+1,count),positions[slot],trace,slot,14);
    const auto record=slots[slot].record;
    auto *state=at(b,work,0,record);
    Stmt *valid=b.create_logical_and(mass_ok,b.create_cmp_gt(b.create_global_load(state),b.get_int32(0)));
    Stmt *changed=b.get_int32(0);
    for (int axis=0;axis<3;++axis) {
      auto *start=positions[slot][axis];
      Stmt *shift=b.create_sub(b.create_sub(inward[axis],before[axis]),after[axis]);
      if (slot==0 && axis==2) shift=b.create_add(shift,sideways);
      auto *target=b.create_add(start,shift);
      auto *next=field::detail::publish_retained_directional(b,start,shift,target);
      valid=b.create_logical_and(valid,field::detail::supported_real(b,target,false));
      valid=b.create_logical_and(valid,field::detail::supported_real(b,next,false));
      changed=b.create_logical_or(changed,b.create_cmp_ne(b.create_bit_cast(start,i),b.create_bit_cast(next,i)));
      b.create_global_store(at(b,trace,slot,21+axis),shift);
      b.create_global_store(at(b,candidate,field::kPosX+axis,record),next);
    }
    auto *completed=b.create_select(changed,b.get_int32(2),b.get_int32(1));
    b.create_global_store(state,b.create_select(valid,completed,b.get_int32(-1)));
  }
  using Arg=engine::Param;
  kernel_=engine::CompiledKernel(runtime,"ordered_code_split_opposition",b.extract_ir(),
      {Arg::array(f,2),Arg::array(f,2),Arg::array(i,2),Arg::array(f,2),Arg::array(f,2),Arg::scalar(f)},
      engine::MathMode::Strict);
}

void OrderedOpposition::apply(Ndarray &accepted, Ndarray &candidate, Ndarray &work,
                              Ndarray &group, float sideways) {
  auto invocation=kernel_.invocation(true);
  auto &ctx=invocation.get();
  if (!ctx.prepared) {
    ctx.set_arg_ndarray({0},accepted);
    ctx.set_arg_ndarray({1},candidate);
    ctx.set_arg_ndarray({2},work);
    ctx.set_arg_ndarray({3},group);
    ctx.set_arg_ndarray({4},trace_);
  }
  engine::argument_float(ctx,5,sideways);
  kernel_.launch(ctx);
  engine::readback(trace_,readings_.data(),sizeof(readings_));
}

SlotReading OrderedOpposition::reading(int ordinal) const {
  const auto &row=readings_.at(ordinal);
  const auto point=[&](int col) -> Point {return {row[col],row[col+1],row[col+2]};};
  const auto packet=[&](int col) -> ResponseReading {return {row[col],point(col+1),point(col+4)};};
  return {packet(0),packet(7),packet(14),point(21)};
}
}
