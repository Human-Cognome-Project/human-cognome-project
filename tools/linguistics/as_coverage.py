"""Locked CLDR observations for the isolated AS extension."""
from collections import defaultdict
from copy import deepcopy
import xml.etree.ElementTree as ET

from as_seed import HERE
from cldr import Cldr, field_path, render
from decimal_seed import observations, role_map
from function_seed import check, construct, join, load, SEED
from icu import Icu
from manifest import component_key
from sources import Sources
from unicode_values import character_address, pair, UnicodeData

SETS = ('punctuation', 'punctuation-auxiliary', 'punctuation-person',
        'numbers', 'numbers-auxiliary', 'index')
DELIMITERS = ('quotationStart', 'quotationEnd', 'alternateQuotationStart', 'alternateQuotationEnd')
SYMBOLS = ('decimal', 'group', 'list', 'percentSign', 'plusSign', 'minusSign', 'approximatelySign',
           'exponential', 'superscriptingExponent', 'perMille', 'infinity', 'nan', 'timeSeparator',
           'currencyDecimal', 'currencyGroup')


def audit():
    sources = Sources()
    files = sources.cldr_files(numbering=True)
    cldr = Cldr(files, numbering=True)
    cldr.sections.add('delimiters')
    locales = load(HERE / 'bootstrap-locales.json')['locales']
    numbers = observations(files, locales)
    ucd = UnicodeData(sources)

    def category(c):
        return ucd.metadata(ord(c))['category']

    def visible(form):
        return ''.join(c for c in form if category(c)[0] not in 'CZ')

    systems = defaultdict(set)
    digit_systems = defaultdict(set)
    for n in ET.fromstring(files['common/supplemental/numberingSystems.xml']).iter('numberingSystem'):
        for c in n.get('digits', ''):
            digit_systems[c].add(n.get('id'))
    evidence, records, deferred = {}, [], []

    def record(locale, form, purpose, source, section, **extra):
        records.append(dict(locale=locale, form=form, purpose=purpose, source=source,
                            section=section, categories=[category(c) for c in form], **extra))

    for r in numbers['observations']:
        system, locale = r['system'], r['locale']
        systems[locale].add(system)
        for i, c in enumerate(r['digits']):
            record(locale, c, 'decimal-digit', r['source']['path'], r['kind'], system=system, ordinal=i)

    def resolve(locale, path):
        item = cldr._resolve(locale, path, set(), [])
        if item:
            source = locale + ':' + render(path)
            evidence[source] = item
            return source, item['pattern']
        return None, None

    patterns = []
    for locale in locales:
        for role in SETS:
            source, pattern = resolve(locale, field_path(role))
            if source:
                patterns.append((locale, role, source, pattern))
    expanded = Icu(sources).batch([('SET', pattern) for *_, pattern in patterns])
    for (locale, role, source, _), forms in zip(patterns, expanded):
        for form in forms:
            if role == 'index' or not visible(form) or (len(form) > 1 and form.startswith('<') and form.endswith('>')):
                deferred.append(dict(locale=locale, form=form, source=source, reason=role))
            elif role.startswith('punctuation'):
                record(locale, form, 'punctuation', source, role)
            elif len(form) == 1 and form in digit_systems:
                attached = digit_systems[form]
                check(len(attached) == 1, 'Ambiguous numeric exemplar ' + form)
                record(locale, form, 'decimal-digit', source, role, system=next(iter(attached)))
            else:
                record(locale, form, 'numeric-exemplar', source, role)

    currencies = []
    for locale in locales:
        for tag in DELIMITERS:
            source, form = resolve(locale, (('delimiters', ()), (tag, ())))
            if form:
                record(locale, form, tag, source, 'delimiter')
        for system in sorted(systems[locale]):
            for tag in SYMBOLS:
                source, raw = resolve(locale, (('numbers', ()), ('symbols', (('numberSystem', system),)),
                                               (tag, ())))
                if raw is None:
                    continue
                form = visible(raw)
                if len(form) == 1 and category(form)[0] in 'PS':
                    record(locale, form, 'minus' if tag == 'minusSign' else tag,
                           source, 'symbol', system=system)
                else:
                    # A component of an expression can be inventoried without
                    # identifying the whole expression as its standalone use.
                    deferred.append(dict(locale=locale, form=raw, source=source, reason=tag))
                    for i, c in enumerate(raw):
                        if category(c)[0] in 'PS':
                            record(locale, c, 'component:' + tag, source, 'symbol',
                                   system=system, expression=raw, ordinal=i)
        # Explicit signs and inherited signs are different coverage questions.
        paths = set()
        origin = locale
        while origin:
            for node in cldr.doc(origin).findall('./numbers/currencies/currency'):
                for symbol in node.findall('symbol'):
                    paths.add((node.get('type'), symbol.get('alt', '')))
            origin = cldr.parent(origin)
        for code, alt in sorted(paths):
            source, raw = resolve(locale, (('numbers', ()), ('currencies', ()),
                ('currency', (('type', code),)), ('symbol', (('alt', alt),) if alt else ())))
            if not raw:
                continue
            local = evidence[source]['source_locale'] == locale
            if local and len(raw) == 1 and category(raw)[0] in 'PS':
                record(locale, raw, 'currency:' + code, source, 'alternate' if alt else 'primary')
            else:
                currencies.append(dict(locale=locale, code=code, alt=alt, source=source,
                                       form=raw, inherited=not local))
    return dict(pin=sources.lock, files=cldr.used, numbering=numbers, sources=evidence,
                uses=records, deferred=deferred, other_currency=currencies)


class Extension:
    """Persist each assignment explicitly. Extension pages start at 01."""
    def __init__(self, lines):
        self.slots = {}
        for line in lines:
            address, *identity = line.split('\t')
            key = tuple(identity)
            check(key not in self.slots, 'Repeated extension key')
            self.slots[key] = address
        expected = {self.address(n) for n in range(len(self.slots))}
        check(set(self.slots.values()) == expected, 'Duplicate or missing extension ID')

    @staticmethod
    def address(n):
        page, slot = divmod(n, 62**2)
        return '02.ZZ.ZZ.' + pair(page + 1) + '.' + pair(slot)

    def reserve(self, key):
        if key not in self.slots:
            self.slots[key] = self.address(len(self.slots))
        return self.slots[key]

    def lines(self):
        return ['\t'.join((address, *key)) for key, address in self.slots.items()]


def extend(before, original, directory, evidence, ledger):
    rows = {name: data.copy() for name, data in before.items()}
    study = deepcopy(original)
    entries = load(SEED / 'letter-seed-ledger.json')['entries']
    roots = {r['key']: r for r in study['roots']}
    occupied = {row[0] for row in rows['token']} | {a for ids in directory.values() for a in ids}
    roles = {sig: ids[0] for sig, ids in directory.items()}
    groups = {(a[0], a[1]): a[-1] for a in study['additions'] if a[0] in ('systems', 'shared')}

    def allocate(identity, mass=None, notation=None):
        address = ledger.reserve(identity)
        check(address not in occupied, 'Occupied extension slot ' + address)
        occupied.add(address)
        rows['token'].add((address, address, notation, mass))
        return address

    def group(kind, name):
        if (kind, name) not in groups:
            token = allocate((kind, name))
            groups[kind, name] = token
            study['additions'].append([kind, name, token])
        return groups[kind, name]

    by_form = defaultdict(list)
    for r in evidence['uses']:
        by_form[r['locale'], r['form']].append(r)
    for (locale, form), observations_for_form in sorted(by_form.items()):
        key = component_key(locale, form)
        language = entries['language:' + locale]
        inputs = tuple(character_address(ord(c)) for c in form)
        mass = 2 * len(form.encode())
        if key not in roots:
            glyph = allocate(('presentation', key), mass, form)
            study['additions'].append(['presentation', key, glyph])
            join(rows, glyph, language)
            roots[key] = dict(key=key, glyph=glyph, language=language, inputs=list(inputs),
                              mass=mass, roles=[])
            study['roots'].append(roots[key])
        root = roots[key]
        glyph = root['glyph']
        check((glyph, language) in rows['member_of'] and root['inputs'] == list(inputs)
              and mass == root['mass'], 'Incompatible presentation ' + key)
        old = root['roles'].copy()
        purposes = {r['purpose'] for r in observations_for_form}
        # The exemplar list supplies no extra operation for a known symbol.
        if any(r['section'] == 'symbol' for r in observations_for_form):
            purposes.discard('numeric-exemplar')
        if 'punctuation' in purposes:
            inventory = entries['punctuation:' + locale]
            if (glyph, inventory) in rows['member_of']:
                # Includes the reviewed three-way English hyphen-minus.
                purposes.remove('punctuation')
            else:
                join(rows, glyph, inventory)
        for purpose in sorted(purposes):
            sig = inputs, purpose
            if sig not in roles:
                role = allocate(('function', ','.join(inputs), purpose), mass)
                roles[sig] = role
                construct(rows, role, inputs)
            role = roles[sig]
            if purpose == 'decimal-digit':
                systems = {r['system'] for r in observations_for_form if r['purpose'] == purpose}
                check(len(systems) == 1, 'Ambiguous digit system')
                join(rows, role, group('systems', systems.pop()))
                join(rows, role, group('shared', 'decimal-digit'))
            if role not in root['roles']:
                root['roles'].append(role)
                study['additions'].append(['function', key, purpose, role])
                join(rows, glyph, role)
        if not old and len(root['roles']) == 1:
            construct(rows, glyph, root['roles'])
        if len(old) == 1 and len(root['roles']) > 1:
            rows['token_parent'].remove((glyph, 0, old[0], None))
            rows['token_child'].remove((old[0], glyph))

    # Classify the completed directory, including reused and alternative
    # definitions. An ordered sequence has no scalar category of its own.
    categories = {key: [m['category'] for m in metadata]
                  for key, metadata in study['provenance'].items()}
    for item in evidence['uses']:
        key = component_key(item['locale'], item['form'])
        check(categories.setdefault(key, item['categories']) == item['categories'],
              'Conflicting scalar evidence ' + key)
    for key, root in roots.items():
        if len(root['inputs']) != 1:
            continue
        check(len(categories.get(key, [])) == 1, 'Missing scalar evidence ' + key)
        category = categories[key][0][0]
        if category not in study['classes']:
            study['classes'][category] = group('category', category)
        for role in root['roles']:
            join(rows, role, study['classes'][category])

    # Mount individual occurrences of all alternatives, including the five
    # prior selected uses. Never select the union as an occurrence.
    existing = {(e['glyph'], role): use for e in study['examples']
                for role, use in zip(e['roles'], e['uses'])}
    choices = []
    for key in sorted(roots):
        root = roots[key]
        if len(root['roles']) < 2:
            continue
        for role in root['roles']:
            use = existing.get((root['glyph'], role))
            if not use:
                use = allocate(('use', key, role), root['mass'])
                construct(rows, use, [role])
                join(rows, use, role)
                join(rows, use, root['language'])
                if role == roles.get((tuple(root['inputs']), 'punctuation')):
                    join(rows, use, entries['punctuation:' + key.split(':')[1]])
                study['additions'].append(['use', role, use])
            choices.append(dict(root, key=key + '/' + role, glyph=use, roles=[role]))
    study['choices'] = choices
    check(role_map(original).items() <= role_map(study).items(), 'Reassigned AS identity')
    return rows, study
