"""Add the hierarchy data to a fresh copy of the verified function trial."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import shutil
import uuid

from function_seed import (SEED, ancestry, apply, baseline, candidate, check, clone,
                           diff, inventory, load, read, validate)
from manifest import write_json
from populate import digest, schema, verify_core


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('trial', 'manifest', 'groups', 'ledger', 'out'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    source = (args.trial / 'trial').read_text().strip()
    check(re.fullmatch(r'trial_[0-9a-f]{12}', source), 'Expected an isolated function seed')
    args.out.mkdir(mode=0o700)
    name = 'trial_' + uuid.uuid4().hex[:12]
    manifest = load(args.manifest)
    ledger = load(SEED / 'letter-seed-ledger.json')
    values = inventory(manifest, ledger)
    entries = ledger['entries']
    proposed = load(args.ledger)
    groups = load(args.groups)
    with ExitStack() as stack:
        core = clone(stack, name + '_core', source + '_core')
        ling = clone(stack, name + '_ling', source + '_ling')
        schema(core, 'core', allow_removed=True)
        schema(ling, 'linguistics', allow_removed=True)
        pins = verify_core(core, manifest)
        original = baseline(manifest, ledger, pins)
        before, report = candidate(original, values, manifest, entries)
        check(read(core, ling) == before, 'Clone differs from the function candidate')
        check(report['roots'] == load(args.trial / 'study.json')['roots'], 'Changed inventory')
        for file, delta in [('added.json', diff(original, before)), ('removed.json', diff(before, original))]:
            check(digest(delta) == digest(load(args.trial / file)), 'Changed ' + file)
        after = ancestry(before, entries, groups, proposed)
        validate(after, pins)
        changes = diff(before, after)
        check(not any(diff(after, before).values()), 'Removed existing data')
        check(not any(rows for k, rows in changes.items()
                      if k not in ('token', 'member_of', 'members')), 'Construction changed')
        for attempt in range(2):
            count = apply(core, ling, before, after)
            ling.sql('COMMIT')
            core.sql('COMMIT')
            check(count == (0 if attempt else sum(map(len, changes.values()))), 'Wrong change count')
            seen = read(core, ling)
            validate(seen, pins)
            check(seen == after, 'Committed hierarchy mismatch')
            print('hierarchy pass', attempt + 1, 'changes', count)
        check(verify_core(core, manifest) == pins, 'Core changed')
    for file in ('study.json', 'added.json', 'removed.json'):
        shutil.copyfile(args.trial / file, args.out / file)
    added = {proposed['entries'][key]: key for key in proposed['entries'].keys() - entries.keys()}
    write_json(args.out / 'hierarchy.json', dict(names=added, changes=changes))
    (args.out / 'trial').write_text(name + '\n')
    print('added groups', len(added), 'reciprocal pairs', len(changes['member_of']))


if __name__ == '__main__':
    main()
