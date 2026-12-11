import assert from 'node:assert/strict';
import {parseSnapshot} from '../model.mjs';

export const composedFieldKey = field =>
  JSON.stringify([field.kind, field.object, field.level_node, field.use ?? '', field.organizer ?? '']);

export function preferredMembers(event) {
  const fields = new Map(event.live_fields.filter(field => field.organizer)
    .map(field => [field.record, field.organizer]));
  const members = new Map([...fields.values()].map(owner => [owner, []]));
  assert.equal(members.size, fields.size, 'each organizer owns one preferred field');
  for (const row of event.participation) {
    const owner = fields.get(row.field_record);
    if (owner) members.get(owner).push([row.occurrence, row.ordinal, row.exact_count]);
  }
  for (const rows of members.values())
    rows.sort(([a, ordinalA], [b, ordinalB]) => a.localeCompare(b) || ordinalA-ordinalB);
  return members;
}

export function pointFrame(event) {
  const snapshot = parseSnapshot(JSON.stringify(event.observation));
  assert.equal(event.motion, 'direct_target');
  assert.equal(snapshot.source.motion, 'direct_target');
  const particles = new Map(snapshot.particles.map(row => [row.id, row]));
  const records = new Map(snapshot.execution.body_records.map(row => [row.record, row]));
  const sources = new Map(event.source_occurrences.map(row => [row.id, row]));
  assert.equal(sources.size, event.source_occurrences.length);
  assert.equal(sources.size, particles.size);
  assert.equal(event.live_occurrences.length, particles.size);
  assert.equal(new Set(event.live_occurrences.map(row => row.id)).size, particles.size);
  for (const body of event.live_occurrences) {
    assert(!Object.hasOwn(body, 'velocity'), 'direct-target claim carries velocity');
    const particle = particles.get(body.id);
    const record = records.get(body.record);
    const source = sources.get(body.id);
    assert.equal(particle.slot, body.record);
    assert(!Object.hasOwn(particle, 'radius') && !Object.hasOwn(particle, 'mass'));
    assert.deepEqual(record, {
      context: String(body.context), incarnation: String(body.incarnation),
      address: body.address, record: body.record,
    });
    assert.equal(particle.exact_mass, source.exact_mass);
    assert.match(source.represented_mass, /^(0|[1-9][0-9]*)$/);
    assert(BigInt(source.represented_mass) <= BigInt(source.exact_mass));
    assert.equal(particle.definition, source.definition);
    assert.equal(particle.binding, source.node);
  }
  const fields = new Map(event.live_fields.map(row => [row.record, row]));
  assert.equal(fields.size, event.live_fields.length);
  assert.equal(new Set(event.live_fields.map(composedFieldKey)).size, fields.size);
  const totals = new Map();
  const identities = new Set();
  for (const row of event.participation) {
    assert(fields.has(row.field_record));
    assert.notEqual(fields.get(row.field_record).organizer, row.occurrence);
    const identity = JSON.stringify([row.occurrence, row.field_record, row.ordinal]);
    assert(!identities.has(identity), 'duplicate participation row');
    identities.add(identity);
    const exact = BigInt(row.exact_count);
    const mass = BigInt(particles.get(row.occurrence).exact_mass);
    assert(exact > 0n && exact <= mass);
    assert.equal(row.share, Math.fround(Number(exact) / Number(mass)));
    totals.set(row.field_record, (totals.get(row.field_record) ?? 0n) + exact);
  }
  for (const [record, field] of fields) {
    assert(totals.has(record), 'field lacks an admitted share');
    assert.equal(field.mass, Math.fround(Number(totals.get(record))));
    if (field.organizer) {
      assert.equal(field.level_node, sources.get(field.organizer).level_node);
      assert(totals.get(record) <= BigInt(particles.get(field.organizer).exact_mass));
    }
  }
  return snapshot;
}
