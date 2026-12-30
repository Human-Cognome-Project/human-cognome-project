"""Experimental reciprocal alternative inputs, confined to fresh trial clones."""
from collections import defaultdict
from contextlib import ExitStack

from function_seed import apply, check, read, validate
from populate import BootstrapSQL, insert_rows, verify_core


# A token_parent row is always an additive occurrence. The inverse of a
# possible continuation needs a different type. No ordinal or mass here.
CREATE = """
CREATE TABLE public.trial_as_input (
    glyph text[] COLLATE "C" REFERENCES public.token(token_id),
    role_id text[] COLLATE "C" REFERENCES public.token(token_id),
    PRIMARY KEY (glyph, role_id),
    FOREIGN KEY (role_id, glyph) REFERENCES public.token_child(token_id, child_token_id)
)
"""


def alternatives(study):
    return {(r['glyph'], role) for r in study['roots'] if len(r['roles']) > 1 for role in r['roles']}


def wire(rows, study):
    inputs = alternatives(study)
    reverse = {(role, glyph) for glyph, role in inputs}
    check(not reverse.intersection(rows['token_child']), 'Existing choice child')
    return dict(rows, trial_as_input=inputs, token_child=rows['token_child'] | reverse)


def walk(children, start, following):
    """Only linguistic continuations. Missing data is an error, never a stop."""
    current = start
    for i, token in enumerate(following):
        if token not in children[current]:
            return current, i
        current = token
    return current, len(following)


def check_links(rows, study, pins):
    inputs = rows['trial_as_input']
    check(inputs == alternatives(study), 'Incorrect alternative directory')
    reverse = {(role, glyph) for glyph, role in inputs}
    check(reverse <= rows['token_child'], 'Missing continuation')
    ordered = defaultdict(list)
    for whole, ordinal, part, _ in rows['token_parent']:
        ordered[whole].append((ordinal, part))
    check(all(glyph not in ordered for glyph, _ in inputs), 'Additive alternatives')
    # Retain the original exact mass and reciprocal checks on literal edges.
    validate(dict(rows, token_child=rows['token_child'] - reverse), pins)
    children = {address: set() for address in pins}
    children.update({a: set() for a, *_ in rows['token']})
    for parent, child in rows['cross'] | rows['token_child']:
        children[parent].add(child)
    paths = set()
    for root in study['roots']:
        glyph, roles = root['glyph'], root['roles']
        if len(roles) == 1:
            check(ordered[glyph] == [(0, roles[0])], 'Missing unary input ' + glyph)
        for role in roles:
            check((glyph, role) in rows['member_of'], 'Missing role membership ' + glyph)
            check(sorted(ordered[role]) == list(enumerate(root['inputs'])), 'Role inputs ' + role)
            for endpoint in root['inputs']:
                paths.add((endpoint, role, glyph))
    for endpoint, role, glyph in paths:
        check(walk(children, endpoint, [role, glyph]) == (glyph, 2), 'Broken path ' + glyph)
        check(walk(children, role, [glyph]) == (glyph, 1), 'Broken AS start ' + role)
        check(walk(children, endpoint, [glyph, role]) == (endpoint, 0), 'Direct shortcut ' + glyph)
        check(walk(children, role, [endpoint, glyph]) == (role, 0), 'Skipped stop ' + role)
    for e in study['examples']:
        for role, use in zip(e['roles'], e['uses']):
            check(use in children[role] and ordered[use] == [(0, role)], 'Missing selected use')
        for label, parts in [('all', e['uses']), ('changed', [e['uses'][1], *e['uses'][1:]])]:
            check(sorted(ordered[e[label]]) == list(enumerate(parts)), 'Lost repeated occurrence')
    return len(paths)


def read_inputs(ling):
    return {('.'.join(r['glyph']), '.'.join(r['role_id']))
            for r in ling.query('SELECT glyph, role_id FROM public.trial_as_input')}


def write_trial(core, ling, base, rows):
    # The original guarded writer locks both stores and compares the five
    # standard tables before and after the batch. Commit only the full pair.
    standard = dict(rows)
    inputs = standard.pop('trial_as_input')
    changed = apply(core, ling, base, standard)
    ling.sql('LOCK TABLE public.trial_as_input IN ACCESS EXCLUSIVE MODE')
    check(read_inputs(ling) == (set() if changed else inputs), 'Stale alternative input')
    if changed:
        insert_rows(ling, 'trial_as_input', [[a.split('.'), b.split('.')] for a, b in sorted(inputs)])
        check(read_inputs(ling) == inputs, 'Staged input mismatch')
        changed += len(inputs)
    return changed


def verify_trial(name, expected, study, manifest, pins):
    with ExitStack() as stack:
        core, ling = (BootstrapSQL('psql', name + suffix) for suffix in ('_core', '_ling'))
        for db in (core, ling):
            stack.callback(db.close)
            db.sql('BEGIN READ ONLY')
        check(verify_core(core, manifest) == pins, 'Altered Core')
        seen = dict(read(core, ling), trial_as_input=read_inputs(ling))
        check(seen == expected, 'Fresh trial mismatch')
        print('Fresh paths and AS starts, direct and skipped stops each', check_links(seen, study, pins),
              'alternative inputs', len(seen['trial_as_input']))
