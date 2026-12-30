import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {pointFrame} from './check-composed-point-frame.mjs';

const read = file => readFileSync(file,'utf8').trim();
const study = JSON.parse(read(process.argv[2]));
const profile = JSON.parse(read(process.argv[3]));
const symbols = profile.presentations.map(id => study.roots.find(row => row.glyph===id));
const path = id => id.split('/').slice(1).join('/');
const key = f => ['definition','ordinal','membership'][f.kind]+'/' +
  (f.organizer ? 'owner/'+path(f.organizer)+'/' : '') + f.object;
function frames(file) {
  const log = read(file).split('\n').map(line => JSON.parse(line));
  assert.equal(log.at(-1).command,'recipe_release');
  assert.equal(log.at(-1).acquisitions,1);
  assert.equal(log.at(-1).releases,1);
  return log.filter(e => e.observation);
}

// Match every native row against the independent C++ declaration walk.
// Preserve multiplicity, ordinal, read type and unreduced numerator/denominator.
function rows(e) {
  const fields = new Map(e.live_fields.map(f => [f.record,key(f)]));
  return [
    ...e.live_fields.map(f => 'F '+key(f)),
    ...e.participation.map(s => ['S',fields.get(s.field_record),path(s.occurrence),
      s.ordinal,s.exact_count].join(' ')),
    ...e.receivers.map(r => ['R',fields.get(r.field_record),path(r.occurrence),
      Number(r.role==='preferred'),Number(r.role==='context'),r.numerator,r.denominator].join(' ')),
  ].sort();
}
let gap = Infinity;
function inspect(e,label) {
  const o = pointFrame(e);
  assert.equal(e.status,'ok');
  assert.equal(o.source.owner,'composed_snode');
  assert.equal(o.execution.backend,'native_cpu');
  assert.equal(o.execution.prepared_generation,null);
  const old = label==='before';
  const pin = JSON.parse(read(old?'../before.context':'../after.context')).composed_recipe;
  for (const k of ['selection','revision']) assert.equal(o.source[k],pin[k]);
  assert.equal(e.native_work.children_visited,old?46:54);
  assert.equal(e.native_work.paths,old?12:16);
  assert.deepEqual(rows(e),read('../'+label+'.rows').split('\n').sort());
  const p = new Map(o.particles.map(b => [b.id,b.position]));
  for (const a of e.live_occurrences) {
    const s = e.source_occurrences.find(b => a.id===b.id);
    const symbol = !path(a.id).includes('/') && Number(path(a.id))<9;
    assert.equal(s.units,symbol?profile.symbol_units:profile.endpoint_units);
    assert.equal(s.level_node,symbol?1:0);
    assert.equal(s.represented_mass,s.exact_mass);
    assert.equal(a.span_radius,Number(s.exact_mass)*profile.nibble_diameter*profile.endpoint_units/2);
    for (const b of e.live_occurrences) if (a.record<b.record) {
      const d = Math.hypot(...p.get(a.id).map((x,i) => x-p.get(b.id)[i]));
      gap = Math.min(gap,d-a.span_radius-b.span_radius);
      assert(d>=a.span_radius+b.span_radius);
    }
  }
  for (const f of e.live_fields) {
    const donors = e.participation.filter(s => s.field_record===f.record);
    for (let d=0;d<3;d++) {
      const mean = donors.reduce((v,s) => v+Number(s.exact_count)*p.get(s.occurrence)[d],0)/f.mass;
      assert(Math.abs(f.position[d]-mean)<0.00002);
    }
  }
}
function edit(a,b) {
  const survivors = e => e.observation.particles.filter(p => !path(p.id).includes('/'));
  assert.deepEqual(survivors(a).map(p => [p.id,p.position]),survivors(b).map(p => [p.id,p.position]));
  const claims = e => e.live_occurrences.filter(p => !path(p.id).includes('/'));
  assert.deepEqual(claims(a),claims(b));
  assert.equal(claims(a).length,12);
}

// Source counts and reads are independent observations of the same transfer.
function transfer(e,kind,object,id,amount,role='source') {
  const f = e.live_fields.find(f => f.kind===kind && !f.organizer && path(f.object)===object);
  assert(f,object);
  const match = x => x.field_record===f.record && path(x.occurrence)===String(id);
  assert.deepEqual(e.participation.filter(match).map(x => Number(x.exact_count)),
    amount && role==='source'?[amount]:[]);
  assert.deepEqual(e.receivers.filter(match).map(x => [x.role,Number(x.numerator),Number(x.denominator)]),
    amount?[[role,amount,amount]]:[]);
}
const before = frames('before.jsonl'), live = frames('live.jsonl'), fresh = frames('fresh/restart.jsonl');
assert.deepEqual(before.map(e => e.command),['create','tick']);
for (const e of before) inspect(e,'before');
assert.equal(live.length,23);
assert.deepEqual(live.slice(0,2).map(e => e.command),['create','tick']);
for (const e of live.slice(0,2)) inspect(e,'after');
const roots = [...profile.presentations,...profile.uses,...profile.endpoints];
for (const [i,id] of roots.entries()) {
  const binding = e => e.source_occurrences.find(s => path(s.id)===String(i));
  const a = binding(before[1]), b = binding(live[1]);
  assert.equal(path(a.definition),id);
  assert.equal(a.definition,b.definition);
  assert.equal(a.revision===b.revision,i>=symbols.length);
}
const prior = rows(before[1]), current = rows(live[1]);
assert(prior.every(row => current.includes(row)));
const extra = current.filter(row => !prior.includes(row));
assert.equal(extra.length,14);
assert(extra.every(r => /^[SR] (definition|membership)\/[^/]+\/00\./.test(r)));
for (const example of study.examples) for (const [j,use] of example.uses.entries()) {
  const id = profile.uses.indexOf(use)+symbols.length;
  for (const e of [before[1],live[1]]) {
    for (const [k,role] of example.roles.entries()) transfer(e,2,role,id,k===j?example.mass:0);
    transfer(e,2,example.language,id,example.mass);
    transfer(e,0,symbols.find(s => s.glyph===example.glyph).inputs[0],id,example.mass);
  }
}
for (const [i,s] of symbols.entries()) {
  const start = 2+5*i;
  const [opened,tick,observed] = live.slice(start);
  const end = start+(i===3?4:3);
  const folded = live[end];
  assert.deepEqual([opened,tick,observed,folded,live[end+1]].map(e => e.command),
    ['expand','tick','observe','refold','tick']);
  assert.deepEqual([opened,tick,observed,folded,live[end+1]].map(e => e.completed_tick),
    [2*i+1,2*i+2,2*i+2,2*i+2,2*i+3]);
  for (const e of live.slice(start,end)) inspect(e,'open-'+i);
  for (const e of [folded,live[end+1]]) inspect(e,'after');
  edit(live[start-1],opened);
  edit(observed,folded);
  assert.deepEqual(tick.observation,observed.observation);
  assert.equal(opened.live_occurrences.length,13);
  const child = i+'/0';
  const weight = s.mass;
  const part = opened.source_occurrences.find(r => path(r.id)===child);
  const standalone = opened.source_occurrences.find(r => path(r.id)!==child && r.definition===part.definition);
  assert.equal(part.revision,standalone.revision);
  assert.equal(path(part.parent.id),String(i));
  assert.equal(part.parent.ordinal,0);
  assert.equal(Number(part.parent.exact_share),weight);
  transfer(before[1],0,s.inputs[0],i,s.roles.length===1?weight:0);
  for (const e of [live[1],folded]) transfer(e,0,s.inputs[0],i,weight);
  transfer(tick,0,s.inputs[0],child,weight);
  transfer(tick,0,s.inputs[0],i,0);
  transfer(tick,0,s.glyph,i,weight);
  transfer(tick,1,s.inputs[0],i,weight);
  for (const group of [...s.roles,s.class,s.language]) {
    for (const e of [before[1],live[1],folded]) transfer(e,2,group,i,weight);
    transfer(tick,2,group,child,weight);
    transfer(tick,2,group,i,weight,'context');
  }
  console.log(s.glyph,'endpoint',s.inputs[0],'carrier',child,'count',weight,
    'read',weight+'/'+weight,'symbol context',...s.roles,s.class,s.language);
}
assert.deepEqual(fresh.map(e => e.command),['create','tick','refold','tick']);
assert.deepEqual(fresh.map(e => e.completed_tick),[0,1,1,2]);
assert.equal(live[20].command,'save');
assert.equal(live[20].saved_tick,8);
assert.equal(fresh[0].saved_tick,8);
assert.notEqual(fresh[0].observation.capture.session,live[20].observation.capture.session);
assert.deepEqual(fresh[0].observation.particles,live[20].observation.particles);
assert.deepEqual(fresh[0].live_fields,live[20].live_fields);
for (const [i,e] of fresh.entries()) inspect(e,i<2?'open-3':'after');
assert.notDeepEqual(fresh[0].observation.particles,fresh[1].observation.particles);
edit(fresh[1],fresh[2]);
console.log('composed_snode open, V5 restart and advance, minimum gap',gap);
