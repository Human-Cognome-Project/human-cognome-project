"""Pure Cold candidate regressions. No local server or downloaded inputs."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from function_seed import (SEED, baseline, candidate, construct, diff, load,
                           tables, validate)
from unicode_values import character_address


class FunctionSeed(unittest.TestCase):
    def setUp(self):
        catalog = load(SEED / 'previews/bootstrap-20/inventories.json')
        self.entries = load(SEED / 'letter-seed-ledger.json')['entries']
        self.core = {character_address(ord(c)): {'mass': 2 * len(c.encode())}
                     for v in catalog['values'] for c in v['form']}
        values = {v['key']: v for v in catalog['values']}
        up = {k: ['language:' + v['locale']] for k, v in values.items()}
        for group in catalog['inventories']:
            for kind in ('alphabet', 'punctuation'):
                for k in group[kind]:
                    up[k].append(kind + ':' + group['locale'])
        for v in values.values():
            v['scalar_metadata'] = [{'category': 'test'} for _ in v['form']]
        # Inventory-only fixture. The paired run uses the complete pinned manifest.
        manifest = dict(catalog, groups=[], memberships=[], member_of=up)
        self.before = baseline(manifest, {'entries': self.entries}, self.core)
        self.rows, self.study = candidate(self.before, values, manifest, self.entries)

    def test_identity_and_directions(self):
        validate(self.rows, self.core)
        self.assertFalse(self.before['cross'] & self.rows['cross'])
        self.assertEqual(diff(self.rows, self.before)['token'], [])
        for r in self.study['roots']:
            for f in r['roles']:
                self.assertIn((f, r['glyph']), self.rows['members'])
                for i, part in enumerate(r['inputs']):
                    self.assertIn((f, i, part, None), self.rows['token_parent'])
                    self.assertIn((part, f), self.rows['cross'])
        cases = {r['glyph']: r for r in self.study['examples']}
        self.assertEqual(set(cases), {self.entries['linguistics:en:002D'],
                                      self.entries['linguistics:he:05F4']})
        self.assertEqual(len(cases[self.entries['linguistics:en:002D']]['roles']), 3)
        self.assertEqual(len(cases[self.entries['linguistics:he:05F4']]['roles']), 2)

    def test_stale_and_missing_reverse(self):
        for table in ('cross', 'token_child', 'members'):
            damaged = self.rows[table].copy()
            damaged.pop()
            with self.assertRaisesRegex(ValueError, 'reciprocal'):
                validate(dict(self.rows, **{table: damaged}), self.core)
        self.rows['cross'].add(next(iter(self.before['cross'])))
        with self.assertRaisesRegex(ValueError, 'reciprocal'):
            validate(self.rows, self.core)

    def test_repetition_is_ordered_once_per_position(self):
        rows = tables()
        rows['token'].add(('whole', 'whole', None, 4))
        part = character_address(65)
        construct(rows, 'whole', [part, part])
        validate(rows, self.core)
        self.assertEqual(len(rows['token_parent']), 2)
        self.assertEqual(rows['cross'], {(part, 'whole')})
        rows['token_parent'].pop()
        with self.assertRaisesRegex(ValueError, 'Ordinal or mass'):
            validate(rows, self.core)
