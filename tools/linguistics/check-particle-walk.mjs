// Private CPU diagnostic. Parallel workers can interleave their events,
// so compare the complete multiset of reads and visits for each pass.
import assert from 'node:assert/strict';

const extent=64**3;
const counts=()=>({passes:0,upper:0,parents:0,words:0,probes:0,visits:0,prior:0,multiple:0,high:0});

function check(w,expected,prior,total) {
  assert.deepEqual(w.visits.sort((a,b)=>a.slot-b.slot),expected,'occupied slot visits');
  const targets=prior.toSorted((a,b)=>a-b);
  assert.deepEqual(w.prior.sort((a,b)=>a-b),targets,'prior targets');
  assert.deepEqual(w.probes.sort((a,b)=>a-b),targets,'unexpected or missing cell probe');
  // Derive each level independently from the publication. Only the
  // upper level is dense in the trace.
  const upper=new Uint32Array(extent/32768),parents=new Map(),leaves=new Map();
  const put=(words,index)=>{
    const base=index&~31;
    words.set(base,((words.get(base)??0)|(1<<(index&31)))>>>0);
  };
  for (const {cell} of expected) {
    const group=cell>>>10;
    upper[group>>>5]|=1<<(group&31);
    put(parents,cell>>>5);
    put(leaves,cell);
  }
  assert.equal(w.upper.size,upper.length,'upper word count');
  for (const [base,bits] of w.upper)
    assert.equal(bits,upper[base>>>5],'group membership');
  assert.deepEqual(w.parents,parents,'missing, extra or incorrect parent word');
  assert.deepEqual(w.words,leaves,'missing, extra or incorrect leaf word');
  for (const bits of w.words.values()) {
    if (bits & (bits-1)) ++total.multiple;
    if (bits>>>31) ++total.high;
  }
  ++total.passes;
  total.upper+=w.upper.size;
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
        const upper=x==='upper',parent=x==='branch',cell=Number(y);
        assert(upper || parent || x==='32','only the published hierarchy may be read');
        const limit=upper?extent/1024:parent?extent/32:extent;
        assert(Number.isInteger(cell) && cell>=0 && cell<limit);
        if (op==='probe') {
          assert.equal(x,'32','unexpected single group or branch check');
          active.probes.push(cell);
        } else {
          assert.equal(op,'word');
          const reads=upper?active.upper:parent?active.parents:active.words;
          assert(cell%32===0 && !reads.has(cell),'duplicate or unaligned word');
          reads.set(cell,Number(z));
        }
      } else {
        assert.equal(kind,'walk');
        if (op==='begin') {
          assert(!active);
          active={name:x,upper:new Map(),parents:new Map(),words:new Map(),probes:[],visits:[],prior:[]};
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
        console.log(name,'passes',t.passes,'upper words',t.upper,'branch words',t.parents,'leaf words',t.words,
          'skipped groups',t.upper*32-t.parents,'skipped branches',t.upper*1024-t.words,'discovery probes',t.probes,
          'visits',t.visits,'prior probes',t.prior,'multi-bit words',t.multiple,'high bits',t.high);
    },
  };
}
