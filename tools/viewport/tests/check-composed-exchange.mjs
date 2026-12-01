import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {parseSnapshot} from '../model.mjs';

const events = readFileSync(process.argv[2], 'utf8').trim().split('\n').map(line => JSON.parse(line));
assert.deepEqual(events.map(event => event.command), [
  'catalogue_available', 'open', 'create', 'tick', 'expand', 'expand', 'tick',
  'expand', 'tick', 'refold', 'tick', 'refold', 'expand', 'tick', 'recipe_release',
]);
const [, opened, created, firstTick, refused, partial, partialTick, full,
  fullTick, folded, foldedTick, unchanged, reopened, lastTick, released] = events;
assert.equal(opened.status, 'ok');
assert.equal(created.actual_backend, 'native_cpu');
assert.equal(released.acquisitions, 1);
assert.equal(released.releases, 1);

const initial = created.observation.capture;
const root = initial.study + '/18446744073709551615';
const other = initial.study + '/7';
const middle = root + '/0/0/0/0/0';
const share = 9007199254740993n;
const mass = units => String(BigInt(units) * share);
const object = suffix => '00000000-0000-0000-0000-000000000000/00.00.00.00.' + suffix;
const particle = (event, id) => event.observation.particles.find(row => row.id === id);
const occurrence = (event, id) => event.source_occurrences.find(row => row.id === id);
const claim = (event, id) => {
  const {context, incarnation, address, record} = event.live_occurrences.find(row => row.id === id);
  return {context, incarnation, address, record};
};
const originalClaim = claim(created, other);
const originalRoot = occurrence(created, root);
assert.equal(occurrence(created, other).revision, originalRoot.revision);
assert.equal(occurrence(created, other).definition, originalRoot.definition);

const frames = events.filter(event => event.observation);
assert.deepEqual(frames.map(event => event.completed_tick), [0, 1, 1, 1, 2, 2, 3, 3, 4, 4, 4, 5]);
const successfulExchanges = [partial, full, folded, reopened];
let generation = created.generation;
for (const event of frames) {
  const snapshot = parseSnapshot(JSON.stringify(event.observation));
  const {session, study, generation: handleGeneration} = snapshot.capture;
  assert.deepEqual({session, study, handleGeneration},
    {session: initial.session, study: initial.study, handleGeneration: initial.generation});
  assert.equal(snapshot.source.kind, 'retained_warm_to_active');
  assert.equal(snapshot.source.revision, created.observation.source.revision);
  assert.equal(snapshot.numerics.profile, 'retained_f32');
  assert.equal(snapshot.numerics.storage_bits, 32);
  if (successfulExchanges.includes(event)) {
    generation++;
    assert.equal(event.native_claims.sampled, true);
  }
  assert.equal(event.generation, generation);
  assert.equal(event.status, event === refused ? 'invalid_input' : event === unchanged ? 'no_change' : 'ok');
  assert.deepEqual(claim(event, other), originalClaim);
  assert.deepEqual(claim(event, root), claim(created, root));
  assert.equal(particle(event, other).exposure, 'aggregate');
  assert.equal(particle(event, other).exact_mass, mass(8));
  assert.deepEqual(occurrence(event, other), occurrence(created, other));
}
for (const [before, after] of [[firstTick, refused], [foldedTick, unchanged]]) {
  assert.equal(after.native_claims.sampled, false);
  for (const key of ['observation', 'source_occurrences', 'participation', 'live_occurrences', 'live_fields'])
    assert.deepEqual(after[key], before[key]);
}
for (const [before, after] of [[firstTick, partial], [partialTick, full],
  [fullTick, folded], [foldedTick, reopened]]) {
  assert.deepEqual(particle(after, other).position, particle(before, other).position);
  const velocity = event => event.live_occurrences.find(row => row.id === other).velocity;
  assert.deepEqual(velocity(after), velocity(before));
  assert.equal(after.completed_tick, before.completed_tick);
}

function checkExposure(event, exposure) {
  const expanded = exposure !== 'folded';
  const children = exposure === 'full';
  const sources = new Map(event.source_occurrences.map(row => [row.id, row]));
  assert.equal(sources.size, children ? 10 : expanded ? 8 : 2);
  assert.equal(event.live_occurrences.length, children ? 7 : expanded ? 6 : 2);
  assert.deepEqual(sources.get(root), originalRoot);
  assert.equal(particle(event, root).exposure, expanded ? 'parts' : 'aggregate');
  assert.equal(particle(event, root).exact_mass, mass(8));
  for (const p of event.observation.particles) {
    assert.equal(p.exact_mass, sources.get(p.id).represented_mass);
    assert.equal(p.exposure, expanded && p.id !== other ? 'parts' : 'aggregate');
  }
  if (expanded) {
    assert.deepEqual(sources.get(root + '/0').parent, {id: root, ordinal: 0, exact_share: mass(4)});
    assert.deepEqual(sources.get(root + '/1').parent, {id: root, ordinal: 1, exact_share: mass(4)});
    assert.equal(sources.get(root + '/1').revision, sources.get(root + '/0').revision);
    assert.equal(sources.get(root + '/0/0').represented_mass, '0');
    assert.equal(sources.get(root + '/0/0/0/0').represented_mass, '0');
    assert.equal(sources.get(middle).represented_mass, children ? '0' : mass(2));
    assert.deepEqual(sources.get(middle).parent,
      {id: root + '/0/0/0/0', ordinal: 0, exact_share: mass(2)});
    assert.equal(sources.get(middle).units, 47.25);
  }
  if (children) {
    for (const ordinal of [0, 1]) {
      const leaf = sources.get(middle + '/' + ordinal);
      assert.deepEqual(leaf.parent, {id: middle, ordinal, exact_share: mass(1)});
      assert.equal(leaf.level_node, 3);
      assert.equal(leaf.units, 47.25);
    }
  }

  const fields = new Map(event.live_fields.map(row => [row.record, row]));
  const totals = new Map(), memberships = new Map();
  const identities = new Set();
  for (const edge of event.participation) {
    const field = fields.get(edge.field_record);
    const key = [edge.occurrence, edge.field_record, edge.ordinal].join(':');
    assert(!identities.has(key));
    identities.add(key);
    const count = BigInt(edge.exact_count);
    assert(count > 0n && count <= BigInt(particle(event, edge.occurrence).exact_mass));
    assert.equal(edge.share, Math.fround(Number(count) / Number(particle(event, edge.occurrence).exact_mass)));
    totals.set(field.record, (totals.get(field.record) ?? 0n) + count);
    if (field.kind === 2 && field.level_node === 3 &&
        [object('ZA'), object('ZB')].includes(field.object)) {
      const shares = memberships.get(field.object) ?? new Map();
      shares.set(edge.occurrence, edge.exact_count);
      memberships.set(field.object, shares);
    }
    if (edge.occurrence === root + '/0' && field.kind === 1) {
      assert.equal(edge.ordinal, 1);
      assert.equal(edge.exact_count, mass(2));
    }
  }
  assert.equal(fields.size, expanded ? 16 : 3);
  assert.equal(identities.size, children ? 28 : expanded ? 24 : 8);
  for (const [record, row] of fields) assert.equal(row.mass, Math.fround(Number(totals.get(record))));
  for (const group of ['ZA', 'ZB']) {
    const expected = children ? new Map([[middle + '/0', mass(1)], [middle + '/1', mass(1)]])
      : expanded ? new Map([[middle, mass(2)]]) : undefined;
    assert.deepEqual(memberships.get(object(group)), expected);
  }
  const focus = event.observation.frame.focal_fields;
  assert.deepEqual(focus.map(field => field.level_node), expanded ? [0, 1, 3, 5] : [0]);
  assert(focus.every(field => field.value === object('Z8')));
  assert.deepEqual(focus.map(field => field.mass), (expanded ? [16, 4, 2, 4] : [16])
    .map(units => Math.fround(Number(mass(units)))));
}
for (const event of [created, firstTick, refused, folded, foldedTick, unchanged])
  checkExposure(event, 'folded');
for (const event of [partial, partialTick]) checkExposure(event, 'partial');
for (const event of [full, fullTick, reopened, lastTick]) checkExposure(event, 'full');
for (const ordinal of [0, 1])
  assert.deepEqual(particle(full, middle + '/' + ordinal).position, particle(partialTick, middle).position);
for (const [before, after] of [[created, firstTick], [partial, partialTick],
  [full, fullTick], [folded, foldedTick], [reopened, lastTick]]) {
  assert.deepEqual(after.observation.execution.body_records, before.observation.execution.body_records);
  assert(after.last_success && after.ticks === 1);
  assert.deepEqual(after.participation, before.participation);
}
console.log('Verified one native FP32 study across partial and full per-entry expansion, refold, re-expansion and ordinary ticks.');
