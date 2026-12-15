import {validateSnapshot, referenceShift} from './model.mjs';

export const reviewSchema = 'hcp.viewport.review';
const coordinates = value => Array.isArray(value) && value.length === 3 && value.every(Number.isFinite);
const uint = value => typeof value === 'string' && /^(0|[1-9][0-9]*)$/.test(value);
const epoch = ({capture}) => JSON.stringify([capture.study, capture.session, capture.generation]);
const nameOrder = (a, b) => a.localeCompare(b, undefined, {numeric: true});
export const shortId = id => id.slice(id.indexOf('/') + 1);
const required = (condition, message) => { if (!condition) throw new Error(message); };

export function provenance(snapshot) {
  const {catalogue_selection: selection, catalogue_revision: revision} = snapshot.source;
  return {study: snapshot.capture.study, selection, revision};
}
export function focusKey(snapshot) {
  const fields = snapshot.frame.focal_fields.map(f => JSON.stringify([f.kind, f.value, f.level_node, f.use])).sort();
  return JSON.stringify([snapshot.capture.study, fields]);
}
const sameProvenance = (a, b) => a?.study === b.study && typeof b.selection === 'string' &&
  typeof b.revision === 'string' && a.selection === b.selection && a.revision === b.revision;

function normalize(native, inventory) {
  const snapshot = validateSnapshot(native.observation ?? native);
  const isNative = native.observation !== undefined;
  if (isNative) {
    required((native.status === undefined || native.status === 'ok') &&
      String(native.completed_tick) === snapshot.capture.tick &&
      String(native.generation) === snapshot.execution?.prepared_generation,
    'Native inspection and snapshot generation or tick disagree.');
  }
  const particles = new Map(snapshot.particles.map(p => [p.id, p]));
  const occurrences = new Map();
  const choices = inventory?.occurrences ?? native.inspection?.occurrences ?? native.source_occurrences ?? [];
  required(Array.isArray(choices), 'Invalid occurrence inventory.');
  for (const entry of choices) {
    required(typeof entry.id === 'string' && entry.id.startsWith(snapshot.capture.study + '/') &&
      typeof entry.definition === 'string' && typeof entry.revision === 'string' && uint(entry.exact_mass) &&
      Number.isInteger(entry.level_node) && snapshot.bindings[entry.level_node] &&
      (!entry.parent || (typeof entry.parent.id === 'string' && Number.isInteger(entry.parent.ordinal) &&
       entry.parent.ordinal >= 0 && uint(entry.parent.exact_share))) &&
      (!entry.organizer || typeof entry.organizer === 'string') &&
      (entry.pinned === undefined || entry.pinned === true) && !occurrences.has(entry.id),
    'Invalid or duplicate declared occurrence.');
    const p = particles.get(entry.id);
    required(!p || p.definition === entry.definition, 'Occurrence inventory definition differs from captured position.');
    occurrences.set(entry.id, {...entry, label: p?.label || entry.label || '', level: snapshot.bindings[entry.level_node].level, exposed: !!p});
  }
  for (const p of particles.values())
    if (!occurrences.has(p.id)) occurrences.set(p.id, {...p, exposed: true});
  if (inventory && native.source_occurrences) {
    for (const row of native.source_occurrences) {
      const entry = occurrences.get(row.id);
      required(entry?.revision === row.revision && entry?.definition === row.definition,
        'Declared occurrence differs from the capture revision.');
    }
  }
  const children = new Map(), components = new Map();
  function link(links, parent, child) {
    if (!links.has(parent)) links.set(parent, new Set());
    links.get(parent).add(child);
  }
  const definitions = new Map();
  for (const entry of occurrences.values()) {
    if (!definitions.has(entry.definition) || (!definitions.get(entry.definition).label && entry.label))
      definitions.set(entry.definition, entry);
    const parent = entry.parent?.id;
    if (parent && occurrences.has(parent) && parent !== entry.id) {
      link(children, parent, entry.id); link(components, parent, entry.id);
    }
    if (entry.organizer && occurrences.has(entry.organizer) && entry.organizer !== entry.id)
      link(children, entry.organizer, entry.id);
  }

  const fields = new Map(), byRecord = new Map(), byOccurrence = new Map();
  const comparisons = new Map(snapshot.execution?.comparisons.map(c => [c.comparison, c.field.record]));
  for (const raw of native.live_fields ?? []) {
    required(uint(raw.comparison) && Number.isInteger(raw.record) && !fields.has(raw.comparison) &&
      !byRecord.has(raw.record) && (!comparisons.size || comparisons.get(raw.comparison) === raw.record) &&
      typeof raw.object === 'string' && (raw.position === undefined || coordinates(raw.position)) &&
      (raw.mass === undefined || (Number.isFinite(raw.mass) && raw.mass >= 0)) &&
      (!raw.organizer || particles.has(raw.organizer)), 'Invalid or mismatched native field record.');
    const definition = definitions.get(raw.object), organizer = occurrences.get(raw.organizer);
    const field = {...raw, label: organizer?.label || definition?.label || shortId(raw.object),
      definitionLevel: definition?.level, level: snapshot.bindings[raw.level_node]?.level, members: new Map()};
    fields.set(field.comparison, field); byRecord.set(raw.record, field);
  }
  for (const raw of native.participation ?? []) {
    const field = byRecord.get(raw.field_record);
    required(field && particles.has(raw.occurrence) && uint(raw.exact_count) &&
        Number.isInteger(raw.ordinal) && raw.ordinal >= 0 &&
        Number.isFinite(raw.share) && raw.share >= 0 && raw.share <= 1,
      'Invalid native participation row.');
    if (!field.members.has(raw.occurrence)) field.members.set(raw.occurrence, []);
    const rows = field.members.get(raw.occurrence);
    required(!rows.some(r => r.ordinal === raw.ordinal), 'Duplicate native participation ordinal.');
    rows.push({ordinal: raw.ordinal, exact: raw.exact_count, fraction: raw.share});
    link(byOccurrence, raw.occurrence, field.comparison);
    if (field.organizer && field.organizer !== raw.occurrence)
      link(children, field.organizer, raw.occurrence);
  }
  const connectors = new Map();
  for (const c of native.inspection?.connectors ?? []) {
    required(particles.has(c.id) && particles.has(c.parent) && c.id !== c.parent &&
      !connectors.has(c.id) && coordinates(c.offset), 'Invalid or mismatched connector coordinate.');
    connectors.set(c.id, c);
  }
  for (const id of connectors.keys()) {
    const seen = new Set();
    for (let cursor = id; connectors.has(cursor); cursor = connectors.get(cursor).parent) {
      required(!seen.has(cursor), 'Connector path contains a cycle.');
      seen.add(cursor);
    }
  }
  const fullInventory = !!inventory || !!native.inspection?.occurrences;
  return {snapshot, particles, occurrences, fields, byOccurrence, children, components, connectors,
    fullInventory, enriched: isNative, participationAvailable: Array.isArray(native.participation),
    coefficient: snapshot.source.parameters?.centroid_streams
      ? snapshot.source.parameters.centroid_stream_strength : undefined};
}

export function parseViewportCapture(text) {
  const json = JSON.parse(text);
  required(json && typeof json === 'object' && !Array.isArray(json), 'Unsupported capture.');
  if (json.schema !== reviewSchema) return {captures: [normalize(json, null)], tickOffset: 0n, review: false};
  const {captures, inventory, tick_offset: offset} = json;
  required(json.version === 1 && uint(offset) && Array.isArray(captures) && captures.length, 'Unsupported review bundle.');
  const parsed = captures.map(event => {
    required(event.observation && (!inventory || sameProvenance(inventory.provenance, provenance(event.observation))),
      'Review inventory belongs to a different study or catalogue revision.');
    return normalize(event, inventory);
  });
  const first = parsed[0].snapshot.capture;
  let previous = -1n;
  for (const {snapshot: {capture}} of parsed) {
    const tick = BigInt(capture.tick);
    required(capture.study === first.study && capture.session === first.session && tick > previous,
      'Review poses must be ordered completed ticks from one study session.');
    previous = tick;
  }
  return {captures: parsed, tickOffset: BigInt(offset), review: true};
}

export function hitTree(capture, hits) {
  const branch = () => ({hit: false, ids: new Set(), children: new Map()});
  const root = branch();
  const exposed = capture.particles;

  function insert(path, hit) {
    let node = root;
    node.ids.add(hit);
    for (const id of path) {
      if (!node.children.has(id)) node.children.set(id, branch());
      node = node.children.get(id);
      node.ids.add(hit);
    }
    node.hit = true;
  }

  function visit(id, hit, path, seen) {
    const next = exposed.has(id) ? [id, ...path] : path;
    seen.add(id);
    const organizers = new Set([capture.occurrences.get(id)?.organizer]);
    for (const comparison of capture.byOccurrence.get(id) ?? [])
      organizers.add(capture.fields.get(comparison)?.organizer);
    const parents = [...organizers].filter(parent => capture.occurrences.has(parent) && !seen.has(parent));
    if (parents.length) {
      for (const parent of parents) visit(parent, hit, next, seen);
    } else insert(next, hit);
    seen.delete(id);
  }

  // Every selectable leaf originates in the drawn hit set. Ancestors only describe its recorded paths.
  for (const id of new Set(hits)) if (exposed.has(id)) visit(id, id, [], new Set());
  return root;
}

export function selectionPaths(capture, selection) {
  const meta = new Map(), relatedFields = new Map(), objectPaths = new Map();
  const accumulate = (target, key, id, data) => {
    if (!target.has(key)) target.set(key, {...data, selected: new Set()});
    target.get(key).selected.add(id);
  };
  for (const id of selection) {
    const visited = new Set();
    const visit = (current, depth) => {
      if (visited.has(current)) return;
      visited.add(current);
      const object = capture.occurrences.get(current);
      if (!object) return;
      for (const key of capture.byOccurrence.get(current) ?? []) {
        const field = capture.fields.get(key);
        if (!depth) accumulate(relatedFields, key, id, {field});
        if ((field.level ?? object.level) > object.level || (field.organizer && field.organizer !== current))
          accumulate(meta, 'field:'+key, id, {field});
        if (field.organizer && field.organizer !== current) visit(field.organizer, depth + 1);
      }
      for (const parent of [object.organizer, object.parent?.id]) {
        const ancestor = capture.occurrences.get(parent);
        if (!ancestor || parent === current) continue;
        accumulate(meta, 'occurrence:'+parent, id, {object: ancestor});
        visit(parent, depth + 1);
      }
    };
    visit(id, 0);
    const seen = new Set();
    const path = [];
    for (let object = capture.occurrences.get(id); object && !seen.has(object.id);
         object = capture.occurrences.get(object.parent?.id)) {
      path.push(object); seen.add(object.id);
    }
    // Each occurrence path stays attached to its own anchors and siblings.
    const identity = JSON.stringify([...path].reverse().map(o => o.definition));
    if (!objectPaths.has(identity)) objectPaths.set(identity, []);
    objectPaths.get(identity).push(path.reverse());
  }
  const level = item => item.field?.level ?? item.object?.level ?? -1;
  return {meta: [...meta.values()].sort((a,b) => level(b)-level(a)),
    fields: [...relatedFields.values()].sort((a,b) => nameOrder(a.field.comparison,b.field.comparison)),
    objects: [...objectPaths.values()]};
}

export const trackKey = ({kind, id, object, organizer}) => JSON.stringify([kind, id, object, organizer]);

export class TailHistory {
  tracks = new Map();
  timeline = null;
  tick = null;
  reference = null;
  segment = 0;
  length = 32n;

  update(capture, targets, length, offset = 0n) {
    const tick = BigInt(capture.snapshot.capture.tick) + offset;
    const timeline = epoch(capture.snapshot);
    if (timeline !== this.timeline || tick < this.tick) ++this.segment;
    this.timeline = timeline; this.tick = tick;
    this.reference = capture.snapshot.frame.reference;
    if (length > 0n) this.length = length;
    const keys = new Set(targets.map(trackKey));
    for (const key of this.tracks.keys()) if (!keys.has(key)) this.tracks.delete(key);
    for (const target of targets) {
      const key = trackKey(target);
      if (!this.tracks.has(key)) this.tracks.set(key, []);
      const samples = this.tracks.get(key);
      const earliest = tick - this.length;
      const kept = samples.filter(s => s.tick >= earliest && s.tick <= tick);
      const occurrence = target.kind === 'occurrence';
      const position = occurrence ? capture.particles.get(target.id)?.position
        : target.available === false ? null : capture.fields.get(target.id)?.position;
      const connector = occurrence ? capture.connectors.get(target.id) : null;
      if ((position || connector) && !kept.some(s => s.segment === this.segment && s.tick === tick)) {
        // Keep one observation of a completed pose when revisiting the same timeline.
        const duplicate = kept.findIndex(s => s.timeline === timeline && s.tick === tick);
        if (duplicate >= 0) kept.splice(duplicate, 1);
        kept.push({tick, timeline, segment: this.segment, position, connector, reference: capture.snapshot.frame.reference});
      }
      this.tracks.set(key, kept);
    }
  }

  observations(target) { return this.tracks.get(trackKey(target)) ?? []; }

  tail(target, space = null) {
    const positioned = this.observations(target).map(sample => {
      const position = !space ? sample.position
        : target.id === space && target.kind === 'occurrence' && sample.position ? [0, 0, 0]
        : sample.connector?.parent === space ? sample.connector.offset : null;
      return {...sample, position};
    }).filter(sample => sample.position);
    const latest = positioned.at(-1);
    if (!latest) return null;
    const viewShift = space ? [0, 0, 0] : referenceShift(this.reference, latest.reference);
    const current = latest.position.map((x, i) => x + viewShift[i]);
    const recorded = positioned.slice(0, -1).map(p => {
      const shift = space ? [0, 0, 0] : referenceShift(latest.reference, p.reference);
      return {tick: p.tick, segment: p.segment, relative: latest.position.map((x, i) => (p.position[i] - x) + shift[i])};
    }).filter(point => coordinates(point.relative));
    const tail = {current, tick: latest.tick, segment: latest.segment, recorded, estimate: null};
    const last = recorded.findLast(p => p.segment === latest.segment);
    if (!last || latest.tick !== this.tick || latest.segment !== this.segment) return tail;
    const elapsed = latest.tick - last.tick;
    const velocity = last.relative.map(x => -x / Number(elapsed));
    const extension = last.relative.map(x => x * (Number(this.length) / Number(elapsed)));
    if (coordinates(extension)) tail.estimate = {extension, velocity, elapsed, previousTick: last.tick};
    return tail;
  }
}

export function auraRadius(field, coefficient, threshold) {
  if (!field?.position || !(field.mass > 0) || !Number.isFinite(coefficient) || !(coefficient > 0) ||
      !Number.isFinite(threshold) || !(threshold > 0)) return null;
  const radius = Math.sqrt(coefficient) * (Math.sqrt(field.mass) / Math.sqrt(threshold));
  return Number.isFinite(radius) && radius > 0 ? radius : null;
}

// Both inputs are in one view frame. Normalize ratios before squaring.
// Positive-volume intersections are represented by the two actual spherical caps.
export function sphereOverlap(a, b) {
  const scale = Math.max(a.radius,b.radius);
  const vector = b.position.map((x,i) => x - a.position[i]);
  const distance = Math.hypot(...vector);
  const d = distance / scale, r = a.radius / scale, s = b.radius / scale;
  if (d > r+s) return {kind: 'separate'};
  if (d === r+s) return {kind: 'touching'};
  if (d <= Math.abs(r-s)) return {kind: 'contained', sphere: r < s ? 0 : 1};
  const side = (d*d + (r-s)*(r+s)) / (2*d);
  const angle = x => Math.acos(Math.max(-1,Math.min(1,x)));
  return {kind: 'lens', direction: vector.map(x=>x/distance), angles: [angle(side/r), angle((d-side)/s)]};
}
