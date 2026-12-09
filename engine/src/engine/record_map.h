#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

#include "engine/runtime.h"

namespace engine {

enum class RecordStatus {
  Ok,
  NotFound,
  AlreadyDefined,
  CapacityExhausted,
  InvalidInput,
  Stale,
  WrongContext,
  Unready
};

struct RecordHandle {
  std::uint64_t context{0}, incarnation{0};
  int address{-1}, record{-1};
};
struct RecordResult {
  RecordStatus status{RecordStatus::InvalidInput};
  RecordHandle handle;
  int kind{0};
  std::uint64_t lookup_entries{0};
};

// Native metadata for trusted kernels, scoped to this map/runtime. Read-only
// use: mutation goes through the map boundary. Presence is not an awake bit.
struct RecordBindings {
  taichi::lang::SNode *presence{}, *address{}, *incarnation{}, *declaration{};
  taichi::lang::SNode *allocator{};  // Diagnostics for the native NodeManager.
  int potential_capacity{0}, record_capacity{0};
  int batch_capacity{1};
};

// Lightweight potential bytes + independently bounded native record references.
// Owns no physics state or scheduling policy. Calls require exclusive ownership
// of an engine boundary; they synchronize, and may not overlap another call or
// a kernel reading these bindings. Runtime must outlive this object/its
// kernels. Layout construction/destruction are resource operations, never
// stream updates.
class PreparedRecordMap {
  struct Impl;
 public:
  class Growth {
   public:
    ~Growth();
    const RecordBindings &bindings() const;
   private:
    friend class PreparedRecordMap;
    explicit Growth(std::unique_ptr<Impl>,const Impl &source);
    std::unique_ptr<Impl> impl_;
    std::uint64_t source_layout_{}, source_generation_{};
  };
  PreparedRecordMap(Runtime &runtime,
                    int potential_capacity,
                    int record_capacity,
                    int batch_capacity = 1);
  ~PreparedRecordMap();
  PreparedRecordMap(const PreparedRecordMap &) = delete;
  PreparedRecordMap &operator=(const PreparedRecordMap &) = delete;

  RecordResult define(int address, int kind);
  RecordResult lookup(int address);
  RecordResult inspect(const RecordHandle &handle);
  RecordResult set_kind(const RecordHandle &handle, int kind);
  RecordResult release(const RecordHandle &handle);
  // Homogeneous, prevalidated map batches; no multi-family transaction implied.
  // Results are caller-owned, capacity >= count. No work or generation for
  // zero.
  RecordStatus define_batch(const int *addresses,
                            const int *kinds,
                            std::size_t count,
                            RecordResult *results);
  RecordStatus release_batch(const RecordHandle *handles,
                             std::size_t count,
                             RecordResult *results);
  // Backing per transport window. A logical batch can contain many windows.
  static std::size_t transport_rows(std::size_t logical_batch);
  // Exclusive resource operation. Stage a larger native layout with the
  // current claims. Callers can prepare dependent bindings before publishing.
  std::unique_ptr<Growth> prepare_growth(int potential_capacity,int record_capacity,int batch_capacity);
  // On success the Growth object owns the retired layout. Keep it alive
  // until dependent launches have retired their old bindings.
  bool publish_growth(Growth &) noexcept;
  // Copy the committed claims into a fresh layout whose bindings already
  // belong to a detached execution. The source remains installed.
  void copy_live_claims_to(PreparedRecordMap &) const;
  const RecordBindings &bindings() const;
  std::size_t size() const;
  std::uint64_t generation() const;
  std::uint64_t context() const;
  bool ready() const;
  std::size_t prepared_bytes() const;

 private:
  std::unique_ptr<Impl> impl_;
};
}  // namespace engine
