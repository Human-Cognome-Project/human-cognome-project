import {selectionPaths, shortId} from './review-model.mjs';

const $ = id => document.getElementById(id);
function element(tag, text, className) {
  const node = document.createElement(tag);
  if (text) node.textContent = text;
  if (className) node.className = className;
  return node;
}
function button(label, act) {
  const b = element('button', label);
  b.type = 'button';
  b.addEventListener('click', act);
  return b;
}

export function occurrenceName(object) {
  return `${object.label || 'Unlabelled'} · #${shortId(object.id)}`;
}

export function fieldName(capture, field) {
  const label = [...field.members.keys()].map(id => capture.occurrences.get(id)?.label)
    .find(name => name && /^\p{L}$/u.test(name));
  const name = field.definitionLevel === 2 && label ? `Glyph ${label}` : field.label;
  return `${name} · field ${field.comparison}`;
}

function occurrenceEntry(object, actions) {
  const entry = element('div', occurrenceName(object), 'review-entry');
  entry.dataset.occurrence = object.id;
  entry.append(element('small', `LoD ${object.level} · ${object.pinned ? 'Pinned organizer · ' : ''}${object.exposed ? 'Exposed' : 'Folded'}`));
  if (object.parent) entry.append(element('small', `Component ${object.parent.ordinal} · exact share ${object.parent.exact_share}`));
  if (object.exposed) {
    const row = element('div', null, 'row');
    row.append(button('Go to space', () => actions.goTo({kind: 'occurrence', id: object.id})));
    entry.append(row);
  }
  return entry;
}

function disclosure(label, populate) {
  const details = element('details');
  details.append(element('summary', label));
  details.addEventListener('toggle', () => {
    if (details.open && details.childElementCount === 1) details.append(populate());
  });
  return details;
}

function contents(capture, id, actions, ancestors = new Set([id])) {
  const group = element('div', null, 'children');
  const children = [...(capture.children.get(id) ?? [])].filter(child => !ancestors.has(child));
  if (!children.length) return element('p', capture.fullInventory
    ? 'No further contents in the study.' : 'Further contents unavailable in this capture.', 'muted');
  for (const child of children) {
    const entry = occurrenceEntry(capture.occurrences.get(child), actions);
    const next = new Set([...ancestors, child]);
    if ([...(capture.children.get(child) ?? [])].some(value => !next.has(value)))
      entry.append(disclosure('Inspect contents', () => contents(capture, child, actions, next)));
    group.append(entry);
  }
  return group;
}

function definitions(capture, id, actions, ancestors = new Set([id])) {
  const group = element('div', null, 'children');
  for (const child of capture.components.get(id) ?? []) {
    if (ancestors.has(child)) continue;
    const object = capture.occurrences.get(child);
    const entry = occurrenceEntry(object, actions);
    entry.append(element('small', object.definition));
    if (capture.components.has(child))
      entry.append(disclosure('Internal definitions', () => definitions(capture, child, actions, new Set([...ancestors, child]))));
    group.append(entry);
  }
  return group;
}

function fieldEntry(capture, field, selected, actions) {
  const entry = element('div', null, 'review-entry');
  const toggle = button(fieldName(capture, field), () => actions.toggleField(field.comparison));
  toggle.dataset.field = field.comparison;
  toggle.setAttribute('aria-pressed', String(actions.highlighted(field.comparison)));
  entry.append(toggle);
  if (selected) entry.append(element('small', selected));
  const organizer = capture.occurrences.get(field.organizer);
  entry.append(element('small', organizer ? `Organizer ${occurrenceName(organizer)}` : 'No dedicated organizer reported'));
  if (field.position) entry.append(button('Go to centre', () => actions.goTo({kind: 'field', id: field.comparison})));
  else entry.append(element('small', 'Centre unavailable'));
  return entry;
}

export function reviewSelection(capture, flags, inspectedId, actions) {
  const inspected = capture.occurrences.get(inspectedId) ?? flags.get(inspectedId);
  const ids = [...flags.keys()].filter(id => capture.occurrences.has(id));
  if (!ids.length && capture.occurrences.has(inspectedId)) ids.push(inspectedId);
  $('selection-count').textContent = flags.size ? `${flags.size} selected` : 'Choose an occurrence.';
  $('inspection-name').textContent = inspected ? `Inspecting ${occurrenceName(inspected)}` : '';
  $('inspection-name').hidden = !inspected;
  $('selection-review').hidden = !ids.length;
  for (const name of ['selected-set', 'available-fields', 'meta-stack', 'object-stack', 'contents'])
    $(name).replaceChildren();
  for (const [id, object] of flags) {
    const entry = element('div', null, 'review-entry');
    const inspect = button(occurrenceName(object), () => actions.inspectOccurrence(id));
    inspect.title = id;
    inspect.setAttribute('aria-pressed', String(id === inspectedId));
    const remove = button(`Remove ${occurrenceName(object)}`, () => actions.toggleOccurrence(id));
    if (!capture.particles.has(id)) entry.append(element('small', 'Pose unavailable at this tick'));
    entry.append(inspect, remove);
    $('selected-set').append(entry);
  }
  if (!ids.length) return;
  const {meta, fields, objects} = selectionPaths(capture, ids);
  const relation = selected => flags.size < 2 ? '' : selected.size === flags.size
    ? `Shared by all ${flags.size}` : `For ${[...selected].map(id => '#' + shortId(id)).join(', ')}`;
  for (const id of ids) {
    const object = capture.occurrences.get(id);
    const branch = occurrenceEntry(object, actions);
    branch.append(contents(capture, id, actions));
    $('contents').append(branch);
  }
  for (const group of objects) {
    const stack = element('div', null, 'review-entry');
    stack.append(element('small', group.length > 1 ? `Shared definition path · ${group.length} occurrences` : 'Definition path'));
    for (const path of group) {
      const branch = element('div', null, 'children');
      for (const object of path) {
        const entry = occurrenceEntry(object, actions);
        entry.append(element('small', object.definition));
        const siblings = [...(capture.components.get(object.parent?.id) ?? [])].filter(id => id !== object.id);
        if (siblings.length) entry.append(disclosure(`${siblings.length} siblings at LoD ${object.level}`, () => {
          const list = element('div', null, 'children');
          for (const sibling of siblings) list.append(occurrenceEntry(capture.occurrences.get(sibling), actions));
          return list;
        }));
        if (object === path.at(-1) && capture.components.has(object.id))
          entry.append(disclosure('Internal definitions', () => definitions(capture, object.id, actions)));
        branch.append(entry);
      }
      stack.append(branch);
    }
    $('object-stack').append(stack);
  }
  for (const item of meta) {
    const context = relation(item.selected);
    const entry = item.field ? fieldEntry(capture, item.field, context, actions) : occurrenceEntry(item.object, actions);
    if (!item.field && context) entry.append(element('small', context));
    $('meta-stack').append(entry);
  }
  if (!meta.length) $('meta-stack').append(element('p', 'No coarser organizer in this capture.', 'muted'));
  fields.sort((a, b) => Number(b.field.definitionLevel === 2) - Number(a.field.definitionLevel === 2));
  for (const {field, selected} of fields) $('available-fields').append(fieldEntry(capture, field, relation(selected), actions));
  if (!fields.length) $('available-fields').append(element('p', capture.participationAvailable
    ? 'No field membership reported.' : 'Membership unavailable in this capture.', 'muted'));
}

export function reviewHits(capture, root, requestedPath, flags, choose, open) {
  const path = [];
  let node = root;
  for (const id of requestedPath) {
    if (!node.children.has(id)) break;
    path.push(id);
    node = node.children.get(id);
  }
  const total = root.ids.size, count = node.ids.size;
  const names = path.map(id => occurrenceName(capture.occurrences.get(id)));
  $('hit-picker').hidden = !total;
  $('hit-count').textContent = path.length
    ? `${count.toLocaleString()} of ${total.toLocaleString()} hits`
    : `${total.toLocaleString()} ${total === 1 ? 'mark' : 'stacked marks'} under pointer`;
  $('hit-path').hidden = !path.length;
  $('hit-path').textContent = names.join(' / ');
  const choices = $('hit-choices');
  const key = JSON.stringify(path), scroll = choices.dataset.path === key ? choices.scrollTop : 0;
  choices.dataset.path = key;
  choices.replaceChildren();
  if (path.length) choices.append(button('Up one organizer', () => open(path.slice(0, -1))));
  if (count > 1) choices.append(button(`Select ${count.toLocaleString()} hits`, () => choose([...node.ids])));
  function hit(id) {
    const choice = button(occurrenceName(capture.occurrences.get(id)), () => choose([id]));
    choice.dataset.hit = id;
    choice.setAttribute('aria-pressed', String(flags.has(id)));
    choices.append(choice);
  }
  if (node.hit) hit(path.at(-1));
  for (const [id, child] of node.children) {
    if (!child.children.size) {
      hit(id);
      continue;
    }
    const organizer = capture.occurrences.get(id);
    const choice = button(occurrenceName(organizer), () => open([...path, id]));
    choice.dataset.hitBranch = id;
    choice.append(element('small', `${child.ids.size.toLocaleString()} ${child.ids.size === 1 ? 'hit' : 'hits'} · LoD ${organizer.level}`));
    choices.append(choice);
  }
  choices.scrollTop = scroll;
  return path;
}

function formatPoint(point) {
  return point.map(value => value.toPrecision(7)).join(', ');
}

export function reviewEffects(capture, effects, actions) {
  const {fields, unavailableFields, overlaps, threshold, tails, tailEnabled, local} = effects;
  const coefficient = capture.coefficient;
  $('stream-law').textContent = coefficient > 0
    ? `Individual inverse-square stream · r = √(kM/T) · k = ${coefficient}`
    : 'Stream coefficient unavailable in this capture.';
  $('threshold').disabled = !(coefficient > 0);
  $('threshold').setAttribute('aria-invalid', String(!(threshold > 0) || !Number.isFinite(threshold)));
  $('frame-auras').disabled = !fields.some(f => f.radius !== null);
  $('overlaps').textContent = overlaps.length ? overlaps.map(({ids, kind}) =>
    `${ids.join(' & ')} · ${{lens: '3D overlap', contained: '3D overlap (contained)', touching: 'Touching', separate: 'Separate in 3D'}[kind]}`).join(' · ') : '';
  if (local && fields.length) $('overlaps').textContent = 'Use Frame auras to compare field centres in study space.';
  for (const toggle of $('review').querySelectorAll('[data-field]'))
    toggle.setAttribute('aria-pressed', String(actions.highlighted(toggle.dataset.field)));
  $('active-fields').replaceChildren();
  if (!fields.length && !unavailableFields.length)
    $('active-fields').append(element('p', 'Choose a membership field to highlight its participants.', 'muted'));
  for (const {id, colour, label} of unavailableFields) {
    const entry = element('div', label, 'review-entry');
    entry.style.setProperty('--entry-accent', colour);
    entry.append(element('small', 'Field unavailable at this tick'),
      button('Remove highlight', () => actions.toggleField(id)));
    $('active-fields').append(entry);
  }
  for (const {field, colour, radius, representable} of fields) {
    const entry = element('div', null, 'review-entry');
    entry.dataset.activeField = field.comparison;
    entry.style.setProperty('--entry-accent', colour);
    entry.append(element('strong', fieldName(capture, field)));
    const row = element('div', null, 'row');
    if (field.position) row.append(button('Go to centre', () => actions.goTo({kind: 'field', id: field.comparison})));
    row.append(button('Remove highlight', () => actions.toggleField(field.comparison)));
    entry.append(row);
    entry.append(element('small', `Source mass ${field.mass ?? 'unavailable'} · ${field.members.size} participants`));
    if (field.position) entry.append(element('small', `◆ Inclusive barycentre ${formatPoint(field.position)}`));
    entry.append(element('small', radius === null ? 'Aura radius unavailable' :
      `Aura radius ${radius.toExponential(5)} base units${representable || local ? '' : ' · use Frame auras'}`));
    const members = element('ol', null, 'review-members');
    for (const [id, shares] of field.members) {
      const membership = fields.filter(other => other.field.members.has(id)).length;
      const li = element('li', occurrenceName(capture.occurrences.get(id)));
      li.title = id;
      li.dataset.member = id;
      li.append(element('small', shares.map(s => `Ordinal ${s.ordinal} · exact share ${s.exact} · fraction ${s.fraction}`).join(' / ')));
      if (membership > 1) li.append(element('small', `Shared across ${membership} highlights`));
      members.append(li);
    }
    if (field.members.size) entry.append(members);
    $('active-fields').append(entry);
  }
  $('tail-status').replaceChildren();
  if (!tailEnabled) return;
  if (!tails.length) $('tail-status').append(element('p', 'Choose occurrences or highlight a field.'));
  for (const {label, result} of tails) {
    let status = `${label} · Pose unavailable in this frame`;
    if (result) {
      const {tick, recorded, estimate} = result;
      status = recorded.length ? `${label} · ${recorded.length + 1} recorded poses`
        : `${label} · Start at tick ${tick}`;
      if (estimate) status += ` · Estimate from tick ${estimate.previousTick} · ${estimate.elapsed} ticks between samples`;
    }
    $('tail-status').append(element('p', status));
  }
}
