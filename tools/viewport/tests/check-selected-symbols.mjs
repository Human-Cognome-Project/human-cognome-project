import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {composedFieldKey,pointFrame} from './check-composed-point-frame.mjs';
import {frames,path,rows} from './function-rows.mjs';

const read = file => readFileSync(file,'utf8').trim();
const study = JSON.parse(read(process.argv[2]));
const request = JSON.parse(read(process.argv[3]));
const roundTrip = process.argv[4]==='--cuda-roundtrip';
assert.equal(process.argv.length,roundTrip?5:4);
const catalogue = new Map(study.roots.map(s => [s.glyph,s]));
const symbols = request.presentations==='inventory' ? study.roots :
  request.presentations.map(id => catalogue.get(id));
const roots = [...symbols.map(s => s.glyph),...request.uses,...request.endpoints];
const roleIds = new Set(study.roots.flatMap(s => s.roles));
const languages = new Set(study.roots.map(s => s.language));
const uses = request.uses.map(id => {
  const example = study.examples.find(r => r.uses.includes(id));
  return {role:example.roles[example.uses.indexOf(id)],language:example.language,mass:example.mass};
});
const pin = JSON.parse(read('../after.context')).composed_recipe;
const paths = roots.length+symbols.reduce((n,s) => n+s.inputs.length,0);
const revisions = new Map();
const expected = new Map();
let minimum = Infinity;

function inspect(e,state,backend) {
  const o = pointFrame(e);
  assert.equal(e.status,'ok');
  assert.equal(o.source.owner,'composed_snode');
  assert.equal(o.execution.backend,backend);
  assert.equal(e.actual_backend,backend);
  if (roundTrip && e.command==='create') {
    if (backend==='native_cuda') {
      assert.equal(e.host_path,'bulk');
      assert(e.device.name && e.device.total_bytes>0 && e.device.visible_index>=0);
      assert(e.device.compute_capability[0]>0);
      console.log(backend,e.device.name,e.device.visible_index,e.device.compute_capability,e.device.total_bytes);
    } else {
      assert.equal(e.host_path,'direct');
      assert.equal(e.device,undefined);
    }
  }
  assert.equal(o.execution.prepared_generation,null);
  for (const k of ['selection','revision']) assert.equal(o.source[k],pin[k]);
  assert.equal(e.native_work.paths,paths);
  const actual = rows(e);
  if (!expected.has(state)) {
    const name = state ? 'state-'+state : 'after';
    expected.set(state,read('../'+name+'.rows').split('\n').sort());
    console.log(name,'bodies/fields/sources/reads',o.particles.length,e.live_fields.length,
      e.participation.length,e.receivers.length);
  }
  assert.deepEqual(actual,expected.get(state));
  const positions = new Map(o.particles.map(r => [r.id,r.position]));
  const sources = new Map(e.source_occurrences.map(r => [path(r.id),r]));
  const bodies = e.live_occurrences.map(b => {
    const id = path(b.id), [i,j] = id.split('/').map(Number);
    const s = sources.get(id);
    const symbol = j===undefined && i<symbols.length+request.uses.length;
    const definition = j===undefined ? roots[i] : symbols[i].inputs[j];
    assert.equal(path(s.definition),definition);
    if (!revisions.has(definition)) revisions.set(definition,s.revision);
    assert.equal(s.revision,revisions.get(definition));
    assert.equal(s.units,symbol?request.symbol_units:request.endpoint_units);
    assert.equal(s.level_node,symbol?1:0);
    assert.equal(s.represented_mass,s.exact_mass);
    if (j!==undefined) {
      assert.equal(path(s.parent.id),String(i));
      assert.equal(s.parent.ordinal,j);
      assert.equal(s.parent.exact_share,s.exact_mass);
    }
    assert.equal(b.span_radius,Number(s.exact_mass)*request.nibble_diameter*request.endpoint_units/2);
    return [...positions.get(b.id),b.span_radius];
  });
  for (let i=0;i<bodies.length;i++) for (let j=0;j<i;j++) {
    const a=bodies[i], b=bodies[j];
    const d=Math.sqrt((a[0]-b[0])**2+(a[1]-b[1])**2+(a[2]-b[2])**2);
    minimum=Math.min(minimum,d-a[3]-b[3]);
    assert(d>=a[3]+b[3]);
  }

  const totals = new Map(e.live_fields.map(f => [f.record,[0,0,0]]));
  for (const s of e.participation) {
    const sum=totals.get(s.field_record), p=positions.get(s.occurrence);
    for (let d=0;d<3;d++) sum[d]+=p[d]*Number(s.exact_count);
  }
  for (const f of e.live_fields) for (let d=0;d<3;d++)
    assert(Math.abs(f.position[d]-totals.get(f.record)[d]/f.mass)<0.001);

  // Derive the expected membership split directly from the mounted paths.
  // An organizer with a residual receives that fraction and no context row.
  const groups = new Map(e.live_fields.filter(f => f.kind===2).map(f => [f.record,path(f.object)]));
  const reads = new Map(), votes = new Map();
  for (const [table,target] of [[e.receivers,reads],[e.participation,votes]]) {
    for (const r of table) if (groups.has(r.field_record)) {
      const id = path(r.occurrence), group = groups.get(r.field_record);
      const key = id+' '+group;
      assert(!target.has(key));
      target.set(key,r.role ? [r.role,Number(r.numerator),Number(r.denominator)] : Number(r.exact_count));
      // A standalone endpoint has no linguistic memberships.
      const i = Number(id.split('/')[0]);
      if (i>=symbols.length+uses.length) assert(!group.startsWith('02.'));
      else if (roleIds.has(group) || languages.has(group)) {
        const allowed = i<symbols.length ? [...symbols[i].roles,symbols[i].language] :
          [uses[i-symbols.length].role,uses[i-symbols.length].language];
        assert(allowed.includes(group),id+' crossed into '+group);
      }
    }
  }
  for (const [i,use] of uses.entries()) for (const group of [use.role,use.language]) {
    const key = (i+symbols.length)+' '+group;
    assert.equal(votes.get(key),use.mass);
    assert.deepEqual(reads.get(key),['source',use.mass,use.mass]);
  }
  for (const [i,s] of symbols.entries()) {
    const exposed = s.inputs.map((_,j) => i+'/'+j).filter(id => sources.has(id));
    const total = s.mass;
    for (const group of [...s.roles,s.language,s.class].filter(Boolean)) {
      let residual=total;
      for (const id of exposed) {
        const n=Number(sources.get(id).exact_mass);
        assert.equal(votes.get(id+' '+group),n);
        assert.deepEqual(reads.get(id+' '+group),['source',n,n]);
        residual-=n;
      }
      assert.equal(votes.get(i+' '+group),residual || undefined);
      assert.deepEqual(reads.get(i+' '+group),residual ? ['source',residual,total] : ['context',total,total]);
    }
  }
}

function survivors(a,b) {
  const claims=new Map(b.live_occurrences.map(r => [r.id,r]));
  const positions=new Map(b.observation.particles.map(p => [p.id,p.position]));
  for (const r of a.live_occurrences) if (claims.has(r.id)) assert.deepEqual(claims.get(r.id),r);
  for (const p of a.observation.particles) if (positions.has(p.id))
    assert.deepEqual(positions.get(p.id),p.position);
}

const live = frames('live.jsonl'), fresh = frames('fresh/restart.jsonl');
const cuda = roundTrip ? frames('cuda/restart.jsonl') : null;
let index=0, tick=0, state=0;
function accept(log,command) {
  const e=log[index++];
  assert.equal(e.command,command);
  if (command==='tick') tick++;
  if (command==='expand' || command==='refold') {
    state++;
    survivors(log[index-2],e);
  }
  assert.equal(e.completed_tick,tick);
  inspect(e,state,log===cuda?'native_cuda':'native_cpu');
  return e;
}
assert.equal(accept(live,'create').live_occurrences.length,roots.length);
accept(live,'tick');
const open=new Set();
for (const {entry,ordinals} of request.edits) {
  accept(live,ordinals.length?'expand':'refold');
  if (ordinals.length) open.add(entry);
  else open.delete(entry);
  const stepped=accept(live,'tick');
  const children = stepped.source_occurrences.map(r => path(r.id)).filter(id => id.startsWith(entry+'/'));
  assert.deepEqual(children.sort(),ordinals.map(j => entry+'/'+j).sort());
  assert.deepEqual(accept(live,'observe').observation,stepped.observation);
}
const saved=accept(live,'save'), savedState=state;
assert.equal(saved.saved_tick,tick);
function close(log) {
  for (let i=0;i<open.size;i++) accept(log,'refold');
  const folded=accept(log,'tick');
  assert.equal(folded.live_occurrences.length,roots.length);
  assert.deepEqual(rows(folded),expected.get(0));
  assert.equal(index,log.length);
}
close(live);
// Slots and comparison records are local to a process. Match poses by
// occurrence and fields by their logical key, including the organizer.
function restore(log,checkpoint) {
  state=savedState;
  index=tick=0;
  const e=accept(log,'create');
  assert.equal(e.saved_tick,checkpoint.saved_tick);
  assert.notEqual(e.observation.capture.session,checkpoint.observation.capture.session);
  const poses = event => new Map(event.observation.particles.map(({slot,...p}) => [p.id,p]));
  const fields = event => new Map(event.live_fields.map(({record,comparison,...f}) => [composedFieldKey(f),f]));
  assert.deepEqual(poses(e),poses(checkpoint));
  assert.deepEqual(fields(e),fields(checkpoint));
  assert.deepEqual(rows(e),rows(checkpoint));
  if (roundTrip) assert.deepEqual(accept(log,'observe').observation,e.observation);
  const stepped=accept(log,'tick');
  assert.equal(stepped.ticks,1);
  const previous=poses(e);
  const moved=stepped.observation.particles.filter(p =>
    p.position.some((x,d) => x!==previous.get(p.id).position[d])).length;
  console.log('restored',e.actual_backend,'saved tick',e.saved_tick,'poses',previous.size,
    'fields',e.live_fields.length,'advanced to',stepped.completed_tick,'changed positions',moved);
  return stepped;
}
let checkpoint=saved;
if (cuda) {
  const stepped=restore(cuda,saved);
  checkpoint=accept(cuda,'save');
  assert.equal(checkpoint.saved_tick,tick);
  assert.deepEqual(checkpoint.observation,stepped.observation);
  assert.equal(index,cuda.length);
}
restore(fresh,checkpoint);
close(fresh);
console.log('composed_snode open, restore and advance, frames',
  live.length+fresh.length+(cuda?.length ?? 0),'minimum gap',minimum);
