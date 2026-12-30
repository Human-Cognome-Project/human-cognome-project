"""Rebuild isolated Cold AS stages from the unmodified October pair."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import uuid

from as_links import CREATE, check_links, verify_trial, wire, write_trial
from as_seed import HERE, correct, registry
from sources import sha256
from decimal_seed import verify_copy
from function_seed import (COUNTS, SEED, baseline, check, clone, diff, inventory,
                           load, read, validate)
from manifest import write_json
from populate import digest, schema, snapshot, verify_core


def shared_rows(base, shared):
    def delta(name):
        return {k: {tuple(r) for r in v} for k, v in load(shared / (name + '.json')).items()}
    plus, minus = delta('added'), delta('removed')
    for k in base:
        check(minus[k] <= base[k] and not plus[k].intersection(base[k]), 'Stale ' + k)
    return {k: base[k] - minus[k] | plus[k] for k in base}


def preview_control(before, base, study, directory, preview):
    partial, report = correct(before, study, directory, {'letter', 'decimal-digit'})
    check(report == load(preview / 'study.json'), 'Role preview mismatch')
    for name, delta in [('added', diff(base, partial)), ('removed', diff(partial, base)),
                        ('from-shared-add', diff(before, partial)),
                        ('from-shared-remove', diff(partial, before))]:
        check(digest(delta) == digest(load(preview / (name + '.json'))), 'Preview mismatch ' + name)
    refs = [dict(inputs=list(seq), purpose=p, token=ids[0], prior=ids)
            for (seq, p), ids in sorted(directory.items()) if p in ('letter', 'decimal-digit')]
    check(refs == load(preview / 'identities.json'), 'Preview crosswalk mismatch')
    print('Preview matched six files, roles', len({a for r in report['roots'] for a in r['roles']}))


def rebuild(args):
    manifest = load(args.manifest)
    ledger = load(SEED / 'letter-seed-ledger.json')
    inventory(manifest, ledger)
    for filename, expected in (
        ('added', 'f04c5bfc3a6efcdd018aed324d570ccd772dd9dd4fc9d7581fd590f0ddb75745'),
        ('removed', 'd6f510d9842ab5081b47fb50d39175a68fefc9fb01bf839bf2767cf78b51dc4a'),
        ('study', 'ea06a2b9f3198886a0982367d0d19a31f8071dbcce25fd4759e36fa9d3d339d5'),
    ):
        check(sha256((args.shared / (filename + '.json')).read_bytes()) == expected,
              'Stale shared ' + filename)
    study = load(args.shared / 'study.json')
    directory = registry(study)
    source = (args.shared / 'trial').read_text().strip()
    check(re.fullmatch(r'trial_[0-9a-f]{12}', source), 'Expected isolated shared study')
    forms = [r['digit'] for r in study['roots'] if 'digit' in r]
    if args.coverage:
        from as_coverage import Extension, audit, extend
        evidence = audit()
        forms += evidence['uses']
    inputs = dict(manifest, source_values=manifest['source_values'] + forms)
    name = 'trial_' + uuid.uuid4().hex[:12]
    out = args.out
    out.mkdir(mode=0o700)
    with ExitStack() as stack:
        core = clone(stack, name + '_core', 'candidate_core')
        ling = clone(stack, name + '_ling', 'candidate_ling')
        schema(core, 'core', allow_removed=True)
        schema(ling, 'linguistics', allow_removed=True)
        pins = verify_core(core, inputs)
        base = baseline(manifest, ledger, pins)
        check(read(core, ling) == base, 'October pair mismatch')
        before = shared_rows(base, args.shared)
        verify_copy(source, before, inputs, pins)
        validate(before, pins)
        preview_control(before, base, study, directory, args.preview)
        after, report = correct(before, study, directory)
        if args.coverage:
            before = wire(after, report)
            lines = (HERE / 'as-extension.tsv').read_text().splitlines()
            slots = Extension(lines)
            after, report = extend(after, report, directory, evidence, slots)
            check(lines == slots.lines(), 'Unreviewed extension key')
            write_json(out / 'evidence.json', evidence)
        else:
            before = dict(before, trial_as_input=set())
        after = wire(after, report)
        check_links(after, report, pins)
        ling.sql(CREATE)
        for i in range(2):
            changed = write_trial(core, ling, base, after)
            ling.sql('COMMIT')
            core.sql('COMMIT')
            check((changed == 0) == (i == 1), 'Unexpected repeat change')
            verify_trial(name, after, report, inputs, pins)
            print('October rebuild pass', i + 1, 'changed', changed, 'fresh connections verified')
        excluded = [a.split('.') for a in sorted({child for _, child in after['cross']})]
        check(snapshot(core, excluded) == load(COUNTS)['core_before'], 'Unrelated Core change')
        print('Unrelated Core rows matched')
    base = dict(base, trial_as_input=set())
    for label, delta in [('added', diff(base, after)), ('removed', diff(after, base)),
                         ('stage-add', diff(before, after)), ('stage-remove', diff(after, before))]:
        write_json(out / (label + '.json'), delta)
        print(label, {k: len(v) for k, v in delta.items()}, digest(delta))
    print('result', {k: len(v) for k, v in after.items()})
    print('presentations', len(report['roots']), 'roles', len({a for r in report['roots'] for a in r['roles']}))
    write_json(out / 'study.json', report)
    (out / 'trial').write_text(name + '\n')
    if args.coverage:
        selected = out / 'selected'
        selected.mkdir()
        for file in ('trial', 'added.json', 'removed.json'):
            (selected / file).write_bytes((out / file).read_bytes())
        write_json(selected / 'study.json', dict(report, roots=report['choices']))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('shared', 'manifest', 'preview', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--coverage', action='store_true')
    rebuild(parser.parse_args())
