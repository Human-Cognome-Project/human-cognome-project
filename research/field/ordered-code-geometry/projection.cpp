#include "projection.h"

#include <algorithm>
#include <stdexcept>

#include "engine/transfer.h"
#include "field/field.h"

namespace ordered_codes {
namespace {
using namespace taichi::lang;
using Vec = std::array<Stmt *,3>;
constexpr int sweeps=32;

ExternalPtrStmt *address(IRBuilder &b, ArgLoadStmt *array,int column,int record) {
  return b.create_external_ptr(array,{b.get_int32(column),b.get_int32(record)});
}

Vec position(IRBuilder &b,ArgLoadStmt *array,int record) {
  Vec value{};
  for (int axis=0;axis<3;++axis) {
    auto *ptr=address(b,array,field::kPosX+axis,record);
    value[axis]=b.create_cast(b.create_global_load(ptr),PrimitiveType::f64);
  }
  return value;
}

Vec difference(IRBuilder &b,const Vec &a,const Vec &c) {
  Vec delta{};
  for (int axis=0;axis<3;++axis) delta[axis]=b.create_sub(c[axis],a[axis]);
  return delta;
}

Stmt *squared(IRBuilder &b,const Vec &delta) {
  Stmt *value=b.get_float64(0);
  for (auto *axis : delta) value=b.create_add(value,b.create_mul(axis,axis));
  return value;
}

void write_position(IRBuilder &b,ArgLoadStmt *array,int record,const Vec &value) {
  for (int axis=0;axis<3;++axis)
    b.create_global_store(address(b,array,field::kPosX+axis,record),
        b.create_cast(value[axis],PrimitiveType::f32));
}

template<class Action>
void each_pair(const CodeFrame &code,Action &&apply) {
  int pair=0;
  for (std::size_t i=0;i<code.bytes.size();++i)
    for (std::size_t j=i+1;j<code.bytes.size();++j)
      apply(code.bytes[i],code.bytes[j],1<<pair++);
}

void project_frame(IRBuilder &b, const CodeFrame &code,ArgLoadStmt *accepted,
                   ArgLoadStmt *candidate,ArgLoadStmt *work,ArgLoadStmt *proposal,
                   ArgLoadStmt *trace,Stmt *frame) {
  auto *mask=b.create_local_var(PrimitiveType::i32);
  auto *valid=b.create_local_var(PrimitiveType::i32);
  b.create_local_store(mask,b.get_int32(0));
  b.create_local_store(valid,b.get_int32(1));
  const auto trace_position=[&](int record) {
    auto *state=b.create_global_load(address(b,work,0,record));
    b.create_local_store(valid,b.create_logical_and(b.create_local_load(valid),
        b.create_cmp_gt(state,b.get_int32(0))));
    const auto xyz=position(b,candidate,record);
    for (int axis=0;axis<3;++axis)
      b.create_global_store(address(b,proposal,axis,record),b.create_cast(xyz[axis],PrimitiveType::f32));
  };
  Vec shift{};
  if (code.centre>=0) {
    trace_position(code.centre);
    shift=difference(b,position(b,accepted,code.centre),position(b,candidate,code.centre));
  }
  for (int member : code.bytes) {
    if (code.centre>=0) {
      auto xyz=position(b,candidate,member);
      for (int axis=0;axis<3;++axis) xyz[axis]=b.create_add(xyz[axis],shift[axis]);
      write_position(b,candidate,member,xyz);
    }
    trace_position(member);
  }

  auto *more=b.create_local_var(PrimitiveType::i32);
  b.create_local_store(more,b.get_int32(1));
  auto *span_squared=b.get_float64(byte_span*byte_span);
  {
    auto *loop=b.create_range_for(b.get_int32(0),b.get_int32(sweeps),false,1,0,true);
    auto sweep=b.get_loop_guard(loop);
    auto active=b.get_if_guard(b.create_if(b.create_local_load(more)),true);
    b.create_local_store(more,b.get_int32(0));
    each_pair(code,[&](int left,int right,int bit) {
      auto a=position(b,candidate,left), c=position(b,candidate,right);
      auto delta=difference(b,a,c);
      auto *d2=squared(b,delta);
      auto overlap=b.get_if_guard(b.create_if(b.create_cmp_lt(d2,span_squared)),true);
      b.create_local_store(more,b.get_int32(1));
      b.create_local_store(mask,b.create_or(b.create_local_load(mask),b.get_int32(bit)));
      const auto fallback=difference(b,position(b,accepted,left),position(b,accepted,right));
      auto *separated=b.create_cmp_gt(d2,b.get_float64(0));
      for (int axis=0;axis<3;++axis) delta[axis]=b.create_select(separated,delta[axis],fallback[axis]);
      auto *normal_length=b.create_sqrt(squared(b,delta));
      auto *distance=b.create_sqrt(d2);
      auto *move=b.create_div(b.create_sub(b.get_float64(byte_span+contact_allowance),distance),
                              b.create_mul(b.get_float64(2),normal_length));
      for (int axis=0;axis<3;++axis) {
        auto *correction=b.create_mul(delta[axis],move);
        a[axis]=b.create_sub(a[axis],correction);
        c[axis]=b.create_add(c[axis],correction);
      }
      write_position(b,candidate,left,a);
      write_position(b,candidate,right,c);
    });
  }
  each_pair(code,[&](int left,int right,int) {
    auto *d2=squared(b,difference(b,position(b,candidate,left),position(b,candidate,right)));
    b.create_local_store(valid,b.create_logical_and(b.create_local_load(valid),b.create_cmp_ge(d2,span_squared)));
  });
  // The width packet's sources are the completed code centroids. All direct
  // bytes have the same exact mass, so their componentwise mean is sufficient.
  if (code.centre>=0) {
    Vec centre{b.get_float64(0),b.get_float64(0),b.get_float64(0)};
    for (int member : code.bytes) {
      const auto xyz=position(b,candidate,member);
      for (int axis=0;axis<3;++axis) centre[axis]=b.create_add(centre[axis],xyz[axis]);
    }
    for (auto &axis : centre) axis=b.create_div(axis,b.get_float64(code.bytes.size()));
    write_position(b,candidate,code.centre,centre);
  }
  auto *result=b.create_select(b.create_local_load(valid),b.create_local_load(mask),b.get_int32(-1));
  b.create_global_store(b.create_external_ptr(trace,{frame}),result);
}
}

Projection::Projection(engine::Runtime &runtime,int bodies,const std::vector<CodeFrame> &codes)
    : bodies_(bodies), proposals_(3*bodies), masks_(codes.size()),
      proposal_words_(&runtime.program(),PrimitiveType::f32,{3,bodies}),
      contact_words_(&runtime.program(),PrimitiveType::i32,{int(codes.size())}) {
  IRBuilder b;
  const auto f=PrimitiveType::f32, i=PrimitiveType::i32;
  auto *accepted=b.create_ndarray_arg_load({0},f,2,0);
  auto *candidate=b.create_ndarray_arg_load({1},f,2,0);
  auto *work=b.create_ndarray_arg_load({2},i,2,0);
  auto *proposal=b.create_ndarray_arg_load({3},f,2,0);
  auto *trace=b.create_ndarray_arg_load({4},i,1,0);
  auto *loop=b.create_range_for(b.get_int32(0),b.get_int32(codes.size()),false,runtime.cpu_threads());
  {
    auto range=b.get_loop_guard(loop);
    auto *frame=b.get_loop_index(loop);
    for (std::size_t code=0;code<codes.size();++code) {
      auto selected=b.get_if_guard(b.create_if(b.create_cmp_eq(frame,b.get_int32(code))),true);
      project_frame(b,codes[code],accepted,candidate,work,proposal,trace,frame);
      const auto width=codes[code].bytes.size();
      work_bound_+=64*(width+1)+64*(sweeps+1)*width*(width-1)/2;
    }
  }
  using Arg=engine::Param;
  kernel_=engine::CompiledKernel(runtime,"ordered_code_contact_projection",b.extract_ir(),
      {Arg::array(f,2),Arg::array(f,2),Arg::array(i,2),Arg::array(f,2),Arg::array(i)},engine::MathMode::Strict);
}

void Projection::operator()(Ndarray &accepted,Ndarray &candidate,Ndarray &work) {
  auto invocation=kernel_.invocation(true);
  auto &ctx=invocation.get();
  if (!ctx.prepared) {
    ctx.set_arg_ndarray({0},accepted);
    ctx.set_arg_ndarray({1},candidate);
    ctx.set_arg_ndarray({2},work);
    ctx.set_arg_ndarray({3},proposal_words_);
    ctx.set_arg_ndarray({4},contact_words_);
  }
  kernel_.launch(ctx);
  engine::readback(proposal_words_,proposals_.data(),proposals_.size()*sizeof(float));
  engine::readback(contact_words_,masks_.data(),masks_.size()*sizeof(int));
  if (std::any_of(masks_.begin(),masks_.end(),[](int mask) {return mask<0;}))
    throw std::runtime_error("ordered code projection could not publish a clear pose");
}

Point Projection::proposal(int record) const {
  return {proposals_.at(record),proposals_.at(bodies_+record),proposals_.at(2*bodies_+record)};
}
}
