"""Extend the isolated hierarchy by appending identities to its role directory."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import uuid
import xml.etree.ElementTree as ET

from cldr import Cldr
from function_seed import (SEED, ancestry, apply, baseline, candidate, check, clone,
                           construct, diff, inventory, join, load, read, validate)
from manifest import component_key, write_json
from populate import BootstrapSQL, digest, schema, verify_core
from sources import Sources, sha256
from unicode_values import character_address, pair


def observations(files, locales):
    resolver = Cldr(files, numbering=True)
    path = 'common/supplemental/numberingSystems.xml'
    systems = {}
    for node in ET.fromstring(files[path]).findall('./numberingSystems/numberingSystem'):
        name = node.attrib['id']
        check(name not in systems, 'Ambiguous numbering system ' + name)
        systems[name] = node.attrib
    results = []
    for locale in sorted(locales):
        check(resolver.exists(locale), 'Missing locale ' + locale)
        for kind in ('default', 'native'):
            source = resolver.numbering_system(locale, native=kind == 'native')
            if not source and kind == 'native':
                continue
            check(source, 'No default for ' + locale)
            name = source['pattern']
            system = systems[name]
            digits = system.get('digits', '')
            check(system['type'] == 'numeric' and len(digits) == len(set(digits)) == 10,
                  'Expected an ordered decimal system ' + name)
            results.append(dict(locale=locale, kind=kind, system=name, digits=digits, source=source))
    return dict(observations=results, files={**resolver.used, path: sha256(files[path])})


def defaults(evidence):
    return [dict(locale=r['locale'], system=r['system'], ordinal=i, form=c)
            for r in evidence['observations'] if r['kind'] == 'default'
            for i, c in enumerate(r['digits'])]


def role_map(study):
    roles = {}
    for entry in study['additions']:
        if entry[0] == 'function':
            _, key, role, address = entry
            check((key, role) not in roles, 'Duplicate function ' + key)
            roles[key, role] = address
    mounted = {(r['key'], a) for r in study['roots'] for a in r['roles']}
    check(len(roles) == len(mounted) and
          {(key, a) for (key, _), a in roles.items()} == mounted, 'Role directory mismatch')
    return roles


def extend(before, study, entries, digits, stage):
    rows = {table: data.copy() for table, data in before.items()}
    additions = study['additions'].copy()
    roots = study['roots'].copy()
    keys = {r['key'] for r in roots}
    occupied = {row[0] for row in rows['token']}

    def allocate(*identity, mass=None, notation=None):
        page, slot = divmod(len(additions), 62**2)
        address = '02.ZZ.ZZ.' + pair(page) + '.' + pair(slot)
        check(address not in occupied, 'Provisional address collision ' + address)
        occupied.add(address)
        additions.append([*identity, address])
        rows['token'].add((address, address, notation, mass))
        return address

    if stage in ('one', 'uses'):
        for d in digits:
            form, locale = d['form'], d['locale']
            key = component_key(locale, form)
            check(key not in keys, 'Repeated presentation ' + key)
            keys.add(key)
            language = entries['language:' + locale]
            mass = 2 * len(form.encode('utf-8'))
            inputs = [character_address(ord(form))]
            glyph = allocate('presentation', key, mass=mass, notation=form)
            role = allocate('function', key, 'decimal', mass=mass)
            construct(rows, glyph, [role])
            construct(rows, role, inputs)
            join(rows, glyph, language)
            join(rows, glyph, role)
            roots.append(dict(key=key, glyph=glyph, roles=[role], inputs=inputs,
                              language=language, mass=mass, digit=d))
    else:
        check(stage in ('systems', 'shared'), 'Unknown extension')
        groups = {}
        for r in roots:
            if 'digit' in r:
                name = r['digit']['system'] if stage == 'systems' else 'decimal-digit'
                if name not in groups:
                    groups[name] = allocate(stage, name)
                join(rows, r['roles'][0], groups[name])
    result = dict(study, additions=additions, roots=roots)
    check(role_map(study).items() <= role_map(result).items(), 'Reassigned function')
    return rows, result


def verify_copy(name, expected, inputs, pins):
    with ExitStack() as stack:
        core, ling = (BootstrapSQL('psql', name + suffix) for suffix in ('_core', '_ling'))
        for db in (core, ling):
            stack.callback(db.close)
            db.sql('BEGIN READ ONLY')
        check(verify_core(core, inputs) == pins, 'Altered Core')
        seen = read(core, ling)
        validate(seen, pins)
        check(seen == expected, 'Fresh read-back mismatch')


def control_rows(args, source, inputs, manifest, ledger, values, study):
    # Resolve dependencies against the existing Core in a read-only session.
    # Reconstruct the October pair and the reviewed hierarchy before cloning.
    with ExitStack() as stack:
        core = BootstrapSQL('psql', source + '_core')
        stack.callback(core.close)
        core.sql('BEGIN READ ONLY')
        pins = verify_core(core, inputs)
    original = baseline(manifest, ledger, pins)
    seed, report = candidate(original, values, manifest, ledger['entries'])
    for k in ('roots', 'additions'):
        check(study[k] == report[k], 'Unexpected source ' + k)
    control = ancestry(seed, ledger['entries'], load(args.groups), load(args.ledger))
    check(digest(diff(seed, control)) == digest(load(args.hierarchy / 'hierarchy.json')['changes']),
          'Wrong hierarchy delta')
    return original, control, pins


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('hierarchy', 'manifest', 'groups', 'ledger', 'cache', 'out'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    source = (args.hierarchy / 'trial').read_text().strip()
    check(re.fullmatch(r'trial_[0-9a-f]{12}', source), 'Expected isolated hierarchy')
    args.out.mkdir(mode=0o700)
    manifest = load(args.manifest)
    ledger = load(SEED / 'letter-seed-ledger.json')
    values = inventory(manifest, ledger)
    sources = Sources(args.cache)
    evidence = observations(sources.cldr_files(numbering=True), {v['locale'] for v in values.values()})
    evidence['commit'] = sources.lock['cldr_commit']
    evidence['archive'] = sources.lock['files']['cldr.tar.gz']['sha256']
    write_json(args.out / 'sources.json', evidence)
    digits = defaults(evidence)
    inputs = dict(manifest, source_values=manifest['source_values'] + digits)
    study = load(args.hierarchy / 'study.json')
    original, control, pins = control_rows(args, source, inputs, manifest, ledger, values, study)
    initial = role_map(study)
    before = control
    hierarchy = source
    print('CLDR', evidence['commit'], 'source evidence', digest(evidence))
    for r in evidence['observations']:
        print(r['locale'], r['kind'], r['source']['source_locale'], r['system'], r['digits'])

    for stage, extra in [('one', digits[:1]), ('uses', digits[1:]), ('systems', []), ('shared', [])]:
        name = 'trial_' + uuid.uuid4().hex[:12]
        out = args.out / stage
        out.mkdir(mode=0o700)
        with ExitStack() as stack:
            core = clone(stack, name + '_core', source + '_core')
            ling = clone(stack, name + '_ling', source + '_ling')
            schema(core, 'core', allow_removed=True)
            schema(ling, 'linguistics', allow_removed=True)
            check(read(core, ling) == before, 'Unexpected source clone')
            validate(before, pins)
            after, updated = extend(before, study, ledger['entries'], extra, stage)
            validate(after, pins)
            check(not any(diff(after, before).values()), 'Removed a prior row')
            changes = diff(before, after)
            for attempt in range(2):
                count = apply(core, ling, before, after)
                ling.sql('COMMIT')
                core.sql('COMMIT')
                check(count == (0 if attempt else sum(map(len, changes.values()))), 'Wrong change count')
                verify_copy(name, after, inputs, pins)
                print(stage, 'pass', attempt + 1, 'changes', count, 'fresh read OK')
        roles = role_map(updated)
        check(initial.items() <= roles.items(), 'Changed original mapping')
        print(stage, 'roles', len(roles), 'preserved', len(initial), 'reassigned 0',
              'roots', len(updated['roots']))
        print(stage, {t: len(v) for t, v in changes.items()}, digest(changes))
        write_json(out / 'study.json', updated)
        write_json(out / 'changes.json', changes)
        # Cumulative differences from the paired exports for the Warm fingerprints.
        write_json(out / 'added.json', diff(original, after))
        write_json(out / 'removed.json', diff(after, original))
        (out / 'trial').write_text(name + '\n')
        before, study, source = after, updated, name
    verify_copy(hierarchy, control, inputs, pins)
    print('Original hierarchy unchanged')


if __name__ == '__main__':
    main()
