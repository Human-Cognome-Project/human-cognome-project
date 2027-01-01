// Private CPU diagnostic. Parallel workers can interleave their events,
// so compare the complete multiset of reads and visits for each pass.
import assert from 'node:assert/strict';

const extent=64**3;
const counts=()=>({passes:0,parents:0,words:0,probes:0,visits:0,prior:0,multiple:0,high:0});

function check(w,expected,prior,total) {
  assert.deepEqual(w.visits.sort((a,b)=>a.slot-b.slot),expected,'occupied slot visits');
  const targets=prior.toSorted((a,b)=>a-b);
  assert.deepEqual(w.prior.sort((a,b)=>a-b),targets,'prior targets');
  assert.deepEqual(w.probes.sort((a,b)=>a-b),targets,'unexpected or missing cell probe');
  // Rebuild both levels from the publication alone. Every returned
  // branch word and exactly the leaf words it selects must be present.
  const parents=new Uint32Array(extent/1024),leaves=new Map();
  for (const {cell} of expected) {
    const branch=cell>>>5,base=branch*32;
    parents[branch>>>5]|=1<<(branch&31);
    leaves.set(base,((leaves.get(base)??0)|(1<<(cell&31)))>>>0);
  }
  assert.equal(w.parents.size,parents.length,'branch word count');
  for (const [base,bits] of w.parents)
    assert.equal(bits,parents[base>>>5],'branch membership');
  assert.deepEqual(w.words,leaves,'missing, extra or incorrect leaf word');
  for (const bits of w.words.values()) {
    if (bits & (bits-1)) ++total.multiple;
    if (bits>>>31) ++total.high;
  }
  ++total.passes;
  total.parents+=w.parents.size;
  total.words+=w.words.size;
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
        const parent=x==='branch',cell=Number(y);
        assert(parent || x==='32','only the published hierarchy may be read');
        assert(Number.isInteger(cell) && cell>=0 && cell<(parent?extent/32:extent));
        if (op==='probe') {
          assert(!parent,'unexpected single branch check');
          active.probes.push(cell);
        } else {
          assert.equal(op,'word');
          const reads=parent?active.parents:active.words;
          assert(cell%32===0 && !reads.has(cell),'duplicate or unaligned word');
          reads.set(cell,Number(z));
        }
      } else {
        assert.equal(kind,'walk');
        if (op==='begin') {
          assert(!active);
          active={name:x,parents:new Map(),words:new Map(),probes:[],visits:[],prior:[]};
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
        console.log(name,'passes',t.passes,'branch words',t.parents,'leaf words',t.words,
          'skipped branches',t.parents*32-t.words,'discovery probes',t.probes,
          'visits',t.visits,'prior probes',t.prior,'multi-bit words',t.multiple,'high bits',t.high);
    },
  };
}
