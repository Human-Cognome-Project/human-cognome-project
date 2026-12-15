import {test} from 'node:test';
import assert from 'node:assert/strict';
import {parseViewportCapture, selectionPaths, TailHistory, auraRadius, sphereOverlap, hitTree} from '../review-model.mjs';
import {coloursByParticipant, massColour} from '../model.mjs';
import {reviewFixture} from './review-fixture.mjs';

const parse = data => parseViewportCapture(JSON.stringify(data));
test('joined capture distinguishes shared definitions, membership and folded contents', () => {
  const {captures, tickOffset} = parse(reviewFixture()), current = captures.at(-1);
  const [a, b, organizer] = current.particles.keys();
  assert.equal(tickOffset, 19785n);
  assert.equal(current.particles.size, 3);
  assert.equal(current.occurrences.size, 5);
  assert.equal(current.occurrences.get(a + '/0').exposed, false);
  assert.deepEqual([...current.children.get(organizer)], [a, b]);
  assert.deepEqual([...current.fields.get('50').members], [[a, [{ordinal: 0, exact: '4', fraction: 1}]],
    [b, [{ordinal: 0, exact: '4', fraction: 1}]]]);
  const stack = selectionPaths(current, [a, b]);
  assert.deepEqual(stack.objects[0].map(path => path[0].id), [a, b]);
  assert.deepEqual([...stack.fields.find(f => f.field.comparison === '50').selected], [a, b]);
  assert.deepEqual([...stack.fields.find(f => f.field.comparison === '60').selected], [a]);
});

test('export validation keys field and connector data to the accepted pose', () => {
  const reject = (edit, reason) => {
    const raw = reviewFixture();
    edit(raw);
    assert.throws(() => parse(raw), reason);
  };
  reject(raw => raw.inventory.provenance.revision = 'other', /catalogue revision/);
  reject(raw => raw.captures[0].completed_tick = 2, /generation or tick/);
  reject(raw => raw.captures[0].generation = 7, /generation or tick/);
  reject(raw => raw.captures[0].live_fields[0].record = 51, /field record/);
  reject(raw => raw.captures[0].participation[0].field_record = 51, /participation/);
  reject(raw => raw.captures[0].inspection.connectors[0].parent += '/0', /connector/);
  reject(raw => raw.captures[0].inspection.connectors.push({
    id: raw.captures[0].observation.particles[2].id, parent: raw.captures[0].observation.particles[0].id, offset: [0, 0, 0]
  }), /cycle/);
  reject(raw => raw.captures[2] = raw.captures[1], /ordered completed ticks/);
  assert.equal(parse(reviewFixture().captures[0].observation).captures[0].participationAvailable, false);
});

test('hit paths count distinct drawn occurrences and omit folded contents', () => {
  const raw = reviewFixture();
  const [a, b, ancestor] = raw.captures[0].observation.particles.map(p => p.id);
  raw.inventory.occurrences[0].organizer = b;
  const capture = parse(raw).captures[0];
  // A's declared route also reaches the shared organizer through B's route.
  const root = hitTree(capture, [a, ancestor, a, a + '/0']);
  const group = root.children.get(ancestor);
  assert.deepEqual([...root.ids], [a, ancestor]);
  assert.deepEqual([...group.ids], [a, ancestor]);
  assert.equal(group.hit, true);
  assert.equal(group.children.get(a).hit, true);
  assert.equal(group.children.get(b).hit, false);
  assert.equal(group.children.get(b).children.get(a).hit, true);
  assert.deepEqual([...group.children.get(b).ids], [a]);

  const filtered = hitTree(capture, [a]);
  assert.deepEqual([...filtered.ids], [a]);
  assert.equal(filtered.children.get(ancestor).hit, false);
  assert.equal(filtered.children.get(ancestor).ids.size, 1);
});

test('participant colours sample each level in order and change only when membership changes', () => {
  const cohorts = [[6, 4], [4, 20], [7, 1]];
  const particles = cohorts.flatMap(([level, count]) =>
    Array.from({length: count}, (_, i) => ({level, id: `${level}/${i}` })));
  const first = coloursByParticipant([...particles, particles[0]]);
  for (const [level, count] of cohorts) {
    const assigned = first.get(level);
    assert.equal(assigned.size, count);
    assert.equal(new Set(assigned.values()).size, count);
    const expected = Array.from({length: count}, (_, i) =>
      massColour(i, {min: 0, max: count - 1}));
    assert.deepEqual([...assigned.values()], expected);
  }
  assert.equal(coloursByParticipant([...particles].reverse(), first), first);
  const changed = coloursByParticipant(particles.filter(p => p.id !== '4/10'), first);
  assert.equal(changed.get(4).size, 19);
  assert.equal(changed.get(6), first.get(6));
  assert.equal(changed.get(7), first.get(7));
});

test('tails use completed tick spacing, frame differences and actual recorded poses', () => {
  const raw = reviewFixture();
  raw.captures[1].observation.frame.reference[0] = 1;
  raw.captures[1].observation.frame.camera_target[0] = -1;
  raw.captures[1].observation.particles[0].position[0] = 0;
  const {captures: [start, earlier, current]} = parse(raw), history = new TailHistory();
  const [id, other, owner] = current.particles.keys();
  const target = {kind: 'occurrence', id};
  const second = {kind: 'occurrence', id: other};
  history.update(start, [], 12n);
  history.update(earlier, [target], 12n);
  assert.deepEqual(history.observations(target).map(s => s.tick), [2n]);
  assert.equal(history.tail(target).estimate, null);
  history.update(earlier, [target, second], 12n);
  history.update(current, [target, second], 12n);
  history.update(current, [target, second], 12n);
  const tail = history.tail(target);
  assert.deepEqual(tail.estimate.velocity.map(n => n || 0), [0.5, 0, 0]);
  assert.deepEqual(tail.estimate.extension, [-6, 0, 0]);
  assert.equal(tail.estimate.elapsed, 6n);
  assert.deepEqual(tail.recorded.map(p => p.tick), [2n]);
  history.update(current, [target], 12n);
  assert.deepEqual(history.observations(second), []);
  assert.deepEqual(history.observations(target).map(s => s.tick), [2n, 8n]);
  history.update(current, [target, second], 12n);
  assert.deepEqual(history.observations(second).map(s => s.tick), [8n]);
  history.update(current, [target], 5n);
  history.update(current, [target], 12n);
  assert.deepEqual(history.observations(target).map(s => s.tick), [8n]);
  history.update(start, [target], 12n);
  history.update(earlier, [target], 12n);
  history.update(current, [target], 12n);
  assert.deepEqual(history.tail(target, owner).estimate.extension, [0, 0, 0]);
  assert.deepEqual(history.tail(target, owner).recorded.map(p => p.tick), [0n, 2n]);
  const changed = parse(reviewFixture()).captures[2];
  changed.snapshot.capture.session = 'new session';
  history.update(changed, [target], 12n);
  assert.deepEqual(history.observations(target).map(s => s.tick), [0n, 2n, 8n, 8n]);
  assert.equal(new Set(history.observations(target).map(s => s.segment)).size, 2);
  assert.equal(history.tail(target).estimate, null);
  const visible = changed.particles.get(id);
  changed.particles.delete(id);
  changed.connectors.delete(id);
  changed.snapshot.capture.tick = '9';
  changed.snapshot.frame.reference = [16, 0, 0];
  history.update(changed, [target], 12n);
  assert.deepEqual(history.observations(target).map(s => s.tick), [0n, 2n, 8n, 8n]);
  assert.deepEqual(history.tail(target).current, [-12, 0, 0]);
  assert.equal(history.tail(target).estimate, null);
  changed.particles.set(id, visible);
  changed.snapshot.capture.tick = '10';
  history.update(changed, [target], 12n);
  assert.equal(history.tail(target).estimate.elapsed, 2n);
});

test('aura radius uses captured mass and coefficient, and overlap uses 3D distance', () => {
  const centre = [0, 0, 0], field = {position: centre, mass: 8};
  assert.ok(Math.abs(auraRadius(field, 2, 4) - 2) <= 4 * Number.EPSILON);
  assert.equal(auraRadius(field, 2, 0), null);
  const a = {position: centre, radius: 2};
  assert.equal(sphereOverlap(a, {position: [0, 0, 4], radius: 2}).kind, 'touching');
  assert.equal(sphereOverlap(a, {position: [0, 0, 4.1], radius: 2}).kind, 'separate');
  assert.equal(sphereOverlap(a, {position: [0, 0, 0.5], radius: 1}).kind, 'contained');
  const lens = sphereOverlap(a, {position: [0, 0, 3], radius: 2});
  assert.equal(lens.kind, 'lens');
  assert.deepEqual(lens.direction, [0, 0, 1]);
  assert.deepEqual(lens.angles, [Math.acos(0.75), Math.acos(0.75)]);
});
