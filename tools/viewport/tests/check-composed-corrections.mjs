import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {dirname, join} from 'node:path';
import {parseSnapshot} from '../model.mjs';

const [mode, path] = process.argv.slice(2);
const events = readFileSync(path, 'utf8').trim().split('\n').map(line => JSON.parse(line));
assert.equal(events[0].command, 'catalogue_available');
assert.equal(events[1].command, 'open');
assert.equal(events[1].status, 'ok');
const release = events.at(-1);
assert.equal(release.command, 'recipe_release');
assert.equal(release.acquisitions, 1);
assert.equal(release.releases, 1);
const frames = events.slice(2, -1);
const identity = frames[0].observation.capture;
const near = (actual, expected) => actual.forEach((value, axis) =>
  assert(Math.abs(value - expected[axis]) <= 2e-7 * Math.max(1, Math.abs(value), Math.abs(expected[axis]))));
for (const event of frames) {
  const snapshot = parseSnapshot(JSON.stringify(event.observation));
  if (mode !== 'composed-cover') assert.equal(event.status, 'ok');
  assert.equal(snapshot.source.kind, 'retained_warm_to_active');
  assert.equal(snapshot.numerics.profile, 'retained_f32');
  assert.equal(snapshot.capture.study, identity.study);
  assert.equal(snapshot.capture.session, identity.session);
  assert.equal(snapshot.capture.generation, identity.generation);
}

if (mode === 'composed-sparse') {
  assert.deepEqual(frames.map(event => event.command), ['create', 'tick']);
  assert.deepEqual(frames.map(event => event.completed_tick), [0, 1]);
  const [created, ticked] = frames;
  assert.equal(created.capacities.particles, 1024);
  assert.equal(created.capacities.fields, 2048);
  assert.equal(created.capacities.participation, 2048);
  for (const event of frames) {
    assert.equal(event.live_occurrences.length, 1024);
    assert.equal(event.live_fields.length, 2048);
    assert.equal(event.participation.length, 2048);
    const membership = new Set(event.live_fields.filter(field => field.kind === 2).map(field => field.record));
    assert.equal(membership.size, 1024);
    const rows = event.participation.filter(row => membership.has(row.field_record));
    assert.equal(new Set(rows.map(row => row.field_record)).size, 1024);
    assert.equal(new Set(rows.map(row => row.occurrence)).size, 1024);
    assert(rows.every(row => row.exact_count === '1' && row.share === 1));
    assert(event.observation.particles.every(row => row.exposure === 'aggregate' && row.exact_mass === '1'));
  }
  assert.deepEqual(ticked.observation.execution.body_records, created.observation.execution.body_records);
  console.log('Verified ordinary open and tick with 1,024 folded roots and 2,048 reachable participation rows.');
} else if (mode === 'composed-cover') {
  const incomplete = readFileSync(join(dirname(path), 'incomplete-events.jsonl'), 'utf8')
    .trim().split('\n').map(line => JSON.parse(line));
  assert.deepEqual(incomplete.map(event => event.command),
    ['catalogue_available', 'open', 'create', 'recipe_release']);
  assert.equal(incomplete[1].status, 'ok');
  assert.equal(incomplete[2].status, 'invalid_input');
  assert.equal(incomplete[2].requested_roots, 1);
  assert.equal(incomplete[2].observation, undefined);
  assert.equal(incomplete[3].acquisitions, 1);
  assert.equal(incomplete[3].releases, 1);

  assert.deepEqual(frames.map(event => event.command),
    ['create', 'tick', 'expand', 'expand', 'expand', 'expand', 'expand', 'refold', 'tick']);
  assert.deepEqual(frames.map(event => event.completed_tick), [0, 1, 1, 1, 1, 1, 1, 1, 2]);
  assert.deepEqual(frames.map(event => event.generation), [1, 1, 1, 1, 2, 3, 4, 5, 5]);
  assert.deepEqual(frames.map(event => event.status),
    ['ok', 'ok', 'no_change', 'invalid_input', 'ok', 'ok', 'ok', 'ok', 'ok']);
  const [, before, unchanged, rejected, logical, residual, childOnly, refolded, ticked] = frames;
  const root = identity.study + '/7';
  const a = root + '/0', b = root + '/1';
  const particle = (event, id) => event.observation.particles.find(row => row.id === id);
  const native = (event, id) => event.live_occurrences.find(row => row.id === id);
  const common = before.live_fields.find(row => row.kind === 2 && row.mass === 4).object;
  const field = event => event.live_fields.find(row => row.kind === 2 && row.object === common);
  const exact = event => new Map(event.participation
    .filter(row => row.field_record === field(event).record)
    .map(row => [row.occurrence, row.exact_count]));
  for (const event of [unchanged, rejected]) {
    assert.equal(event.native_claims.sampled, false);
    for (const key of ['observation', 'source_occurrences', 'participation', 'live_occurrences', 'live_fields'])
      assert.deepEqual(event[key], before[key]);
  }
  assert.notDeepEqual(particle(before, a).position, particle(before, b).position);
  for (const event of frames) {
    assert.equal(event.observation.frame.focal_fields.length, 0);
    assert.equal(event.observation.particles.reduce((mass, row) => mass + BigInt(row.exact_mass), 0n), 4n);
    assert.equal(field(event).mass, 4);
  }
  for (const event of [logical, residual, childOnly, refolded])
    near(field(event).position, field(before).position);
  assert.deepEqual(exact(before), new Map([[a, '2'], [b, '2']]));
  assert.equal(logical.source_occurrences.some(row => row.id === root), false);
  assert.deepEqual(logical.live_occurrences, before.live_occurrences);
  assert.deepEqual(exact(logical), exact(before));
  assert.deepEqual(exact(residual), new Map([[root, '2'], [a, '2']]));
  const bParent = residual.live_fields.find(row => row.kind === 1 && row.object === particle(before, b).definition);
  const contribution = residual.participation.find(row => row.field_record === bParent.record && row.occurrence === root);
  assert.equal(contribution.ordinal, 1);
  assert.equal(contribution.exact_count, '2');
  assert.deepEqual(particle(residual, root).position, particle(before, b).position);
  assert.deepEqual(native(residual, root).velocity, native(before, b).velocity);
  assert.deepEqual(exact(childOnly), exact(before));
  assert.equal(childOnly.source_occurrences.some(row => row.id === root), false);
  assert.deepEqual(particle(childOnly, b).position, particle(before, b).position);
  for (const event of [residual, childOnly]) {
    assert.deepEqual(native(event, a), native(before, a));
    assert.deepEqual(particle(event, a).position, particle(before, a).position);
  }
  const mean = (left, right) => left.map((value, i) => (value + right[i]) / 2);
  near(particle(refolded, root).position, mean(particle(childOnly, a).position, particle(childOnly, b).position));
  near(native(refolded, root).velocity, mean(native(childOnly, a).velocity, native(childOnly, b).velocity));
  assert.deepEqual(exact(refolded), new Map([[root, '4']]));
  assert.deepEqual(exact(ticked), exact(refolded));
  assert.deepEqual(ticked.observation.execution.body_records, refolded.observation.execution.body_records);
  console.log('Verified refusal of a fresh incomplete Warm selection and live cover changes at one conceptual level.');
} else {
  assert.equal(mode, 'composed-branches');
  assert.deepEqual(frames.map(event => event.command),
    ['create', 'tick', 'expand', 'expand', 'tick', 'expand', 'tick']);
  assert.deepEqual(frames.map(event => event.completed_tick), [0, 1, 1, 1, 2, 2, 3]);
  assert.deepEqual(frames.map(event => event.generation), [1, 1, 2, 3, 3, 4, 4]);
  const [, before, partial, full, fullTick, folded, foldedTick] = frames;
  const a = identity.study + '/7/0';
  const b = identity.study + '/7/1';
  const first = a + '/0', second = a + '/1';
  const particle = (event, id) => event.observation.particles.find(row => row.id === id);
  const native = (event, id) => event.live_occurrences.find(row => row.id === id);
  const focal = before.observation.frame.focal_fields[0].value;
  const field = event => event.live_fields.find(row => row.kind === 2 && row.object === focal);
  const group = event => event.participation.filter(row => row.field_record === field(event).record);
  const shares = event => new Map(group(event).map(row => [row.occurrence, row.exact_count]));
  assert.notDeepEqual(particle(before, a).position, particle(before, b).position);
  assert.deepEqual(shares(before), new Map([[a, '2'], [b, '2']]));
  assert.deepEqual(shares(partial), new Map([[a, '1'], [first, '1'], [b, '2']]));
  assert.deepEqual(shares(full), new Map([[first, '1'], [second, '1'], [b, '2']]));
  assert.deepEqual(shares(folded), shares(before));
  assert.deepEqual(shares(foldedTick), shares(folded));
  for (const event of frames) assert.equal(field(event).mass, 4);
  for (const [old, next] of [[before, partial], [partial, full], [fullTick, folded]]) {
    assert.deepEqual(native(next, b), native(old, b));
    assert.deepEqual(particle(next, b).position, particle(old, b).position);
    near(field(next).position, field(old).position);
  }
  assert.deepEqual(native(partial, a), native(before, a));
  assert.deepEqual(particle(partial, a).position, particle(before, a).position);
  assert.equal(particle(partial, a).exact_mass, '1');
  assert.equal(particle(partial, first).exact_mass, '1');
  assert.deepEqual(particle(partial, first).position, particle(before, a).position);
  assert.deepEqual(native(full, first), native(partial, first));
  assert.equal(particle(full, a), undefined);
  assert.equal(full.source_occurrences.find(row => row.id === a).represented_mass, '0');
  assert.deepEqual(particle(full, second).position, particle(partial, a).position);
  assert.deepEqual(full.source_occurrences.find(row => row.id === second).parent,
    {id: a, ordinal: 1, exact_share: '1'});
  const mean = (left, right) => left.map((value, i) => (value + right[i]) / 2);
  assert.notDeepEqual(particle(fullTick, first).position, particle(fullTick, second).position);
  near(particle(folded, a).position, mean(particle(fullTick, first).position, particle(fullTick, second).position));
  near(native(folded, a).velocity, mean(native(fullTick, first).velocity, native(fullTick, second).velocity));
  assert.equal(particle(folded, a).exact_mass, '2');
  assert.deepEqual(foldedTick.observation.execution.body_records, folded.observation.execution.body_records);
  console.log('Verified the separated same-entry sibling, surviving positive residual and conserved branch centre through disclosure and refold.');
}
