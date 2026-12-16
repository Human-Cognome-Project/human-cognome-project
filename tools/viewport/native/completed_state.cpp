#include "snapshot.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <set>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "field/prepared_storage.h"
#include "field/live_hierarchy.h"

namespace viewport {
namespace {
void require(bool ok, const char *text) {
  if (!ok)
    throw std::invalid_argument(text);
}
bool same(const engine::RecordHandle &a, const engine::RecordHandle &b) {
  return a.context == b.context && a.incarnation == b.incarnation &&
         a.address == b.address && a.record == b.record;
}
Json record(const engine::RecordHandle &h) {
  return {{"context", std::to_string(h.context)},
          {"incarnation", std::to_string(h.incarnation)},
          {"address", h.address},
          {"record", h.record}};
}
const char *backend(taichi::Arch arch) {
  if (arch == taichi::Arch::x64)
    return "native_cpu";
  if (arch == taichi::Arch::cuda)
    return "native_cuda";
  throw std::invalid_argument("viewport: unsupported actual backend");
}
const char *response_kind(field::LiveResponseKind kind) {
  switch (kind) {
    case field::LiveResponseKind::Local:
    case field::LiveResponseKind::ContextualTarget: return "local";
    case field::LiveResponseKind::Inherited: return "inherited";
    case field::LiveResponseKind::ScopedInherited: return "scoped_inherited";
    case field::LiveResponseKind::PreferredPoint: return "preferred_point";
    case field::LiveResponseKind::PinnedPoint: return "pinned_point";
  }
  return nullptr;
}
using Clock = std::chrono::steady_clock;
double elapsed(Clock::time_point start) {
  return std::chrono::duration<double, std::milli>(Clock::now() - start)
      .count();
}
Json response_envelope(std::optional<std::uint64_t> generation, std::uint64_t tick,
                       const std::array<double,3> &frame, ResponseRequest request) {
  return {{"status", "unavailable"},
          {"generation", generation ? Json(std::to_string(*generation)) : Json()},
          {"tick", std::to_string(tick)}, {"frame", frame},
          {"work_limit", std::to_string(request.work_limit)},
          {"work_required", "0"}, {"work_used", "0"}, {"readback_bytes", "0"},
          {"capacity", "0"}, {"count", "0"},
          {"packets", Json::array()}, {"rows", Json::array()}};
}
}  // namespace
HarnessBinding bind(field::Harness &h, assembly::ActiveReport mapping) {
  require(h.ready() && h.prepared(),
          "viewport: ready prepared execution required");
  const auto &s = h.prepared_storage();
  require(
      mapping.prepared.capacity == h.particle_capacity() &&
          mapping.prepared.groups.size() == std::size_t(h.field_capacity()) &&
          mapping.prepared.particles.size() == s.live.particles,
      "viewport: incomplete native source mapping");
  require(!mapping.handle.session.nil() && !mapping.handle.study.nil() &&
              !mapping.handle.generation.nil() && !mapping.owner.nil() &&
              !mapping.instance.nil(),
          "viewport: incomplete execution identity");
  HarnessBinding out{
      std::move(mapping), s.generation, h.live_hierarchy_installed(), {}, {}};
  std::set<int> slots;
  for (const auto &p : out.mapping.prepared.particles) {
    const int slot = p.occurrence.slot;
    require(slot >= 0 && slot < h.particle_capacity() &&
                slots.insert(slot).second &&
                s.particle_headers[slot].record == slot &&
                p.exact_mass == s.source_masses[slot],
            "viewport: occurrence/native source mismatch");
    out.bodies.push_back(s.particle_headers[slot]);
  }
  for (const auto &f : s.field_headers)
    if (f.context && f.record >= 0)
      out.fields.push_back(f);
  require(out.mapping.prepared.focal_groups.size() == s.live.focus,
          "viewport: focal mapping size mismatch");
  for (std::size_t i = 0; i < s.live.focus; ++i)
    require(out.mapping.prepared.focal_groups[i] == s.focal[i].record,
            "viewport: focal mapping mismatch");
  return out;
}
namespace {
template<class Binding>
CompletedState observe_prepared(field::Harness &h, Binding &&binding,
                                std::optional<IntentRequest> request,
                                std::optional<ResponseRequest> responses) {
  const auto start = Clock::now();
  if (request) require(std::isfinite(request->gravity) && request->gravity >= 0,
                       "viewport: invalid diagnostic gravity");
  require(h.ready() && h.prepared(), "viewport: execution not ready");
  const auto &s = h.prepared_storage();
  require(binding.generation == s.generation &&
              binding.installed == h.live_hierarchy_installed() &&
              binding.bodies.size() == s.live.particles &&
              binding.fields.size() == s.live.fields &&
              binding.mapping.prepared.particles.size() == s.live.particles,
          "viewport: stale native snapshot binding");
  for (const auto &body : binding.bodies)
    require(body.record >= 0 && body.record < h.particle_capacity() &&
                same(body, s.particle_headers[body.record]),
            "viewport: foreign/recycled body binding");
  for (const auto &field : binding.fields)
    require(field.record >= 0 && field.record < h.field_capacity() &&
                same(field, s.field_headers[field.record]),
            "viewport: foreign/recycled field binding");
  CompletedState out;
  out.backend = backend(h.actual_arch());
  out.prepared_generation = s.generation;
  out.tick = s.completed_ticks;
  if (s.capacity.independent_fields()) {
    out.typed_workspace_bytes = s.typed_workspace_bytes();
    out.numerical_array_bytes = s.capacity.numerical_bytes();
    out.reserved_native_bytes = out.numerical_array_bytes;
    for (const auto &extent : s.manifest)
      if (std::string_view(extent.name) != "unused-binding-reserve")
        out.reserved_native_bytes += extent.bytes;
    out.native_participation_rows = s.live.edges;
    out.participation_capacity = h.participation_capacity();
    out.command_workspace_slots = s.commands.size();
  }
  const auto primary_before = h.timings().download_bytes;
  h.inspect_prepared();  // Synchronizes and reads this execution, including
                         // sleepers.
  out.report = std::forward<Binding>(binding).mapping;
  auto &r = out.report;
  r.numerical_profile = h.numerical_profile();
  r.local_coordinates = s.capacity.composed_objects();
  r.frame_anchor = h.frame_anchor();
  r.demand = h.demand();
  r.particles.clear();
  r.groups.clear();
  r.determined.clear();
  r.particles64.clear();
  r.groups64.clear();
  r.determined64.clear();
  if (r.numerical_profile.wide()) {
    r.particles64 = h.particles64();
    r.groups64 = h.groups64();
    r.determined64 = h.determined64();
    out.numeric_copy_bytes =
        (r.particles64.size() + r.groups64.size() + r.determined64.size()) *
        sizeof(double);
  } else {
    r.particles = h.particle_data;
    r.groups = h.group_data;
    r.determined = h.determined();
    if (r.local_coordinates) r.spatial_addresses = h.inspect_spatial_addresses();
    out.numeric_copy_bytes =
        (r.particles.size() + r.groups.size() + r.determined.size()) *
        sizeof(float);
  }
  const auto primary_bytes = h.timings().download_bytes - primary_before;
  out.requested_readback_bytes =
      primary_bytes + s.inspection_flags.size() * sizeof(int) +
      sizeof(s.inspection_counts) + s.inspection_state.size()*sizeof(int) +
      s.inspection_motion_values.bytes() +
      (11 + (primary_bytes && !r.direct_targets ? 1 : 0))*r.numerical_profile.bytes();
  // Copy packet-slot associations before the next synchronized operation ends
  // the borrowed hierarchy inspection. Slots are sparse after refresh.
  std::map<int,std::uint64_t> packets;
  if (binding.installed) {
    const auto &v = h.inspect_live_hierarchy();
    out.requested_readback_bytes +=
        (v.slots.size() + v.previous.size()) * sizeof(double) +
        (v.slots32.size() + v.previous32.size()) * sizeof(float) +
        v.selectors.size() * sizeof(int) +
        (v.counters.size() + v.visits.size()) * sizeof(std::int64_t);
    require(v.node_count == s.live.fields && v.order.size() >= v.node_count,
            "viewport: incomplete installed comparison metadata");
    // Refresh preserves packet slots by identity, so live comparisons can have
    // holes. Logical order is separate from their stable numerical locations.
    out.comparisons.reserve(v.node_count);
    for (std::size_t logical = 0; logical < v.node_count; ++logical) {
      const int slot = v.order[logical];
      require(slot >= 0 && std::size_t(slot) < v.nodes.size(),
              "viewport: invalid live comparison slot");
      out.comparisons.push_back(v.nodes[slot]);
      if (responses)
        require(packets.emplace(slot,v.nodes[slot].comparison).second,
                "viewport: duplicate live packet slot");
    }
    for (const auto &node : out.comparisons)
      require(node.field.record >= 0 &&
                  node.field.record < h.field_capacity() &&
                  same(node.field, s.field_headers[node.field.record]),
              "viewport: stale installed comparison identity");
  }
  if (responses) {
    out.response_trace = response_envelope(s.generation,out.tick,r.frame_anchor,*responses);
    auto &trace = out.response_trace;
    if (binding.installed) {
      const auto &v = h.inspect_live_responses(responses->work_limit);
      trace["work_required"] = std::to_string(v.work_required);
      trace["work_used"] = std::to_string(v.work_used);
      trace["readback_bytes"] = std::to_string(v.readback_bytes);
      if (v.status == field::CascadeStatus::CapacityExhausted) {
        trace["status"] = "budget_refused";
      } else {
        require(v.status == field::CascadeStatus::Ok && v.generation == s.generation &&
                    v.completed_ticks == out.tick && v.frame_anchor == r.frame_anchor &&
                    v.responses <= v.capacity && v.values.size() == 10*v.capacity &&
                    v.identities.size() == 4*v.capacity && v.fractions.size() == 2*v.capacity,
                "viewport: inconsistent response observation");
        trace["status"] = "ok";
        trace["capacity"] = std::to_string(v.capacity);
        trace["count"] = std::to_string(v.responses);
        if (v.connector_work)
          trace["connector_work"] = std::to_string(v.connector_work);
        for (const auto &[slot,comparison] : packets)
          trace["packets"].push_back({{"slot",slot},{"comparison",std::to_string(comparison)}});
        std::map<int,const engine::RecordHandle *> bodies;
        for (const auto &body : binding.bodies) bodies.emplace(body.record,&body);
        for (std::size_t row=0; row<v.responses; ++row) {
          const auto identity = [&](int col) { return v.identities[col*v.capacity+row]; };
          const auto scalar = [&](int col) { return v.values[col*v.capacity+row]; };
          const int body=identity(0), child=identity(1), parent=identity(2), kind=identity(3);
          const auto *name = response_kind(static_cast<field::LiveResponseKind>(kind));
          require(bodies.count(body) && packets.count(child) && packets.count(parent) &&
                      name &&
                      (scalar(8) == 0 || scalar(8) == 1) && (scalar(9) == 0 || scalar(9) == 1),
                  "viewport: invalid native response identity or flags");
          // Nonfinite extraction operands remain explicitly unavailable. The
          // native validity flag is retained, not upgraded into formula validity.
          const auto number = [&](int col) { const auto x=scalar(col);
            return std::isfinite(x) ? Json(x) : Json(); };
          trace["rows"].push_back({{"body",record(*bodies.at(body))},
              {"child",child}, {"parent",parent}, {"kind",name},
              {"numerator",std::to_string(v.fractions[row])},
              {"denominator",std::to_string(v.fractions[v.capacity+row])},
              {"delta",{number(0),number(1),number(2)}},
              {"recipient",{number(3),number(4),number(5)}},
              {"body_mass",number(6)}, {"source_mass",number(7)},
              {"production_eligible",s.capacity.direct_targets() || scalar(8) == 1},
              {"extraction_valid",scalar(9) == 1}});
        }
        out.numeric_copy_bytes += v.responses*8*sizeof(double);
        out.requested_readback_bytes += v.readback_bytes;
      }
    }
  }
  if (request) {
    out.intent = {{"status", "unavailable"}, {"gravity", request->gravity},
                  {"generation", std::to_string(s.generation)},
                  {"tick", std::to_string(out.tick)}, {"frame", r.frame_anchor},
                  {"work_limit", std::to_string(request->work_limit)},
                  {"work_required", "0"}, {"work_used", "0"},
                  {"readback_bytes", "0"}, {"rows", Json::array()}};
    if (binding.installed && !r.direct_targets) {
      const auto &v = h.inspect_live_intent(request->gravity, request->work_limit);
      out.intent["work_required"] = std::to_string(v.work_required);
      out.intent["work_used"] = std::to_string(v.work_used);
      out.intent["readback_bytes"] = std::to_string(v.readback_bytes);
      if (v.status == field::CascadeStatus::CapacityExhausted) {
        out.intent["status"] = "budget_refused";
      } else {
        require(v.status == field::CascadeStatus::Ok && v.generation == s.generation &&
                    v.completed_ticks == out.tick && v.frame_anchor == r.frame_anchor,
                "viewport: inconsistent candidate observation");
        out.intent["status"] = "ok";
        for (const auto &body : binding.bodies) {
          const auto slot = std::size_t(body.record), P = v.capacity;
          require(slot < P && v.values.size() == 13*P, "viewport: candidate shape mismatch");
          const int status = int(v.values[slot]);
          require(status >= 0 && status <= 3, "viewport: invalid candidate status");
          Json relative = nullptr, position = nullptr;
          if (status == 1) {
            relative = Json::array(); position = Json::array();
            for (int k = 0; k < 3; ++k) {
              const double a = v.values[(7+k)*P+slot], b = v.values[(10+k)*P+slot];
              require(std::isfinite(a) && std::isfinite(b), "viewport: nonfinite candidate");
              relative.push_back(a); position.push_back(b);
            }
            out.numeric_copy_bytes += 6*sizeof(double);
          }
          out.intent["rows"].push_back({{"slot", body.record}, {"status", status},
              {"relative", relative}, {"position", position}});
        }
        out.requested_readback_bytes += v.readback_bytes;
      }
    }
  }
  require(s.generation == binding.generation && s.completed_ticks == out.tick,
          "viewport: concurrent native mutation during observation");
  out.body_records = std::forward<Binding>(binding).bodies;
  out.observation_ms = elapsed(start);
  return out;
}
}  // namespace
CompletedState observe(field::Harness &h, const HarnessBinding &binding,
                       std::optional<IntentRequest> request, std::optional<ResponseRequest> responses) {
  return observe_prepared(h,binding,request,responses);
}
CompletedState observe(field::Harness &h, HarnessBinding &&binding,
                       std::optional<IntentRequest> request, std::optional<ResponseRequest> responses) {
  return observe_prepared(h,std::move(binding),request,responses);
}
struct ActiveSessionAccess {
  static assembly::detail::PreparedStudyOwner *prepared(assembly::ActiveSession &session,
      const assembly::ExecutionHandle &handle, const warm::Uuid &owner) {
    return session.prepared_owner(handle,owner);
  }
};
CompletedState observe(assembly::ActiveSession &session,
                       const warm::Uuid &owner,
                       const assembly::ExecutionHandle &handle,
                       std::optional<IntentRequest> request, std::optional<ResponseRequest> responses) {
  if (request) require(std::isfinite(request->gravity) && request->gravity >= 0,
                       "viewport: invalid diagnostic gravity");
  if (auto *prepared = ActiveSessionAccess::prepared(session,handle,owner))
    return viewport::observe(*prepared,owner,handle,request,responses);
  const auto start = Clock::now();
  const auto before = session.timings(handle).download_bytes;
  CompletedState out;
  out.report = session.report(handle, owner);
  out.backend = session.on_cuda() ? "native_cuda" : "native_cpu";
  out.tick = session.completed_ticks(handle);
  out.requested_readback_bytes =
      session.timings(handle).download_bytes - before;
  const auto &r = out.report;
  out.numeric_copy_bytes =
      (r.particles.size() + r.groups.size() + r.determined.size()) *
          sizeof(float) +
      (r.particles64.size() + r.groups64.size() + r.determined64.size()) *
          sizeof(double);
  if (request) {
    // ActiveSession currently owns legacy FixedStudy execution, not a prepared
    // C3 hierarchy. Do not invent prepared identities or replay its geometry.
    out.intent = {{"status", "unavailable"}, {"gravity", request->gravity},
                  {"generation", nullptr}, {"tick", std::to_string(out.tick)},
                  {"frame", r.frame_anchor}, {"work_limit", std::to_string(request->work_limit)},
                  {"work_required", "0"}, {"work_used", "0"},
                  {"readback_bytes", "0"}, {"rows", Json::array()}};
  }
  if (responses)
    out.response_trace = response_envelope(std::nullopt,out.tick,r.frame_anchor,*responses);
  session.accept(out.report, owner);
  require(session.completed_ticks(handle) == out.tick,
          "viewport: concurrent native mutation during observation");
  out.observation_ms = elapsed(start);
  return out;
}
Json snapshot(const CompletedState &state, const CaptureContext &context) {
  require(state.tick == context.tick,
          "viewport: capture tick is not the completed native tick");
  require(state.backend == "native_cpu" || state.backend == "native_cuda",
          "viewport: unsupported actual capture backend");
  auto value = snapshot(state.report, context);
  Json nodes = Json::array(), bodies = Json::array();
  for (const auto &node : state.comparisons) {
    require(node.retained_fraction_bits >= 0 &&
                node.retained_fraction_bits <= engine::numeric::fraction_bits(node.storage),
            "viewport: unsupported comparison precision");
    nodes.push_back({{"comparison", std::to_string(node.comparison)},
                     {"field", record(node.field)},
                     {"level", node.level},
                     {"calculation_bits", 8*engine::numeric::element_bytes(node.calculation)},
                     {"storage_bits", 8*engine::numeric::element_bytes(node.storage)},
                     {"fraction_bits", node.retained_fraction_bits}});
  }
  for (const auto &h : state.body_records)
    bodies.push_back(record(h));
  value["execution"] = {
      {"backend", state.backend},
      {"mode", state.comparisons.empty() ? "flat" : "installed_hierarchy"},
      {"completed_tick", std::to_string(state.tick)},
      {"prepared_generation",
       state.prepared_generation
           ? Json(std::to_string(*state.prepared_generation))
           : Json()},
      {"body_records", bodies},
      {"comparisons", nodes}};
  if (!state.intent.is_null()) {
    if (!state.prepared_generation)
      require(state.comparisons.empty() && state.intent.at("status") == "unavailable" &&
                  state.intent.at("rows").empty() && state.intent.at("work_required") == "0" &&
                  state.intent.at("work_used") == "0" && state.intent.at("readback_bytes") == "0",
              "viewport: legacy execution cannot supply hierarchy intent");
    require(state.intent.at("generation") == (state.prepared_generation
                    ? Json(std::to_string(*state.prepared_generation)) : Json()) &&
                state.intent.at("tick") == std::to_string(state.tick) &&
                state.intent.at("frame") == Json(state.report.frame_anchor),
            "viewport: stale candidate capture metadata");
    value["intent"] = state.intent;
  }
  if (!state.response_trace.is_null()) {
    const auto &q=state.response_trace;
    require(q.at("generation") == (state.prepared_generation
                    ? Json(std::to_string(*state.prepared_generation)) : Json()) &&
                q.at("tick") == std::to_string(state.tick) &&
                q.at("frame") == Json(state.report.frame_anchor),
            "viewport: stale response capture metadata");
    if (!state.prepared_generation)
      require(state.comparisons.empty() && q.at("status") == "unavailable" &&
                  q.at("rows").empty() && q.at("packets").empty() &&
                  q.at("work_required") == "0" && q.at("work_used") == "0" &&
                  q.at("readback_bytes") == "0" && q.at("capacity") == "0" && q.at("count") == "0",
              "viewport: legacy execution cannot supply native responses");
    value["response_trace"] = q;
  }
  return value;
}
}  // namespace viewport
