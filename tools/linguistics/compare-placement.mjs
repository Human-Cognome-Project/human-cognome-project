// Read-only analysis of the ordinary captures already checked by check-selected-symbols.mjs.
import assert from 'node:assert/strict';
import {createReadStream, readFileSync} from 'node:fs';
import {createHash} from 'node:crypto';
import {createInterface} from 'node:readline';
import {join} from 'node:path';
import {path} from '../viewport/tests/function-rows.mjs';

const [prior, current, decimal] = process.argv.slice(2);
assert(decimal,'expected #657, #658 and #655 replay directories');
const json = (...parts) => JSON.parse(readFileSync(join(...parts),'utf8'));
const sum = a => a.reduce((s,x) => s+x,0);
const mean = a => sum(a)/a.length;
const distance = (a,b) => Math.hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);
const fmt = x => x.toFixed(6);
const axes = [0,1,2];
const f = Math.fround;
const word = new Float32Array(1), bits = new Uint32Array(word.buffer);
function publish(x) {
  word[0] = x;
  bits[0] = (bits[0]+((bits[0]>>>1)&1)) & ~1;
  return word[0];
}

async function* events(file) {
  const input = createInterface({input:createReadStream(file,{encoding:'utf8'}),crlfDelay:Infinity});
  for await (const line of input) {
    const event = JSON.parse(line);
    if (event.observation) yield event;
  }
}

// Folded roots have no parent carry, preferred change or contextual reads.
// Frame links are emitted in insertion order. Motion walks each list head first.
function first(event, start) {
  const fields = new Map(event.live_fields.map(k => [k.record,{...k, members:[], total:0}]));
  for (const r of event.participation) {
    const field = fields.get(r.field_record), w = Number(r.exact_count);
    field.members.push([Number(path(r.occurrence)),w]);
    field.total += w;
  }
  for (const field of fields.values()) {
    assert.equal(field.total,field.mass);
    const anchor = start[field.members[0][0]];
    const centre = axes.map(d => {
      let offset = 0;
      for (const [i,w] of field.members) offset = f(offset+f(w*f(start[i][d]-anchor[d])));
      return f(anchor[d]+f(offset/field.mass));
    });
    assert.deepEqual(centre,field.position);
  }
  const reads = start.map(() => []);
  for (const r of event.receivers) {
    assert.equal(r.role,'source');
    reads[Number(path(r.occurrence))].push([fields.get(r.field_record),Number(r.numerator)]);
  }
  const weights = reads.map(list => sum(list.map(([,w]) => w)));
  const request = start.map((p,i) => axes.map(d => {
    let delta = 0;
    for (let j=reads[i].length-1;j>=0;--j) {
      const [field,w] = reads[i][j];
      delta = f(delta+f(w*f(field.position[d]-p[d])));
    }
    return publish(f(p[d]+f(delta/weights[i])));
  }));
  const groups = new Map([...fields.values()].filter(k => k.kind===2).map(k => [path(k.object),k]));
  for (const field of groups.values()) {
    assert.equal(new Map(field.members).size,field.members.length);
    field.reads = new Map();
  }
  for (const [i,list] of reads.entries())
    for (const [k,w] of list) if (k.kind===2) k.reads.set(i,w);
  for (const k of groups.values()) assert.deepEqual(k.reads,new Map(k.members));
  return {request,weights,groups};
}

function occupied(start, request, placed, radius) {
  const fixed = start.map((p,i) => distance(p,request[i])===0);
  return request.map((q,i) => {
    for (let j=0;j<placed.length;j++) {
      if (j===i || (j>i && !fixed[j])) continue;
      const p = placed[j], span = radius[i]+radius[j];
      if ((q[0]-p[0])**2+(q[1]-p[1])**2+(q[2]-p[2])**2 < span**2) return j;
    }
    return -1;
  });
}

const tag = p => path(p.id);
const entries = a => a.map((_,i) => i);
const values = a => a.map(fmt).join(' ');
const same = (a,b) => distance(a,b)===0;

// Keep only poses at the finest disclosed path of each presentation. The
// companion frame verifier checks every full claim, edit and restart.
async function study(label, seed, run) {
  const {roots,classes,additions} = json(seed,'study.json');
  const profile = json(run,'profile.json'), dir = join(run,'ordinary-run');
  const pin = json(run,'after.context').composed_recipe;
  const digest = createHash('sha256').update(readFileSync(join(run,'after.rows'))).digest('hex');
  const evidence = label==='#658'?'as-class-trace':label==='#657'?'as-trace':'decimal-trace';
  const archive = readFileSync(new URL('./'+evidence+'.txt',import.meta.url),'utf8');
  const record = classes.N?'covered-catalogue states':label+'-run/after.rows';
  assert(archive.split('\n').some(line=>line.includes(record) && line.includes(digest)),
    label+' folded inventory differs from reviewed capture');
  const phases = {}, exposure = {}, links = {};
  assert.deepEqual(readFileSync(join(dir,'expanded.v5')),readFileSync(join(dir,'fresh/expanded.v5')));
  const groups = new Map(additions.filter(a=>['systems','shared'].includes(a[0])).map(a=>[a[1],a[2]]));
  if (classes.N) groups.set('Number',classes.N);
  let folded, radius, save;
  for (const restart of [false,true]) {
    let edits=0;
    for await (const e of events(join(dir,restart?'fresh/restart.jsonl':'live.jsonl'))) {
      const o=e.observation;
      assert.equal(e.actual_backend,'native_cpu');
      assert.equal(o.source.owner,'composed_snode');
      for (const k of ['selection','revision']) assert.equal(o.source[k],pin[k]);
      if (e.command==='expand') edits++;
      if (!['create','tick','save'].includes(e.command)) continue;
      const points = new Map(o.particles.map(p=>[tag(p),p]));
      const spans = new Map(e.live_occurrences.map(p=>[tag(p),p.span_radius]));
      const shape = [];
      const pos = roots.map((root,i)=>{
        const child = points.get(i+'/0');
        const p = child ?? points.get(String(i));
        assert.equal(path(p.definition),child?root.inputs[0]:root.glyph);
        assert.equal(+p.exact_mass,root.mass);
        assert.equal(spans.get(tag(p)),root.mass*profile.nibble_diameter*profile.endpoint_units/2);
        shape.push([tag(p),p.exposure,spans.get(tag(p))]);
        return p.position;
      });
      assert.equal(points.size,roots.length+shape.filter(([p])=>p.includes('/')).length);
      if (e.command==='create' && !restart) {
        radius=shape.map(s=>s[2]);
        assert(e.live_occurrences.every((r,i)=>tag(r)===String(i) && (!i || r.record>e.live_occurrences[i-1].record)));
        folded=first(e,pos);
        phases.request=folded.request;
        console.log(label,e.actual_backend,'Warm selection',pin.selection,'revision',pin.revision);
      }
      if (e.command==='save') {
        save=pos;
        continue;
      }
      const phase = restart ? ['restore','advance','refold'][e.completed_tick] :
        e.completed_tick===0?'start':e.completed_tick===1?'tick1':
        e.completed_tick===edits+1?'open'+edits:'liveRefold';
      if (phase==='restore') assert.deepEqual(pos,save);
      assert(!phases[phase]);
      phases[phase]=pos;
      exposure[phase]=shape;
      const byRecord=new Map(e.live_fields.map(k=>[k.record,path(k.object)]));
      links[phase]={};
      for (const [name,id] of groups) {
        const isGroup = r => byRecord.get(r.field_record)===id;
        const context=e.receivers.filter(r=>isGroup(r) && r.role==='context');
        const src=e.participation.filter(isGroup);
        const expected=folded.groups.get(id).members;
        assert.deepEqual(new Map(src.map(r=>[path(r.occurrence),+r.exact_count])),
                         new Map(expected.map(([i,w])=>[shape[i][0],w])));
        assert.equal(src.length,expected.length);
        assert.deepEqual(context.map(r=>path(r.occurrence)).sort(),
          expected.filter(([i])=>shape[i][0].includes('/')).map(([i])=>String(i)).sort());
        links[phase][name]=context.length;
      }
    }
  }
  assert.deepEqual(save,phases['open'+profile.edits.length]);
  assert.deepEqual(phases.restore,save);
  assert(phases.liveRefold && phases.advance && phases.refold);
  const blocked=occupied(phases.start,phases.request,phases.tick1,radius);
  for (const [i,b] of blocked.entries())
    assert.equal(b<0,same(phases.request[i],phases.tick1[i]),label+' inconsistent occupancy '+roots[i].key);
  for (const [name,id] of groups) {
    const k=folded.groups.get(id);
    console.log(label,name,'sources',k.members.length,'mass',k.total,'start centre',values(k.position));
  }
  console.log(label,'blocked',blocked.filter(j=>j>=0).length,'of',roots.length);
  return {label,run,roots,profile,groups,phases,exposure,blocked,links,radius,
          fields:folded.groups,weights:folded.weights};
}

// Compare the complete declared rows in each state. The native checker
// independently ties these multisets to live and restored observations.
function match(a,b,added) {
  assert.deepEqual(a.roots,b.roots);
  assert.deepEqual(a.profile,b.profile);
  assert.deepEqual(a.exposure,b.exposure);
  assert.deepEqual(a.phases.start,b.phases.start);
  const ids=added.map(name=>b.groups.get(name));
  for (let i=0;i<=2*a.profile.edits.length;i++) {
    const file=i?'state-'+i+'.rows':'after.rows';
    const lines=s=>readFileSync(join(s.run,file),'utf8').trim().split('\n').sort();
    const old=lines(a), next=lines(b);
    const strip=rows=>rows.filter(row=>!ids.some(id=>row.split(' ')[1].endsWith('/'+id)));
    assert.deepEqual(strip(old),strip(next),file);
    const remaining=new Set(next);
    assert.equal(remaining.size,next.length);
    for (const row of old) assert(remaining.delete(row),file+' lost '+row);
    assert(remaining.size>0);
  }
}


// Independent first-tick check. Retain the old target times its weight,
// subtract any old term for each changed field and add its new term.
function influence(a,b,added) {
  const fields=added.map(name=>[a.fields.get(a.groups.get(name)),b.fields.get(b.groups.get(name))]);
  const shares=new Map();
  let maxError=0;
  for (const i of entries(a.roots)) {
    const target=a.phases.request[i].map(x=>x*a.weights[i]);
    let weight=a.weights[i], direct=false;
    for (const [before,after] of fields) {
      const w=after.reads.get(i);
      if (!w) continue;
      direct=true;
      const old=before?.reads.get(i)??0;
      weight+=w-old;
      const key=[old?'prior':'gained',w+'/'+b.weights[i]].join(' ');
      shares.set(key,(shares.get(key)??0)+1);
      for (const d of axes) target[d]+=w*after.position[d]-(old?old*before.position[d]:0);
    }
    assert.equal(weight,b.weights[i]);
    if (!direct) assert.deepEqual(a.phases.request[i],b.phases.request[i]);
    maxError=Math.max(maxError,distance(target.map(x=>x/weight),b.phases.request[i]));
  }
  console.log('changed field read weights',Object.fromEntries(shares),'max linear residual',maxError.toExponential(3));
}


// Diagnostic for indirect differences only. Test the first-tick ray against
// the captured held spans, including the next retained cell at a rounded contact.
function contacts(run,i) {
  const {start,request,tick1}=run.phases, q=request[i];
  const v=axes.map(d=>f(start[i][d]-q[d]));
  const norm=sum(v.map(x=>x*x)), trace=[];
  let time=0;
  for (;;) {
    const exact=axes.map(d=>q[d]+time*v[d]), rounded=exact.map(publish);
    let exit=time, blocker=-1;
    for (let j=0;j<tick1.length;j++) {
      if (j===i || (j>i && !same(start[j],request[j]))) continue;
      const p=tick1[j], span2=(run.radius[i]+run.radius[j])**2;
      const delta=axes.map(d=>exact[d]-p[d]);
      const c=sum(delta.map(x=>x*x))-span2;
      if (c<0) {
        const b=sum(axes.map(d=>delta[d]*v[d]));
        const end=time+(Math.sqrt(Math.max(0,b*b-norm*c))-b)/norm;
        if (end>exit || blocker<0) blocker=j;
        exit=Math.max(exit,end);
      } else if (blocker<0 && sum(axes.map(d=>(rounded[d]-p[d])**2))<span2) blocker=j;
    }
    if (blocker<0) {
      assert.deepEqual(rounded,tick1[i],run.label+' contact '+i);
      return trace;
    }
    trace.push([blocker,exit]);
    if (exit===time) {
      exit=Math.min(...rounded.map((x,d)=>{
        if (!v[d]) return Infinity;
        word[0]=x;
        const up=v[d]>0, steps=bits[0]&2 ? 0.5 : 1.5;
        bits[0]+=(x<0)!==up ? 1 : -1;
        const spacing=x===0?Math.sign(v[d])*2**-149:word[0]-x;
        const t=(x+steps*spacing-q[d])/v[d];
        return Math.max(time,t)+Math.max(1,Math.abs(t))*2**-50;
      }));
    }
    assert(Number.isFinite(exit) && exit>time);
    time=exit;
  }
}

// For an unchanged request, test whether the achieved position from
// either run would hit an earlier claim in the other run.
function indirect(a,b,is) {
  let changed=0,witnesses=0;
  for (const i of is) {
    assert.deepEqual(a.phases.request[i],b.phases.request[i]);
    if (same(a.phases.tick1[i],b.phases.tick1[i])) continue;
    changed++;
    const traces=[contacts(a,i),contacts(b,i)];
    let overlap=false;
    for (const [x,y] of [[a,b],[b,a]]) {
      const j=y.phases.tick1.findIndex((p,j)=>j<i && distance(x.phases.tick1[i],p)<x.radius[i]+y.radius[j]);
      if (j<0) continue;
      if (!witnesses) console.log('first indirect',i,x.roots[i].key,'placed difference',
        fmt(distance(x.phases.tick1[i],y.phases.tick1[i])),x.label,'pose overlaps',y.label,j,y.roots[j].key);
      witnesses++;
      overlap=true;
      break;
    }
    if (!overlap) console.log('clear in both, exact contact trace',i,a.roots[i].key,
      'placed difference',distance(a.phases.tick1[i],b.phases.tick1[i]).toExponential(6),
      'last three [blocker, exit]',JSON.stringify(traces.map(t=>t.slice(-3))));
  }
  console.log('unchanged request, changed placement',changed,'cross-run conflicts',witnesses,'both rays verified for each');
}

const members=(run,name)=>run.fields.get(run.groups.get(name)).members;
const ids=field=>field.map(([i])=>i);
const centre=(pos,field)=>{
  const mass=sum(field.map(([,w])=>w));
  return axes.map(d=>sum(field.map(([i,w])=>pos[i][d]*w))/mass);
};
const distances=(pos,field)=>{
  const c=centre(pos,field);
  return pos.map(p=>distance(p,c));
};
const avg=(is,get)=>mean(is.map(get));
const count=(is,get)=>is.filter(get).length;

function summary(a,b,sets,field,examples) {
  const {start}=a.phases, all=entries(start);
  const delta=(phase,i)=>distance(a.phases[phase][i],b.phases[phase][i]);
  const moved=(run,phase,i)=>distance(start[i],run.phases[phase][i]);
  const held=(run,i)=>run.blocked[i]>=0;
  console.log('\n'+a.label,'to',b.label,'same starts, paths and spans',all.length);
  console.log('group n | mean step request A B, placed A B | mean paired difference request, placed | changed request, placed | blocked A B');
  for (const [name,is] of Object.entries(sets)) {
    console.log(name,is.length,values(['request','tick1'].flatMap(p=>[a,b].map(s=>avg(is,i=>moved(s,p,i))))),
      values(['request','tick1'].map(p=>avg(is,i=>delta(p,i)))),
      ...['request','tick1'].map(p=>count(is,i=>delta(p,i)>0)),...[a,b].map(s=>count(is,i=>held(s,i))));
  }
  console.log('phase | paired mean distances to fixed roster by group | contextual reads',
    ...[a,b].map(s=>[...s.groups.keys()].join('/')||'-'));
  const results={};
  for (const p of ['start','request',...Object.keys(a.phases).filter(n=>!['start','request'].includes(n))]) {
    const pair=[a,b].map(run=>distances(run.phases[p],field));
    results[p]=pair;
    console.log(p,values(Object.values(sets).flatMap(is=>pair.map(dist=>avg(is,i=>dist[i])))),
      ...[a,b].map(run=>Object.values(run.links[p]??{}).join('/')||'-'));
  }
  console.log('example | total read weight A B | start, request A B, placed A B, refold A B distances | paired request, placed, refold differences | first overlapping entries A B');
  for (const key of examples) {
    const i=a.roots.findIndex(r=>r.key==='linguistics:'+key);
    assert(i>=0);
    console.log(key,a.weights[i],b.weights[i],values([results.start[0][i],
      ...['request','tick1','refold'].flatMap(p=>results[p].map(ds=>ds[i])),delta('request',i),delta('tick1',i),delta('refold',i)]),
      a.blocked[i],b.blocked[i]);
  }
  console.log('group | nearer after change at request, tick1, refold | median paired position difference at tick1');
  for (const [name,is] of Object.entries(sets)) {
    const sorted=is.map(i=>delta('tick1',i)).sort((x,y)=>x-y);
    console.log(name,...['request','tick1','refold'].map(p=>count(is,i=>results[p][1][i]<results[p][0][i])),
      fmt((sorted[Math.floor((is.length-1)/2)]+sorted[Math.floor(is.length/2)])/2));
  }
}

const seven=['en:0037','fr:0037','fa:06F7'];
const covered = (name,root) => study(name,join(root,'covered'),join(root,'covered-catalogue'));
const old=await covered('#657',prior), now=await covered('#658',current);
match(old,now,['Number']);
influence(old,now,['Number']);
const number=members(now,'Number'), original=members(old,'Number');
const all=entries(now.roots), previous=new Set(ids(original)), present=new Set(ids(number));
const gained=all.filter(i=>present.has(i) && !previous.has(i));
assert.deepEqual(ids(original).filter(i=>!present.has(i)),[]);
const outside=all.filter(i=>!present.has(i));
indirect(old,now,outside);
const groups={gained,prior:ids(original),outside};
summary(old,now,groups,number,[...seven,'ar:0667','fr:00B2','fr:00B3','fr:0041']);

const runs=[];
for (const label of ['uses','systems','shared'])
  runs.push(await study(label,join(decimal,label),join(decimal,label+'-run')));
const [uses,systems,shared]=runs;
const systemsAdded=[...systems.groups.keys()];
match(uses,systems,systemsAdded);
match(systems,shared,['decimal-digit']);
influence(uses,systems,systemsAdded);
influence(systems,shared,['decimal-digit']);
const digits=members(shared,'decimal-digit'), selected=new Set(ids(digits));
const components=systemsAdded.map(name=>systems.fields.get(systems.groups.get(name)));
const union=components.flatMap(k=>k.members);
assert.equal(union.length,digits.length);
assert.deepEqual(new Map(union),new Map(digits));
const decimalField=shared.fields.get(shared.groups.get('decimal-digit'));
const combined=axes.map(d=>sum(components.map(k=>k.total*k.position[d]))/decimalField.total);
console.log('system-weighted vs published decimal centre residual',
  distance(combined,decimalField.position).toExponential(3));
const subgroups={digits:ids(digits),rest:entries(shared.roots).filter(i=>!selected.has(i))};
for (const name of systemsAdded) subgroups[name]=ids(members(systems,name));
console.log('own-system mean distance | uses systems shared');
for (const name of systemsAdded) {
  const field=members(systems,name);
  for (const p of ['start','request','tick1','refold']) {
    console.log(name,p,values(runs.map(s=>{
      const ds=distances(s.phases[p],field);
      return avg(ids(field),i=>ds[i]);
    })));
  }
}
for (const [left,right] of [[uses,systems],[systems,shared]])
  summary(left,right,subgroups,digits,[...seven,'fr:0041']);
