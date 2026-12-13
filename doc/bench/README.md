# Measuring how deep the rules check

Phase 0 of the deeper analysis: before the analysis changes, every rule gets numbers
for recall (how many real violations it finds) and precision (how many of its
findings are right). Three sources, all repeatable:

| source | tool | result |
|---|---|---|
| catalogue variants | `CATALOG_STATS=FILE tests/run_catalog.sh`, then `tools/recall_table.sh FILE` | [catalog_recall.md](catalog_recall.md) |
| NIST Juliet C/C++ 1.3 | `tools/run_juliet.sh WORK_DIR [MAX_CASES_PER_CWE]` | [juliet.md](juliet.md) |
| clang-tidy and the Clang Static Analyzer | `tools/run_recall.sh WORK_DIR` | [tidy_comparison.md](tidy_comparison.md) |

## Catalogue variants

The examples of the rules in Pymann/coding-rules are variant matrices (its
`catalog/FORMAT.md`, "Variant matrices"): per rule 12 to 20 files along fixed axes
(control flow, call path, data path, notation, near misses), written from the rule
texts without looking at the implementation. A variant Oculus does not find yet stays
in the examples; its location goes into `tests/catalog/<id>/<lang>/expected_missing.txt`.
A finding Oculus gives where the example has none goes into `known_false.txt`.

- `tests/run_catalog.sh` passes a case when Oculus gives exactly expected minus missing
  plus known false. A gap that closes fails the case until its line is removed, so the
  lists stay current and are the work list of the per-rule work.
- `CATALOG_RECORD=1` writes both lists from the current findings (for new or changed
  examples; review the result before committing). `CATALOG_ONLY="0422 0447"` limits
  the run to some rules.
- A missing finding is a gap of Oculus or a wrong example; when the per-rule work finds a
  wrong example, the example is fixed in coding-rules.

## Juliet

The suite is public domain (NIST, CC0 outside the United States); it is cloned at a
pinned commit of a GitHub mirror into the work directory and never committed.
`tools/juliet_map.tsv` maps CWE classes to OC rules. Each sampled test case is scanned
twice, with `-DOMITGOOD` (only the flawed code) and `-DOMITBAD` (only the fixed code):
a finding of a mapped rule in one of its files counts as found in the first run and as
false in the second. The sample takes every k-th test case in name order, so all flow
variants and data types are in it.

## clang-tidy and the Clang Static Analyzer

`tools/tidy_map.tsv` maps OC rules to the clang-tidy checks (`clang-analyzer-*` for the
analyzer, alpha checks allowed) that look for the same defect. The comparison runs on
the catalogue variants and counts per file, because the tools report different lines
for the same defect. `WORK_DIR/differences.txt` lists the files only one tool finds:
the variants clang-tidy finds and Oculus does not are the first candidates of the
per-rule work.
