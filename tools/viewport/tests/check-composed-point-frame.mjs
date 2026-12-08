import assert from 'node:assert/strict';
import {parseSnapshot} from '../model.mjs';

export function pointFrame(event) {
  const snapshot = parseSnapshot(JSON.stringify(event.observation));
  assert.equal(event.motion, 'direct_target');
  assert.equal(snapshot.source.motion, 'direct_target');
  const particles = new Map(snapshot.particles.map(row => [row.id, row]));
  const records = new Map(snapshot.execution.body_records.map(row => [row.record, row]));
  const sources = new Map(event.source_occurrences.map(row => [row.id, row]));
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
    assert.equal(particle.exact_mass, source.represented_mass);
    assert.equal(particle.definition, source.definition);
    assert.equal(particle.binding, source.node);
  }
  const fields = new Map(event.live_fields.map(row => [row.record, row]));
  const totals = new Map();
  const identities = new Set();
  for (const row of event.participation) {
    assert(fields.has(row.field_record));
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
  }
  return snapshot;
}
