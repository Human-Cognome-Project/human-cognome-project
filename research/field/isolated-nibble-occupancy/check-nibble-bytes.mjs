import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

const directory = process.argv[2];
const ticks = [0, 1, 2, 3, 4, 8, 16, 32, 64];
const hex = byte => byte.toString(16).toUpperCase().padStart(2, '0');
const entry = id => Number(id.split('/')[1]);
const difference = (a, b) => a.map((value, axis) => value - b[axis]);
const zero = [0, 0, 0];

function read(backend, selection) {
  const expected = selection === 'all' ? 256 : 1;
  const content = fs.readFileSync(path.join(directory, `${backend}-${selection}.jsonl`), 'utf8');
  const events = content.trim().split('\n').map(line => JSON.parse(line));
  assert.deepEqual(events.map(e => e.completed_tick), ticks);
  const byTick = new Map();
  for (const event of events) {
    assert.equal(event.command, event.completed_tick === 0 ? 'create' : 'tick');
    assert.equal(event.status, 'ok');
    assert.equal(event.observation.execution.backend, `native_${backend}`);
    assert.equal(event.observation.source.parameters.retained_rounding, 'directional');
    assert.equal(event.observation.source.parameters.centroid_streams, 'both');
    assert.equal(event.observation.source.parameters.dt, 1e-6);
    const particles = new Map(event.observation.particles.map(row => [row.id, row]));
    const source = new Map(event.source_occurrences.map(row => [row.id, row]));
    const live = new Map(event.live_occurrences.map(row => [row.id, row.record]));
    const fields = new Map(event.live_fields.map(row => [row.record, row]));
    const participants = new Map([...fields.keys()].map(record => [record, []]));
    assert.equal(particles.size, expected * 3);
    assert.equal(event.observation.particles.length, expected * 3);
    assert.equal(source.size, expected * 3);
    assert.equal(new Set(live.values()).size, expected * 3);
    assert.equal(live.size, expected * 3);
    assert.equal(event.participation.length, expected * 7);
    const members = new Map([...particles.keys()].map(id => [id, []]));
    for (const row of event.participation) {
      assert(fields.has(row.field_record));
      assert(particles.has(row.occurrence));
      participants.get(row.field_record).push(row);
      members.get(row.occurrence).push(row);
    }
    for (const [record, rows] of participants) {
      assert(rows.length > 0);
      assert.equal(new Set(rows.map(row => entry(row.occurrence))).size, 1);
      const count = rows.reduce((total, row) => total + Number(row.exact_count), 0);
      assert.equal(count, fields.get(record).mass);
    }
    const organizers = new Map([...fields].filter(([, value]) => value.organizer)
      .map(([record, value]) => [value.organizer, record]));
    assert.equal(organizers.size, expected);
    const bytes = new Map();
    const nibblePins = new Map();
    for (const owner of particles.values()) {
      if (owner.id.split('/').length !== 2) continue;
      const byte = entry(owner.id);
      assert.equal(owner.label, hex(byte));
      assert.equal(owner.exact_mass, '2');
      assert.equal(source.get(owner.id).units, 2);
      assert.deepEqual(owner.position, zero);
      const child = [particles.get(owner.id+'/0'), particles.get(owner.id+'/1')];
      assert.notEqual(live.get(child[0].id), live.get(child[1].id));
      const organizer = organizers.get(owner.id);
      assert(organizer !== undefined);
      assert.deepEqual(participants.get(organizer).map(row => [row.occurrence, row.ordinal, row.exact_count])
        .sort((a, b) => a[1] - b[1]), [[child[0].id, 0, '1'], [child[1].id, 1, '1']]);
      const nibbleFields = [];
      for (let ordinal = 0; ordinal < 2; ordinal++) {
        const nibble = child[ordinal];
        assert.equal(nibble.label, owner.label[ordinal]);
        assert.equal(nibble.exact_mass, '1');
        assert.equal(live.get(nibble.id), nibble.slot);
        const declared = source.get(nibble.id);
        assert.equal(declared.units, 1);
        assert.deepEqual(declared.parent, {id: owner.id, ordinal, exact_share: '1'});
        const pin = [nibble.definition, declared.revision];
        if (nibblePins.has(nibble.label)) assert.deepEqual(nibblePins.get(nibble.label), pin);
        else nibblePins.set(nibble.label,pin);
        const ledger = members.get(nibble.id);
        assert(ledger.every(row => row.exact_count === '1' && row.share === 1));
        assert.equal(ledger.length, 2);
        const ownValue = ledger.find(row => fields.get(row.field_record).kind === 0);
        assert(ownValue && fields.get(ownValue.field_record).object === nibble.definition);
        nibbleFields.push(ownValue.field_record);
      }
      assert.equal(nibbleFields[0] === nibbleFields[1], owner.label[0] === owner.label[1]);
      const [high, low] = child.map(row => difference(row.position, owner.position));
      const distance = Math.hypot(...difference(low, high));
      if (event.completed_tick === 0) {
        assert.deepEqual(high, [-1, 0, 0]);
        assert.deepEqual(low, [1, 0, 0]);
        assert.equal(distance, 2);
      }
      bytes.set(byte, {high, low, distance});
    }
    assert.equal(bytes.size, expected);
    if (selection === 'all') {
      assert.equal(nibblePins.size, 16);
      assert.equal(fields.size, 1504);
      assert.equal(event.spatial_addresses.outer_anchors, 256);
      assert.equal(event.spatial_addresses.occupied_outer_cells, 1);
      assert.equal(event.spatial_addresses.local_slots, 512);
    }
    byTick.set(event.completed_tick, bytes);
  }
  return byTick;
}

function extent(rows) {
  const distances = rows.map(row => row.distance);
  return {
    minimum: Math.min(...distances), maximum: Math.max(...distances),
    coincident: distances.filter(value => value === 0).length,
    highX: [Math.min(...rows.map(row => row.high[0])), Math.max(...rows.map(row => row.high[0]))],
    lowX: [Math.min(...rows.map(row => row.low[0])), Math.max(...rows.map(row => row.low[0]))],
  };
}

function summarize(batch) {
  const summary = [];
  for (const [tick, bytes] of batch) {
    const equal = [], unequal = [];
    let reversedPairs = 0, reversalDifference = 0, largestCentreOffset = 0;
    for (const [value, pose] of bytes) {
      const high = value >> 4, low = value & 15;
      (high === low ? equal : unequal).push(pose);
      largestCentreOffset = Math.max(largestCentreOffset,
        ...pose.high.map((component, axis) => Math.abs((component + pose.low[axis]) / 2)));
      if (high >= low) continue;
      const reverse = bytes.get((low << 4) | high);
      reversedPairs++;
      reversalDifference = Math.max(reversalDifference,
        Math.abs(pose.distance - reverse.distance),
        ...difference(pose.high,reverse.high).map(Math.abs),
        ...difference(pose.low,reverse.low).map(Math.abs));
    }
    assert.equal(equal.length, 16);
    assert.equal(unequal.length, 240);
    assert.equal(reversedPairs, 120);
    summary.push({tick, equal: extent(equal), unequal: extent(unequal), reversedPairs,
      reversalDifference, largestCentreOffset});
  }
  return summary;
}

const csv = ['backend,byte,tick,high_x,high_y,high_z,low_x,low_y,low_z,distance'];
const batches = {};
const summary = {};
for (const backend of ['cpu','cuda']) {
  const batch = read(backend,'all');
  for (const selection of ['DD','D0']) {
    for (const [tick, bytes] of read(backend,selection)) {
      const value = Number.parseInt(selection,16);
      assert.deepEqual(bytes.get(value),batch.get(tick).get(value),`${backend} ${selection} at ${tick}`);
    }
  }
  for (const [tick, bytes] of batch)
    for (const [value, pose] of bytes)
      csv.push([backend,hex(value),tick,...pose.high,...pose.low,pose.distance].join(','));
  summary[backend] = summarize(batch);
  batches[backend] = batch;
}
assert.deepEqual(batches.cpu,batches.cuda,'native backends agree on the entire geometry');
fs.writeFileSync(path.join(directory,'byte-trajectories.csv'),csv.join('\n')+'\n');
fs.writeFileSync(path.join(directory,'summary.json'),JSON.stringify(summary,null,2)+'\n');
console.log(JSON.stringify(summary.cpu));
