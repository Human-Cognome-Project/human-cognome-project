#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>

#include "field/activity.h"
#include "field/prepared_storage.h"
#include "field/tick_execution.h"

namespace field::testing {
struct TickExecutionAccess {
  static void retire_first(Harness &h) {
    auto &storage = *h.prepared_;
    const auto claim_pair = [](engine::PreparedRecordMap &map) {
      const auto first = map.define(0, 1);
      const auto second = map.define(1, 1);
      if (first.status != engine::RecordStatus::Ok || first.handle.record != 0 ||
          second.status != engine::RecordStatus::Ok || second.handle.record != 1 ||
          map.release(first.handle).status != engine::RecordStatus::Ok)
        throw std::runtime_error("expected record 0 retired and record 1 live");
      return second.handle;
    };
    storage.particle_headers[1] = claim_pair(storage.particles);
    storage.field_headers[1] = claim_pair(storage.fields);
    storage.live.particles = 1;
    storage.live.fields = 1;
  }

  static void field_masses(Harness &h, double vacant) {
    const int offset = kCenM * h.field_capacity();
    h.group_values_[offset] = vacant;
    h.group_values_[offset + 1] = 4;
    if (h.group_array_)
      h.group_values_.upload(*h.group_array_);
  }

  static void particle_inputs(Harness &h, double vacant,
                              const std::array<double, 3> &xyz) {
    const int stride = h.particle_capacity();
    h.particle_values_[kMass * stride] = vacant;
    h.particle_values_[kMass * stride + 1] = 4;
    for (int axis = 0; axis < 3; ++axis) {
      const int offset = (kPosX + axis) * stride;
      h.particle_values_[offset] = xyz[axis];
      h.particle_values_[offset + 1] = xyz[axis];
    }
    if (h.particle_array_)
      h.particle_values_.upload(*h.particle_array_);
  }

  static void begin(Harness &h, bool all, bool invalidate) {
    auto *tick = h.tick_execution_.get();
    if (tick) {
      tick->copy(false);
      tick->selection_.stage();
    }
    h.activity_->begin(h, all, invalidate, false, tick);
    // Expose just the candidate selection through the existing diagnostic readback.
    if (tick)
      tick->selection_.publish();
  }

  static void clear_activity(Harness &h) { h.activity_->clear(); }
  static void reset_activity(Harness &h) { h.activity_->reset(); }
  static void seed_mass(Harness &h, bool seed) { h.launch_clear(seed); }
};
}  // namespace field::testing

namespace {
using namespace field;
using Access = testing::TickExecutionAccess;

void require(bool ok, const char *message) {
  if (!ok)
    throw std::runtime_error(message);
}

PreparedCapacity capacity(PreparedMotion motion) {
  const bool point = motion == PreparedMotion::DirectTarget;
  const auto profile = point ? NumericalProfile::retained() : NumericalProfile::trial(50);
  const auto mode = point ? PreparedHierarchyMode::IndependentFields
                          : PreparedHierarchyMode::ExpressedTree;
  BudgetDemand limits;
  limits.values = {2, 2, 2, 1, 0, 8, 0, 2};
  if (point) {
    limits[Budget::CascadeNodes] = 2;
    limits[Budget::CascadeCoverage] = 2;
    limits[Budget::LiveResponses] = 2;
    limits[Budget::TickWork] = 4096;
  }
  limits[Budget::ScratchBytes] = detail::PreparedStorage::required_scratch(
      limits, false, profile, mode, motion);
  if (point)
    limits[Budget::ScratchBytes] += 32 * 1024 * 1024;  // Candidate kernel metadata.
  return PreparedCapacity(limits, profile, mode, motion);
}

// Native inspection encodes presence as bit 0 and activity as bit 1.
constexpr std::array<int, 2> idle{0, 1}, live_active{0, 3};

std::array<int, 2> field_mask(Harness &h) {
  h.inspect_prepared();
  const auto &mask = h.prepared_storage().inspection_flags;
  return {mask[2], mask[3]};
}

void field_invalidation(Harness &h) {
  Access::clear_activity(h);
  Access::field_masses(h, 0);
  Access::begin(h, false, true);
  require(field_mask(h) == idle, "selective invalidation scheduled a field");
  for (const double vacant_mass : {0., 8.}) {
    Access::clear_activity(h);
    Access::field_masses(h, vacant_mass);
    Access::begin(h, true, false);
    require(field_mask(h) == live_active,
            "all-loaded invalidation did not schedule only the live field");
  }
}

void activity_reset(Harness &h) {
  Access::clear_activity(h);
  Access::field_masses(h, 0);
  Access::reset_activity(h);
  const auto fields = field_mask(h);
  const auto &storage = h.prepared_storage();
  const std::array<int, 2> bodies{storage.inspection_flags[0], storage.inspection_flags[1]};
  const int offset = h.numerical_profile().retained_float() ? 0 : 2 * h.particle_capacity();
  const std::array<int, 2> flagged{storage.inspection_state[offset],
                                    storage.inspection_state[offset + 1]};
  require(bodies == live_active && fields == live_active && flagged == idle,
          "reset did not schedule and flag only the live records");
}

std::array<double, 3> position(const Harness &h, int record) {
  return {h.particle64(kPosX, record), h.particle64(kPosY, record), h.particle64(kPosZ, record)};
}

void mass_seed(Harness &h, double vacant_mass) {
  const std::array<double, 3> xyz{std::nextafter(1., 2.), -std::nextafter(2., 3.),
                                  std::nextafter(4., 5.)};
  const std::array<double, 3> rounded{1., -2., 4.};
  Access::clear_activity(h);
  Access::particle_inputs(h, vacant_mass, xyz);
  Access::seed_mass(h, false);
  h.inspect_prepared();
  require(position(h, 0) == xyz && position(h, 1) == xyz && h.universal64() == 0,
          "clear with seed disabled changed input positions or mass");
  Access::seed_mass(h, true);
  h.inspect_prepared();
  require(h.universal64() == 4, "mass seed added vacant mass");
  require(position(h, 0) == xyz, "mass seed published vacant XYZ");
  require(position(h, 1) == rounded, "mass seed did not publish live XYZ at Q50");
}
}  // namespace

int main(int argc, char **argv) {
  try {
    require(argc == 3, "expected a site and a host path");
    const std::string_view site = argv[1], path_name = argv[2];
    require(path_name == "direct" || path_name == "bulk", "unknown host path");
    const auto path = path_name == "direct" ? HostPath::CpuDirect : HostPath::BulkCopy;
    engine::InstanceSettings settings;
    settings.read_environment = false;
    settings.cpu_threads = 2;
    engine::Runtime runtime(settings);
    require(runtime.arch() == taichi::Arch::x64, "expected actual x64 CPU backend");
    if (site == "field" || site == "reset") {
      for (const auto motion : {PreparedMotion::DirectTarget, PreparedMotion::ForceVelocity}) {
        Harness h(runtime, capacity(motion), path);
        Access::retire_first(h);
        if (motion == PreparedMotion::ForceVelocity)
          Access::particle_inputs(h, 0, {1., 0., 0.});
        if (site == "field")
          field_invalidation(h);
        else
          activity_reset(h);
      }
    } else {
      require(site == "mass-zero" || site == "mass-stale", "unknown presence guard site");
      Harness h(runtime, capacity(PreparedMotion::ForceVelocity), path);
      Access::retire_first(h);
      mass_seed(h, site == "mass-zero" ? 0. : 8.);
    }
    std::cout << site << ' ' << path_name << " x64 two workers PASS\n";
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
