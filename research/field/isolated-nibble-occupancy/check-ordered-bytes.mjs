import assert from 'node:assert/strict';
import {createReadStream} from 'node:fs';
import {readFile, writeFile} from 'node:fs/promises';
import {join} from 'node:path';
import {createInterface} from 'node:readline';

const [evidence, archived] = process.argv.slice(2);
if (!evidence) throw new Error('usage: node check-ordered-bytes.mjs EVIDENCE [MASS_ONE_EVIDENCE]');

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

function inspectSnapshot(event, mass) {
  assert.equal(event.status, 'ok');
  const {observation: capture, live_fields: fields, source_occurrences: occurrences} = event;
  const {dt, centroid_streams: streams, retained_rounding: rounding} = capture.source.parameters;
  assert.equal(dt, 1e-6);
  assert.equal(streams, 'both');
  assert.equal(rounding, 'directional');
  assert.equal(capture.source.initial_nibble_offset, 1);
  assert.equal(capture.source.nibble_units, 1);
  assert.equal(capture.source.byte_units, 2);
  assert.equal(capture.source.nibble_span ?? 1, 1);
  assert.equal(capture.source.nibble_exact_mass ?? 1, mass);
  const exactMass = String(mass), ownerMass = 2 * mass;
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
    assert.equal(field.mass, ownerMass);
    assert.deepEqual(field.position, zero);
    assert.deepEqual(particles.get(owner).position, zero);
    assert.equal(byId.get(owner).units, 2);
    assert.equal(byId.get(owner).exact_mass, String(ownerMass));
    const ownerResponse = responses.get(records.get(owner));
    assert.equal(ownerResponse.kind, 'preferred_point');
    assert.equal(ownerResponse.numerator, String(ownerMass));
    assert.equal(ownerResponse.denominator, String(ownerMass));
    assert.equal(packets.get(ownerResponse.child), field.comparison);
    slots[value] = [0, 1].map(ordinal => {
      const id = `${owner}/${ordinal}`;
      const slot = byId.get(id);
      const ledger = memberships.get(id);
      const digit = ordinal === 0 ? value >> 4 : value & 15;
      const revision = `${String(mass - 1).padStart(8, '0')}-0000-4000-8000-${String(digit).padStart(12, '0')}`;
      assert.equal(slot.revision, revision);
      definitions.add(slot.definition);
      assert.equal(slot.units, 1);
      assert.equal(slot.exact_mass, exactMass);
      assert.deepEqual(slot.parent, {exact_share: exactMass, id: owner, ordinal});
      assert.deepEqual(ledger, {exact_count: exactMass, field_record: field.record, occurrence: id, ordinal, share: 1});
      const response = responses.get(records.get(id));
      assert.equal(response.kind, 'local');
      assert.equal(response.numerator, exactMass);
      assert.equal(response.denominator, exactMass);
      assert.equal(response.body_mass, mass);
      assert.equal(response.source_mass, ownerMass);
      assert.equal(packets.get(response.child), field.comparison);
      const [x, y, z] = particles.get(id).position;
      assert.equal(y, 0);
      assert.equal(z, 0);
      if (event.completed_tick === 0) {
        assert.equal(x, ordinal === 0 ? -1 : 1);
        assert.deepEqual(response.delta, [-x, 0, 0]);
      }
      return x;
    });
  }
  assert.equal(definitions.size, 16);
  assert.equal(slots.filter(Boolean).length, caseCount);
  return slots;
}

async function loadRun(backend, mode, directory = evidence) {
  const stem = join(directory, `${backend}-${mode}`);
  const run = await readFile(`${stem}.run`, 'utf8');
  const declaredMass = run.match(/nibble_mass=(\d+)/)?.[1];
  const mass = Number(declaredMass ?? 1);
  assert([1, 2].includes(mass));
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
  let peerLedger;
  for await (const line of streams(`${stem}.log`)) {
    if (line.startsWith('ordered-byte-ledger ')) {
      const [, ...weights] = line.split(' ');
      assert.deepEqual(weights.map(Number), [2 * caseCount, mass, 2 * mass, mass]);
      peerLedger = {fullShare: +weights[1], inclusiveMass: +weights[2], peerMass: +weights[3]};
    }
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
  let coefficient;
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
      coefficient = event.observation.source.parameters.centroid_stream_strength;
      assert.equal(coefficient, 2 ** -20);
    }
    const slots = inspectSnapshot(event, mass);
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
  if (last && declaredMass) assert(peerLedger);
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
  // The observed inclusive displacement is one unit and each peer is two
  // units away at tick zero. Reconstruct both FP32 terms from the native
  // source and self-excluded weights, then compare with the first proposal.
  const cohesion = Math.fround(coefficient * (peerLedger?.inclusiveMass ?? 2 * mass));
  const opposition = Math.fround(Math.fround(coefficient * (peerLedger?.peerMass ?? mass) / 2) / 2);
  const net = Math.fround(cohesion - opposition);
  const firstTick = observe(1);
  if (last && !firstTick.spread) {
    assert.equal(firstTick.proposedMove0, net);
    assert.equal(firstTick.proposedMove1, -net);
    assert.equal(firstTick.acceptedMove0, net);
    assert.equal(firstTick.acceptedMove1, -net);
  }
  return {stagesByTick, projections, observe, samples, last, summary: {mode, backend, device, requested, last, status, mass,
    peerLedger, firstTick: {cohesion, opposition, net, ratio: cohesion / opposition, ...firstTick},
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
assert(summary.runs.every(run => run.mass === cpuPoint.summary.mass));
if (archived) {
  const [oldPoint, oldOccupied] = await Promise.all([
    loadRun('cpu', 'point', archived), loadRun('cpu', 'occupied', archived),
  ]);
  assert.equal(oldPoint.summary.mass, 1);
  assert.equal(oldOccupied.summary.mass, 1);
  const oldContact = oldOccupied.summary.firstContact;
  const newContact = cpuOccupied.summary.firstContact;
  summary.archivedMassOne = {oldContact, newContact, savedTicks: newContact === null ? null : oldContact - newContact,
    firstTick: oldOccupied.summary.firstTick,
    joined: ticks.filter(tick => tick <= oldOccupied.last && tick <= oldPoint.last)
      .map(tick => ({point: oldPoint.observe(tick), occupied: oldOccupied.observe(tick)}))};
}
await writeFile(join(evidence, 'ordered-byte-summary.json'), `${JSON.stringify(summary, null, 2)}\n`);
