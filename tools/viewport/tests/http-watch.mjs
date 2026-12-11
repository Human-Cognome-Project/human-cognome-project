import assert from 'node:assert/strict';
import {spawn} from 'node:child_process';
import {mkdtemp, readFile, rename, rm, symlink, utimes, writeFile} from 'node:fs/promises';
import http from 'node:http';
import {tmpdir} from 'node:os';
import {join, resolve} from 'node:path';
import {createInterface} from 'node:readline';
import {chromium} from 'playwright';

const executable = resolve(process.argv[2]);
const directory = await mkdtemp(join(tmpdir(), 'hcp-viewport-http-'));
const latest = join(directory, 'latest.json');
const initial = await readFile(new URL('../examples/letter-study-tick0.json', import.meta.url));
const next = await readFile(new URL('../examples/letter-study.json', import.meta.url));
const opening = JSON.parse(initial), later = JSON.parse(next);
const size = Math.max(initial.length, next.length);
const sameTime = new Date(0);
async function publish(snapshot) {
  const staged = join(directory, '.latest.tmp');
  await writeFile(staged, Buffer.concat([snapshot, Buffer.alloc(size - snapshot.length, ' ')]));
  await utimes(staged, sameTime, sameTime);
  await rename(staged, latest);
}

const server = spawn(executable, [directory], {stdio: ['ignore', 'pipe', 'pipe']});
const stopped = new Promise(done => server.once('close', done));
let browser;
try {
  const lines = createInterface({input: server.stdout});
  const url = await new Promise((done, fail) => {
    lines.once('line', done);
    server.once('error', fail);
    server.once('exit', code => fail(new Error(`viewport_serve exited with ${code}`)));
  });
  assert.match(url, /^http:\/\/127\.0\.0\.1:\d+\/\?live$/);
  const snapshotUrl = new URL('latest.json', url);
  assert.equal((await fetch(snapshotUrl)).status, 404, 'waits for the first completed snapshot');
  const unrelated = join(directory, 'unpublished.json');
  await writeFile(unrelated, '{}');
  assert.equal((await fetch(new URL('unpublished.json', url))).status, 404, 'only fixed routes are served');
  await symlink(unrelated, latest);
  assert.equal((await fetch(snapshotUrl)).status, 404, 'a symbolic link cannot substitute another file');
  await rm(latest);
  assert.equal((await fetch(snapshotUrl, {method: 'POST', body: '{}'})).status, 405, 'snapshot route is read-only');
  const rejectedHost = await new Promise((done, fail) => {
    http.get(snapshotUrl, {headers: {Host: 'outside.invalid'}}, response => {
      response.resume();
      done(response.statusCode);
    }).on('error', fail);
  });
  assert.equal(rejectedHost, 403, 'the server serves its loopback origin');

  browser = await chromium.launch({
    executablePath: process.env.HCP_CHROMIUM, headless: true,
    args: ['--no-sandbox', '--use-angle=swiftshader', '--enable-unsafe-swiftshader']
  });
  const page = await browser.newPage({viewport: {width: 1280, height: 840}});
  const requests = [], errors = [];
  page.on('request', request => requests.push(request.url()));
  page.on('pageerror', error => errors.push(error.message));
  await page.addInitScript(() => {
    Object.defineProperty(window, 'showDirectoryPicker', {value: undefined, configurable: true});
  });
  await page.goto(url);
  await page.waitForFunction(() => window.HCPViewport?.inspect().watch.missing === true);
  await page.locator('#interval').fill('100');
  await page.locator('#interval').dispatchEvent('change');
  const waitTick = tick => page.waitForFunction(tick => window.HCPViewport?.inspect().snapshot?.capture.tick === tick, tick);
  const state = () => page.evaluate(() => window.HCPViewport.inspect());
  await publish(initial);
  await waitTick(opening.capture.tick);
  const response = await fetch(snapshotUrl, {method: 'HEAD'});
  const validator = response.headers.get('etag');
  assert.ok(validator);
  assert.equal(Number(response.headers.get('content-length')), size);
  assert.equal((await fetch(snapshotUrl, {headers: {'If-None-Match': validator}})).status, 304);
  assert.equal((await state()).watch.supported, false, 'HTTP watch works without a directory-picker API');
  assert.equal(await page.locator('#watch').innerText(), 'Watch live feed');
  await page.waitForResponse(response => response.url() === snapshotUrl.href && response.status() === 304);
  assert.equal((await state()).watch.applied, 1, 'an unchanged poll does not apply a capture');

  const common = opening.particles.find(p => later.particles.some(q => q.id === p.id));
  assert.ok(common);
  const overview = (await state()).camera;
  const selected = page.locator('#objects button').filter({hasText: common.id}).first();
  await selected.click();
  await page.locator('#frame-selection').click();
  const before = await state();
  assert.equal(before.selected, common.id);
  assert.notDeepEqual(before.camera, overview);
  await page.evaluate(() => { window.savedPage = true; });
  await publish(next);
  await waitTick(later.capture.tick);
  const after = await state();
  assert.deepEqual(after.camera, before.camera, 'the live update preserves the camera');
  assert.equal(after.selected, before.selected, 'the live update preserves the selection');
  assert.equal(after.watch.applied, 2);
  assert.equal(await page.evaluate(() => window.savedPage), true, 'no reload between captures');
  assert.notEqual((await fetch(snapshotUrl, {method: 'HEAD'})).headers.get('etag'), validator,
    'an atomic replacement is detected even at equal size and mtime');

  await page.locator('#file').setInputFiles({name: 'saved.json', mimeType: 'application/json', buffer: initial});
  await waitTick(opening.capture.tick);
  assert.equal((await state()).watch.active, false, 'opening a saved capture stops live polling');
  await page.locator('#watch').click();
  await waitTick(later.capture.tick);
  assert.equal((await state()).watch.active, true, 'the live feed can be resumed from the viewer');
  const allowed = new Set([url, snapshotUrl.href, new URL('viewport.css', url).href,
    new URL('vendor/viewer.bundle.js', url).href, new URL('/favicon.ico', url).href]);
  assert.deepEqual(requests.filter(request => !allowed.has(request)), []);
  assert.deepEqual(errors, []);
  console.log('Loopback HTTP watch passed with ticks 0 and 8, including same-size atomic replacement.');
} finally {
  await browser?.close();
  server.kill();
  await stopped;
  await rm(directory, {recursive: true, force: true});
}
