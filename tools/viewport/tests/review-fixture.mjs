const study = '7a091ab5-b314-4a54-be9a-322b11894050';
const id = n => study + '/' + n;
const record = n => ({context: '1', incarnation: String(n+1), address: n, record: n});

export function reviewFixture() {
  const captures = [0, 2, 8].map(tick => {
    const x = tick / 2;
    const particles = [
      {label: 'З', definition: 'letter', position: [x, 0, 0], binding: 3},
      {label: 'З', definition: 'letter', position: [x, 0, 0], binding: 3},
      {label: 'Organizer', definition: 'organizer', position: [x - 2, 0, 0], binding: 3}
    ].map((p, slot) => ({...p, id: id(slot), slot, level: p.binding, radius: 0.12,
      mass: 4, exact_mass: '4', exposure: 'aggregate', aggregate: id(slot)}));
    const observation = {
      schema: 'hcp-study-snapshot', version: 1,
      capture: {study, session: study, generation: study, tick: String(tick),
        phase: tick ? 'post_tick' : 'published_seeded', label: 'Review fixture'},
      frame: {coordinates: 'reference_local', units: 'operative_model_units', reference: [0, 0, 0],
        camera_target: [0, 0, 0], target_kind: 'legacy_origin', focal_fields: []},
      bindings: [0, 1, 2, 3].map(n => ({id: n, level: n, units: 2 ** n, parent: n - 1, role: n ? 'primary_step' : 'root'})),
      particles, source: {kind: 'synthetic', catalogue_selection: 'selection', catalogue_revision: 'revision',
        parameters: {centroid_streams: true, centroid_stream_strength: 1}},
      numerics: {profile: 'trial_f64', storage_bits: 64, body_fraction_bits: 52, field_fraction_bits: 52},
      execution: {backend: 'native_cpu', mode: 'installed_hierarchy', completed_tick: String(tick),
        prepared_generation: '1', body_records: particles.map(p => record(p.slot)),
        comparisons: [50, 60].map(n => ({comparison: String(n), field: record(n), level: 3,
          calculation_bits: 64, storage_bits: 64, fraction_bits: 52}))}
    };
    const live_fields = [
      {comparison: '50', record: 50, object: 'glyph', level_node: 3, mass: 8, position: [x, 0, 0]},
      {comparison: '60', record: 60, object: 'organizer', organizer: id(2), level_node: 3, mass: 8, position: [x - 1, 0, 0]}
    ];
    const participation = [[50, 0], [50, 1], [60, 0], [60, 2]].map(([field_record, n]) =>
      ({field_record, occurrence: id(n), ordinal: 0, exact_count: '4', share: 1}));
    const connectors = [0, 1].map(n => ({id: id(n), parent: id(2), offset: [2, 0, 0]}));
    return {observation, generation: 1, completed_tick: tick, live_fields, participation, inspection: {connectors}};
  });
  const occurrences = captures[0].observation.particles.map(p =>
    ({id: p.id, definition: p.definition, level_node: p.binding, revision: 'r', exact_mass: '4'}));
  for (const n of [0, 1]) {
    occurrences[n].organizer = id(2);
    occurrences.push({id: id(n + '/0'), definition: 'glyph', label: 'D097', revision: 'r', level_node: 2,
      exact_mass: '4', parent: {id: id(n), ordinal: 0, exact_share: '4'}});
  }
  occurrences[2].pinned = true;
  return {schema: 'hcp.viewport.review', version: 1, tick_offset: '19785',
    inventory: {provenance: {study, selection: 'selection', revision: 'revision'}, occurrences}, captures};
}
