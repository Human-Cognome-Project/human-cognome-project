#pragma once
#include "comparison.h"
#include <memory>

namespace comparison::cost {
// Only synthetic public declarations cross the manager boundary.
// No active selections, motion, device state or input commands.
using PublicRoster=std::map<Id,warm::ToolRef>;
struct RosterCache {
  warm::Bundle recipe;
  std::shared_ptr<void> lease;
  void resolve(const PublicRoster &,bool stale);
};
PublicRoster declarations(const warm::Bundle &);
Input retained_catalogue(std::shared_ptr<void> &lease);
Input restore_roster(const std::string &,RosterCache &);
std::size_t authorized_walks(const PublicRoster &);
bool branch_enabled();
std::vector<warm::StructuralOccurrence> branch_tree(PublicRoster,Count);
void catalogue_probe();
void manage_roster(const std::string &);
}
