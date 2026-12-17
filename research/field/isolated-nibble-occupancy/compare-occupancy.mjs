import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

const [directory, pointDirectory] = process.argv.slice(2);
const ticks = [0, 1, 2, 3, 4, 8, 16, 32, 64];
const numbers = (file, dir=directory) => fs.readFileSync(path.join(dir,file),'utf8')
  .trim().split('\n').slice(1).map(line => {
    const [backend, byte, tick, ...coordinates] = line.split(',');
    const pose = coordinates.map(Number);
    return { backend, byte, tick: Number(tick), high: pose.slice(0,3), low: pose.slice(3,6), distance: pose[6] };
  });
const pointRuns = numbers('byte-trajectories.csv', pointDirectory);
const occupiedRuns = numbers('byte-trajectories.csv');
const key = ({backend, byte, tick}) => [backend,byte,tick].join('/');
const point = new Map(pointRuns.map(row => [key(row),row]));
assert.equal(point.size,2 * 256 * ticks.length);
assert.equal(occupiedRuns.length,point.size);
const difference = (a,b) => a.map((value,index) => value-b[index]);
const cases=occupiedRuns.map(row => {
  const archived = point.get(key(row));
  assert(archived,`missing archived row for ${key(row)}`);
  assert(row.distance>=0);
  assert.deepEqual(row.high,archived.high);
  assert.deepEqual(row.low,archived.low);
  const signedGap = row.distance-1;
  if (row.tick===0) assert.equal(signedGap,1);
  return {...row,point:archived.distance,gap:Math.max(0,signedGap),overlap:Math.max(0,-signedGap)};
});
assert.equal(new Set(cases.map(key)).size,point.size);
const float = hex => Buffer.from(hex,'hex').readFloatBE();
function counters(stem) {
  return fs.readFileSync(path.join(directory,stem+'.log'),'utf8').split('\n')
    .flatMap(line => {
      const m=line.match(/^nibble-occupancy (\d+) (\d+) (\d+) ([a-f0-9]{8})$/);
      return m ? [{tick:Number(m[1]),tested:Number(m[2]),clamped:Number(m[3]),proposedOverlap:float(m[4])}] : [];
    });
}
function centres(stem) {
  return fs.readFileSync(path.join(directory,stem+'.jsonl'),'utf8').trim().split('\n').map(line => {
    const event=JSON.parse(line);
    assert.equal(event.status,'ok');
    const frame = Object.fromEntries(event.observation.particles.map(row =>
      [row.id.split('/').slice(2).join('/'),row.position]));
    return {tick:event.completed_tick, distance:Math.hypot(...difference(frame['1'],frame['0'])),
      high:difference(frame['0'],frame['']),low:difference(frame['1'],frame[''])};
  });
}
const contacts = {};
const near = {};
for (const backend of ['cpu','cuda']) {
  contacts[backend] = Object.fromEntries(['all','DD','D0'].map(selection => {
    const samples = counters(backend+'-'+selection);
    assert.deepEqual(samples.map(row => row.tick),Array.from({length:64}, (_,i) => i+1));
    assert(samples.every(row=>row.tested===(selection==='all'?256:1)));
    return [selection, {
      tested:samples.reduce((sum,row)=>sum+row.tested,0),
      clamped:samples.reduce((sum,row)=>sum+row.clamped,0),
      proposedOverlap:Math.max(...samples.map(row=>row.proposedOverlap))}];
  }));
  near[backend] = Object.fromEntries(['DD','D0'].map(selection => {
    const pointStem = `near-${backend}-point-${selection}`;
    const occupiedStem = `near-${backend}-occupied-${selection}`;
    const free = centres(pointStem);
    const limited = centres(occupiedStem);
    const updates = counters(occupiedStem);
    assert.deepEqual(counters(pointStem),[]);
    assert.deepEqual(free.map(row=>row.tick),[0,1,2]);
    assert.equal(limited[0].distance,free[0].distance);
    assert(limited[0].distance>1 && free[1].distance<1);
    assert.deepEqual(updates.map(row=>row.tick),[1,2]);
    assert(updates.every(row=>row.tested===1 && row.clamped===1));
    assert(limited.slice(1).every(row=>row.distance===1 && row.high[0]===-0.5 && row.low[0]===0.5));
    assert.equal(updates[0].proposedOverlap,1-free[1].distance);
    return [selection,{initial:free[0].distance,pointTickOne:free[1].distance,
      occupiedTickOne:limited[1].distance,projectedOverlapTickOne:updates[0].proposedOverlap}];
  }));
}
assert.deepEqual(near.cpu,near.cuda);
assert.deepEqual(contacts.cpu,contacts.cuda);
for (const backend of ['cpu','cuda']) {
  const event=JSON.parse(fs.readFileSync(path.join(directory,`near-${backend}-occupied-D0.jsonl`),'utf8').split('\n')[1]);
  const high=event.observation.particles.find(row=>row.id.endsWith('/0'));
  const leafField=event.live_fields.find(field=>field.kind===0 &&
    field.object===high.definition &&
    event.participation.some(row=>row.field_record===field.record && row.occurrence===high.id));
  assert.deepEqual(high.position,[-0.5,0,0]);
  assert.deepEqual(leafField.position,high.position);
}
const cpu = cases.filter(row=>row.backend==='cpu');
const cuda = cases.filter(row=>row.backend==='cuda').map(row=>({...row,backend:'cpu'}));
assert.deepEqual(cpu,cuda);

const extent = values => [Math.min(...values),Math.max(...values)];
const summary = ticks.map(tick => {
  const current = cpu.filter(row=>row.tick===tick);
  const equal = current.filter(row=>row.byte[0]===row.byte[1]);
  const unequal = current.filter(row=>row.byte[0]!==row.byte[1]);
  assert.equal(equal.length,16);
  assert.equal(unequal.length,240);
  const signatures = new Map(current.map(row=>[row.byte,row]));
  const reversalExceptions = [];
  for (const a of unequal.filter(row=>row.byte[0]<row.byte[1])) {
    const b=signatures.get(a.byte[1]+a.byte[0]);
    if (a.gap!==b.gap || difference(a.high,b.high).some(i=>i!==0) ||
        difference(a.low,b.low).some(i=>i!==0))
      reversalExceptions.push([a.byte,b.byte]);
  }
  const equalPoint=extent(equal.map(row=>row.point)), unequalPoint=extent(unequal.map(row=>row.point));
  const equalGap=extent(equal.map(row=>row.gap)), unequalGap=extent(unequal.map(row=>row.gap));
  return {tick,equalPoint,unequalPoint,equalGap,unequalGap,
    pointDifference: unequalPoint[0]-equalPoint[0], gapDifference: unequalGap[0]-equalGap[0],
    exactContact:current.filter(row=>row.distance===1).length,
    overlapping:current.filter(row=>row.overlap>0).length,
    maxOverlap:Math.max(...current.map(row=>row.overlap)),
    maxCentreChange:Math.max(...current.map(row=>Math.abs(row.distance-row.point))),
    reversalExceptions};
});
const header='backend,byte,tick,point_distance,occupied_high_x,occupied_high_y,occupied_high_z,occupied_low_x,occupied_low_y,occupied_low_z,occupied_distance,surface_gap,overlap_depth';
const rows=cases.map(row=>[row.backend,row.byte,row.tick,row.point,...row.high,...row.low,
  row.distance,row.gap,row.overlap].join(','));
fs.writeFileSync(path.join(directory,'nibble-surface-gaps.csv'),[header,...rows].join('\n')+'\n');
fs.writeFileSync(path.join(directory,'occupancy-summary.json'),JSON.stringify({summary,contacts,near},null,2)+'\n');
console.log(JSON.stringify({summary,contacts,near},null,2));
