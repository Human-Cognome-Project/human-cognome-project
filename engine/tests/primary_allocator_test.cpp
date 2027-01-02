// Allocation-only CPU comparison for #476. The live owner keeps one focus.
// Each invocation uses a fresh runtime. The parent is an independent axis.
#include "field/composed_kernels.h"
#include "taichi/rhi/common/host_memory_pool.h"
#include <chrono>
#include <unordered_set>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

using namespace taichi::lang;
using field::composed::Primary;

namespace {
using Clock = std::chrono::steady_clock;
using Kernel = engine::CompiledKernel;
enum Action { Fill, Release, Read };
enum Column { XY, Z, Changes, Published, Slot, Claim, Pending, Candidate, Columns };
constexpr int wave = 16384;
using Row = std::array<int, Columns>;

void require(bool condition, const char *message) {
  if (!condition) throw std::runtime_error(message);
}

// One cell per leaf group, four children per top prefix, then a 16,385th
// group under the last prefix. Keep the four endpoint bit patterns exact.
std::vector<Row> inputs() {
  std::vector<Row> rows(wave + 1);
  std::uint32_t prior = 0;
  for (int i = 0; i <= wave; ++i) {
    std::uint32_t cell = std::uint32_t(i) << 18;
    if (i == wave / 2 - 1 || i == wave - 1) cell |= 0x3ffff;
    if (i == wave) cell = 0xffffffc0;
    auto &row = rows[i];
    row[XY] = cell >> 10;
    row[Z] = cell & 1023;
    // First arrival in ascending order is last departure in reverse.
    for (int k = 0; k < Primary::levels; ++k)
      if (!i || ((cell ^ prior) >> (20 - 5 * k))) row[Changes] |= 1 << k;
    prior = cell;
  }
  return rows;
}

// Release walks backwards. Mark the last departure of every prefix
// independently of input order. 8191 is coprime to both wave sizes.
std::vector<Row> permuted(const std::vector<Row> &rows, int count) {
  std::vector<Row> order(count);
  std::array<std::unordered_set<std::uint32_t>, Primary::levels> seen;
  for (int i = 0; i < count; ++i) {
    auto &row = order[i];
    row = rows[(8191 * i + 17) % count];
    const auto cell = (std::uint32_t(row[XY]) << 10) | row[Z];
    row[Changes] = 0;
    for (int k = 0; k < Primary::levels; ++k)
      if (seen[k].insert(cell >> (20 - 5 * k)).second) row[Changes] |= 1 << k;
  }
  return order;
}

Kernel build(engine::Runtime &runtime, Primary &space, SNode *parent, Action action) {
  IRBuilder b;
  using V = Stmt *;
  std::vector<SNode *> explicit_nodes;
  if (parent) explicit_nodes.push_back(parent);
  for (auto &levels : {space.published, space.provisional})
    for (auto *node : levels) {
      explicit_nodes.push_back(node);
      if (node->parent->type == SNodeType::pointer) explicit_nodes.push_back(node->parent);
    }
  auto data = b.create_ndarray_arg_load({0}, PrimitiveType::i32, 1, 0);
  auto arg = [&](int j) { return b.create_arg_load({j}, PrimitiveType::i32, false, 0); };
  auto num = [&](int j) { return b.get_int32(j); };
  auto scope = arg(1), first = arg(2), count = arg(3);
  auto op = [&](SNode *node, std::vector<V> indices, SNodeOpType type) {
    if (parent) indices.push_back(scope);  // Axis 2 follows xy and z if present.
    auto p = b.create_global_ptr(node, indices);
    p->is_cell_access = true;
    return b.insert(Stmt::make_typed<SNodeOpStmt>(type, node, p));
  };
  auto outer = b.create_range_for(num(0), num(1), false, 2);
  {
    auto serial = b.get_loop_guard(outer);
    auto range = b.create_range_for(num(0), count, false, 2);
    auto loop = b.get_loop_guard(range);
    V t = b.get_loop_index(range);
    if (action == Release) t = b.create_sub(b.create_sub(count, num(1)), t);
    auto i = b.create_add(first, t);
    auto column = [&](int j) {
      return b.create_external_ptr(data, {b.create_add(b.create_mul(i, num(Columns)), num(j))});
    };
    auto xy = b.create_global_load(column(XY)), z = b.create_global_load(column(Z));
    auto flags = b.create_global_load(column(Changes));
    std::vector<std::vector<V>> keys{{b.create_shr(xy, num(10))}, {b.create_shr(xy, num(5))},
                                     {xy}, {xy, b.create_shr(z, num(5))}, {xy, z}};
    auto field = [&](SNode *node) {
      auto indices = keys.back();
      if (parent) indices.push_back(scope);
      return b.create_global_ptr(node, indices);
    };
    auto outer_pointer = [&](SNodeOpType type) {
      if (parent && parent->type == SNodeType::pointer) {
        auto guard = b.get_if_guard(b.create_if(b.create_cmp_eq(i, num(0))), true);
        op(parent, {}, type);
      }
    };
    if (action == Read) {
      auto save = [&](int j, V v) { b.create_global_store(column(j), v); };
      save(Published, op(space.mask, keys.back(), SNodeOpType::active_word));
      save(Slot, b.create_global_load(field(space.slot)));
      save(Claim, b.create_global_load(field(space.claim)));
      save(Pending, op(space.pending, keys.back(), SNodeOpType::active_word));
      save(Candidate, b.create_global_load(field(space.candidate)));
    } else {
      if (action == Fill) outer_pointer(SNodeOpType::activate);
      for (const auto &levels : {space.published, space.provisional}) {
        for (int step = 0; step < Primary::levels; ++step) {
          int k = action == Fill ? step : Primary::levels - 1 - step;
          auto changed = b.create_cmp_ne(b.create_and(flags, num(1 << k)), num(0));
          auto guard = b.get_if_guard(b.create_if(changed), true);
          auto node = levels[k];
          if (action == Fill) {
            op(node, keys[k], SNodeOpType::activate);
            if (k < 4) op(levels[k + 1]->parent, keys[k], SNodeOpType::activate);
          } else {
            if (k < 4) op(levels[k + 1]->parent, keys[k], SNodeOpType::deactivate);
            op(node, keys[k], SNodeOpType::deactivate);
          }
        }
      }
      if (action == Fill) {
        auto value = b.create_add(b.create_mul(scope, num(wave + 1)), i);
        b.create_global_store(field(space.slot), value);
        b.create_global_store(field(space.claim), b.create_add(value, num(1)));
        b.create_global_store(field(space.candidate), b.create_sub(num(0), value));
      } else outer_pointer(SNodeOpType::deactivate);
    }
  }
  auto integer = engine::Param::scalar(PrimitiveType::i32);
  return {runtime, "scope_" + std::to_string(space.slot->id) + "_" + std::to_string(action),
          b.extract_ir(), {engine::Param::array(PrimitiveType::i32), integer, integer, integer},
          engine::MathMode::Strict, engine::Optimization::Program, explicit_nodes};
}

struct Pair {
  Primary space;
  std::array<Kernel, 3> kernels;
  void compile(engine::Runtime &runtime, SNode *parent) {
    for (auto action : {Fill, Release, Read}) kernels[action] = build(runtime, space, parent, action);
  }
};

void storage(Program &program, std::vector<Pair> &pairs, SNode *parent, const char *stage) {
  auto &owner = *program.get_program_impl();
  std::uint64_t bytes[3]{}, pages = 0;
  int chunks[3]{}, pools = 0;
  auto inspect = [&](SNode *node) {
    ++pools;
    int j = 0;
    for (auto list : {ReservationList::Data, ReservationList::Free, ReservationList::Recycled}) {
      for (auto kind : {ReservationKind::ListPage, ReservationKind::ListChunk}) {
        for (int index = 0;; ++index) {
          auto r = owner.reservation_request(kind, node->id, list, index);
          if (r.status == ReservationStatus::Absent) break;
          require(r.status == ReservationStatus::Present, "missing reservation evidence");
          if (kind == ReservationKind::ListPage) pages += r.requested_bytes;
          else {
            ++chunks[j];
            bytes[j] += r.requested_bytes;
          }
        }
      }
      ++j;
    }
  };
  if (parent && parent->type == SNodeType::pointer) inspect(parent);
  for (auto &p : pairs)
    for (auto &levels : {p.space.published, p.space.provisional})
      for (int k = 1; k < Primary::levels; ++k) inspect(levels[k]->parent);
  std::printf("%s pools=%d data=%lu/%d free=%lu/%d recycled=%lu/%d pages=%lu\n",
              stage, pools, bytes[0], chunks[0], bytes[1], chunks[1], bytes[2], chunks[2], pages);
}
}  // namespace

int main(int argc, char **argv) {
  const std::string layout = argc > 1 ? argv[1] : "dense";
  const int scopes = argc > 2 ? std::stoi(argv[2]) : 2;
  const bool separate = layout == "separate";
  require((separate && (scopes == 1 || scopes == 2)) ||
              ((layout == "dense" || layout == "sparse") && (scopes == 2 || scopes == 100)),
          "expected separate 1|2 or dense|sparse 2|100");
  engine::InstanceSettings settings;
  settings.cpu_threads = 2;
  settings.read_environment = false;
  engine::Runtime runtime(settings);
  auto &program = runtime.program();
  auto root = std::make_unique<SNode>(0, SNodeType::root);
  SNode *parent = nullptr;
  if (!separate) parent = layout == "dense" ? &root->dense(Axis(2), scopes)
                                          : &root->pointer(Axis(2), scopes);
  std::vector<Pair> pairs(separate ? scopes : 1);
  // No fit roster. Include the native one-row sentinel bank in each scope.
  for (auto &p : pairs) p.space.allocate(parent ? *parent : *root, 1);
  const bool shuffle = argc == 4 && std::string(argv[3]) == "shuffled";
  require(argc <= 3 || (shuffle && scopes != 100), "expected shuffled with one or two scopes");
  if (layout == "sparse") parent->chunk_size = 1;
  auto *top = root.get();
  program.add_snode_tree(std::move(root), false);
  for (auto &p : pairs) p.compile(runtime, parent);
  const auto scope_bytes = parent ? parent->cell_size_bytes : top->cell_size_bytes / scopes;
  require(scope_bytes == 132144, "unexpected top tables or sentinel size");
  const int directory = pairs.front().space.published[1]->parent->chunk_size;
  std::printf("layout=%s scopes=%d directory=%d root=%zu scope=%zu\n", layout.c_str(), scopes,
              directory, top->cell_size_bytes, scope_bytes);
  auto rows = inputs();
  auto pair = [&](int scope) -> Pair & { return pairs[separate ? scope : 0]; };
  auto run = [&](Action action, int scope, int first, int count, bool vacant = false) {
    auto &kernel = pair(scope).kernels[action];
    auto ctx = kernel.make_context();
    ctx.set_arg_external_array_with_shape({0}, reinterpret_cast<uintptr_t>(rows.data()),
                                          rows.size() * sizeof(Row), {int(rows.size()) * Columns});
    ctx.set_arg_int({1}, scope);
    ctx.set_arg_int({2}, first);
    ctx.set_arg_int({3}, count);
    auto start = Clock::now();
    kernel.launch(ctx);
    runtime.synchronize();
    auto us = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
    if (action == Read) {
      for (int i = first; i < first + count; ++i) {
        const auto &row = rows[i];
        const int value = vacant ? 0 : scope * (wave + 1) + i;
        const auto bits = vacant ? 0u : 1u << (row[Z] % 32);
        require(std::uint32_t(row[Published]) == bits && std::uint32_t(row[Pending]) == bits,
                "wrong leaf occupancy");
        require(row[Slot] == value && row[Claim] == (vacant ? 0 : value + 1) &&
                    row[Candidate] == -value, "wrong slot, claim or candidate");
      }
    }
    return us;
  };
  for (int s = 0; s < int(pairs.size()); ++s)
    for (auto action : {Fill, Release, Read}) run(action, s, 0, 0);
  const auto initial = HostMemoryPool::get_instance().statistics();
  auto snapshot = [&](const char *stage) {
    const auto stats = HostMemoryPool::get_instance().statistics();
    std::printf("pool %s requested=%zu cursor=%zu reserved=%zu\n", stage,
                std::size_t(stats.requested_bytes - initial.requested_bytes),
                stats.cursor_bytes - initial.cursor_bytes, stats.reserved_bytes - initial.reserved_bytes);
    storage(program, pairs, parent, stage);
  };
  snapshot("empty");
  const double first = run(Fill, 0, 0, 1);
  run(Read, 0, 0, 1);
  snapshot("one");
  for (auto &levels : {pair(0).space.published, pair(0).space.provisional}) {
    for (int k = 1; k < Primary::levels; ++k) {
      auto node = levels[k]->parent;
      const auto r = program.get_program_impl()->reservation_request(
          ReservationKind::ListChunk, node->id, ReservationList::Data);
      const auto size = k == 4 ? 2048 : 512;
      require(r.status == ReservationStatus::Present &&
                  r.requested_bytes == size * node->cell_size_bytes, "wrong first chunk");
    }
  }
  if (scopes > 1) {
    run(Read, 1, 0, 1, true);
    run(Fill, 1, 0, 1);
    run(Read, 1, 0, 1);
    run(Read, 0, 0, 1);
    snapshot("two");
  }
  std::printf("first_us=%.3f\n", first);
  if (scopes == 100) {
    for (int s = 2; s < scopes; ++s) run(Fill, s, 0, 1);
    for (int s = 0; s < scopes; ++s) run(Read, s, 0, 1);
    snapshot("hundred");
    for (int s = 0; s < scopes; ++s) run(Release, s, 0, 1);
    for (int s = 0; s < scopes; ++s) run(Read, s, 0, 1, true);
  } else {
    const int other = scopes - 1;
    const int total = wave + (scopes == 1);
    const double grow = run(Fill, 0, 1, total - 1);
    run(Read, 0, 0, total);
    if (other) {
      run(Read, other, 0, 1);
      run(Read, other, 1, total - 1, true);
    }
    snapshot("grown");
    auto retire_all = [&](int scope, int count) {
      if (!shuffle) return run(Release, scope, 0, count);
      auto order = permuted(rows, count);
      rows.swap(order);
      const double elapsed = run(Release, scope, 0, count);
      rows.swap(order);
      return elapsed;
    };
    const double retire = retire_all(0, total);
    snapshot("retired");
    run(Read, 0, 0, total, true);
    if (other) run(Read, other, 0, 1);
    auto highwater = [&](SNode *mask) {
      return program.get_snode_num_dynamically_allocated(mask->parent);
    };
    auto &space = pair(other).space;
    auto pub = highwater(space.mask), temp = highwater(space.pending);
    const double refill = run(Fill, other, other, wave + 1 - other);
    run(Read, other, 0, wave + 1);
    if (other) run(Read, 0, 0, wave + 1, true);
    const auto added = separate && other ? std::size_t(wave) : 0;
    require(highwater(space.mask) == pub + added && highwater(space.pending) == temp + added,
            "unexpected leaf reuse");
    snapshot("refilled");
    const double release = retire_all(other, wave + 1);
    run(Read, other, 0, wave + 1, true);
    std::printf("grow_us=%.3f retire_us=%.3f refill_us=%.3f release_us=%.3f new_per_tree=%zu\n",
                grow, retire, refill, release, added);
  }
  snapshot("done");
  std::puts("verified masks, slots, claims and candidates");
}
