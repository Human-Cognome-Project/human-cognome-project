// The runtime logs actual word loads and atomics. The fit kernel marks
// attempts, enumerated bits and exact/rounded span tests separately.
import assert from 'node:assert/strict';
import {createReadStream} from 'node:fs';
import {createInterface} from 'node:readline';
import {particleWalks} from './check-particle-walk.mjs';
import {contacts} from './placement-ray.mjs';

const sorted=values=>[...values].sort((a,b)=>a-b);
const difference=(a,b)=>sorted([...a].filter(x=>!b.has(x)));
const ticks=new Map();
const address=([x,y,z])=>(x*64+y)*64+z;
const contains=({lo,hi},cell)=>{
  const coords=[cell>>12,(cell>>6)&63,cell&63];
  return coords.every((x,d)=>lo[d]<=x && x<hi[d]);
};
const word=(cells,base)=>{
  let bits=0;
  for (const cell of cells) if (cell>=base && cell<base+32) bits|=1<<(cell-base);
  return bits>>>0;
};

// Check observed loads against the preceding occupied set and actual
// provisional bit changes. No scan over individual empty addresses.
function checkWords(a,previous,staged) {
  const {lo,hi}=a;
  const expected=[];
  for (let x=lo[0];x<hi[0];++x) for (let y=lo[1];y<hi[1];++y)
    for (let z=lo[2]&~31;z<hi[2];z+=32) {
      const base=address([x,y,z]);
      expected.push([32,base,word(previous,base)],[4,base,word(staged,base)]);
    }
  assert.deepEqual(a.words,expected,'published and provisional words');
  assert.equal(a.probes,0,'single-cell occupancy probe in search');
  assert.deepEqual(a.cells,sorted([...previous,...staged].filter(c=>contains(a,c))));
  a.reads=a.words.length;
  delete a.words;
}

function candidates(a,held) {
  const expected=held.filter(h=>contains(a,h.cell)).sort((l,r)=>l.cell-r.cell);
  assert.deepEqual(a.spans.map(s=>s[0]),expected.map(h=>h.slot),'held candidates');
  return expected;
}

function frameSearches(e,attempts,previous) {
  if (e.command==='tick') {
    ticks.set(e.completed_tick,attempts);
    return;
  }
  // Replay the random edit rays from just their initial FP32 inputs.
  // Survivors are stationary, even when their slots follow the mover.
  const bodies=e.live_occurrences.toSorted((a,b)=>a.record-b.record);
  const old=new Set(previous?.live_occurrences.map(b=>b.record));
  const pos=new Map(e.observation.particles.map(p=>[p.id,p.position]));
  const tick1=bodies.map(b=>pos.get(b.id));
  const inputs=new Map(attempts.map(a=>[a.slot,a.input]));
  assert.deepEqual([...inputs.keys()],bodies.filter(b=>!old.has(b.record)).map(b=>b.record));
  const request=bodies.map((b,i)=>old.has(b.record)?tick1[i]:inputs.get(b.record).slice(0,3));
  const start=request.map((q,i)=>{
    const input=inputs.get(bodies[i].record);
    return input?q.map((x,d)=>x+input[d+3]):q;
  });
  const run={radius:bodies.map(b=>b.span_radius),phases:{start,request,tick1},label:e.command};
  for (const [i,b] of bodies.entries()) {
    const steps=[];
    if (!old.has(b.record)) contacts(run,i,start[i],(exact,rounded)=>steps.push({exact,rounded}));
    ray(run,i,steps,bodies,e,e,attempts);
  }
}

export async function verify(file,frames) {
  let previous=new Set(),add=[],remove=[],stage=0,drop=0,total=0,retired=0,transient=0,n=0;
  let input,attempt,attempts=[],searches=0,reads=0,probes=0,tests=0,visits=0,outside=0;
  const staged=new Set(),walks=particleWalks();
  for await (const line of createInterface({input:createReadStream(file)})) {
    if (walks.consume(line)) continue;
    if (line.startsWith('mask probe ')) {
      if (attempt) ++attempt.probes;
      else ++outside;
      continue;
    }
    if (line.startsWith('fit ')) {
      const [,op,...args]=line.split(' ');
      const values=args.map(Number);
      if (op==='input') {
        assert(!attempt && values.length===7);
        input={slot:values[0],xyz:[...new Float32Array(Int32Array.from(values.slice(1)).buffer)]};
      } else if (op==='begin') {
        assert(!attempt && input.slot===values[0]);
        attempt={slot:values[0],input:input.xyz,lo:values.slice(1,4),hi:values.slice(4),words:[],probes:0,cells:[],spans:[]};
      } else if (op==='cell') attempt.cells.push(values[0]);
      else if (op==='span') attempt.spans.push(values);
      else {
        assert.equal(op,'end');
        assert.equal(attempt.slot,values[0]);
        checkWords(attempt,previous,staged);
        ++searches;
        reads+=attempt.reads;
        visits+=attempt.cells.length;
        probes+=attempt.probes;
        tests+=attempt.spans.length;
        attempts.push(attempt);
        attempt=undefined;
      }
      continue;
    }
    if (line.startsWith('mask word ')) {
      attempt.words.push(line.split(' ').slice(2).map(Number));
      continue;
    }
    if (line.startsWith('mask ')) {
      assert(!attempt);
      const [,op,width,address]=line.split(' '),cell=Number(address);
      assert(['add','remove'].includes(op) && ['4','32'].includes(width));
      if (width==='32') (op==='add'?add:remove).push(cell);
      else if (op==='add') {
        assert(!staged.has(cell) && !previous.has(cell));
        staged.add(cell);
        ++stage;
      } else {
        assert(staged.delete(cell));
        ++drop;
      }
      continue;
    }
    let label,cells;
    if (frames) {
      const e=JSON.parse(line);
      if (!e.observation) continue;
      label=e.command+' '+e.completed_tick;
      assert.deepEqual(e.native_work,frames[n].native_work);
      frameSearches(e,attempts,frames[n-1]);
      walks.frame(e.command==='tick',e.native_work.primary.visits);
      cells=e.native_work.primary.visits.map(v=>v.cell);
    } else {
      assert(line.startsWith('frame '));
      const parts=line.split(' ');
      label=parts[1];
      cells=parts.slice(2).map(Number);
      if (searches) walks.frame(label==='tick',cells.map((cell,slot)=>({cell,slot})));
    }
    const next=new Set(cells);
    assert.equal(next.size,cells.length);
    assert.deepEqual(sorted(add),difference(next,previous),label+' activations');
    assert.deepEqual(sorted(remove),difference(previous,next),label+' deactivations');
    assert.equal(staged.size,0);
    assert.equal(stage,drop);
    if (!frames || label==='tick 2')
      console.log('mask',label,'live + / -',add.length,remove.length,'temporary + / -',stage,drop);
    total+=add.length;
    retired+=remove.length;
    transient+=stage;
    previous=next;
    ++n;
    attempts=[]; add=[]; remove=[]; stage=drop=0;
  }
  assert(!attempt && !attempts.length);
  assert.equal(n,frames?.length??8);
  assert.equal(add.length+remove.length+stage+drop,0);
  console.log('mask',n,'frames, live + / -',total,retired,'temporary + / -',transient,transient);
  if (frames) assert(searches>0,'missing fit trace');
  if (searches) {
    walks.report();
    assert(outside>0,'missing per-cell probe instrumentation');
    console.log('searches',searches,'words',reads,'individual probes',probes,
      'occupied cells',visits,'span tests',tests,'other probes outside searches and walks',outside);
  }
}

// Independent #661 replay. Derive occupancy from surviving stationary
// particles and earlier accepted slots, without treating old poses as held.
export function ray(run,i,attempts,bodies,before,after,queue=ticks.get(after.completed_tick)) {
  const {start,request,tick1}=run.phases;
  const {focus,units,pitch}=before.native_work.primary;
  const anchor=request[bodies.findIndex(b=>b.record===focus)];
  const reach=run.radius[i]+Math.max(...run.radius);
  const axis=(x,d)=>Math.min(63,Math.max(0,32+Math.floor((x-anchor[d])/units/pitch)));
  const cell=p=>address(p.map(axis));
  const held=[];
  for (const [j,p] of tick1.entries())
    if (j<i || (j>i && start[j].every((x,d)=>x===request[j][d])))
      held.push({slot:bodies[j].record,cell:cell(p),j});
  for (const [step,{exact,rounded}] of attempts.entries()) {
    const a=queue.shift();
    assert.equal(a.slot,bodies[i].record);
    assert.deepEqual(a.input.slice(0,3),request[i]);
    assert.deepEqual(a.lo,exact.map((x,d)=>axis(Math.min(x,rounded[d])-reach,d)));
    assert.deepEqual(a.hi,exact.map((x,d)=>1+axis(Math.max(x,rounded[d])+reach,d)));
    const expected=candidates(a,held);
    const blockers=[];
    for (const [k,{slot,j}] of expected.entries()) {
      const span=run.radius[i]+run.radius[j];
      const inside=p=>Number(p.reduce((s,x,d)=>s+(x-tick1[j][d])**2,0)<span**2);
      const flags=[inside(exact),inside(rounded)];
      assert.deepEqual(a.spans[k],[slot,...flags],'exact and rounded blockers');
      if (flags.some(Boolean)) blockers.push(slot);
    }
    assert.equal(blockers.length>0,step+1<attempts.length);
    if (after.command==='tick' && after.completed_tick===2 && bodies[i].record===4)
      console.log('ray',step,'centre',cell(rounded),'words',a.reads,'individual probes',a.probes,
        'occupied',a.cells.join(',')||'none','span tests',expected.length,'slots',expected.map(h=>h.slot).join(',')||'none',
        'blockers',blockers.join(',')||'none','exact/rounded',a.spans.map(([,x,y])=>x+'/'+y).join(','));
  }
  if (i===bodies.length-1) assert.equal(queue.length,0,'unaccounted attempts');
}

if (import.meta.main) await verify(process.argv[2]);
