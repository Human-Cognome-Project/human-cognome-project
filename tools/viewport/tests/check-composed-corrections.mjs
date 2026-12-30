import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {dirname, join} from 'node:path';
import {pointFrame, preferredMembers} from './check-composed-point-frame.mjs';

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
  const snapshot = pointFrame(event);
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
    assert.equal(event.source_occurrences.reduce((mass, row) => mass + BigInt(row.represented_mass), 0n), 4n);
    assert.equal(field(event).mass, 4);
  }
  const direct = new Map([[a, '2'], [b, '2']]);
  const summarized = new Map([[root, '4']]);
  const mean = (left, right) => left.map((value, i) => (value + right[i]) / 2);
  for (const event of [refolded, ticked]) {
    assert.deepEqual(exact(event), summarized);
    near(field(event).position, particle(event, root).position);
    assert.equal(particle(event, root).exact_mass, '4');
  }
  assert.deepEqual(exact(residual), new Map([[root, '2'], [a, '2']]));
  near(field(residual).position, mean(particle(residual, root).position, particle(residual, a).position));
  for (const event of [before, logical, childOnly]) {
    assert.deepEqual(exact(event), direct);
    near(field(event).position, mean(particle(event, a).position, particle(event, b).position));
  }
  assert.equal(before.source_occurrences.find(row => row.id === root).represented_mass, '0');
  assert.deepEqual(preferredMembers(before), new Map([[root, [[a,0,'2'], [b,1,'2']]]]));
  assert.deepEqual(preferredMembers(residual), new Map([[root, [[a,0,'2']]]]));
  assert.deepEqual(preferredMembers(refolded), new Map());
  assert.equal(logical.source_occurrences.some(row => row.id === root), false);
  assert.deepEqual(logical.live_occurrences, before.live_occurrences.filter(row => row.id !== root));
  assert(!residual.live_fields.some(row => !row.organizer &&
    row.object === particle(before, b).definition), 'folded slot cannot activate a comparison');
  const proposal = mean(particle(logical, a).position, particle(logical, b).position).map(Math.fround);
  const actual = particle(residual, root).position;
  const survivor = particle(logical, a).position;
  const distance = p => Math.hypot(...p.map((x,i) => x-survivor[i]));
  if (residual.observation.source.owner === 'composed_snode' && distance(proposal) < 0.25) {
    // The proposed centre intersects the survivor. Fit along one seed axis
    // to the first clear publication cell, retaining the other coordinates.
    assert.equal(native(residual, root).span_radius, 0.125);
    assert.equal(native(residual, a).span_radius, 0.125);
    assert.equal(actual.filter((x,i) => x === proposal[i]).length, 2);
    assert(distance(actual) >= 0.25 && distance(actual) < 0.2500002);
  } else assert.deepEqual(actual, proposal);
  assert.equal(childOnly.source_occurrences.some(row => row.id === root), false);
  assert.deepEqual(particle(childOnly, b).position, particle(residual, root).position);
  for (const event of [residual, childOnly]) {
    assert.deepEqual(native(event, a), native(before, a));
    assert.deepEqual(particle(event, a).position, particle(before, a).position);
  }
  assert.deepEqual(particle(refolded, root).position,
    mean(particle(childOnly, a).position, particle(childOnly, b).position).map(Math.fround));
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
  const root = identity.study + '/7';
  const a = root + '/0';
  const b = root + '/1';
  const first = a + '/0', second = a + '/1';
  const particle = (event, id) => event.observation.particles.find(row => row.id === id);
  const native = (event, id) => event.live_occurrences.find(row => row.id === id);
  const focal = before.observation.frame.focal_fields[0].value;
  const field = event => event.live_fields.find(row => row.kind === 2 && row.object === focal);
  const group = event => event.participation.filter(row => row.field_record === field(event).record);
  const shares = event => new Map(group(event).map(row => [row.occurrence, row.exact_count]));
  assert.notDeepEqual(particle(before, a).position, particle(before, b).position);
  for (const event of frames) {
    const left = event === partial ? [[a, '1'], [first, '1']] :
      event === full || event === fullTick ? [[first, '1'], [second, '1']] : [[a, '2']];
    assert.deepEqual(shares(event), new Map([...left, [b, '2']]));
    assert.equal(field(event).mass, 4);
  }
  const rootMembers = [[a,0,'2'], [b,1,'2']];
  assert.deepEqual(preferredMembers(partial), new Map([[root,rootMembers], [a, [[first,0,'1']]]]));
  assert.deepEqual(preferredMembers(full), new Map([[root,rootMembers], [a, [[first,0,'1'], [second,1,'1']]]]));
  assert.deepEqual(preferredMembers(folded), new Map([[root,rootMembers]]));
  for (const [old, next] of [[before, partial], [partial, full], [fullTick, folded]]) {
    assert.deepEqual(native(next, b), native(old, b));
    assert.deepEqual(particle(next, b).position, particle(old, b).position);
    if (next !== folded) near(field(next).position, field(old).position);
  }
  assert.deepEqual(native(partial, a), native(before, a));
  assert.deepEqual(particle(partial, a).position, particle(before, a).position);
  assert.equal(partial.source_occurrences.find(row => row.id === a).represented_mass, '1');
  assert.equal(particle(partial, a).exact_mass, '2');
  assert.equal(particle(partial, first).exact_mass, '1');
  assert.deepEqual(particle(partial, first).position, particle(before, a).position);
  assert.deepEqual(native(full, first), native(partial, first));
  assert.deepEqual(native(full, a), native(partial, a));
  assert.deepEqual(particle(full, a).position, particle(partial, a).position);
  assert.equal(particle(full, a).exact_mass, '2');
  assert.equal(full.source_occurrences.find(row => row.id === a).represented_mass, '0');
  assert.deepEqual(particle(full, second).position, particle(partial, a).position);
  assert.deepEqual(full.source_occurrences.find(row => row.id === second).parent,
    {id: a, ordinal: 1, exact_share: '1'});
  assert.notDeepEqual(particle(fullTick, first).position, particle(fullTick, second).position);
  assert.deepEqual(native(folded, a), native(fullTick, a));
  assert.deepEqual(particle(folded, a).position, particle(fullTick, a).position);
  assert.equal(particle(folded, a).exact_mass, '2');
  assert.deepEqual(foldedTick.observation.execution.body_records, folded.observation.execution.body_records);
  console.log('Verified the same-entry sibling, exact upper shares and persistent organizer through disclosure and refold.');
}
