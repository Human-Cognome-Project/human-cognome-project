#include "shared_manager.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace {
using namespace warm;

void require(bool condition, const char *message) {
  if (!condition) throw Error(message);
}

ObjectKey prefix(const char *address) {
  return {{}, codec::decode_token_id(address).value()};
}

Bundle study_recipe(const Bundle &catalogue, std::vector<ToolRef> &roots) {
  require(catalogue.recipe_version == 2 && catalogue.nodes.size() == 2 &&
      catalogue.nodes[0].parent == -1 && catalogue.nodes[0].role == ScaleRole::Root &&
      catalogue.nodes[1].parent == 0 && catalogue.nodes[1].role == ScaleRole::PrimaryStep &&
      catalogue.contacts.empty() && catalogue.focal_fields.empty(),
      "expected the retained two-node catalogue without contact or focus");

  std::map<ObjectKey, const Tool *> definitions;
  for (const auto &tool : catalogue.tools) definitions.emplace(tool.ref.object, &tool);
  std::map<OccurrenceId, const StructuralOccurrence *> legacy;
  for (const auto &row : catalogue.structural_occurrences) legacy.emplace(row.id, &row);

  Bundle recipe;
  recipe.ref = {new_uuid(), new_uuid()};
  recipe.recipe_version = 3;
  recipe.geometry = catalogue.geometry;
  // A multibyte character shares the letter's owning level in this study.
  recipe.nodes = {{-1, ScaleRole::Root}, {0, ScaleRole::PrimaryStep}};
  for (const auto &selection : catalogue.selections) {
    const auto entry = selection.entry;
    const auto &root = *legacy.at({entry, {}});
    const auto &letter = *definitions.at(root.definition);
    require(root.node == 1, "unexpected owning binding");
    roots.push_back(letter.ref);
    recipe.selections.push_back({entry, Exposure::Aggregate, {}});
    recipe.structural_occurrences.push_back(root);
    std::map<OccurrenceId, StructuralOccurrence> branches;
    for (const auto &part : selection.parts) {
      const auto &record = *legacy.at(part);
      require(part.path.size() == 2 && record.node == 0, "unexpected retained part binding");
      const auto character_ordinal = part.path[0];
      const auto byte_ordinal = part.path[1];
      const auto &character = *definitions.at(letter.parents.at(character_ordinal).target.object);
      OccurrenceId character_path{entry, {character_ordinal}};
      if (record.definition == character.ref.object && byte_ordinal == 0) {
        require(branches.emplace(character_path, StructuralOccurrence{character_path, record.definition, record.node}).second,
            "duplicate direct part");
      } else {
        require(character.parents.at(byte_ordinal).target.object == record.definition, "legacy part differs from defining edge");
        branches.try_emplace(character_path, StructuralOccurrence{character_path, character.ref.object, root.node});
        require(branches.emplace(part, record).second, "duplicate retained part");
      }
    }
    for (auto &branch : branches) recipe.structural_occurrences.push_back(std::move(branch.second));
  }
  return recipe;
}

Bundle organized_recipe(const Bundle &catalogue, Toolbox &store,
                        const ObjectKey &construct,const std::set<ObjectKey> &families) {
  require(catalogue.recipe_version==3 && !families.empty(),"folded v3 family composition required");
  std::map<ObjectKey,const Tool *> definitions;
  for (const auto &tool : catalogue.tools)
    definitions.emplace(tool.ref.object,&tool);
  require(!definitions.count(construct),"construct needs a distinct Warm definition");

  auto recipe=catalogue;
  recipe.ref={new_uuid(),new_uuid()};
  recipe.tools.clear();
  recipe.focal_fields.clear();
  recipe.nodes={{-1,ScaleRole::Root}};
  // Nibble, byte, multibyte scalar, letter, language, branch, family, construct.
  for (int node=1; node<8; ++node)
    recipe.nodes.push_back({node-1,ScaleRole::PrimaryStep});
  constexpr int ascii=8;
  recipe.nodes.push_back({1,ScaleRole::NamingEquivalent});

  struct Group {
    std::uint64_t entry{}, mass{};
    std::optional<ObjectKey> parent;
  };
  std::array<std::map<ObjectKey,Group>,3> groups;
  std::uint64_t next_entry=0, total=0;
  for (const auto &selection : recipe.selections) {
    require(selection.exposure==Exposure::Aggregate && selection.parts.empty(),
            "organized start requires the folded source selections");
    next_entry=std::max(next_entry,selection.entry);
  }
  const auto allocate_entry=[&] {
    require(next_entry<UINT64_MAX,"organized entry overflow");
    return ++next_entry;
  };
  std::set<ObjectKey> seen_families;
  std::vector<StructuralOccurrence> nibbles;
  for (auto &occurrence : recipe.structural_occurrences) {
    const auto &tool=*definitions.at(occurrence.definition);
    if (!occurrence.id.path.empty()) {
      occurrence.node=occurrence.id.path.size()==1 ? (occurrence.node==0 ? ascii : 2) : 1;
      if (occurrence.node==1 || occurrence.node==ascii) {
        require(tool.mass==2 && tool.parents.size()==2,"byte construction requires two nibbles");
        for (const auto &edge : tool.parents) {
          require(edge.contribution==1,"nibble contribution differs");
          auto id=occurrence.id;
          id.path.push_back(edge.ordinal);
          nibbles.push_back({std::move(id),edge.target.object,0});
        }
      }
      continue;
    }
    require(tool.mass && *tool.mass,"letter requires exact mass");
    std::vector<std::array<ObjectKey,3>> paths;
    for (const auto &language : tool.member_of)
      for (const auto &branch : definitions.at(language.object)->member_of)
        for (const auto &family : definitions.at(branch.object)->member_of)
          if (families.count(family.object))
            paths.push_back({language.object,branch.object,family.object});
    require(paths.size()==1,"letter requires one selected language, branch and family");
    const auto &path=paths.front();
    seen_families.insert(path.back());
    require(*tool.mass<=std::uint64_t(INT64_MAX)-total,"organized mass overflow");
    total+=*tool.mass;
    for (std::size_t i=0; i<path.size(); ++i) {
      const auto parent=i+1<path.size() ? std::optional(path[i+1]) : std::nullopt;
      auto &group=groups[i][path[i]];
      if (!group.entry) {
        group.entry=allocate_entry();
        group.parent=parent;
      }
      require(group.parent==parent && !definitions.at(path[i])->mass,"inconsistent organizing definition");
      group.mass+=*tool.mass;
    }
    occurrence.node=3;
    occurrence.frame=StructuralOccurrence::OrganizingFrame{groups[0].at(path[0]).entry,*tool.mass};
  }
  require(seen_families==families,"published family selection is incomplete");
  for (auto &row : nibbles) recipe.structural_occurrences.push_back(std::move(row));

  const auto construct_entry=allocate_entry();
  const auto append=[&](auto entry,const ObjectKey &definition,int node,auto parent,auto mass) {
    recipe.structural_occurrences.push_back({{entry,{}},definition,node,
        StructuralOccurrence::OrganizingFrame{parent,mass}});
    recipe.selections.push_back({entry,Exposure::Aggregate,{}});
  };
  for (std::size_t i=0; i<groups.size(); ++i)
    for (const auto &[definition,group] : groups[i]) {
      const auto parent=group.parent ? groups.at(i+1).at(*group.parent).entry : construct_entry;
      append(group.entry,definition,int(i)+4,parent,group.mass);
    }
  append(construct_entry,construct,7,std::nullopt,total);
  recipe.tools.push_back({{construct,new_uuid()},store.resolve(construct).epoch,
      "composed-study-construct-v1",RecipeText("Language"),std::nullopt,{},{},catalogue.creator});
  return recipe;
}
}  // namespace

int main(int argc, char **argv) {
  try {
    const bool organized=argc>=8 && std::string_view(argv[5])=="--organize";
    require(argc == 5 || organized,
        "expected ACTOR INSTANCE SELECTION REVISION [--organize CONSTRUCT FAMILY ...]");
    const auto *connection = std::getenv("HCP_WARM_TEST_CONNINFO");
    require(connection && *connection, "existing dedicated schema 3 fixture required");
    const warm::Uuid actor(argv[1]), instance(argv[2]), consumer = warm::new_uuid();
    const warm::BundleRef source{warm::Uuid(argv[3]), warm::Uuid(argv[4])};
    warm::Toolbox store(connection, {actor, instance, warm::WriterRole::Manager});
    warm::SharedManager manager(store, {prefix("00"), prefix("02")}, {}, {source});
    const auto original_pin = manager.configured_ticket(source);
    const auto acquired = manager.acquire(original_pin, consumer);
    if (organized) {
      BundleRef publication;
      try {
        const auto construct=prefix(argv[6]);
        std::set<ObjectKey> families;
        for (int i=7; i<argc; ++i)
          require(families.insert(prefix(argv[i])).second,"duplicate family");
        auto target=organized_recipe(acquired.bundle,store,construct,families);
        std::map<OccurrenceId,StructuralOccurrence> expected;
        for (const auto &row : target.structural_occurrences) expected.emplace(row.id,row);
        std::vector<ToolRef> definitions;
        for (const auto &tool : acquired.bundle.tools) definitions.push_back(tool.ref);
        publication=store.publish(store.prepare(std::move(target),definitions),{});
        const auto reread=store.acquire(publication.selection,consumer,publication.revision);
        try {
          const std::array<double,9> units{1,4,16,64,256,1024,4096,16384,4};
          require(reread.bundle.nodes.size()==units.size() &&
              reread.bundle.structural_occurrences.size()==expected.size(),
              "published organized recipe size differs");
          for (std::size_t i=0; i<units.size(); ++i)
            require(reread.bundle.nodes[i].units==units[i],"published organized units differ");
          for (const auto &row : reread.bundle.structural_occurrences) {
            const auto &prior=expected.at(row.id);
            require(row.definition==prior.definition && row.node==prior.node && row.frame==prior.frame,
                    "published organizing occurrence differs");
          }
          require(reread.bundle.tools.size()==definitions.size()+1,"published definition inventory differs");
          for (const auto &tool : reread.bundle.tools)
            if (!(tool.ref.object==construct))
              require(std::find(definitions.begin(),definitions.end(),tool.ref)!=definitions.end(),
                      "folded source definition pin changed");
        } catch (...) {
          store.release(publication,consumer);
          throw;
        }
        store.release(publication,consumer);
      } catch (...) {
        manager.release(original_pin,consumer);
        throw;
      }
      manager.release(original_pin,consumer);
      std::cout << "{\"instance\":\"" << instance.str() << "\",\"composed_recipe\":{\"selection\":\""
                << publication.selection.str() << "\",\"revision\":\"" << publication.revision.str()
                << "\"},\"seed_recipe\":{\"selection\":\"" << source.selection.str()
                << "\",\"revision\":\"" << source.revision.str() << "\"}}\n";
      return 0;
    }
    std::optional<warm::SharedTicket> composed;
    std::vector<warm::ToolRef> roots;
    std::size_t paths = 0;
    try {
      auto target = study_recipe(acquired.bundle, roots);
      paths = target.structural_occurrences.size();
      composed = manager.publish_selection(original_pin, consumer, std::move(target), roots);
    } catch (...) {
      manager.release(original_pin, consumer);
      throw;
    }
    manager.release(original_pin, consumer);

    const auto reread = manager.acquire(*composed, consumer);
    try {
      const auto &published = reread.bundle;
      require(published.recipe_version == 3 && published.structural_occurrences.size() == paths &&
          published.selections.size() == roots.size() && published.tools.size() == acquired.bundle.tools.size(),
          "published definition or occurrence count differs");
      require(published.nodes.size()==2 && published.nodes[0].units==1. && published.nodes[1].units==4.,
          "published catalogue did not bind the default composed scale");
      std::map<warm::ObjectKey, const warm::Tool *> old;
      for (const auto &tool : acquired.bundle.tools) old.emplace(tool.ref.object, &tool);
      for (const auto &tool : published.tools) {
        const auto &prior = *old.at(tool.ref.object);
        require(tool.ref == prior.ref && tool.epoch == prior.epoch &&
            warm::tool_body(tool) == warm::tool_body(prior), "tool pin or body changed");
      }
    } catch (...) {
      manager.release(*composed, consumer);
      throw;
    }
    manager.release(*composed, consumer);
    require(manager.activity().source_calls == 0, "unexpected cold read");
    std::cerr << "verified " << roots.size() << " folded roots, " << paths
              << " declared paths and " << acquired.bundle.tools.size() << " exact definitions\n";
    std::cout << "{\"instance\":\"" << instance.str() << "\",\"composed_recipe\":{\"selection\":\""
              << composed->ref().selection.str() << "\",\"revision\":\""
              << composed->ref().revision.str() << "\"}}\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
