import assert from 'node:assert/strict';

const path = id => id.split('/').slice(1).join('/');
const order = rows => rows.map(row => JSON.stringify(row)).sort();
const fieldKey = f => [f.kind,f.object,path(f.organizer ?? ''),Number(f.mass)];
export function ledger(e) {
  const fields = new Map(e.live_fields.map(f => [f.record,fieldKey(f)]));
  const sources = e.participation.map(s => [path(s.occurrence),fields.get(s.field_record),s.ordinal,s.exact_count]);
  let reads;
  if (e.receivers) {
    reads = e.receivers.map(r => [path(r.occurrence),fields.get(r.field_record),r.role,r.numerator,r.denominator]);
  } else {
    const trace = e.observation.response_trace;
    assert.equal(trace.status,'ok');
    const packets = new Map(trace.packets.map(p => [p.slot,p.comparison]));
    const keys = new Map(e.live_fields.map(f => [f.comparison,f]));
    const ids = new Map(e.observation.particles.map(p => [p.slot,p.id]));
    const donors = new Set(e.participation.map(s => s.occurrence + ':' + s.field_record));
    reads = trace.rows.map(r => {
      const f = keys.get(packets.get(r.parent)), id = ids.get(r.body.record);
      const donor = donors.has(id + ':' + f.record);
      return [path(id),fieldKey(f),r.kind==='preferred_point'?'preferred':donor?'source':'context',
        r.numerator,r.denominator];
    });
  }
  return [order([...fields.values()]),order(sources),order(reads)];
}
