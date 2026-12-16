#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "assembly/membership_fields.h"

namespace warm { class StartingGeometry; }

namespace assembly {
namespace testing { struct ActiveAssemblyAccess; }
namespace detail { class StructuralAdmissionPlan; class PreparedLodWorkspace; class PreparedStudyOwner; }
struct LocalRef {
  warm::ObjectKey object;
  warm::Uuid version, owner;
};
struct LocalValue {
  LocalRef ref;
  std::uint64_t entry{0}, mass{0};
  Point centroid;
  std::vector<Sphere> components;
  InitialState initial;
};
struct ContextOverlay {
  warm::OccurrenceId occurrence;
  LocalRef target;
};
struct LocalPlacement {
  warm::OccurrenceId occurrence;
  InitialState initial;
};
struct LocalGeometry {
  warm::ObjectKey shared_definition;
  Point centroid;
  std::vector<Sphere> components;
};
// Supplied immutable analyst snapshot, not a warm Tool or Bundle. The owner
// attests version/coherence; this interface never opens a private source.
struct LocalInput {
  LocalRef source;
  std::vector<LocalValue> values;
  std::vector<ContextOverlay> context;
  std::vector<LocalPlacement> placements;
  std::vector<LocalGeometry> geometry;
};
struct Origin {
  OccurrenceKey occurrence;
  std::optional<warm::ToolRef> shared;
  std::optional<LocalRef> local;
  // Exactly one complete pin owns the definition. The reference is borrowed
  // from this value, not the source assembly or native execution.
  const warm::ObjectKey &definition() const;
};

// Hot declaration for a pinned definition on one conceptual level. Parent
// entries follow construction ordinals. An empty entry leaves that share folded.
struct ComposedFieldFormula {
  warm::ToolRef definition;
  int level_node;
  std::string definition_use;
  std::vector<std::optional<std::string>> parent_uses;
};
struct ComposedFieldFocus {
  warm::ToolRef definition;
  int level_node;
  std::string use;
};

// Pure logical hot state. No Program, SNode pointers, manager or SQL handles.
// Even private-derived placements referring only to shared tools live here.
class ActiveAssembly {
 public:
  static ActiveAssembly assemble(warm::Bundle shared, warm::Uuid owner,
                                 bool requires_local,
                                 std::optional<LocalInput> local = {}, const warm::Uuid &study = {},
                                 MembershipBasis = MembershipBasis::OwningLetter,
                                 std::shared_ptr<const warm::StartingGeometry> = {});
  ActiveAssembly revise(std::optional<LocalInput> local) const;
  ActiveAssembly restart() const;
  ActiveAssembly focus(std::vector<FocalField> fields) const;
  // Caller-side immutable view of the same declared recipe/study. No native
  // state changes; the prepared owner separately validates/commits exposure.
  ActiveAssembly expose_all(warm::Exposure) const;
  // Reproject an explicit v3 selection against the same pinned declarations.
  ActiveAssembly select_composed(warm::RecipeTable<warm::Selection>) const;
  // An explicit surface leaves undeclared parent uses folded. The original
  // composed path supplies its ordinary parent fields without a surface.
  ActiveAssembly with_composed_field_formulas(std::vector<ComposedFieldFormula>,
      std::optional<std::vector<ComposedFieldFocus>> = std::nullopt) const;
  bool has_composed_field_formulas() const { return bool(composed_surface_); }
  std::string_view composed_use_name(FieldUse) const;
  const std::vector<FieldKey> *composed_focus() const;
  FieldUse composed_definition_use(const warm::ToolRef &,int,
      detail::PreparationWork * = nullptr) const;
  std::optional<FieldUse> composed_parent_use(const warm::ToolRef &,int,std::size_t,
      detail::PreparationWork * = nullptr) const;
  std::optional<ParentContribution> composed_parent_field(std::size_t) const;
  void require_complete_composed_cover() const;
  warm::Exposure exposure(std::uint64_t entry) const { return projection_.exposure(entry); }
  bool inputs_available() const {
    return !requires_local_ || local_.has_value();
  }
  const warm::Uuid &study() const { return projection_.study(); }
  const warm::Uuid &generation() const { return generation_; }
  const warm::Uuid &owner() const { return owner_; }
  const warm::Uuid &instance() const { return projection_.recipe().owner; }
  const warm::Bundle &shared_recipe() const { return projection_.recipe(); }
  const MembershipFields &memberships() const { return memberships_; }
  // Possible level-qualified participation over the declared composed paths.
  MembershipFields composed_membership_inventory() const;
  const std::optional<LocalInput> &local() const { return local_; }
  std::size_t projected_occurrence_count() const { return projection_.occurrence_count(); }
  ProjectedOccurrence projected_occurrence(std::size_t index) const {
    return projection_.occurrence(index);
  }
  std::size_t projected_parent_count() const { return projection_.parent_count(); }
  ParentContribution projected_parent(std::size_t index) const {
    return projection_.parent(index);
  }
  std::vector<Origin> origins() const;
  StudyInput bind(const std::vector<StudyNode> &nodes) const;
  // Coordinate-free v2 handoff for native prepared admission. No live slots,
  // starts or native execution are created. Local overlays are not supported yet.
  StructuralStudyInput bind_structure(const std::vector<StudyNode> &nodes) const;

 private:
  friend class detail::StructuralAdmissionPlan;
  friend class detail::PreparedLodWorkspace;
  friend class detail::PreparedStudyOwner;
  friend struct testing::ActiveAssemblyAccess;
  ActiveAssembly(LetterProjection projection, warm::Uuid owner, bool required,
                 std::optional<LocalInput> local, MembershipBasis);
  struct ResolvedFieldFormula;
  struct ComposedSurface;
  const ResolvedFieldFormula *composed_formula(const warm::ToolRef &,int,
      detail::PreparationWork *) const;
  LetterProjection projection_;
  MembershipFields memberships_;
  warm::Uuid owner_, generation_;
  bool requires_local_;
  MembershipBasis membership_basis_;
  std::optional<LocalInput> local_;
  std::vector<FocalField> focal_fields_;
  bool focus_override_{false};
  std::shared_ptr<const ComposedSurface> composed_surface_;
  std::shared_ptr<const warm::StartingGeometry> starting_geometry_;
};
}  // namespace assembly
