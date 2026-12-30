-- Isolated bulk validation only. Compare every local construction edge
-- with the materialized return list, excluding the separate 02 links.
BEGIN READ ONLY;
SET LOCAL work_mem = '96MB';
DO $$
DECLARE
    positions bigint;
    gaps bigint;
    pairs bigint;
    errors bigint;
BEGIN
WITH ordered AS (
    SELECT token_id, count(*) AS slots, min(ordinal) AS first, max(ordinal) AS last
    FROM public.token_parent GROUP BY token_id
)
SELECT sum(slots) AS slots, count(*) FILTER (WHERE first <> 0 OR last <> slots - 1) AS gaps
INTO positions, gaps FROM ordered;
RAISE NOTICE 'Core positions % ordinal gaps %', positions, gaps;
IF gaps <> 0 THEN RAISE EXCEPTION 'Non-contiguous ordinals'; END IF;

WITH direct AS (
    SELECT parent_token_id AS part, token_id AS whole
    FROM public.token_parent GROUP BY parent_token_id, token_id
), inverse AS (
    SELECT token_id AS part, child_token_id AS whole
    FROM public.token_child WHERE child_token_id[1] = '00'
)
SELECT count(*) AS pairs, count(*) FILTER (
    WHERE direct.part IS NULL OR inverse.part IS NULL) AS errors
INTO pairs, errors FROM direct FULL JOIN inverse USING (part, whole);
RAISE NOTICE 'Core distinct pairs % missing or extra %', pairs, errors;
IF errors <> 0 THEN RAISE EXCEPTION 'Non-reciprocal Core pair'; END IF;
END $$;
COMMIT;
