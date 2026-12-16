#include "prepared_letter_profile.h"
#include "field/prepared_storage.h"
#include <array>
#include <algorithm>
#include <climits>
#include <map>
#include <set>
#include <tuple>

namespace viewport {
namespace {
const warm::Tool &tool(const warm::Bundle &b, const warm::ToolRef &ref) {
  for (const auto &t : b.tools) if (t.ref == ref) return t;
  throw PreparedLetterProfileError("prepared letter profile: missing definition pin");
}
const warm::Tool &letter(const warm::Bundle &b, const warm::ToolRef &ref, bool retained) {
  for (const auto &t : b.tools)
    if (t.ref.object == ref.object && t.ref.revision == ref.revision) {
      // This preset specifies the English A aggregate's direct, single-byte
      // construction. A different source shape needs a separately chosen profile.
      if (!retained && !t.member_of.empty())
        throw PreparedLetterProfileError("prepared English pair: membership comparison choices are unsupported");
      if (t.ref.object.scope.nil() && warm::address_text(t.ref.object.address) == "02.00.00.00.03" &&
          t.mass == 2 && t.notation && *t.notation == "A" &&
          t.parents.size() == 1 && t.parents[0].contribution == 2)
        return t;
      break;
    }
  throw PreparedLetterProfileError("prepared English pair: unsupported source construction");
}
std::array<warm::ToolRef,4> memberships(const warm::Bundle &b, const warm::Tool &a) {
  constexpr std::array<const char *,4> addresses{
    "02.00.00.00.01","02.00.00.00.00","02.00.zz.00.00","02.0z.zz.00.00"};
  constexpr std::array<const char *,4> names{"Alphabet (en)","English","Germanic","Indo-European"};
  std::array<warm::ToolRef,4> refs;
  for (std::size_t i=0; i<refs.size(); ++i) {
    const warm::Tool *found = nullptr;
    for (const auto &t : b.tools)
      if (t.ref.object.scope.nil() && warm::address_text(t.ref.object.address) == addresses[i]) {
        if (found) throw PreparedLetterProfileError("prepared retained English pair: duplicate group definition");
        found = &t;
      }
    if (!found || found->mass || !found->parents.empty() || !found->notation || *found->notation != names[i])
      throw PreparedLetterProfileError("prepared retained English pair: unsupported group definition");
    refs[i] = found->ref;
  }
  if (a.member_of.size() != 2 ||
      !((a.member_of[0] == refs[0] && a.member_of[1] == refs[1]) ||
        (a.member_of[0] == refs[1] && a.member_of[1] == refs[0])))
    throw PreparedLetterProfileError("prepared retained English pair: unsupported direct memberships");
  for (std::size_t i=0; i<refs.size(); ++i) {
    const auto &g = tool(b,refs[i]);
    if (i+1 == refs.size() ? !g.member_of.empty() :
        (g.member_of.size() != 1 || !(g.member_of[0] == refs[i+1])))
      throw PreparedLetterProfileError("prepared retained English pair: unsupported membership closure");
  }
  return refs;
}
void enable_occurrence_edits(assembly::PreparedStudySubmission &request) {
  using field::Budget;
  auto limits = request.capacity.limits();
  limits[Budget::Batch] = 32;
  limits[Budget::Participation] = limits[Budget::Fields] * limits[Budget::Particles];
  limits[Budget::ScratchBytes] = field::detail::PreparedStorage::required_scratch(
      limits,false,request.capacity.profile()) + 256*1024*1024;
  request.capacity = field::PreparedCapacity(limits,request.capacity.profile());
  request.editable_occurrences = true;
}
std::set<warm::ObjectKey> catalogue_memberships(const warm::Bundle &recipe,
                                               const warm::ToolRef &root) {
  std::set<warm::ObjectKey> result;
  const auto visit = [&](auto &&self,const warm::ToolRef &pin) -> void {
    for (const auto &group : tool(recipe,pin).member_of)
      if (result.insert(group.object).second) self(self,group);
  };
  visit(visit,root);
  return result;
}
std::vector<warm::ObjectKey> catalogue_membership_path(const warm::Bundle &recipe,
                                                      const warm::ToolRef &root) {
  const auto closure = catalogue_memberships(recipe,root);
  std::map<warm::ObjectKey,const warm::Tool *> groups;
  std::set<warm::ObjectKey> parents;
  for (const auto &group : recipe.tools) {
    if (!closure.count(group.ref.object)) continue;
    if (group.member_of.size()>1)
      throw PreparedLetterProfileError("byte-focused catalogue requires a membership path for each letter");
    groups.emplace(group.ref.object,&group);
    if (!group.member_of.empty()) parents.insert(group.member_of.front().object);
  }
  const warm::Tool *leaf = nullptr;
  for (const auto &[key,group] : groups) {
    if (parents.count(key)) continue;
    if (leaf) throw PreparedLetterProfileError("byte-focused catalogue membership paths branch within one letter");
    leaf = group;
  }
  std::vector<warm::ObjectKey> path;
  for (auto group=leaf; group && path.size()<groups.size(); ) {
    path.push_back(group->ref.object);
    group = group->member_of.empty() ? nullptr : groups.at(group->member_of.front().object);
  }
  if (path.empty() || path.size()!=closure.size())
    throw PreparedLetterProfileError("byte-focused catalogue requires a complete membership path");
  return path;
}
field::PreparedCapacity capacity(bool retained) {
  using field::Budget;
  field::BudgetDemand l;
  l[Budget::Potential] = 128;
  l[Budget::Particles] = 4; l[Budget::Fields] = 4;
  l[Budget::Participation] = 16; l[Budget::Contacts] = 4;
  l[Budget::References] = 1024; l[Budget::Focus] = 2; l[Budget::Batch] = 1;
  l[Budget::BootstrapCommands] = 32;
  l[Budget::GeometryWork] = l[Budget::CascadeWork] = 1000000;
  l[Budget::CascadeNodes] = l[Budget::CascadeLinks] = l[Budget::CascadeLevels] = 4;
  if (retained) {
    l[Budget::Fields] = l[Budget::CascadeNodes] = l[Budget::CascadeLevels] = 6;
    l[Budget::CascadeLinks] = 5;
  }
  l[Budget::CascadeReferences] = l[Budget::CascadeCoverage] = 32;
  l[Budget::LiveResponses] = 64;
  l[Budget::PlacementWork] = 100000000; l[Budget::PlacementCells] = 65536;
  l[Budget::TickWork] = 1000000000;
  l[Budget::ScratchBytes] = field::detail::PreparedStorage::required_scratch(
      l,false,field::NumericalProfile::trial()) + 256*1024*1024;
  return field::PreparedCapacity(l,field::NumericalProfile::trial());
}
warm::Bundle recipe(warm::Bundle definitions, const warm::ToolRef &english, bool retained) {
  const auto &a = letter(definitions,english,retained);
  if (retained) memberships(definitions,a);
  const auto parent = a.parents[0].target.object;
  // Geometry is a choice of this explicitly selected profile, not a cold value.
  for (auto it = definitions.geometry.begin(); it != definitions.geometry.end();)
    if (it->object == english.object) it = definitions.geometry.erase(it); else ++it;
  definitions.geometry.push_back({english.object,{},{{{},0.125}}});
  definitions.focal_fields = {{warm::FieldKind::ParentValue,parent}};
  return assembly::normalize_structural_letters(std::move(definitions),
      {{10,english,warm::Exposure::Aggregate},{2,english,warm::Exposure::Aggregate}});
}
assembly::PreparedStudySubmission submission(
    std::shared_ptr<const assembly::ActiveAssembly> source, const warm::ToolRef &english,
    field::HostPath path, bool retained) {
  using namespace assembly;
  if (!source || !source->inputs_available() || source->local() || source->shared_recipe().recipe_version != 2)
    throw PreparedLetterProfileError("prepared English pair: shared v2 source required");
  const auto &recipe = source->shared_recipe();
  const auto &a = letter(recipe,english,retained);
  const auto parent = a.parents[0].target.object;
  const auto groups = retained ? memberships(recipe,a) : std::array<warm::ToolRef,4>{};
  PreparedStudySubmission out{source,{},capacity(retained),
      std::make_shared<detail::ReservationDomain>(detail::ReservationBudget{16*1024*1024,16*1024*1024})};
  out.path = path;
  auto &b = out.bindings;
  b.source = {source->owner(),source->study(),source->generation(),recipe.ref};
  b.layout.push_back({{nullptr,-1,ScaleRole::Root},1});
  b.bodies = declared_aggregate_bodies(*source);
  if (b.bodies.size() != 2)
    throw PreparedLetterProfileError("prepared English pair: two aggregate occurrences required");
  for (auto &body : b.bodies) {
    const auto entry = body.occurrence.source.entry;
    if (!(body.definition == english) || body.node != 0 || (entry != 2 && entry != 10))
      throw PreparedLetterProfileError("prepared English pair: unsupported active selection");
    body.address += 40;
    body.mass = 1.5;
    body.geometry = {1,1,true};
  }
  const FieldKey sibling{GroupKind::SiblingDefinition,english.object}, value{GroupKind::ParentValue,parent};
  b.fields = {{sibling,5,0},{value,5,1}};
  b.comparisons = {{sibling,100,0,52,{}},{value,101,1,52,{0}}};
  if (retained) for (const auto &group : groups) {
    const int i = int(b.fields.size());
    const FieldKey field{GroupKind::Membership,group.object};
    b.fields.push_back({field,5,i});
    b.comparisons.push_back({field,std::uint64_t(100+i),1,52,{i-1}});
  }
  b.focus = {value};
  out.plan_work = out.metadata_work = 10000000;
  out.placement_work = 100000000; out.placement_cells = 65536; out.hierarchy_work = 1000000;
  return out;
}
}
std::vector<assembly::detail::AdmissionBody> declared_aggregate_bodies(
    const assembly::ActiveAssembly &source) {
  if (!source.inputs_available() || source.local() ||
      source.shared_recipe().recipe_version != 2)
    throw PreparedLetterProfileError("recipe study: shared v2 source required");
  const auto &recipe = source.shared_recipe();
  std::map<warm::ObjectKey,std::size_t> definitions;
  for (std::size_t i = 0; i < recipe.tools.size(); ++i) {
    if (!recipe.tools[i].ref.object.scope.nil())
      throw PreparedLetterProfileError("recipe study: shared definitions required");
    definitions.emplace(recipe.tools[i].ref.object,i);
  }
  std::vector<assembly::detail::AdmissionBody> bodies;
  bodies.reserve(recipe.selections.size());
  for (const auto &occurrence : recipe.structural_occurrences) {
    if (!occurrence.id.path.empty()) continue;
    if (source.exposure(occurrence.id.entry) != warm::Exposure::Aggregate)
      throw PreparedLetterProfileError("recipe study: aggregate exposure required");
    const auto definition_index = definitions.at(occurrence.definition);
    const auto &definition = recipe.tools[definition_index];
    if (!definition.mass || *definition.mass == 0 || bodies.size() >= INT_MAX)
      throw PreparedLetterProfileError("recipe study: invalid live definition");
    bodies.push_back({{source.study(),occurrence.id},definition.ref,occurrence.node,3,
        -1,double(*definition.mass),{definition_index+1,1,true}});
  }
  std::sort(bodies.begin(),bodies.end(),[](const auto &a, const auto &b) {
    return a.occurrence.source < b.occurrence.source;
  });
  for (std::size_t i=0; i<bodies.size(); ++i)
    bodies[i].address = int(i);
  return bodies;
}
warm::Bundle prepared_english_pair(warm::Bundle b, const warm::ToolRef &english) {
  return recipe(std::move(b),english,false);
}
warm::Bundle whole_english_pair(warm::Bundle b,const warm::ToolRef &english,const warm::ToolRef &focus) {
  const auto &a=tool(b,english);const auto &group=tool(b,focus);
  if(!a.mass || *a.mass!=2 || a.parents.size()!=1 || a.parents[0].contribution!=2 ||
      !a.notation || *a.notation!="A" || group.mass!=0 || !group.parents.empty() ||
      std::find(a.member_of.begin(),a.member_of.end(),focus)==a.member_of.end())
    throw PreparedLetterProfileError("whole English pair: declared one-byte composition and inherited focus required");
  for(auto it=b.geometry.begin();it!=b.geometry.end();) {
    if(it->object==english.object)it=b.geometry.erase(it);else ++it;
  }
  b.geometry.push_back({english.object,{},{{{},0.125}}});
  b.focal_fields={{warm::FieldKind::Membership,focus.object}};
  // Both native roles are declared up front; the actor view below selects the
  // initial uniform exposure without changing this immutable recipe.
  return assembly::normalize_structural_letters(std::move(b),
      {{2,english,warm::Exposure::Aggregate},{10,english,warm::Exposure::Parts}});
}
assembly::PreparedStudySubmission whole_english_pair_submission(
    std::shared_ptr<const assembly::ActiveAssembly> source,const warm::ToolRef &english,
    const warm::ToolRef &focus,field::HostPath path) {
  using namespace assembly;
  if(!source || source->local() || source->exposure(2)!=warm::Exposure::Aggregate ||
      source->exposure(10)!=warm::Exposure::Aggregate)
    throw PreparedLetterProfileError("whole English pair: uniform initial aggregate view required");
  const auto &a=tool(source->shared_recipe(),english);
  if(!a.mass || *a.mass!=2 || a.parents.size()!=1)throw PreparedLetterProfileError("whole English pair: one-byte template required");
  const auto &byte=tool(source->shared_recipe(),a.parents[0].target);
  if(byte.parents.size()!=2)throw PreparedLetterProfileError("whole English pair: ordered nibble parents required");
  auto limits=capacity(false).limits();
  limits[field::Budget::Fields]=6;limits[field::Budget::Batch]=64;
  limits[field::Budget::Participation]=32;limits[field::Budget::Contacts]=6;
  limits[field::Budget::CascadeReferences]=limits[field::Budget::CascadeCoverage]=64;
  limits[field::Budget::ScratchBytes]=field::detail::PreparedStorage::required_scratch(limits,false,field::NumericalProfile::trial())+256*1024*1024;
  PreparedStudySubmission out{source,{},field::PreparedCapacity(limits,field::NumericalProfile::trial()),
      std::make_shared<detail::ReservationDomain>(detail::ReservationBudget{16*1024*1024,16*1024*1024})};
  out.path=path;out.editable_occurrences=true;
  const auto binding=[&](const std::shared_ptr<const ActiveAssembly> &view,bool parts) {
    detail::AdmissionBindings b;
    b.source={view->owner(),view->study(),view->generation(),view->shared_recipe().ref};
    b.layout={{{nullptr,-1,ScaleRole::Root},1},{{nullptr,0,ScaleRole::PrimaryStep},64}};
    for(const auto entry:{std::uint64_t(2),std::uint64_t(10)}) {
      warm::OccurrenceId id{entry,{}};if(parts)id.path={0,0};
      b.bodies.push_back({{view->study(),std::move(id)},parts?byte.ref:english,parts?0:1,3,
          (parts?80:40)+int(b.bodies.size()),2.,{parts?2u:1u,1,true}});
    }
    const FieldKey member{GroupKind::Membership,focus.object};
    if(parts) {
      const FieldKey hi{GroupKind::ParentValue,byte.parents[0].target.object},
                     lo{GroupKind::ParentValue,byte.parents[1].target.object},
                     sibling{GroupKind::SiblingDefinition,byte.ref.object};
      b.fields={{hi,5,3},{lo,5,4},{sibling,5,5},{member,5,2}};
      b.comparisons={{hi,110,0,52,{}},{lo,111,0,52,{}},{sibling,112,1,52,{0,1}},{member,102,2,52,{2}}};
    } else {
      const FieldKey sibling{GroupKind::SiblingDefinition,english.object},parent{GroupKind::ParentValue,byte.ref.object};
      b.fields={{sibling,5,0},{parent,5,1},{member,5,2}};
      b.comparisons={{sibling,100,0,52,{}},{parent,101,1,52,{0}},{member,102,2,52,{1}}};
    }
    b.focus={member};return b;
  };
  out.bindings=binding(source,false);
  auto alternate=std::make_shared<const ActiveAssembly>(source->expose_all(warm::Exposure::Parts));
  out.lod_alternative=PreparedLodAlternative{alternate,binding(alternate,true)};
  out.plan_work=out.metadata_work=10000000;out.placement_work=100000000;out.placement_cells=65536;out.hierarchy_work=1000000;
  return out;
}
assembly::PreparedStudySubmission unicode_i_submission(
    warm::Bundle definitions, const warm::ToolRef &endpoint, warm::Uuid owner,
    field::HostPath path) {
  using namespace assembly;
  using field::Budget;
  const auto &letter = tool(definitions,endpoint);
  if (letter.notation != u8"í" || letter.mass != 4 || letter.parents.size() != 1)
    throw PreparedLetterProfileError("prepared í: one four-count character required");
  const auto character = letter.parents.front().target;
  const auto &scalar = tool(definitions,character);
  if (scalar.mass != 4 || scalar.parents.size() != 2)
    throw PreparedLetterProfileError("prepared í: two ordered bytes required");
  std::array<warm::ToolRef,2> bytes{scalar.parents[0].target,scalar.parents[1].target};
  constexpr std::array<const char *,2> names{"C3","AD"};
  detail::AdmissionBindings fine;
  fine.layout={{{nullptr,-1,ScaleRole::Root},1},{{nullptr,0,ScaleRole::PrimaryStep},64}};
  const auto add=[&](FieldKey key, int level, std::vector<int> children) {
    const int address=int(fine.fields.size());
    fine.fields.push_back({key,5,address});
    fine.comparisons.push_back({std::move(key),std::uint64_t(100+address),level,52,std::move(children)});
  };
  for (std::size_t i=0; i<bytes.size(); ++i) {
    const auto &byte=tool(definitions,bytes[i]);
    if (byte.notation!=names[i] || byte.mass!=2 || byte.parents.size()!=2)
      throw PreparedLetterProfileError("prepared í: the pinned construction must be C3 AD");
    for (const auto &parent:byte.parents)
      add({GroupKind::ParentValue,parent.target.object},0,{});
  }
  for (int i=0; i<int(bytes.size()); ++i)
    add({GroupKind::SiblingDefinition,bytes[i].object},1,{2*i,2*i+1});
  const FieldKey focus{GroupKind::ParentValue,character.object};
  add(focus,2,{4,5});
  fine.focus={focus};

  constexpr std::uint64_t entry=2;
  definitions.focal_fields={{warm::FieldKind::SiblingDefinition,bytes.front().object}};
  auto recipe=normalize_structural_letters(std::move(definitions),
      {{entry,endpoint,warm::Exposure::Parts}});
  auto parts=ActiveAssembly::assemble(std::move(recipe),std::move(owner),false)
      .focus({{focus.kind,InputText(warm::key(focus.object))}});
  auto alternate=std::make_shared<const ActiveAssembly>(std::move(parts));
  auto source=std::make_shared<const ActiveAssembly>(alternate->expose_all(warm::Exposure::Aggregate));
  fine.source={alternate->owner(),alternate->study(),alternate->generation(),alternate->shared_recipe().ref};
  fine.character_rollup=detail::AdmissionCharacterRollup{{alternate->study(),{entry,{}}},character};
  for (std::uint32_t i=0; i<bytes.size(); ++i)
    fine.bodies.push_back({{alternate->study(),{entry,{0,i}}},bytes[i],0,3,int(i)+1,2.,{i+1,1,true}});

  const FieldKey sibling{GroupKind::SiblingDefinition,endpoint.object};
  detail::AdmissionBindings coarse;
  coarse.source={source->owner(),source->study(),source->generation(),source->shared_recipe().ref};
  coarse.layout=fine.layout;
  coarse.bodies=declared_aggregate_bodies(*source);
  coarse.fields={{sibling,5,int(fine.fields.size())},fine.fields.back()};
  coarse.comparisons={{sibling,200,0,52,{}},{focus,fine.comparisons.back().comparison,2,52,{0}}};
  coarse.focus={focus};

  auto limits=capacity(false).limits();
  limits[Budget::Potential]=limits[Budget::Particles]=3;
  limits[Budget::Fields]=limits[Budget::CascadeNodes]=8;
  limits[Budget::Batch]=64;
  limits[Budget::Participation]=32;
  limits[Budget::CascadeLinks]=16;
  limits[Budget::CascadeReferences]=limits[Budget::CascadeCoverage]=64;
  limits[Budget::LiveResponses]=128;
  const auto profile=field::NumericalProfile::trial();
  limits[Budget::ScratchBytes]=field::detail::PreparedStorage::required_scratch(limits,false,profile)
      +256*1024*1024;
  PreparedStudySubmission request{source,std::move(coarse),field::PreparedCapacity(limits,profile),
      std::make_shared<detail::ReservationDomain>(detail::ReservationBudget{16*1024*1024,16*1024*1024})};
  request.path=path;
  request.lod_alternative=PreparedLodAlternative{std::move(alternate),std::move(fine)};
  return request;
}
warm::Bundle prepared_retained_english_pair(warm::Bundle b, const warm::ToolRef &english) {
  return recipe(std::move(b),english,true);
}
assembly::PreparedStudySubmission prepared_english_pair_submission(
    std::shared_ptr<const assembly::ActiveAssembly> source, const warm::ToolRef &english, field::HostPath path) {
  return submission(std::move(source),english,path,false);
}
assembly::PreparedStudySubmission prepared_retained_english_pair_submission(
    std::shared_ptr<const assembly::ActiveAssembly> source, const warm::ToolRef &english, field::HostPath path) {
  return submission(std::move(source),english,path,true);
}
assembly::PreparedStudySubmission editable_english_pair_submission(
    std::shared_ptr<const assembly::ActiveAssembly> source, const warm::ToolRef &english, field::HostPath path) {
  auto out = prepared_english_pair_submission(std::move(source),english,path);
  // The live study starts from the English A baseline mass, without the older
  // demonstration's physical-mass override. Exact source mass is already two.
  for (auto &body : out.bindings.bodies) body.mass=2.;
  enable_occurrence_edits(out);
  return out;
}
assembly::PreparedStudySubmission editable_retained_english_pair_submission(
    std::shared_ptr<const assembly::ActiveAssembly> source, const warm::ToolRef &english, field::HostPath path) {
  auto out = prepared_retained_english_pair_submission(std::move(source),english,path);
  enable_occurrence_edits(out);
  return out;
}
warm::Bundle retained_catalogue_recipe(warm::Bundle definitions,
                                       const std::vector<warm::ToolRef> &roots,
                                       const std::optional<warm::ObjectKey> &focus_byte) {
  if (roots.empty()) throw PreparedLetterProfileError("retained catalogue requires declared roots");
  const auto groups = catalogue_memberships(definitions,roots.front());
  if (groups.empty()) throw PreparedLetterProfileError("retained catalogue requires membership focus");
  std::vector<assembly::StructuralLetterRequest> requests;
  for (const auto &pin : roots) {
    if (focus_byte) {
      const auto &root = tool(definitions,pin);
      if (root.mass!=2 || root.parents.size()!=1 || root.parents.front().contribution!=2 ||
          !(root.parents.front().target.object==*focus_byte))
        throw PreparedLetterProfileError("selected focus byte must be the direct byte of every declared letter");
      catalogue_membership_path(definitions,pin);
    } else if (catalogue_memberships(definitions,pin)!=groups)
      throw PreparedLetterProfileError("different membership cohorts require an explicit shared --focus-byte");
    requests.push_back({requests.size()+1,pin,warm::Exposure::Parts});
  }
  definitions.focal_fields = {focus_byte ? warm::FocalField{warm::FieldKind::SiblingDefinition,*focus_byte}
                                        : warm::FocalField{warm::FieldKind::Membership,*groups.begin()}};
  return assembly::normalize_structural_letters(std::move(definitions),requests);
}

assembly::PreparedStudySubmission editable_retained_catalogue_submission(
    std::shared_ptr<const assembly::ActiveAssembly> aggregate, std::uint64_t initial_entry,
    field::HostPath path) {
  using namespace assembly;
  using field::Budget;
  const auto &declared_focus = aggregate->shared_recipe().focal_fields.at(0);
  const auto focus = declared_focus.object;
  const bool byte_focus = declared_focus.kind==warm::FieldKind::SiblingDefinition;
  if (byte_focus) {
    // The retained recipe names the exposed byte. The prepared owner follows
    // its construction field across both exposure plans.
    aggregate = std::make_shared<const ActiveAssembly>(
        aggregate->focus({{GroupKind::ParentValue,InputText(warm::key(focus))}}));
  }
  auto parts = std::make_shared<const ActiveAssembly>(aggregate->expose_all(warm::Exposure::Parts));
  const auto &recipe = aggregate->shared_recipe();
  using FieldIdentity = std::pair<GroupKind,warm::ObjectKey>;
  std::map<FieldIdentity,int> addresses;
  std::map<warm::ObjectKey,std::size_t> definition_index;
  for (std::size_t i=0; i<recipe.tools.size(); ++i)
    definition_index.emplace(recipe.tools[i].ref.object,i);

  detail::AdmissionBindings coarse, fine;
  coarse.bodies = declared_aggregate_bodies(*aggregate);
  for (const auto &row : recipe.structural_occurrences) {
    if (row.id.path.empty()) continue;
    const auto index = definition_index.at(row.definition);
    const auto &definition = recipe.tools[index];
    fine.bodies.push_back({{parts->study(),row.id},definition.ref,row.node,3,
        int(fine.bodies.size()),double(definition.mass.value()),{index+1,1,true}});
  }
  const auto groups = catalogue_memberships(recipe,coarse.bodies.at(0).definition);
  if (recipe.focal_fields.size()!=1 || (!byte_focus &&
      (recipe.focal_fields[0].kind!=warm::FieldKind::Membership || !groups.count(focus))))
    throw PreparedLetterProfileError("invalid retained catalogue focus");
  std::vector<std::vector<warm::ObjectKey>> membership_paths;
  if (byte_focus)
    for (const auto &body : coarse.bodies)
      membership_paths.push_back(catalogue_membership_path(recipe,body.definition));
  bool shared_parents = false;
  const auto fields = [&](detail::AdmissionBindings &binding,const ActiveAssembly &view,bool expanded) {
    binding.source = {view.owner(),view.study(),view.generation(),recipe.ref};
    binding.layout = {{{nullptr,-1,ScaleRole::Root},1},{{nullptr,0,ScaleRole::PrimaryStep},64}};
    const auto add = [&](FieldKey key,int level,std::vector<int> children) {
      const auto [at,unused] = addresses.try_emplace({key.kind,key.object},int(addresses.size()));
      const int index = int(binding.fields.size());
      binding.fields.push_back({key,5,at->second});
      binding.comparisons.push_back({std::move(key),std::uint64_t(at->second)+1,level,52,std::move(children)});
      return index;
    };
    std::map<warm::ObjectKey,int> siblings, parent_fields;
    std::vector<int> branches;
    for (const auto &body : binding.bodies) {
      const auto [sibling,inserted] = siblings.try_emplace(body.definition.object,-1);
      if (!inserted) continue;
      const auto &definition = tool(recipe,body.definition);
      std::set<warm::ObjectKey> direct;
      std::vector<int> children;
      for (const auto &parent : definition.parents) {
        if (!direct.insert(parent.target.object).second) continue;
        const auto [field,created] = parent_fields.try_emplace(parent.target.object,-1);
        if (created) field->second = add({GroupKind::ParentValue,parent.target.object},0,{});
        else shared_parents = true;
        children.push_back(field->second);
      }
      sibling->second = add({GroupKind::SiblingDefinition,body.definition.object},1,std::move(children));
      branches.push_back(sibling->second);
    }
    if (byte_focus) {
      const FieldKey root{GroupKind::ParentValue,focus};
      int byte = expanded ? add(root,2,std::move(branches)) : parent_fields.at(focus);
      struct MembershipNode {
        int level{};
        std::optional<warm::ObjectKey> parent;
        std::vector<int> children;
      };
      std::map<warm::ObjectKey,MembershipNode> memberships;
      for (std::size_t i=0; i<membership_paths.size(); ++i) {
        const auto &path = membership_paths[i];
        const int child = expanded ? byte : siblings.at(coarse.bodies[i].definition.object);
        auto &inputs = memberships[path.front()].children;
        if (std::find(inputs.begin(),inputs.end(),child)==inputs.end()) inputs.push_back(child);
        for (std::size_t j=0; j<path.size(); ++j) {
          auto &node = memberships[path[j]];
          node.level = std::max(node.level,int(j)+3);
          if (j+1<path.size()) node.parent = path[j+1];
        }
      }
      std::vector<std::pair<int,warm::ObjectKey>> order;
      for (const auto &[key,node] : memberships) order.emplace_back(node.level,key);
      std::sort(order.begin(),order.end());
      for (const auto &[level,key] : order) {
        auto &node = memberships.at(key);
        const auto child = add({GroupKind::Membership,key},level,std::move(node.children));
        if (node.parent) memberships.at(*node.parent).children.push_back(child);
      }
      binding.focus = {root};
    } else {
      int level = 2;
      for (const auto &group : groups)
        if (!(group==focus)) branches = {add({GroupKind::Membership,group},level++,std::move(branches))};
      const FieldKey root{GroupKind::Membership,focus};
      add(root,level,std::move(branches));
      binding.focus = {root};
    }
  };
  fields(coarse,*aggregate,false);
  fields(fine,*parts,true);

  auto limits = capacity(false).limits();
  std::size_t maximum_width = 1;
  for (const auto &selection : recipe.selections)
    maximum_width = std::max(maximum_width,selection.parts.size());
  limits[Budget::Particles] = 2*std::max(coarse.bodies.size(),fine.bodies.size());
  const auto particles = limits[Budget::Particles];
  // The tick discovers an unordered pair at most once in each contact ledger.
  limits[Budget::Contacts] = particles*(particles-1)/2;
  limits[Budget::Potential] = limits[Budget::Particles]*(1+maximum_width);
  limits[Budget::Fields] = limits[Budget::CascadeNodes] = addresses.size();
  limits[Budget::CascadeLevels] = addresses.size();
  limits[Budget::Participation] = limits[Budget::Particles]*limits[Budget::Fields];
  limits[Budget::CascadeLinks] = addresses.size()+((shared_parents || byte_focus) ? limits[Budget::Participation] : 0);
  limits[Budget::CascadeReferences] = limits[Budget::CascadeCoverage] = limits[Budget::Participation];
  limits[Budget::LiveResponses] = 2*limits[Budget::Participation];
  limits[Budget::BootstrapCommands] = limits[Budget::Batch] =
      2*(limits[Budget::Particles]+limits[Budget::Fields]+limits[Budget::Participation]);
  const auto profile = field::NumericalProfile::trial();
  const auto hierarchy = byte_focus ? field::PreparedHierarchyMode::CrossLanguageCatalogue
      : shared_parents ? field::PreparedHierarchyMode::ScopedCatalogue : field::PreparedHierarchyMode::ExpressedTree;
  limits[Budget::ScratchBytes] = field::detail::PreparedStorage::required_scratch(
      limits,false,profile)+256*1024*1024;
  PreparedStudySubmission request{aggregate,std::move(coarse),field::PreparedCapacity(limits,profile,hierarchy),
      std::make_shared<detail::ReservationDomain>(detail::ReservationBudget{16*1024*1024,16*1024*1024})};
  request.path = path;
  request.editable_occurrences = true;
  request.lod_alternative = PreparedLodAlternative{std::move(parts),std::move(fine),{initial_entry}};
  return request;
}

double retained_population_units(const warm::Node &node) {
  return node.units.value_or(node.parent < 0 ? 1. : 64.);
}

namespace {
struct RetainedPopulationPlan {
  using Field = std::tuple<assembly::GroupKind,warm::ObjectKey,int,assembly::FieldUse>;
  struct Extent { std::uint64_t bodies{}, rows{}; };
  assembly::detail::AdmissionBindings binding;
  std::set<Field> fields, opening_fields;
  std::set<warm::OccurrenceId> organizers;
  std::map<std::uint64_t,Extent> root_sizes;
  std::uint64_t edges{}, max_insert_bodies{}, max_insert_rows{}, max_insert_commands{};
  std::uint64_t bootstrap_commands() const {
    return binding.bodies.size()+fields.size()+organizers.size()+edges;
  }
};

std::uint64_t add_extent(field::Budget budget,std::uint64_t a,std::uint64_t b) {
  if (b>UINT64_MAX-a) throw field::CapacityError({budget,UINT64_MAX,a});
  return a+b;
}

std::uint64_t reserve_extent(field::Budget budget,std::uint64_t count,std::uint64_t width) {
  if (width && count>UINT64_MAX/width)
    throw field::CapacityError({budget,UINT64_MAX,UINT64_MAX/width});
  return count*width;
}

RetainedPopulationPlan::Extent current_extent(const RetainedPopulationPlan &plan,
    const std::vector<assembly::PreparedRootClone> &clones,const std::vector<std::uint64_t> *entries) {
  using field::Budget;
  RetainedPopulationPlan::Extent total;
  const auto add_root=[&](auto entry) {
    const auto root=plan.root_sizes.find(entry);
    if (root==plan.root_sizes.end()) throw warm::Error("retained population root template is undeclared");
    total.bodies=add_extent(Budget::Particles,total.bodies,root->second.bodies);
    total.rows=add_extent(Budget::Participation,total.rows,root->second.rows);
  };
  if (entries) for (const auto entry : *entries) add_root(entry);
  else total={plan.binding.bodies.size(),plan.edges};
  for (const auto &clone : clones) add_root(clone.template_entry);
  return total;
}

RetainedPopulationPlan retained_population_plan(const assembly::ActiveAssembly &source,
    bool size_insertion, const std::set<std::uint64_t> *opening_roots,bool organizers=false) {
  using namespace assembly;
  using field::Budget;
  const auto &recipe=source.shared_recipe();
  const bool composed = recipe.recipe_version == 3;
  RetainedPopulationPlan plan;
  const auto add_field = [&](std::uint64_t entry, RetainedPopulationPlan::Field field) {
    if (opening_roots && opening_roots->count(entry)) plan.opening_fields.insert(field);
    plan.fields.insert(std::move(field));
  };
  auto &binding=plan.binding;
  binding.source = {source.owner(),source.study(),source.generation(),recipe.ref};
  binding.composed_organizers=organizers;
  for (const auto &node : recipe.nodes)
    binding.layout.push_back({{nullptr,node.parent,static_cast<ScaleRole>(node.role)},
        retained_population_units(node)});

  std::map<warm::ObjectKey,std::size_t> definitions;
  for (std::size_t i=0; i<recipe.tools.size(); ++i)
    definitions.emplace(recipe.tools[i].ref.object,i);
  const auto body = [&](const warm::OccurrenceId &id, const warm::ToolRef &definition,
                        int node, std::uint64_t mass) {
    if (binding.bodies.size()>=INT_MAX)
      throw field::CapacityError({Budget::Particles,binding.bodies.size()+1,INT_MAX});
    binding.bodies.push_back({{source.study(),id},definition,node,3,int(binding.bodies.size()),
        double(mass),{definitions.at(definition.object)+1,1,true}});
  };
  std::map<warm::OccurrenceId,int> levels;
  if (composed) {
    if (const auto *targets=source.composed_focus())
      binding.focus.assign(targets->begin(),targets->end());
    else
      for (const auto &f : recipe.focal_fields)
        binding.focus.push_back({static_cast<GroupKind>(f.kind),f.object});
    for (std::size_t i=0;i<source.projected_occurrence_count();++i) {
      const auto row=source.projected_occurrence(i);
      const auto &composition=*row.composition;
      if (!row.active || (!organizers && !composition.represented_mass)) continue;
      body(row.key.source,row.definition,row.node,
           organizers ? composition.exact_mass : composition.represented_mass);
      levels.emplace(row.key.source,composition.level_node);
      if (composition.represented_mass) {
        plan.fields.emplace(GroupKind::SiblingDefinition,row.definition.object,composition.level_node,
                            source.composed_definition_use(row.definition,composition.level_node));
        ++plan.edges;
      }
      if (organizers) {
        if (composition.frame && composition.frame->parent) {
          plan.organizers.insert({*composition.frame->parent,{}});
          ++plan.edges;
        }
        auto parent=row.key.source;
        while (!parent.path.empty()) {
          parent.path.pop_back();
          if (!levels.count(parent)) continue;
          plan.organizers.insert(std::move(parent));
          ++plan.edges;
          break;
        }
      }
    }
    for (std::size_t i=0;i<source.projected_parent_count();++i)
      if (const auto parent=source.composed_parent_field(i)) {
        const auto &field=parent->field;
        plan.fields.emplace(field.kind,field.object,field.level_node,field.use);
        ++plan.edges;
      }
  }
  const auto &memberships=source.memberships();
  plan.edges+=memberships.contribution_count();
  auto &insertions=plan.root_sizes;
  for (std::size_t i=0; i<memberships.contribution_count(); ++i) {
    const auto member = memberships.contribution(i);
    add_field(member.occurrence.source.entry, {member.kind, member.target.object,
        composed ? levels.at(member.occurrence.source) : -1, FieldUse::Ordinary});
    if (size_insertion) ++insertions[member.occurrence.source.entry].rows;
  }
  if (composed) return plan;
  for (const auto &row : recipe.structural_occurrences) {
    const bool aggregate = source.exposure(row.id.entry)==warm::Exposure::Aggregate;
    if (row.id.path.empty()!=aggregate) continue;
    const auto i = definitions.at(row.definition);
    const auto &definition = recipe.tools[i];
    body(row.id,definition.ref,row.node,*definition.mass);
    add_field(row.id.entry, {GroupKind::SiblingDefinition, row.definition, -1, FieldUse::Ordinary});
    for (const auto &parent : definition.parents)
      add_field(row.id.entry, {GroupKind::ParentValue, parent.target.object, -1, FieldUse::Ordinary});
    plan.edges+=1+definition.parents.size();
    if (size_insertion) {
      auto &insertion=insertions[row.id.entry];
      ++insertion.bodies;
      insertion.rows+=1+definition.parents.size();
    }
  }

  for (const auto &item : insertions) {
    const auto &insertion=item.second;
    plan.max_insert_bodies=std::max(plan.max_insert_bodies,insertion.bodies);
    plan.max_insert_rows=std::max(plan.max_insert_rows,insertion.rows);
    plan.max_insert_commands=std::max(plan.max_insert_commands,insertion.bodies+insertion.rows);
  }
  return plan;
}
}

assembly::PreparedStudySubmission retained_population_submission(
    std::shared_ptr<const assembly::ActiveAssembly> source, field::HostPath path,
    std::uint64_t insertion_slots,std::optional<warm::Exposure> initial_exposure,
    field::PreparedMotion motion, field::NumericalProfile profile,
    const std::vector<assembly::PreparedRootClone> &initial_clones,
    const std::vector<std::uint64_t> *initially_live,bool composed_organizers,
    field::RetainedResponse response) {
  using namespace assembly;
  using field::Budget;
  constexpr std::uint64_t address_axis = 1u<<30;
  constexpr std::uint64_t ordinary_address_span = 1u<<22;
  if (insertion_slots>address_axis)
    throw field::CapacityError({Budget::Potential,insertion_slots,address_axis});
  if (initial_clones.size()>address_axis)
    throw field::CapacityError({Budget::Potential,initial_clones.size(),address_axis});
  const bool composed = source->shared_recipe().recipe_version == 3;
  if (composed_organizers &&
      (!composed || !profile.retained_float() || motion!=field::PreparedMotion::DirectTarget))
    throw warm::Error("composed organizers require retained FP32 direct targets");
  if (composed && (initial_exposure || insertion_slots || !source->shared_recipe().contacts.empty()))
    throw warm::Error("composed admission requires a contact-free declared selection");
  if (!initial_exposure && (initially_live || !initial_clones.empty()))
    throw warm::Error("retained clone roster requires a uniform exposure");
  std::shared_ptr<const ActiveAssembly> parts;
  std::optional<RetainedPopulationPlan> alternate;
  std::set<std::uint64_t> opening_roots;
  const bool filter_opening = profile.retained_float() && initially_live;
  if (filter_opening) {
    opening_roots.insert(initially_live->begin(), initially_live->end());
    for (const auto &clone : initial_clones) opening_roots.insert(clone.template_entry);
  }
  const bool opens_parts = initial_exposure == warm::Exposure::Parts;
  if (initial_exposure) {
    const auto first=source->shared_recipe().selections.front().entry;
    if (source->exposure(first)==warm::Exposure::Parts) {
      parts=source;
      source=std::make_shared<const ActiveAssembly>(parts->expose_all(warm::Exposure::Aggregate));
    } else {
      parts=std::make_shared<const ActiveAssembly>(source->expose_all(warm::Exposure::Parts));
    }
    alternate=retained_population_plan(*parts,true, filter_opening && opens_parts ? &opening_roots : nullptr);
  }
  auto primary=retained_population_plan(*source,alternate.has_value() || insertion_slots!=0,
      filter_opening && !opens_parts ? &opening_roots : nullptr,composed_organizers);
  const auto &recipe=source->shared_recipe();
  auto reserved_particles=add_extent(Budget::Particles,primary.binding.bodies.size(),
      reserve_extent(Budget::Particles,insertion_slots,primary.max_insert_bodies));
  auto reserved_edges=add_extent(Budget::Participation,primary.edges,
      reserve_extent(Budget::Participation,insertion_slots,primary.max_insert_rows));
  auto potential=reserved_particles;
  auto commands=primary.bootstrap_commands();
  auto opening_commands = commands;
  auto batch=primary.max_insert_commands;
  std::optional<PreparedResidentExtent> opening_extent;
  std::vector<std::uint64_t> live_roots;
  if (alternate) {
    const auto aggregate_live=current_extent(primary,initial_clones,initially_live);
    const auto parts_live=current_extent(*alternate,initial_clones,initially_live);
    const auto &opening=*initial_exposure==warm::Exposure::Parts ? parts_live : aggregate_live;
    const auto &opening_plan=*initial_exposure==warm::Exposure::Parts ? *alternate : primary;
    const auto opening_fields = filter_opening ? opening_plan.opening_fields.size() : opening_plan.fields.size();
    opening_commands = add_extent(Budget::BootstrapCommands,opening_fields,
        add_extent(Budget::BootstrapCommands, opening.bodies, opening.rows));
    if (profile.retained_float()) opening_extent = {opening.bodies,opening_fields,opening.rows};
    commands = std::max({commands, alternate->bootstrap_commands(), opening_commands});
    const auto free_hint=insertion_slots>initial_clones.size() ? insertion_slots-initial_clones.size() : 0;
    const auto provision=[&](const auto &plan,const auto &live) {
      // Both complete template plans must still fit even when a restart has
      // withdrawn some declared roots.
      return RetainedPopulationPlan::Extent{
        std::max<std::uint64_t>(plan.binding.bodies.size(),
          add_extent(Budget::Particles,live.bodies,reserve_extent(Budget::Particles,free_hint,plan.max_insert_bodies))),
        std::max(plan.edges,
          add_extent(Budget::Participation,live.rows,reserve_extent(Budget::Participation,free_hint,plan.max_insert_rows)))};
    };
    const auto aggregate=provision(primary,aggregate_live);
    const auto fine=provision(*alternate,parts_live);
    reserved_particles=add_extent(Budget::Particles,aggregate.bodies,fine.bodies);
    const auto exchange_edges=add_extent(Budget::Batch,aggregate.rows,fine.rows);
    reserved_edges=std::max(aggregate.rows,fine.rows);
    primary.fields.merge(alternate->fields);
    // Claims overlap both exposures. Only the projected participation
    // ledger lives after retirement, while the batch also removes old rows.
    batch=add_extent(Budget::Batch,primary.fields.size(),add_extent(Budget::Batch,reserved_particles,exchange_edges));
    const auto roots=add_extent(Budget::Potential,recipe.selections.size(),
        std::max<std::uint64_t>(insertion_slots,initial_clones.size()));
    potential=reserve_extent(Budget::Potential,roots,1+alternate->max_insert_bodies);
    potential=std::max(potential,ordinary_address_span);
    if (initially_live) live_roots=*initially_live;
    else {
      live_roots.reserve(recipe.selections.size());
      for (const auto &selection : recipe.selections) live_roots.push_back(selection.entry);
    }
  }
  std::uint64_t groups=primary.fields.size();
  std::uint64_t reserved_frames=0, reserved_organizers=0, maximum_frame_depth=0;
  if (composed) {
    // Claims overlap until publication. A surviving occurrence or field
    // keeps its claim, so peak occupancy fits the union of declarations.
    std::map<warm::ObjectKey,const warm::Tool *> tools;
    for (const auto &tool : recipe.tools)
      tools.emplace(tool.ref.object,&tool);
    using Field=std::tuple<GroupKind,warm::ObjectKey,int,FieldUse>;
    struct Entry {
      std::uint64_t bodies{}, edges{}, organizers{};
      std::set<Field> fields;
    };
    std::map<std::uint64_t,Entry> entries;
    std::set<Field> fields;
    std::set<warm::OccurrenceId> organizer_occurrences;
    std::map<warm::OccurrenceId,int> levels;
    reserved_edges=0;
    const auto add=[&](Entry &entry,GroupKind kind,const warm::ObjectKey &object,int level,
                       FieldUse use=FieldUse::Ordinary) {
      if (++reserved_edges>address_axis)
        throw field::CapacityError({Budget::Participation,reserved_edges,address_axis});
      ++entry.edges;
      const auto field_kind=composed_field_kind(kind,use);
      fields.emplace(field_kind,object,level,use);
      entry.fields.emplace(field_kind,object,level,use);
    };
    for (std::size_t i=0;i<source->projected_occurrence_count();++i) {
      const auto row=source->projected_occurrence(i);
      const auto level=row.composition->level_node;
      const auto &tool=*tools.at(row.definition.object);
      auto &entry=entries[row.key.source.entry];
      ++entry.bodies;
      levels.emplace(row.key.source,level);
      if (composed_organizers && row.composition->parent) {
        ++reserved_frames;
        ++reserved_edges;
        ++entry.edges;
        maximum_frame_depth=std::max<std::uint64_t>(maximum_frame_depth,row.key.source.path.size());
        if (organizer_occurrences.insert(row.composition->parent->occurrence.source).second)
          ++entry.organizers;
      }
      if (composed_organizers && row.composition->frame && row.composition->frame->parent) {
        ++reserved_frames;
        ++reserved_edges;
        ++entry.edges;
        maximum_frame_depth=std::max<std::uint64_t>(maximum_frame_depth,recipe.nodes.size());
        if (organizer_occurrences.insert({*row.composition->frame->parent,{}}).second)
          ++entry.organizers;
      }
      if (tool.mass)
        add(entry,GroupKind::SiblingDefinition,row.definition.object,level,
            source->composed_definition_use(row.definition,level));
      for (const auto &parent : tool.parents)
        if (const auto use=source->composed_parent_use(row.definition,level,parent.ordinal))
          add(entry,GroupKind::ParentValue,parent.target.object,level,*use);
    }
    const auto members=source->composed_membership_inventory();
    for (std::size_t i=0;i<members.contribution_count();++i) {
      const auto member=members.contribution(i);
      const auto &id=member.occurrence.source;
      add(entries.at(id.entry),member.kind,member.target.object,levels.at(id));
    }
    reserved_particles=potential=recipe.structural_occurrences.size();
    reserved_organizers=organizer_occurrences.size();
    groups=add_extent(Budget::Fields,fields.size(),reserved_organizers);
    commands=reserved_particles+groups+reserved_edges;
    // A batch can remove and insert the edited entry's ledgers. All other
    // entries retain their claims and participation.
    for (const auto &[entry,extent] : entries) {
      (void)entry;
      batch=std::max(batch,extent.bodies+extent.fields.size()+extent.organizers+2*extent.edges);
    }
  }
  if (potential>address_axis) throw field::CapacityError({Budget::Potential,potential,address_axis});
  if (commands>address_axis) throw field::CapacityError({Budget::BootstrapCommands,commands,address_axis});
  if (batch>address_axis) throw field::CapacityError({Budget::Batch,batch,address_axis});
  const auto reserved_rows=add_extent(Budget::References,reserved_particles,
      add_extent(Budget::References,groups,reserved_edges));
  // Refresh keeps both hierarchy descriptors alongside the native ledger.
  const auto reference_headers=insertion_slots || alternate || composed
      ? std::max(2*(reserved_particles+groups),reserved_particles+3*groups)
      : 2*(reserved_particles+groups);
  const auto references=add_extent(Budget::References,reference_headers,
      add_extent(Budget::References,reserve_extent(Budget::References,8,reserved_edges),
          4*reserved_organizers+2*reserved_frames));
  constexpr std::uint64_t max_references = 1<<30;
  if (references>max_references)
    throw field::CapacityError({Budget::References,references,max_references});
  field::BudgetDemand limits;
  limits[Budget::Potential] = potential;
  limits[Budget::Particles] = reserved_particles;
  limits[Budget::Fields] = limits[Budget::CascadeNodes] = groups;
  if (composed && !primary.binding.focus.empty()) limits[Budget::Focus] = groups;
  limits[Budget::Participation] = limits[Budget::CascadeReferences] = reserved_edges;
  limits[Budget::CascadeCoverage] = limits[Budget::LiveResponses] =
      add_extent(Budget::LiveResponses,reserved_edges,reserved_organizers);
  limits[Budget::CascadeLinks]=reserved_frames;
  limits[Budget::References] = references;
  limits[Budget::CascadeLevels] = limits[Budget::PlacementCells] = 1;
  limits[Budget::BootstrapCommands] = commands;
  if (profile.retained_float()) limits[Budget::OpeningCommands] = opening_commands;
  limits[Budget::Batch] = batch;
  limits[Budget::PlacementWork] = 64*(reserved_rows+reserved_particles);
  if (alternate || composed) {
    std::uint64_t sort_width=0;
    for (auto width=reserved_particles; width>1; width>>=1) ++sort_width;
    limits[Budget::PlacementWork]+=32*batch+(192+4*sort_width)*reserved_particles+8;
  }
  // Native staging visits, coverage/response checks, and scalar copies are
  // work limits only. The backing reservations above are linear in source rows.
  const auto square_work=[&](Budget budget,std::uint64_t a,std::uint64_t b) {
    return reserve_extent(budget,64,reserve_extent(budget,a,b));
  };
  limits[Budget::CascadeWork] = square_work(Budget::CascadeWork,reserved_rows+1,reserved_rows+1);
  limits[Budget::TickWork] = add_extent(Budget::TickWork,
      square_work(Budget::TickWork,limits[Budget::CascadeCoverage],limits[Budget::LiveResponses]+1),
      512*(reserved_rows+1));
  // Composed roots use outer addresses even when there are no frame links.
  if (reserved_frames || composed_organizers) {
    std::uint64_t search_steps=1;
    for (auto width=reserved_frames;width;width>>=1) ++search_steps;
    const auto lookups=reserve_extent(Budget::TickWork,reserved_particles,maximum_frame_depth+1)+
        limits[Budget::CascadeCoverage];
    const auto visits=reserve_extent(Budget::TickWork,lookups,8*(search_steps+1));
    limits[Budget::TickWork]=add_extent(Budget::TickWork,limits[Budget::TickWork],
        add_extent(Budget::TickWork,visits,32*reserved_particles));
    if (composed_organizers) {
      const auto peer_walks=response==field::RetainedResponse::CohesionAndSeparation ? 2 : 1;
      const auto sources = limits[Budget::CascadeReferences];
      // Field preparation sizes its working unit before reducing the sources.
      const auto differences=add_extent(Budget::TickWork,2*sources,
          reserve_extent(Budget::TickWork,limits[Budget::LiveResponses],peer_walks));
      const auto connector_lookups=reserve_extent(Budget::TickWork,differences,
          2*(maximum_frame_depth+1));
      const auto connector_work=reserve_extent(Budget::TickWork,connector_lookups,8*search_steps);
      limits[Budget::TickWork]=add_extent(Budget::TickWork,limits[Budget::TickWork],connector_work);

      const auto particle_rows = std::max<std::uint64_t>(reserved_particles, 1);
      const auto frame_rows = std::max<std::uint64_t>(reserved_frames, 1);
      std::uint64_t outer_steps = 1;
      for (auto width = particle_rows; width; width >>= 1) ++outer_steps;
      const auto spatial_work = reserve_extent(Budget::TickWork, differences, 32 * outer_steps);
      // Copy per-particle extents, local keys, outer keys and XYZ residuals.
      const auto address_copies = 5 * particle_rows + frame_rows + 1;
      const auto extent_work = 32 * (reserved_particles + reserved_frames) +
          8 * (limits[Budget::CascadeNodes] + sources);
      limits[Budget::TickWork] = add_extent(Budget::TickWork, limits[Budget::TickWork],
          add_extent(Budget::TickWork, spatial_work, address_copies + extent_work));
    }
  }
  const auto mode = composed_organizers ? field::PreparedHierarchyMode::ComposedObjects :
                                          field::PreparedHierarchyMode::IndependentFields;
  limits[Budget::ScratchBytes] = field::detail::PreparedStorage::required_scratch(
      limits,false,profile,mode,motion,profile.retained_float(),response) + 256*1024*1024;
  const auto command_limit = std::max(batch, commands);
  if (profile.retained_float() && command_limit > opening_commands) {
    // During growth, the previous and requested host arrays briefly coexist.
    limits[Budget::ScratchBytes] += field::detail::PreparedStorage::command_workspace_bytes(
        command_limit + (command_limit - std::max<std::uint64_t>(opening_commands, 1)));
  }
  const auto metadata_bytes = 2*1024*1024 + 2048*(reserved_rows+recipe.tools.size());
  PreparedStudySubmission request{std::move(source),std::move(primary.binding),
      field::PreparedCapacity(limits,profile,mode,motion,false,response),
      std::make_shared<detail::ReservationDomain>(
          detail::ReservationBudget{metadata_bytes,metadata_bytes})};
  request.path = path;
  request.opening_extent = opening_extent;
  request.editable_occurrences = alternate.has_value() || insertion_slots != 0;
  if (alternate) {
    request.lod_alternative=PreparedLodAlternative{std::move(parts),std::move(alternate->binding),
                                                  std::move(live_roots),*initial_exposure,initial_clones};
    request.lod_alternative->independent_edits=IndependentLodEdits::InsertAndRemove;
  }
  return request;
}
}
