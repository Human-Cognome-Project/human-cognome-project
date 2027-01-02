#pragma once

#include <optional>
#include <set>
#include "field/native_set.h"
#include "llvm/ADT/DepthFirstIterator.h"
#include "llvm/IR/CFG.h"
#include "llvm/Analysis/PostDominators.h"
#include "llvm/Analysis/ValueTracking.h"
#include "llvm/IR/Dominators.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/PatternMatch.h"

// Pinned LLVM 15 x64 lowering of Pointer_activate. Recognize the address
// and its critical section, never a function name or a +4 offset alone.
namespace selection_audit {
namespace activation {
using namespace llvm;
inline bool constant(const Value *v, uint64_t n) {
  auto *c = dyn_cast<ConstantInt>(v);
  return c && c->equalsInt(n);
}
inline bool exchange(const AtomicRMWInst &op, unsigned bits) {
  return op.getOperation() == AtomicRMWInst::Xchg &&
         op.getType()->isIntegerTy(bits) &&
         op.getOrdering() == AtomicOrdering::SequentiallyConsistent;
}
inline bool mutex(const Value *lock, const GetElementPtrInst &index) {
  auto *base = index.getPointerOperand();
  auto *cell = index.getOperand(1);
  if (constant(cell, 0) && lock == base)
    return true;
  auto *gep = dyn_cast<GetElementPtrInst>(lock);
  return gep && gep->getNumIndices() == 1 &&
         gep->getSourceElementType() == index.getSourceElementType() &&
         gep->getPointerOperand() == base && gep->getOperand(1) == cell;
}

// The second array starts after N auxiliary words. LLVM emits a byte
// displacement of (cell << 3) followed by N * 8, or folds both constants.
inline bool data_slot(const Value *ptr, const GetElementPtrInst &index,
                      uint64_t cells) {
  auto *slot = dyn_cast<GetElementPtrInst>(ptr);
  if (!slot || slot->getNumIndices() != 1 ||
      !slot->getSourceElementType()->isIntegerTy(8))
    return false;
  auto *base = index.getPointerOperand();
  if (auto *n = dyn_cast<ConstantInt>(index.getOperand(1)))
    return n->getZExtValue() < cells && slot->getPointerOperand() == base &&
           constant(slot->getOperand(1), (cells + n->getZExtValue()) * 8);
  auto *address = dyn_cast<GetElementPtrInst>(slot->getPointerOperand());
  if (!constant(slot->getOperand(1), cells * 8) || !address ||
      address->getPointerOperand() != base || address->getNumIndices() != 1 ||
      !address->getSourceElementType()->isIntegerTy(8))
    return false;
  auto *cell = dyn_cast<CastInst>(index.getOperand(1));
  auto *bytes = dyn_cast<CastInst>(address->getOperand(1));
  if (!cell || !bytes || cell->getOpcode() != bytes->getOpcode() ||
      !(isa<SExtInst>(cell) || isa<ZExtInst>(cell)))
    return false;
  auto *shift = dyn_cast<BinaryOperator>(bytes->getOperand(0));
  return shift && shift->getOpcode() == Instruction::Shl &&
         shift->getOperand(0) == cell->getOperand(0) &&
         constant(shift->getOperand(1), 3);
}

// The lock exchange spins on 1. Its successful edge enters a second
// null check of the pointer that must subsequently be published.
inline const BranchInst *equality(const BasicBlock *bb) {
  if (!bb) return nullptr;
  auto *br = dyn_cast<BranchInst>(bb->getTerminator());
  if (!br || !br->isConditional()) return nullptr;
  auto *cmp = dyn_cast<ICmpInst>(br->getCondition());
  return cmp && cmp->getPredicate() == ICmpInst::ICMP_EQ ? br : nullptr;
}

// The stored slot also selects the element within the published chunk.
inline bool publishes_index(const AtomicRMWInst &publish, const Value *slot) {
  using namespace PatternMatch;
  auto *cast = dyn_cast<PtrToIntInst>(publish.getValOperand());
  auto *address = cast ? dyn_cast<GetElementPtrInst>(cast->getOperand(0)) : nullptr;
  return address && address->getNumIndices() == 1 &&
         match(address->getOperand(1),
               m_c_Mul(m_Value(), m_SExt(m_c_And(m_Specific(slot), m_Value()))));
}

struct Site {
  const StoreInst *store;
  const AtomicRMWInst *acquire, *publish, *unlock;
};
using Writes = std::set<const Instruction *>;

// The pinned activation may write allocator bookkeeping while the cell
// is locked. Its only native writes are the index and pointer. Walk both
// arms of every branch up to the verified first instruction of the exit,
// including the tail of the spin block after a successful exchange.
inline bool uninterrupted(const Site &site, const Writes &writes) {
  df_iterator_default_set<const BasicBlock *> seen;
  seen.insert(site.unlock->getParent());
  for (auto *bb : depth_first_ext(site.acquire->getParent(), seen))
    for (const auto &i : *bb) {
      if (&i == site.store || &i == site.publish ||
          (bb == site.acquire->getParent() && !site.acquire->comesBefore(&i)))
        continue;
      if (writes.count(&i))
        return false;
    }
  return true;
}

inline std::optional<Site> locked_index(const StoreInst &store,
                                        const taichi::lang::SNode &node) {
  auto *index = dyn_cast<GetElementPtrInst>(store.getPointerOperand());
  if (!index || !index->isInBounds() || index->getNumIndices() != 2 ||
      !constant(index->getOperand(2), 1) || !store.isSimple())
    return std::nullopt;
  auto *type = dyn_cast<StructType>(index->getSourceElementType());
  if (!type || !type->hasName() || type->getName() != "struct.PointerAux" ||
      type->getNumElements() != 2 || !type->getElementType(0)->isIntegerTy(32) ||
      !type->getElementType(1)->isIntegerTy(32))
    return std::nullopt;

  // NativeSet pointers are immediate children of the allowed root.
  // Reject indirect bases (including mask payloads, phis and selects).
  const auto &layout = store.getModule()->getDataLayout();
  int64_t offset = 0;
  auto *root = dyn_cast<LoadInst>(GetPointerBaseWithConstantOffset(
      index->getPointerOperand(), offset, layout));
  if (!root || offset != int64_t(node.offset_bytes_in_parent_cell))
    return std::nullopt;
  auto *slot = dyn_cast<GetElementPtrInst>(root->getPointerOperand());
  if (!slot || slot->getNumIndices() != 1 ||
      !constant(slot->getOperand(1), node.get_snode_tree_id()))
    return std::nullopt;
  auto *table = dyn_cast<LoadInst>(slot->getPointerOperand());
  auto *field = table ? dyn_cast<GetElementPtrInst>(table->getPointerOperand()) : nullptr;
  if (!field || field->getNumIndices() != 2 ||
      !constant(field->getOperand(1), 0) || !constant(field->getOperand(2), 7))
    return std::nullopt;

  auto *enter = index->getParent();
  auto *check = equality(enter->getSinglePredecessor());
  if (!check || check->getSuccessor(0) != enter) return std::nullopt;
  auto *test = cast<ICmpInst>(check->getCondition());
  auto *load = dyn_cast<LoadInst>(test->getOperand(0));
  if (!load || !load->isVolatile() ||
      !isa<ConstantPointerNull>(test->getOperand(1)) ||
      !data_slot(load->getPointerOperand(), *index, node.num_cells_per_container))
    return std::nullopt;
  auto *spin = equality(check->getParent()->getSinglePredecessor());
  if (!spin || spin->getSuccessor(0) != spin->getParent() ||
      spin->getSuccessor(1) != check->getParent())
    return std::nullopt;
  auto *busy = cast<ICmpInst>(spin->getCondition());
  auto *acquire = dyn_cast<AtomicRMWInst>(busy->getOperand(0));
  if (!acquire || acquire->getParent() != spin->getParent() ||
      !exchange(*acquire, 32) || !constant(acquire->getValOperand(), 1) ||
      !constant(busy->getOperand(1), 1) || !mutex(acquire->getPointerOperand(), *index))
    return std::nullopt;

  // The non-null path goes straight to unlock. On the null path the
  // allocator returns an index, then an i64 exchange publishes the cell.
  auto *lock = acquire->getPointerOperand();
  auto *exit = check->getSuccessor(1);
  auto *unlock = dyn_cast_or_null<AtomicRMWInst>(exit->getFirstNonPHI());
  if (!unlock || !exchange(*unlock, 32) || unlock->getPointerOperand() != lock ||
      !constant(unlock->getValOperand(), 0))
    return std::nullopt;
  auto &function = *const_cast<Function *>(store.getFunction());
  DominatorTree dom(function);
  PostDominatorTree post(function);
  if (!dom.dominates(enter, store.getParent()) ||
      load->getParent() != check->getParent() ||
      !isa<PHINode>(store.getValueOperand()))
    return std::nullopt;
  for (auto *user : load->getPointerOperand()->users()) {
    auto *publish = dyn_cast<AtomicRMWInst>(user);
    if (publish && exchange(*publish, 64) &&
        publish->getParent()->getSingleSuccessor() == exit &&
        publishes_index(*publish, store.getValueOperand()) &&
        dom.dominates(&store, publish) &&
        post.dominates(publish->getParent(), store.getParent()))
      return Site{&store, acquire, publish, unlock};
  }
  return std::nullopt;
}
}  // namespace activation
}  // namespace selection_audit
