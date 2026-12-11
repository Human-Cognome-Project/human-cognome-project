#pragma once

#include "live_study.h"

#include <filesystem>

namespace viewport {
struct RetainedPopulationRestart {
  std::uint64_t insertion_slots{};
  std::vector<assembly::PreparedRootClone> clones;
};
struct CompactRestartPositions {
  std::string fingerprint;
  std::vector<field::FrameAnchor> xyz;
};
struct PackedOccurrence {
  warm::OccurrenceId id;
  std::uint32_t node{};
  bool operator==(const PackedOccurrence &other) const {
    return id == other.id && node == other.node;
  }
};
struct PackedRestartTemplate {
  Json manifest;
  std::filesystem::path recovery;
  bool wide{};
  std::vector<assembly::ScaleBinding> space;
  // Empty for a uniform catalogue exposure. Explicit physical rows are in XYZ order.
  std::vector<PackedOccurrence> active;
  std::vector<warm::ObjectKey> selectors;
  // Composed parts selections include zero-residual paths. Other entries are folded.
  std::optional<std::vector<PackedOccurrence>> disclosed;
};
struct RetainedRestart {
  warm::Uuid study;
  warm::BundleRef catalogue, recipe;
  std::uint64_t tick{};
  double dt{field::Parameters64{}.dt};
  warm::Exposure exposure{};
  std::vector<std::string> letters;
  std::optional<std::string> focus_byte;
  std::optional<RetainedPopulationRestart> population;
  std::optional<CompactRestartPositions> compact;
  std::optional<PackedRestartTemplate> packed;
  Json structure, revisions;
  assembly::PreparedRestart state;
  bool composed() const { return packed && packed->disclosed.has_value(); }
};

RetainedRestart read_retained_restart(const std::string &path);
void read_retained_recovery(RetainedRestart &);
void verify_retained_catalogue(const RetainedRestart &, const warm::Bundle &,
                               const std::vector<std::string> &requested_letters = {});
assembly::PreparedRestart prepare_retained_restart(const RetainedRestart &, const warm::Bundle &);
assembly::PreparedRestart transfer_folded_seed(const RetainedRestart &, const warm::Bundle &original,
                                               const warm::Bundle &target);
void rebind_retained_revisions(const RetainedRestart &, warm::Bundle &);
enum class PopulationCheckpoint { Packed, V4 };
enum class CheckpointSave { Saved, VisibleDurabilityUnconfirmed };
CheckpointSave save_retained_restart(const std::string &path, const CompletedState &,
                           const warm::Bundle &, const warm::BundleRef &catalogue, double dt,
                           std::optional<std::uint64_t> insertion_slots={},
                           PopulationCheckpoint format=PopulationCheckpoint::Packed,
                           const assembly::ActiveAssembly *active=nullptr);
assembly::PreparedStudySubmission retained_restart_submission(
    std::shared_ptr<const assembly::ActiveAssembly>, const RetainedRestart &, field::HostPath,
    field::PreparedMotion, field::RetainedResponse = field::RetainedResponse::CentreOffset,
    field::RetainedRounding = field::RetainedRounding::NearestEven,
    field::RetainedFrameTransport = field::RetainedFrameTransport::Published);
}
