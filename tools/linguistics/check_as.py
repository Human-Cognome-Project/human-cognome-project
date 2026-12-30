"""Offline comparison of already verified native replay rows and Cold evidence."""
from collections import Counter, defaultdict
from pathlib import Path
import argparse

from as_seed import registry
from decimal_seed import role_map
from function_seed import SEED, check, load
from manifest import component_key
from sources import sha256


def compare(shared, run, corrected):
    substitutions = {prior: ids[0] for ids in registry(shared).values() for prior in ids}
    expected = Counter()
    for line in (run / 'after.rows').read_text().splitlines():
        kind, field, *rest = line.split()
        prefix, address = field.rsplit('/', 1)
        if field.startswith('membership/'):
            field = prefix + '/' + substitutions.get(address, address)
        row = ' '.join([kind, field, *rest])
        if kind == 'F':
            expected[row] = 1
        else:
            expected[row] += 1
    actual = Counter((corrected / 'after.rows').read_text().splitlines())
    check(expected == actual, 'Unexpected folded change ' + str(next(iter((expected-actual) or (actual-expected)), '')))
    print('Normalized #655 folded rows matched', sum(actual.values()))


def verify(run, study, digits, evidence):
    punctuation_keys = {component_key(r['locale'], r['form']) for r in evidence['uses']
                        if r['purpose'] == 'punctuation'}
    positions = {(a[1], a[-1]): a[2] for a in study['additions'] if a[0] == 'function'}
    profile = load(run / 'profile.json')
    roots = study['roots']
    if profile['presentations'] != 'inventory':
        directory = {r['glyph']: r for r in roots}
        roots = [directory[g] for g in profile['presentations']]
        for use in profile['uses']:
            example, role = next((e, f) for e in study['examples']
                                 for u, f in zip(e['uses'], e['roles']) if u == use)
            original = directory[example['glyph']]
            roots.append(dict(original, key=original['key'] + '/' + role, glyph=use, roles=[role]))
    entries = load(SEED / 'letter-seed-ledger.json')['entries']
    local = {v for k, v in entries.items() if k.startswith(('alphabet:', 'language:', 'punctuation:'))}
    functions = {a[-1] for a in study['additions'] if a[0] == 'function'}
    systems = {name: token for kind, name, token in (a for a in study['additions']
               if a[0] in ('systems', 'shared'))}
    tracked = functions | local | set(systems.values())
    expected = Counter()
    inventories = defaultdict(set)
    for glyph, group in study['before']:
        if group in local:
            inventories[glyph].add(group)
    for i, root in enumerate(roots):
        key = root['key'].split('/')[0]
        locale = key.split(':')[1]
        language = entries['language:' + locale]
        check(language == root['language'], key)
        groups = set(root['roles']) | {language}
        if key in digits:
            groups.update([systems['decimal-digit'], systems[digits[key]]])
        if '/' not in root['key']:
            groups.update(inventories[root['glyph']])
            if key in punctuation_keys:
                groups.add(entries['punctuation:' + locale])
        else:
            position = positions[key, root['roles'][0]]
            if position.startswith('punctuation') or key == 'linguistics:en:002D':
                groups.add(entries['punctuation:' + locale])
            if position.startswith('alphabet:'):
                groups.add(entries['alphabet:' + locale])
        for group in groups:
            expected[i, group, root['mass']] += 1
    edits = profile['edits']
    opened = set()
    changes = [e['entry'] for e in edits]
    check(len(set(changes)) == len(changes) and all(e['ordinals'] == [0] for e in edits), 'Unexpected edits')
    for n, change in enumerate([None, *changes, *sorted(changes)]):
        if change is not None:
            opened.symmetric_difference_update([change])
        path = run / ('state-' + str(n) + '.rows' if n else 'after.rows')
        actual = Counter()
        for line in path.read_text().splitlines():
            if line.startswith('S membership/'):
                _, field, source, _, mass = line.split()
                group = field.rsplit('/', 1)[1]
                if group in tracked:
                    i = int(source.split('/')[0])
                    check(source == str(i) + ('/0' if i in opened else ''), line)
                    actual[i, group, int(mass)] += 1
        check(expected == actual, path.name + ' missing or foreign vote ' +
              str(next(iter((expected-actual) or (actual-expected)), '')))
    check(Counter(path.read_text().splitlines()) == Counter((run / 'after.rows').read_text().splitlines()),
          'Refold mismatch')
    print(run.name, 'states', n + 1, 'checked sources per state', sum(expected.values()),
          'folded SHA256', sha256((run / 'after.rows').read_bytes()))


def by_locale(fixed, covered, evidence):
    roots = {r['key']: r for r in fixed['roots']}
    fresh = {r['key']: r for r in covered['roots'] if r['key'] not in roots}
    seen = defaultdict(set)
    for r in evidence['uses']:
        key = component_key(r['locale'], r['form'])
        if key not in fresh:
            continue
        kind = ('currency' if r['purpose'].startswith('currency:') else
                'digit' if r['purpose'] == 'decimal-digit' else
                'mark' if r['categories'][0][0] in 'PS' else 'other')
        seen[r['locale'], kind].add(key)
    added = role_map(covered).items() - role_map(fixed).items()
    print('locale marks digits other currency new_roles_existing new_roles_new')
    for locale in sorted({key.split(':')[1] for key in roots}):
        matches = [k for (k, _), _ in added if k.split(':')[1] == locale]
        print(locale, *(len(seen[locale, c]) for c in ('mark', 'digit', 'other', 'currency')),
              sum(k in roots for k in matches), sum(k in fresh for k in matches))
    check(sum(map(len, seen.values())) == len(fresh), 'Coverage mismatch')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('decimal', type=Path)
    parser.add_argument('trial', type=Path)
    args = parser.parse_args()
    trial = args.trial
    shared = load(args.decimal / 'shared/study.json')
    fixed = load(trial / 'corrected/study.json')
    covered = load(trial / 'covered/study.json')
    evidence = load(trial / 'covered/evidence.json')
    compare(shared, args.decimal / 'shared-run', trial / 'as-catalogue')
    defaults = {r['key']: r['digit']['system'] for r in fixed['roots'] if 'digit' in r}
    digits = {component_key(r['locale'], r['form']): r['system'] for r in evidence['uses']
              if r['purpose'] == 'decimal-digit'}
    verify(trial / 'as-letter', fixed, defaults, evidence)
    verify(trial / 'as-alternatives', fixed, defaults, evidence)
    verify(trial / 'as-catalogue', fixed, defaults, evidence)
    verify(trial / 'covered-catalogue', covered, digits, evidence)
    verify(trial / 'as-choices', load(trial / 'covered/selected/study.json'), digits, evidence)
    by_locale(fixed, covered, evidence)
