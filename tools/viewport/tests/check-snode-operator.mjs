import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {pointFrame} from './check-composed-point-frame.mjs';

const events = name => readFileSync(name, 'utf8').trim().split('\n').map(s => JSON.parse(s));
const path = id => id.split('/').slice(1).join('/');
const order = rows => rows.map(row => JSON.stringify(row)).sort();
const poses = e => e.observation.particles.map(p => [p.id, p.definition, p.slot, p.position]);
const live = events('live.jsonl');
const restart = events('resume.jsonl');
const prepared = events(process.argv[2]).filter(e => e.observation && e.command!=='save');
const frames = live.filter(e => e.observation);
const resumed = restart.filter(e => e.observation);
assert.deepEqual(frames.map(e => e.command),
  ['create','tick','expand','tick','observe','save','refold','load','tick']);
assert.deepEqual(resumed.map(e => e.command), ['create','observe','expand','observe','tick','refold']);
assert.deepEqual(frames.map(e => e.completed_tick), [0,1,1,2,2,2,2,0,1]);
assert.deepEqual(resumed.map(e => e.completed_tick), [0,0,0,0,1,1]);
assert.deepEqual(frames.map(e => e.generation), [1,1,2,2,2,2,3,4,4]);
assert.deepEqual(resumed.map(e => e.generation), [1,1,1,1,1,2]);
assert.deepEqual(frames.map(e => e.native_work.traversals), [1,2,3,4,4,4,5,6,7]);
assert.deepEqual(resumed.map(e => e.native_work.traversals), [1,1,1,1,2,3]);
for (const log of [live,restart]) {
  assert.equal(log.at(-1).command,'recipe_release');
  assert.equal(log.at(-1).acquisitions,1);
  assert.equal(log.at(-1).releases,1);
}
const [initial,folded,expanded,ticked,observed,saved,closed,loaded,next] = frames;
const [fresh,before,refused,after,advanced,final] = resumed;
assert.equal(loaded.saved_tick,2);
assert.equal(fresh.saved_tick,2);
assert.notEqual(fresh.observation.capture.session,saved.observation.capture.session);
const fieldKey = f => [f.kind,f.object,path(f.organizer ?? ''),Number(f.mass)];
function ledger(e) {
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
    reads = trace.rows.map(r => {
      const f = keys.get(packets.get(r.parent)), id = ids.get(r.body.record);
      const donor = e.participation.some(s => s.occurrence===id && s.field_record===f.record);
      return [path(id),fieldKey(f),r.kind==='preferred_point'?'preferred':donor?'source':'context',
        r.numerator,r.denominator];
    });
  }
  return [order([...fields.values()]),order(sources),order(reads)];
}
let minimum = Infinity;
for (const e of [...frames,...resumed]) {
  const o = pointFrame(e);
  assert.equal(e.status,e===refused?'invalid_input':'ok');
  assert.equal(o.source.owner,'composed_snode');
  assert.equal(o.execution.backend,'native_cpu');
  assert.equal(o.execution.prepared_generation,null);
  assert.equal(e.native_work.children_visited,5);
  assert.equal(e.native_work.paths,7);
  const radii = {'0':1,'99':0.5,'0/0':0.125,'0/1':0.25,'0/2':0.125};
  for (const body of e.live_occurrences) assert.equal(body.span_radius,radii[path(body.id)]);
  assert.equal(o.capture.study,initial.observation.capture.study);
  assert.equal(o.source.revision,prepared[0].observation.source.revision);
  assert.equal(o.source.selection,prepared[0].observation.source.selection);
  const particles = new Map(o.particles.map(p => [p.id,p.position]));
  const folded = o.particles.length===2;
  assert.deepEqual(ledger(e),ledger(prepared[folded?1:3]));
  for (const f of e.live_fields) {
    const donors = e.participation.filter(p => p.field_record===f.record);
    for (let d=0;d<3;d++) {
      const mean = donors.reduce((v,p) => v+Number(p.exact_count)*particles.get(p.occurrence)[d],0)/f.mass;
      assert(Math.abs(f.position[d]-mean) < 1e-6);
    }
  }
  for (const a of e.live_occurrences) for (const b of e.live_occurrences) if (a.record < b.record) {
    const distance = Math.hypot(...particles.get(a.id).map((x,d) => x-particles.get(b.id)[d]));
    const gap = distance-a.span_radius-b.span_radius;
    minimum = Math.min(minimum,gap);
    assert(gap>=0);
  }
}
for (const [a,b] of [[ticked,observed],[before,refused],[before,after]]) {
  for (const key of ['observation','live_fields','live_occurrences','source_occurrences','participation','receivers'])
    assert.deepEqual(a[key],b[key]);
}
for (const [a,b] of [[saved,loaded],[saved,fresh],[next,advanced]]) {
  assert.deepEqual(poses(a),poses(b));
  assert.deepEqual(a.source_occurrences,b.source_occurrences);
  assert.deepEqual(a.live_fields,b.live_fields);
}
for (const [a,b] of [[folded,expanded],[observed,closed],[advanced,final]]) {
  for (const key of ['live_occurrences','source_occurrences']) {
    const roots = e => e[key].filter(p => !path(p.id).includes('/'));
    assert.deepEqual(roots(a),roots(b));
  }
  assert.deepEqual(poses(a).slice(0,2),poses(b).slice(0,2));
}
for (const [a,b] of [[initial,folded],[expanded,ticked],[fresh,advanced]]) assert.notDeepEqual(poses(a),poses(b));
const children = expanded.live_occurrences.slice(2);
assert.deepEqual(children.map(x => path(x.id)),['0/0','0/1','0/2']);
assert.equal(children[0].definition_slot,children[2].definition_slot);
assert.notEqual(children[0].record,children[2].record);
for (const f of expanded.live_fields) {
  const rows = expanded.participation.filter(x => x.field_record===f.record);
  console.log(f.kind,f.object.split('/').at(-1),f.organizer?'local':'shared',f.mass,
    rows.map(r => path(r.occurrence)+'['+r.ordinal+']='+r.exact_count).join(' '));
}
console.log('Frames',frames.length+resumed.length,'minimum gap',minimum,
  'expanded fields/sources/reads',expanded.live_fields.length,expanded.participation.length,expanded.receivers.length);
