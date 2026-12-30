"""Offline comparison of already verified native replay rows and Cold evidence."""
from collections import Counter, defaultdict
from pathlib import Path
import argparse

from as_seed import registry
from decimal_seed import role_map
from function_seed import SEED, check, load
from manifest import component_key
from sources import Sources, sha256
from unicode_values import UnicodeData, character_address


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


def scalar_classes(study, rows):
    """Derive required classes from pinned UCD and the literal input, never from links."""
    ucd = UnicodeData(Sources())
    classes = study['classes']
    directory, required = {}, set()
    for root in study['roots']:
        key = root['key']
        points = [int(cp, 16) for cp in key.split(':')[-1].split('-')]
        check([character_address(cp) for cp in points] == root['inputs'], 'Wrong inputs ' + key)
        if len(points) == 1:
            group = classes[ucd.metadata(points[0])['category'][0]]
            directory[key] = group
            required.update((role, group) for role in root['roles'])
    ids = set(classes.values())
    check(len(ids) == len(classes), 'Aliased scalar classes')
    for table in ('member_of', 'members'):
        pairs = rows[table] if table == 'member_of' else ((b, a) for a, b in rows[table])
        actual = Counter((a, b) for a, b in pairs if b in ids)
        wanted = Counter(required)
        check(actual == wanted, table + ' wrong scalar class ' +
              str(next(iter((wanted - actual) or (actual - wanted)), '')))
    return directory


def verify_memberships(lines, expected, tracked, opened):
    # The profiles expose a whole singleton. Its parent keeps only a
    # contextual read. Preserve path, ordinal, flags and unreduced share.
    wanted, actual = Counter(), Counter()
    for i, group, mass in expected:
        source = str(i) + ('/0' if i in opened else '')
        wanted['S', group, source, 0, mass] += 1
        wanted['R', group, source, 0, 0, mass, mass] += 1
        if i in opened:
            wanted['R', group, str(i), 0, 1, mass, mass] += 1
    for line in lines:
        if line.startswith(('S membership/', 'R membership/')):
            tag, field, path, *values = line.split()
            group = field.rsplit('/', 1)[1]
            if group in tracked:
                actual[tag, group, path, *map(int, values)] += 1
    if wanted != actual:
        mismatch = next(iter((wanted - actual) or (actual - wanted)))
        raise ValueError('Missing or foreign membership row ' + str(mismatch))


def verify(run, study, digits, evidence, classes=None):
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
    if classes is not None:
        tracked.update(study['classes'].values())
    expected = []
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
        if classes is not None and key in classes:
            groups.add(classes[key])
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
            expected.append((i, group, root['mass']))
    edits = profile['edits']
    opened = set()
    changes = [e['entry'] for e in edits]
    check(len(set(changes)) == len(changes) and all(e['ordinals'] == [0] for e in edits), 'Unexpected edits')
    for n, change in enumerate([None, *changes, *sorted(changes)]):
        if change is not None:
            opened.symmetric_difference_update([change])
        path = run / ('state-' + str(n) + '.rows' if n else 'after.rows')
        verify_memberships(path.read_text().splitlines(), expected, tracked, opened)
    check(Counter(path.read_text().splitlines()) == Counter((run / 'after.rows').read_text().splitlines()),
          'Refold mismatch')
    print(run.name, 'states', n + 1, 'checked sources per state', len(expected),
          'folded SHA256', sha256((run / 'after.rows').read_bytes()))


def compare_coverage(previous, trial, study):
    """Compare against the archived #657 trial without rerunning its operator."""
    def seed(directory, name):
        return load(directory / 'covered' / (name + '.json'))

    before = seed(previous, 'study')
    # Group allocation moves the category declaration in this directory.
    # All ordered constructions and presentation positions must stay fixed.
    check(sorted(before.pop('additions')) == sorted(study['additions']) and
          before == {k: v for k, v in study.items() if k != 'additions'}, 'Study identities changed')
    for name in ('evidence', 'removed', 'stage-remove'):
        check(seed(previous, name) == seed(trial, name), 'Changed ' + name)
    number = study['classes']['N']
    decimal = next(a[-1] for a in study['additions'] if a[:2] == ['shared', 'decimal-digit'])
    old, new = seed(previous, 'added'), seed(trial, 'added')
    for table in old:
        check(old[table] == new[table] or table in ('member_of', 'members'), 'Changed ' + table)

    def increment(table):
        prior, current = (set(map(tuple, rows[table])) for rows in (old, new))
        check(prior < current, 'Expected additions only in ' + table)
        return current - prior

    links = increment('member_of')
    check(all(b == number for _, b in links), 'Unexpected class change')
    check(increment('members') == {(b, a) for a, b in links}, 'Nonreciprocal increment')
    print('Number links added per direction', len(links))

    def counts(rows, group):
        sources = reads = context = weight = 0
        for line, n in rows.items():
            tag, field, *values = line.split()
            if not field.startswith('membership/') or not field.endswith('/' + group):
                continue
            if tag == 'S':
                sources += n
                weight += int(values[-1]) * n
            if tag == 'R':
                reads += n
                context += int(values[2]) * n
        return sources, weight, reads, context

    print('State, Number before and after, decimal both (sources, weight, reads, contextual)')
    for run in ('covered-catalogue', 'as-choices'):
        old_run, new_run = previous / run, trial / run
        profile = load(new_run / 'profile.json')
        check(profile == load(old_run / 'profile.json'), 'Changed replay ' + run)
        for n in range(1 + 2 * len(profile['edits'])):
            name = 'state-' + str(n) + '.rows' if n else 'after.rows'
            a, b = (Counter((p / name).read_text().splitlines()) for p in (old_run, new_run))
            if run == 'as-choices':
                check(a == b, 'Changed selection ' + name)
                continue
            check(a < b and all(line.startswith(('S membership/', 'R membership/')) and
                                line.split()[1].endswith('/' + number) for line in b - a),
                  'Unexpected field change ' + name)
            print(n, counts(a, number), counts(b, number), counts(b, decimal))
        print(run, n + 1, 'states compared')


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
    parser.add_argument('--previous', type=Path, help='archived #657 trial directory')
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
    classes = scalar_classes(covered, load(trial / 'covered/added.json'))
    verify(trial / 'covered-catalogue', covered, digits, evidence, classes)
    verify(trial / 'as-choices', load(trial / 'covered/selected/study.json'), digits, evidence, classes)
    by_locale(fixed, covered, evidence)
    if args.previous:
        compare_coverage(args.previous, trial, covered)
