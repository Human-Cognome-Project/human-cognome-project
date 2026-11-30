#pragma once

#include "assembly/active_assembly.h"
#include "letter_projection_fixture.h"

#include <array>
#include <map>
#include <stdexcept>

namespace composed_fixture {
inline constexpr std::uint64_t share = 9007199254740993;
inline constexpr auto expanded_entry = UINT64_MAX;
inline constexpr std::uint64_t folded_entry = 7;

inline void check(bool ok, const char *message) {
  if (!ok) throw std::runtime_error(message);
}

inline warm::Bundle folded(warm::Uuid owner, warm::Uuid actor, const warm::Uuid &epoch) {
  using namespace warm;
  Bundle b;
  b.ref = {new_uuid(),new_uuid()};
  b.owner = std::move(owner);
  b.creator = std::move(actor);
  b.recipe_version = 3;
  b.nodes = {{-1,ScaleRole::Root,3.5},{0,ScaleRole::PrimaryStep,18.75},
             {1,ScaleRole::SecondaryCompression,18.75},{2,ScaleRole::PrimaryStep,47.25},
             {3,ScaleRole::NamingEquivalent,47.25}};
  const std::array<const char *,9> addresses{
      "00.00.00.00.Z1","00.00.00.00.Z2","00.00.00.00.Z3",
      "00.00.00.00.Z4","00.00.00.00.Z5","00.00.00.00.Z6",
      "00.00.00.00.Z7","00.00.00.00.Z8","00.00.00.00.Z9"};
  for (std::size_t i=0;i<addresses.size();++i) {
    const auto object = letter_fixture::object(addresses[i]);
    const auto mass = i==0 ? 4*share : i==1 ? 2*share : share;
    b.tools.push_back({{object,new_uuid()},epoch,"composed-projection-fixture",
                       std::nullopt,mass,{},{},b.creator});
    if (i<7) b.geometry.push_back({object,{},{{{},0.125}}});
  }
  for (std::size_t i=0;i<6;++i) {
    const auto &child = b.tools[i+1];
    b.tools[i].parents = {{child.ref,0,std::nullopt,*child.mass}};
    if (i<2) b.tools[i].parents.push_back({child.ref,1,*child.mass,*child.mass});
  }
  b.tools[0].member_of = {b.tools[7].ref};
  b.tools[6].member_of = {b.tools[7].ref,b.tools[8].ref};
  const std::array<int,7> nodes{0,1,2,2,3,4,4};
  for (const auto entry : {folded_entry,expanded_entry}) {
    for (std::size_t depth=0;depth<nodes.size();++depth) {
      OccurrenceId id{entry,OccurrencePath(depth,0)};
      b.structural_occurrences.push_back({std::move(id),b.tools[depth].ref.object,nodes[depth]});
    }
    b.structural_occurrences.push_back({{entry,{1}},b.tools[1].ref.object,2});
    b.structural_occurrences.push_back({{entry,{0,1}},b.tools[2].ref.object,2});
    b.selections.push_back({entry,Exposure::Aggregate,{}});
  }
  return b;
}

inline void expand(warm::Bundle &b) {
  auto &selection = b.selections.at(1);
  selection.exposure = warm::Exposure::Parts;
  for (const auto &row : b.structural_occurrences)
    if (row.id.entry == expanded_entry && row.id.path != warm::OccurrencePath{0,1})
      selection.parts.push_back(row.id);
}

inline void verify(const assembly::ActiveAssembly &before,
                   const assembly::ActiveAssembly &after,
                   const warm::ToolRef &root, const warm::ToolRef &owning_group,
                   const warm::ToolRef &leaf_group) {
  check(before.study()==after.study() && before.generation()!=after.generation() &&
            before.exposure(folded_entry)==warm::Exposure::Aggregate &&
            before.exposure(expanded_entry)==warm::Exposure::Aggregate &&
            after.exposure(folded_entry)==warm::Exposure::Aggregate &&
            after.exposure(expanded_entry)==warm::Exposure::Parts,
        "expanded publication keeps the study and unrelated folded exposure");
  std::map<warm::OccurrenceId,assembly::ProjectedOccurrence> rows;
  for (std::size_t i=0;i<after.projected_occurrence_count();++i) {
    auto row = after.projected_occurrence(i);
    auto id = row.key.source;
    check(row.composition && !row.byte && !row.complete_character && row.key.study==after.study(),
          "composed projection keeps the typed study and source");
    rows.emplace(std::move(id),std::move(row));
  }
  const auto &folded = rows.at({folded_entry,{}});
  const auto &left = rows.at({expanded_entry,{0}});
  const auto &right = rows.at({expanded_entry,{1}});
  const auto &deep = rows.at({expanded_entry,{0,0,0,0,0,0}});
  const auto &internal = rows.at({expanded_entry,{0,0,0,0,0}});
  check(folded.definition==root && folded.active && folded.composition->represented_mass==4*share &&
            !rows.at({folded_entry,{0}}).active && !rows.at({expanded_entry,{0,1}}).active,
        "rolled-up occurrence contributes the whole mass once and keeps hidden paths");
  check(left.active && right.active && left.definition==right.definition &&
            left.key.source.path!=right.key.source.path &&
            left.composition->parent->ordinal==0 && right.composition->parent->ordinal==1 &&
            left.composition->parent->share==2*share && right.composition->parent->share==2*share &&
            left.composition->parent->occurrence.source==warm::OccurrenceId{expanded_entry,{}},
        "repeated components retain both ordered paths and exact incoming shares");
  check(deep.active && internal.active && deep.node==4 && internal.node==4 &&
            deep.composition->parent->occurrence==internal.key &&
            deep.composition->parent->share==share && deep.composition->units==47.25 &&
            deep.composition->level_node==3 && internal.composition->represented_mass==0 &&
            deep.composition->represented_mass==share,
        "six ordinals, inherited units and internal genealogy survive projection");
  const auto rendered = assembly::occurrence_text(deep.key,3);
  check(rendered==std::string(after.study().str())+"/18446744073709551615/0/0/0/0/0/0",
        "composed occurrence text preserves its 64-bit entry and entire ordinal path");
  std::map<int,std::uint64_t> mass;
  for (const auto &[id,row] : rows)
    if (id.entry==expanded_entry && row.active)
      mass[row.composition->level_node]+=row.composition->represented_mass;
  check(mass==std::map<int,std::uint64_t>{{0,4*share},{1,4*share},{3,share}},
        "per-level representation counts each folded share once");
  std::size_t left_edges=0;
  for (std::size_t i=0;i<after.projected_parent_count();++i) {
    const auto parent=after.projected_parent(i);
    if (parent.occurrence==left.key) {
      ++left_edges;
      check(parent.ordinal==1 && parent.count==share,
            "parent field retains the unexposed ordinal's exact share");
    }
  }
  check(left_edges==1,"represented descendant does not repeat the same parent field share");
  std::size_t deep_memberships=0;
  std::map<int,std::uint64_t> group_mass;
  for (std::size_t i=0;i<after.memberships().contribution_count();++i) {
    const auto row=after.memberships().contribution(i);
    check(!(row.occurrence==internal.key),"zero residual genealogy has no duplicate membership");
    if (row.target==owning_group)
      group_mass[rows.at(row.occurrence.source).composition->level_node]+=row.count;
    if (row.occurrence==deep.key) {
      ++deep_memberships;
      check((row.target==owning_group || row.target==leaf_group) && row.count==share,
            "exposed and owning group shares use exact represented mass");
    }
  }
  check(deep_memberships==2,"shared inherited group is counted once at the exposed occurrence");
  check(group_mass==std::map<int,std::uint64_t>{{0,8*share},{1,4*share},{3,share}},
        "owning group receives the represented mass once per occurrence and level");
}
}  // namespace composed_fixture
