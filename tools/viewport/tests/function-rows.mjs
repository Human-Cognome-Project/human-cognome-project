import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const read = file => readFileSync(file,'utf8').trim();
export const path = id => id.split('/').slice(1).join('/');
const key = f => ['definition','ordinal','membership'][f.kind]+'/' +
  (f.organizer ? 'owner/'+path(f.organizer)+'/' : '') + f.object;
export function frames(file) {
  const log = read(file).split('\n').map(line => JSON.parse(line));
  assert.equal(log.at(-1).command,'recipe_release');
  assert.equal(log.at(-1).acquisitions,1);
  assert.equal(log.at(-1).releases,1);
  return log.filter(e => e.observation);
}

// Match every native row against the independent C++ declaration walk.
// Preserve multiplicity, ordinal, read type and unreduced numerator/denominator.
export function rows(e) {
  const fields = new Map(e.live_fields.map(f => [f.record,key(f)]));
  return [
    ...e.live_fields.map(f => 'F '+key(f)),
    ...e.participation.map(s => ['S',fields.get(s.field_record),path(s.occurrence),
      s.ordinal,s.exact_count].join(' ')),
    ...e.receivers.map(r => ['R',fields.get(r.field_record),path(r.occurrence),
      Number(r.role==='preferred'),Number(r.role==='context'),r.numerator,r.denominator].join(' ')),
  ].sort();
}
