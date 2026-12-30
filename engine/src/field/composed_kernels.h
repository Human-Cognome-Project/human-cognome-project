#pragma once
#include "engine/runtime.h"

namespace field::composed {
// One shared definition and ordered edge range per pin. An occurrence
// supplies a range of physical child slots, never a second recipe.
enum Definition { Mass, First, Width, Groups, End, DefWords };
enum Path { Pin, Children, Parent, Radius, Level, Incoming, Mode, Active, Up, Claim, Head,
            X, Origin=X+3, Delta=Origin+3, Answer=Delta+3, Direction=Answer+3,
            Fixed=Direction+3, Held, CoverMass, PathWords };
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
struct Banks {
  Bank defs, edges, groups, paths, addresses, stack, fields, links, counters;
  int local{}, roots{};
};
struct Kernels {
  engine::CompiledKernel install,stage,fit,traverse,publish,motion,observe;
  void compile(engine::Runtime &,Banks &);
};
} // namespace field::composed
