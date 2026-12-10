import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {mkdtempSync, readFileSync, rmSync, writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';

const [checkpoint, producerPath, receiverPath, saveIndex = '0'] = process.argv.slice(2);
const reader = fileURLToPath(new URL('./check-composed-v5-replay.mjs', import.meta.url));
const readEvents = file => readFileSync(file, 'utf8').trim().split('\n').map(line => JSON.parse(line));
const writeEvents = (file, events) => writeFileSync(file, events.map(event => JSON.stringify(event)).join('\n') + '\n');

function expectRejected(producer, receiver, diagnostic) {
  const result = spawnSync(process.execPath, [reader, checkpoint, producer, receiver, saveIndex], {encoding: 'utf8'});
  if (result.error) throw result.error;
  assert.equal(result.status, 1, result.stderr || result.stdout);
  assert.match(result.stderr, diagnostic);
}

const temporary = mkdtempSync(join(tmpdir(), 'hcp-v5-reader-'));
const mutatedProducer = join(temporary, 'producer.jsonl');
const mutatedReceiver = join(temporary, 'receiver.jsonl');
try {
  const duplicate = readEvents(receiverPath);
  for (const event of [duplicate.find(row => row.command === 'create'), duplicate.find(row => row.command === 'tick')]) {
    const [first, second] = event.live_occurrences;
    const formerRecord = second.record;
    const {context, incarnation, address, record} = first;
    Object.assign(second, {context, incarnation, address, record});
    event.observation.particles.find(row => row.id === second.id).slot = record;
    event.observation.execution.body_records = event.observation.execution.body_records
      .filter(row => row.record !== formerRecord);
  }
  writeEvents(mutatedReceiver, duplicate);
  expectRejected(producerPath, mutatedReceiver, /duplicate live occurrence record/);

  const produced = readEvents(producerPath);
  const loaded = readEvents(receiverPath);
  const save = produced.filter(event => event.command === 'save')[Number(saveIndex)];
  const id = save.live_occurrences[0].id;
  const captured = [save, loaded.find(row => row.command === 'create'), loaded.find(row => row.command === 'tick')];
  for (const event of captured)
    delete event.observation.particles.find(row => row.id === id).exact_mass;
  writeEvents(mutatedProducer, produced);
  writeEvents(mutatedReceiver, loaded);
  expectRejected(mutatedProducer, mutatedReceiver, /invalid snapshot exact mass/);

  const incomplete = readEvents(receiverPath);
  const opened = incomplete.find(row => row.command === 'create');
  delete opened.source_occurrences.find(row => row.id === id).represented_mass;
  writeEvents(mutatedReceiver, incomplete);
  expectRejected(producerPath, mutatedReceiver, /invalid source residual mass/);
  console.log('Rejected duplicate native claims, missing receiving masses and missing residual masses in V5 replay controls.');
} finally {
  rmSync(temporary, {recursive: true, force: true});
}
