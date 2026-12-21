import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {composedFieldKey, pointFrame, preferredMembers} from './check-composed-point-frame.mjs';

const events = readFileSync(process.argv[2], 'utf8').trim().split('\n').map(line => JSON.parse(line));
assert.deepEqual(events.map(event => event.command), [
  'catalogue_available', 'open', 'create', 'tick', 'expand', 'tick',
  'expand', 'tick', 'refold', 'tick', 'recipe_release',
]);
assert.equal(events[0].catalogue.length, 2133);
assert.equal(events[1].status, 'ok');
assert.equal(events.at(-1).acquisitions, 1);
assert.equal(events.at(-1).releases, 1);

const frames = events.slice(2, -1);
const [created, folded, partial, partialTick, full, fullTick, refolded, finalTick] = frames;
const {study, session, generation} = created.observation.capture;
const root = study + '/465';
const character = root + '/0';
const c3 = character + '/0', ad = character + '/1';
const inBranch = id => id === root || id.startsWith(root + '/');
const address = object => object.split('/').at(-1);
const particle = (event, id) => event.observation.particles.find(row => row.id === id);
const record = (event, id) => event.live_occurrences.find(row => row.id === id);

assert.equal(created.capacities.particles, 7977);
assert.deepEqual(frames.map(event => event.completed_tick), [0, 1, 1, 2, 2, 3, 3, 4]);
assert.deepEqual(frames.map(event => event.generation), [1, 1, 2, 2, 3, 3, 4, 4]);
assert.deepEqual(frames.map(event => event.live_occurrences.length),
  [2133, 2133, 2135, 2135, 2136, 2136, 2133, 2133]);
const ledger = event => {
  const fields = new Map(event.live_fields.map(row => [row.record, composedFieldKey(row)]));
  return event.participation.map(row =>
    JSON.stringify([row.occurrence, fields.get(row.field_record), row.ordinal, row.exact_count])).sort();
};
for (const [before, after] of [[created, folded], [partial, partialTick], [full, fullTick],
  [refolded, finalTick], [folded, refolded]]) assert.deepEqual(ledger(after), ledger(before));
for (const event of frames) {
  pointFrame(event);
  assert.equal(event.status, 'ok');
  assert.equal(event.observation.numerics.profile, 'retained_f32');
  assert.equal(event.observation.source.kind, 'retained_warm_to_active');
  assert.equal(event.observation.capture.study, study);
  assert.equal(event.observation.capture.session, session);
  assert.equal(event.observation.capture.generation, generation);
}

const branchPaths = event => event.source_occurrences.filter(row => inBranch(row.id)).map(row =>
  [row.id, address(row.definition), row.level_node, row.units, row.represented_mass, row.parent]);
const letter = [root, '02.01.00.00.1Y', 1, 64];
const utf8Character = [character, '00.00.00.01.1l', 1, 64, '4', {id: root, ordinal: 0, exact_share: '4'}];
const firstByte = [c3, '00.00.00.00.49', 0, 1, '2', {id: character, ordinal: 0, exact_share: '2'}];
const secondByte = [ad, '00.00.00.00.3n', 0, 1, '2', {id: character, ordinal: 1, exact_share: '2'}];
assert.deepEqual(branchPaths(folded), [[...letter, '4', undefined]]);
assert.deepEqual(branchPaths(partial), [[...letter, '0', undefined], utf8Character, firstByte]);
assert.deepEqual(branchPaths(full), [[...letter, '0', undefined], utf8Character, firstByte, secondByte]);
assert.deepEqual(branchPaths(partialTick), branchPaths(partial));
assert.deepEqual(branchPaths(fullTick), branchPaths(full));
assert.deepEqual(branchPaths(refolded), branchPaths(folded));
assert.deepEqual(branchPaths(finalTick), branchPaths(folded));

for (const [before, after] of [[folded, partial], [partialTick, full], [fullTick, refolded]]) {
  const other = rows => rows.filter(row => !inBranch(row.id));
  for (const [prior, next] of [
    [other(before.observation.particles), other(after.observation.particles)],
    [other(before.live_occurrences), other(after.live_occurrences)],
    [other(before.source_occurrences), other(after.source_occurrences)],
  ]) {
    assert.equal(next.length, prior.length);
    for (const [i, row] of prior.entries()) assert.deepEqual(next[i], row);
  }
  assert.deepEqual(record(after, root), record(before, root));
  assert.deepEqual(particle(after, root).position, particle(before, root).position);
  assert.equal(particle(after, root).exact_mass, '4');
}
assert.deepEqual(particle(partial, character).position, particle(folded, root).position);
assert.deepEqual(particle(partial, c3).position, particle(folded, root).position);
assert.deepEqual(record(full, c3), record(partialTick, c3));
assert.deepEqual(particle(full, c3).position, particle(partialTick, c3).position);
assert.deepEqual(particle(full, ad).position, particle(partialTick, character).position);
assert.deepEqual(preferredMembers(partial), new Map([[root, [[character,0,'4']]], [character, [[c3,0,'2']]]]));
assert.deepEqual(preferredMembers(full),
  new Map([[root, [[character,0,'4']]], [character, [[c3,0,'2'], [ad,1,'2']]]]));
assert.deepEqual(preferredMembers(refolded), new Map());

const frenchAlphabet = event => {
  const fields = event.live_fields.filter(row => row.kind === 2 && address(row.object) === '02.01.00.00.01');
  assert.equal(fields.length, 1);
  const rows = event.participation.filter(row => row.field_record === fields[0].record);
  assert.equal(rows.reduce((sum, row) => sum + BigInt(row.exact_count), 0n), 408n);
  return rows.filter(row => inBranch(row.occurrence)).map(row => [row.occurrence, row.exact_count]);
};
assert.deepEqual(frenchAlphabet(folded), [[root, '4']]);
assert.deepEqual(frenchAlphabet(partial), [[character, '2'], [c3, '2']]);
assert.deepEqual(frenchAlphabet(full), [[c3, '2'], [ad, '2']]);
assert.deepEqual(frenchAlphabet(refolded), [[root, '4']]);
console.log('Verified full Warm v3 catalogue admission, four FP32 ticks, exact French í shares and unchanged unrelated claims through exchange.');
