// Offline replay of one native fit against the captured held spans.
import assert from 'node:assert/strict';
const sum = a => a.reduce((s,x) => s+x,0);
const distance = (a,b) => Math.hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);
const axes = [0,1,2];
const f = Math.fround;
const word = new Float32Array(1), bits = new Uint32Array(word.buffer);
export function publish(x) {
  word[0] = x;
  bits[0] = (bits[0]+((bits[0]>>>1)&1)) & ~1;
  return word[0];
}
const same = (a,b) => distance(a,b)===0;

// An exposed child starts its ray at the carried pose. Stationarity
// still compares the request with the actual preceding position.
export function contacts(run,i,origin=run.phases.start[i],onAttempt) {
  const {start,request,tick1}=run.phases, q=request[i];
  const v=axes.map(d=>f(origin[d]-q[d]));
  const norm=sum(v.map(x=>x*x)), trace=[];
  let time=0;
  for (;;) {
    const exact=axes.map(d=>q[d]+time*v[d]), rounded=exact.map(publish);
    onAttempt?.(exact,rounded);
    let exit=time, blocker=-1;
    for (let j=0;j<tick1.length;j++) {
      if (j===i || (j>i && !same(start[j],request[j]))) continue;
      const p=tick1[j], span2=(run.radius[i]+run.radius[j])**2;
      const delta=axes.map(d=>exact[d]-p[d]);
      const c=sum(delta.map(x=>x*x))-span2;
      if (c<0) {
        const b=sum(axes.map(d=>delta[d]*v[d]));
        const end=time+(Math.sqrt(Math.max(0,b*b-norm*c))-b)/norm;
        if (end>exit || blocker<0) blocker=j;
        exit=Math.max(exit,end);
      } else if (blocker<0 && sum(axes.map(d=>(rounded[d]-p[d])**2))<span2) blocker=j;
    }
    if (blocker<0) {
      assert.deepEqual(rounded,tick1[i],run.label+' contact '+i);
      return trace;
    }
    trace.push([blocker,exit]);
    if (exit===time) {
      exit=Math.min(...rounded.map((x,d)=>{
        if (!v[d]) return Infinity;
        word[0]=x;
        const up=v[d]>0, steps=bits[0]&2 ? 0.5 : 1.5;
        bits[0]+=(x<0)!==up ? 1 : -1;
        const spacing=x===0?Math.sign(v[d])*2**-149:word[0]-x;
        const t=(x+steps*spacing-q[d])/v[d];
        return Math.max(time,t)+Math.max(1,Math.abs(t))*2**-50;
      }));
    }
    assert(Number.isFinite(exit) && exit>time);
    time=exit;
  }
}
