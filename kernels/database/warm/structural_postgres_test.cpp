#include <algorithm>
#include <array>
#include <atomic>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <thread>

#include "cold_reader.h"
#include "pg.h"
#include "shared_manager.h"
#include "toolbox.h"

namespace {
using namespace warm;
int checks = 0;
void check(bool ok, const char *label) {
  if (!ok)
    throw Error(label);
  ++checks;
  std::cout << "PASS: " << label << '\n';
}
template <class E = Error, class F> void rejects(F run, const char *label) {
  try {
    run();
  } catch (const E &) {
    check(true, label);
    return;
  }
  throw Error(label);
}
std::string env(const char *name) {
  const auto *v = std::getenv(name);
  if (!v || !*v)
    throw Error("missing explicit fixture connection");
  return v;
}
ObjectKey object(const std::string &text) {
  return {{}, *codec::decode_token_id(text)};
}
std::map<ObjectKey, Tool> retained_definitions(const Uuid &author, const Uuid &epoch,
    const std::vector<ObjectKey> &roots) {
  ColdReader core(env("HCP_CORE_TEST_CONNINFO")),
      ling(env("HCP_LING_TEST_CONNINFO"));
  check(core.read_only() && ling.read_only(),
        "both retained sources enforced read-only");
  std::map<ObjectKey, Tool> tools;
  std::function<ToolRef(ObjectKey)> follow = [&](ObjectKey id) -> ToolRef {
    if (tools.count(id))
      return tools.at(id).ref;
    const auto row = address_text(id.address).substr(0, 2) == "00"
                         ? core.read(id.address)
                         : ling.read(id.address);
    if (!row)
      throw Error("required retained endpoint absent");
    Tool t{{id, new_uuid()},
           epoch,
           "structural-compatibility-fixture",
           std::optional<RecipeText>(row->notation),
           row->mass,
           {},
           {},
           author};
    tools.emplace(id, t);
    for (const auto &p : row->parents) {
      const auto ref = follow({{}, p.address});
      t.parents.push_back(
          {ref, p.ordinal, p.stored_mass, *tools.at(ref.object).mass});
    }
    for (const auto &g : row->member_of)
      t.member_of.push_back(follow({{}, g}));
    tools.at(id) = t;
    return t.ref;
  };
  for (const auto &root : roots) follow(root);
  return tools;
}
Bundle seed(const std::string &conn) {
  Bundle b;
  b.owner = new_uuid();
  b.creator = new_uuid();
  b.ref = {new_uuid(), new_uuid()};
  const auto epoch = new_uuid();
  Administrator admin(conn);
  admin.configure(
      {{object("00"),
        BindingKind::Shared,
        epoch,
        new_uuid(),
        "retained-core",
        "f8019624a617a84410c0fd927b4947ed87955b48280016af8fb40b35eb8ac121",
        {b.creator}},
       {object("02"),
        BindingKind::Shared,
        epoch,
        new_uuid(),
        "retained-linguistics",
        "9784ed93d361de61bfb169d13a6e2fd9d2a58eb4dd1ac889b9dc6e0d09e32296",
        {b.creator}}});
  const auto english = object("02.00.00.00.03");
  const auto tools = retained_definitions(b.creator, epoch, {english});
  const auto letter = tools.at(english).ref;
  const auto byte = tools.at(letter.object).parents.at(0).target;
  for (const auto &[unused, t] : tools)
    b.tools.push_back(t);
  b.geometry = {{letter.object, {}, {{{}, 0.5}}},
                {byte.object, {}, {{{}, 0.125}}}};
  b.nodes = {{-1, ScaleRole::Root}, {0, ScaleRole::PrimaryStep}};
  const auto last = std::numeric_limits<std::uint64_t>::max();
  const auto tiny = std::numeric_limits<double>::denorm_min();
  b.occurrences = {{{0, {}}, letter.object, 1, {-2, tiny, 0}, {tiny, 0, 0}},
                   {{0, {0, 0}}, byte.object, 0, {-3, 2, 0}, {0.5, 0, 0}},
                   {{last, {}}, letter.object, 1, {2, 3, 0}, {-0.25, 0, 0}},
                   {{last, {0, 0}}, byte.object, 0, {3, 4, 0}, {-0.5, 0, 0}}};
  b.selections = {{0, Exposure::Aggregate, {{0, {0, 0}}}},
                  {last, Exposure::Parts, {{last, {0, 0}}}}};
  b.contacts = {{{0, {}}, {last, {0, 0}}}};
  return b;
}
void select_from_catalogue(const std::string &conn, detail::Pg &sql, Toolbox &store,
                           const Bundle &legacy) {
  const auto english = object("02.00.00.00.03"), accented = object("02.00.00.00.1W");
  const auto tools = retained_definitions(legacy.creator,legacy.tools.front().epoch,{english,accented});
  check(tools.at(english).notation == "A" && tools.at(english).mass == 2 &&
        tools.at(accented).notation == u8"í" && tools.at(accented).mass == 4,
        "retained catalogue has differently composed A and í definitions");
  Bundle catalogue;
  catalogue.ref = {new_uuid(),new_uuid()};
  catalogue.owner = legacy.owner;
  catalogue.creator = legacy.creator;
  catalogue.recipe_version = 2;
  catalogue.nodes = {{-1,ScaleRole::Root}};
  catalogue.focal_fields = {{FieldKind::SiblingDefinition,english}};
  for (const auto &[key,tool] : tools) {
    catalogue.tools.push_back(tool);
    if (tool.mass && *tool.mass >= 2) catalogue.geometry.push_back({key,{},{{{},0.125}}});
  }
  const auto declare_letter = [&](std::uint64_t entry, const ObjectKey &key) {
    Selection selection{entry,Exposure::Aggregate,{}};
    catalogue.structural_occurrences.push_back({{entry,{}},key,0});
    const auto part = [&](std::uint32_t character, std::uint32_t byte, const ObjectKey &definition) {
      OccurrenceId id{entry,{character,byte}};
      selection.parts.push_back(id);
      catalogue.structural_occurrences.push_back({std::move(id),definition,0});
    };
    for (const auto &parent : tools.at(key).parents) {
      const auto &character = tools.at(parent.target.object);
      if (character.mass == 2) part(parent.ordinal,0,character.ref.object);
      else for (const auto &byte : character.parents) part(parent.ordinal,byte.ordinal,byte.target.object);
    }
    catalogue.selections.push_back(std::move(selection));
  };
  declare_letter(2,english);
  declare_letter(10,accented);
  const auto no_cold_reads = [](const ObjectKey &) -> std::optional<ColdRecord> {
    throw Error("catalogue selection consulted a cold source");
  };
  SharedManager manager(store,{object("00"),object("02")},no_cold_reads);
  const auto catalogue_ticket = manager.publish(std::move(catalogue));
  const auto catalogue_consumer = new_uuid();
  const auto retained = manager.acquire(catalogue_ticket,catalogue_consumer).bundle;
  const auto pin = [&](const ObjectKey &key) {
    const auto found = std::find_if(retained.tools.begin(),retained.tools.end(),
                                  [&](const auto &tool) { return tool.ref.object == key; });
    if (found == retained.tools.end()) throw Error("advertised catalogue root missing");
    return found->ref;
  };
  const auto english_pin = pin(english), accented_pin = pin(accented);
  const auto state = [&] {
    auto row = sql.query("SELECT (SELECT count(*) FROM warm_toolbox.tool_revision),"
                        "(SELECT count(*) FROM warm_toolbox.bundle_revision),"
                        "(SELECT count(*) FROM warm_toolbox.bundle_lease)");
    return std::array<std::string,3>{detail::cell(row,0,0),detail::cell(row,0,1),detail::cell(row,0,2)};
  };
  const auto pinned_state = state();
  auto selected = retained;
  selected.ref = {new_uuid(),new_uuid()};
  selected.tools.clear();
  selected.focal_fields.clear();
  selected.nodes.push_back({0,ScaleRole::PrimaryStep});
  selected.selections.at(1).exposure = Exposure::Parts;
  for (auto &occurrence : selected.structural_occurrences)
    occurrence.node = occurrence.id.path.empty() ? 1 : 0;
  const std::vector<ToolRef> roots{accented_pin,english_pin};
  const auto readers = manager.activity().pinned_reads;
  auto wrong = roots;
  wrong.front().object.scope = new_uuid();
  rejects<Unauthorized>([&] { manager.publish_selection(catalogue_ticket,catalogue_consumer,selected,wrong); },
                        "foreign scope refused before a catalogue read");
  check(manager.activity().pinned_reads == readers, "foreign selection did not read the catalogue");
  wrong = roots;
  wrong.front().revision = new_uuid();
  rejects<Unauthorized>([&] { manager.publish_selection(catalogue_ticket,catalogue_consumer,selected,wrong); },
                        "unadvertised revision refused");
  rejects<Unauthorized>([&] { manager.publish_selection(catalogue_ticket,new_uuid(),selected,roots); },
                        "selection requires the acquired catalogue's owned lease");
  auto unadvertised = selected;
  const auto byte = tools.at(english).parents.front().target.object;
  unadvertised.structural_occurrences.front().definition = byte;
  rejects<Unauthorized>([&] {
    manager.publish_selection(catalogue_ticket,catalogue_consumer,unadvertised,{accented_pin,pin(byte)});
  }, "an acquired dependency is not an advertised root");
  check(state() == pinned_state, "refused selections changed no revisions or leases");

  const auto selection_ticket = manager.publish_selection(catalogue_ticket,catalogue_consumer,selected,roots);
  const auto selection_consumer = new_uuid();
  const auto opened = manager.acquire(selection_ticket,selection_consumer).bundle;
  bool exact = opened.tools.size() == retained.tools.size();
  for (const auto &tool : opened.tools) {
    const auto old = std::find_if(retained.tools.begin(),retained.tools.end(),
                                  [&](const auto &item) { return item.ref == tool.ref; });
    exact &= old != retained.tools.end() && old->author == tool.author && tool_body(*old) == tool_body(tool);
  }
  check(exact, "mixed selection reused exact retained definitions and their authors");
  check(opened.focal_fields.empty() && retained.focal_fields.size() == 1,
        "retained mixed selection round-trips without a focus while the catalogue keeps its focus");
  check(opened.selections.at(0).exposure == Exposure::Aggregate &&
        opened.selections.at(1).exposure == Exposure::Parts &&
        opened.selections.at(0).parts == RecipeTable<OccurrenceId>{{2,{0,0}}} &&
        opened.selections.at(1).parts == RecipeTable<OccurrenceId>{{10,{0,0}},{10,{0,1}}},
        "opened mixed selection retains A aggregate and ordered í byte paths");
  manager.release(selection_ticket,selection_consumer);

  auto single = structural_from_v1(legacy,{new_uuid(),new_uuid()},
                                   {retained.focal_fields.front()});
  single.tools.clear();
  Toolbox next_store(conn,{legacy.creator,legacy.owner,WriterRole::Manager});
  SharedManager next_manager(next_store,{object("00"),object("02")},no_cold_reads);
  const auto second_ticket =
      next_manager.publish_selection(catalogue_ticket,catalogue_consumer,single,{english_pin});
  const auto second_consumer = new_uuid();
  const auto second = next_manager.acquire(second_ticket,second_consumer).bundle;
  check(std::none_of(second.tools.begin(),second.tools.end(),
                     [&](const auto &tool) { return tool.ref.object == accented; }),
        "a fresh owner connection reused the catalogue for only the chosen root");
  next_manager.release(second_ticket,second_consumer);
  const auto after = state();
  check(after[0] == pinned_state[0] && std::stoull(after[1]) == std::stoull(pinned_state[1])+2 &&
        after[2] == pinned_state[2] && manager.activity().source_calls == 0 &&
        next_manager.activity().source_calls == 0,
        "both selections reused warm definitions and returned to the catalogue lease");
  manager.release(catalogue_ticket,catalogue_consumer);
  check(std::stoull(state()[2])+1 == std::stoull(pinned_state[2]),
        "catalogue and both derived selections released their leases");
}
void composed_recipe(Toolbox &store, const Bundle &legacy, bool before_migration) {
  Bundle b;
  b.recipe_version = 3;
  b.ref = {new_uuid(),new_uuid()};
  b.owner = legacy.owner;
  b.creator = legacy.creator;
  const auto epoch = legacy.tools.front().epoch;
  const auto tool = [&](const char *address, std::uint64_t mass) {
    return Tool{{object(address),new_uuid()},epoch,"composed-fixture",
                std::nullopt,mass,{},{},b.creator};
  };
  constexpr std::uint64_t share = 9007199254740993;
  auto group = tool("00.00.00.00.Z5",1);
  auto leaf = tool("00.00.00.00.Z4",share);
  auto twig = tool("00.00.00.00.Z3",share);
  auto branch = tool("00.00.00.00.Z2",2*share);
  auto root = tool("00.00.00.00.Z1",4*share);
  leaf.member_of = {group.ref};
  twig.parents = {{leaf.ref,0,std::nullopt,share}};
  branch.parents = {{twig.ref,0,share,share},{twig.ref,1,std::nullopt,share}};
  root.parents = {{branch.ref,0,2*share,2*share},{branch.ref,1,2*share,2*share}};
  b.tools = {leaf,twig,branch,root,group};
  for (const auto &t : {leaf,twig,branch,root})
    b.geometry.push_back({t.ref.object,{},{{{},0.125}}});

  b.nodes = {{-1,ScaleRole::Root,3.5},
             {0,ScaleRole::PrimaryStep,18.75},
             {1,ScaleRole::SecondaryCompression,18.75},
             {2,ScaleRole::PrimaryStep,47.25}};
  const auto entry = std::numeric_limits<std::uint64_t>::max();
  const OccurrenceId owner{entry,{}}, left{entry,{0}}, right{entry,{1}},
      first{entry,{0,0}}, second{entry,{0,1}}, deep{entry,{0,1,0}},
      other{7,{}}, hidden{7,{1}};
  b.structural_occurrences = {{other,root.ref.object,3},{hidden,branch.ref.object,1},
      {owner,root.ref.object,3},{left,branch.ref.object,1},{right,branch.ref.object,2},
      {first,twig.ref.object,2},{second,twig.ref.object,2},{deep,leaf.ref.object,0}};
  // The exposed root, two repeated branches and their deeper genealogy are
  // independent of the declared space node. The other entry stays rolled up.
  b.selections = {{7,Exposure::Aggregate,{}},
                  {entry,Exposure::Parts,{owner,right,left,first,second,deep}}};
  b.contacts = {{other,deep},{right,left}};
  b.focal_fields = {{FieldKind::Membership,group.ref.object},
                    {FieldKind::ParentValue,twig.ref.object}};
  validate(b);
  if (before_migration) {
    rejects([&] { store.prepare(b); }, "valid v3 recipe requires explicit migration");
    return;
  }

  auto invalid = b;
  invalid.structural_occurrences.back().definition = twig.ref.object;
  rejects([&] { validate(invalid); }, "same-mass tool cannot replace a pinned path edge");
  invalid = b;
  invalid.structural_occurrences[4].id.path = {2};
  invalid.selections[1].parts[1] = {entry,{2}};
  rejects([&] { validate(invalid); }, "construction rejects a nonexistent ordinal");
  invalid = b;
  invalid.structural_occurrences[6].id.path = {1,1};
  invalid.selections[1].parts[4] = {entry,{1,1}};
  rejects([&] { validate(invalid); }, "construction rejects missing ancestry");
  invalid = b;
  invalid.selections[1].parts.push_back(hidden);
  rejects([&] { validate(invalid); }, "selection rejects a different entry's path");
  invalid = b;
  invalid.selections[1].parts.push_back(deep);
  rejects([&] { validate(invalid); }, "selection rejects a repeated active occurrence");
  invalid = b;
  invalid.nodes[2].units = 19;
  rejects([&] { validate(invalid); }, "compression attachment must retain parent units");
  invalid = b;
  invalid.nodes[3].units = std::numeric_limits<double>::infinity();
  rejects([&] { validate(invalid); }, "defined space requires finite units");

  SharedManager manager(store,{object("00")},[](const ObjectKey &) -> std::optional<ColdRecord> {
    throw Error("composed recipe unexpectedly consulted cold storage");
  });
  const auto ticket = manager.publish(b);
  const auto consumer = new_uuid();
  const auto acquired = manager.acquire(ticket,consumer).bundle;
  check(acquired.recipe_version == 3 && acquired.occurrences.empty() &&
            acquired.selections[0].parts.empty() &&
            acquired.selections[1].parts == b.selections[1].parts &&
            acquired.structural_occurrences.size() == b.structural_occurrences.size(),
        "v3 round-trips mixed ordered exposure and 64-bit occurrence paths");
  for (std::size_t i = 0; i < b.nodes.size(); ++i)
    check(acquired.nodes.at(i).units == b.nodes[i].units &&
              acquired.nodes[i].role == b.nodes[i].role &&
              acquired.nodes[i].parent == b.nodes[i].parent,
          "explicit defined-space role, parent and units survive acquisition");
  for (const auto &expected : b.structural_occurrences) {
    const auto found = std::find_if(acquired.structural_occurrences.begin(),
        acquired.structural_occurrences.end(),[&](const auto &o) { return o.id == expected.id; });
    check(found != acquired.structural_occurrences.end() &&
              found->definition == expected.definition && found->node == expected.node,
          "declared path retains its exact definition and node");
  }
  for (const auto &expected : b.tools) {
    const auto found = std::find_if(acquired.tools.begin(),acquired.tools.end(),
        [&](const auto &t) { return t.ref == expected.ref; });
    check(found != acquired.tools.end() && !found->notation &&
              tool_body(*found) == tool_body(expected),
          "non-text tool retains ordered edges and exact integer shares");
  }
  check(acquired.contacts[0].a == other && acquired.contacts[0].b == deep &&
            acquired.focal_fields[0].object == group.ref.object &&
            acquired.focal_fields[1].object == twig.ref.object,
        "contact paths and ordered focus survive acquisition");

  auto selected = acquired;
  selected.ref = {new_uuid(),new_uuid()};
  selected.tools.clear();
  selected.selections[1] = {entry,Exposure::Aggregate,{}};
  selected.contacts.clear();
  selected.focal_fields.clear();
  selected.nodes = {{-1,ScaleRole::Root}, {0,ScaleRole::PrimaryStep},
                    {1,ScaleRole::SecondaryCompression}, {2,ScaleRole::PrimaryStep},
                    {3,ScaleRole::NamingEquivalent}, {0,ScaleRole::PrimaryStep,64.}};
  for (auto &occurrence : selected.structural_occurrences)
    if (occurrence.id == owner) occurrence.node = 4;
    else if (occurrence.id == other) occurrence.node = 5;
  const auto rolled = manager.publish_selection(ticket,consumer,selected,{root.ref});
  const auto selection_consumer = new_uuid();
  const auto reopened = manager.acquire(rolled,selection_consumer).bundle;
  check(reopened.structural_occurrences.size() == b.structural_occurrences.size() &&
            reopened.selections[0].entry == other.entry &&
            reopened.selections[0].exposure == Exposure::Aggregate &&
            reopened.selections[1].exposure == Exposure::Aggregate &&
            manager.pinned(ticket,consumer).bundle.selections[1].parts == b.selections[1].parts,
        "exact warm pins retain inactive expansion through a new rolled-up selection");
  const std::array<double,6> expected_units{1.,4.,4.,16.,16.,64.};
  check(reopened.nodes.size() == expected_units.size(), "new scale layout survives publication");
  for (std::size_t node=0; node<expected_units.size(); ++node)
    check(reopened.nodes[node].units == expected_units[node],
          "default primary steps, inherited attachments and explicit units survive acquisition");
  manager.release(rolled,selection_consumer);
  manager.release(ticket,consumer);
}
} // namespace

int main(int argc, char **argv) {
  try {
    const auto conn = env("HCP_WARM_TEST_CONNINFO");
    detail::Pg sql(conn);
    if (argc == 2 && std::string(argv[1]) == "seed") {
      auto b = seed(conn);
      Toolbox store(conn, {b.creator, b.owner, WriterRole::Manager});
      check(store.schema_version() == 1,
            "original schema discovered without migration");
      store.publish(store.prepare(b), {});
      store.acquire(b.ref.selection, new_uuid());
      auto v2 = structural_from_v1(
          b, {new_uuid(), new_uuid()},
          {{FieldKind::SiblingDefinition, b.occurrences[0].definition}});
      rejects([&] { store.prepare(v2); },
              "v2 refused on original schema without publication");
      std::cout << checks << " pre-migration checks passed\n";
      return 0;
    }
    auto row = sql.query("SELECT selection,revision,owner,creator FROM "
                         "warm_toolbox.bundle_revision "
                         "WHERE recipe_version=1 ORDER BY selection LIMIT 1");
    check(PQntuples(row.get()) == 1, "retained original fixture present");
    const BundleRef ref{Uuid(detail::cell(row, 0, 0)),
                        Uuid(detail::cell(row, 0, 1))};
    const Context context{Uuid(detail::cell(row, 0, 3)),
                          Uuid(detail::cell(row, 0, 2)), WriterRole::Manager};
    Toolbox store(conn, context);
    const std::string mode = argc == 2 ? argv[1] : "";
    check(store.schema_version() == (mode == "composed" ? 3 : 2),
          "expected structural schema discovered");
    auto lease = sql.query("SELECT consumer FROM warm_toolbox.bundle_lease "
                           "WHERE selection=$1 AND bundle_revision=$2",
                           detail::params(ref));
    const Uuid old_consumer(detail::cell(lease, 0, 0));
    const auto legacy = store.read_pinned(ref, old_consumer).bundle;
    check(legacy.recipe_version == 1 && legacy.occurrences.size() == 4 &&
              legacy.occurrences[0].position.x == -2 &&
              legacy.occurrences[0].position.y ==
                  std::numeric_limits<double>::denorm_min() &&
              legacy.occurrences[0].velocity.x ==
                  std::numeric_limits<double>::denorm_min(),
          "v1 pin and smallest finite starts survive migration exactly");
    if (mode == "composed" || mode == "reject-composed") {
      composed_recipe(store,legacy,mode == "reject-composed");
      std::cout << checks << " composed PostgreSQL checks passed\n";
      return 0;
    }
    const auto letter = std::find_if(
        legacy.tools.begin(), legacy.tools.end(), [&](const auto &t) {
          return t.ref.object == legacy.occurrences[0].definition;
        });
    const auto focus = std::vector<FocalField>{
        {FieldKind::SiblingDefinition, legacy.occurrences[0].definition},
        {FieldKind::ParentValue, letter->parents[0].target.object}};
    auto v2 = structural_from_v1(legacy, {ref.selection, new_uuid()}, focus);
    const auto published = store.publish(store.prepare(v2), ref.revision);
    const auto consumer = new_uuid();
    Toolbox fresh(conn, context);
    const auto acquired = fresh.acquire(published.selection, consumer).bundle;
    check(acquired.recipe_version == 2 && acquired.occurrences.empty() &&
              acquired.structural_occurrences.size() ==
                  v2.structural_occurrences.size() &&
              acquired.focal_fields.size() == 2 &&
              acquired.focal_fields[0].kind == focus[0].kind &&
              acquired.focal_fields[0].object == focus[0].object,
          "fresh v2 read contains structure and explicit focus only");
    bool exact = acquired.nodes.size() == v2.nodes.size() &&
                 acquired.selections.size() == 2 &&
                 acquired.contacts.size() == 1;
    for (std::size_t i = 0; i < acquired.structural_occurrences.size(); ++i) {
      const auto &a = acquired.structural_occurrences[i],
                 &b = v2.structural_occurrences[i];
      exact &= a.id == b.id && a.definition == b.definition && a.node == b.node;
    }
    for (const auto &t : acquired.tools) {
      auto old = std::find_if(legacy.tools.begin(), legacy.tools.end(),
                              [&](const auto &v) { return t.ref == v.ref; });
      exact &= old != legacy.tools.end() && tool_body(t) == tool_body(*old);
    }
    for (std::size_t i = 0; i < acquired.focal_fields.size(); ++i)
      exact &= acquired.focal_fields[i].kind == focus[i].kind &&
               acquired.focal_fields[i].object == focus[i].object;
    for (std::size_t i = 0; i < acquired.nodes.size(); ++i)
      exact &= acquired.nodes[i].parent == v2.nodes[i].parent &&
               acquired.nodes[i].role == v2.nodes[i].role;
    for (std::size_t i = 0; i < acquired.selections.size(); ++i)
      exact &= acquired.selections[i].entry == v2.selections[i].entry &&
               acquired.selections[i].exposure == v2.selections[i].exposure &&
               acquired.selections[i].parts == v2.selections[i].parts;
    exact &= acquired.contacts[0].a == v2.contacts[0].a &&
             acquired.contacts[0].b == v2.contacts[0].b;
    const auto same_point = [](Point a, Point b) {
      return a.x == b.x && a.y == b.y && a.z == b.z;
    };
    exact &= acquired.geometry.size() == v2.geometry.size();
    for (const auto &g : acquired.geometry) {
      const auto old =
          std::find_if(v2.geometry.begin(), v2.geometry.end(),
                       [&](const auto &v) { return v.object == g.object; });
      exact &= old != v2.geometry.end() &&
               same_point(g.centroid, old->centroid) &&
               g.spheres.size() == old->spheres.size();
      if (old != v2.geometry.end() && g.spheres.size() == old->spheres.size())
        for (std::size_t i = 0; i < g.spheres.size(); ++i)
          exact &= same_point(g.spheres[i].centre, old->spheres[i].centre) &&
                   g.spheres[i].radius == old->spheres[i].radius;
    }
    check(exact, "full uint64 paths, revisions, repeated uses and construction "
                 "round-trip");
    auto no_starts =
        sql.query("SELECT count(*) FROM warm_toolbox.bundle_occurrence WHERE "
                  "selection=$1 AND bundle_revision=$2",
                  detail::params(published));
    check(detail::cell(no_starts, 0, 0) == "0",
          "v2 writes no fake numerical rows into legacy storage");
    check(
        store.read_pinned(ref, old_consumer).bundle.occurrences[0].position.x ==
            -2,
        "v1 owned pin retained after head moves to v2");
    auto invalid = v2;
    invalid.ref = {new_uuid(), new_uuid()};
    invalid.occurrences = legacy.occurrences;
    rejects([&] { store.prepare(invalid); }, "mixed v1/v2 rejected");
    SharedManager manager(store, {object("00"), object("02")},
                          [](const ObjectKey &) -> std::optional<ColdRecord> {
                            throw Error("source lookup must not occur");
                          });
    const ObjectKey private_id{new_uuid(),
                               *codec::decode_token_id("y0.00.00.00.00")};
    invalid = v2;
    invalid.structural_occurrences[0].definition = private_id;
    rejects<Unauthorized>([&] { manager.publish(invalid, {}); },
                          "private structural occurrence refused before "
                          "manager publication/lookup");
    invalid = v2;
    invalid.focal_fields[0].object = private_id;
    rejects<Unauthorized>(
        [&] { manager.publish(invalid, {}); },
        "private focal field refused before manager publication/lookup");
    check(manager.activity().publications == 0 &&
              manager.activity().source_calls == 0,
          "private v2 requests perform no manager publication or source calls");
    invalid = v2;
    invalid.ref = {new_uuid(), new_uuid()};
    std::map<ObjectKey, ToolRef> changed;
    for (auto &t : invalid.tools) {
      t.ref.revision = new_uuid();
      t.recipe = "failed-structural-publication";
      changed.emplace(t.ref.object, t.ref);
    }
    for (auto &t : invalid.tools) {
      for (auto &p : t.parents)
        p.target = changed.at(p.target.object);
      for (auto &g : t.member_of)
        g = changed.at(g.object);
    }
    const auto counts = [&] {
      auto r =
          sql.query("SELECT (SELECT count(*) FROM warm_toolbox.tool_revision),"
                    "(SELECT count(*) FROM warm_toolbox.tool_head),"
                    "(SELECT count(*) FROM warm_toolbox.bundle_head),"
                    "(SELECT count(*) FROM warm_toolbox.bundle_revision),"
                    "(SELECT count(*) FROM warm_toolbox.bundle_occurrence_v2),"
                    "(SELECT count(*) FROM warm_toolbox.bundle_focus_v2)");
      std::string result;
      for (int i = 0; i < 6; ++i)
        result += detail::cell(r, 0, i) + "/";
      return result;
    };
    const auto before_failure = counts();
    sql.command("ALTER TABLE warm_toolbox.bundle_contact_v2 ADD CONSTRAINT "
                "injected_failure "
                "CHECK(selection <> '" +
                std::string(invalid.ref.selection.str()) + "'::uuid)");
    rejects([&] { store.publish(store.prepare(invalid), {}); },
            "late v2 contact failure rolls back");
    check(counts() == before_failure, "late v2 failure rolls back new "
                                      "definitions, heads and structural rows");
    auto absent = sql.query(
        "SELECT count(*) FROM warm_toolbox.bundle_revision WHERE selection=$1",
        {std::string(invalid.ref.selection.str())});
    check(detail::cell(absent, 0, 0) == "0",
          "failed v2 publication exposes no header or partial head");
    auto next = v2;
    next.ref.revision = new_uuid();
    auto competing = next;
    competing.ref.revision = new_uuid();
    auto a = store.prepare(next), b = store.prepare(competing);
    std::atomic<int> winners{0}, conflicts{0};
    std::exception_ptr failures[2];
    auto publish = [&](Prepared p, int index) {
      try {
        Toolbox writer(conn, context);
        writer.publish(std::move(p), published.revision);
        ++winners;
      } catch (const Conflict &) {
        ++conflicts;
      } catch (...) {
        failures[index] = std::current_exception();
      }
    };
    std::thread t1(publish, std::move(a), 0), t2(publish, std::move(b), 1);
    t1.join();
    t2.join();
    for (const auto &failure : failures)
      if (failure)
        std::rethrow_exception(failure);
    check(winners == 1 && conflicts == 1,
          "competing v2 publications have one coherent head winner");
    check(fresh.read_pinned(published, consumer)
                  .bundle.structural_occurrences.size() == 4,
          "superseded v2 pin remains readable");
    fresh.release(published, consumer);
    select_from_catalogue(conn,sql,store,legacy);
    // Retain the original v1 pin for independent historical-reader inspection.
    std::cout << checks << " structural PostgreSQL checks passed\n";
    return 0;
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
