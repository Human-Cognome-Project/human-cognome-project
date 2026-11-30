import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {parseSnapshot} from '../model.mjs';

const events = readFileSync(process.argv[2], 'utf8').trim().split('\n').map(line => JSON.parse(line));
const captures = events.filter(event => event.command === 'create' || event.command === 'tick');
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
