import {readFile, writeFile, rename} from 'node:fs/promises';
import {parseViewportCapture, provenance, reviewSchema} from './review-model.mjs';

const [output, offset, structure, ...inputs] = process.argv.slice(2);
if (!output || !offset || !structure || !inputs.length)
  throw new Error('Usage: node export-review.mjs OUTPUT TICK_OFFSET STRUCTURE_OR_DASH CAPTURE [CAPTURE ...]');
const read = async path => JSON.parse(await readFile(path, 'utf8'));
const metadata = structure === '-' ? null : await read(structure);
if (metadata && (metadata.command !== 'inspect' || !metadata.inspection?.occurrences))
  throw new Error('Use a native inspect event as the declared occurrence inventory.');
const inventory = metadata && {provenance: provenance(metadata.observation), occurrences: metadata.inspection.occurrences};
const captures = [];
for (const path of inputs) {
  const {status, observation, completed_tick, generation, live_fields, participation, source_occurrences, inspection} = await read(path);
  if (!observation || status !== 'ok') throw new Error('Use accepted native event JSON files for review poses.');
  if (inventory) {
    const declared = new Map(inventory.occurrences.map(row => [row.id, row.revision]));
    if (source_occurrences?.some(row => declared.get(row.id) !== row.revision))
      throw new Error('Pose occurrence revision differs from the inspect inventory.');
  }
  // Copy only observation data. Connector offsets come from their own captured pose.
  captures.push({observation, completed_tick, generation, live_fields, participation,
    source_occurrences: inventory ? undefined : source_occurrences,
    inspection: inspection && {connectors: inspection.connectors}});
}
const text = JSON.stringify({schema: reviewSchema, version: 1, tick_offset: offset, inventory, captures});
parseViewportCapture(text); // Fail closed before replacing the exported view.
await writeFile(output+'.part', text+'\n', {mode: 0o600});
await rename(output+'.part', output);
