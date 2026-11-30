#pragma once

#include "live_study.h"

namespace viewport {
struct RetainedPopulationRestart {
  std::uint64_t insertion_slots{};
  std::vector<assembly::PreparedRootClone> clones;
};
struct CompactRestartPositions {
  std::string fingerprint;
  std::vector<field::FrameAnchor> xyz;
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
  Json structure, revisions;
  assembly::PreparedRestart state;
};

RetainedRestart read_retained_restart(const std::string &path);
void verify_retained_catalogue(const RetainedRestart &, const warm::Bundle &);
assembly::PreparedRestart prepare_retained_restart(const RetainedRestart &, const warm::Bundle &);
void rebind_retained_revisions(const RetainedRestart &, warm::Bundle &);
void save_retained_restart(const std::string &path, const CompletedState &,
                           const warm::Bundle &, const warm::BundleRef &catalogue, double dt,
                           std::optional<std::uint64_t> insertion_slots={});
assembly::PreparedStudySubmission retained_restart_submission(
    std::shared_ptr<const assembly::ActiveAssembly>, const RetainedRestart &, field::HostPath,
    field::PreparedMotion);
}
