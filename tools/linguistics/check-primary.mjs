// Independent primary-space checks against the declared pins and ordinary operator.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {frames,path,rows} from '../viewport/tests/function-rows.mjs';
import {pointFrame} from '../viewport/tests/check-composed-point-frame.mjs';
import {contacts,publish} from './placement-ray.mjs';

const read=file=>readFileSync(file,'utf8').trim();
const study=JSON.parse(read(process.argv[2]));
const pin=JSON.parse(read('primary.context')).composed_recipe;
const audit=process.argv[3] && await import('./check-mask-placement.mjs');
const keys=['en:0037','fr:0037','fa:06F7','en:0033'];
const expected=new Map(), definitions=new Map(), claims=new Map();
const alphabet='0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz';
const pair=n=>alphabet[Math.floor(n/62)]+alphabet[n%62];
const core=n=>'00.00.00.00.'+pair(n);

// Independent oracle for the selected ASCII and two-byte inputs. The
// native publisher gets its edges only from the literal Cold records.
for (const [i,key] of keys.entries()) {
  const root=study.roots.find(r=>r.key==='linguistics:'+key);
  const cp=parseInt(key.split(':')[1],16);
  const bytes=Buffer.from(String.fromCodePoint(cp));
  assert([1,2].includes(bytes.length));
  assert.equal(root.roles.length,1);
  const input=bytes.length===1?core(62+cp):'00.00.00.01.'+pair(cp-128);
  assert.deepEqual(root.inputs,[input]);
  const mass=2*bytes.length;
  assert.equal(root.mass,mass);
  const add=(id,definition,m,level)=>expected.set(id,{definition,m,level});
  const endpointLevel=bytes.length===1?1:2;
  add(String(i),root.glyph,mass,endpointLevel+2);
  add(i+'/0',root.roles[0],mass,endpointLevel+1);
  if (bytes.length===2) add(i+'/0/0',input,mass,2);
  for (const [j,b] of bytes.entries()) {
    const byte=i+'/0/0'+(bytes.length===1?'':'/'+j);
    add(byte,core(62+b),2,1);
    add(byte+'/0',core(b>>4),1,0);
    add(byte+'/1',core(b&15),1,0);
  }
}
const role=expected.get('0/0').definition;
assert.equal(role,expected.get('1/0').definition);
assert.notEqual(expected.get('0').definition,expected.get('1').definition);
const axes=[0,1,2], f=Math.fround;
const vector=p=>p.map(x=>x.toFixed(7)).join(' ');
const diff=(x,y)=>axes.map(d=>x[d]-y[d]);
const distance=(x,y)=>Math.hypot(...diff(x,y));
const positions=e=>new Map(e.observation.particles.map(b=>[b.id,b.position]));
const sources=(e,k)=>e.participation.filter(r=>r.field_record===k.record);
const decimal=study.additions.find(r=>r[0]==='shared' && r[1]==='decimal-digit')[2];
let gap=Infinity;

// Check the two broad classes and the shared AS independently of the
// declaration walk. Each terminal share follows its finest exposed cover.
function memberships(e) {
  const active=new Set(e.live_occurrences.map(b=>path(b.id)));
  for (const id of [role,study.classes.N,decimal]) {
    const k=e.live_fields.find(k=>k.kind===2 && path(k.object)===id);
    const votes=new Map();
    for (const [leaf,{level}] of expected) {
      if (level!==0 || (id===role && expected.get(leaf.split('/')[0]+'/0').definition!==role)) continue;
      let cover=leaf;
      while (cover && !active.has(cover)) cover=cover.split('/').slice(0,-1).join('/');
      assert(cover);
      votes.set(cover,(votes.get(cover)??0)+1);
    }
    const actual=sources(e,k).map(r=>[path(r.occurrence),Number(r.exact_count)]);
    assert.equal(actual.length,votes.size);
    assert.deepEqual(new Map(actual),votes);
    if (e.command==='tick' && id===role)
      console.log('AS membership',actual.map(([p,w])=>p+'='+w).join(' '));
  }
}

function inspect(e,previous) {
  const o=pointFrame(e), pos=positions(e);
  assert.equal(e.status,'ok');
  assert.equal(o.source.owner,'composed_snode');
  assert.equal(e.actual_backend,'native_cpu');
  assert.equal(o.execution.backend,e.actual_backend);
  assert.equal(o.numerics.profile,'retained_f32');
  assert.equal(o.execution.prepared_generation,null);
  for (const k of ['selection','revision']) assert.equal(o.source[k],pin[k]);
  assert.equal(e.native_work.paths,expected.size);
  assert.equal(e.native_work.children_visited,expected.size-keys.length);
  const state=e.generation-1;
  const file=state?'state-'+state+'.rows':'primary.rows';
  assert.deepEqual(rows(e),read(file).split('\n').sort());
  for (const [i,b] of o.bindings.entries()) {
    assert.equal(b.parent,i-1);
    assert.equal(b.role,i?'primary_step':'root');
    assert.equal(b.units,2**i);
  }
  memberships(e);
  const live=new Map(e.live_occurrences.map(b=>[b.id,b]));
  const old=previous && positions(previous);
  for (const s of e.source_occurrences) {
    const id=path(s.id), b=live.get(s.id);
    const {definition,m,level}=expected.get(id);
    assert.equal(path(s.definition),definition);
    assert.equal(+s.exact_mass,m);
    assert.equal(s.represented_mass,s.exact_mass);
    assert.equal(s.node,level);
    assert.equal(s.level_node,level);
    assert.equal(s.units,2**level);
    assert.equal(b.span_radius,m/2);
    const identity=[s.revision,b.definition_slot];
    if (!definitions.has(definition)) definitions.set(definition,identity);
    assert.deepEqual(identity,definitions.get(definition));
    if (!claims.has(id)) claims.set(id,b);
    assert.deepEqual(b,claims.get(id));
    if (e.command==='expand' && old.has(s.id)) assert.deepEqual(pos.get(s.id),old.get(s.id));
    if (id.includes('/')) {
      const parent=id.slice(0,id.lastIndexOf('/'));
      assert.equal(path(s.parent.id),parent);
      assert(live.has(s.parent.id));
      assert.equal(s.parent.ordinal,+id.split('/').at(-1));
      assert.equal(s.parent.exact_share,s.exact_mass);
      assert.equal(expected.get(parent).level,level+1);
    }
  }
  assert.equal(pos.size,claims.size);
  for (const a of live.values()) for (const b of live.values()) if (a.record<b.record) {
    const clearance=distance(pos.get(a.id),pos.get(b.id))-a.span_radius-b.span_radius;
    assert(clearance>=0,'overlap '+path(a.id)+' '+path(b.id));
    gap=Math.min(gap,clearance);
  }
  for (const k of e.live_fields) {
    const members=sources(e,k);
    const anchor=pos.get(members[0].occurrence);
    for (const d of axes) {
      let sum=0;
      for (const r of members) sum=f(sum+f(+r.exact_count*f(pos.get(r.occurrence)[d]-anchor[d])));
      assert.equal(f(anchor[d]+f(sum/k.mass)),k.position[d]);
    }
  }
}

// Every tick in this protocol immediately follows admission or an edit.
// The preferred centre change is then zero, with its weight still active.
function motion(before,after) {
  assert(['create','expand'].includes(before.command));
  assert.equal(after.completed_tick,before.completed_tick+1);
  const pos=positions(before), fit=positions(after);
  const fields=new Map(before.live_fields.map(k=>[k.record,k]));
  const bodies=before.live_occurrences.toSorted((a,b)=>a.record-b.record);
  const start=[],request=[],tick1=[],origin=[],delta=[],carry=[];
  const radius=bodies.map(b=>b.span_radius);
  const parents=new Map(before.source_occurrences.map(s=>[s.id,s.parent?.id]));
  for (const {id} of bodies) {
    const x=pos.get(id), parent=parents.get(id);
    const reads=before.receivers.filter(r=>r.occurrence===id).reverse();
    const weight=reads.reduce((s,r)=>s+Number(r.numerator),0);
    if (after.completed_tick===2 && path(id)==='0/0') {
      console.log('English AS reverse walk, total weight',weight);
      for (const r of reads) {
        const k=fields.get(r.field_record);
        console.log(k.record,r.role,path(k.object),r.numerator,vector(k.position));
      }
    }
    const change=axes.map(d=>{
      let sum=0;
      for (const r of reads) {
        const offset=r.role==='preferred'?0:f(fields.get(r.field_record).position[d]-x[d]);
        sum=f(sum+f(Number(r.numerator)*offset));
      }
      return f(sum/weight);
    });
    const move=axes.map(d=>parent?f(fit.get(parent)[d]-pos.get(parent)[d]):0);
    start.push(x);
    delta.push(change);
    carry.push(move);
    origin.push(axes.map(d=>f(x[d]+move[d])));
    request.push(axes.map(d=>publish(f(x[d]+f(change[d]+move[d])))));
    tick1.push(fit.get(id));
  }
  const run={radius,phases:{start,request,tick1},label:'tick '+after.completed_tick};
  let clear=0;
  for (const [i,b] of bodies.entries()) {
    const stationary=distance(start[i],request[i])===0;
    const attempts=[];
    const hits=stationary?[]:contacts(run,i,origin[i],audit?
      (exact,rounded)=>attempts.push({exact,rounded}):undefined);
    if (audit) audit.ray(run,i,attempts,bodies,before,after);
    if (stationary) assert.deepEqual(tick1[i],start[i]);
    else if (!hits.length) ++clear;
    if (after.completed_tick===2 && ['0/0','1/0'].includes(path(b.id))) {
      console.log(path(b.id),'slot',b.record,'start',vector(start[i]),'field delta',vector(delta[i]),
        'carry',vector(carry[i]),'request',vector(request[i]),'fit',vector(tick1[i]),
        'actual delta',vector(diff(tick1[i],start[i])),
        'contact slots',hits.map(([j])=>bodies[j].record).join(','));
      assert(distance(start[i],tick1[i])>0);
    }
  }
  const roles=bodies.filter(b=>['0/0','1/0'].includes(path(b.id)));
  if (after.completed_tick===2) {
    const [a,b]=roles.map(r=>r.id);
    const units=before.source_occurrences.find(s=>s.id===a).units;
    const separation=distance(pos.get(a),pos.get(b));
    console.log('AS pin',role,...definitions.get(role),'separation',separation,distance(fit.get(a),fit.get(b)));
    console.log('in AS units',separation/units,'English AS displacement',vector(diff(fit.get(a),pos.get(a)).map(x=>x/units)));
    for (const k of before.live_fields.filter(k=>path(k.object)===role && !k.organizer))
      console.log(['definition','ordinal','membership'][k.kind],k.record,'centre',vector(k.position),
        'sources',sources(before,k).map(r=>path(r.occurrence)+'='+r.exact_count).join(' '));
  }
  console.log('tick',after.completed_tick,'bodies fields sources reads clear movers',
    bodies.length,fields.size,before.participation.length,before.receivers.length,clear);
}

const log=frames('live.jsonl');
if (audit) await audit.verify(process.argv[3],log);
console.log(log[0].actual_backend,log[0].observation.source.owner,'Warm',pin.selection,pin.revision);
for (const [i,e] of log.entries()) {
  inspect(e,log[i-1]);
  if (e.command==='tick') motion(log[i-1],e);
}
if (audit) audit.reportBlockers();
assert.equal(log.filter(e=>e.command==='tick').length,5);
assert.equal(log.at(-1).completed_tick,5);
assert.equal(claims.size,expected.size);
assert.equal(new Set([...definitions.values()].map(x=>x[1])).size,definitions.size);
console.log('frames',log.length,'minimum gap',gap,'definitions',definitions.size,'paths',claims.size);
console.log('path definition level units mass radius definition_slot body_slot');
for (const [id,{definition,level,m}] of expected)
  console.log(id,definition,level,2**level,m,m/2,definitions.get(definition)[1],claims.get(id).record);
