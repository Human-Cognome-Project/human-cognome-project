#pragma once

#include <functional>

#include "cold_reader.h"
#include "starting_geometry.h"
#include "toolbox.h"

namespace warm {
// A capability minted by shared publication or trusted public configuration.
class SharedTicket {
 public:
  const BundleRef &ref() const { return ref_; }

 private:
  friend class SharedManager;
  explicit SharedTicket(BundleRef ref) : ref_(std::move(ref)) {}
  BundleRef ref_;
};

// The embedding owner supplies a dedicated shared-only warm store and a
// resolver containing only public sources/credentials. Local active inputs
// have no API here. Rejection messages deliberately contain no supplied codes.
class SharedManager {
 public:
  struct Activity {
    std::size_t source_calls{0}, publications{0}, acquisitions{0},
        pinned_reads{0}, releases{0};
  };
  using Source = std::function<std::optional<ColdRecord>(const ObjectKey &)>;
  SharedManager(Toolbox &shared_store, std::vector<ObjectKey> public_prefixes,
                Source public_source, std::vector<BundleRef> configured_publications = {},
                std::vector<DefinitionSeed> public_seeds = {});
  std::optional<ColdRecord> read(const ObjectKey &object);
  // Match a requested exact reference against the host's public allowlist
  // before any lookup. The host configures the shared store and owning instance.
  SharedTicket configured_ticket(const BundleRef &requested) const;
  SharedTicket publish(Bundle explicitly_public_recipe,
                       std::optional<Uuid> expected_head = {});
  // Publish new v2 structure using only exact root pins advertised by the
  // acquired catalogue. The request supplies structure and geometry; the
  // retained store supplies every definition and its dependency closure.
  SharedTicket publish_selection(const SharedTicket &catalogue,
      const Uuid &catalogue_consumer, Bundle explicitly_public_selection,
      const std::vector<ToolRef> &roots);
  Acquired acquire(const SharedTicket &ticket, const Uuid &consumer);
  Acquired pinned(const SharedTicket &ticket, const Uuid &consumer);
  void release(const SharedTicket &ticket, const Uuid &consumer);
  const Activity &activity() const { return activity_; }

 private:
  void gate(const ObjectKey &object) const;
  void gate(const Bundle &bundle) const;
  Toolbox &store_;
  std::vector<ObjectKey> prefixes_;
  Source source_;
  std::vector<BundleRef> configured_publications_;
  DefinitionSeeds seeds_;
  Activity activity_;
};
}  // namespace warm
