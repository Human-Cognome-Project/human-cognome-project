#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "../../../common/reservation_allocator.h"

namespace taichi::lang {
class SNode;
}

// Host input values only. Including these does not load the engine or libpq.
namespace assembly {
template<class T> using InputTable = hcp::resources::SharedReservedVector<T>;
using InputText = std::basic_string<char,std::char_traits<char>,
    hcp::resources::SharedReservationAllocator<char>>;
struct Point {
  double x{0}, y{0}, z{0};
};
struct Sphere {
  Point centre;
  double radius{0};
};
enum class ScaleRole {
  Root,
  PrimaryStep,
  SecondaryCompression,
  NamingEquivalent
};
struct StudyNode {
  const taichi::lang::SNode *layout{nullptr};
  int parent{-1};
  ScaleRole role{ScaleRole::Root};
};
struct ScaleBinding {
  StudyNode node;
  double units{1};
};
struct ParentOccurrence {
  InputText value;
  std::uint32_t ordinal{0};
  std::uint64_t count{0};
};
struct Definition {
  InputText id;
  std::uint64_t mass{0};
  Point centroid;
  InputTable<Sphere> components;
  InputTable<ParentOccurrence> parents;
};
struct Occurrence {
  InputText id, definition;
  int slot{-1}, study_node{-1};
  Point position;
  // Node-local spatial units per tick-time unit, converted with position.
  Point velocity;
};
enum class Exposure { Aggregate, Parts };
struct Selection {
  InputText aggregate;
  InputTable<InputText> parts;
  Exposure exposure{Exposure::Aggregate};
};
struct Contact {
  InputText a, b;
};
// Explicit field names, encoded losslessly from ObjectKey by typed callers.
// Group anchors need no live Definition, geometry, slot or naming mass.
struct Membership {
  InputText occurrence, group;
};
enum class GroupKind { SiblingDefinition, ParentValue, Membership, PhysicalNeighbour };
// Other values index study-defined role names in the composed surface.
enum class FieldUse : std::size_t { Ordinary };
struct FocalField {
  GroupKind kind;
  InputText value;
};
struct StudyInput {
  int capacity{0};
  InputTable<StudyNode> nodes;
  InputTable<Definition> definitions;
  InputTable<Occurrence> occurrences;
  InputTable<Selection> selections;
  InputTable<Contact> contacts;
  InputTable<Membership> memberships;
  InputTable<FocalField> focal_fields;
};
// Operational structural handoff. Native preparation/admission will assign
// payload records and initialize numerical state; source projection cannot.
struct StructuralOccurrence {
  InputText id, definition;
  int study_node{-1};
};
struct StructuralStudyInput {
  InputTable<StudyNode> nodes;
  InputTable<Definition> definitions;
  InputTable<StructuralOccurrence> occurrences;
  InputTable<Selection> selections;
  InputTable<Contact> contacts;
  InputTable<Membership> memberships;
  InputTable<FocalField> focal_fields;
};
}  // namespace assembly
