#pragma once

#include "assembly/prepared_submission.h"
#include "live_study_io.h"
#include "snapshot.h"
#include <iosfwd>

namespace viewport {
struct LiveStudyInput {
  LiveCommandInput &commands;
  std::ostream &output;
  engine::InstanceSettings settings;
  field::HostPath path;
  std::optional<ResponseRequest> responses;
  std::optional<double> dt{};
  std::chrono::milliseconds period{250};
  bool running{false};
  std::uint64_t insertion_slots{};
  std::optional<std::string> composed_surface{};
  std::optional<std::string> watch_snapshot{};
  field::RetainedResponse response{field::RetainedResponse::CentreOffset};
  field::RetainedRounding rounding{field::RetainedRounding::NearestEven};
  field::RetainedFrameTransport frame_transport{field::RetainedFrameTransport::Published};
  bool transfer_seed{};
};

void write_live_event(const LiveStudyInput &, const Json &);
int run_live_study(const LiveStudyInput &, assembly::PreparedStudySubmission,
                   const std::string &label, const Json &source_metadata,
                   std::optional<double> physical_mass = {},
                   std::optional<std::uint64_t> source_mass = {},
                   std::optional<std::uint64_t> saved_tick = {});
int run_retained_live_study(const LiveStudyInput &,const std::vector<std::string> &letters,
                           const std::optional<std::string> &focus_byte,
                           const std::optional<std::string> &load_file,
                           std::optional<warm::Exposure> exposure);
}  // namespace viewport
