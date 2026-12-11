#include "shared_manager.h"

#include <cstdlib>
#include <iostream>
#include <map>
#include <optional>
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
}  // namespace

int main(int argc, char **argv) {
  try {
    require(argc == 5, "expected MANAGER_ACTOR MANAGER_INSTANCE CATALOGUE_SELECTION CATALOGUE_REVISION");
    const auto *connection = std::getenv("HCP_WARM_TEST_CONNINFO");
    require(connection && *connection, "existing dedicated schema 3 fixture required");
    const warm::Uuid actor(argv[1]), instance(argv[2]), consumer = warm::new_uuid();
    const warm::BundleRef source{warm::Uuid(argv[3]), warm::Uuid(argv[4])};
    warm::Toolbox store(connection, {actor, instance, warm::WriterRole::Manager});
    warm::SharedManager manager(store, {prefix("00"), prefix("02")}, {}, {source});
    const auto original_pin = manager.configured_ticket(source);
    const auto acquired = manager.acquire(original_pin, consumer);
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
      require(published.nodes.size()==2 && published.nodes[0].units==1. && published.nodes[1].units==2.,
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
