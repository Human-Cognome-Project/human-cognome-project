import Ajv from 'ajv/dist/2020.js';
import schema from './snapshot.schema.json' with {type: 'json'};

const validate = new Ajv({allErrors: true, strict: true}).compile(schema);
const limit = (1n << 64n) - 1n;
function requireValue(ok, message) {
  if (!ok) throw new Error(message);
}
function decimal(value) {
  requireValue(BigInt(value) <= limit, 'Exact integer exceeds uint64 range.');
}
export function validateSnapshot(value) {
  requireValue(validate(value), `Unsupported or malformed snapshot: ${validate.errors?.slice(0, 3).map(e => `${e.instancePath || '/'} ${e.message}`).join('; ')}`);
  const {capture, bindings, particles, frame} = value;
  decimal(capture.tick);
  if (value.execution) {
    const e = value.execution;
    requireValue(e.completed_tick === capture.tick, 'Native completed tick disagrees with capture.');
    decimal(e.completed_tick);
    if (e.prepared_generation !== null) decimal(e.prepared_generation);
    const records = new Set(), comparisons = new Set(), fields = new Set();
    const nativeRecord = r => {
      decimal(r.context); decimal(r.incarnation);
      requireValue(BigInt(r.context) > 0n && BigInt(r.incarnation) > 0n, 'Missing native record identity.');
      return `${r.context}:${r.incarnation}:${r.address}:${r.record}`;
    };
    for (const r of e.body_records) {
      nativeRecord(r);
      requireValue(!records.has(r.record), 'Duplicate native body record.');
      records.add(r.record);
    }
    if (e.prepared_generation !== null)
      requireValue(records.size === particles.length && particles.every(p => records.has(p.slot)), 'Incomplete native occurrence mapping.');
    for (const c of e.comparisons) {
      decimal(c.comparison);
      const key = nativeRecord(c.field);
      requireValue(!comparisons.has(c.comparison) && !fields.has(key), 'Duplicate native comparison identity.');
      comparisons.add(c.comparison); fields.add(key);
    }
    requireValue((e.mode === 'installed_hierarchy') === (e.comparisons.length > 0), 'Hierarchy mode disagrees with comparison metadata.');
    if (e.mode === 'installed_hierarchy') {
      const precision = value.numerics;
      requireValue(['trial_f64', 'retained_f32'].includes(precision?.profile) &&
        e.prepared_generation !== null && e.comparisons.every(c =>
          c.calculation_bits === precision.storage_bits && c.storage_bits === precision.storage_bits &&
          (precision.profile === 'trial_f64' || c.fraction_bits === 23)),
        'Missing or inconsistent hierarchy precision/generation.');
    }
  }
  requireValue((capture.tick === '0') === (capture.phase === 'published_seeded'), 'Tick and capture phase disagree.');
  if (value.intent) {
    const q = value.intent, e = value.execution;
    for (const key of ['tick', 'work_limit', 'work_required', 'work_used', 'readback_bytes']) decimal(q[key]);
    if (q.generation !== null) decimal(q.generation);
    else requireValue(e?.mode === 'flat' && q.status === 'unavailable' && q.work_required === '0',
      'Unprepared execution cannot supply candidate results.');
    requireValue(e && q.generation === e.prepared_generation && q.tick === capture.tick &&
      q.frame.every((x, i) => Number.isFinite(x) && x === frame.reference[i]), 'Candidate frame/generation/tick mismatch.');
    requireValue(Number.isFinite(q.gravity), 'Invalid candidate gravity.');
    if (q.status === 'ok') {
      requireValue(e.mode === 'installed_hierarchy' && BigInt(q.work_used) === BigInt(q.work_required) &&
        BigInt(q.work_used) <= BigInt(q.work_limit), 'Invalid candidate work metadata.');
      const slots = new Set(), occurrenceSlots = new Set(particles.map(p => p.slot));
      for (const row of q.rows) {
        requireValue(!slots.has(row.slot) && occurrenceSlots.has(row.slot), 'Invalid candidate occurrence mapping.');
        slots.add(row.slot);
        requireValue(row.status === 1 ? Array.isArray(row.position) && Array.isArray(row.relative) &&
          [...row.position, ...row.relative].every(Number.isFinite) : row.position === null && row.relative === null,
        'Unsupported candidate coordinates must be unavailable.');
      }
      requireValue(slots.size === particles.length, 'Incomplete candidate mapping.');
    } else requireValue(q.rows.length === 0 && q.work_used === '0' && q.readback_bytes === '0',
      'Failed candidate observation contains results.');
  }
  if (value.response_trace) {
    const q=value.response_trace, e=value.execution;
    for (const key of ['tick', 'work_limit', 'work_required', 'work_used', 'readback_bytes', 'capacity', 'count']) decimal(q[key]);
    if (q.generation !== null) decimal(q.generation);
    requireValue(e && q.generation === e.prepared_generation && q.tick === capture.tick &&
      q.frame.every((x,i) => Number.isFinite(x) && x === frame.reference[i]), 'Response frame/generation/tick mismatch.');
    if (q.status === 'ok') {
      const count = BigInt(q.count), capacity = BigInt(q.capacity), required = BigInt(q.work_required);
      const baseWork = 1n + count + 16n * capacity;
      if (q.connector_work !== undefined) decimal(q.connector_work);
      // Earlier composed writers included the connector charge only in the total.
      const connectorWork = q.connector_work === undefined ? required - baseWork : BigInt(q.connector_work);
      const validConnectorWork = connectorWork === 0n ||
        (count > 0n && connectorWork >= 8n * count && connectorWork % (2n * count) === 0n &&
          q.rows.some(row => row.kind === 'preferred_point' || row.kind === 'pinned_point'));
      requireValue(e.mode === 'installed_hierarchy' && q.generation !== null &&
        count === BigInt(q.rows.length) && count <= capacity &&
        validConnectorWork && required === baseWork + connectorWork &&
        BigInt(q.work_used) === required && required <= BigInt(q.work_limit) &&
        BigInt(q.readback_bytes) === 112n * capacity, 'Invalid response shape/work metadata.');
      const packets=new Map(), comparisons=new Set();
      for (const p of q.packets) {
        decimal(p.comparison);
        requireValue(!packets.has(p.slot) && !comparisons.has(p.comparison) &&
          e.comparisons.some(c => c.comparison === p.comparison), 'Invalid response packet mapping.');
        packets.set(p.slot,p.comparison); comparisons.add(p.comparison);
      }
      requireValue(packets.size === e.comparisons.length, 'Incomplete response packet mapping.');
      for (const row of q.rows) {
        decimal(row.numerator); decimal(row.denominator);
        decimal(row.body.context); decimal(row.body.incarnation);
        const point = row.kind === 'preferred_point' || row.kind === 'pinned_point';
        const localPacket = row.kind === 'local' || point;
        requireValue(e.body_records.some(b => Object.keys(b).every(k => b[k] === row.body[k])) &&
          packets.has(row.child) && packets.has(row.parent) &&
          (!localPacket || row.child === row.parent) &&
          (!point || value.numerics?.profile === 'retained_f32') &&
          (row.kind !== 'scoped_inherited' || row.child !== row.parent), 'Invalid response recipient/path mapping.');
        const values=[...row.delta,...row.recipient,row.body_mass,row.source_mass];
        requireValue(values.every(x => x === null || Number.isFinite(x)) &&
          (!row.extraction_valid || values.every(Number.isFinite)), 'Invalid response extraction values.');
      }
    } else requireValue(q.rows.length === 0 && q.packets.length === 0 && q.work_used === '0' &&
      q.readback_bytes === '0' && q.capacity === '0' && q.count === '0' && q.connector_work === undefined &&
      (q.status !== 'unavailable' || q.work_required === '0') &&
      (q.generation !== null || (e.mode === 'flat' && q.status === 'unavailable')),
      'Failed response observation contains results.');
  }
  bindings.forEach((b, i) => {
    requireValue(b.id === i, 'Binding IDs must be contiguous and ordered.');
    if (i === 0) requireValue(b.role === 'root' && b.parent === -1 && b.level === 0, 'Invalid conceptual root.');
    else {
      requireValue(b.role !== 'root' && b.parent >= 0 && b.parent < i, 'Invalid binding ancestry.');
      requireValue(b.level === bindings[b.parent].level + (b.role === 'primary_step' ? 1 : 0), 'Conceptual level disagrees with explicit roles.');
      if (b.role !== 'primary_step') requireValue(b.units === bindings[b.parent].units, 'Compression/naming must inherit units.');
    }
  });
  const numerics = value.numerics;
  const wide = numerics?.profile === 'trial_f64';
  const declaredProjection = numerics?.position_projection === 'composed_frames';
  requireValue(!declaredProjection || numerics.profile === 'retained_f32',
    'Composed positions require retained FP32 storage.');
  // Composed captures previously identified their projection by source profile.
  const composedPositions = numerics?.profile === 'retained_f32' &&
    (declaredProjection || (value.source.kind === 'retained_warm_to_active' &&
      value.source.profile === 'retained-composed'));
  const nativeScalar = v => Number.isFinite(v) && (wide || Math.fround(v) === v);
  const ids = new Set(), slots = new Set();
  for (const p of particles) {
    requireValue(!ids.has(p.id) && !slots.has(p.slot), 'Duplicate particle identity or slot.');
    ids.add(p.id); slots.add(p.slot);
    requireValue(p.id.startsWith(`${capture.study}/`) && p.aggregate.startsWith(`${capture.study}/`), 'Mixed study occurrence identities.');
    requireValue(bindings[p.binding] && p.level === bindings[p.binding].level, 'Missing or inconsistent conceptual binding.');
    requireValue(p.position.every(composedPositions ? Number.isFinite : nativeScalar) &&
      [p.radius, p.mass].every(v => v == null || nativeScalar(v)),
    'Particle scalars must preserve the declared native representation.');
    decimal(p.exact_mass);
  }
  const focalIds = new Set();
  let total = 0, target = [0, 0, 0];
  for (const g of frame.focal_fields) {
    if (g.level_node !== undefined) {
      const node = bindings[g.level_node];
      requireValue(node && (node.role === 'root' || node.role === 'primary_step'),
        'Focal level must reference a root or primary binding.');
    }
    const id = JSON.stringify([g.kind, g.value, g.level_node ?? null, g.use ?? '']);
    requireValue(!focalIds.has(id), 'Duplicate focal field.');
    focalIds.add(id);
    if (!total) target = [...g.position];
    const next = total + g.mass;
    target = target.map((v, i) => v + (g.position[i] - v) * (g.mass / next));
    total = next;
  }
  if (!total) target = frame.reference.map(v => -v);
  requireValue(frame.target_kind === (total ? 'captured_focal_centroid' : 'legacy_origin'), 'Focal target kind disagrees with selected fields.');
  requireValue(target.every((v, i) => Number.isFinite(v) && Math.abs(v - frame.camera_target[i]) <= 1e-12 * Math.max(1, Math.abs(v))), 'Camera target disagrees with captured focal fields.');
  return value;
}
export function parseSnapshot(text) { return validateSnapshot(JSON.parse(text)); }
export function intentDetails(snapshot, particle) {
  const q = snapshot.intent;
  if (!q) return {'Field intent': 'Not requested'};
  if (q.status !== 'ok') return {'Field intent': q.status === 'budget_refused' ? 'Observation budget refused' : 'Observation unavailable'};
  const r = q.rows.find(r => r.slot === particle.slot);
  return {'Field intent': ['Absent', 'Supported', 'Unresolved coincidence', 'Unsupported'][r.status],
    'Intent gravity': q.gravity, 'Intent local position': r.position?.join(', ') ?? 'Unavailable',
    'Intent relative offset': r.relative?.join(', ') ?? 'Unavailable'};
}
export function rangesFor(snapshot) {
  const ranges = new Map();
  for (const p of snapshot.particles) {
    if (!ranges.has(p.level)) ranges.set(p.level, {min: null, max: null, known: 0, unknown: 0, total: 0});
    const r = ranges.get(p.level); ++r.total;
    if (p.mass == null) ++r.unknown;
    else {
      r.min = r.min === null ? p.mass : Math.min(r.min, p.mass);
      r.max = r.max === null ? p.mass : Math.max(r.max, p.mass); ++r.known;
    }
  }
  return ranges;
}
// The marker and legend use the same sequential palette.
const paletteStops = [[70, 100, 170], [32, 139, 163], [108, 190, 122], [250, 225, 70]];
function paletteColour(t) {
  const x = Math.max(0, Math.min(1, t)) * (paletteStops.length - 1);
  const i = Math.min(paletteStops.length - 2, Math.floor(x)), f = x - i;
  return '#' + paletteStops[i].map((v, c) =>
    Math.round(v + (paletteStops[i + 1][c] - v) * f).toString(16).padStart(2, '0')).join('');
}
export function massColour(mass, range) {
  if (mass == null) return '#9ba4b4';
  return paletteColour(range.min === range.max ? 0.5 : (mass - range.min) / (range.max - range.min));
}
export function coloursByParticipant(particles, previous = new Map()) {
  const levels = new Map();
  for (const {id, level} of particles) {
    if (!levels.has(level)) levels.set(level, new Set());
    levels.get(level).add(id);
  }
  const colours = new Map();
  for (const [level, participants] of levels) {
    const old = previous.get(level), ids = [...participants];
    if (old?.size === ids.length && ids.every(id => old.has(id))) {
      colours.set(level, old);
    } else {
      colours.set(level, new Map(ids.map((id, i) =>
        [id, paletteColour(ids.length === 1 ? 0.5 : i / (ids.length - 1))])));
    }
  }
  return colours.size === previous.size && [...colours].every(([level, values]) => values === previous.get(level))
    ? previous : colours;
}
export function selectParticles(snapshot, {level = '', exposure = '', text = ''} = {}) {
  const needle = text.toLocaleLowerCase();
  const matched = snapshot.particles.filter(p => (level === '' || p.level === Number(level)) &&
    (!exposure || p.exposure === exposure) && (!needle || `${p.id} ${p.definition} ${p.label}`.toLocaleLowerCase().includes(needle)));
  return {matched, drawable: matched, points: matched.filter(p => !(p.radius > 0)).length};
}
export function boundsFor(particles) {
  if (!particles.length) return {centre: [0, 0, 0], radius: 1};
  const min = [Infinity, Infinity, Infinity], max = [-Infinity, -Infinity, -Infinity];
  for (const p of particles) for (let i = 0; i < 3; ++i) {
    min[i] = Math.min(min[i], p.position[i] - (p.radius ?? 0));
    max[i] = Math.max(max[i], p.position[i] + (p.radius ?? 0));
  }
  const centre = min.map((v, i) => v + (max[i] - v) / 2);
  return {centre, radius: Math.max(...max.map((v, i) => v - centre[i]))};
}
// Live watching. Updates inside one session+study keep the person's frame;
// anything else is a new capture. Identical session/study/generation/tick is no change.
export function classifyUpdate(previous, next) {
  const a = previous?.capture, b = next.capture;
  if (!a || a.session !== b.session || a.study !== b.study) return 'replace';
  return a.generation === b.generation && a.tick === b.tick &&
    JSON.stringify(previous.intent ?? null) === JSON.stringify(next.intent ?? null) ? 'same' : 'update';
}
export const minPollMs = 100, defaultPollMs = 1000;
export function pollInterval(value, fallback = defaultPollMs) {
  const v = Math.round(Number(value));
  return value === '' || value === null || !Number.isFinite(v) ? fallback : Math.min(3600000, Math.max(minPollMs, v));
}
// A reference change moves the local frame, not the objects. The viewer keeps the camera in the display frame fixed
// at the replacing capture's reference and adds this per-axis double difference (never an absolute origin) to local
// positions, so physical positions stay put. The result is exact whenever the new local values are the old ones minus the delta.
export const referenceShift = (displayReference, reference) => reference.map((v, i) => v - displayReference[i]);
export const fileStamp = file => `${file.lastModified}:${file.size}`;
export const resolveSelection = (particles, id) => particles.find(p => p.id === id) ?? null;
// NO CHANGE is only a display hint: no new capture for longer than ten polls (at least ten seconds).
// It does not mean the engine stopped; the native capture interval may be longer.
export function watchState({paused, error, missing, hasCapture, idleMs, intervalMs}) {
  if (paused) return 'PAUSED';
  if (error) return 'ERROR';
  if (!hasCapture || missing) return 'WAITING';
  return idleMs > Math.max(10000, 10 * intervalMs) ? 'NO CHANGE' : 'LIVE';
}
