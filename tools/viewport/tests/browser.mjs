import {chromium} from 'playwright';
import {readFile, mkdir, writeFile} from 'node:fs/promises';
import {resolve} from 'node:path';
import {pathToFileURL} from 'node:url';
import {createHash} from 'node:crypto';
import {existsSync} from 'node:fs';
import assert from 'node:assert/strict';
import {massColour, rangesFor, boundsFor} from '../model.mjs';
import {reviewFixture} from './review-fixture.mjs';

const root = resolve(import.meta.dirname, '..');
const snapshotPath = resolve(process.argv[2] || `${root}/examples/letter-study.json`);
const resultsPath = resolve(process.argv[3] || `${root}/tests/results`);
const inMemory = process.env.HCP_VIEWPORT_IN_MEMORY === '1';
await mkdir(resultsPath, {recursive: true});
const nativeText = await readFile(snapshotPath, 'utf8'), native = JSON.parse(nativeText);
assert.ok(['retained_cold_to_warm_to_active', 'bounded_native_current_hierarchy'].includes(native.source.kind));
const browser = await chromium.launch({executablePath: process.env.HCP_CHROMIUM || (existsSync('/usr/bin/chromium') ? '/usr/bin/chromium' : chromium.executablePath()), headless: true,
  args: ['--no-sandbox', '--use-angle=swiftshader', '--enable-unsafe-swiftshader']});
const context = await browser.newContext({offline: true, viewport: {width: 1440, height: 1000}, deviceScaleFactor: 1});
const page = await context.newPage(), errors = [], externalRequests = [];
page.on('pageerror', e => errors.push(e.message));
page.on('request', r => { if (/^https?:/.test(r.url())) externalRequests.push(r.url()); });
let checks = 0;
const check = (ok, label) => { assert.ok(ok, label); checks++; };
// OrbitControls normalizes camera targets during its display transform. Bound
// that round trip only; imported native particle coordinates remain exact below.
const cameraPoint = (actual, expected) => actual.every((v, i) =>
  Math.abs(v - expected[i]) <= 32 * Number.EPSILON * Math.max(1, ...expected.map(Math.abs)));
const state = () => page.evaluate(() => window.HCPViewport.inspect());
async function load(value, name = 'fixture.json') {
  await page.locator('#file').setInputFiles({name, mimeType: 'application/json', buffer: Buffer.from(typeof value === 'string' ? value : JSON.stringify(value))});
}
async function waitStudy(study, generation, tick) {
  await page.waitForFunction(({study, generation, tick}) => {
    const c = window.HCPViewport?.inspect().snapshot?.capture;
    return c?.study === study && c.generation === generation && c.tick === tick;
  }, {study, generation, tick});
  await page.evaluate(() => new Promise(requestAnimationFrame));
}
async function openViewport(target) {
  if (inMemory) {
    // For managed cloud browsers that disallow file navigation. Supply the
    // exact page assets as document content without changing browser policy.
    const html = await readFile(`${root}/index.html`, 'utf8');
    const css = await readFile(`${root}/viewport.css`, 'utf8');
    await target.setContent(html.replace('<link rel="stylesheet" href="viewport.css">', `<style>${css}</style>`)
      .replace('<script defer src="vendor/viewer.bundle.js"></script>', ''));
    await target.addScriptTag({content: await readFile(`${root}/vendor/viewer.bundle.js`, 'utf8')});
  } else await target.goto(pathToFileURL(`${root}/index.html`).href);
  await target.waitForFunction(() => window.HCPViewport);
}
try {
  await openViewport(page);
  check(await page.locator('#error').isHidden(), 'offline WebGL starts');
  await load(nativeText, 'letter-study.json');
  await waitStudy(native.capture.study, native.capture.generation, native.capture.tick);
  let current = await state();
  check(current.drawn.length === native.particles.length, 'all real native particles drawn');
  if (native.execution) {
    check(JSON.stringify(current.snapshot.execution) === JSON.stringify(native.execution), 'actual execution metadata survives viewer import');
    check((await page.locator('#capture-meta').textContent()).includes(native.execution.backend), 'actual backend displayed');
    if (native.execution.mode === 'installed_hierarchy')
      check((await page.locator('#capture-meta').textContent()).includes('Comparison precision'), 'per-comparison precision disclosed');
  }
  const ranges = rangesFor(native);
  for (const p of native.particles) {
    const actual = current.drawn.find(v => v.id === p.id);
    assert.deepEqual(actual.position, p.position); checks++;
    check(actual.radius === p.radius, 'actual native radius matches instance transform');
    check(actual.colour === massColour(p.mass, ranges.get(p.level)), 'instance colour agrees with fixed mass mapping');
  }
  check(current.snapshot.frame.reference.every((v, i) => v === native.frame.reference[i]), 'double reference separate');
  const nativeMetrics = {...current.metrics};
  await page.screenshot({path: `${resultsPath}/letter-study.png`});
  const digest = text => createHash('sha256').update(text).digest('hex');
  const before = digest(JSON.stringify(current.snapshot)), legendBefore = await page.locator('#legends').textContent();
  await page.locator('#level').selectOption('1');
  current = await state();
  check(current.drawn.length === native.particles.filter(p => p.level === 1).length, 'level filtering');
  check(await page.locator('#legends').textContent() === legendBefore, 'legends unchanged by filter');
  await page.locator('#objects button').first().click();
  current = await state();
  check(!!current.selected && await page.locator('#inspection').isVisible(), 'click list inspection');
  await page.locator('#frame-selection').click();
  check(cameraPoint((await state()).camera.target, native.particles.find(p => p.id === current.selected).position), 'frame selection');
  await page.locator('#level').selectOption('');
  await page.locator('#frame-all').click();
  const canvas = await page.locator('canvas').boundingBox();
  const beforeOrbit = (await state()).camera;
  await page.mouse.move(canvas.x + canvas.width * 0.65, canvas.y + canvas.height * 0.4);
  await page.mouse.down(); await page.mouse.move(canvas.x + canvas.width * 0.65 + 70, canvas.y + canvas.height * 0.4 + 20, {steps: 5}); await page.mouse.up();
  check(JSON.stringify((await state()).camera.position) !== JSON.stringify(beforeOrbit.position), 'orbit changes camera');
  const beforePan = (await state()).camera;
  await page.mouse.move(canvas.x + canvas.width * 0.6, canvas.y + canvas.height * 0.3);
  await page.mouse.down({button: 'right'}); await page.mouse.move(canvas.x + canvas.width * 0.6 + 30, canvas.y + canvas.height * 0.3 + 20, {steps: 3}); await page.mouse.up({button: 'right'});
  check(JSON.stringify((await state()).camera.target) !== JSON.stringify(beforePan.target), 'pan changes camera target');
  const beforeZoom = (await state()).camera;
  await page.mouse.wheel(0, -120);
  await page.waitForFunction(({position}) => window.HCPViewport.inspect().camera.position.some((v, i) => v !== position[i]), beforeZoom);
  const distance = ({position, target}) => Math.hypot(...position.map((v, i) => v - target[i]));
  const zoomDistance = distance(beforeZoom) * 0.95 ** 1.2;
  check(Math.abs(distance((await state()).camera) - zoomDistance) < 1e-10, 'wheel keeps the exact zoom destination');
  await page.waitForFunction(expected => Math.abs(window.HCPViewport.inspect().displayed_distance - expected) < 1e-10, zoomDistance);
  await page.locator('#focus').click();
  check(cameraPoint((await state()).camera.target, native.frame.camera_target), 'study focus uses captured target');
  check(digest(JSON.stringify((await state()).snapshot)) === before, 'camera and filters preserve captured model');
  await page.locator('#frame-all').click();
  await page.evaluate(() => new Promise(requestAnimationFrame));
  current = await state();
  const candidate = current.drawn.find(p => p.screen.z > -1 && p.screen.z < 1 && p.screen.y > canvas.y + 70 && p.screen.y < canvas.y + canvas.height - 90);
  assert.ok(candidate, 'visible marker for picking');
  await page.mouse.click(canvas.x + 10, canvas.y + canvas.height / 2);
  check((await state()).selected === null, 'empty-space picking clears selection');
  await page.mouse.click(candidate.screen.x, candidate.screen.y);
  check(!!(await state()).selected, 'click selects a visible captured marker');
  await load('{invalid', 'invalid.json');
  await page.waitForFunction(() => !document.getElementById('error').hidden);
  check(digest(JSON.stringify((await state()).snapshot)) === before, 'invalid file retains identified prior snapshot');

  // Edge cases are mutations of a capture solely for UI validation, not native evidence.
  const synthetic = structuredClone(native);
  delete synthetic.execution; // Fabricated UI values carry no native execution attestation.
  synthetic.capture = {...synthetic.capture, generation: '12345678-1234-1234-1234-123456789abc', label: 'UI validation fixture'};
  delete synthetic.particles[0].radius; synthetic.particles[1].radius = 0;
  synthetic.particles[2].mass = null; synthetic.particles[2].exact_mass = '9223372036854775811';
  synthetic.particles[2].label = '<img src=x onerror=alert(1)> "é"\n';
  await load(synthetic); await waitStudy(synthetic.capture.study, synthetic.capture.generation, synthetic.capture.tick);
  current = await state();
  check(current.drawn.length === native.particles.length, 'missing and zero extents display as points');
  check(current.drawn[0].radius > 0 && current.drawn[1].radius > 0, 'point marker size lives in the viewer');
  check((await page.locator('#omissions').textContent()).includes('2 point markers'), 'visible point marker count');
  check((await page.locator('#level').inputValue()) === '' && !current.selected, 'generation replacement clears filter/selection');
  await page.locator('#search').fill(synthetic.particles[2].id);
  await page.locator('#objects button').first().click();
  check((await page.locator('#details').textContent()).includes('9223372036854775811'), 'large exact integer inspected');
  check(await page.locator('#objects img').count() === 0, 'labels remain text');
  const unknown = (await state()).drawn[0];
  check(unknown.colour === '#9ba4b4', 'unknown mass grey');

  const overlap = structuredClone(synthetic);
  overlap.capture.generation = '13345678-1234-1234-1234-123456789abc';
  const look = (await state()).camera;
  const direction = look.position.map((v, i) => v - look.target[i]);
  const length = Math.hypot(...direction);
  overlap.particles = [
    {...synthetic.particles[0], position: direction.map(v => Math.fround(0.5 * v / length)), radius: 0.125},
    {...synthetic.particles[1], position: [0, 0, 0], radius: 0.375}
  ];
  await load(overlap); await waitStudy(overlap.capture.study, overlap.capture.generation, overlap.capture.tick);
  await page.locator('#objects button').nth(1).click();
  await page.locator('#frame-selection').click();
  await page.evaluate(() => new Promise(requestAnimationFrame));
  const pick = async (marker, x = marker.screen.x, y = marker.screen.y) => {
    await page.mouse.click(canvas.x + 10, canvas.y + canvas.height / 2);
    assert.ok(await page.evaluate(([x, y]) => document.elementFromPoint(x, y)?.tagName === 'CANVAS', [x, y]));
    await page.mouse.click(x, y);
    const picked = await state();
    assert.equal(picked.selected, marker.id); checks++;
    assert.deepEqual(picked.outline, {position: marker.position, radius: marker.radius}); checks++;
  };
  current = await state();
  const [front, back] = current.drawn;
  check(current.triangles === 4, 'each marker submits two triangles');
  check(Math.hypot(front.screen.x - back.screen.x, front.screen.y - back.screen.y) < 0.01 &&
    front.screen.z < back.screen.z, 'two markers overlap at different depths');
  await pick(front);
  const backDepth = Math.hypot(...current.camera.position);
  const corner = 0.85 * back.radius * canvas.height / (2 * backDepth * Math.tan(Math.PI / 8));
  await pick(back, back.screen.x + corner, back.screen.y + corner);
  const centreX = canvas.x + canvas.width / 2, centreY = canvas.y + canvas.height / 2;
  await page.mouse.move(centreX, centreY);
  await page.mouse.down(); await page.mouse.move(centreX - 83, centreY + 11, {steps: 5}); await page.mouse.up();
  await page.mouse.down({button: 'right'});
  await page.mouse.move(centreX - 63, centreY + 24, {steps: 3}); await page.mouse.up({button: 'right'});
  await page.mouse.wheel(0, -120);
  await page.waitForFunction(() => {
    const {camera, displayed_distance} = window.HCPViewport.inspect();
    const desired = Math.hypot(...camera.position.map((v, i) => v - camera.target[i]));
    return Math.abs(displayed_distance - desired) < 1e-10;
  });
  const moved = await state();
  const [nearer, farther] = [...moved.drawn].sort((a, b) => a.screen.z - b.screen.z);
  await pick(nearer);
  // The rear marker's centre can still be occluded. Pick its corner away from the nearer marker.
  const viewAxis = moved.camera.position.map((v, i) => v - moved.camera.target[i]);
  const depth = viewAxis.reduce((sum, v, i) => sum + v * (moved.camera.position[i] - farther.position[i]), 0) /
    Math.hypot(...viewAxis);
  const offset = 0.75 * farther.radius * canvas.height / (2 * depth * Math.tan(Math.PI / 8));
  await pick(farther, farther.screen.x + (farther.screen.x < nearer.screen.x ? -offset : offset),
    farther.screen.y + (farther.screen.y < nearer.screen.y ? -offset : offset));

  const empty = structuredClone(synthetic); empty.capture.generation = '22345678-1234-1234-1234-123456789abc'; empty.particles = [];
  await load(empty); await waitStudy(empty.capture.study, empty.capture.generation, empty.capture.tick);
  check((await state()).drawn.length === 0 && await page.locator('#objects button').count() === 0, 'old generation objects fully removed');
  const unsupported = structuredClone(empty); unsupported.version = 999;
  await load(unsupported); await page.waitForFunction(() => !document.getElementById('error').hidden);
  check((await state()).snapshot.version === 1, 'unsupported version rejected');

  // Live watching. The captures are the retained native examples (tick 0 and 8 of one study); "UI fixture" copies
  // mutate tick/positions/identities solely to exercise the viewer and are not native evidence. The native folder
  // picker cannot be driven by automation, so a page-side source with the same getFileHandle()/getFile() shape stands in.
  const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));
  const tick0 = JSON.parse(await readFile(`${root}/examples/letter-study-tick0.json`, 'utf8'));
  const tick8 = JSON.parse(await readFile(`${root}/examples/letter-study.json`, 'utf8'));
  const uiFixture = (tick, shift = 0, drop = null) => {
    const f = structuredClone(tick8); f.capture.tick = String(tick); f.capture.label = 'UI validation fixture';
    for (const p of f.particles) p.position[0] = Math.fround(p.position[0] + shift);
    f.particles = f.particles.filter(p => p.id !== drop); return f;
  };
  const picker = await page.evaluate(() => ({show_directory_picker: typeof window.showDirectoryPicker, secure_context: isSecureContext, protocol: location.protocol}));
  // Recorded, not asserted: whether the API exists depends on the Chromium build, and the control follows it either way.
  check((await page.locator('#watch').isEnabled()) === (picker.show_directory_picker === 'function'), 'Watch folder control follows API support');
  check((await page.locator('#mode').textContent()) === 'STATIC' && (await page.locator('#frame-note').textContent()).startsWith('STATIC CAPTURE ·'), 'opened files are labelled static');
  // failNext makes the next text() reject like a read that races the writer's rename replacement.
  const makeSrc = async target => {
    await target.evaluate(() => {
      const s = window.__src = {text: null, mod: 1e12, reads: 0, calls: [], failNext: 0, throwNext: 0};
      s.getFileHandle = async name => {
        s.calls.push(performance.now());
        if (s.throwNext > 0) { --s.throwNext; throw new DOMException('permission lapsed', 'NotAllowedError'); }
        if (name !== 'latest.json' || s.text === null) throw new DOMException('absent', 'NotFoundError');
        const text = s.text, lastModified = s.mod;
        return {getFile: async () => ({lastModified, size: new Blob([text]).size, text: async () => {
          if (s.failNext > 0) { --s.failNext; throw new DOMException('replaced while reading', 'NotReadableError'); }
          ++s.reads; return text; }})};
      };
    });
    return {set: value => target.evaluate(text => { window.__src.text = text; window.__src.mod += 1000; }, typeof value === 'string' ? value : JSON.stringify(value)),
      remove: () => target.evaluate(() => { window.__src.text = null; }),
      throwNext: n => target.evaluate(count => { window.__src.throwNext = count; }, n),
      failNext: (n = 1) => target.evaluate(count => { window.__src.failNext = count; }, n),
      stats: () => target.evaluate(() => ({reads: window.__src.reads, calls: window.__src.calls.length})),
      times: () => target.evaluate(() => [...window.__src.calls]),
      watch: name => target.evaluate(n => window.HCPViewport.watchWith(window.__src, n), name)};
  };
  const src = await makeSrc(page);
  const waitTick = tick => page.waitForFunction(t => window.HCPViewport.inspect().snapshot?.capture.tick === t, String(tick));
  const waitMode = mode => page.waitForFunction(m => document.getElementById('mode').textContent === m, mode);
  const watchInfo = async () => (await state()).watch;
  const same = async (a, label) => check(JSON.stringify((await state()).camera) === JSON.stringify(a), label);
  const setPoll = async value => { await page.locator('#interval').fill(String(value)); await page.locator('#interval').dispatchEvent('change'); };
  await setPoll(200);
  check(await page.locator('#interval').inputValue() === '200', 'poll interval is configurable');
  const orbit = async (pg = page) => {
    const box = await pg.locator('canvas').boundingBox();
    await pg.mouse.move(box.x + box.width * 0.65, box.y + box.height * 0.4);
    await pg.mouse.down(); await pg.mouse.move(box.x + box.width * 0.65 + 90, box.y + box.height * 0.4 + 30, {steps: 5}); await pg.mouse.up();
  };

  // Baseline is the displayed capture. (a) Nothing displayed: the first watched capture frames like a new file.
  const fresh = await context.newPage(); fresh.on('pageerror', e => errors.push(e.message));
  await openViewport(fresh);
  const freshSrc = await makeSrc(fresh); await freshSrc.set(tick0); await freshSrc.watch('fixture-dir');
  await fresh.waitForFunction(() => window.HCPViewport.inspect().snapshot?.capture.tick === '0');
  const freshState = await fresh.evaluate(() => window.HCPViewport.inspect());
  check(freshState.drawn.length === tick0.particles.length && freshState.drawn.every(v => v.position.every((x, i) => x === tick0.particles.find(p => p.id === v.id).position[i])), 'first watched load shows the capture');
  check(JSON.stringify(freshState.camera.target) === JSON.stringify(boundsFor(tick0.particles).centre) && (await fresh.locator('#mode').textContent()) === 'LIVE', 'watching with nothing displayed frames like a new file');
  await fresh.close();

  // (b) The same study is already displayed: starting a watch keeps camera, filters and selection.
  await load(tick0, 'letter-study-tick0.json'); await waitTick('0');
  await page.locator('#level').selectOption('1'); await page.locator('#exposure').selectOption('aggregate');
  await page.locator('#objects button').first().click(); await orbit();
  const chosen = (await state()).selected, orbited = (await state()).camera, level1 = tick8.particles.filter(p => p.level === 1);
  await src.set(tick0); await src.watch('fixture-dir'); await waitMode('LIVE');
  current = await state();
  await same(orbited, 'starting a watch on the displayed study keeps the camera');
  check(!!chosen && current.selected === chosen && await page.locator('#level').inputValue() === '1' && await page.locator('#exposure').inputValue() === 'aggregate', 'starting a watch on the displayed study keeps filters and selection');
  check((await page.locator('#frame-note').textContent()).startsWith('LIVE CAPTURE · tick 0') && (await page.locator('#live-status').textContent()).includes('fixture-dir') && (await watchInfo()).applied === 1, 'footer and status identify live capture');

  // Same study updates: the person's filters, selection and camera survive.
  await src.set(tick8); await waitTick('8');
  current = await state();
  await same(orbited, 'same-study update preserves camera position and target');
  check(await page.locator('#level').inputValue() === '1' && await page.locator('#exposure').inputValue() === 'aggregate', 'same-study update preserves filters');
  check(current.selected === chosen && (await page.locator('#details').textContent()).includes(tick8.particles.find(p => p.id === chosen).position.join(', ')), 'selection preserved by occurrence ID and inspected at new values');
  check(current.drawn.length === level1.length && level1.every(p => current.drawn.find(v => v.id === p.id).position.every((x, i) => x === p.position[i])), 'positions updated for the filtered view');
  check((await page.locator('#capture-meta').textContent()).includes('8 · post_tick') && (await watchInfo()).applied === 2, 'tick and metadata updated');
  check(JSON.stringify(current.ranges) === JSON.stringify([...rangesFor(tick8)]) && current.drawn.every(v => v.colour === massColour(tick8.particles.find(p => p.id === v.id).mass, rangesFor(tick8).get(1))), 'colour ranges are recomputed per capture');
  check((await page.locator('#mode').textContent()) === 'LIVE' && (await page.locator('#frame-note').textContent()).startsWith('LIVE CAPTURE · tick 8') && (await page.locator('#live-status').textContent()).includes('Since last change'), 'live status shows tick and elapsed time');

  // Polling: an unchanged file is read once, at about the configured interval.
  const quiet = await src.stats(); await sleep(900);
  const after = await src.stats(), gaps = (await src.times()).slice(-(after.calls - quiet.calls + 1)).map((t, i, all) => t - all[i - 1]).slice(1).sort((a, b) => a - b);
  check(after.reads === quiet.reads && after.calls - quiet.calls >= 2, 'unchanged file is polled but not re-read or re-parsed');
  check(gaps[Math.floor(gaps.length / 2)] >= 190 && gaps[Math.floor(gaps.length / 2)] <= 500, 'poll interval honoured approximately');
  await setPoll(30);
  check(await page.locator('#interval').inputValue() === '100' && (await watchInfo()).interval === 100, 'poll interval has an enforced minimum');
  await setPoll(200);
  if (!inMemory) check(await page.evaluate(() => localStorage.getItem('hcp-viewport-poll-ms')) === '200', 'poll interval remembered locally');

  // Bad updates keep the prior capture, show the error, and recovery is automatic.
  const beforeBad = await src.stats();
  await src.set('{broken'); await waitMode('ERROR'); await sleep(700);
  check((await src.stats()).reads === beforeBad.reads + 1, 'invalid file is read once, not re-parsed every poll');
  current = await state();
  check(current.snapshot.capture.tick === '8' && current.selected === chosen && (await page.locator('#error').textContent()).includes('Capture at tick 8 remains displayed') && (await page.locator('#error').textContent()).includes('Still watching'), 'invalid update retains and identifies prior capture, selection and error');
  await same(orbited, 'invalid update leaves camera alone');
  const bad = structuredClone(tick8); bad.version = 999;
  await src.set(bad); await sleep(500);
  check((await state()).snapshot.capture.tick === '8' && (await watchInfo()).error.includes('Unsupported') && (await watchInfo()).mode === 'ERROR', 'unsupported update is refused while polling continues');
  await src.set(uiFixture(9, 0.05)); await waitTick('9'); await waitMode('LIVE');
  check(await page.locator('#error').isHidden() && (await state()).selected === chosen, 'valid capture recovers automatically');
  await same(orbited, 'recovery keeps camera');

  // A selected occurrence absent from the new capture is cleared; filters stay.
  await src.set(uiFixture(10, 0.1, chosen)); await waitTick('10');
  current = await state();
  check(current.selected === null && await page.locator('#inspection').isHidden() && !current.matched.includes(chosen) && await page.locator('#level').inputValue() === '1', 'selection cleared only because its ID is gone');
  await same(orbited, 'removal keeps camera');

  // Missing latest.json (run not started or cleaned up) is a waiting state, not an error.
  await src.remove(); await waitMode('WAITING');
  check(await page.locator('#error').isHidden() && (await state()).snapshot.capture.tick === '10' && (await page.locator('#live-status').textContent()).includes('not found'), 'missing latest.json waits and keeps polling');
  await src.set(uiFixture(11)); await waitTick('11'); await waitMode('LIVE');

  // Pause stops applying updates and polling; resume catches up.
  await page.locator('#pause').click(); await waitMode('PAUSED'); await sleep(400);
  const paused = await src.stats(); await src.set(uiFixture(12)); await sleep(800);
  check((await src.stats()).calls === paused.calls && (await state()).snapshot.capture.tick === '11' && (await page.locator('#pause').textContent()) === 'Resume', 'pause stops polling and applying');
  await page.locator('#pause').click(); await waitTick('12'); await waitMode('LIVE');

  // A read that races a replacement (NotReadableError) is transient: no error is shown and the next check retries.
  await page.evaluate(() => {
    window.__sawError = false; window.__firstError = null;
    new MutationObserver(() => {
      if (document.getElementById('mode').textContent !== 'ERROR' && document.getElementById('error').hidden) return;
      window.__sawError = true; window.__firstError ??= {remaining: window.__src.failNext, text: document.getElementById('error').textContent};
    }).observe(document.body, {subtree: true, childList: true, characterData: true, attributes: true});
  });
  const racing = await src.stats(); await src.failNext(); await src.set(uiFixture(13)); await waitTick('13'); await sleep(300);
  check(!(await page.evaluate(() => window.__sawError)) && (await page.evaluate(() => window.__src.failNext)) === 0 && (await src.stats()).reads === racing.reads + 1 && (await watchInfo()).error === null, 'transient NotReadableError shows no error and is retried at the next check');

  // The fourth consecutive failure is reported, keeps the prior capture and polling, and a success clears it.
  await page.evaluate(() => { window.__sawError = false; window.__firstError = null; });
  await src.failNext(4); await src.set(uiFixture(14)); await waitTick('14'); await waitMode('LIVE');
  const firstError = await page.evaluate(() => window.__firstError);
  check(firstError?.remaining === 0 && firstError.text.includes('Capture at tick 13 remains displayed') && firstError.text.includes('Still watching'), 'fourth consecutive NotReadableError shows the read error with the prior capture retained');
  check(await page.locator('#error').isHidden() && (await watchInfo()).error === null, 'a following successful read clears the error');

  // A level filter whose level is absent from the new capture resets to all levels.
  const noLevel1 = uiFixture(15); noLevel1.particles = noLevel1.particles.filter(p => p.level !== 1);
  await src.set(noLevel1); await waitTick('15');
  check(await page.locator('#level').inputValue() === '' && await page.locator('#exposure').inputValue() === 'aggregate', 'absent level filter resets to all captured levels; other filters stay');
  await src.set(uiFixture(16)); await waitTick('16'); await page.locator('#level').selectOption('1');

  // A read-stage failure that then reads back the same unchanged file clears itself (an invalid file's error would not).
  await page.evaluate(() => { window.__sawError = false; window.__firstError = null; });
  await src.throwNext(2); await page.waitForFunction(() => window.__sawError); await waitMode('LIVE');
  check((await page.evaluate(() => window.__firstError.text)).includes('permission lapsed') && await page.locator('#error').isHidden() && (await state()).snapshot.capture.tick === '16', 'read error clears when the unchanged file reads again');

  // A different study replaces everything, like opening a new file.
  const other = structuredClone(tick8), ids = ['0123abcd-0123-4123-8123-0123456789ab', '1123abcd-0123-4123-8123-0123456789ab'];
  other.capture = {...other.capture, session: ids[0], study: ids[1], generation: ids[1], tick: '3', label: 'UI validation fixture, other study'};
  for (const p of other.particles) { p.id = ids[1] + p.id.slice(36); p.aggregate = ids[1] + p.aggregate.slice(36); }
  await page.locator('#objects button').first().click();
  check(!!(await state()).selected, 'selection exists before study change');
  await src.set(other); await waitTick('3');
  current = await state();
  check(current.snapshot.capture.study === ids[1] && current.selected === null && await page.locator('#level').inputValue() === '' && await page.locator('#exposure').inputValue() === '', 'different study replaces generation and clears selection and filters');
  check(JSON.stringify(current.camera.target) === JSON.stringify(boundsFor(other.particles).centre), 'different study is framed like a new file');

  // Stop watching keeps the capture as a static display.
  await page.locator('#stop').click();
  current = await state(); const stopped = await src.stats(); await sleep(500);
  check(current.snapshot.capture.tick === '3' && !current.watch.active && (await page.locator('#mode').textContent()) === 'STATIC' && (await page.locator('#frame-note').textContent()).startsWith('STATIC CAPTURE ·') && (await src.stats()).calls === stopped.calls && await page.locator('#stop').isDisabled(), 'stop watching leaves a static capture and ends polling');

  // Opening a file while watching ends the watch; Open snapshot itself is unchanged.
  await src.set(tick0); await src.watch('fixture-dir'); await waitTick('0');
  await load(tick8, 'letter-study.json'); await waitTick('8'); await waitMode('STATIC');
  await src.set(uiFixture(13)); await sleep(600);
  check((await state()).snapshot.capture.tick === '8' && !(await watchInfo()).active, 'opening a file stops watching');

  // Restarting after Open snapshot on the same study keeps the frame; (c) a different study replaces it.
  await orbit(); const reopened = (await state()).camera;
  await src.watch('fixture-dir'); await waitTick('13'); await waitMode('LIVE');
  await same(reopened, 'restarting a watch on the displayed study keeps the camera');
  await page.locator('#level').selectOption('1'); await src.set(other); await src.watch('fixture-dir'); await waitTick('3');
  current = await state();
  check(current.snapshot.capture.study === ids[1] && await page.locator('#level').inputValue() === '' && JSON.stringify(current.camera.target) === JSON.stringify(boundsFor(other.particles).centre), 'watching a different study than the displayed one replaces and frames it');
  await page.locator('#stop').click();

  // A real FileSystemDirectoryHandle (origin-private) exercises the genuine getFileHandle/getFile path, including replacement by a new file.
  const opfs = await page.evaluate(async text => {
    try {
      const dir = await (await navigator.storage.getDirectory()).getDirectoryHandle('hcp-watch-test', {create: true});
      window.__opfsWrite = async t => { const w = await (await dir.getFileHandle('latest.json', {create: true})).createWritable(); await w.write(t); await w.close(); };
      await window.__opfsWrite(text); window.HCPViewport.watchWith(dir, 'opfs-dir'); return 'ok';
    } catch (e) { return `unavailable: ${e.name}`; }
  }, JSON.stringify(tick0));
  if (opfs === 'ok') {
    await waitTick('0'); await page.evaluate(text => window.__opfsWrite(text), JSON.stringify(uiFixture(14))); await waitTick('14');
    check((await state()).snapshot.capture.label === 'UI validation fixture' && (await page.locator('#mode').textContent()) === 'LIVE', 'real directory handle watched and replaced file applied');
    await page.locator('#stop').click();
    await page.evaluate(async () => (await navigator.storage.getDirectory()).removeEntry('hcp-watch-test', {recursive: true}));
  }

  // Reference changes: a same-study capture with a new generation and frame.reference moves the local frame, not the
  // objects. UI fixtures with coarse (multiple-of-16) positions, so local = old - delta is exact in f32.
  const rebased = (base, tick, delta, generation) => {
    const f = structuredClone(base);
    f.capture = {...f.capture, tick: String(tick), generation, phase: 'post_tick'};
    f.frame.reference = base.frame.reference.map((v, i) => v + delta[i]);
    f.frame.camera_target = base.frame.camera_target.map((v, i) => v - delta[i]);
    f.frame.focal_fields.forEach((g, k) => { g.position = base.frame.focal_fields[k].position.map((v, i) => v - delta[i]); });
    f.particles.forEach((p, k) => { p.position = base.particles[k].position.map((v, i) => Math.fround(v - delta[i])); });
    return f;
  };
  const frameA = structuredClone(tick8);
  frameA.capture = {...frameA.capture, tick: '20', label: 'UI validation fixture, reference changes'};
  frameA.frame = {...frameA.frame, reference: [100, -50, 7], camera_target: [16, 0, 0], target_kind: 'captured_focal_centroid',
    focal_fields: [{kind: 'parent_value', value: 'ui-fixture', position: [16, 0, 0], mass: 1}]};
  frameA.particles.forEach((p, k) => { p.position = [16 * (k % 4), 16 * (Math.floor(k / 4) % 4), 16 * (k % 3)]; });
  const uuid = n => `${n}0000000-0000-4000-8000-000000000000`;
  const big = [2 ** 27, -(2 ** 26), 0];
  await load(frameA, 'frame-a.json'); await waitTick('20');
  await page.locator('#level').selectOption('1'); await page.locator('#objects button').first().click(); await orbit();
  const beforeRebase = await state();
  // Largest camera-relative offset and screen-position difference between two states of the same objects.
  const drifts = (a, b) => a.drawn.reduce((m, v, k) => ({
    drift: Math.max(m.drift, ...v.position.map((x, i) => Math.abs((x - a.camera.position[i]) - (b.drawn[k].position[i] - b.camera.position[i])))),
    pixels: Math.max(m.pixels, Math.abs(v.screen.x - b.drawn[k].screen.x), Math.abs(v.screen.y - b.drawn[k].screen.y))}), {drift: 0, pixels: 0});
  await src.set(frameA); await src.watch('fixture-dir'); await waitMode('LIVE');
  await src.set(rebased(frameA, 21, big, uuid(1))); await waitTick('21');
  let reb = await state();
  const {drift, pixels} = drifts(reb, beforeRebase);
  check(reb.snapshot.capture.generation === uuid(1) && reb.snapshot.frame.reference[0] === 100 + 2 ** 27 && reb.display.shift[0] === 2 ** 27 && reb.display.shift[1] === -(2 ** 26), 'large reference shift arrives as a same-study generation change');
  check(reb.drawn.length === beforeRebase.drawn.length && drift === 0 && pixels < 1e-6, 'large reference shift without motion leaves camera-relative positions and screen positions unchanged');
  await same(beforeRebase.camera, 'large reference shift does not re-frame the camera');
  check(reb.selected === beforeRebase.selected && (await page.locator('#details').textContent()).includes(String(reb.snapshot.particles.find(p => p.id === reb.selected).position[0])) && await page.locator('#level').inputValue() === '1', 'selection and filters survive a reference change, inspected at the new local values');
  const meta = await page.locator('#capture-meta').textContent();
  check(meta.includes('Display offset') && meta.indexOf('Display offset') < meta.indexOf('Coordinates') && meta.includes('objects shifted; camera unchanged') && (await page.locator('#frame-note').textContent()).includes(' · display offset'), 'non-zero display offset is listed before Coordinates and flagged in the footer');
  await page.locator('#focus').click();
  check(JSON.stringify((await state()).camera.target) === JSON.stringify(frameA.frame.camera_target), 'Study focus uses the new capture camera target in the display frame');
  await orbit(); const beforeSmall = await state();
  await src.set(rebased(frameA, 22, [8, 0, 0], uuid(2))); await waitTick('22'); reb = await state();
  const second = drifts(reb, beforeSmall);
  check(JSON.stringify(reb.display.shift) === JSON.stringify([8, 0, 0]) && reb.snapshot.frame.reference[0] === 108 && second.drift === 0 && second.pixels < 1e-6, 'small reference shift (100 to 108, local -8) displays no motion');
  await same(beforeSmall.camera, 'small reference shift does not re-frame the camera');
  await page.locator('#stop').click();

  // Without the File System Access API the control is disabled and says Open snapshot still works.
  const plain = await context.newPage(); plain.on('pageerror', e => errors.push(e.message));
  await plain.addInitScript(() => { Object.defineProperty(window, 'showDirectoryPicker', {value: undefined, configurable: true}); });
  await openViewport(plain);
  const remembered = await plain.locator('#interval').inputValue();
  check(await plain.locator('#watch').isDisabled() && (await plain.locator('#live-note').textContent()).includes('Open snapshot still works'), 'unsupported browsers see a disabled control and explanation');
  await plain.locator('#file').setInputFiles({name: 'tick0.json', mimeType: 'application/json', buffer: Buffer.from(JSON.stringify(tick0))});
  await plain.waitForFunction(() => window.HCPViewport.inspect().snapshot?.capture.tick === '0');
  check(await plain.locator('#mode').textContent() === 'STATIC', 'Open snapshot works without watch support');
  await plain.close();
  if (!inMemory) check(remembered === '200', 'remembered poll interval restored on a new page');

  const intentFixture = structuredClone(native);
  intentFixture.numerics = {profile: 'trial_f64', storage_bits: 64, body_fraction_bits: 52, field_fraction_bits: 52};
  const rec = n => ({context: '41', incarnation: String(n+1), address: n, record: n});
  intentFixture.execution = {backend: 'native_cpu', mode: 'installed_hierarchy', completed_tick: native.capture.tick,
    prepared_generation: '7', body_records: native.particles.map(p => rec(p.slot)),
    comparisons: [{comparison: '1', field: rec(0), level: 0, calculation_bits: 64, storage_bits: 64, fraction_bits: 52}]};
  intentFixture.intent = {status: 'ok', gravity: 1, generation: '7', tick: native.capture.tick,
    frame: native.frame.reference, work_limit: '100', work_required: '90', work_used: '90', readback_bytes: '104',
    rows: native.particles.map(p => ({slot: p.slot, status: 1, relative: [1,0,0], position: [1+2**-40,0,0]}))};
  await load(intentFixture); await waitStudy(native.capture.study, native.capture.generation, native.capture.tick);
  await page.locator('#objects button').first().click();
  check((await page.locator('#details').textContent()).includes(String(1+2**-40)), 'candidate f64 coordinates visible in inspector');
  intentFixture.intent.status = 'budget_refused'; intentFixture.intent.rows = [];
  intentFixture.intent.work_used = intentFixture.intent.readback_bytes = '0';
  await load(intentFixture); await page.locator('#objects button').first().click();
  check((await page.locator('#details').textContent()).includes('Observation budget refused'), 'refusal displayed separately from absent intent');
  intentFixture.execution = {backend: 'native_cpu', mode: 'flat', completed_tick: native.capture.tick,
    prepared_generation: null, body_records: [], comparisons: []};
  intentFixture.intent.status = 'unavailable'; intentFixture.intent.generation = null;
  intentFixture.intent.work_required = '0';
  await load(intentFixture); await page.locator('#objects button').first().click();
  check((await page.locator('#details').textContent()).includes('Observation unavailable'), 'legacy unavailability displayed separately from refusal and absence');

  const wheelPage = await context.newPage();
  wheelPage.on('pageerror', e => errors.push(e.message));
  await wheelPage.clock.install();
  await openViewport(wheelPage);
  await wheelPage.locator('#file').setInputFiles(snapshotPath);
  await wheelPage.waitForFunction(() => window.HCPViewport.inspect().snapshot);
  await wheelPage.clock.pauseAt(await wheelPage.evaluate(() => Date.now() + 1000));
  const initial = (await wheelPage.evaluate(() => window.HCPViewport.inspect())).displayed_distance;
  const sendWheel = deltaY => wheelPage.evaluate(deltaY => document.querySelector('canvas').dispatchEvent(
    new WheelEvent('wheel', {deltaY, cancelable: true, bubbles: true})), deltaY);
  await sendWheel(-120);
  await wheelPage.clock.runFor(32);
  let eased = await wheelPage.evaluate(() => window.HCPViewport.inspect());
  const destination = initial * 0.95 ** 1.2;
  check(Math.abs(eased.displayed_distance - Math.sqrt(initial * destination)) < 1e-10,
    'the first wheel frame shows the intermediate zoom ratio');
  await sendWheel(120);
  await wheelPage.clock.runFor(32);
  const reversed = await wheelPage.evaluate(() => window.HCPViewport.inspect());
  check(reversed.displayed_distance > eased.displayed_distance && reversed.displayed_distance < initial,
    'a reverse wheel event starts from the displayed distance');
  await wheelPage.clock.runFor(150);
  eased = await wheelPage.evaluate(() => window.HCPViewport.inspect());
  check(Math.abs(eased.displayed_distance - initial) < 1e-10, 'the wheel burst settles to the exact destination');
  await wheelPage.clock.resume();
  await wheelPage.close();

  const review = reviewFixture(), [a, b, organizer] = review.captures[0].observation.particles;
  review.inventory.occurrences[0].organizer = b.id;
  const inspection = () => page.evaluate(() => window.HCPViewport.review());
  await load(review, 'review.json');
  await page.waitForFunction(() => window.HCPViewport.review()?.tick === '19793');
  check((await inspection()).tracked.length === 0, 'review loads without starting histories');
  await page.locator('#tick-view').selectOption('0');
  await page.locator('#colour-mode').selectOption('participants');
  const base = new Map((await state()).drawn.map(p => [p.id, p.baseColour]));
  check(new Set(base.values()).size === 3, 'every displayable participant samples its level palette');
  check(await page.locator('.participant-swatches[data-level="3"] span').count() === 3, 'the legend shows the whole exposed cohort');
  await page.locator('#search').fill('З');
  await page.locator('#frame-all').click();
  await page.evaluate(() => new Promise(requestAnimationFrame));
  const {screen} = (await state()).drawn.find(p => p.id === a.id);
  await page.mouse.click(screen.x, screen.y);
  assert.deepEqual(new Set((await inspection()).hits), new Set([a.id, b.id])); checks++;
  check(!(await state()).drawn.some(p => p.id === organizer.id), 'the picker retains a filtered organizer as a heading');
  const hitButton = (key, id) => page.locator(`#hit-choices [data-${key}="${id}"]`);
  const objectButton = id => page.locator(`#objects button[data-id="${id}"]`);
  const enabledTrail = (kind, id) => page.locator(`#tail-status [data-trail-kind="${kind}"][data-trail="${id}"]`);
  const trailTicks = (state, kind, id) => state.tracked.find(t => t.kind === kind && t.id === id)?.ticks;
  await hitButton('hit-branch', organizer.id).click();
  check((await page.locator('#hit-count').textContent()).includes('2 of 2'), 'branch counts distinct drawn hits across both paths');
  check(await hitButton('hit', organizer.id).count() === 0 && await hitButton('hit', a.id + '/0').count() === 0,
    'an organizer heading and folded component cannot be picked as hits');
  await hitButton('hit', a.id).click();
  check((await inspection()).inspected === a.id && (await inspection()).selected.length === 0,
    'clicking a drawn hit inspects an occurrence');
  await hitButton('hit-branch', b.id).click();
  check(await hitButton('hit', a.id).getAttribute('aria-pressed') === 'true', 'the alias shows the same inspected identity');
  await hitButton('hit', b.id).click();
  check((await inspection()).inspected === b.id && (await inspection()).selected.length === 0,
    'inspecting a second occurrence leaves the stack empty');
  await hitButton('hit', a.id).click();
  await page.locator('#add-to-stack').click();
  check((await inspection()).tracked.length === 0, 'adding an occurrence leaves its trail off');
  await page.locator('#track-occurrence').click();
  await hitButton('hit', b.id).click();
  assert.deepEqual((await inspection()).selected, [a.id]); checks++;
  await page.locator('#add-to-stack').click();
  await page.locator('#track-occurrence').click();
  assert.deepEqual((await inspection()).selected, [a.id, b.id]); checks++;
  for (const id of [a.id, b.id]) {
    assert.deepEqual(trailTicks(await inspection(), 'occurrence', id), ['19785']); checks++;
  }
  await page.locator('#inspection-scope').selectOption('stack');
  check((await page.locator('#object-stack').textContent()).includes('Shared definition path'), 'set shows a common definition path');
  check((await page.locator('#contents').textContent()).includes('Folded'), 'declared folded contents are listed');
  await page.locator('#available-fields [data-field-entry="50"]').getByRole('button', {name: /Track trail/}).click();
  assert.deepEqual(trailTicks(await inspection(), 'field', '50'), ['19785']); checks++;
  check((await inspection()).fields.length === 0, 'tracking a field leaves its highlight off');
  await page.locator('#available-fields [data-field="50"]').click();
  check(await page.locator('[data-active-field="50"] [data-member]').count() === 2, 'actual field membership is listed');
  const savedFlags = (await inspection()).selected;
  const selectedColours = () => state().then(value => value.drawn.filter(p => savedFlags.includes(p.id)));
  check((await selectedColours()).every(p => p.colour !== p.baseColour), 'the field highlight overlays the participant colours');
  await page.locator('#colour-mode').selectOption('mass');
  await page.locator('#colour-mode').selectOption('participants');
  assert.deepEqual((await inspection()).selected, savedFlags); checks++;
  check((await selectedColours()).every(p => p.baseColour === base.get(p.id)), 'the colour switch preserves the filtered assignments');
  const beforeNavigation = (await state()).camera;
  await page.locator('[data-active-field="50"]').getByRole('button', {name: 'Go to centre'}).click();
  await page.locator('#back').click();
  const restored = (await state()).camera;
  check(cameraPoint(restored.position, beforeNavigation.position) && cameraPoint(restored.target, beforeNavigation.target),
    'Back restores the set camera');
  assert.deepEqual((await inspection()).selected, [a.id, b.id]); checks++;
  assert.deepEqual((await inspection()).hitPath, [organizer.id, b.id]); checks++;
  await page.locator('#available-fields [data-field="60"]').click();
  check((await page.locator('[data-active-field="50"]').textContent()).includes('Shared across 2 highlights'),
    'overlapping highlights retain shared member identities');
  await page.locator('#threshold').fill('24');
  await page.locator('#frame-auras').click();
  check((await inspection()).overlaps[0].kind === 'lens', 'true 3D aura intersection is a lens');
  const beforeAuraOrbit = (await state()).camera;
  const area = await page.locator('canvas').boundingBox();
  await page.mouse.move(area.x + area.width * 0.6, area.y + area.height * 0.45);
  await page.mouse.down();
  await page.mouse.move(area.x + area.width * 0.6 + 60, area.y + area.height * 0.45 + 30, {steps: 4});
  await page.mouse.up();
  check(!cameraPoint((await state()).camera.position, beforeAuraOrbit.position) && (await inspection()).overlaps[0].kind === 'lens',
    'aura overlap persists under orbit');
  check((await page.locator('#tail-status').textContent()).includes('Start at tick 19785'), 'each enabled trail marks its start');
  const beforeChange = (await state()).camera;
  await page.locator('[data-active-field="50"]').getByRole('button', {name: 'Go to centre'}).click();
  await page.locator('#selected-set').getByRole('button', {name: 'Remove З · #0'}).click();
  await page.locator('#search').fill('Organizer');
  await objectButton(organizer.id).click();
  check((await inspection()).inspected === organizer.id && (await inspection()).inspectionScope === 'occurrence',
    'browsing an object switches the detail view to that occurrence');
  await page.locator('#back').click();
  assert.equal((await inspection()).inspected, b.id, 'Back restores the inspected occurrence'); checks++;
  assert.equal((await inspection()).inspectionScope, 'stack', 'Back restores the inspection scope'); checks++;
  assert.deepEqual((await state()).camera, beforeChange, 'Back restores the camera exactly'); checks++;
  assert.deepEqual((await inspection()).selected, [b.id], 'Back preserves a deliberate stack removal'); checks++;
  assert.deepEqual(trailTicks(await inspection(), 'occurrence', a.id), ['19785'], 'removing from the stack preserves the trail'); checks++;
  await objectButton(organizer.id).click();
  for (const field of [50, 60])
    await page.locator(`[data-active-field="${field}"]`).getByRole('button', {name: 'Remove highlight'}).click();
  check((await inspection()).fields.length === 0 && (await state()).drawn.every(p => p.id === organizer.id),
    'the filter hides the tracked occurrences after highlights are removed');
  await page.locator('#tail-enabled').uncheck();
  await page.locator('#tick-view').selectOption('1');
  const hidden = await inspection();
  check(!hidden.trailsVisible && hidden.inspected === organizer.id, 'the master switch hides trails during third-object inspection');
  for (const [kind, id] of [['occurrence', a.id], ['occurrence', b.id], ['field', '50']]) {
    assert.deepEqual(trailTicks(hidden, kind, id), ['19785', '19787']); checks++;
  }
  await enabledTrail('occurrence', a.id).getByRole('button', {name: /Stop trail/}).click();
  check(trailTicks(await inspection(), 'occurrence', a.id) === undefined, 'stopping a trail away from its target releases its samples');
  await page.locator('#tail-enabled').check();
  await page.locator('#tick-view').selectOption('2');
  const finalTrails = await inspection();
  const trail = finalTrails.tails.find(t => t.id === b.id);
  check(trail.result.estimate.elapsed === '6' && trail.result.recorded.join() === '19785,19787',
    'the remaining occurrence trail advances and estimates from the accepted tick difference');
  assert.deepEqual(trailTicks(finalTrails, 'field', '50'), ['19785', '19787', '19793']); checks++;
  await page.locator('#search').fill('');
  check((await selectedColours()).every(p => p.baseColour === base.get(p.id)), 'accepted ticks preserve the participant colours');
  await objectButton(a.id).click();
  await page.locator('#track-occurrence').click();
  assert.deepEqual(trailTicks(await inspection(), 'occurrence', a.id), ['19793'], 're-enabling a trail starts a new history'); checks++;
  assert.deepEqual((await inspection()).selected, [b.id]); checks++;
  const newStudy = '97ce2241-3ee0-41c7-9bca-459da1d3ad21';
  await load(JSON.stringify(review).replaceAll(review.captures[0].observation.capture.study, newStudy));
  await page.waitForFunction(study => window.HCPViewport.inspect().snapshot.capture.study === study, newStudy);
  check((await inspection()).tracked.length === 0 && (await inspection()).selected.length === 0,
    'retiring the focus clears its flags and histories');

  check(errors.length === 0, 'no browser exceptions'); check(externalRequests.length === 0, 'no network requests');
  const evidence = {checks, browser: browser.version(), transport: inMemory ? 'in-memory exact page assets, offline browser context' : 'file://, offline browser context',
    direct_file_navigation: inMemory ? 'unexecuted here: managed Chromium blocks file:// navigation' : 'passed',
    renderer: current.renderer, engine_backend: native.execution?.backend ?? 'not recorded by this capture',
    particles: native.particles.length, snapshot_sha256: digest(nativeText), snapshot_bytes: Buffer.byteLength(nativeText),
    live_updates: {...picker, page: inMemory ? 'in-memory document (not a file:// page)' : 'direct file:// page', real_directory_handle: opfs === 'ok' ? 'origin-private directory handle watched and file replacement applied' : opfs,
      source: 'page-side source with the picker handle shape; the native folder picker is not automatable', captures: 'retained native tick 0 and 8; UI fixtures for other ticks, identities and invalid files'},
    metrics: nativeMetrics, network_requests: externalRequests.length, browser_errors: errors};
  await writeFile(`${resultsPath}/browser-evidence.json`, JSON.stringify(evidence, null, 2) + '\n');
  console.log(JSON.stringify(evidence, null, 2));
} finally { await browser.close(); }
