import assert from 'node:assert/strict';
import {readFileSync, readdirSync} from 'node:fs';
import {join} from 'node:path';
import {composedFieldKey, pointFrame} from './check-composed-point-frame.mjs';

const [directory] = process.argv.slice(2);
const receiver = join(directory, 'warm-only');
const events = path => readFileSync(path, 'utf8').trim().split('\n').map(line => JSON.parse(line));
const produced = events(join(directory, 'events.jsonl'));
const loaded = events(join(receiver, 'events.jsonl'));
assert.deepEqual(produced.map(event => event.command),
  ['catalogue_available','open','create','tick','save','expand','tick','save','expand','save','recipe_release']);
assert.deepEqual(loaded.map(event => event.command),
  ['catalogue_available','create','tick','load','load','load','tick','recipe_release']);
assert(produced.slice(1,-1).every(event => event.status === 'ok'));
for (const run of [produced, loaded]) {
  assert.equal(run.at(-1).acquisitions, 1);
  assert.equal(run.at(-1).releases, 1);
}
const [folded, expanded, rootParts] = produced.filter(event => event.command === 'save');
const [, fresh, tick, refused, restoredFolded, restoredRootParts, next] = loaded;
const study = folded.observation.capture.study;
const aggregate = study + '/7';
const expandedRoot = study + '/18446744073709551615';
for (const event of [...produced, ...loaded].filter(event => event.observation)) pointFrame(event);
const byId = (a,b) => a.id.localeCompare(b.id);
const compareState = (before, after) => {
  const original = before.observation;
  const restored = after.observation;
  assert.equal(after.status, 'ok');
  assert.equal(after.completed_tick, 0);
  assert.equal(after.saved_tick, before.completed_tick);
  assert.equal(restored.source.kind, 'retained_warm_to_active');
  assert.equal(restored.source.profile, 'retained-composed');
  assert.equal(restored.capture.study, study);
  assert.equal(restored.source.revision, original.source.revision);
  assert.equal(restored.numerics.profile, 'retained_f32');
  assert.deepEqual(restored.bindings, original.bindings);
  assert.deepEqual(restored.frame.reference, original.frame.reference);
  assert.deepEqual(after.source_occurrences, before.source_occurrences);
  const particles = observation => observation.particles.map(p =>
    ({id:p.id, definition:p.definition, exact_mass:p.exact_mass, binding:p.binding,
      position:p.position, exposure:p.exposure})).sort(byId);
  assert.deepEqual(particles(restored), particles(original));
  const participation = (event) => {
    const keys = new Map(event.live_fields.map(f => [f.record, composedFieldKey(f)]));
    return event.participation.map(r =>
      JSON.stringify([r.occurrence, keys.get(r.field_record), r.ordinal, r.exact_count, r.share])).sort();
  };
  assert.deepEqual(participation(after), participation(before));
  const oldFields = new Map(before.live_fields.map(f => [composedFieldKey(f),f]));
  assert.equal(after.live_fields.length, oldFields.size);
  for (const f of after.live_fields) {
    const prior = oldFields.get(composedFieldKey(f));
    assert.equal(f.mass, prior.mass);
    f.position.forEach((value, axis) =>
      assert(Math.abs(value-prior.position[axis]) <= 2e-7*Math.max(1,Math.abs(value),Math.abs(prior.position[axis]))));
  }
  assert.deepEqual(restored.frame.focal_fields.map(f => f.level_node),
    original.frame.focal_fields.map(f => f.level_node));
};
compareState(expanded, fresh);
compareState(folded, restoredFolded);
compareState(rootParts, restoredRootParts);
assert.equal(fresh.source_occurrences.length, 10);
assert.equal(fresh.live_occurrences.length, 10);
assert.equal(fresh.participation.length, 32);
const zeroResidual = ['/0/0', '/0/0/0/0', '/0/0/0/0/0'].map(path => expandedRoot+path);
assert.deepEqual(fresh.source_occurrences.filter(o => o.represented_mass === '0').map(o => o.id), zeroResidual);
for (const id of zeroResidual) {
  assert.equal(fresh.observation.particles.find(p => p.id === id).exact_mass, '18014398509481986');
  assert.equal(fresh.live_fields.filter(f => f.organizer === id).length, 1);
}
assert.equal(fresh.observation.particles.find(p => p.id === aggregate).exposure, 'aggregate');
assert.equal(restoredRootParts.observation.particles.find(p => p.id === aggregate).exposure, 'parts');

assert.equal(tick.status, 'ok');
assert.equal(next.status, 'ok');
assert.equal(tick.completed_tick, 1);
assert.equal(next.completed_tick, 1);
for (const [before, after] of [[fresh, tick], [restoredRootParts, next]]) {
  assert.deepEqual(after.live_occurrences, before.live_occurrences);
  assert.deepEqual(after.participation, before.participation);
}
assert.equal(refused.status, 'invalid_input');
assert.match(refused.message, /truncated packed checkpoint/);
assert.equal(refused.completed_tick, tick.completed_tick);
for (const key of ['observation','source_occurrences','live_occurrences','live_fields','participation'])
  assert.deepEqual(refused[key], tick[key]);
assert.equal(restoredFolded.observation.capture.session, fresh.observation.capture.session);
assert.notEqual(restoredFolded.observation.capture.generation, fresh.observation.capture.generation);
assert.notEqual(restoredRootParts.observation.capture.generation, restoredFolded.observation.capture.generation);

function header(name) {
  const bytes = readFileSync(join(directory, name));
  assert.equal(bytes.toString('ascii',0,8), 'HCPCHK5\n');
  return JSON.parse(bytes.toString('utf8',12,12+bytes.readUInt32LE(8)));
}
const headers = ['folded.v5','expanded.v5','root-parts.v5'].map(header);
assert.equal(new Set(headers.map(h => h.template_sha256)).size, 1);
assert(headers.every(h => h.exposure === 'explicit' && h.precision === 'fp32'));
assert.deepEqual(headers.map(h => h.rows), [2,10,10]);
assert.deepEqual(headers.map(h => h.parts_rows), [0,9,10]);
assert.notEqual(headers[1].bindings_sha256, headers[2].bindings_sha256);
assert(!readdirSync(receiver).some(name => name.endsWith('.recovery')));
console.log('Verified composed V5 warm-only startup, zero-residual genealogy, exact XYZ, refusal/retry and the next FP32 tick.');
