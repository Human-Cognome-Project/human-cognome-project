#pragma once

#include <optional>

#include "engine/record_map.h"
#include "field/prepared_capacity.h"

namespace field {
// Internal, exclusively owned, synchronized execution boundary. Definition
// identities belong to the source adapter; these identify live occurrences.
enum class UpdateOp : std::int32_t {
  DefineParticle,
  DefineField,
  RetireParticle,
  RetireField,
  InsertParticipation,
  ReplaceParticipation,
  RemoveParticipation,
  InsertContact,
  RemoveContact,
  ReplaceFocus,
  ReweightParticle
};
struct UpdateRef {
  engine::RecordHandle handle;
  std::int32_t command{-1};  // >=0 refers to a definition in this batch
  static UpdateRef existing(engine::RecordHandle h) {
    return {h, -1};
  }
  static UpdateRef pending(int command) {
    return {{}, command};
  }
};
struct UpdateCommand {
  UpdateOp operation{};
  std::int32_t kind{1}, address{-1};
  UpdateRef first, second;
  std::uint64_t row{}, generation{}, ordinal{};
  // Insert positions are indexes in the final ordered ledger. Existing rows
  // retain their relative order; two insertions cannot occupy one position.
  std::uint64_t position{};
  float share{1};
  // Exact source denominator. ReweightParticle is private to generated branch
  // exchange, which stages the matching numerical mass on an existing claim.
  std::optional<std::uint64_t> exact_mass;   // DefineParticle/ReweightParticle
  std::optional<std::uint64_t> exact_count;  // Insert/ReplaceParticipation only
};
enum class UpdateStatus {
  Ok,
  NoChange,
  InvalidInput,
  Stale,
  CapacityExhausted,
  Unsupported,
  InvalidNumerics,
  Unready
};
// Completed native record-map observations at the exclusive update barriers.
// A rejected/preflight-only request has sampled=false: zero is not a measured
// peak. Counts are occupied native records, not backing bytes or admission credit.
struct UpdateClaimObservation {
  bool sampled{};
  std::uint64_t particles_before{}, fields_before{}, particles_peak{}, fields_peak{},
      particles_after{}, fields_after{};
};
struct UpdateResult {
  UpdateStatus status{UpdateStatus::InvalidInput};
  BudgetFailure failure{};
  std::uint64_t generation{};
  std::uint64_t structural_visits{}, index_visits{}, upload_bytes{},
      readback_bytes{}, synchronizations{}, collections{};
  std::uint64_t hierarchy_nodes{}, responses{}, repair_visits{}, repair_fields{};
  // Private admission preflight demand; never an admission-ready token.
  std::uint64_t contact_pairs{}, contact_work{};
  // Completed intradevice copy requests, separate from host transfer bytes.
  std::uint64_t native_copy_bytes{};
  UpdateClaimObservation claims{};
  std::uint64_t exchange_record_visits{}, placement_synchronizations{};
};
}  // namespace field
