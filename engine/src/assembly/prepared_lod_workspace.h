#pragma once
#include "assembly/prepared_submission.h"
#include "assembly/prepared_study_owner.h"

namespace assembly::detail {
// Prepared metadata/command scratch in the existing owner's reservation domain.
// Editable single-byte templates support presence edits. Fixed presence
// uses the ordered replacement cohorts of the two prepared exposure plans.
// Both immutable plans and all maps/scratch live in the owner's reservation
// domain. No native state or execution authority lives here. The owner swaps
// these maps only after the one native transaction has completely committed.
class PreparedLodWorkspace {
  friend class PreparedStudyOwner;
 public:
  PreparedLodWorkspace(PreparedStudyOwner &, const PreparedLodAlternative &,
      ReservedUnique<StructuralAdmissionPlan>, bool editable, bool fixed_character,
      PreparationWork &);
 private:
  struct Participation { std::size_t occurrence{}, field{}; field::UpdateCommand command; };
  struct LiveTemplate { std::size_t occurrence{}; field::UpdateRef body; };
  struct Side {
    ReservedUnique<StructuralAdmissionPlan> plan;
    ReservedVector<Participation> edges;
    ReservedVector<std::size_t> scope_publishers;
    ReservedVector<std::size_t> edge_offsets;
    ReservedVector<int> field_addresses;
    explicit Side(ReservationDomain *d):edges(ReservationAllocator<Participation>(d)),
        scope_publishers(ReservationAllocator<std::size_t>(d)),
        edge_offsets(ReservationAllocator<std::size_t>(d)),field_addresses(ReservationAllocator<int>(d)){}
  };
  field::UpdateResult presence(const PreparedStudyOwner &, const PreparedOccurrenceEdit &, PreparationWork &);
  field::UpdateResult exposure(const PreparedStudyOwner &, const PreparedLodEdit &, PreparationWork &);
  field::UpdateResult build(const PreparedStudyOwner &, PreparationWork &);
  field::UpdateResult build_catalogue(const PreparedStudyOwner &, PreparationWork &);
  field::UpdateResult build_independent_refresh(const PreparedStudyOwner &, std::size_t edge_begin,
                                                PreparationWork &);
  bool retires(const engine::RecordHandle &, PreparationWork &) const;
  void discard_candidate() noexcept;
  // A queued insertion carries the prepared rows into the completed tick.
  struct CandidateLifetime {
    PreparedLodWorkspace *workspace;
    bool queued{};
    ~CandidateLifetime() {
      if (workspace && !queued) workspace->discard_candidate();
    }
  };
  void publish(PreparedStudyOwner &, const field::detail::PreparedStorage &);
  field::LiveRefreshSpec hierarchy() const;
  const auto &field_sources() const { return sides_[side_].plan->fields(); }
  const auto &body_sources() const {
    return catalogue_edits_ ? rows_ : fixed_presence_ ? sides_[side_].plan->occurrences() : catalogue_;
  }
  const auto *body_selection() const {
    return catalogue_edits_ ? &row_ordinals_ : fixed_presence_ ? nullptr : &live_;
  }
  const auto *field_selection() const { return catalogue_edits_ ? &field_ordinals_ : nullptr; }
  warm::Exposure exposure() const { return side_ ? warm::Exposure::Parts : warm::Exposure::Aggregate; }
  std::array<Side,2> sides_;
  ReservedVector<AdmissionOccurrenceCommand> catalogue_, next_catalogue_;
  AdmissionOccurrenceCommand incoming_source_;
  ReservedVector<std::size_t> templates_, live_, next_, order_;
  ReservedVector<unsigned char> known_;
  ReservedVector<int> addresses_, field_commands_;
  ReservedVector<engine::RecordHandle> next_bodies_, next_fields_, outgoing_;
  ReservedVector<field::UpdateCommand> commands_;
  ReservedVector<field::PlacementIntrinsic> intrinsics_;
  ReservedVector<field::FrameAnchor> starts_;
  ReservedVector<field::PlacementExchangeGroup> groups_, fixed_groups_;
  ReservedVector<field::LiveRefreshNode> nodes_;
  ReservedVector<int> children_;
  ReservedVector<field::LiveRefreshContribution> contributions_;
  ReservedVector<AdmissionOccurrenceCommand> rows_, candidate_rows_;
  ReservedVector<std::size_t> row_ordinals_, next_row_ordinals_, offsets_;
  ReservedVector<std::size_t> incoming_rows_, incoming_positions_;
  ReservedVector<std::size_t> field_ordinals_, next_field_ordinals_;
  ReservedVector<int> field_indices_, node_indices_, scope_branches_;
  ReservedVector<int> current_field_addresses_, current_field_records_, pending_fields_;
  ReservedVector<std::size_t> field_cursors_;
  ReservedVector<LiveTemplate> live_templates_;
  field::UpdateRef bootstrap_focus_;
  std::size_t side_{}, target_{}, selected_{}, source_template_{}, path_capacity_{}, address_stride_{};
  std::size_t incoming_fields_{};
  const bool independent_, catalogue_edits_, size_rows_;
  bool bootstrapping_{};
  const bool fixed_presence_;
  const IndependentLodEdits independent_edits_;
  bool changing_{}, adding_{}, new_identity_{}, scoped_rows_{};
};
}
