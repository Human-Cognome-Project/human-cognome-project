"""Bulk identity migration for isolated glyph trials. No runtime classification."""
from collections import defaultdict
from copy import deepcopy
from pathlib import Path

from decimal_seed import role_map
from function_seed import check, join, load, SEED

HERE = Path(__file__).parent


def signature(root, position, classes):
    if position.startswith('alphabet:'):
        purpose = ('letter' if len(root['inputs']) == 1 and root.get('class') == classes['L']
                   else 'alphabet')
    elif position.startswith('punctuation:'):
        purpose = 'punctuation'
    elif position == 'decimal':
        check('digit' in root, 'Missing decimal evidence')
        purpose = 'decimal-digit'
    else:
        purpose = position
    return tuple(root['inputs']), purpose


def prior_roles(study):
    roots = {r['key']: r for r in study['roots']}
    previous = defaultdict(set)
    for (key, position), old in role_map(study).items():
        previous[signature(roots[key], position, study['classes'])].add(old)
    return previous


def registry(study):
    # First ID on each line is authoritative, remaining IDs are reserved.
    # The key is the complete ordered input and evidenced position.
    result, used = {}, set()
    for line in (HERE / 'as-registry.tsv').read_text().splitlines()[1:]:
        parts, purpose, ids = line.split('\t')
        key = tuple(parts.split(',')), purpose
        tokens = ids.split(',')
        check(key not in result and len(set(tokens)) == len(tokens)
              and not used.intersection(tokens), 'Duplicate AS binding')
        result[key] = tokens
        used.update(tokens)
    check(prior_roles(study) == {k: set(v) for k, v in result.items()}, 'Unrecognized AS directory')
    return result


def correct(before, original, directory, purposes=None):
    study = deepcopy(original)
    old = role_map(original)
    roots = {r['key']: r for r in study['roots']}
    entries = load(SEED / 'letter-seed-ledger.json')['entries']
    rename, local = {}, set()
    for (key, position), token in old.items():
        sig = signature(roots[key], position, study['classes'])
        if purposes is not None and sig[1] not in purposes:
            continue
        ids = directory[sig]
        check(token in ids, 'Unexpected AS binding')
        rename[token] = ids[0]
        if position in entries:
            group = entries[position]
            check((roots[key]['glyph'], group) in before['member_of'], 'Missing local context')
            local.add((token, group))
    if purposes is None:
        inventories = {v for k, v in entries.items() if k.startswith(('alphabet:', 'punctuation:'))}
        local.update((a, b) for a, b in before['member_of'] if a in rename and b in inventories)
    check(local <= before['member_of'], 'Missing inventory link')

    def ref(address):
        return rename.get(address, address)

    rows = dict(before)
    rows['token'] = {r for r in before['token'] if r[0] == ref(r[0])}
    rows['token_parent'] = {(ref(a), i, ref(b), m) for a, i, b, m in before['token_parent']}
    rows['token_child'] = {(ref(a), ref(b)) for a, b in before['token_child']}
    rows['cross'] = {(a, ref(b)) for a, b in before['cross']}
    rows['member_of'] = {(ref(a), ref(b)) for a, b in before['member_of'] - local}
    rows['members'] = {(b, a) for a, b in rows['member_of']}
    for root in roots.values():
        root['roles'] = list(map(ref, root['roles']))
    for entry in study['additions']:
        if entry[0] == 'function':
            entry[-1] = ref(entry[-1])
    for example in study['examples']:
        example['roles'] = list(map(ref, example['roles']))
        if purposes is None:
            # A higher use retains its own language and inventory even
            # when the role no longer carries that locale's grouping.
            for use, role in zip(example['uses'], example['roles']):
                join(rows, use, example['language'])
                for token, group in local:
                    if ref(token) == role and (example['glyph'], group) in rows['member_of']:
                        join(rows, use, group)
    role_map(study)
    return rows, study
