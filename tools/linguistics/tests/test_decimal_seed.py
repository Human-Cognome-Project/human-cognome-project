"""Pinned CLDR observations and append-only decimal use controls."""
from collections import Counter
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from decimal_seed import defaults, extend, observations, role_map
from function_seed import SEED, diff, load, tables, validate
from sources import Sources
from unicode_values import character_address


class DecimalSeed(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        inventory = load(SEED / 'previews/bootstrap-20/inventories.json')
        locales = {v['locale'] for v in inventory['inventories']}
        cls.evidence = observations(Sources().cldr_files(numbering=True), locales)
        cls.digits = defaults(cls.evidence)
        cls.entries = load(SEED / 'letter-seed-ledger.json')['entries']

    def test_defaults_and_native_alternatives(self):
        seen = {(r['locale'], r['kind']): r for r in self.evidence['observations']}
        self.assertEqual(len(seen), 40)
        self.assertEqual(Counter(d['system'] for d in self.digits), {'latn': 190, 'arabext': 10})
        self.assertEqual(seen['ar', 'default']['source']['source_locale'], 'root')
        self.assertEqual(seen['ar', 'native']['system'], 'arab')
        self.assertEqual(seen['ur', 'native']['system'], 'arabext')
        self.assertEqual(seen['fa', 'default']['source']['source_locale'], 'fa')
        for d in self.digits:
            digits = '۰۱۲۳۴۵۶۷۸۹' if d['locale'] == 'fa' else '0123456789'
            self.assertEqual(d['form'], digits[d['ordinal']])

    def test_append_and_reciprocals(self):
        core = {character_address(ord(d['form'])): {'mass': 2 * len(d['form'].encode())}
                for d in self.digits}
        rows = tables()
        study = dict(roots=[], additions=[])
        # Append an earlier sorting key to an existing mapping.
        for stage, digits in [('one', self.digits[-1:]), ('uses', self.digits[:-1]),
                              ('systems', []), ('shared', [])]:
            previous, roles = rows, role_map(study)
            rows, study = extend(previous, study, self.entries, digits, stage)
            validate(rows, core)
            self.assertLessEqual(roles.items(), role_map(study).items())
            self.assertFalse(any(diff(rows, previous).values()))
            if not digits:
                self.assertEqual(len(diff(previous, rows)['member_of']), 200)
                self.assertEqual(rows['token_parent'], previous['token_parent'])
        self.assertEqual(len(role_map(study)), 200)
        self.assertEqual(len(rows['token']), 403)
        self.assertEqual(len(rows['cross']), 200)
        groups = {name: a for kind, name, *_, a in study['additions'] if kind in ('systems', 'shared')}
        for r in study['roots']:
            role, = r['roles']
            d = r['digit']
            self.assertEqual(r['inputs'], [character_address(ord(d['form']))])
            self.assertIn((role, 0, r['inputs'][0], None), rows['token_parent'])
            self.assertIn((r['glyph'], 0, role, None), rows['token_parent'])
            self.assertIn((r['glyph'], self.entries['language:' + d['locale']]), rows['member_of'])
            self.assertEqual({g for member, g in rows['member_of'] if member == role},
                             {groups[d['system']], groups['decimal-digit']})

    def test_collisions_and_duplicate_forms(self):
        rows = tables()
        study = dict(roots=[], additions=[])
        with self.assertRaisesRegex(ValueError, 'Repeated presentation'):
            extend(rows, study, self.entries, self.digits[:1] * 2, 'uses')
        occupied, _ = extend(rows, study, self.entries, self.digits[:1], 'one')
        with self.assertRaisesRegex(ValueError, 'collision'):
            extend(occupied, study, self.entries, self.digits[1:2], 'uses')
