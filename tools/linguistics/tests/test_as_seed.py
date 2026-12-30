"""Reconstruct the two isolated deltas without PostgreSQL or a runtime."""
from collections import Counter
from copy import deepcopy
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from as_coverage import Extension, audit, extend
from as_links import check_links, walk, wire
from as_seed import HERE, correct, registry
from check_as import scalar_classes, verify_memberships
from cldr import Cldr, ROLES
from decimal_seed import defaults, extend as decimal, role_map
from function_seed import SEED, baseline, candidate, load, validate
from icu import Icu
from manifest import generate
from sources import Sources, sha256
from unicode_values import UnicodeData
from validate_core import expected_definitions


class SharedRoles(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        sources = Sources()
        locales = load(HERE / 'bootstrap-locales.json')['locales']
        manifest, _ = generate(sources, Cldr(sources.cldr_files()), Icu(sources),
                               UnicodeData(sources), locales, ROLES, load(HERE / 'bootstrap-groups.json'))
        ledger = load(SEED / 'letter-seed-ledger.json')
        cls.evidence = audit()
        cls.pins = expected_definitions(dict(manifest, source_values=manifest['source_values']
                                             + cls.evidence['uses']))
        base = baseline(manifest, ledger, cls.pins)
        rows, study = candidate(base, {v['key']: v for v in manifest['values']}, manifest, ledger['entries'])
        for stage, extra in [('uses', defaults(cls.evidence['numbering'])), ('systems', []), ('shared', [])]:
            rows, study = decimal(rows, study, ledger['entries'], extra, stage)
        cls.rows, cls.study = rows, study
        cls.ids = registry(study)
        cls.fixed, cls.report = correct(rows, study, cls.ids)
        cls.lines = (HERE / 'as-extension.tsv').read_text().splitlines()
        ledger = Extension(cls.lines)
        cls.covered, cls.full = extend(cls.fixed, cls.report, cls.ids, cls.evidence, ledger)
        if ledger.lines() != cls.lines:
            raise ValueError('Unregistered extension')
        validate(cls.fixed, cls.pins)
        validate(cls.covered, cls.pins)

    def test_pinned_assignments(self):
        # A different survivor or a slot swap requires an explicit review.
        self.assertEqual(sha256((HERE / 'as-registry.tsv').read_bytes()),
                         '3033b67b2691bcbacaec37c7abb3b2ec4269225f0ba43f4699d62c6fe8693d2e')
        self.assertEqual(sha256((HERE / 'as-extension.tsv').read_bytes()),
                         'bfc28a0158ecc04e7d7cbe9cb1f15ca3626c2d9e5fdbcb972652a20665cc15e4')
        with self.assertRaisesRegex(ValueError, 'missing extension ID'):
            Extension(self.lines[1:])
        with self.assertRaisesRegex(ValueError, 'Repeated extension key'):
            Extension(self.lines + self.lines[:1])

    def test_persistent_identities(self):
        self.assertEqual(len(self.ids), 937)
        old = deepcopy(self.study)
        old['roots'].reverse()
        old['additions'].reverse()
        rows, report = correct(self.rows, old, registry(old))
        self.assertEqual(self.fixed, rows)
        self.assertEqual(role_map(self.report), role_map(report))
        old['roots'][0]['inputs'] = ['changed']
        with self.assertRaisesRegex(ValueError, 'directory'):
            registry(old)
        reserved = {a for ids in self.ids.values() for a in ids[1:]}
        self.assertEqual(len(reserved), 1973)
        for values in self.covered.values():
            self.assertFalse(any(reserved.intersection(row) for row in values))
        self.assertEqual([(r['glyph'], r['inputs'], r['mass']) for r in self.study['roots']],
                         [(r['glyph'], r['inputs'], r['mass']) for r in self.report['roots']])

    def test_append(self):
        ledger = Extension(reversed(self.lines))
        # A synthetic earlier-sorting observation exercises assignment only.
        extra = dict(locale='ar', form='!', purpose='test', categories=['Po'], section='test')
        more = dict(uses=[extra, *reversed(self.evidence['uses'])])
        rows, study = extend(self.fixed, self.report, self.ids, more, ledger)
        validate(rows, self.pins)
        self.assertLess(role_map(self.full).items(), role_map(study).items())
        self.assertEqual(ledger.lines()[:len(self.lines)], self.lines[::-1])
        self.assertEqual([r['glyph'] for r in self.full['roots']], [r['glyph'] for r in study['roots']])

    def test_locked_inventory(self):
        records = self.evidence['uses']
        counts = Counter(r['section'] for r in records)
        self.assertEqual([counts[k] for k in ('punctuation', 'punctuation-auxiliary', 'primary', 'alternate')],
                         [540, 45, 45, 3])
        self.assertEqual(len(self.full['roots']), 3165)
        self.assertEqual(len(self.full['choices']), 377)
        self.assertEqual(len(role_map(self.full)), 3359)
        self.assertEqual(len({a for a in role_map(self.full).values()}), 1037)
        self.assertEqual({r['purpose'] for r in records if r['locale'] == 'en' and r['form'] == '$'},
                         {'currency:USD'})
        self.assertTrue(any(r.get('expression') == '×۱۰^' and r['form'] == '^' and r['ordinal'] == 3
                            and r['purpose'] == 'component:exponential' for r in records))
        self.assertTrue(any(r['form'] == 'CH' and r['locale'] == 'cs' for r in self.evidence['deferred']))
        self.assertTrue(any(r['form'] == '\u202f' and r['reason'] == 'group' for r in self.evidence['deferred']))

    def test_scalar_memberships(self):
        classes = scalar_classes(self.full, self.covered)
        number = self.full['classes']['N']
        decimal = next(a[-1] for a in self.full['additions'] if a[:2] == ['shared', 'decimal-digit'])
        roots = {r['key']: r for r in self.full['roots']}
        previous = set(role_map(self.report).values())
        for suffix, reused, digit in [('en:0037', True, True), ('fa:06F7', True, True),
                                      ('ar:0667', False, True), ('fr:00B2', False, False),
                                      ('fr:00B3', False, False)]:
            root = roots['linguistics:' + suffix]
            self.assertEqual(classes[root['key']], number)
            for role in root['roles']:
                self.assertEqual(role in previous, reused)
                self.assertIn((role, number), self.covered['member_of'])
                self.assertIn((number, role), self.covered['members'])
                self.assertEqual((role, decimal) in self.covered['member_of'], digit)
        self.assertEqual(Counter(classes.values())[number], 235)
        self.assertEqual(sum(roots[k]['mass'] for k, g in classes.items() if g == number), 540)
        for key, root in roots.items():
            if len(root['inputs']) > 1:
                self.assertNotIn(key, classes)
        for key in ('linguistics:en:002D', 'linguistics:he:05F4', 'linguistics:de:002C'):
            for role in roots[key]['roles']:
                self.assertIn((role, self.full['classes']['P']), self.covered['member_of'])

    def test_missing_class_links(self):
        role = role_map(self.full)['linguistics:en:0037', 'decimal']
        number = self.full['classes']['N']
        for table, pair in [('member_of', (role, number)), ('members', (number, role))]:
            damaged = dict(self.covered)
            damaged[table] = damaged[table] - {pair}
            with self.assertRaisesRegex(ValueError, table + ' wrong scalar class'):
                scalar_classes(self.full, damaged)

    def test_class_evidence_order(self):
        records = self.evidence['uses']
        rows, study = extend(self.fixed, self.report, self.ids, dict(uses=records[::-1]),
                             Extension(reversed(self.lines)))
        self.assertEqual(rows, self.covered)
        self.assertEqual(study, self.full)
        wrong = dict(records[0], categories=['Lu'])
        with self.assertRaisesRegex(ValueError, 'Conflicting scalar evidence'):
            extend(self.fixed, self.report, self.ids, dict(uses=[wrong, *records]), Extension(self.lines))

    def test_exposed_scalar_read(self):
        group = self.full['classes']['N']
        field = 'membership/test/' + group
        rows = [f'S {field} 0/0 0 2', f'R {field} 0/0 0 0 2 2', f'R {field} 0 0 1 2 2']
        expected = [(0, group, 2)]
        verify_memberships(rows, expected, {group}, {0})
        for damaged in [rows[1:], rows[:-1], rows + rows[:1], rows + [f'S {field} 0 0 2'],
                        rows[:2] + [f'R {field} 0 0 0 2 2'], rows[:2] + [f'R {field} 0 0 1 1 1']]:
            with self.assertRaisesRegex(ValueError, 'membership row'):
                verify_memberships(damaged, expected, {group}, {0})

    def test_continuations(self):
        for rows, report, count, choices in [(self.fixed, self.report, 2944, 5),
                                              (self.covered, self.full, 3393, 377)]:
            actual = wire(rows, report)
            self.assertEqual(len(actual['trial_as_input']), choices)
            self.assertEqual(check_links(actual, report, self.pins), count)
            glyph, role = next(iter(actual['trial_as_input']))
            with self.assertRaisesRegex(ValueError, 'Missing continuation'):
                check_links(dict(actual, token_child=actual['token_child'] - {(role, glyph)}),
                            report, self.pins)
            with self.assertRaisesRegex(ValueError, 'alternative directory'):
                check_links(dict(actual, trial_as_input=actual['trial_as_input'] - {(glyph, role)}),
                            report, self.pins)
            with self.assertRaisesRegex(ValueError, 'Additive alternatives'):
                check_links(dict(actual, token_parent=actual['token_parent'] | {(glyph, 0, role, None)}),
                            report, self.pins)

    def test_first_stop(self):
        children = {'a': {'b'}, 'b': {'c'}, 'c': set()}
        self.assertEqual(walk(children, 'a', ['b', 'c']), ('c', 2))
        self.assertEqual(walk(children, 'b', ['a', 'c']), ('b', 0))
        self.assertEqual(walk(children, 'a', ['b', 'a', 'c']), ('b', 1))
        self.assertEqual(walk(children, 'c', ['b']), ('c', 0))
        with self.assertRaises(KeyError):
            walk(children, 'unknown', ['b'])

    def test_roles_and_repeats(self):
        roots = {r['key']: r for r in self.full['roots']}
        roles = role_map(self.full)
        self.assertEqual(roots['linguistics:en:0041']['roles'], ['02.ZZ.ZZ.00.3N'])
        for a, b in [('en:0041', 'fr:0041'), ('en:0037', 'fr:0037'), ('fa:06F7', 'ur:06F7')]:
            self.assertEqual(roots['linguistics:' + a]['roles'], roots['linguistics:' + b]['roles'])
        en, de = 'linguistics:en:002C', 'linguistics:de:002C'
        self.assertEqual(roles[en, 'punctuation:en'], roles[de, 'punctuation:de'])
        self.assertEqual(len({roles[en, 'group'], roles[de, 'decimal'], roles[en, 'punctuation:en']}), 3)
        self.assertNotEqual(roots['linguistics:en:002D']['inputs'], roots['linguistics:en:2212']['inputs'])
        self.assertNotEqual(roots['linguistics:he:05F4']['inputs'], roots['linguistics:he:0022']['inputs'])
        for e in self.full['examples']:
            for name, parts in [('all', e['uses']), ('changed', [e['uses'][1], *e['uses'][1:]])]:
                self.assertEqual(sorted((i, b) for a, i, b, _ in self.covered['token_parent'] if a == e[name]),
                                 list(enumerate(parts)))
        for r in self.full['roots']:
            if len(r['roles']) > 1:
                self.assertFalse(any(a == r['glyph'] for a, *_ in self.covered['token_parent']))
