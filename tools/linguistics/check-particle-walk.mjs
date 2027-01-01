// Private CPU diagnostic. Parallel workers can interleave their events,
// so compare the complete multiset of reads and visits for each pass.
import assert from 'node:assert/strict';

const extent=64**3;
const structFor=true;
const counts=()=>({passes:0,words:0,probes:0,visits:0,prior:0});

function check(w,expected,prior,total) {
  const cells=expected.map(v=>v.cell);
  assert.deepEqual(w.visits.sort((a,b)=>a.slot-b.slot),expected,'occupied slot visits');
  assert.deepEqual(w.prior.sort((a,b)=>a-b),prior.slice().sort((a,b)=>a-b),'prior targets');
  // Only the targeted checks may add probes to the traversal. Check their
  // addresses too, since each prior cell may still have an occupant.
  for (const cell of prior) assert(w.probes[cell]-- > 0,'missing prior probe');
  if (structFor) {
    assert.equal(w.words.size,0);
    assert(w.probes.every(n=>n===1),'expected one discovery probe per address');
  } else {
    assert.equal(w.words.size,extent/32);
    const wanted=new Uint32Array(extent/32);
    for (const cell of cells) wanted[cell>>>5]|=1<<(cell&31);
    for (const [base,bits] of w.words) assert.equal(bits,wanted[base>>>5],'published word');
    assert(w.probes.every(n=>n===0),'unexpected discovery probe');
  }
  ++total.passes;
  total.words+=w.words.size;
  total.probes+=w.probeCount-prior.length;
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
        assert.equal(x,'32','only the published mask may be read');
        const cell=Number(y);
        assert(Number.isInteger(cell) && cell>=0 && cell<extent);
        if (op==='probe') {
          ++active.probes[cell];
          ++active.probeCount;
        } else {
          assert.equal(op,'word');
          assert(cell%32===0 && !active.words.has(cell),'duplicate or unaligned word');
          active.words.set(cell,Number(z));
        }
      } else {
        assert.equal(kind,'walk');
        if (op==='begin') {
          assert(!active);
          active={name:x,words:new Map(),probes:new Uint32Array(extent),probeCount:0,visits:[],prior:[]};
        } else if (op==='visit') active.visits.push({cell:Number(x),slot:Number(y)});
        else if (op==='prior') active.prior.push(Number(x));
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
        console.log(name,'passes',t.passes,'words',t.words,'discovery probes',t.probes,
          'visits',t.visits,'prior probes',t.prior);
    },
  };
}
