import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {createReadStream} from 'node:fs';
import {writeFile} from 'node:fs/promises';
import {join} from 'node:path';
import {createInterface} from 'node:readline';

const [evidence, tickText] = process.argv.slice(2);
const ticks = Number(tickText);
if (!evidence || !Number.isSafeInteger(ticks) || ticks < 1)
  throw new Error('usage: node analyze-bend.mjs EVIDENCE TICKS');

const minus = (a, b) => a.map((x, axis) => x - b[axis]);
const dot = (a, b) => a.reduce((sum, x, axis) => sum + x * b[axis], 0);
const cross = (a, b) => [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]];
const norm = v => Math.hypot(...v);
const span = 2;
const strength = 2 ** -20;
const adjacent = [[0, 1], [1, 2]];

function shape(points) {
  const a = minus(points[0], points[1]), b = minus(points[2], points[1]);
  return {
    angle: Math.atan2(norm(cross(a, b)), dot(a, b)) * 180 / Math.PI,
    gaps: adjacent.map(([i, j]) => norm(minus(points[i], points[j])) - span),
    outsideGap: norm(minus(points[0], points[2])) - span,
  };
}

function auditReadings(row, previous, load) {
  assert.equal(row.readings.length, 3);
  assert.equal(row.sideways_z, load);
  // The independently evaluated reference allows accumulated FP32 error in
  // the native centre. The exact side masses and slot membership are discrete.
  const centreTolerance = 8 * 2 ** -23 * Math.max(1, ...previous.flat().map(Math.abs));
  let maxCentreError = 0, maxResponseRelativeError = 0;
  for (const [slot, reading] of row.readings.entries()) {
    const query = (packet, from, to) => {
      if (from === to) {
        assert.equal(packet, null);
        return [0, 0, 0];
      }
      assert.equal(packet.mass, 2 * (to - from));
      const sources = previous.slice(from, to);
      const mean = [0, 1, 2].map(axis => sources.reduce((sum, p) => sum + p[axis], 0) / sources.length);
      const centreError = norm(minus(packet.centre, mean));
      assert(centreError <= centreTolerance, `tick ${row.tick} slot ${slot} incorrect centre`);
      maxCentreError = Math.max(maxCentreError, centreError);
      const delta = minus(packet.centre, previous[slot]);
      const distance = norm(delta);
      const expected = distance ? delta.map(x => x / distance * (strength * packet.mass / distance ** 2)) : [0, 0, 0];
      const magnitude = norm(expected);
      const error = norm(minus(packet.toward, expected));
      assert(error <= 2e-6 * magnitude + 1.2e-38, `tick ${row.tick} slot ${slot} incorrect response`);
      if (magnitude) maxResponseRelativeError = Math.max(maxResponseRelativeError, error / magnitude);
      return packet.toward;
    };
    const pull = query(reading.group, 0, 3);
    const before = query(reading.before, 0, slot);
    const after = query(reading.after, slot + 1, 3);
    for (let axis = 0; axis < 3; ++axis) {
      let step = Math.fround(Math.fround(pull[axis] - before[axis]) - after[axis]);
      if (slot === 0 && axis === 2) step = Math.fround(step + load);
      assert(reading.displacement[axis] === step, `tick ${row.tick} slot ${slot} incorrect FP32 displacement`);
    }
  }
  return {maxCentreError, maxResponseRelativeError};
}

async function summarize(backend, pose) {
  const trace = createInterface({input: createReadStream(join(evidence, `${backend}-${pose}.jsonl`))});
  const hash = createHash('sha256');
  const observations = [], contactTicks = [0, 0];
  let meta, stop, prior, firstReadings;
  let maxCentreError = 0, maxResponseRelativeError = 0;
  let straightest, widest, largestStep;
  for await (const line of trace) {
    const row = JSON.parse(line);
    if (row.event === 'create') {
      assert(!meta);
      meta = row;
      continue;
    }
    hash.update(line).update('\n');
    if (row.event === 'stop') {
      stop = row;
      continue;
    }
    assert(!stop && meta);
    assert.equal(row.tick, observations.length);
    assert(row.published.length === 3 && row.published.every(p => p.length === 3 && p.every(Number.isFinite)));
    if (row.tick && meta.opposition === 'before_and_after') {
      const load = row.tick <= meta.sideways_last_tick ? meta.sideways_z_per_tick : 0;
      const audit = auditReadings(row, prior, load);
      maxCentreError = Math.max(maxCentreError, audit.maxCentreError);
      maxResponseRelativeError = Math.max(maxResponseRelativeError, audit.maxResponseRelativeError);
      firstReadings ??= row.readings;
    }
    const measured = shape(row.published);
    assert(Math.min(...measured.gaps, measured.outsideGap) >= -1e-12, `tick ${row.tick} published overlap`);
    const sample = {tick: row.tick, ...measured, projection: row.projected?.[0] ?? 0,
      proposed: row.proposed ? shape(row.proposed) : measured,
      step: prior ? Math.max(...row.published.map((p, slot) => norm(minus(p, prior[slot])))) : 0};
    for (const [pair, gap] of sample.gaps.entries())
      if (gap <= 2 * meta.surface_allowance_base) ++contactTicks[pair];
    if (!straightest || sample.angle > straightest.angle) straightest = sample;
    if (!widest || Math.max(...sample.gaps) > Math.max(...widest.gaps)) widest = sample;
    if (!largestStep || sample.step > largestStep.step) largestStep = sample;
    observations.push(sample);
    prior = row.published;
  }
  assert.equal(meta.actual_backend, `native_${backend}`);
  assert.equal(meta.pose, pose);
  assert.equal(meta.byte_span_base, span);
  assert.deepEqual(meta.receivers.map(r => [r.relation, r.numerator, r.denominator, r.inclusive_mass]),
    Array.from({length: 3}, () => ['ordered', 2, 2, 6]));
  assert.deepEqual(stop, {event: 'stop', tick: ticks, reason: 'scripted_tick_limit'});
  assert.equal(observations.length, ticks + 1);
  assert(observations[0].gaps.every(gap => gap <= meta.surface_allowance_base));
  const samples = [0, 1, 64, 256, 1024, 4096, 4097, 8192, ticks]
    .filter((tick, index, all) => tick <= ticks && all.indexOf(tick) === index)
    .map(tick => observations[tick]);
  const window = tick => observations.slice(Math.max(0, tick - 2), tick + 3);
  return {meta, stop, tickDigest: hash.digest('hex'), maxCentreError, maxResponseRelativeError,
    firstReadings, contactTicks, straightest, widest, largestStep, samples,
    closestWindow: window(straightest.tick), largestStepWindow: window(largestStep.tick),
    releaseWindow: meta.sideways_last_tick ? window(meta.sideways_last_tick + 1) : []};
}

const summary = {};
for (const pose of ['bent-combined', 'bent-split', 'bent-load', 'straight']) {
  const [cpu, cuda] = await Promise.all([summarize('cpu', pose), summarize('cuda', pose)]);
  summary[pose] = {traceMatch: cpu.tickDigest === cuda.tickDigest, cpu, cuda};
}
await writeFile(join(evidence, 'ordered-opposition-summary.json'), `${JSON.stringify(summary, null, 2)}\n`);
