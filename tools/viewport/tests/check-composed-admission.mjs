import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {parseSnapshot} from '../model.mjs';

const completed = file => readFileSync(file, 'utf8').trim().split('\n').map(line => JSON.parse(line))
  .filter(event => event.command === 'create' || event.command === 'tick');
const captures = completed(process.argv[2]);
assert.deepEqual(captures.map(event => event.completed_tick), [0, 1]);
for (const event of captures) {
  const snapshot = parseSnapshot(JSON.stringify(event.observation));
  assert.equal(snapshot.source.kind, 'retained_warm_to_active');
  const focus = snapshot.frame.focal_fields;
  assert.deepEqual(focus.map(field => field.level_node), [0, 1, 3, 5]);
  assert.equal(new Set(focus.map(field => field.value)).size, 1);
  assert.equal(snapshot.bindings[1].level, snapshot.bindings[5].level);
}
console.log('Snapshot reader verified four focal fields including sibling level nodes at ticks zero and one.');

const explicit = completed(process.argv[3]);
assert.deepEqual(explicit.map(event => event.completed_tick), [0, 1]);
for (const event of explicit) {
  const snapshot = parseSnapshot(JSON.stringify(event.observation));
  const fields = event.live_fields.filter(field => field.use);
  assert.deepEqual(fields.map(field => field.use), ['buyer', 'seller']);
  assert.equal(fields[0].object, fields[1].object);
  assert.deepEqual(fields.map(field => field.level_node), [0, 0]);
  assert.deepEqual(snapshot.frame.focal_fields.map(field => field.use), ['buyer']);
  const trace = snapshot.response_trace;
  assert.equal(trace.status, 'ok');
  for (const field of fields) {
    const packet = trace.packets.find(packet => packet.comparison === field.comparison);
    const rows = trace.rows.filter(row => row.child === packet.slot);
    const share = String(4n * 9007199254740993n);
    assert.deepEqual(rows.map(row => row.numerator), [share, share]);
    assert.equal(new Set(rows.map(row => row.body.record)).size, 2);
  }
}
console.log('Configured operator bound distinct buyer and seller roles on the same pin and selected the buyer camera target.');
