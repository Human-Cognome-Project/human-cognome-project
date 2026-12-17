import assert from 'node:assert/strict';
import {createReadStream} from 'node:fs';
import {readFile, writeFile} from 'node:fs/promises';
import {join} from 'node:path';
import {createInterface} from 'node:readline';

const [evidence] = process.argv.slice(2);
if (!evidence) throw new Error('usage: node check-ordered-bytes.mjs EVIDENCE');

const caseCount = 256;
const stages = ['before', 'proposed', 'published'];
const zero = [0, 0, 0];
const fp32 = new Float32Array(1);
const bits = new Uint32Array(fp32.buffer);

function streams(path) {
  return createInterface({input: createReadStream(path), crlfDelay: Infinity});
}

function coordinate(hex) {
  bits[0] = Number.parseInt(hex, 16);
  assert(Number.isFinite(fp32[0]));
  return fp32[0];
}

function inspectSnapshot(event) {
  assert.equal(event.status, 'ok');
  const {observation: capture, live_fields: fields, source_occurrences: occurrences} = event;
  const {dt, centroid_streams: streams, retained_rounding: rounding} = capture.source.parameters;
  assert.equal(dt, 1e-6);
  assert.equal(streams, 'both');
  assert.equal(rounding, 'directional');
  const trace = capture.response_trace;
  assert.equal(trace.status, 'ok');
  assert.equal(trace.tick, String(event.completed_tick));
  assert.equal(trace.rows.length, 3 * caseCount);
  assert.equal(occurrences.length, 3 * caseCount);
  assert.equal(event.participation.length, 2 * caseCount);
  assert.equal(fields.length, caseCount);
  const fieldByOwner = new Map(fields.map(field => [field.organizer, field]));
  const byId = new Map(occurrences.map(row => [row.id, row]));
  const particles = new Map(capture.particles.map(particle => [particle.id, particle]));
  const records = new Map(event.live_occurrences.map(row => [row.id, row.record]));
  const responses = new Map(trace.rows.map(row => [row.body.record, row]));
  assert.equal(responses.size, 3 * caseCount);
  const memberships = new Map(event.participation.map(row => [row.occurrence, row]));
  assert.equal(memberships.size, 2 * caseCount);
  const packets = new Map(trace.packets.map(row => [row.slot, row.comparison]));
  const definitions = new Set();
  const slots = [];
  for (const [owner, field] of fieldByOwner) {
    const value = Number(owner.split('/').at(-1));
    assert(Number.isInteger(value) && value >= 0 && value < caseCount && !slots[value]);
    assert.equal(field.mass, 2);
    assert.deepEqual(field.position, zero);
    assert.deepEqual(particles.get(owner).position, zero);
    assert.equal(byId.get(owner).units, 2);
    const ownerResponse = responses.get(records.get(owner));
    assert.equal(ownerResponse.kind, 'preferred_point');
    assert.equal(ownerResponse.numerator, '2');
    assert.equal(ownerResponse.denominator, '2');
    assert.equal(packets.get(ownerResponse.child), field.comparison);
    slots[value] = [0, 1].map(ordinal => {
      const id = `${owner}/${ordinal}`;
      const slot = byId.get(id);
      const ledger = memberships.get(id);
      const digit = ordinal === 0 ? value >> 4 : value & 15;
      assert.equal(slot.revision, `00000000-0000-4000-8000-${String(digit).padStart(12, '0')}`);
      definitions.add(slot.definition);
      assert.equal(slot.units, 1);
      assert.equal(slot.exact_mass, '1');
      assert.deepEqual(slot.parent, {exact_share: '1', id: owner, ordinal});
      assert.deepEqual(ledger, {exact_count: '1', field_record: field.record, occurrence: id, ordinal, share: 1});
      const response = responses.get(records.get(id));
      assert.equal(response.kind, 'local');
      assert.equal(response.numerator, '1');
      assert.equal(response.denominator, '1');
      assert.equal(response.source_mass, 2);
      assert.equal(packets.get(response.child), field.comparison);
      const [x, y, z] = particles.get(id).position;
      assert.equal(y, 0);
      assert.equal(z, 0);
      return x;
    });
  }
  assert.equal(definitions.size, 16);
  assert.equal(slots.filter(Boolean).length, caseCount);
  return slots;
}

async function loadRun(backend, mode) {
  const stem = join(evidence, `${backend}-${mode}`);
  const run = await readFile(`${stem}.run`, 'utf8');
  const requested = Number(run.match(/commanded_last_tick=(\d+)/)?.[1]);
  assert(Number.isSafeInteger(requested) && requested > 0);
  const stagesByTick = new Float32Array(6 * (1 + requested));
  const projections = new Uint16Array(1 + requested);
  const row = tick => stagesByTick.subarray(6 * tick, 6 * tick + 6);
  row(0).set([-1, 1, -1, 1, -1, 1]);
  let last = 0;
  let maxSlotSpread = 0;
  let firstSpread = null;
  let firstContact = null;
  let contacts = 0;
  let trailingContact = 0;
  let projectedPairs = 0;
  let pointOrder = 1;
  const pointReversals = [];
  let pointCoincidences = 0;
  let minimumDistance = {tick: 0, distance: 2};
  let maximumProposedOverlap = 0;
  for await (const line of streams(`${stem}.log`)) {
    if (!line.startsWith('ordered-byte ')) continue;
    const [, tick, pairs, projected, ...words] = line.split(' ');
    assert.equal(+tick, ++last);
    assert.equal(+pairs, caseCount);
    assert(+projected <= caseCount && +projected >= 0);
    assert.equal(words.length, 12);
    const values = row(last);
    for (let col = 0; col < values.length; ++col) {
      const low = coordinate(words[2 * col]);
      const high = coordinate(words[2 * col + 1]);
      assert(high >= low);
      maxSlotSpread = Math.max(maxSlotSpread, high - low);
      if (high !== low) firstSpread ??= {tick: last, stage: stages[Math.floor(col / 2)], ordinal: col % 2};
      values[col] = low;
    }
    projections[last] = +projected;
    // A spread is recorded separately. Geometry from a representative row is
    // defined here only while the native extrema agree on every slot.
    if (firstSpread) continue;
    assert.deepEqual(values.slice(0, 2), row(last - 1).slice(4, 6));
    const [, , proposed0, proposed1, published0, published1] = values;
    const distance = Math.abs(published1 - published0);
    if (distance < minimumDistance.distance) minimumDistance = {tick: last, distance};
    if (mode === 'occupied') {
      assert(published1 - published0 >= 1);
      const projectedGap = Math.abs(proposed1 - proposed0) - 1;
      maximumProposedOverlap = Math.max(maximumProposedOverlap, -projectedGap);
      projectedPairs += +projected;
      if (distance === 1) {
        firstContact ??= last;
        ++contacts;
        ++trailingContact;
      } else {
        trailingContact = 0;
      }
    } else {
      assert.equal(+projected, 0);
      assert.deepEqual(values.slice(2, 4), values.slice(4, 6));
      const order = Math.sign(published1 - published0);
      if (order === 0) ++pointCoincidences;
      else if (order !== pointOrder) {
        pointReversals.push(last);
        pointOrder = order;
      }
    }
  }

  const samples = [];
  const sampleExceptions = [];
  let status;
  let device;
  for await (const line of streams(`${stem}.jsonl`)) {
    const event = JSON.parse(line);
    status = event.status;
    if (status !== 'ok') continue;
    const tick = event.completed_tick;
    assert(tick <= last);
    if (tick === 0) {
      assert.equal(event.actual_backend, `native_${backend}`);
      assert.equal(event.admission.fields, caseCount);
      assert.equal(event.admission.participation, 2 * caseCount);
      assert.equal(event.admission.responses, 3 * caseCount);
      device = event.device?.name;
    }
    const slots = inspectSnapshot(event);
    if (!firstSpread || firstSpread.tick > tick) {
      for (const pair of slots) assert.deepEqual(pair, Array.from(row(tick).slice(4, 6)));
    } else {
      const entries = slots.flatMap((pair, value) =>
        pair[0] === slots[0][0] && pair[1] === slots[0][1] ? [] : [{value, pair}]);
      if (entries.length) sampleExceptions.push({tick, reference: slots[0], entries});
    }
    samples.push(tick);
  }
  if (run.includes('exit=0 ')) {
    assert.equal(last, requested);
    assert.equal(samples.at(-1), last);
  }
  const observe = tick => {
    if (firstSpread && tick >= firstSpread.tick) return {tick, spread: true};
    const [before0, before1, proposed0, proposed1, slot0, slot1] = row(tick);
    const distance = Math.abs(slot1 - slot0);
    return {tick, slot0, slot1, distance, surfaceGap: mode === 'occupied' ? distance - 1 : null,
      proposed0, proposed1, proposedMove0: proposed0 - before0, proposedMove1: proposed1 - before1,
      acceptedMove0: slot0 - before0, acceptedMove1: slot1 - before1, projectedPairs: projections[tick]};
  };
  const around = (tick, before = 3, after = 5) => {
    if (tick === null) return [];
    const start = Math.max(0, tick - before), end = Math.min(last, tick + after);
    return Array.from({length: end - start + 1}, (_, index) => observe(start + index));
  };
  const tail = around(last, 15, 0);
  const tailDistances = tail.flatMap(row => row.spread ? [] : [row.distance]);
  return {stagesByTick, projections, observe, samples, last, summary: {mode, backend, device, requested, last, status,
    stoppingReason: run.match(/stopping_command=(\S+)/)?.[1] ?? 'incomplete', firstSpread, maxSlotSpread,
    firstContact, contacts, trailingContact, projectedPairs, pointReversals, pointCoincidences,
    minimumDistance, maximumProposedOverlap, sampleExceptions,
    contactWindow: around(firstContact), minimumDistanceWindow: around(minimumDistance.tick),
    firstReversalWindow: around(pointReversals[0] ?? null),
    tailDistanceRange: tailDistances.length ? [Math.min(...tailDistances), Math.max(...tailDistances)] : null, tail}};
}

function compare(left, right) {
  const lastShared = Math.min(left.last, right.last);
  for (let tick = 0; tick <= lastShared; ++tick) {
    if (left.projections[tick] !== right.projections[tick]) return tick;
    for (let col = 0; col < 6; ++col) {
      const index = 6 * tick + col;
      if (!Object.is(left.stagesByTick[index], right.stagesByTick[index])) return tick;
    }
  }
  return null;
}

const cpuPoint = await loadRun('cpu', 'point');
const cpuOccupied = await loadRun('cpu', 'occupied');
const cudaPoint = await loadRun('cuda', 'point');
const cudaOccupied = await loadRun('cuda', 'occupied');
const firstModeDifference = {cpu: compare(cpuPoint, cpuOccupied), cuda: compare(cudaPoint, cudaOccupied)};
const firstBackendDifference = {point: compare(cpuPoint, cudaPoint), occupied: compare(cpuOccupied, cudaOccupied)};
const ticks = [...new Set([...cpuOccupied.samples, ...cpuOccupied.summary.contactWindow.map(row => row.tick)])];
const joined = ticks.sort((a, b) => a - b).map(tick => ({point: cpuPoint.observe(tick), occupied: cpuOccupied.observe(tick)}));
const summary = {firstModeDifference, firstBackendDifference, joined,
  runs: [cpuPoint.summary, cpuOccupied.summary, cudaPoint.summary, cudaOccupied.summary]};
await writeFile(join(evidence, 'ordered-byte-summary.json'), `${JSON.stringify(summary, null, 2)}\n`);
