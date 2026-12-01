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
  const std::array<const char *,11> addresses{
      "00.00.00.00.Z1","00.00.00.00.Z2","00.00.00.00.Z3",
      "00.00.00.00.Z4","00.00.00.00.Z5","00.00.00.00.Z6",
      "00.00.00.00.Z7","00.00.00.00.Z8","00.00.00.00.Z9",
      "00.00.00.00.ZA","00.00.00.00.ZB"};
  for (std::size_t i=0;i<addresses.size();++i) {
    const auto object = letter_fixture::object(addresses[i]);
    const auto mass = i==0 ? 8*share : i==1 ? 4*share : i<6 ? 2*share : share;
    b.tools.push_back({{object,new_uuid()},epoch,"composed-projection-fixture",
                       std::nullopt,mass,{},{},b.creator});
    if (i<7) b.geometry.push_back({object,{},{{{},0.125}}});
  }
  for (std::size_t i=0;i<6;++i) {
    const auto &child = b.tools[i+1];
    b.tools[i].parents = {{child.ref,0,std::nullopt,*child.mass}};
    if (i<2 || i==5) b.tools[i].parents.push_back({child.ref,1,*child.mass,*child.mass});
  }
  b.tools[0].member_of = {b.tools[7].ref};
  b.tools[5].member_of = {b.tools[9].ref,b.tools[10].ref};
  b.tools[6].member_of = {b.tools[7].ref,b.tools[8].ref,b.tools[10].ref};
  const std::array<int,7> nodes{0,1,2,2,3,4,4};
  for (const auto entry : {folded_entry,expanded_entry}) {
    for (std::size_t depth=0;depth<nodes.size();++depth) {
      OccurrenceId id{entry,OccurrencePath(depth,0)};
      b.structural_occurrences.push_back({std::move(id),b.tools[depth].ref.object,nodes[depth]});
    }
    b.structural_occurrences.push_back({{entry,{1}},b.tools[1].ref.object,2});
    b.structural_occurrences.push_back({{entry,{0,1}},b.tools[2].ref.object,2});
    b.structural_occurrences.push_back({{entry,{0,0,0,0,0,1}},b.tools[6].ref.object,4});
    b.selections.push_back({entry,Exposure::Aggregate,{}});
  }
  return b;
}

inline warm::Bundle separated(warm::Uuid owner, warm::Uuid actor, const warm::Uuid &epoch) {
  using namespace warm;
  Bundle b;
  b.ref={new_uuid(),new_uuid()};
  b.owner=std::move(owner);
  b.creator=std::move(actor);
  b.recipe_version=3;
  b.nodes={{-1,ScaleRole::Root,1.},{0,ScaleRole::PrimaryStep,2.}};
  const std::array<std::uint64_t,7> masses{4,2,2,1,1,4,3};
  for (std::size_t i=0;i<masses.size();++i) {
    const auto object=letter_fixture::object(letter_fixture::floor_address(3000+i));
    b.tools.push_back({{object,new_uuid()},epoch,"composed-branch-fixture",
                       std::nullopt,masses[i],{},{},b.creator});
    if (i<5) b.geometry.push_back({object,{},{{{},0.125}}});
  }
  const auto link=[&](int parent,int first,int second) {
    b.tools[parent].parents={{b.tools[first].ref,0,{},masses[first]},
                            {b.tools[second].ref,1,{},masses[second]}};
  };
  link(0,1,2);
  link(1,3,4);
  b.tools[1].member_of={b.tools[5].ref};
  b.tools[2].member_of={b.tools[5].ref,b.tools[6].ref};
  b.tools[3].member_of={b.tools[6].ref};
  b.focal_fields={{FieldKind::Membership,b.tools[5].ref.object}};
  b.structural_occurrences={{{7,{}},b.tools[0].ref.object,0},
                            {{7,{0}},b.tools[1].ref.object,1},
                            {{7,{1}},b.tools[2].ref.object,1},
                            {{7,{0,0}},b.tools[3].ref.object,1},
                            {{7,{0,1}},b.tools[4].ref.object,1}};
  b.selections={{7,Exposure::Parts,{{7,{}},{7,{0}},{7,{1}}}}};
  return b;
}

inline warm::Bundle single_level_cover(warm::Uuid owner,warm::Uuid actor,const warm::Uuid &epoch) {
  auto b=separated(std::move(owner),std::move(actor),epoch);
  b.nodes.resize(1);
  b.structural_occurrences.resize(3);
  for (auto &row : b.structural_occurrences) row.node=0;
  b.tools[0].member_of={b.tools[5].ref};
  b.focal_fields.clear();
  return b;
}

inline warm::Bundle sparse(warm::Uuid owner,warm::Uuid actor,const warm::Uuid &epoch) {
  using namespace warm;
  Bundle b;
  b.ref={new_uuid(),new_uuid()};
  b.owner=std::move(owner);
  b.creator=std::move(actor);
  b.recipe_version=3;
  b.nodes={{-1,ScaleRole::Root,1.}};
  for (unsigned i=0;i<1024;++i) {
    const auto value=letter_fixture::object(letter_fixture::floor_address(2*i+1));
    const auto group=letter_fixture::object(letter_fixture::floor_address(2*i+2));
    ToolRef group_pin{group,new_uuid()};
    b.tools.push_back({group_pin,epoch,"composed-sparse-fixture",{},1,{},{},b.creator});
    b.tools.push_back({{value,new_uuid()},epoch,"composed-sparse-fixture",{},1,{},{group_pin},b.creator});
    b.geometry.push_back({value,{},{{{},0.125}}});
    b.structural_occurrences.push_back({{i,{}},value,0});
    b.selections.push_back({i,Exposure::Aggregate,{}});
  }
  return b;
}

inline void expand(warm::Bundle &b, const warm::ToolRef &focal, unsigned exposed_children) {
  auto &selection = b.selections.at(1);
  selection.exposure = warm::Exposure::Parts;
  selection.parts.clear();
  for (const auto &row : b.structural_occurrences)
    if (row.id.entry == expanded_entry && row.id.path != warm::OccurrencePath{0,1} &&
        (row.id.path.size()!=6 || row.id.path.back()<exposed_children))
      selection.parts.push_back(row.id);
  b.focal_fields = {{warm::FieldKind::Membership,focal.object}};
}

inline void verify_intermediate(const assembly::ActiveAssembly &view,
    const warm::ToolRef &unique_group, const warm::ToolRef &shared_group,
    unsigned exposed_children) {
  const auto &recipe = view.shared_recipe();
  check(recipe.focal_fields.size()==1 && recipe.focal_fields[0].object==unique_group.object,
        "the intermediate-only membership remains selected for focus");
  std::map<warm::OccurrenceId,std::uint64_t> weights;
  if (exposed_children<2)
    weights.emplace(warm::OccurrenceId{expanded_entry,{0,0,0,0,0}},(2-exposed_children)*share);
  for (unsigned i=0;i<exposed_children;++i)
    weights.emplace(warm::OccurrenceId{expanded_entry,{0,0,0,0,0,i}},share);
  std::map<warm::OccurrenceId,std::uint64_t> unique, shared;
  for (std::size_t i=0;i<view.memberships().contribution_count();++i) {
    const auto row = view.memberships().contribution(i);
    if (row.target==unique_group)
      check(unique.emplace(row.occurrence.source,row.count).second,
            "intermediate-only group contributes once per represented occurrence");
    if (row.target==shared_group)
      check(shared.emplace(row.occurrence.source,row.count).second,
            "explicit child and inherited intermediate group contribute once");
  }
  check(unique==weights && shared==weights,
        "exact intermediate group shares move between the folded whole and its children");
  check(view.exposure(folded_entry)==warm::Exposure::Aggregate,
        "the unrelated occurrence stays folded at each stage");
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
  check(folded.definition==root && folded.active && folded.composition->represented_mass==8*share &&
            !rows.at({folded_entry,{0}}).active && !rows.at({expanded_entry,{0,1}}).active,
        "rolled-up occurrence contributes the whole mass once and keeps hidden paths");
  check(left.active && right.active && left.definition==right.definition &&
            left.key.source.path!=right.key.source.path &&
            left.composition->parent->ordinal==0 && right.composition->parent->ordinal==1 &&
            left.composition->parent->share==4*share && right.composition->parent->share==4*share &&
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
  check(mass==std::map<int,std::uint64_t>{{0,8*share},{1,8*share},{3,2*share}},
        "per-level representation counts each folded share once");
  std::size_t left_edges=0;
  for (std::size_t i=0;i<after.projected_parent_count();++i) {
    const auto parent=after.projected_parent(i);
    if (parent.occurrence==left.key) {
      ++left_edges;
      check(parent.ordinal==1 && parent.count==2*share,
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
    if (row.occurrence==deep.key && (row.target==owning_group || row.target==leaf_group)) {
      ++deep_memberships;
      check(row.count==share,
            "exposed and owning group shares use exact represented mass");
    }
  }
  check(deep_memberships==2,"shared inherited group is counted once at the exposed occurrence");
  check(group_mass==std::map<int,std::uint64_t>{{0,16*share},{1,8*share},{3,2*share}},
        "owning group receives the represented mass once per occurrence and level");
}
}  // namespace composed_fixture
