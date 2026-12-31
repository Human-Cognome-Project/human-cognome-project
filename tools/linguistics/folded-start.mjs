import assert from 'node:assert/strict';
import {createReadStream,readFileSync,writeFileSync} from 'node:fs';
import {createInterface} from 'node:readline';
import {join} from 'node:path';
import {path,rows} from '../viewport/tests/function-rows.mjs';
import {createHash} from 'node:crypto';

const [root,out]=process.argv.slice(2);
const run=join(root,'covered-catalogue');
const context=JSON.parse(readFileSync(join(run,'after.context')));
const {roots}=JSON.parse(readFileSync(join(root,'covered/study.json')));
const declaration=readFileSync(join(run,'after.rows'),'utf8');
const hash=createHash('sha256').update(declaration).digest('hex');
const review=readFileSync(new URL('./as-class-trace.txt',import.meta.url),'utf8');
assert(review.split('\n').some(s=>s.includes('covered-catalogue states') && s.includes(hash)));
const frames=[];
const input=createReadStream(join(run,'ordinary-run/live.jsonl'));
for await (const line of createInterface({input,crlfDelay:Infinity})) {
  const e=JSON.parse(line);
  if (!e.observation) continue;
  const o=e.observation;
  assert.equal(o.source.owner,'composed_snode');
  assert.equal(e.actual_backend,'native_cpu');
  for (const k of ['revision','selection']) assert.equal(o.source[k],context.composed_recipe[k]);
  assert.equal(e.completed_tick,frames.length);
  assert.deepEqual(rows(e),declaration.trim().split('\n').sort());
  assert.equal(o.particles.length,roots.length);
  const points=o.particles.map((p,i)=>{
    assert.equal(p.exposure,'aggregate');
    assert.equal(path(p.id),String(i));
    assert.equal(path(p.definition),roots[i].glyph);
    assert.equal(+p.exact_mass,roots[i].mass);
    assert.equal(e.live_occurrences[i].id,p.id);
    return {position:p.position,definition:p.definition,mass:+p.exact_mass,radius:e.live_occurrences[i].span_radius};
  });
  frames.push(points);
  if (frames.length===2) break;
}
input.destroy();
assert.equal(frames.length,2);
writeFileSync(join(out,'start.json'),JSON.stringify({context,roots:frames[0],first:frames[1].map(p=>p.position)}));
