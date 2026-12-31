// Offline measurement of achieved native frames and independently reconstructed requests.
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';

const [prior,current,out]=process.argv.slice(2);
const read=(...parts)=>readFileSync(join(...parts),'utf8');
const json=(...parts)=>JSON.parse(read(...parts));
const digest=data=>createHash('sha256').update(data).digest('hex');
const {roots,classes,additions}=json(current,'covered/study.json');
assert.deepEqual(json(prior,'covered/study.json').roots,roots);
const start=json(out,'start.json');
const pin=start.context.composed_recipe;
const all=roots.map((_,i)=>i);
const keys=new Map(roots.map((r,i)=>[r.key,i]));
assert.equal(keys.size,roots.length);
const examples=['en:0037','fr:0037','fa:06F7','ar:0667','fr:00B2','fr:0041']
  .map(key=>keys.get('linguistics:'+key));
const address=name=>additions.find(row=>row[1]===name && ['systems','shared'].includes(row[0]))[2];
const membership=id=>'membership/00000000-0000-0000-0000-000000000000/'+id;

function inventory(dir,trace) {
  const rows=read(dir,'covered-catalogue/after.rows');
  const review=readFileSync(new URL(trace,import.meta.url),'utf8');
  assert(review.split('\n').some(s=>s.includes('covered-catalogue states') && s.includes(digest(rows))));
  return rows.trim().split('\n').sort();
}
const expected=inventory(current,'as-class-trace.txt');
const old=inventory(prior,'as-trace.txt');
function sources(rows,id) {
  return rows.filter(s=>s.startsWith('S '+membership(id)+' ')).map(s=>{
    const parts=s.split(' ');
    return [+parts[2],+parts[4]];
  }).sort((a,b)=>a[0]-b[0]);
}
const number=sources(expected,classes.N);
const original=new Set(sources(old,classes.N).map(([i])=>i));
const hasNumber=new Set(number.map(([i])=>i));
const groups=[all.filter(i=>hasNumber.has(i)&&!original.has(i)),[...original],all.filter(i=>!hasNumber.has(i))];
const whole=roots.map((r,i)=>[i,r.mass]);
const decimal=new Map(sources(expected,address('decimal-digit')));
assert.deepEqual([number.length,decimal.size,...groups.map(g=>g.length)],[235,233,220,15,2930]);

// Match within each language pair and numbering system. Require the same
// ten AS roles on both sides and verify the actual weighted reads.
const latin=sources(expected,address('latn'));
const languages=new Map();
for (const [i,w] of latin) {
  const {roles,language,mass}=roots[i];
  assert.equal(roles.length,1);
  assert(w===mass && decimal.get(i)===w && hasNumber.has(i));
  for (const id of [roles[0],language]) assert(expected.includes('S '+membership(id)+' '+i+' 0 '+w));
  if (!languages.has(language)) languages.set(language,new Map());
  languages.get(language).set(roles[0],i);
}
const sets=[...languages.values()];
const pairs=[];
for (const [i,a] of sets.entries()) for (const b of sets.slice(i+1)) {
  assert.equal(a.size,10);
  assert.deepEqual(new Set(a.keys()),new Set(b.keys()));
  const same=[],other=[];
  for (const [x,j] of a) for (const [y,k] of b) (x===y?same:other).push([j,k]);
  pairs.push({same,other});
}
assert.equal(pairs.length,190);
const sum=xs=>xs.reduce((a,b)=>a+b,0);
const mean=xs=>sum(xs)/xs.length;
const sd=xs=>{const m=mean(xs);return Math.sqrt(mean(xs.map(x=>(x-m)**2)));};
const fmt=xs=>xs.map(x=>x.toFixed(5)).join(' ');
const distance=(a,b)=>Math.hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);
const average=rows=>rows[0].map((_,i)=>mean(rows.map(r=>r[i])));
const rms=xs=>Math.sqrt(mean(xs.map(x=>x*x)));
const diff=(a,b)=>a.map((x,i)=>x-b[i]);
function distances(points,members) {
  const total=sum(members.map(([,w])=>w));
  const centre=[0,1,2].map(d=>sum(members.map(([i,w])=>points[i][d]*w))/total);
  return points.map(p=>distance(p,centre));
}
function correlation(xs,ys) {
  const x=mean(xs),y=mean(ys);
  return mean(xs.map((v,i)=>(v-x)*(ys[i]-y)))/(sd(xs)*sd(ys));
}
function checkRows({entries,links,fields}) {
  const bySlot=new Map(fields.map(([slot,kind,key])=>[slot,['definition','ordinal','membership'][kind]+'/'+key]));
  const rows=[...bySlot.values()].map(name=>'F '+name);
  for (const [k,slot,ordinal,w] of links) {
    const i=entries[slot],pair=bySlot.get(k)+' '+i+' ';
    rows.push('S '+pair+ordinal+' '+w,'R '+pair+'0 0 '+w+' '+roots[i].mass);
  }
  rows.sort();
  assert.equal(rows.length,expected.length);
  rows.forEach((row,i)=>assert.equal(row,expected[i]));
}
function frame(data,offset,slots) {
  return slots.map(s=>Array.from(data.subarray(offset+3*s,offset+3*s+3)));
}
function measure(p,q,prev,slots) {
  const toNumber=distances(p,number);
  const request=distances(q,number);
  const radial=distances(p,whole);
  const stationary=all.map(i=>!distance(prev[i],q[i]));
  const movers=all.filter(i=>!stationary[i]).sort((a,b)=>slots[a]-slots[b]);
  const rank=movers.map((_,i)=>i);
  const compare=points=>pairs.map(({same,other})=>[same,other].map(ps=>mean(ps.map(([i,j])=>distance(points[i],points[j])))));
  const paired=compare(p), requested=average(compare(q));
  const gaps=paired.map(([a,b])=>b-a);
  const sameDistances=pairs.flatMap(({same})=>same.map(([i,j])=>distance(p[i],p[j])));
  const metrics=[...groups.flatMap(g=>[mean(g.map(i=>request[i])),mean(g.map(i=>toNumber[i]))]),
    correlation(rank,movers.map(i=>radial[i])),movers.length,mean(all.map(i=>distance(prev[i],p[i]))),
    ...average(paired),mean(gaps),sd(gaps),gaps.filter(x=>x>0).length,sd(sameDistances),
    distance(p[examples[0]],p[examples[1]]),distance(p[examples[0]],p[examples[2]])];
  return {metrics,gaps,sameDistances,requested,examples:examples.flatMap(i=>[request[i],toNumber[i]])};
}

console.log('Warm',pin.selection,pin.revision,'fields from',digest(read(current,'covered-catalogue/after.rows')));
console.log('Latin same/different AS pairs',pairs.length*10,pairs.length*90,'language pairs',pairs.length);
console.log('examples',examples.map(i=>i+'='+roots[i].key).join(' '));
const windows=[[1,1],[10,10],[81,100],[481,500],[981,1000]];
const results={};
for (const arm of ['catalogue','alternate','reverse','shuffle']) {
  const meta=json(out,arm+'.json');
  const {entries,fields,ticks}=meta;
  assert.equal(meta.backend,'native_cpu');
  assert.equal(meta.owner,'composed_snode');
  assert.equal(meta.selection,pin.selection);
  assert.equal(meta.revision,pin.revision);
  assert.equal(ticks,1000);
  assert.deepEqual(entries.toSorted((a,b)=>a-b),all);
  if (arm!=='shuffle') assert.deepEqual(entries,arm==='reverse'?all.toReversed():all);
  else assert.notDeepEqual(entries,all);
  checkRows(meta);
  const slots=[];
  entries.forEach((i,s)=>slots[i]=s);
  const raw=readFileSync(join(out,arm+'.f32'));
  const data=new Float32Array(raw.buffer,raw.byteOffset,raw.length/4);
  const buf=readFileSync(join(out,arm+'.requests'));
  const requests=new Float32Array(buf.buffer,buf.byteOffset,buf.length/4);
  const stride=3*(entries.length+fields.length);
  assert.equal(data.length,(ticks+1)*stride);
  assert.equal(requests.length,ticks*entries.length*3);
  const pose=t=>frame(data,t*stride,slots);
  const request=t=>frame(requests,(t-1)*entries.length*3,slots);
  const initial=pose(0),first=request(1);
  const originalPos=start.roots.map(p=>p.position);
  if (arm==='alternate') {
    const spheres=ps=>ps.map((p,i)=>[...p,start.roots[i].radius].join(',')).sort();
    assert.deepEqual(spheres(initial),spheres(originalPos));
    assert(distance(initial[0],initial[1])!==distance(originalPos[0],originalPos[1]));
  } else assert.deepEqual(initial,originalPos);
  if (arm==='catalogue') assert.deepEqual(pose(1),start.first);
  const centres=frame(data,3*entries.length,fields.map((_,i)=>i));
  const base=results.catalogue??{first,centres,fields};
  assert.deepEqual(fields,base.fields);
  const change=(a,b)=>{const ds=a.map((p,i)=>distance(p,b[i]));return [ds.filter(Boolean).length,Math.max(...ds)];};
  console.log('\n',arm,meta.backend,'slot SHA256',digest(JSON.stringify(entries)),'frame SHA256',digest(raw));
  console.log('changed count/max vs catalogue for start, centres, requests',
    ...change(initial,originalPos),...change(centres,base.centres),...change(first,base.first));
  console.log('example slots',examples.map(i=>slots[i]).join(' '));
  const init=measure(initial,first,initial,slots);
  console.log('start same other gap spatialSD positive samePairSD en-fr en-fa',fmt(init.metrics.slice(9)));
  const runs=[init];
  console.log('ticks | gained prior outside (request fit) | moving rank r, movers | same other gap spatialSD positive samePairSD en-fr en-fa | step, gap temporalSD (scientific) | requested same other');
  for (const [lo,hi] of windows) {
    const samples=[];
    for (let t=lo;t<=hi;++t) samples.push(measure(pose(t),request(t),pose(t-1),slots));
    const avg=key=>average(samples.map(s=>s[key]));
    const row={requested:avg('requested'),metrics:avg('metrics'),examples:avg('examples'),gaps:avg('gaps'),sameDistances:avg('sameDistances')};
    runs.push(row);
    console.log(lo+'-'+hi,fmt(row.metrics.toSpliced(8,1)),row.metrics[8].toExponential(4),sd(samples.map(s=>s.metrics[11])).toExponential(4),fmt(row.requested));
  }
  console.log('example Number distances (request fit)');
  for (const k of [1,3,4,5]) console.log(windows[k-1].join('-'),fmt(runs[k].examples));
  results[arm]={first,centres,fields,runs};
}
console.log('\nMatched differences vs catalogue | RMS across 190 language gaps, RMS across 1900 same-AS distances, correlation of same-AS distances');
for (const arm of ['alternate','reverse','shuffle']) results[arm].runs.forEach((row,k)=>{
  const ref=results.catalogue.runs[k];
  console.log(arm,k?windows[k-1].join('-'):'start',fmt([rms(diff(row.gaps,ref.gaps)),
    rms(diff(row.sameDistances,ref.sameDistances)),correlation(row.sameDistances,ref.sameDistances)]));
});
