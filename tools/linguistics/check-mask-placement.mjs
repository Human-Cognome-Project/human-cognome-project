// The runtime logs actual word loads and atomics. The fit kernel marks
// attempts, enumerated bits and exact/rounded span tests separately.
import assert from 'node:assert/strict';
import {createReadStream} from 'node:fs';
import {createInterface} from 'node:readline';
import {particleWalks,words} from './check-particle-walk.mjs';
import {contacts} from './placement-ray.mjs';

const sorted=values=>[...values].sort((a,b)=>a-b);
const difference=(a,b)=>sorted([...a].filter(x=>!b.has(x)));
const ticks=new Map();
const address=([x,y,z])=>(x*2048+y)*1024+z;
const contains=({lo,hi},cell)=>{
  const coords=[cell>>>21,(cell>>>10)&2047,cell&1023];
  return coords.every((x,d)=>lo[d]<=x && x<hi[d]);
};
const word=(cells,base)=>{
  let bits=0;
  for (const cell of cells) if (cell>=base && cell<base+32) bits|=1<<(cell-base);
  return bits>>>0;
};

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

// The CPU fork logs the local index and SNode id. Match every actual
// call (including implicit writes) to the kernel's full prefix. Parallel
// workers can interleave their records during published walks.
async function* decoded(file) {
  const nodes=new Map(),balance=new Map(),chunks=[];
  const count=(key,n)=>balance.set(key,(balance.get(key)??0)+n);
  let level=0;
  for await (const line of createInterface({input:createReadStream(file)})) {
    const [kind,op,x,y,z,id]=line.split(' ');
    if (kind==='level') {
      const k=level%5,tree=level<5?'P':'T';
      nodes.set(op,tree+k);
      if (k) nodes.set(x,tree+(k-1)+'*');
      ++level;
    } else if (kind==='chunk') chunks.push(Number(op));
    else if (kind==='mask') {
      const node=nodes.get(id??z);
      assert(node);
      const width=node[0]==='P'?32:4;
      const bytes=node.endsWith('*')?(node[1]==='3'?32*width+4:520):node[1]==='4'?width:16;
      assert.equal(Number(x),bytes,'runtime cell size');
      count([op,node,y,id?z:0].join(),1);
    } else if (kind==='prefix') {
      const node=nodes.get(x),code=Number(y)>>>0,bits=Number(z)>>>0;
      const pointer=node.endsWith('*');
      const local=pointer?0:node[1]==='0'?code:code%32;
      const call=pointer?(op==='add'?'link':'unlink'):op;
      count([call,node,local,bits].join(),-1);
      yield ['mask',op,node,code,bits].join(' ');
    } else yield line;
  }
  assert.equal(level,10);
  for (const [key,n] of balance) assert.equal(n,0,'runtime mismatch '+key);
  const storage=sorted(chunks.filter(n=>n>65536 && n!==4194304));
  assert.deepEqual(storage,[132,520,520,520,520,520,520,1028].map(n=>n*16384));
  console.log('pointer data chunks',storage.length,'bytes',storage.reduce((a,b)=>a+b));
  console.log('other runtime list chunks in bytes',sorted(chunks.filter(n=>!storage.includes(n))).join(' '));
}

const branches=cells=>new Set([...cells].map(c=>c>>>5));
const counts=()=>Array(5).fill(0);
const metrics=()=>({search:counts(),read:counts(),add:counts(),remove:counts(),probes:0,peak:0});
// Replay the exact maintenance sequence from leaf changes alone. A
// prefix bit and its pointer must change together, never on a sibling edit.
function maintenance(previous,next,events,total,width) {
  const levels=[previous];
  while (levels.length<5) levels.unshift(branches(levels[0]));
  const expected=[];
  const update=(op,k,index)=>{
    const cells=levels[k],parent=index>>>5;
    const write=()=>{
      expected.push([op,String(k),index,0]);
      if (op==='add') {
        assert(!cells.has(index));
        cells.add(index);
      } else assert(cells.delete(index));
    };
    if (op==='remove') write();
    if (k) {
      const bits=word(cells,parent*32);
      expected.push(['word',String(k),index,bits]);
      if (!bits) {
        if (op==='add') update(op,k-1,parent);
        expected.push([op,(k-1)+'*',parent,0]);
        if (op==='remove') update(op,k-1,parent);
      }
    }
    if (op==='add') write();
  };
  levels[4]=new Set(previous);
  for (const [op,k,index] of events) {
    if (k!=='4' || op==='word') continue;
    update(op,4,index);
    const bytes=levels.slice(0,4).reduce((n,s,j)=>n+s.size*(j===3?width:520),0);
    total.peak=Math.max(total.peak,bytes);
  }
  assert.deepEqual(levels[4],next);
  assert.deepEqual(events,expected,'unexpected branch maintenance');
  for (const [op,k] of events)
    if (!k.endsWith('*')) ++total[op==='word'?'read':op][k];
  return levels.map(s=>s.size);
}

export async function verify(file,frames) {
  let previous=new Set(),add=[],remove=[],n=0;
  const empty=()=>Array.from({length:5},()=>new Map());
  let input,attempt,attempts=[],searches=0,tests=0,visits=0;
  const staged=new Set(),walks=particleWalks();
  const events={P:[],T:[]},totals={P:metrics(),T:metrics()};
  for await (const line of decoded(file)) {
    if (walks.consume(line)) continue;
    if (line.startsWith('mask ')) {
      const [,op,node,y,z]=line.split(' '),tree=node[0],k=node.slice(1),index=Number(y);
      if (op==='probe') {
        assert(!attempt && k==='4');
        ++totals[tree].probes;
      } else if (attempt) {
        assert.equal(op,'word');
        const reads=attempt.words[tree][k];
        assert(!reads.has(index));
        reads.set(index,Number(z));
        ++attempt.reads;
        ++totals[tree].search[k];
      } else {
        events[tree].push([op,k,index,Number(z)]);
        if (k==='4' && op!=='word') {
          if (tree==='P') (op==='add'?add:remove).push(index);
          else if (op==='add') {
            assert(!previous.has(index) && !staged.has(index));
            staged.add(index);
          } else assert(staged.delete(index));
        }
      }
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
        attempt={slot:values[0],input:input.xyz,lo:values.slice(1,4),hi:values.slice(4),
          words:{P:empty(),T:empty()},
          probes:0,reads:0,cells:[],spans:[]};
      } else if (op==='cell') attempt.cells.push(values[0]>>>0);
      else if (op==='span') attempt.spans.push(values);
      else {
        assert.equal(op,'end');
        assert.equal(attempt.slot,values[0]);
        assert.deepEqual(attempt.words.P,words(previous,attempt));
        assert.deepEqual(attempt.words.T,words(staged,attempt));
        assert.deepEqual(attempt.cells,sorted([...previous,...staged].filter(c=>contains(attempt,c))));
        attempt.previous=previous;
        attempt.staged=new Set(staged);
        attempt.published=branches(previous);
        ++searches;
        visits+=attempt.cells.length;
        tests+=attempt.spans.length;
        attempts.push(attempt);
        attempt=undefined;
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
      walks.frame(label==='tick',cells.map((cell,slot)=>({cell,slot})));
      if (['overlap','provisional','mixed'].includes(label)) {
        const last=attempts.at(-1);
        assert.equal(last.slot,2);
        assert.deepEqual(last.spans,[[0,1,1]],'slot 0 alone refuses both positions');
        if (label!=='overlap') {
          assert.equal(last.staged.size,1);
          const [blocker]=last.staged;
          assert.equal(last.published.has(blocker>>>5),label==='mixed');
        }
      }
    }
    const next=new Set(cells);
    assert.equal(next.size,cells.length);
    assert.deepEqual(sorted(add),difference(next,previous),label+' activations');
    assert.deepEqual(sorted(remove),difference(previous,next),label+' deactivations');
    const sizes=maintenance(previous,next,events.P,totals.P,1028);
    maintenance(new Set(),new Set(),events.T,totals.T,132);
    if (!frames || label==='tick 2')
      console.log(label,'published population by level',sizes.join('/'),'leaf + / -',add.length,remove.length);
    events.P=[]; events.T=[];
    assert.equal(staged.size,0);
    previous=next;
    ++n;
    attempts=[]; add=[]; remove=[];
  }
  assert(!attempt && !attempts.length && !events.P.length && !events.T.length);
  assert.equal(n,frames?.length??18);
  for (const [tree,t] of Object.entries(totals)) {
    console.log(tree,'search',t.search.join('/'),'maintenance reads',t.read.join('/'),
      'add',t.add.join('/'),'remove',t.remove.join('/'),'other probes',t.probes,'peak linked bytes',t.peak);
    if (tree==='T') assert.deepEqual(t.add,t.remove);
  }
  walks.report();
  console.log('searches',searches,'occupied cells',visits,'span tests',tests);
}

let blocked=0,provisionalOnly=0,crossings=0;
export function reportBlockers() {
  console.log('blocked attempts',blocked,'all blockers in provisional-only branches',provisionalOnly);
  assert.equal(blocked,184);
  assert.equal(provisionalOnly,41);
  assert(crossings>0,'missing provisional-only retry across a branch');
  console.log('provisional-only retries changing branches',crossings);
}

// Independent #661 replay. Derive occupancy from surviving stationary
// particles and earlier accepted slots, without treating old poses as held.
export function ray(run,i,attempts,bodies,before,after,queue=ticks.get(after.completed_tick)) {
  const {start,request,tick1}=run.phases;
  const {focus,units,pitch}=before.native_work.primary;
  const anchor=request[bodies.findIndex(b=>b.record===focus)];
  const reach=run.radius[i]+Math.max(...run.radius);
  const axis=(x,d)=>Math.min(d===2?1023:2047,Math.max(0,(d===2?512:1024)+Math.floor((x-anchor[d])/units/pitch)));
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
    assert.deepEqual(a.staged,new Set(held.map(h=>h.cell).filter(c=>!a.previous.has(c))),
      'provisional claims from stationary and earlier slots');
    const expected=candidates(a,held);
    const blockers=[];
    let onlyStaged=true;
    for (const [k,{slot,j}] of expected.entries()) {
      const span=run.radius[i]+run.radius[j];
      const inside=p=>Number(p.reduce((s,x,d)=>s+(x-tick1[j][d])**2,0)<span**2);
      const flags=[inside(exact),inside(rounded)];
      assert.deepEqual(a.spans[k],[slot,...flags],'exact and rounded blockers');
      if (flags.some(Boolean)) {
        blockers.push(slot);
        const cell=expected[k].cell;
        if (a.published.has(cell>>>5)) onlyStaged=false;
        else assert(a.staged.has(cell),'missing provisional blocker');
      }
    }
    assert.equal(blockers.length>0,step+1<attempts.length);
    if (blockers.length) {
      ++blocked;
      if (onlyStaged) {
        ++provisionalOnly;
        const from=cell(rounded),to=cell(attempts[step+1].rounded);
        if ((from>>>5)!==(to>>>5)) {
          if (!crossings)
            console.log('provisional retry',after.command,'at tick',after.completed_tick,'slot',a.slot,'from',from,'to',to,
              'blockers',expected.filter(h=>blockers.includes(h.slot)).map(h=>[h.slot,h.cell]));
          ++crossings;
        }
      }
    }
    if (after.command==='tick' && after.completed_tick===2 && bodies[i].record===4)
      console.log('ray',step,'centre',cell(rounded),'words',a.reads,'individual probes',a.probes,
        'occupied',a.cells.join(',')||'none','span tests',expected.length,'slots',expected.map(h=>h.slot).join(',')||'none',
        'blockers',blockers.join(',')||'none','exact/rounded',a.spans.map(([,x,y])=>x+'/'+y).join(','));
  }
  if (i===bodies.length-1) assert.equal(queue.length,0,'unaccounted attempts');
}

if (import.meta.main) await verify(process.argv[2]);
