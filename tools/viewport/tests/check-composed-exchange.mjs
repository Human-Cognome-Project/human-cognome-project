import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {pointFrame, preferredMembers} from './check-composed-point-frame.mjs';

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
const branch = Array.from({length: 7}, (_, depth) => root + '/0'.repeat(depth));
const middle = branch[5];
const sibling = root + '/1';
const secondLeaf = middle + '/1';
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
  const snapshot = pointFrame(event);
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
  for (const id of [root, other])
    assert.deepEqual(particle(after, id).position, particle(before, id).position);
  assert.equal(after.completed_tick, before.completed_tick);
}

function checkExposure(event, exposure) {
  const expanded = exposure !== 'folded';
  const children = exposure === 'full';
  const sources = new Map(event.source_occurrences.map(row => [row.id, row]));
  const expectedMasses = new Map([[root, [8,8]], [other, [8,8]]]);
  if (expanded) {
    expectedMasses.set(sibling, [4,4]);
    [[2,4], [0,2], [2,2], [0,2], [children ? 0 : 2,2]].forEach((pair, index) =>
      expectedMasses.set(branch[index+1], pair));
  }
  if (children) {
    expectedMasses.set(branch[6], [1,1]);
    expectedMasses.set(secondLeaf, [1,1]);
  }
  assert.deepEqual(new Map([...sources].map(([id, source]) => [id, [source.represented_mass, source.exact_mass]])),
    new Map([...expectedMasses].map(([id, pair]) => [id, pair.map(mass)])));
  assert.deepEqual(sources.get(root), originalRoot);
  assert.equal(particle(event, root).exposure, expanded ? 'parts' : 'aggregate');
  assert.equal(particle(event, root).exact_mass, mass(8));
  for (const p of event.observation.particles) {
    assert.equal(p.exposure, expanded && p.id !== other ? 'parts' : 'aggregate');
  }
  if (expanded) {
    assert.deepEqual(sources.get(root + '/0').parent, {id: root, ordinal: 0, exact_share: mass(4)});
    assert.deepEqual(sources.get(root + '/1').parent, {id: root, ordinal: 1, exact_share: mass(4)});
    assert.equal(sources.get(root + '/1').revision, sources.get(root + '/0').revision);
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
  const group = (suffix, level) => {
    const record = event.live_fields.find(f => f.kind === 2 && f.level_node === level &&
      f.object === object(suffix))?.record;
    return new Map(event.participation.filter(row => row.field_record === record)
      .map(row => [row.occurrence, row.exact_count]));
  };
  const ordered = event.participation.filter(row => {
    const field = fields.get(row.field_record);
    return row.occurrence === other && field.kind === 1 && field.object === object('Z2');
  });
  assert.deepEqual(ordered.map(row => [row.ordinal, row.exact_count]),
    expanded ? [[0, mass(4)], [1, mass(4)]] : []);
  const preferred = new Map();
  if (expanded) {
    preferred.set(root, [[branch[1],0,mass(4)], [sibling,1,mass(4)]]);
    for (let i=1; i<5; i++) preferred.set(branch[i], [[branch[i+1],0,mass(2)]]);
  }
  if (children) preferred.set(middle, [[branch[6],0,mass(1)], [secondLeaf,1,mass(1)]]);
  assert.deepEqual(preferredMembers(event), preferred);
  assert.equal(fields.size, children ? 15 : expanded ? 14 : 2);
  assert.equal(event.participation.length, children ? 36 : expanded ? 30 : 4);
  const detail = children ? [[branch[6], mass(1)], [secondLeaf, mass(1)]] : [[middle, mass(2)]];
  const active = [[other, mass(2)], ...detail];
  assert.deepEqual(group('ZA', 3), new Map(expanded && !children ? active : []));
  assert.deepEqual(group('Z9', 3), new Map(children ? active : []));
  assert.deepEqual(group('ZB', 3), new Map(expanded ? active : []));
  assert.deepEqual(group('Z8', 0), new Map([[other, mass(8)], ...(expanded ?
    [[branch[1], mass(2)], [sibling, mass(4)], ...detail] : [[root, mass(8)]])]));
  const focus = event.observation.frame.focal_fields;
  assert.deepEqual(focus.map(field => field.level_node), [0]);
  assert.equal(focus[0].value, object('Z8'));
  assert.equal(focus[0].mass, Math.fround(Number(mass(16))));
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
