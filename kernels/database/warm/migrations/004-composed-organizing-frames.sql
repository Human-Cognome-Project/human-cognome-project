-- Apply after 003 to an explicitly selected Warm database.
\set ON_ERROR_STOP on
BEGIN;
SET LOCAL lock_timeout = '5s';
LOCK TABLE warm_toolbox.bundle_revision IN ACCESS EXCLUSIVE MODE;
SELECT count(*)=1 AND min(version) IN (3,4) AS supported_schema,
       count(*)=1 AND min(version)=3 AS upgrade_needed
  FROM warm_toolbox.recipe_schema \gset
\if :supported_schema
\else
DO $$ BEGIN RAISE EXCEPTION 'Warm recipe schema 003 is required before 004.'; END $$;
\endif
\if :upgrade_needed
CREATE TABLE warm_toolbox.bundle_frame_v3 (
 selection uuid NOT NULL, bundle_revision uuid NOT NULL,
 recipe_version integer NOT NULL DEFAULT 3 CHECK(recipe_version=3),
 entry numeric(20,0) NOT NULL,
 parent_entry numeric(20,0),
 exact_mass bigint NOT NULL CHECK(exact_mass>0),
 PRIMARY KEY(selection,bundle_revision,entry),
 FOREIGN KEY(selection,bundle_revision,recipe_version)
   REFERENCES warm_toolbox.bundle_revision(selection,revision,recipe_version),
 FOREIGN KEY(selection,bundle_revision,entry)
   REFERENCES warm_toolbox.bundle_selection_v2(selection,bundle_revision,entry),
 FOREIGN KEY(selection,bundle_revision,parent_entry)
   REFERENCES warm_toolbox.bundle_frame_v3(selection,bundle_revision,entry)
   DEFERRABLE INITIALLY DEFERRED,
 CHECK(parent_entry IS DISTINCT FROM entry)
);
REVOKE ALL ON warm_toolbox.bundle_frame_v3 FROM PUBLIC;
ALTER TABLE warm_toolbox.recipe_schema
 DROP CONSTRAINT recipe_schema_version_check,
 ADD CONSTRAINT recipe_schema_version_check CHECK(version IN (2,3,4));
UPDATE warm_toolbox.recipe_schema SET version=4 WHERE singleton;
\endif
COMMIT;
