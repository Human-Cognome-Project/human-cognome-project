"""Bulk comparison on fresh clones of the October pair. No retained writer."""
import argparse
from collections import Counter, defaultdict
from contextlib import ExitStack
import json
from pathlib import Path
import subprocess
import uuid

from manifest import validate_manifest, write_json
from populate import (BootstrapSQL, COLUMNS, ROOT, TABLES, batch_rows, digest,
                      insert_rows, literal, lock_tables, schema, snapshot, verify_core)
from unicode_values import character_address, pair

SEED = ROOT / 'data/linguistics'
COUNTS = ROOT / 'data/postgres/snapshots/2026-10-13-letter-seed-validation/COUNTS.json'
# Supplied by #138. No inference about the other languages listing this sign.
EXAMPLES = {'linguistics:en:002D': ['hyphen', 'minus', 'spacing']}


def check(ok, message):
    if not ok:
        raise ValueError(message)


def load(path):
    return json.loads(Path(path).read_text(encoding='utf8'))


def inventory(manifest, ledger):
    validate_manifest(manifest)
    counts = load(COUNTS)
    check(digest(manifest) == counts['seed_manifest_sha256'] and
          digest(ledger) == counts['ledger_sha256'], 'Unexpected retained input')
    catalog = load(SEED / 'previews/bootstrap-20/inventories.json')
    values = {v['key']: v for v in manifest['values']}
    check(values.keys() == {v['key'] for v in catalog['values']} and
          len(values) == len(catalog['values']) and
          catalog['core_child_updates'] == manifest['core_child_updates'], 'Inventory coverage')
    for row in catalog['values']:
        check(all(values[row['key']][k] == v for k, v in row.items()), row['key'])
    for group in catalog['inventories']:
        for kind in ('alphabet', 'punctuation'):
            key = kind + ':' + group['locale']
            check(group[kind] == manifest['members'][key], key)
    return values


def tables():
    return {t: set() for t in (*TABLES, 'cross')}


def baseline(manifest, ledger, core):
    rows, children = batch_rows(manifest, ledger, core)
    return {t: {tuple('.'.join(a) if isinstance(a, list) else a for a in row)
                for row in data} for t, data in dict(rows, cross=children).items()}


def join(rows, member, group):
    rows['member_of'].add((member, group))
    rows['members'].add((group, member))


def construct(rows, whole, parts):
    for i, part in enumerate(parts):
        rows['token_parent'].add((whole, i, part, None))
        rows['cross' if part.startswith('00.') else 'token_child'].add((part, whole))


def validate(rows, core):
    masses = {a: t['mass'] for a, t in core.items()}
    masses.update({a: m for a, _, _, m in rows['token']})
    check(len(masses) == len(core) + len(rows['token']), 'Identity collision')
    pairs = set()
    ordered = defaultdict(list)
    for a, i, b, stored in rows['token_parent']:
        check(stored is None and masses[b] is not None, 'Invalid input mass')
        pairs.add((b, a))
        ordered[a].append((i, masses[b]))
    for a, edges in ordered.items():
        check(sorted(i for i, _ in edges) == list(range(len(edges))) and
              sum(m for _, m in edges) == masses[a], 'Ordinal or mass mismatch ' + a)
    check(rows['cross'] == {p for p in pairs if p[0] in core} and
          rows['token_child'] == {p for p in pairs if p[0] not in core}, 'Child reciprocal')
    check(rows['members'] == {(b, a) for a, b in rows['member_of']}, 'Membership reciprocal')


def candidate(before, values, manifest, entries):
    rows = {t: data.copy() for t, data in before.items()}
    # The October baseline has only direct glyph -> Core parents.
    glyphs = {entries[k] for k in values}
    check(all(b.startswith('00.') and a in glyphs
              for a, _, b, _ in before['token_parent']), 'Unexpected seed relationship')
    rows['token_parent'].clear()
    rows['cross'].clear()
    index = {}
    classes = {}
    examples = []
    roots = []
    provenance = {v['key']: v['scalar_metadata'] for v in values.values()}

    def token(key, mass=None):
        check(key not in index, 'Duplicate position')
        page, slot = divmod(len(index), 62**2)
        address = '02.ZZ.ZZ.' + pair(page) + '.' + pair(slot)
        index[key] = address
        rows['token'].add((address, address, None, mass))
        return address

    for key, v in sorted(values.items()):
        glyph = entries[key]
        mass = v['structural_mass_derived']
        language = 'language:' + v['locale']
        inputs = [p['address'] for p in v['parents']]
        groups = [g for g in manifest['member_of'][key] if g != language]
        positions = [(g, g) for g in groups]
        if key in EXAMPLES:
            check(groups == ['punctuation:' + v['locale']], 'Example evidence changed')
            positions = [(g, groups[0]) for g in EXAMPLES[key]]
        roles = []
        metadata = dict(key=key)
        for position, context in positions:
            f = token(('function', key, position), mass)
            roles.append(f)
            construct(rows, f, inputs)
            join(rows, glyph, f)
            join(rows, f, entries[context])
            # A UCD scalar class is independent of the inventory's use.
            # Never extrapolate a class to a sequence from its first scalar.
            if len(inputs) == 1:
                category = provenance[key][0]['category'][0]
                if category not in classes:
                    classes[category] = token(('category', category))
                join(rows, f, classes[category])
                metadata['class'] = classes[category]
        check(roles, 'Missing function')
        if len(roles) == 1:
            construct(rows, glyph, roles)
        else:
            # No additive literal for mutually exclusive alternatives.
            # A unary construction identifies the chosen role at a position.
            uses = []
            for f in roles:
                use = token(('use', f), mass)
                construct(rows, use, [f])
                join(rows, use, f)
                uses.append(use)

            def combined(label, sequence):
                whole = token((label, key), mass * len(sequence))
                construct(rows, whole, sequence)
                return whole

            examples.append(dict(glyph=glyph, language=entries[language], roles=roles,
                                 uses=uses, mass=mass,
                                 all=combined('all', uses),
                                 changed=combined('changed', [uses[1], *uses[1:]])))
        roots.append(dict(**metadata, glyph=glyph, roles=roles, inputs=inputs,
                          language=entries[language], mass=mass))
    report = dict(roots=roots, examples=examples, classes=classes,
                  provenance=provenance, additions=[[*k, v] for k, v in index.items()])
    return rows, report


def ancestry(before, entries, groups, proposed):
    ids = proposed['entries']
    check(entries.items() <= ids.items(), 'Moved retained address')
    rows = {t: data.copy() for t, data in before.items()}
    for key in ids.keys() - entries.keys():
        rows['token'].add((ids[key], ids[key], groups['groups'][key]['label'], None))
    for member, group in groups['memberships']:
        join(rows, ids[member], ids[group])
    return rows

def read(core, ling):
    result = tables()
    for table in TABLES:
        for row in ling.query('SELECT * FROM public.' + table):
            result[table].add(tuple('.'.join(row[k]) if ty == 'text[]' else row[k]
                                    for k, ty, _ in COLUMNS[table]))
    cross = core.query("SELECT * FROM public.token_child WHERE child_token_id[1]='02'")
    result['cross'] = {('.'.join(r['token_id']), '.'.join(r['child_token_id'])) for r in cross}
    return result


def diff(a, b):
    return {t: sorted(b[t] - a[t]) for t in a}


def encode(table, rows):
    return [[v.split('.') if ty == 'text[]' else v
             for v, (_, ty, _) in zip(row, COLUMNS[table])] for row in rows]


def apply(core, ling, before, after):
    lock_tables(core)
    lock_tables(ling)
    seen = read(core, ling)
    if seen == after:
        return 0
    check(seen == before, 'Unexpected batch or stale reciprocal')
    removed = diff(after, before)
    added = diff(seen, after)
    for t, rows in removed.items():
        if not rows:
            continue
        check(t in ('token_parent', 'cross'), 'Unexpected removal')
        db, table = (core, 'token_child') if t == 'cross' else (ling, t)
        cols = [name for name, _, _ in COLUMNS[table] if name != 'mass']
        # Match the exact old owner, position and target on the locked clone.
        data = encode(table, rows)
        vals = ','.join('(' + ','.join(map(literal, r[:len(cols)])) + ')' for r in data)
        db.sql('DELETE FROM public.' + table + ' t USING (VALUES ' + vals +
               ') v(' + ','.join(cols) + ') WHERE ' +
               ' AND '.join('t.' + c + '=v.' + c for c in cols))
    for t, rows in added.items():
        db, table = (core, 'token_child') if t == 'cross' else (ling, t)
        insert_rows(db, table, encode(table, rows))
    check(read(core, ling) == after, 'Staged read-back mismatch')
    return sum(map(len, added.values())) + sum(map(len, removed.values()))


def clone(stack, name, source):
    # Never open an existing database for mutation, even on repeat runs.
    subprocess.run(['createdb', '--template=' + source, name], check=True)
    db = BootstrapSQL('psql', name)
    stack.callback(db.close)
    check(db.sql("SELECT current_database()") == name, 'Wrong database')
    return db


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('manifest', type=Path)
    p.add_argument('groups', type=Path, help='#545 bootstrap groups')
    p.add_argument('ledger', type=Path, help='#545 ledger')
    p.add_argument('out', type=Path)
    args = p.parse_args()
    args.out.mkdir(mode=0o700)
    manifest = load(args.manifest)
    ledger = load(SEED / 'letter-seed-ledger.json')
    entries = ledger['entries']
    values = inventory(manifest, ledger)
    run = 'trial_' + uuid.uuid4().hex[:12]
    counts = load(COUNTS)
    with ExitStack() as stack:
        core = clone(stack, run + '_core', 'candidate_core')
        ling = clone(stack, run + '_ling', 'candidate_ling')
        control = clone(stack, run + '_ancestry', 'candidate_ling')
        for db, store in [(core, 'core'), (ling, 'linguistics'), (control, 'linguistics')]:
            schema(db, store, allow_removed=True)
        # Include a real four-byte control even when the seed has none.
        extra = chr(0x1F600)
        tests = dict(manifest, source_values=manifest['source_values'] + [{'form': extra}])
        pins = verify_core(core, tests)
        before = baseline(manifest, ledger, pins)
        check(read(core, ling) == before, 'Paired export differs from seed')
        validate(before, pins)
        print('baseline', {t: len(v) for t, v in before.items()}, flush=True)
        grouped = ancestry(before, entries, load(args.groups), load(args.ledger))
        validate(grouped, pins)
        # Separate ancestry control, with the original Core inputs and no new functions.
        apply(core, control, before, grouped)
        control.sql('COMMIT')
        core.sql('COMMIT')
        check(read(core, control) == grouped, 'Ancestry read-back')
        print('ancestry additions', {t: len(v) for t, v in diff(before, grouped).items()})
        after, report = candidate(before, values, manifest, entries)
        validate(after, pins)
        for attempt in range(2):
            expected, repeat = candidate(before, values, manifest, entries)
            check((expected, repeat) == (after, report), 'Unstable preparation')
            changes = apply(core, ling, before, expected)
            ling.sql('COMMIT')
            core.sql('COMMIT')
            check((changes == 0) == (attempt == 1), 'Unexpected repeat diff')
            seen = read(core, ling)
            validate(seen, pins)
            check(seen == expected, 'Committed read-back mismatch')
            print('pass', attempt + 1, 'changes', changes, flush=True)
        check(verify_core(core, tests) == pins, 'Changed Core construction')
        report['four_byte'] = character_address(ord(extra))
        report['controls'] = {k: entries[k] for k in (
            'linguistics:en:0041', 'linguistics:fr:0041', 'linguistics:he:0022',
            'linguistics:he:05F4', 'linguistics:el:1F3C', 'linguistics:bg:0430-0300')}
        # All untouched Core rows must match the pre-seed export.
        excluded = [a.split('.') for a in sorted({f for _, f in after['cross']})]
        check(snapshot(core, excluded) == counts['core_before'], 'Unrelated Core change')
        print('candidate', {t: len(v) for t, v in after.items()})
        print('available', dict(Counter(len(r['roles']) for r in report['roots'])))
        print('classes', report['classes'])
        catalog = load(SEED / 'previews/bootstrap-20/inventories.json')
        report['alphabet'] = [entries[v] for r in catalog['inventories'] for v in r['alphabet']]
        report['before'] = sorted(before['member_of'])
        report['ancestry'] = sorted(grouped['member_of'])
        for label, delta in [('added', diff(before, after)), ('removed', diff(after, before))]:
            print(label, {t: len(v) for t, v in delta.items()}, digest(delta))
            write_json(args.out / (label + '.json'), delta)
        write_json(args.out / 'study.json', report)
        (args.out / 'trial').write_text(run + '\n')


if __name__ == '__main__':
    main()
