import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {readFileSync, readdirSync} from 'node:fs';
import {dirname, join} from 'node:path';
import {composedFieldKey} from './check-composed-point-frame.mjs';

const [checkpoint, producerPath, receiverPath, saveIndex = '0'] = process.argv.slice(2);
const events = file => readFileSync(file, 'utf8').trim().split('\n').map(line => JSON.parse(line));
const produced = events(producerPath);
const loaded = events(receiverPath);
const producer = produced.filter(event => event.command === 'save')[Number(saveIndex)];
const restored = loaded.find(event => event.command === 'create');
const ticked = loaded.find(event => event.command === 'tick');
for (const event of [producer, restored, ticked]) assert.equal(event?.status, 'ok');
for (const run of [produced, loaded]) {
  assert.equal(run.at(-1).command, 'recipe_release');
  assert.equal(run.at(-1).acquisitions, 1);
  assert.equal(run.at(-1).releases, 1);
}

const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
const file = readFileSync(checkpoint);
assert.equal(file.toString('ascii', 0, 8), 'HCPCHK5\n');
const headerSize = file.readUInt32LE(8);
assert(headerSize > 0 && headerSize <= 4096);
const headerBytes = file.subarray(12, 12 + headerSize);
assert.equal(sha256(headerBytes), file.toString('ascii', 12 + headerSize, 76 + headerSize));
const header = JSON.parse(headerBytes);
assert.equal(header.version, 5);
assert.equal(header.exposure, 'explicit');
assert.equal(header.precision, 'fp32');
assert.equal(header.insertion_slots, 0);
assert.equal(header.clones, 0);
assert.equal(header.saved_tick, producer.completed_tick);
assert.equal(header.saved_tick, restored.saved_tick);
assert.equal(restored.completed_tick, 0);
assert.equal(restored.actual_backend, 'native_cpu');
assert.equal(ticked.completed_tick, 1);
assert.equal(ticked.ticks, 1);
assert.equal(ticked.observation.source.last_tick_dt, header.dt);

const manifestDir = dirname(checkpoint);
assert(!readdirSync(manifestDir).some(name => name.endsWith('.recovery')));
assert.match(header.template_sha256, /^[a-f0-9]{64}$/);
const manifestBytes = readFileSync(join(manifestDir, 'hcp-template-' + header.template_sha256 + '.json'));
assert.equal(sha256(manifestBytes), header.template_sha256);
const manifest = JSON.parse(manifestBytes);
assert.equal(manifest.schema, 'hcp.retained.shared-template');
assert.equal(manifest.version, 1);
assert.equal(manifest.rollup.recipe_version, 3);
assert.equal(manifest.rollup.memberships, 'represented-composition');
assert.deepEqual(manifest.catalogue, manifest.recipe);

const pointRecords = !Object.hasOwn(producer.observation.particles[0], 'radius');
const declaredReceivingMass = producer.source_occurrences.some(row => Object.hasOwn(row, 'exact_mass'));
const claims = event => event.live_occurrences.map(({id, context, incarnation, address, record}) =>
  ({id, context, incarnation, address, record}));
function unique(rows, key, description) {
  assert.equal(new Set(rows.map(row => row[key])).size, rows.length, 'duplicate ' + description);
}
const maxExactMass = (1n << 64n) - 1n;
function positiveExactMass(value) {
  return typeof value === 'string' && /^[1-9][0-9]{0,19}$/.test(value) && BigInt(value) <= maxExactMass;
}
for (const event of [producer, restored, ticked]) {
  const shot = event.observation;
  assert.equal(event.motion, 'direct_target');
  assert.equal(shot.source.motion, event.motion);
  assert.equal(shot.numerics.profile, 'retained_f32');
  assert.equal(shot.capture.study, header.study);
  assert.equal(shot.source.kind, 'retained_warm_to_active');
  assert.equal(shot.source.profile, 'retained-composed');
  assert.deepEqual({selection: shot.source.selection, revision: shot.source.revision}, manifest.recipe);
  assert.deepEqual({selection: shot.source.catalogue_selection, revision: shot.source.catalogue_revision},
    manifest.catalogue);
  assert.equal(shot.source.parameters.dt, header.dt);
  unique(event.live_occurrences, 'id', 'live occurrence ID');
  unique(event.live_occurrences, 'record', 'live occurrence record');
  unique(shot.particles, 'id', 'snapshot occurrence ID');
  unique(shot.particles, 'slot', 'snapshot occurrence slot');
  unique(shot.execution.body_records, 'record', 'execution body record');
  unique(event.source_occurrences, 'id', 'source occurrence ID');
  assert.equal(event.live_occurrences.length, header.rows, 'wrong live occurrence count');
  assert.equal(shot.particles.length, header.rows, 'wrong snapshot occurrence count');
  assert.equal(shot.execution.body_records.length, header.rows, 'wrong execution body record count');
  const particles = new Map(shot.particles.map(row => [row.id, row]));
  const records = new Map(shot.execution.body_records.map(row => [row.record, row]));
  const sources = new Map(event.source_occurrences.map(row => [row.id, row]));
  for (const row of event.live_occurrences) {
    const particle = particles.get(row.id);
    assert(particle, 'live occurrence is missing its snapshot particle');
    assert(Number.isInteger(row.record) && row.record >= 0, 'invalid live occurrence record');
    assert.equal(particle.slot, row.record);
    const source = sources.get(row.id);
    const sourceMass = declaredReceivingMass ? source?.exact_mass : source?.represented_mass;
    assert(positiveExactMass(particle.exact_mass), 'invalid snapshot exact mass');
    assert(positiveExactMass(sourceMass), 'invalid source receiving mass');
    const residual = source.represented_mass;
    assert((residual === '0' || positiveExactMass(residual)) &&
      BigInt(residual) <= BigInt(sourceMass), 'invalid source residual mass');
    assert.equal(particle.exact_mass, sourceMass);
    assert.deepEqual(records.get(row.record), {
      context: String(row.context), incarnation: String(row.incarnation), address: row.address, record: row.record,
    });
    assert.equal(Object.hasOwn(particle, 'radius'), !pointRecords);
    assert.equal(Object.hasOwn(particle, 'mass'), !pointRecords);
    if (pointRecords) {
      assert(!Object.hasOwn(row, 'velocity'), 'direct-target point claim carries velocity');
    } else {
      assert(Array.isArray(row.velocity) && row.velocity.length === 3 && row.velocity.every(Number.isFinite));
      if (event === restored) assert(row.velocity.every(value => value === 0));
    }
  }
}
assert.notEqual(restored.observation.capture.session, producer.observation.capture.session);
assert.equal(ticked.observation.capture.session, restored.observation.capture.session);
assert.equal(ticked.observation.capture.generation, restored.observation.capture.generation);
assert.deepEqual(ticked.source_occurrences, restored.source_occurrences);
assert.deepEqual(restored.observation.bindings, producer.observation.bindings);
assert.deepEqual(restored.observation.frame.reference, header.frame);
assert.deepEqual(producer.observation.frame.reference, header.frame);
assert.deepEqual(restored.source_occurrences, producer.source_occurrences);
assert.deepEqual(claims(ticked), claims(restored));

const payload = file.subarray(76 + headerSize);
assert.equal(sha256(payload), header.payload_sha256);
let cursor = 0;
const roles = ['root', 'primary_step', 'secondary_compression', 'naming_equivalent'];
const space = Array.from({length: header.space_rows}, () => {
  const row = [payload.readUInt32LE(cursor) - 1, roles[payload.readUInt8(cursor + 4)], payload.readDoubleLE(cursor + 5)];
  cursor += 13;
  return row;
});
assert.deepEqual(space, producer.observation.bindings.map(binding => [binding.parent, binding.role, binding.units]));

function selection(count) {
  return Array.from({length: count}, () => {
    const entry = payload.readBigUInt64LE(cursor).toString();
    const node = payload.readUInt32LE(cursor + 8);
    const depth = payload.readUInt32LE(cursor + 12);
    cursor += 16;
    assert(node < space.length && depth <= 32764);
    const path = Array.from({length: depth}, () => {
      const ordinal = payload.readUInt32LE(cursor);
      cursor += 4;
      return ordinal;
    });
    return [[header.study, entry, ...path].join('/'), node];
  });
}

const active = selection(header.rows);
const parts = selection(header.parts_rows);
const saved = new Map(producer.observation.particles.map(row => [row.id, row]));
const received = new Map(restored.observation.particles.map(row => [row.id, row]));
assert.equal(saved.size, header.rows);
assert.equal(received.size, header.rows);
assert.equal(new Set(active.map(([id]) => id)).size, header.rows);
for (const [id, node] of active) {
  const before = saved.get(id);
  const after = received.get(id);
  const xyz = [0, 4, 8].map(offset => payload.readFloatLE(cursor + offset));
  cursor += 12;
  assert.equal(before.binding, node);
  assert.equal(after.binding, node);
  assert.deepEqual(xyz, before.position);
  assert.deepEqual(after.position, xyz);
  for (const key of ['definition', 'exact_mass', 'level', 'exposure', 'aggregate'])
    assert.deepEqual(after[key], before[key]);
}
assert.equal(cursor, payload.length);

const partsRoots = new Set([...saved.values()].filter(body => body.exposure === 'parts').map(body => body.aggregate));
const expectedParts = producer.source_occurrences
  .filter(row => partsRoots.has(row.id.split('/').slice(0, 2).join('/')))
  .map(row => [row.id, row.node]);
assert.deepEqual(parts.map(row => JSON.stringify(row)).sort(), expectedParts.map(row => JSON.stringify(row)).sort());

function participation(event) {
  const fields = new Map(event.live_fields.map(row => [row.record, composedFieldKey(row)]));
  return event.participation.map(row => {
    assert(fields.has(row.field_record));
    return JSON.stringify([row.occurrence, fields.get(row.field_record), row.ordinal, row.exact_count, row.share]);
  }).sort();
}
assert.deepEqual(participation(restored), participation(producer));
assert.deepEqual(participation(ticked), participation(restored));
const oldFields = new Map(producer.live_fields.map(row => [composedFieldKey(row), row]));
assert.equal(restored.live_fields.length, oldFields.size);
for (const field of restored.live_fields) {
  const before = oldFields.get(composedFieldKey(field));
  assert.equal(field.mass, before.mass);
  field.position.forEach((value, axis) =>
    assert(Math.abs(value - before.position[axis]) <= 2e-7 * Math.max(1, Math.abs(value), Math.abs(before.position[axis]))));
}
console.log('Verified ' + header.rows + ' exact FP32 XYZ bindings, ' + parts.length + ' disclosure paths, ' +
    restored.participation.length + ' participation rows, exact Warm pins and the next tick.');
