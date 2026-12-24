-- Read-only footprint in the dedicated comparison database. One revision
-- per selection here. Excludes indexes, dead rows and page overhead.
WITH roster AS (
  SELECT selection, count(*) AS entries, sum(exposure) AS parts
  FROM warm_toolbox.bundle_selection_v2 GROUP BY selection
), items AS (
  SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_revision t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_head t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_definition t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_sphere t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_node t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_node_units_v3 t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_occurrence_v2 t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_selection_v2 t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_part_v2 t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_contact_v2 t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_focus_v2 t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_child t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_member_of t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.bundle_members t
  UNION ALL SELECT selection, pg_column_size(t) AS bytes FROM warm_toolbox.epoch_use t
), totals AS (
  SELECT selection, count(*) AS records, sum(bytes) AS bytes
  FROM items GROUP BY selection
)
SELECT entries, parts, records, bytes, count(*) AS publications
FROM roster JOIN totals USING (selection)
GROUP BY entries, parts, records, bytes ORDER BY entries;
