#pragma once

#include "warm/values.h"
#include <array>
#include <map>
#include <stdexcept>
#include <string>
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
struct Input {
  warm::Bundle bundle;
  std::map<Id,XYZ> pose;
};
struct Response {
  std::string field;
  Count numerator, denominator;
  XYZ offset;
  bool self;
};
struct Body {
  XYZ xyz{}, carry{}, target{};
  bool evaluated{}, pending{};
  std::vector<Response> rows;
};
struct Point {
  XYZ xyz{};
  float mass{};
  std::map<Id,Count> sources;
};
struct State {
  std::map<Id,Body> bodies;
  std::map<std::string,Point> fields;
};
using Trace = std::vector<State>;
struct Schedule {
  int threads;
  bool all;
  std::vector<bool> advance;
  bool retry_second{};
};
void check_preserved(const State &before,const State &after);
Trace reference(const Input &, const Schedule &);
Trace direct(const Input &, const Schedule &);
void corrections(const Input &, int threads, float local, float expected);
}  // namespace comparison
