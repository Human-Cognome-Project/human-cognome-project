import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';

test('native response paths preserve sparse identities and exact ratios without deriving targets', () => {
  const f=fixture();
  f.numerics={profile:'trial_f64',storage_bits:64,body_fraction_bits:52,field_fraction_bits:52};
  const record=n => ({context:'41',incarnation:String(n+1),address:n,record:n});
  f.execution={backend:'native_cpu',mode:'installed_hierarchy',completed_tick:'0',prepared_generation:'7',
    body_records:f.particles.map(p => record(p.slot)), comparisons:[1,2].map(n =>
      ({comparison:String(n),field:record(n),level:n-1,calculation_bits:64,storage_bits:64,fraction_bits:52}))};
  const row={body:record(0),child:3,parent:11,kind:'inherited',numerator:'9007199254740993',
    denominator:'18446744073709551615',delta:[1+2**-40,0,0],recipient:[0,0,0],body_mass:2,source_mass:4,
    production_eligible:true,extraction_valid:true};
  f.response_trace={status:'ok',generation:'7',tick:'0',frame:[0,0,0],work_limit:'100',work_required:'34',
    work_used:'34',readback_bytes:'224',capacity:'2',count:'1',
    packets:[{slot:3,comparison:'1'},{slot:11,comparison:'2'}],rows:[row]};
  const parsed=parseSnapshot(JSON.stringify(f));
  assert.deepEqual(parsed.response_trace,f.response_trace);
  assert.equal(parsed.response_trace.rows[0].delta[0],1+2**-40);
  const bad=edit => {const v=structuredClone(f);edit(v);assert.throws(() => validateSnapshot(v));};
  bad(v => v.response_trace.generation='8'); bad(v => v.response_trace.tick='1');
  bad(v => v.response_trace.frame[1]=1); bad(v => v.response_trace.count='2');
  bad(v => v.response_trace.work_used='33'); bad(v => v.response_trace.work_required='35');
  bad(v => v.response_trace.work_limit='33'); bad(v => v.response_trace.readback_bytes='112');
  bad(v => v.response_trace.packets.pop()); bad(v => v.response_trace.packets[1].slot=3);
  bad(v => v.response_trace.packets[1].comparison='1'); bad(v => v.response_trace.rows[0].child=4);
  bad(v => v.response_trace.rows[0].body.incarnation='2');
  bad(v => v.response_trace.rows[0].kind='local');
  bad(v => v.response_trace.rows[0].delta[0]=null);
  bad(v => v.response_trace.rows[0].numerator='18446744073709551616');
  const invalid=structuredClone(f);invalid.response_trace.rows[0].delta[0]=null;
  invalid.response_trace.rows[0].extraction_valid=false;validateSnapshot(invalid);
  const local=structuredClone(f);local.response_trace.rows[0].kind='local';
  local.response_trace.rows[0].parent=3;validateSnapshot(local);
  const scoped=structuredClone(f);scoped.response_trace.rows[0].kind='scoped_inherited';
  validateSnapshot(scoped);
  scoped.response_trace.rows[0].parent=3;assert.throws(() => validateSnapshot(scoped));
  const preferred=structuredClone(local);
  preferred.response_trace.rows[0].kind='preferred_point';
  assert.throws(() => validateSnapshot(preferred));
  preferred.numerics={profile:'retained_f32',storage_bits:32,body_fraction_bits:22,field_fraction_bits:23};
  for (const c of preferred.execution.comparisons)
    Object.assign(c,{calculation_bits:32,storage_bits:32,fraction_bits:23});
  assert.equal(parseSnapshot(JSON.stringify(preferred)).response_trace.rows[0].kind,'preferred_point');
  const framed=structuredClone(preferred);
  Object.assign(framed.response_trace,{work_required:'42',work_used:'42',connector_work:'8'});
  assert.deepEqual(parseSnapshot(JSON.stringify(framed)).response_trace,framed.response_trace);
  const oldFramed=structuredClone(framed);
  delete oldFramed.response_trace.connector_work;
  validateSnapshot(oldFramed);
  const badFrame=edit => {const v=structuredClone(framed);edit(v.response_trace);assert.throws(() => validateSnapshot(v));};
  badFrame(q => q.connector_work='7');
  badFrame(q => q.connector_work='18446744073709551616');
  badFrame(q => q.work_limit='41');
  badFrame(q => q.work_used='41');
  badFrame(q => q.readback_bytes='336');
  badFrame(q => Object.assign(q,{work_required:'43',work_used:'43',connector_work:'9'}));
  badFrame(q => q.rows[0].kind='local');
  const unframed=structuredClone(f);
  Object.assign(unframed.response_trace,{work_required:'42',work_used:'42'});
  assert.throws(() => validateSnapshot(unframed));
  framed.response_trace.rows[0].kind='pinned_point';
  validateSnapshot(framed);
  framed.response_trace.rows[0].parent=11;
  assert.throws(() => validateSnapshot(framed));
  preferred.response_trace.rows[0].parent=11;assert.throws(() => validateSnapshot(preferred));
  const refused=structuredClone(f);Object.assign(refused.response_trace,{status:'budget_refused',
    work_limit:'33',work_used:'0',readback_bytes:'0',capacity:'0',count:'0',packets:[],rows:[]});
  validateSnapshot(refused);
  refused.execution={backend:'native_cpu',mode:'flat',completed_tick:'0',prepared_generation:null,body_records:[],comparisons:[]};
  Object.assign(refused.response_trace,{status:'unavailable',generation:null,work_required:'0'});
  validateSnapshot(refused);
  refused.response_trace.status='budget_refused';assert.throws(() => validateSnapshot(refused));
});

test('legacy optional request is explicitly unavailable without a fabricated prepared generation', () => {
  const f = fixture();
  f.execution = {backend: 'native_cpu', mode: 'flat', completed_tick: '0',
    prepared_generation: null, body_records: [], comparisons: []};
  f.intent = {status: 'unavailable', gravity: 1, generation: null, tick: '0', frame: [0,0,0],
    work_limit: '0', work_required: '0', work_used: '0', readback_bytes: '0', rows: []};
  validateSnapshot(f);
  const bad = edit => {const v = structuredClone(f); edit(v); assert.throws(() => validateSnapshot(v));};
  bad(v => v.intent.status = 'ok'); bad(v => v.intent.status = 'budget_refused');
  bad(v => v.intent.generation = '1'); bad(v => v.intent.tick = '1');
  bad(v => v.intent.frame[0] = 1); bad(v => v.intent.work_required = '1');
  bad(v => v.intent.work_used = '1'); bad(v => v.intent.readback_bytes = '1');
  bad(v => delete v.execution);
});
import {parseSnapshot, validateSnapshot, rangesFor, massColour, selectParticles, boundsFor, classifyUpdate, referenceShift, pollInterval, fileStamp, resolveSelection, watchState} from '../model.mjs';
const study = '12345678-1234-1234-1234-123456789abc';
export function fixture() {
  const particle = (i, mass, radius, binding = 0) => ({id: `${study}/${i}`, definition: `public:${i}`, slot: i,
    position: [i * 2, 0, 0], radius, mass, exact_mass: '9223372036854775811', binding, level: binding,
    exposure: 'aggregate', aggregate: `${study}/${i}`, label: `Letter "é" \\ ${i}\n`});
  return {schema: 'hcp-study-snapshot', version: 1,
    capture: {session: study, study, generation: study, tick: '0', phase: 'published_seeded', label: 'Synthetic validation fixture'},
    frame: {coordinates: 'reference_local', units: 'operative_model_units', reference: [0, 0, 0], camera_target: [0, 0, 0], target_kind: 'legacy_origin', focal_fields: []},
    bindings: [{id: 0, parent: -1, role: 'root', units: 1, level: 0}, {id: 1, parent: 0, role: 'primary_step', units: 64, level: 1}],
    particles: [particle(0, 2, 0.5), particle(1, 10, 1), particle(2, null, null), particle(3, 2, 0), particle(4, 7, 0.5, 1)], source: {kind: 'synthetic'}};
}
test('exact identities/masses and escaped supplied labels survive JSON', () => {
  const parsed = parseSnapshot(JSON.stringify(fixture()));
  assert.equal(parsed.particles[0].exact_mass, '9223372036854775811');
  assert.equal(parsed.particles[0].label, fixture().particles[0].label);
});
test('optional typed numerical metadata preserves double detail and rejects contradictory widths', () => {
  const f = fixture(), precise = 1 + 2 ** -40;
  f.numerics = {profile: 'trial_f64', storage_bits: 64, body_fraction_bits: 48, field_fraction_bits: 32};
  f.particles[0].position[0] = precise;
  assert.equal(parseSnapshot(JSON.stringify(f)).particles[0].position[0], precise);
  f.numerics.storage_bits = 32;
  assert.throws(() => validateSnapshot(f));
  f.numerics = {profile: 'legacy_f32', storage_bits: 32, body_fraction_bits: 23, field_fraction_bits: 23};
  assert.throws(() => validateSnapshot(f));
  f.particles[0].position[0] = Math.fround(precise);
  assert.equal(validateSnapshot(f), f);
});
test('composed positions retain a wide projection of native FP32 connectors', () => {
  const f = fixture(), projected = 1 + 2 ** -24;
  f.numerics = {profile: 'retained_f32', storage_bits: 32, body_fraction_bits: 22, field_fraction_bits: 23};
  f.particles[0].position[0] = projected;
  assert.throws(() => validateSnapshot(f));
  f.numerics.position_projection = 'composed_frames';
  assert.equal(parseSnapshot(JSON.stringify(f)).particles[0].position[0], projected);
  f.particles[0].mass = projected;
  assert.throws(() => validateSnapshot(f));
  f.particles[0].mass = 2;
  f.particles[0].radius = projected;
  assert.throws(() => validateSnapshot(f));
  f.particles[0].radius = 0.5;
  delete f.numerics.position_projection;
  f.source = {kind: 'retained_warm_to_active', profile: 'retained-composed'};
  assert.equal(parseSnapshot(JSON.stringify(f)).particles[0].position[0], projected);
});
test('stable independent per-level ranges, equal/unknown handling, zero is known', () => {
  const f = fixture(), ranges = rangesFor(f);
  assert.deepEqual(ranges.get(0), {min: 2, max: 10, known: 3, unknown: 1, total: 4});
  assert.equal(massColour(7, ranges.get(1)), massColour(6, {min: 2, max: 10}));
  assert.equal(massColour(null, ranges.get(0)), '#9ba4b4');
  const colour = massColour(2, ranges.get(0));
  const selected = selectParticles(f, {text: f.particles[0].id});
  assert.equal(selected.matched.length, 1);
  assert.equal(massColour(selected.matched[0].mass, ranges.get(0)), colour);
  f.particles[0].mass = 0; assert.equal(rangesFor(f).get(0).min, 0);
});
test('missing and zero extents produce selectable points and preserve captured data', () => {
  const f = fixture(), before = JSON.stringify(f), selected = selectParticles(f);
  assert.equal(selected.matched.length, 5); assert.equal(selected.drawable.length, 5);
  assert.equal(selected.points, 2);
  assert.equal(selectParticles(f, {level: '1'}).matched.length, 1);
  assert.equal(selectParticles(f, {exposure: 'parts'}).matched.length, 0);
  assert.equal(JSON.stringify(f), before);
  delete f.particles[2].radius;
  delete f.particles[2].mass;
  const point = parseSnapshot(JSON.stringify(f)).particles[2];
  assert.ok(selectParticles(f).drawable.some(p => p.id === point.id));
  assert.equal(rangesFor(f).get(0).unknown, 1);
});
test('large reference remains separate; focus uses current weighted fields', () => {
  const f = fixture(); f.frame.reference = [2 ** 60, 0, 0];
  f.frame.focal_fields = [{kind: 'membership', value: 'a', mass: 2, position: [1, 0, 0]},
    {kind: 'parent_value', value: 'a', mass: 6, position: [5, 0, 0]}];
  f.frame.camera_target = [4, 0, 0]; f.frame.target_kind = 'captured_focal_centroid';
  assert.equal(validateSnapshot(f).particles[1].position[0], 2);
  f.frame.camera_target[0] = 3; assert.throws(() => validateSnapshot(f), /Camera target/);
});
test('nested compression/naming inherit levels', () => {
  const f = fixture();
  f.bindings.push({id: 2, parent: 1, role: 'secondary_compression', units: 64, level: 1},
    {id: 3, parent: 2, role: 'naming_equivalent', units: 64, level: 1});
  f.particles[4].binding = 3; assert.doesNotThrow(() => validateSnapshot(f));
  f.bindings[3].level = 3; assert.throws(() => validateSnapshot(f), /Conceptual/);
});
test('focal identity preserves sibling level nodes at the same depth', () => {
  const f = fixture();
  f.bindings.push({id: 2, parent: 0, role: 'primary_step', units: 64, level: 1},
    {id: 3, parent: 2, role: 'secondary_compression', units: 64, level: 1});
  f.frame.target_kind = 'captured_focal_centroid';
  const group = {kind: 'membership', value: 'a', mass: 2, position: [0, 0, 0]};
  f.frame.focal_fields = [{...group, level_node: 1}, {...group, level_node: 2}];
  assert.deepEqual(parseSnapshot(JSON.stringify(f)).frame.focal_fields, f.frame.focal_fields);
  f.frame.focal_fields[1].level_node = 1;
  assert.throws(() => validateSnapshot(f), /Duplicate focal field/);
  for (const level_node of [3, 4]) {
    f.frame.focal_fields[1].level_node = level_node;
    assert.throws(() => validateSnapshot(f), /root or primary binding/);
  }
  f.frame.focal_fields = [group];
  assert.doesNotThrow(() => validateSnapshot(f));
  f.frame.focal_fields.push({...group});
  assert.throws(() => validateSnapshot(f), /Duplicate focal field/);
});
test('malformed, unsupported and mixed identities are rejected', () => {
  const mutations = [f => f.version = 2, f => f.capture.tick = 3, f => f.capture.tick = '18446744073709551616',
    f => f.capture.phase = 'post_tick', f => f.particles[0].radius = -1, f => f.particles[0].position[0] = Infinity,
    f => f.particles[1].id = f.particles[0].id, f => f.particles[1].slot = 0, f => f.particles[0].id = 'other/0',
    f => f.particles[0].binding = 99, f => f.particles[0].level = 9,
    f => f.particles[0].position[0] = 1e100, f => f.particles[0].radius = 0.1];
  for (const mutate of mutations) { const f = fixture(); mutate(f); assert.throws(() => validateSnapshot(f)); }
  assert.throws(() => parseSnapshot('{broken'));
});
test('empty captures and point extents have finite framing bounds', () => {
  const f = fixture(); f.particles = [];
  assert.doesNotThrow(() => validateSnapshot(f)); assert.equal(rangesFor(f).size, 0);
  assert.equal(selectParticles(f).drawable.length, 0);
  assert.ok(Number.isFinite(boundsFor([]).radius));
  assert.equal(boundsFor([{position: [3, 4, 5], radius: 0}]).radius, 0);
});
test('retained real native examples satisfy the public schema and phase contract', () => {
  for (const name of ['letter-study.json', 'letter-study-tick0.json']) {
    const value = parseSnapshot(readFileSync(new URL(`../examples/${name}`, import.meta.url), 'utf8'));
    assert.equal(value.source.kind, 'retained_cold_to_warm_to_active');
    assert.equal(value.particles.length, 16);
    assert.equal(value.capture.tick, name.includes('tick0') ? '0' : '8');
    assert.equal(value.frame.target_kind, 'captured_focal_centroid');
  }
});
test('live updates: same session+study updates, anything else replaces, identical capture is no change', () => {
  const a = fixture(), other = '22345678-1234-1234-1234-123456789abc';
  const update = (...m) => { const f = fixture(); m.forEach(fn => fn(f)); return f; };
  assert.equal(classifyUpdate(null, a), 'replace');
  assert.equal(classifyUpdate(a, update(f => f.capture.tick = '8', f => f.capture.phase = 'post_tick')), 'update');
  assert.equal(classifyUpdate(a, update(f => f.capture.generation = other)), 'update');
  assert.equal(classifyUpdate(a, update()), 'same');
  assert.equal(classifyUpdate(a, update(f => f.capture.study = other)), 'replace');
  assert.equal(classifyUpdate(a, update(f => f.capture.session = other)), 'replace');
});
test('live updates: selection re-resolves by occurrence ID and clears when absent or filtered out', () => {
  const a = fixture(), b = fixture(); b.particles[1].position = [9, 9, 9]; b.particles.splice(2, 1);
  const chosen = a.particles[1];
  assert.equal(resolveSelection(selectParticles(b).matched, chosen.id), b.particles[1]);
  assert.notEqual(resolveSelection(selectParticles(b).matched, chosen.id), chosen);
  assert.equal(resolveSelection(selectParticles(b).matched, a.particles[2].id), null);
  assert.equal(resolveSelection(selectParticles(b, {level: '1'}).matched, chosen.id), null);
});
test('live updates: reference shift keeps physical positions fixed without adding absolute origins', () => {
  // Maintainer case: reference 100 -> 108, local 0 -> -8; the object stays at 100 and the camera-relative offset stays -10.
  assert.deepEqual(referenceShift([100, 0, 0], [108, 0, 0]), [8, 0, 0]);
  assert.deepEqual(referenceShift([5, 6, 7], [5, 6, 7]), [0, 0, 0]);
  assert.ok(referenceShift([1, 2, 3], [1, 2, 3]).every(v => Object.is(v, 0)));
  const old = [100, -50, 7], big = [old[0] + 2 ** 27, old[1] - 2 ** 26, old[2] + 2 ** 60], shift = referenceShift(old, big);
  assert.deepEqual(shift, [2 ** 27, -(2 ** 26), 2 ** 60]);
  const local = [48, -16, 0], moved = local.map((v, i) => Math.fround(v - shift[i]));
  assert.deepEqual(moved.map((v, i) => v + shift[i]).slice(0, 2), local.slice(0, 2));
  assert.deepEqual(referenceShift(old, old), [0, 0, 0]);
});
test('live updates: interval is clamped, files are compared by modified time and size', () => {
  assert.equal(pollInterval('250'), 250); assert.equal(pollInterval(50), 100); assert.equal(pollInterval('0'), 100);
  assert.equal(pollInterval(''), 1000); assert.equal(pollInterval('abc'), 1000); assert.equal(pollInterval(null, 400), 400);
  assert.equal(pollInterval(1e12), 3600000); assert.equal(pollInterval(150.4), 150);
  assert.equal(fileStamp({lastModified: 5, size: 7}), fileStamp({lastModified: 5, size: 7}));
  assert.notEqual(fileStamp({lastModified: 5, size: 7}), fileStamp({lastModified: 6, size: 7}));
  assert.notEqual(fileStamp({lastModified: 5, size: 7}), fileStamp({lastModified: 5, size: 8}));
});
test('live updates: watch state precedence and no-change hint', () => {
  const base = {paused: false, error: null, missing: false, hasCapture: true, idleMs: 0, intervalMs: 1000};
  assert.equal(watchState(base), 'LIVE');
  assert.equal(watchState({...base, idleMs: 10001}), 'NO CHANGE');
  assert.equal(watchState({...base, intervalMs: 5000, idleMs: 20000}), 'LIVE');
  assert.equal(watchState({...base, hasCapture: false}), 'WAITING');
  assert.equal(watchState({...base, missing: true}), 'WAITING');
  assert.equal(watchState({...base, error: 'x', idleMs: 99999}), 'ERROR');
  assert.equal(watchState({...base, error: 'x', paused: true}), 'PAUSED');
});

test('completed native hierarchy metadata preserves backend, mappings and per-node precision', () => {
  const f = fixture();
  f.numerics = {profile: 'trial_f64', storage_bits: 64, body_fraction_bits: 48, field_fraction_bits: 32};
  const record = n => ({context: '41', incarnation: String(n + 1), address: n, record: n});
  f.execution = {backend: 'native_cpu', mode: 'installed_hierarchy', completed_tick: f.capture.tick,
    prepared_generation: '7', body_records: f.particles.map(p => record(p.slot)),
    comparisons: [{comparison: '9007199254740993', field: record(0), level: 0,
      calculation_bits: 64, storage_bits: 64, fraction_bits: 45}]};
  const parsed = parseSnapshot(JSON.stringify(f));
  assert.equal(parsed.execution.comparisons[0].fraction_bits, 45);
  assert.equal(parsed.execution.comparisons[0].comparison, '9007199254740993');
  const bad = edit => {const v = structuredClone(f); edit(v); assert.throws(() => validateSnapshot(v));};
  bad(v => v.execution.completed_tick = '12');
  bad(v => v.execution.backend = 'cpu_fallback');
  bad(v => v.execution.body_records.pop());
  bad(v => v.execution.comparisons[0].fraction_bits = 53);
  bad(v => v.execution.comparisons.push(v.execution.comparisons[0]));
  bad(v => v.execution.mode = 'flat');
  bad(v => v.execution.prepared_generation = null);
  bad(v => v.numerics.profile = 'legacy_f32');
  f.numerics = {profile: 'retained_f32', storage_bits: 32, body_fraction_bits: 22, field_fraction_bits: 23};
  bad(v => v.execution.comparisons[0].fraction_bits = 23);
  Object.assign(f.execution.comparisons[0], {calculation_bits: 32, storage_bits: 32, fraction_bits: 23});
  assert.equal(validateSnapshot(f), f);
  bad(v => v.execution.comparisons[0].fraction_bits = 22);
});

test('candidate observation separates status, refusal, freshness and occurrence mapping', async () => {
  const {intentDetails} = await import('../model.mjs');
  const f = fixture();
  f.numerics = {profile: 'trial_f64', storage_bits: 64, body_fraction_bits: 52, field_fraction_bits: 52};
  const record = n => ({context: '41', incarnation: String(n+1), address: n, record: n});
  f.execution = {backend: 'native_cpu', mode: 'installed_hierarchy', completed_tick: '0',
    prepared_generation: '7', body_records: f.particles.map(p => record(p.slot)),
    comparisons: [{comparison: '1', field: record(0), level: 0, calculation_bits: 64, storage_bits: 64, fraction_bits: 52}]};
  f.intent = {status: 'ok', gravity: 1, generation: '7', tick: '0', frame: [0,0,0],
    work_limit: '100', work_required: '90', work_used: '90', readback_bytes: '520',
    rows: f.particles.map(p => ({slot: p.slot, status: 1, relative: [1,0,0], position: [1+2**-40,0,0]}))};
  const parsed = parseSnapshot(JSON.stringify(f));
  assert.equal(parsed.intent.rows[0].position[0], 1+2**-40);
  assert.equal(classifyUpdate(parsed, structuredClone(parsed)), 'same');
  const changed = structuredClone(parsed); changed.intent.gravity = 2;
  assert.equal(classifyUpdate(parsed, changed), 'update');
  delete changed.intent; assert.equal(classifyUpdate(parsed, changed), 'update');
  assert.equal(intentDetails(parsed, parsed.particles[0])['Field intent'], 'Supported');
  const bad = edit => {const v = structuredClone(f); edit(v); assert.throws(() => validateSnapshot(v));};
  bad(v => v.intent.tick = '1'); bad(v => v.intent.generation = '8'); bad(v => v.intent.frame[0] = 1);
  bad(v => v.intent.rows.pop()); bad(v => v.intent.rows[1].slot = 0);
  bad(v => v.intent.rows[0].status = 0); bad(v => v.intent.rows[0].position[0] = Infinity);
  bad(v => v.intent.status = 'budget_refused'); bad(v => v.intent.work_used = '101');
  for (const status of [0,2,3]) {
    const v = structuredClone(f); v.intent.rows[0] = {slot: 0, status, position: null, relative: null};
    validateSnapshot(v); assert.equal(intentDetails(v, v.particles[0])['Intent local position'], 'Unavailable');
  }
  f.intent.status = 'budget_refused'; f.intent.rows = []; f.intent.work_used = f.intent.readback_bytes = '0';
  validateSnapshot(f); assert.equal(intentDetails(f, f.particles[0])['Field intent'], 'Observation budget refused');
  f.intent.status = 'unavailable'; validateSnapshot(f);
  delete f.intent; assert.equal(intentDetails(f, f.particles[0])['Field intent'], 'Not requested');
});
