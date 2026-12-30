// Both directories must have passed the native row comparison first.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';

const [seed,plain,grouped] = process.argv.slice(2);
const read = (dir,file) => readFileSync(join(dir,file),'utf8').trim();
const study = JSON.parse(read(seed,'study.json'));
const {changes,names} = JSON.parse(read(seed,'hierarchy.json'));
assert.equal(read(plain,'profile.json'),read(grouped,'profile.json'));
const profile = JSON.parse(read(plain,'profile.json'));
assert.equal(profile.presentations,'inventory');

// Derive the exact set of newly reachable fields for each language.
// Include old ancestors reached through a new edge, e.g. an existing family.
function ancestors(edges) {
  const graph = new Map();
  for (const [from,to] of edges) {
    if (!graph.has(from)) graph.set(from,new Set());
    graph.get(from).add(to);
  }
  return id => {
    const seen=new Set(graph.get(id));
    for (const group of seen) for (const parent of graph.get(group) ?? []) seen.add(parent);
    return seen;
  };
}
const old=ancestors(study.before), current=ancestors([...study.before,...changes.member_of]);
const added = new Map();
for (const {language} of study.roots) if (!added.has(language)) {
  const known=old(language);
  added.set(language,[...current(language)].filter(g => !known.has(g)));
}

for (const file of ['after.rows',...profile.edits.map((_,i) => 'state-'+(i+1)+'.rows')]) {
  const original=read(plain,file).split('\n');
  const revised=read(grouped,file).split('\n');
  // Extend each language row with its new ancestors, preserving path,
  // ordinal, role and exact fraction. Compare as multisets.
  const additions=[], summary=new Map(), fields=new Set();
  for (const row of original) {
    const [kind,field,...rest]=row.split(' ');
    if (kind==='F') fields.add(field);
    if (kind==='F' || !field.startsWith('membership/')) continue;
    const language=field.split('/').at(-1);
    for (const group of added.get(language) ?? []) {
      const key=field.slice(0,-language.length)+group;
      if (!fields.has(key)) {
        fields.add(key);
        additions.push('F '+key);
      }
      additions.push([kind,key,...rest].join(' '));
      if (!summary.has(group)) summary.set(group,{sources:0,mass:0,reads:0,context:0});
      const diff=summary.get(group);
      if (kind==='S') {
        diff.sources++;
        diff.mass+=Number(rest[2]);
      } else {
        diff.reads++;
        diff.context+=Number(rest[2]);
      }
    }
  }
  assert.deepEqual([...original,...additions].sort(),revised.sort());
  console.log(file,'all prior rows preserved, additional sources mass reads contextual');
  for (const [id,r] of [...summary].sort(([a],[b]) => a.localeCompare(b)))
    console.log(id,names[id] ?? 'existing',r.sources,r.mass,r.reads,r.context);
}
