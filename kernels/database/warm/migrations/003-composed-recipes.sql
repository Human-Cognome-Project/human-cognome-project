-- Apply after 002 to the explicitly chosen warm database.
\set ON_ERROR_STOP on
BEGIN;
SET LOCAL lock_timeout = '5s';
LOCK TABLE warm_toolbox.bundle_revision IN ACCESS EXCLUSIVE MODE;
SELECT to_regclass('warm_toolbox.recipe_schema') IS NOT NULL AS has_marker \gset
\if :has_marker
\else
DO $$ BEGIN RAISE EXCEPTION 'Warm recipe schema migration 002 is required before 003.'; END $$;
\endif
SELECT count(*)=1 AND min(version) IN (2,3,4) AS supported_schema,
       count(*)=1 AND min(version)=2 AS upgrade_needed
  FROM warm_toolbox.recipe_schema \gset
\if :supported_schema
\else
DO $$ BEGIN RAISE EXCEPTION 'Unsupported warm recipe schema; migration refused.'; END $$;
\endif
\if :upgrade_needed
ALTER TABLE warm_toolbox.bundle_revision
 DROP CONSTRAINT bundle_revision_recipe_version_check,
 ADD CONSTRAINT bundle_revision_recipe_version_check CHECK(recipe_version IN (1,2,3));
ALTER TABLE warm_toolbox.bundle_occurrence_v2
 DROP CONSTRAINT bundle_occurrence_v2_recipe_version_check,
 DROP CONSTRAINT bundle_occurrence_v2_path_check,
 ADD CONSTRAINT bundle_occurrence_v2_recipe_version_check CHECK(recipe_version IN (2,3)),
 ADD CONSTRAINT bundle_occurrence_v2_path_check CHECK(
   CASE WHEN recipe_version=2 THEN cardinality(path) IN (0,2)
        ELSE cardinality(path)=0 OR
             (array_ndims(path)=1 AND array_lower(path,1)=1 AND
              array_position(path,NULL) IS NULL AND
              0 <= ALL(path) AND 4294967295 >= ALL(path)) END
 );
ALTER TABLE warm_toolbox.bundle_focus_v2
 DROP CONSTRAINT bundle_focus_v2_recipe_version_check,
 ADD CONSTRAINT bundle_focus_v2_recipe_version_check CHECK(recipe_version IN (2,3));

CREATE TABLE warm_toolbox.bundle_node_units_v3 (
 selection uuid NOT NULL, bundle_revision uuid NOT NULL, node integer NOT NULL,
 recipe_version integer NOT NULL DEFAULT 3 CHECK(recipe_version=3),
 units double precision NOT NULL CHECK(units>0 AND units<'Infinity'::double precision),
 PRIMARY KEY(selection,bundle_revision,node),
 FOREIGN KEY(selection,bundle_revision,node)
   REFERENCES warm_toolbox.bundle_node(selection,bundle_revision,node),
 FOREIGN KEY(selection,bundle_revision,recipe_version)
   REFERENCES warm_toolbox.bundle_revision(selection,revision,recipe_version)
);
REVOKE ALL ON warm_toolbox.bundle_node_units_v3 FROM PUBLIC;
ALTER TABLE warm_toolbox.recipe_schema
 DROP CONSTRAINT recipe_schema_version_check,
 ADD CONSTRAINT recipe_schema_version_check CHECK(version IN (2,3));
UPDATE warm_toolbox.recipe_schema SET version=3 WHERE singleton;
\endif
COMMIT;
