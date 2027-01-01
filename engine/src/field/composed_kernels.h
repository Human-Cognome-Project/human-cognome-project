#pragma once
#include "engine/runtime.h"
#include <array>

namespace field::composed {
// One shared definition and ordered edge range per pin. An occurrence
// supplies a range of physical child slots, never a second recipe.
enum Definition { Mass, First, Width, Groups, End, DefWords };
enum Path { Pin, Children, Parent, Radius, Level, Incoming, Mode, Up, Head,
            Origin, Answer=Origin+3, Direction=Answer+3, Fixed=Direction+3, Held, CoverMass,
            // Only the unfocused layout allocates this tail.
            Active, Claim, X, Delta=X+3, PathWords=Delta+3 };
enum Address { Cell, Destination, Replacement, Previous, Outside, NextClaim, Attempt, Visited,
               HasCell, HasDestination, HasAttempt, HasVisited, AddressWords };
enum Sample { AddressSeen, MotionSeen, Present, Moved, StillOccupied, Incarnation, Position, SampleWords=Position+3 };
// One reusable DFS stack. An implicit constituent has the sentinel slot.
enum Step { DefinitionPin, Slot, Cursor, StepWords };
enum Packet { Open, LastLeaf, Total, Anchor, Centre, Change=Centre+3, FieldWords=Change+3 };
enum Relation { Body, Field, Ordinal, Weight, Role, Next, LinkWords };
enum Counter { Used, Visits, Traversals, Counters };

enum ReadRole { Source, Preferred, Context };
struct Bank {
  int width{}, rows{};
  taichi::lang::SNode *words{};
  void allocate(taichi::lang::SNode &,int columns,int count);
};
struct Primary {
  // One occurrence. The physical pitch is identical along all three axes.
  static constexpr int side(int d) { return d==2?1024:2048; }
  static constexpr int levels=5;
  using Masks=std::array<taichi::lang::SNode *,levels>;
  Masks published{}, provisional{};
  int focus=-1;
  double units{}, pitch{}, max_radius{};
  // Only proposed addresses outside the published mask need a
  // temporary bit. A live slot indexes its own replacement directly.
  taichi::lang::SNode *pending{}, *candidate{};
  Bank index;
  taichi::lang::SNode *mask{}, *slot{}, *claim{};
  std::array<taichi::lang::SNode *,3> x{}, delta{};
  void allocate(taichi::lang::SNode &,int count);
};
struct Banks {
  Primary primary;
  Bank defs, edges, groups, paths, addresses, stack, fields, links, counters;
  int local{}, roots{};
};
struct Kernels {
  engine::CompiledKernel install,stage,fit,traverse,publish,motion,observe;
  void compile(engine::Runtime &,Banks &);
};
} // namespace field::composed
