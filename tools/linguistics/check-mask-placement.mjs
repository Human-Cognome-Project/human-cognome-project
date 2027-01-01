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

// Enumerate intersecting segments geometrically, independent of the
// kernel's alternating half-row masks. Require exact loads in address order.
function checkWords(a,previous,staged,counts) {
  const {lo,hi}=a;
  const expected=[],published=branches(previous),pending=branches(staged);
  const liveGroups=branches(published),stagedGroups=branches(pending);
  let parent=-1,upper=-1;
  for (let x=lo[0];x<hi[0];++x) for (let y=lo[1];y<hi[1];++y)
    for (let z=lo[2]&~31;z<hi[2];z+=32) {
      const base=address([x,y,z]),group=(base>>>5)&~31;
      if (parent!==group) {
        parent=group;
        const top=(group>>>5)&~31;
        if (upper!==top) {
          upper=top;
          expected.push(['upper',top,word(liveGroups,top)],['tempUpper',top,word(stagedGroups,top)]);
        }
        const current=word(published,group),temporary=word(pending,group);
        if (current) expected.push(['branch',group,current]);
        if (temporary) expected.push(['pending',group,temporary]);
        ++counts.groups;
        if (!current && !temporary) ++counts.emptyGroups;
      }
      const live=word(previous,base),proposed=word(staged,base);
      if (live) expected.push(['32',base,live]);
      if (proposed) expected.push(['4',base,proposed]);
      ++counts.segments;
      if (!live && !proposed) ++counts.empty;
    }
  assert.deepEqual(a.words,expected,'bounded upper, parent and leaf reads');
  for (const [source] of a.words) ++counts[source];
  assert.equal(a.probes,0,'single-cell occupancy probe in search');
  assert.equal(new Set(a.spans.map(([slot])=>slot)).size,a.spans.length,'duplicate span test');
  assert.deepEqual(a.cells,sorted([...previous,...staged].filter(c=>contains(a,c))));
  a.published=published;
  a.previous=previous;
  a.staged=new Set(staged);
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

// LLVM reports the element width, local index and container offset
// relative to this single tree. Each nested container ends in one u32.
const lines=file=>createInterface({input:createReadStream(file)});
const stride=bytes=>32*bytes+4;
async function* decoded(file) {
  const levels=new Map();
  for (const [leaf,parent,upper] of [[32,'branch','upper'],[4,'pending','tempUpper']]) {
    const layout={parent,upper,branchBytes:stride(leaf),groupBytes:stride(stride(leaf))};
    for (const width of [leaf,layout.branchBytes,layout.groupBytes]) levels.set(width,layout);
  }
  // The first group operation can follow direct leaf accesses.
  for await (const line of lines(file)) {
    if (!line.startsWith('mask ')) continue;
    const fields=line.split(' '),width=Number(fields[2]),layout=levels.get(width);
    assert(layout,'unexpected mask element width');
    if (width!==layout.groupBytes) continue;
    layout.origin=Number(fields.at(-1));
    assert(Number.isSafeInteger(layout.origin) && layout.origin>=0);
    if (levels.get(4).origin!==undefined && levels.get(32).origin!==undefined) break;
  }
  // Compare logical data and mask bytes to #667's 8192-branch layout.
  // The existing parent bits now sit in the 256 group containers.
  for (const [name,width] of [['published',32],['provisional',4]]) {
    const {origin,branchBytes,groupBytes}=levels.get(width);
    assert.notEqual(origin,undefined);
    const before=8192*branchBytes+8192/8,after=256*groupBytes+256/8;
    console.log(name,'SNode payload bytes before',before,'after',after,'added',after-before);
  }
  for await (const line of lines(file)) {
    if (!line.startsWith('mask ')) {
      yield line;
      continue;
    }
    const fields=line.split(' '),offset=Number(fields.pop());
    const width=Number(fields[2]),local=Number(fields[3]);
    const {origin,groupBytes,branchBytes,upper,parent}=levels.get(width);
    if (width===groupBytes) {
      assert.equal(offset,origin);
      assert(Number.isInteger(local) && local>=0 && local<256);
      fields[2]=upper;
    } else {
      const group=Math.floor((offset-origin)/groupBytes);
      const branch=((offset-origin)%groupBytes)/branchBytes;
      assert(group>=0 && group<256 && Number.isInteger(branch) && branch>=0 && branch<32);
      assert(Number.isInteger(local) && local>=0 && local<32);
      if (width===branchBytes) {
        assert.equal(branch,0);
        fields[2]=parent;
        fields[3]=group*32+local;
      } else fields[3]=(group*32+branch)*32+local;
    }
    yield fields.join(' ');
  }
}

const branches=cells=>new Set([...cells].map(c=>c>>>5));

// Replay first arrivals and last departures in each hierarchy. A fit
// may discard and rebuild provisional claims before publication.
function maintenance(previous,next,events,traced,totals) {
  const live=new Set(previous),expected=[];
  // Recompute the leaf and parent state immediately before an insertion
  // or after a removal. No parent read is needed for a surviving branch.
  function transition(cell,entering) {
    const branch=cell>>>5,leaf=word(live,cell&~31);
    if (traced) expected.push(['word',cell,leaf]);
    if (leaf) return;
    if (!entering) expected.push(['remove',branch]);
    const parent=word(branches(live),branch&~31);
    if (traced) expected.push(['parentWord',branch,parent]);
    if (!parent) expected.push([entering?'open':'close',branch>>>5]);
    if (entering) expected.push(['add',branch]);
  }
  for (const [op,cell] of events) {
    if (op==='set') {
      assert(!live.has(cell));
      transition(cell,true);
      expected.push([op,cell]);
      live.add(cell);
    } else if (op==='clear') {
      expected.push([op,cell]);
      assert(live.delete(cell));
      transition(cell,false);
    }
  }
  assert.deepEqual(live,next);
  assert.deepEqual(events,expected,'hierarchy maintenance reads and writes');
  const changes={open:[],close:[],add:[],remove:[]};
  for (const [op,address] of events) {
    ++totals[op];
    changes[op]?.push(address);
  }
  return changes;
}

const maintenanceCounts=()=>({word:0,parentWord:0,open:0,close:0,add:0,remove:0,set:0,clear:0});
function reportMaintenance(name,t,traced) {
  console.log(name,'maintenance leaf reads',traced?t.word:'untraced',
    'parent reads',traced?t.parentWord:'untraced','leaf + / -',t.set,t.clear,
    'parent + / -',t.add,t.remove,'upper + / -',t.open,t.close);
}

export async function verify(file,frames) {
  let previous=new Set(),add=[],remove=[],stage=0,drop=0,total=0,retired=0,transient=0,n=0;
  let input,attempt,attempts=[],searches=0,reads=0,probes=0,tests=0,visits=0,outside=0;
  const staged=new Set(),walks=particleWalks();
  const counts={upper:0,tempUpper:0,branch:0,pending:0,32:0,4:0,groups:0,emptyGroups:0,segments:0,empty:0};
  const outsideBySource={32:0,4:0};
  const publishedTotals=maintenanceCounts(),temporaryTotals=maintenanceCounts();
  let events=[],temporary=[];
  for await (const line of decoded(file)) {
    if (walks.consume(line)) continue;
    if (line.startsWith('mask probe ')) {
      if (attempt) ++attempt.probes;
      else {
        const width=line.split(' ')[2];
        assert(width==='32' || width==='4');
        ++outsideBySource[width];
        ++outside;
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
        attempt={slot:values[0],input:input.xyz,lo:values.slice(1,4),hi:values.slice(4),words:[],probes:0,cells:[],spans:[]};
      } else if (op==='cell') attempt.cells.push(values[0]);
      else if (op==='span') attempt.spans.push(values);
      else {
        assert.equal(op,'end');
        assert.equal(attempt.slot,values[0]);
        checkWords(attempt,previous,staged,counts);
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
      const [,,width,cell,bits]=line.split(' ');
      if (attempt) attempt.words.push([width,Number(cell),Number(bits)]);
      else {
        assert(['32','4','branch','pending'].includes(width));
        const trace=width==='32' || width==='branch'?events:temporary;
        trace.push([width==='32' || width==='4'?'word':'parentWord',Number(cell),Number(bits)]);
      }
      continue;
    }
    if (line.startsWith('mask ')) {
      assert(!attempt);
      const [,op,width,address]=line.split(' '),cell=Number(address);
      assert(['add','remove'].includes(op));
      if (width==='upper' || width==='tempUpper') {
        (width==='upper'?events:temporary).push([op==='add'?'open':'close',cell]);
      } else if (width==='branch' || width==='pending') {
        (width==='branch'?events:temporary).push([op,cell]);
      } else {
        (width==='32'?events:temporary).push([op==='add'?'set':'clear',cell]);
        if (width==='32') (op==='add'?add:remove).push(cell);
        else if (op==='add') {
          assert(!staged.has(cell) && !previous.has(cell));
          staged.add(cell);
          ++stage;
        } else {
          assert(staged.delete(cell));
          ++drop;
        }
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
      if (searches) {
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
    }
    const next=new Set(cells);
    assert.equal(next.size,cells.length);
    assert.deepEqual(sorted(add),difference(next,previous),label+' activations');
    assert.deepEqual(sorted(remove),difference(previous,next),label+' deactivations');
    const changes=maintenance(previous,next,events,searches>0,publishedTotals);
    const was=branches(previous),now=branches(next);
    assert.deepEqual(sorted(changes.add),difference(now,was));
    assert.deepEqual(sorted(changes.remove),difference(was,now));
    assert.deepEqual(sorted(changes.open),difference(branches(now),branches(was)));
    assert.deepEqual(sorted(changes.close),difference(branches(was),branches(now)));
    const scratch=maintenance(new Set(),new Set(),temporary,searches>0,temporaryTotals);
    if (!frames || label==='tick 2')
      console.log('groups',label,'entered',changes.open.join(',')||'none',
        'left',changes.close.join(',')||'none','provisional + / -',scratch.open.length,scratch.close.length);
    temporary=[];
    events=[];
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
  assert.equal(n,frames?.length??14);
  assert.equal(events.length+temporary.length,0);
  assert.equal(temporaryTotals.open,temporaryTotals.close);
  reportMaintenance('published',publishedTotals,searches>0);
  reportMaintenance('provisional',temporaryTotals,searches>0);
  assert.equal(add.length+remove.length+stage+drop,0);
  console.log('mask',n,'frames, live + / -',total,retired,'temporary + / -',transient,transient);
  if (frames) assert(searches>0,'missing fit trace');
  if (searches) {
    walks.report();
    for (const [name,upper,parent,leaf] of [['published','upper','branch',32],['provisional','tempUpper','pending',4]])
      console.log(name,'upper words',counts[upper],'parent words',counts[parent],'leaf words',counts[leaf],
        'skipped groups',counts.groups-counts[parent],'skipped leaves',counts.segments-counts[leaf],
        'direct probes outside searches and walks',outsideBySource[leaf]);
    console.log('groups',counts.groups,'skipped in both',counts.emptyGroups);
    console.log('segments',counts.segments,'skipped in both',counts.empty);
    assert(outside>0,'missing per-cell probe instrumentation');
    console.log('searches',searches,'words',reads,'individual probes',probes,
      'occupied cells',visits,'span tests',tests,'other probes outside searches and walks',outside);
  }
}

let blocked=0,provisionalOnly=0;
export function reportBlockers() {
  console.log('blocked attempts',blocked,'all blockers in provisional-only branches',provisionalOnly);
  assert.equal(blocked,184);
  assert.equal(provisionalOnly,41);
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
      if (onlyStaged) ++provisionalOnly;
    }
    if (after.command==='tick' && after.completed_tick===2 && bodies[i].record===4)
      console.log('ray',step,'centre',cell(rounded),'words',a.reads,'individual probes',a.probes,
        'occupied',a.cells.join(',')||'none','span tests',expected.length,'slots',expected.map(h=>h.slot).join(',')||'none',
        'blockers',blockers.join(',')||'none','exact/rounded',a.spans.map(([,x,y])=>x+'/'+y).join(','));
  }
  if (i===bodies.length-1) assert.equal(queue.length,0,'unaccounted attempts');
}

if (import.meta.main) await verify(process.argv[2]);
