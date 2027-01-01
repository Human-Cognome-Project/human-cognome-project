// Run after check-primary.mjs. Addresses come from two native mask
// traversals, reported by stable slot rather than device scheduling order.
import assert from 'node:assert/strict';
import {frames,path,rows} from '../viewport/tests/function-rows.mjs';

const log=frames('live.jsonl');
const baseline=process.argv[2] && frames(process.argv[2]);
const byPath=e=>e.observation.particles.map(p=>[path(p.id),p.position]);
const fields=e=>e.live_fields.map(k=>[k.record,k.kind,k.object,k.organizer && path(k.organizer),k.mass,k.position]);
const claims=e=>e.live_occurrences.map(b=>[path(b.id),b.record,b.incarnation,b.definition_slot,b.span_radius]);
const primary=e=>e.native_work.primary;
assert.equal(log.length,19);
if (baseline) assert.equal(log.length,baseline.length);

let previous,skipped=false,total=0;
const retired=new Map();
for (const [i,e] of log.entries()) {
  const {focus,units,pitch,visits}=primary(e);
  const particles=new Map(byPath(e));
  const ids=new Map(e.live_occurrences.map(b=>[b.record,path(b.id)]));
  assert.equal(ids.get(focus),'0');
  assert.equal(units,8);
  assert.equal(pitch,1/16);
  const origin=particles.get(ids.get(focus));
  const occupied=new Set(visits.map(v=>v.cell));
  assert.equal(occupied.size,particles.size);
  assert.deepEqual(visits.map(v=>v.slot),[...ids.keys()]);
  for (const v of visits) {
    const position=particles.get(ids.get(v.slot));
    let cell=0;
    for (const [axis,x] of position.entries()) {
      const side=axis===2?1024:2048;
      const index=side/2+Math.floor(((x-origin[axis])/units)/pitch);
      assert(index>=0 && index<side);
      cell=side*cell+index;
    }
    assert.equal(v.cell,cell);
    assert.equal(v.motion,e.command==='tick'?previous.get(v.slot):-1);
    assert.equal(v.motion_cell_active,occupied.has(v.motion));
  }
  if (e.command==='tick') {
    total+=visits.length;
    const motion=visits.map(v=>v.motion);
    console.log('tick',e.completed_tick,'motion cells by slot',motion.join(' '));
    for (const [cell,id] of retired) {
      assert(!motion.includes(cell));
      if (!skipped || id==='1/0') console.log('skipped retired cell',cell,'from',id);
      skipped=true;
    }
    retired.clear();
    if (e.completed_tick===2) {
      const [en,fr]=['0/0','1/0'].map(id=>e.live_occurrences.find(b=>path(b.id)===id));
      assert.equal(en.definition_slot,fr.definition_slot);
      const roles=[en,fr].map(b=>visits.find(v=>v.slot===b.record));
      assert.notEqual(roles[0].cell,roles[1].cell);
      const before=new Map(byPath(log[i-1]));
      const delta=id=>particles.get(id).map((x,d)=>x-before.get(id)[d]);
      assert.notDeepEqual(delta('0/0'),delta('1/0'));
      for (const v of roles)
        console.log(ids.get(v.slot),'definition',en.definition_slot,'cell',v.motion,'->',v.cell,
          'prior cell active',v.motion_cell_active,'movement',delta(ids.get(v.slot)).map(x=>x.toFixed(7)).join(' '));
    }
    for (const v of visits)
      if (!v.motion_cell_active) retired.set(v.motion,ids.get(v.slot));
  }
  // An intervening disclosure may legitimately reuse a retired cell.
  for (const cell of occupied) retired.delete(cell);
  previous=new Map(visits.map(v=>[v.slot,v.cell]));
  if (baseline) {
    const b=baseline[i];
    assert.equal(e.completed_tick,b.completed_tick);
    assert.equal(e.command,b.command);
    assert.deepEqual(claims(e),claims(b));
    assert.deepEqual(rows(e),rows(b));
    assert.deepEqual(fields(e),fields(b));
    assert.deepEqual(byPath(e),byPath(b));
  }
}
assert(skipped);
assert.equal(total,68);
console.log('verified',log.length,'frames and',total,'motion visits');
if (baseline) console.log('exact baseline match for positions, claims, fields and relationship rows');
