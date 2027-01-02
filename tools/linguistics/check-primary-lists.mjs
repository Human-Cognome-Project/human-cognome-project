// CPU trace for the fixed primary layout. Classify by element width,
// never by chunk bytes. Directory and traversal costs remain separate.
import assert from 'node:assert/strict';
import {createReadStream} from 'node:fs';
import {createInterface} from 'node:readline';

export async function* listRequests(file) {
  const totals=new Map(),data=new Map();
  let expected,pool,verified=false;
  let gc=false,unlinks=0,direct=0,searches=0,probes=0,maximum=0;
  for await (const line of createInterface({input:createReadStream(file)})) {
    const [kind,value,element]=line.split(' ');
    if (kind==='gc') {
      assert.equal(value,gc?'end':'begin');
      gc=!gc;
    } else if (kind==='page' || kind==='chunk') {
      const bytes=Number(value),width=Number(element);
      assert([4,64,132,520,1028,132144].includes(width),'unexpected list width');
      const name=width===64?'traversal':width!==4?'data':gc?'free':'recycled';
      const t=totals.get(name)??{chunks:0,bytes:0,pages:0};
      if (kind==='page') {
        assert.equal(bytes,4096);
        t.pages+=bytes;
      } else {
        const elements=bytes/width;
        assert(Number.isSafeInteger(elements) && elements>0 && !(elements&(elements-1)));
        t.sizes??=new Map();
        t.sizes.set(bytes,(t.sizes.get(bytes)??0)+1);
        t.chunks++;
        t.bytes+=bytes;
        if (name==='data') data.set(width,(data.get(width)??0)+1);
      }
      totals.set(name,t);
    } else if (kind==='direct') {
      direct++;
    } else if (kind==='locate') {
      const count=Number(value);
      assert(Number.isInteger(count) && count>=1 && count<=131072);
      searches++;
      probes+=count;
      maximum=Math.max(maximum,count);
    } else {
      if (kind==='pool' && value==='done') {
        const match=/^pool done requested=(\d+) cursor=(\d+) reserved=(\d+)$/.exec(line);
        assert(match,'incomplete host pool totals');
        pool=match.slice(1).map(Number);
      }
      if (kind==='done' && value.startsWith('pools=')) expected=line;
      if (kind==='verified') verified=true;
      if (kind==='mask' && value==='unlink') unlinks++;
      yield line;
    }
  }
  assert(!gc);
  assert.equal(searches+direct,unlinks,'one recovered index per pointer release');
  for (const [width,min] of [[132,1],[520,6],[1028,1]]) assert(data.get(width)>=min);
  // The standalone control independently enumerates actual native requests.
  if (expected) {
    assert(verified);
    const names=['data','free','recycled'];
    const summary=names.map(name=>{
      const t=totals.get(name);
      return name+'='+t.bytes+'/'+t.chunks;
    });
    const pages=names.reduce((sum,name)=>sum+totals.get(name).pages,0);
    assert.equal(expected.split(' ').slice(2).join(' '),summary.join(' ')+' pages='+pages);
    // The allocation control takes its origin after tree setup and warmup.
    if (pool) {
      const [requested,cursor,reserved]=pool;
      assert.equal(requested,names.reduce((n,name)=>n+totals.get(name).bytes,pages));
      assert(cursor>=requested);
      console.log('host requested',requested,'cursor',cursor,'padding',cursor-requested,'reserved delta',reserved);
    }
  }
  for (const [name,t] of totals) {
    assert(t.chunks && t.pages);
    console.log(name,'chunks',t.chunks,'bytes',t.bytes,'page bytes',t.pages,
      'count x bytes', [...t.sizes].sort(([a],[b])=>a-b).map(([n,k])=>k+'x'+n).join(' '));
  }
  console.log('ptr2index searches',searches,'probes',probes,'max',maximum,'direct',direct);
}

if (import.meta.main) for await (const line of listRequests(process.argv[2])) {
  if (line.startsWith('verified ')) console.log(line);
}
