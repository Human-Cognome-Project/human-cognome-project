#pragma once

#include "warm/values.h"
#include "cost.h"
#include <array>
#include <map>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace comparison {
using Id = warm::OccurrenceId;
using XYZ = std::array<float,3>;
using Count = std::uint64_t;
inline void require(bool ok, const std::string &message) {
  if (!ok) throw std::runtime_error(message);
}
inline std::string name(const Id &id) {
  auto s = std::to_string(id.entry);
  for (auto k : id.path) s += "/" + std::to_string(k);
  return s;
}
// Ordinary use has an empty name. Pin text alone cannot distinguish a
// definition from its membership group, or repeated organizers of that pin.
inline std::string identity(warm::FieldKind kind,const std::string &pin,
                            const std::string &use={},const std::string &owner={}) {
  using K=warm::FieldKind;
  std::string role=kind==K::Membership ? "membership/" :
                   kind==K::ParentValue ? "ordinal/" : "definition/";
  if (!use.empty()) role+="use/"+std::to_string(use.size())+"/"+use+"/";
  if (!owner.empty()) role+="owner/"+owner+"/";
  return role+pin;
}
inline std::string membership(const warm::ObjectKey &pin) {
  return identity(warm::FieldKind::Membership,warm::key(pin));
}
inline std::string pair_key(const Id &a,const Id &b) {
  return "pair/"+name(a)+"/to/"+name(b);
}
struct Input {
  warm::Bundle bundle;
  std::map<Id,XYZ> pose;
  std::vector<float> spans;
};
struct Response {
  std::string field;
  Count numerator, denominator;
  XYZ offset;
  bool self;
  bool contextual{};
  XYZ pair_target{};
};
struct Body {
  XYZ xyz{}, carry{}, target{};
  bool evaluated{}, pending{};
  std::vector<Response> rows;
  float divisor{};
};
using Source = std::tuple<Id,unsigned,Count>;
struct Point {
  XYZ xyz{};
  float mass{};
  std::map<Id,Count> sources;
  std::vector<Source> ordered;
  bool dirty{};
  bool scattered{};
};
struct State {
  std::map<Id,Body> bodies;
  std::map<std::string,Point> fields;
  std::map<Id,XYZ> saved;
  std::map<Id,Count> bodies_claimed;
  std::map<std::string,Count> fields_claimed;
  Count generation{},tick{};
};
using Trace = std::vector<State>;
struct Schedule {
  int threads;
  bool all;
  std::vector<bool> advance;
  bool retry_second{};
  bool refuse_pair{};
};
void check_preserved(const State &before,const State &after);
Trace exercise(const std::string &,const Input &,int,const std::vector<bool> &);
using Paths=std::vector<warm::OccurrencePath>;
enum class Outcome { Applied, Unchanged, Incomplete, Overflow };
enum class Roster { Keep, Remove, Add };
struct Action {
  std::string label;
  Paths paths{};
  Outcome expected{Outcome::Applied};
  std::map<Id,float> inject{};
  bool tick{};
  Roster roster{};
  Count entry{}; // zero selects the fixture's first entry
};
struct Study {
  Input input;
  std::vector<Action> actions;
  bool fresh{};
  bool grow{};
};
Input fixture(bool,bool);
Input role_input();
void compare(const Trace &,const Trace &,std::size_t,bool);
void live(int);
void reuse(int,bool);
Trace direct_live(const Study &,int,bool,bool);
void phase_two(const std::string &,int);
Trace reference(const Input &, const Schedule &,const Study *study=nullptr);
Trace direct(const Input &, const Schedule &);
void corrections(const Input &, int threads, float local, float expected);
}  // namespace comparison
