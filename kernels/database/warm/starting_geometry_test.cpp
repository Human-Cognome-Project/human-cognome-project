#include "warm/starting_geometry.h"

#include <iostream>

namespace {
using namespace warm;
void check(bool valid) {
  if (!valid) throw std::runtime_error("definition seed control failed");
}
ObjectKey object(const char *text) {
  return {{}, codec::decode_token_id(text).value()};
}
Tool tool(const char *text) {
  return {{object(text), new_uuid()}, {}, "", {}, 1, {}, {}, {}};
}

void exercise() {
  auto glyph = tool("00.00.00.01.Ep");
  auto byte = tool("00.00.00.00.4M");
  const auto nibble = tool("00.00.00.00.01");
  byte.parents = {{nibble.ref, 0, {}, 1}, {nibble.ref, 1, {}, 1}};
  glyph.parents = {{byte.ref, 0, {}, 2}};
  const DefinitionSeed d0(byte.ref, -1, {{{-.5,0,0}}, {{.5,0,0}}});
  check(d0.size() == 2 && d0.component_bits() == 2 && d0.payload_bytes() == 3);
  check(d0.offset(0) == ConnectorOffset{-.5,0,0} && d0.offset(1) == ConnectorOffset{.5,0,0});
  DefinitionSeeds seeds;
  seeds.emplace(std::make_pair(byte.ref.object, byte.ref.revision), d0);
  seeds.emplace(std::make_pair(glyph.ref.object, glyph.ref.revision),
                DefinitionSeed(glyph.ref, -3, {{{0,-.125,0}}}));

  Bundle recipe;
  recipe.recipe_version = 3;
  recipe.ref = {new_uuid(), new_uuid()};
  recipe.nodes = {{-1,ScaleRole::Root,4.},{0,ScaleRole::PrimaryStep,2.}};
  recipe.tools = {glyph,byte,nibble};
  // Include a second use and a declaration order unrelated to the connector walk.
  recipe.structural_occurrences = {
      {{7,{0,1}},nibble.ref.object,1}, {{7,{}},glyph.ref.object,0},
      {{8,{0}},byte.ref.object,1}, {{7,{0}},byte.ref.object,1},
      {{7,{0,0}},nibble.ref.object,1}, {{8,{}},glyph.ref.object,0},
      {{8,{0,0}},nibble.ref.object,1}};
  const StartingGeometry starts(recipe,seeds);
  check(starts.compose(4,1) == std::optional<ConnectorOffset>{{-1,-.5,0}});
  check(starts.compose(0,1) == std::optional<ConnectorOffset>{{1,-.5,0}});
  check(starts.compose(6,5) == starts.compose(4,1));
  check(starts.usage().size() == 2 && starts.usage()[1].consumers == 2);
  check(starts.compose(4,3) == std::optional<ConnectorOffset>{{-1,0,0}});

  // The same address under a different pinned definition has no D0 seed.
  recipe.tools[1].ref.revision = new_uuid();
  recipe.tools[0].parents[0].target = recipe.tools[1].ref;
  const StartingGeometry stale(recipe,seeds);
  check(stale.compose(3,1) == std::optional<ConnectorOffset>{{0,-.5,0}});
  check(!stale.connector(4) && !stale.compose(4,1));

  try {
    (void)DefinitionSeed(byte.ref, -1, {{{.25,0,0}}});
    check(false);
  } catch (const warm::Error &) {}
}
}

int main() {
  try {
    exercise();
    std::cout << "PASS: repeated ordinals, scoped scale composition and exact seed pins\n";
  } catch (const std::exception &failure) {
    std::cerr << failure.what() << '\n';
    return 1;
  }
}
