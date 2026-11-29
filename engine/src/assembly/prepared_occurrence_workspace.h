#pragma once
#include "assembly/prepared_study_owner.h"

namespace assembly::detail {
// Reserved scratch and immutable admission templates, owned by the existing
// prepared owner. It owns no native execution or independent source authority.
class PreparedOccurrenceWorkspace {
  friend class PreparedStudyOwner;
 public:
  PreparedOccurrenceWorkspace(PreparedStudyOwner &, PreparationWork &);
 private:
  struct Participation {
    std::size_t occurrence{}, field{};
    std::uint64_t count{}, ordinal{};
    float share{};
  };
  struct IncomingBody {
    std::size_t slot{}, source_template{};
  };
  field::UpdateResult prepare(const PreparedStudyOwner &, const PreparedOccurrenceEdit &,
                              PreparationWork &);
  field::UpdateResult select_occurrence(const PreparedStudyOwner &, const PreparedOccurrenceEdit &,
                                        PreparationWork &, std::size_t &outgoing_at);
  field::UpdateResult select_parts(const PreparedStudyOwner &, const PreparedOccurrenceEdit &,
                                   PreparationWork &);
  void stage_source(const PreparedStudyOwner &, std::size_t source_template, std::uint64_t entry,
                    std::size_t staged, PreparationWork &);
  field::LiveRefreshSpec hierarchy() const;
  void publish(PreparedStudyOwner &);
  ReservedVector<std::size_t> live_, next_, node_fields_;
  ReservedVector<AdmissionOccurrenceCommand> catalogue_;
  ReservedVector<std::size_t> templates_;
  ReservedVector<int> addresses_;
  ReservedVector<unsigned char> known_;
  ReservedVector<IncomingBody> incoming_;
  ReservedVector<AdmissionOccurrenceCommand> incoming_sources_;
  ReservedVector<field::PlacementIntrinsic> incoming_intrinsics_;
  ReservedVector<field::FrameAnchor> starts_;
  ReservedVector<engine::RecordHandle> next_bodies_;
  ReservedVector<field::UpdateCommand> definitions_, commands_;
  ReservedVector<field::PlacementIntrinsic> intrinsics_;
  ReservedVector<Participation> participation_;
  ReservedVector<field::LiveRefreshNode> nodes_;
  ReservedVector<int> children_;
  // Per field record, count rows first and then scatter into its descriptor span.
  ReservedVector<std::size_t> field_cursors_;
  ReservedVector<field::LiveRefreshContribution> contributions_;
  std::uint64_t address_selection_work_{};
  bool parts_{}, adding_{}, new_identity_{};
};
}  // namespace assembly::detail
