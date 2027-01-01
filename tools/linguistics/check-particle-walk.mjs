// Private CPU diagnostic. Parallel workers can interleave their events,
// so compare the complete multiset of reads and visits for each pass.
import assert from 'node:assert/strict';

// Derive occupied words independently from cell numbers. For bounded
// searches, test the rectangular extent of each child container.
export function words(cells,box) {
  const levels=Array.from({length:5},()=>new Map());
  const begin=box?box.lo[0]>>>4:0,end=box?Math.ceil(box.hi[0]/16):128;
  for (let w=begin;w<end;++w) levels[0].set(w*32,0);
  for (const cell of cells) for (let k=0;k<5;++k) {
    const index=cell>>>(20-5*k),base=index-index%32;
    if (box) {
      const start=base*2**(20-5*k);
      const xyz=[start>>>21,(start>>>10)&2047,start&1023];
      const size=[[16,2048,1024],[1,1024,1024],[1,32,1024],[1,1,1024],[1,1,32]][k];
      if (xyz.some((x,d)=>x>=box.hi[d] || x+size[d]<=box.lo[d])) continue;
    }
    levels[k].set(base,((levels[k].get(base)??0)|(1<<(index&31)))>>>0);
  }
  return levels;
}
const counts=()=>({passes:0,reads:[0,0,0,0,0],probes:0,visits:0,prior:0});
function check(w,expected,prior,total) {
  assert.deepEqual(w.visits.sort((a,b)=>a.slot-b.slot),expected,'occupied slot visits');
  const targets=prior.toSorted((a,b)=>a-b);
  assert.deepEqual(w.prior.sort((a,b)=>a-b),targets,'prior targets');
  assert.deepEqual(w.probes.sort((a,b)=>a-b),targets,'unexpected or missing cell probe');
  assert.deepEqual(w.reads,words(expected.map(v=>v.cell)),'published word reads');
  w.reads.forEach((level,k)=>total.reads[k]+=level.size);
  ++total.passes;
  total.probes+=w.probes.length-prior.length;
  total.visits+=w.visits.length;
  total.prior+=prior.length;
}

export function particleWalks() {
  const totals={motion:counts(),observation:counts()};
  let active,previous=[],passes=[];
  return {
    consume(line) {
      if (!active && !line.startsWith('walk ')) return false;
      const [kind,op,x,y,z]=line.split(' ');
      if (kind==='mask') {
        assert.equal(x[0],'P','walk read provisional tree');
        const k=Number(x[1]),cell=Number(y);
        if (op==='probe') {
          assert.equal(k,4);
          active.probes.push(cell);
        } else {
          assert.equal(op,'word');
          const reads=active.reads[k];
          assert(cell%32===0 && !reads.has(cell),'duplicate or unaligned word');
          reads.set(cell,Number(z));
        }
      } else {
        assert.equal(kind,'walk');
        if (op==='begin') {
          assert(!active);
          active={name:x,reads:Array.from({length:5},()=>new Map()),probes:[],visits:[],prior:[]};
        } else if (op==='visit') active.visits.push({cell:Number(x)>>>0,slot:Number(y)});
        else if (op==='prior') active.prior.push(Number(x)>>>0);
        else {
          assert.equal(op,'end');
          assert.equal(x,active.name);
          passes.push(active);
          active=undefined;
        }
      }
      return true;
    },
    frame(tick,rows) {
      const next=rows.map(({cell,slot})=>({cell,slot}));
      assert.deepEqual(passes.map(p=>p.name),tick?['motion','observation']:['observation']);
      if (tick) check(passes.shift(),previous,[],totals.motion);
      check(passes.shift(),next,tick?previous.map(v=>v.cell):[],totals.observation);
      previous=next;
    },
    report() {
      assert(!active && !passes.length);
      for (const [name,t] of Object.entries(totals))
        console.log(name,'passes',t.passes,'words',t.reads.join('/'),
          'discovery probes',t.probes,'visits',t.visits,'prior probes',t.prior);
    },
  };
}
