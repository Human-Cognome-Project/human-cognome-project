#include "warm/starting_geometry.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace warm {
DefinitionSeed::DefinitionSeed(ToolRef definition, std::int8_t exponent,
    const std::vector<ConnectorOffset> &offsets)
    : definition_(std::move(definition)), members_(offsets.size()), exponent_(exponent) {
  if (!definition_.object.scope.nil())
    throw Unauthorized("shared seed definition required");
  if (definition_.revision.nil() || offsets.empty())
    throw Error("seed requires an exact definition pin and ordered offsets");
  const auto code = [&](double value) {
    const auto scaled = std::ldexp(value, -int(exponent_));
    // Integers through 53 bits can be decoded into doubles exactly. The
    // selected grid must represent the supplied offsets without rounding.
    if (!std::isfinite(scaled) || std::abs(scaled) > 0x1p53 ||
        std::trunc(scaled) != scaled || std::ldexp(scaled, exponent_) != value)
      throw Error("offset is outside the seed's exact binary grid");
    return static_cast<std::int64_t>(scaled);
  };
  for (const auto &point : offsets) {
    for (const auto value : point) {
      const auto component = code(value);
      while (component < -(INT64_C(1) << (component_bits_ - 1)) ||
             component >= (INT64_C(1) << (component_bits_ - 1)))
        ++component_bits_;
    }
  }
  if (members_ > (SIZE_MAX - 7) / (3 * component_bits_))
    throw Error("seed payload size overflow");
  payload_.resize((members_ * 3 * component_bits_ + 7) / 8);
  std::size_t bit = 0;
  for (const auto &point : offsets)
    for (const auto value : point) {
      const auto word = static_cast<std::uint64_t>(code(value));
      for (unsigned lane = 0; lane < component_bits_; ++lane, ++bit)
        payload_[bit / 8] |= ((word >> lane) & 1) << (bit % 8);
    }
}

std::size_t DefinitionSeed::metadata_bytes() const {
  // Logical bytes for the definition pin, lane width and ordered member count.
  return address_text(definition_.object.address).size() + definition_.revision.str().size() +
      sizeof(component_bits_) + sizeof(members_);
}

ConnectorOffset DefinitionSeed::offset(std::size_t ordinal) const {
  if (ordinal >= members_) throw Error("seed ordinal outside definition");
  ConnectorOffset result{};
  std::size_t bit = ordinal * 3 * component_bits_;
  for (auto &component : result) {
    std::uint64_t word = 0;
    for (unsigned lane = 0; lane < component_bits_; ++lane, ++bit)
      word |= std::uint64_t((payload_[bit / 8] >> (bit % 8)) & 1) << lane;
    const auto range = UINT64_C(1) << component_bits_;
    const auto code = word < range / 2 ? std::int64_t(word) : -std::int64_t(range - word);
    component = std::ldexp(double(code), exponent_);
  }
  return result;
}

StartingGeometry::StartingGeometry(const Bundle &bundle, const DefinitionSeeds &seeds)
    : recipe_(bundle.ref) {
  if (bundle.recipe_version != 3 || seeds.empty()) return;
  struct Match {
    const DefinitionSeed *seed;
    std::size_t usage;
  };
  std::map<ObjectKey, Match> matches;
  for (const auto &tool : bundle.tools) {
    const auto found = seeds.find({tool.ref.object, tool.ref.revision});
    if (found == seeds.end()) continue;
    const auto &seed = found->second;
    if (!(seed.definition() == tool.ref) || seed.size() != tool.parents.size())
      throw Error("seed shape disagrees with pinned definition");
    matches.emplace(tool.ref.object, Match{&seed, usage_.size()});
    usage_.push_back({tool.ref, 0, seed.component_bits(), seed.payload_bytes(), seed.metadata_bytes()});
  }
  if (matches.empty()) return;
  const auto &rows = bundle.structural_occurrences;
  std::map<OccurrenceId, std::size_t> declarations;
  for (std::size_t row = 0; row < rows.size(); ++row)
    declarations.emplace(rows[row].id, row);
  std::set<std::size_t> consumers;
  for (std::size_t row = 0; row < rows.size(); ++row) {
    const auto &id = rows[row].id;
    if (id.path.empty()) continue;
    const auto parent = declarations.at({id.entry, {id.path.begin(), id.path.end() - 1}});
    const auto match = matches.find(rows[parent].definition);
    if (match == matches.end()) continue;
    const auto units = bundle.nodes.at(rows[parent].node).units.value();
    auto offset = match->second.seed->offset(id.path.back());
    for (auto &axis : offset) {
      axis *= units;
      if (!std::isfinite(axis)) throw Error("seed connector exceeds placement range");
    }
    connectors_.push_back({row, parent, offset});
    if (consumers.insert(parent).second) ++usage_[match->second.usage].consumers;
  }
  usage_.erase(std::remove_if(usage_.begin(), usage_.end(),
      [](const auto &value) { return !value.consumers; }), usage_.end());
}

const StartingGeometry::Connector *StartingGeometry::connector(std::size_t row) const {
  const auto at = std::lower_bound(connectors_.begin(), connectors_.end(), row,
      [](const auto &value, auto index) { return value.row < index; });
  return at != connectors_.end() && at->row == row ? &*at : nullptr;
}

std::optional<ConnectorOffset> StartingGeometry::compose(std::size_t row, std::size_t ancestor) const {
  ConnectorOffset total{};
  while (row != ancestor) {
    const auto *link = connector(row);
    if (!link) return std::nullopt;
    for (std::size_t axis = 0; axis < total.size(); ++axis)
      total[axis] += link->offset[axis];
    row = link->parent;
  }
  return total;
}
}  // namespace warm
