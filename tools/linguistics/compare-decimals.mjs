// Run after check-endpoints.sh has matched both native runs to each declaration.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';

const [hierarchy, control, dir] = process.argv.slice(2);
const read = (...parts) => readFileSync(join(...parts),'utf8').trim();
const json = (...parts) => JSON.parse(read(...parts));
const initial = json(hierarchy,'study.json');
const {changes} = json(hierarchy,'hierarchy.json');
const {roots,additions} = json(dir,'shared','study.json');
const profile = json(dir,'shared-run','profile.json');
const digits = roots.slice(initial.roots.length);
assert.deepEqual(roots.slice(0,initial.roots.length),initial.roots);
assert.deepEqual([roots.length,digits.length],[2907,200]);
assert.equal(profile.presentations,'inventory');
assert.deepEqual([profile.uses,profile.endpoints],[[],[]]);
for (const stage of ['uses','systems']) {
  assert.deepEqual(json(dir,stage,'study.json').roots,roots);
  assert.deepEqual(json(dir,stage+'-run','profile.json'),profile);
}
const selected = profile.edits.map(({entry,ordinals}) => {
  assert.deepEqual(ordinals,[0]);
  return roots[entry];
});
assert.deepEqual(selected.map(r => r.key),['linguistics:en:0037','linguistics:fr:0037','linguistics:fa:06F7']);
assert.deepEqual(selected[0].inputs,selected[1].inputs);
assert.notDeepEqual(selected[0].inputs,selected[2].inputs);
assert.equal(new Set(selected.flatMap(r => r.roles)).size,3);
assert.equal(roots.find(r => r.key==='linguistics:fr:0041').language,selected[1].language);

const parent = new Map();
for (const [from,to] of [...initial.before,...changes.member_of]) {
  if (!parent.has(from)) parent.set(from,new Set());
  parent.get(from).add(to);
}
function ancestors(language) {
  const seen = new Set([language]);
  for (const id of seen) for (const to of parent.get(id) ?? []) seen.add(to);
  return seen;
}
const groups = additions.filter(([kind]) => kind==='systems' || kind==='shared');
const ns = '00000000-0000-0000-0000-000000000000/';
const membership = 'membership/'+ns;
const rows = (stage,file) => read(dir,stage+'-run',file).split('\n');
const original = read(control,'after.rows').split('\n');

// Predict the complete folded change from #654, then the language and
// ancestry shares of every new use at every exposure. Context never votes.
const folded = [...original];
const fields = new Set(original.filter(r => r.startsWith('F ')));
const open = new Set();
function shares(field,i,mass) {
  const path = open.has(i) ? i+'/0' : String(i);
  const result = [`S ${field} ${path} 0 ${mass}`,`R ${field} ${path} 0 0 ${mass} ${mass}`];
  if (open.has(i)) result.push(`R ${field} ${i} 0 1 ${mass} ${mass}`);
  return result;
}

function uses() {
  const expected = [];
  for (const [offset,r] of digits.entries()) {
    const i = offset+initial.roots.length;
    assert.equal(r.mass,2*Buffer.byteLength(r.digit.form));
    for (const id of [...r.roles,...ancestors(r.language)])
      expected.push(...shares(membership+id,i,r.mass));
  }
  return expected;
}
for (const [offset,r] of digits.entries()) {
  const field = 'definition/'+ns+r.glyph;
  folded.push('F '+field,...shares(field,offset+initial.roots.length,r.mass));
}
for (const row of uses()) {
  const field = 'F '+row.split(' ')[1];
  if (!fields.has(field)) folded.push(field);
  fields.add(field);
  folded.push(row);
}
assert.deepEqual(rows('uses','after.rows').sort(),folded.sort());
console.log('All #654 folded rows preserved. Added definitions, roles, languages and ancestors checked.');

// Reconstruct every added field from the same paths. Exact multiset equality
// excludes unrelated sources (including French A) and extra contextual reads.
function compare(file) {
  let prior = rows('uses',file);
  const languageRows = prior.filter(row => {
    const [kind,field,path] = row.split(' ');
    return kind!=='F' && field.startsWith(membership+'02.') && roots[Number(path.split('/')[0])].digit;
  });
  assert.deepEqual(languageRows.sort(),uses().sort());
  const totals = [];
  for (const stage of ['systems','shared']) {
    const expected = [...prior];
    for (const [kind,name,id] of groups) {
      if (kind!==stage) continue;
      const field = membership+id;
      expected.push('F '+field);
      let votes=0, mass=0, context=0;
      for (const [offset,r] of digits.entries()) {
        if (stage==='systems' && r.digit.system!==name) continue;
        const i = offset+initial.roots.length;
        expected.push(...shares(field,i,r.mass));
        votes++;
        mass+=r.mass;
        if (open.has(i)) context++;
      }
      totals.push([name,votes,mass,context]);
    }
    prior = rows(stage,file);
    assert.deepEqual(prior.sort(),expected.sort());
  }
  assert.deepEqual(totals.map(([name,n,m]) => [name,n,m]),
    [['latn',190,380],['arabext',10,40],['decimal-digit',200,420]]);
  console.log(file,'prior rows preserved, sources/mass/context',totals.map(t => t.join('/')).join(' '));
}
compare('after.rows');
let state=0;
for (const {entry} of profile.edits) {
  open.add(entry);
  compare('state-'+(++state)+'.rows');
}
for (const entry of [...open].sort((a,b) => a-b)) {
  open.delete(entry);
  compare('state-'+(++state)+'.rows');
}
