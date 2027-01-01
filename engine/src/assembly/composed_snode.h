#pragma once

#include "assembly/active_assembly.h"
#include "engine/runtime.h"
#include <array>
#include <map>
#include <optional>

namespace assembly {
using ComposedPose = std::map<warm::OccurrenceId,std::array<float,3>>;

// Addresses are stable for the acquired declaration. Only active slots
// appear in observations. Field and participant records come from the tree.
struct ComposedFrame {
  struct Body {
    int slot, definition, claim;
    float radius;
    std::array<float,3> position;
  };
  struct Field {
    int slot, definition, organizer, mass;
    warm::FieldKind kind;
    std::array<float,3> centre;
  };
  enum Role { Source, Preferred, Context };
  struct Link {
    int field, body, ordinal, weight;
    Role role;
  };
  struct Visit { int slot; std::int64_t cell, motion; bool occupied; };
  std::vector<Visit> visits;
  int focus=-1;
  double units{}, pitch{};
  std::vector<Body> bodies;
  std::vector<Field> fields;
  std::vector<Link> links;
  std::uint64_t tick{}, generation{};
  int traversals{}, children_visited{}, paths{};
};

// Only fixed diagnostics from the engine can cross the protected
// operator boundary. Acquisition and database exceptions stay private.
struct ComposedRefusal : warm::Error {
  using warm::Error::Error;
};

class ComposedSNode {
 public:
  // Stable property of the acquired reference, independent of any save.
  static bool supports(const warm::Bundle &);
  // The caller retains the guarded reference for the entire owner lifetime.
  ComposedSNode(const engine::InstanceSettings &, const warm::Uuid &owner,
                const ActiveAssembly &, const ComposedPose *restore,
                std::optional<warm::OccurrenceId> focus = {});
  ~ComposedSNode();
  bool on_cuda() const;
  void select(const ActiveAssembly &, const ComposedPose *restore = nullptr);
  void tick();
  ComposedFrame observe() const;
  const warm::OccurrenceId &identity(int slot) const;
 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace assembly
