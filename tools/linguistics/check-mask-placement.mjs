// Compare runtime atomics with independently observed occupancy. The 32-byte
// particle and 4-byte tentative slot are the only masks in this study.
import assert from 'node:assert/strict';
import {createReadStream} from 'node:fs';
import {createInterface} from 'node:readline';

const probes=[];
const sorted=values=>[...values].sort((a,b)=>a-b);
const difference=(a,b)=>sorted([...a].filter(x=>!b.has(x)));

export async function verify(file,frames) {
  let previous=new Set(),add=[],remove=[],stage=0,drop=0,total=0,retired=0,transient=0,n=0;
  const staged=new Set();
  for await (const line of createInterface({input:createReadStream(file)})) {
    if (line.startsWith('mask probe ')) {
      // Keep the sequence on the second tick only. Preserve both probes
      // when a published miss requires consulting the temporary index.
      if (frames?.[n]?.command==='tick' && frames[n].completed_tick===2)
        probes.push(line.startsWith('mask probe 32 ')?Number(line.slice(14)):~Number(line.slice(13)));
      continue;
    }
    if (line.startsWith('mask ')) {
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
      cells=e.native_work.primary.visits.map(v=>v.cell);
    } else {
      assert(line.startsWith('frame '));
      const parts=line.split(' ');
      label=parts[1];
      cells=parts.slice(2).map(Number);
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
    add=[]; remove=[]; stage=drop=0;
  }
  assert.equal(n,frames?.length??8);
  assert.equal(add.length+remove.length+stage+drop,0);
  console.log('mask',n,'frames, live + / -',total,retired,'temporary + / -',transient,transient);
}

// Use exact and rounded ray positions from the independent #661 replay,
// including advances to the next rounding cell. Require the complete
// ordered probe sequence for each box.
export function ray(run,i,attempts,hits,bodies,before) {
  const {request,tick1}=run.phases;
  const {focus,units,pitch,visits}=before.native_work.primary;
  const live=new Set(visits.map(v=>v.cell));
  const anchor=request[bodies.findIndex(b=>b.record===focus)];
  const reach=run.radius[i]+Math.max(...run.radius);
  const axis=(x,d)=>Math.min(63,Math.max(0,32+Math.floor((x-anchor[d])/units/pitch)));
  const cell=p=>p.reduce((c,x,d)=>64*c+axis(x,d),0);
  assert(hits.length>0);
  let cursor=0;
  assert.equal(attempts.length,hits.length+1);
  for (const [step,{exact,rounded}] of attempts.entries()) {
    const lo=exact.map((x,d)=>axis(Math.min(x,rounded[d])-reach,d));
    const hi=exact.map((x,d)=>axis(Math.max(x,rounded[d])+reach,d));
    const expected=[];
    let count=0;
    for (let x=lo[0];x<=hi[0];++x) for (let y=lo[1];y<=hi[1];++y) for (let z=lo[2];z<=hi[2];++z) {
      const address=(x*64+y)*64+z;
      expected.push(address);
      if (!live.has(address)) expected.push(~address);
      ++count;
    }
    if (!step) {
      cursor=probes.indexOf(expected[0]);
      while (cursor>=0 && !expected.every((x,j)=>probes[cursor+j]===x))
        cursor=probes.indexOf(expected[0],cursor+1);
    }
    assert(cursor>=0 && expected.every((x,j)=>probes[cursor+j]===x),'missing box '+step);
    cursor+=expected.length;
    const j=hits[step]?.[0]??hits[0][0];
    const span=run.radius[i]+run.radius[j];
    const margin=p=>p.reduce((s,x,d)=>s+(x-tick1[j][d])**2,0)-span**2;
    const clearance=Math.min(margin(exact),margin(rounded));
    assert.equal(clearance<0,step<hits.length);
    console.log('ray',step,'centre',cell(rounded),'box',lo.join(','),'to',hi.join(','),'cells',count,
      'against',cell(tick1[j]),'distance² - span²',clearance,step===hits.length?'accepted':'blocked');
  }
}

if (import.meta.main) await verify(process.argv[2]);
