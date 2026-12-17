import assert from 'node:assert/strict';
import {createReadStream} from 'node:fs';
import {writeFile} from 'node:fs/promises';
import {join} from 'node:path';
import {createInterface} from 'node:readline';

const [evidence, tickText] = process.argv.slice(2);
const ticks = Number(tickText);
if (!evidence || !Number.isSafeInteger(ticks) || ticks < 1)
  throw new Error('usage: node analyze.mjs EVIDENCE TICKS');

const minus = (a, b) => a.map((x, axis) => x - b[axis]);
const norm = v => Math.hypot(...v);
const dot = (a, b) => a.reduce((sum, x, axis) => sum + x * b[axis], 0);
const cross = (a, b) => [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]];
const mean = points => [0, 1, 2].map(axis => points.reduce((sum, p) => sum + p[axis], 0) / points.length);
const pairLabels = count => Array.from({length: count}, (_, a) =>
  Array.from({length: count - a - 1}, (_, k) => [a, a + 1 + k])).flat();

function geometry(points, pairs, span) {
  const centroid = mean(points);
  const slots = points.map(p => minus(p, centroid).map(x => x / span));
  const angles = slots.slice(1, -1).map((point, i) => {
    const a = minus(slots[i], point), b = minus(slots[i + 2], point);
    return Math.acos(Math.max(-1, Math.min(1, dot(a, b) / (norm(a) * norm(b))))) * 180 / Math.PI;
  });
  const a = minus(slots[1], slots[0]), b = minus(slots[2], slots[0]);
  const shape = slots.length === 3 ? {area: norm(cross(a, b)) / 2}
    : {volume: Math.abs(dot(cross(a, b), minus(slots[3], slots[0]))) / 6};
  const distances = pairs.map(([i, j]) => norm(minus(slots[i], slots[j])));
  return {centroid, slots, angles, ...shape, distances, gaps: distances.map(d => d - 1)};
}

async function readTrace(backend, pose) {
  const stream = createInterface({input: createReadStream(join(evidence, `${backend}-${pose}.jsonl`))});
  let meta, stride, points, proposals, masks, last = -1, stop;
  for await (const line of stream) {
    const row = JSON.parse(line);
    if (row.event === 'create') {
      assert(!meta);
      meta = row;
      stride = 3 * (Math.max(...meta.codes.flatMap(code => code.slot_bodies)) + 1);
      points = new Float32Array((ticks + 1) * stride);
      proposals = new Float32Array(points.length);
      masks = new Uint8Array((ticks + 1) * meta.codes.length);
    } else if (row.event === 'stop') {
      stop = row;
    } else {
      assert.equal(row.tick, ++last);
      assert.equal(row.published.length * 3, stride);
      points.set(row.published.flat(), last * stride);
      proposals.set((row.proposed ?? row.published).flat(), last * stride);
      if (row.projected) masks.set(row.projected, last * meta.codes.length);
    }
  }
  assert.equal(meta.actual_backend, `native_${backend}`);
  assert.equal(meta.pose, pose);
  assert.equal(last, ticks);
  assert.equal(stop.tick, last);
  assert.equal(meta.byte_span_base, 2);
  assert.equal(meta.code_units_base, 4);
  const read = (array, tick, record) => {
    const offset = tick * stride + 3 * record;
    return Array.from(array.subarray(offset, offset + 3));
  };
  const span = meta.byte_span_base;
  const band = 2 * meta.surface_allowance_base / span;
  const shapeFor = (array, code, pairs, tick) => geometry(code.slot_bodies.map(body => read(array, tick, body)), pairs, span);
  const codes = meta.codes.map((code, index) => {
    const pairs = pairLabels(code.slot_bodies.length);
    const before = shapeFor(points, code, pairs, 0);
    assert(before.gaps.every(gap => gap > 0));
    assert((before.area ?? before.volume) > 0);
    const pairHistory = pairs.map(slots => ({slots, firstProjection: null, firstContact: null, projections: 0, trailing: 0}));
    let beforeStep = before;
    let step, maxLocalMovement = 0, maxCentroidRounding = 0;
    const tail = {minAngle: Infinity, maxAngle: -Infinity, minShape: Infinity, maxShape: -Infinity};
    for (let tick = 1; tick <= ticks; ++tick) {
      step = shapeFor(points, code, pairs, tick);
      assert(step.gaps.every(gap => gap >= -1e-12), `${pose} ${code.scalar} tick ${tick} published overlap`);
      const mask = masks[tick * meta.codes.length + index];
      for (let pair = 0; pair < pairs.length; ++pair) {
        const history = pairHistory[pair];
        if (mask & 1 << pair) {
          history.firstProjection ??= tick;
          ++history.projections;
        }
        if (step.gaps[pair] <= band) {
          history.firstContact ??= tick;
          ++history.trailing;
        } else {
          history.trailing = 0;
        }
      }
      maxCentroidRounding = Math.max(maxCentroidRounding,
        norm(minus(step.centroid, read(points, tick, code.centre_body))) / span);
      if (tick >= Math.max(1, ticks - 255)) {
        maxLocalMovement = Math.max(maxLocalMovement, ...step.slots.map((p, slot) => norm(minus(p, beforeStep.slots[slot]))));
        tail.minAngle = Math.min(tail.minAngle, ...step.angles);
        tail.maxAngle = Math.max(tail.maxAngle, ...step.angles);
        tail.minShape = Math.min(tail.minShape, step.area ?? step.volume);
        tail.maxShape = Math.max(tail.maxShape, step.area ?? step.volume);
      }
      beforeStep = step;
    }
    const observe = tick => {
      const previous = shapeFor(points, code, pairs, Math.max(0, tick - 1));
      const proposed = shapeFor(proposals, code, pairs, tick);
      const published = shapeFor(points, code, pairs, tick);
      const motion = pose => Math.max(...pose.slots.map((p, slot) => norm(minus(p, previous.slots[slot]))));
      return {tick, proposed, published, proposedMove: motion(proposed), publishedMove: motion(published),
        projectedMask: masks[tick * meta.codes.length + index]};
    };
    const around = tick => tick === null ? [] : Array.from(
      {length: Math.min(ticks, tick+2)-Math.max(0, tick-2)+1}, (_, i) => observe(Math.max(0, tick-2)+i));
    for (const pair of pairHistory) pair.window = around(pair.firstProjection);
    return {...code, pairHistory, contactBand: band, tail, maxLocalMovement, maxCentroidRounding,
      endWindow: around(ticks), samples: [0, 1, 64, 1024, 4096, 8192, 16384, ticks]
        .filter((tick, i, all) => tick <= ticks && all.indexOf(tick) === i).map(observe)};
  });
  const {codes: _, ...provenance} = meta;
  return {points, proposals, masks, summary: {...provenance, stop, codes}};
}

const combined = {};
for (const pose of ['A', 'B']) {
  const [cpu, cuda] = await Promise.all([readTrace('cpu', pose), readTrace('cuda', pose)]);
  assert.deepEqual(cpu.summary.receivers, cuda.summary.receivers);
  let maxCoordinateDelta = 0, firstDifferentTick = null;
  const stride = cpu.points.length / (ticks + 1);
  for (let i = 0; i < cpu.points.length; ++i) {
    const difference = Math.abs(cpu.points[i] - cuda.points[i]);
    maxCoordinateDelta = Math.max(maxCoordinateDelta, difference);
    if (difference) firstDifferentTick ??= Math.floor(i / stride);
  }
  combined[pose] = {firstDifferentTick, maxCoordinateDelta,
    proposalsMatch: cpu.proposals.every((value, i) => value === cuda.proposals[i]),
    contactMasksMatch: cpu.masks.every((value, i) => value === cuda.masks[i]),
    cpu: cpu.summary, cuda: cuda.summary};
}
await writeFile(join(evidence, 'ordered-code-summary.json'), `${JSON.stringify(combined, null, 2)}\n`);
