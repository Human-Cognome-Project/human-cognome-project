#pragma once

#include <array>
#include <map>

#include "warm/values.h"

namespace warm {
using ConnectorOffset = std::array<double, 3>;

// An immutable ordered record of centroid-relative offsets in the definition's
// units. Pack an exact binary grid chosen for the source geometry.
class DefinitionSeed {
 public:
  DefinitionSeed(ToolRef, std::int8_t binary_exponent, const std::vector<ConnectorOffset> &);
  const ToolRef &definition() const { return definition_; }
  std::size_t size() const { return members_; }
  unsigned component_bits() const { return component_bits_; }
  std::size_t payload_bytes() const { return payload_.size() + sizeof(exponent_); }
  std::size_t metadata_bytes() const;
  ConnectorOffset offset(std::size_t ordinal) const;

 private:
  ToolRef definition_;
  std::size_t members_;
  std::int8_t exponent_;
  std::uint8_t component_bits_{1};
  std::vector<std::uint8_t> payload_;
};

using DefinitionSeeds = std::map<std::pair<ObjectKey, Uuid>, DefinitionSeed>;

// The sparse table is indexed by declared recipe rows, including folded ones.
// Each connector is in common placement units, ready to add along a packed
// path. The cache manager supplies these starts for the exact publication.
class StartingGeometry {
 public:
  struct Connector {
    std::size_t row, parent;
    ConnectorOffset offset;
  };
  struct Usage {
    ToolRef definition;
    std::size_t consumers, component_bits, payload_bytes, metadata_bytes;
  };

  StartingGeometry(const Bundle &, const DefinitionSeeds &);
  const BundleRef &recipe() const { return recipe_; }
  const Connector *connector(std::size_t row) const;
  std::optional<ConnectorOffset> compose(std::size_t row, std::size_t ancestor) const;
  std::size_t connector_count() const { return connectors_.size(); }
  const std::vector<Usage> &usage() const { return usage_; }
  std::size_t connector_bytes() const { return connectors_.capacity() * sizeof(Connector); }

 private:
  BundleRef recipe_;
  std::vector<Connector> connectors_;
  std::vector<Usage> usage_;
};
}  // namespace warm
