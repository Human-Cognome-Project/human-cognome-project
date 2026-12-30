import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {pointFrame} from './check-composed-point-frame.mjs';
import {ledger} from './snode-ledger.mjs';

function frames(name) {
  const events = readFileSync(name,'utf8').trim().split('\n').map(line => JSON.parse(line));
  assert.equal(events.at(-1).command,'recipe_release');
  assert.equal(events.at(-1).acquisitions,1);
  assert.equal(events.at(-1).releases,1);
  return events.filter(e => e.observation);
}
const path = id => id.slice(id.indexOf('/')+1);
const pins = e => e.source_occurrences.map(s => JSON.stringify({...s,id:path(s.id),
  parent:s.parent && {...s.parent,id:path(s.parent.id)}})).sort();
function compare(event,reference) {
  for (const key of ['revision','selection'])
    assert.equal(event.observation.source[key],reference.observation.source[key]);
  assert.deepEqual(pins(event),pins(reference));
  assert.deepEqual(ledger(event),ledger(reference));
}
let minimum = Infinity, error = 0;
function inspect(e, paths, visits) {
  const o = pointFrame(e);
  assert.equal(o.source.owner,'composed_snode');
  assert.equal(o.execution.backend,'native_cpu');
  assert.equal(o.execution.prepared_generation,null);
  assert.equal(e.native_work.paths,paths);
  assert.equal(e.native_work.children_visited,visits);
  const positions = new Map(o.particles.map(p => [p.id,p.position]));
  const units = new Map(e.source_occurrences.map(s => [s.id,s.units]));
  const bodies = e.live_occurrences.map(b => {
    const p = positions.get(b.id);
    const radius = paths===7977 ? units.get(b.id)/8 :
      {'0':1,'99':0.5,'0/0':0.125,'0/1':0.25,'0/2':0.125,'99/1':1}[path(b.id)];
    assert.equal(b.span_radius,radius);
    return [...p,radius];
  });
  for (let i=0;i<bodies.length;i++) for (let j=0;j<i;j++) {
    const a = bodies[i], b = bodies[j];
    const gap = Math.sqrt((a[0]-b[0])**2+(a[1]-b[1])**2+(a[2]-b[2])**2)-a[3]-b[3];
    minimum = Math.min(minimum,gap);
    assert(gap>=0);
  }
  // Independent weighted means, allowing for FP32 offset accumulation.
  const totals = new Map(e.live_fields.map(f => [f.record,[0,0,0]]));
  for (const s of e.participation) {
    const sum = totals.get(s.field_record);
    const p = positions.get(s.occurrence);
    for (let d=0;d<3;d++) sum[d] += p[d]*Number(s.exact_count);
  }
  for (const f of e.live_fields) for (let d=0;d<3;d++)
    error = Math.max(error, Math.abs(f.position[d]-totals.get(f.record)[d]/f.mass));
  assert(error<0.001);
}

if (process.argv[2]==='mechanical') {
  const original = frames('whole.before');
  for (const name of ['whole','same','implicit','partial']) {
    const base = frames(name+'.before');
    const partial = name==='partial';
    assert.equal(base.length,4);
    for (const e of base) {
      if (name==='whole') assert.equal(e.observation.source.owner,'composed_snode');
      else assert.equal(e.observation.response_trace.status,'ok');
    }
    for (const kind of partial ? ['guarded'] : ['ordinary','guarded']) {
      const current = frames(name+'.'+kind);
      assert.equal(current.length,4);
      for (const [i,e] of current.entries()) {
        assert.equal(e.status,'ok');
        inspect(e,name==='implicit'?6:7,5);
        compare(e,base[i]);
        if (!partial) {
          assert.deepEqual(pins(e),pins(original[i]));
          assert.deepEqual(ledger(e),ledger(original[i]));
        }
      }
      const last = current.at(-1);
      const shares = (kind,key) => {
        const field = last.live_fields.find(f => !f.organizer && f.kind===kind && f.object.endsWith('.'+key));
        return last.participation.filter(s => s.field_record===field.record)
          .map(s => [path(s.occurrence),s.ordinal,s.exact_count]).sort();
      };
      const hub = partial ? '99/1' : '99';
      assert.deepEqual(shares(0,'Z4'),[['0/1',0,'5'],[hub,0,'5']]);
      assert.deepEqual(shares(1,'Z4'),[['0',1,'5'],[hub,1,'5']]);
      assert.deepEqual(shares(1,'Z3'),[['0',0,'3'],['0',2,'3']]);
      if (partial) {
        assert.deepEqual(shares(0,'Z2'),[['99',0,'2'],['99/1',0,'5']]);
        const bracket = last.source_occurrences.filter(s => path(s.id).startsWith('99'));
        assert.deepEqual(bracket.map(s => [path(s.id),s.level_node,s.represented_mass]),
          [['99',1,'2'],['99/1',1,'5']]);
        assert.equal(bracket[1].parent.ordinal,1);
        assert.equal(bracket[1].revision,last.source_occurrences.find(s => path(s.id)==='0/1').revision);
      }
      console.log(name,kind,last.native_work.paths,ledger(last).map(rows => rows.length));
    }
  }
} else {
  assert.equal(process.argv[2],'catalogue');
  const baseline = frames('../prepared.jsonl');
  const live = frames('live.jsonl'), fresh = frames('fresh/restart.jsonl');
  assert.deepEqual(live.map(e => e.command), ['create','tick','expand','tick','expand','tick',
    'observe','expand','observe','save','refold','tick','load','tick']);
  assert.deepEqual(fresh.map(e => e.command), ['create','tick','refold','tick']);
  assert.deepEqual(live.map(e => e.completed_tick),[0,1,1,2,2,3,3,3,3,3,3,4,0,1]);
  assert.deepEqual(fresh.map(e => e.completed_tick),[0,1,1,2]);
  assert.deepEqual(live.map(e => e.native_work.traversals),[1,2,3,4,5,6,6,6,6,6,7,8,9,10]);
  assert.deepEqual(fresh.map(e => e.native_work.traversals),[1,2,3,4]);
  assert.equal(baseline.length,8);
  assert.deepEqual([live[1],live[3],live[5],live[11]].map(e => e.live_occurrences.length),[2133,2135,2136,2133]);
  const reference = new Map([baseline[1],baseline[3],baseline[5]].map(e => [e.live_occurrences.length,e]));
  for (const e of [...live,...fresh]) {
    assert.equal(e.status,e===live[7]?'invalid_input':'ok');
    inspect(e,7977,14144);
    compare(e,reference.get(e.live_occurrences.length));
  }
  for (const i of [1,3,5,11]) {
    const e = live[i];
    console.log(e.command,e.completed_tick,e.live_occurrences.length,ledger(e).map(rows => rows.length));
    assert(e.observation.particles.some((p,j) =>
      p.position.some((x,d) => x!==live[i-1].observation.particles[j].position[d])));
  }
  for (const [a,b] of [[live[1],live[2]],[live[3],live[4]],[live[9],live[10]],[fresh[1],fresh[2]]]) {
    const siblings = rows => rows.filter(r => path(r.id).split('/')[0]!=='465');
    assert.equal(siblings(a.live_occurrences).length,2132);
    for (const key of ['live_occurrences','source_occurrences'])
      assert.deepEqual(siblings(a[key]),siblings(b[key]));
    assert.deepEqual(siblings(a.observation.particles),siblings(b.observation.particles));
    const survivors = new Map(b.live_occurrences.map(r => [r.id,r]));
    for (const r of a.live_occurrences) if (survivors.has(r.id)) assert.deepEqual(r,survivors.get(r.id));
  }
  for (const i of [6,7,8,9]) for (const key of ['observation','live_occurrences','source_occurrences',
    'live_fields','participation','receivers','native_work','generation']) assert.deepEqual(live[i][key],live[5][key]);
  for (const e of [live[9],live[12],fresh[0]]) assert.equal(e.saved_tick,3);
  assert.notEqual(live[9].observation.capture.session,fresh[0].observation.capture.session);
  for (const [a,b] of [[live[9],live[12]],[live[9],fresh[0]],[live[13],fresh[1]]]) {
    assert.deepEqual(a.observation.particles,b.observation.particles);
    for (const key of ['source_occurrences','live_fields','participation','receivers'])
      assert.deepEqual(a[key],b[key]);
  }
  console.log('Owners at open, load, restart',...[live[0],live[12],fresh[0]].map(e => e.observation.source.owner));
}
console.log('Minimum span gap',minimum,'maximum absolute centre error',error);
