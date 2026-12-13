#!/usr/bin/env bash
# Copies the generated test cases of the given rule ids from a checkout of
# Pymann/coding-rules (catalog/tests/<id>/) into tests/catalog/.  The examples are
# Oculus' own catalogue text; the copy keeps CI independent of that private repo.
#
# Rules the catalogue marks as not implemented (catalog/not_implemented.txt, e.g.
# OC-0386) are skipped.
#
# Oculus' own lists of known gaps (expected_missing.txt, known_false.txt, see
# tests/run_catalog.sh) are kept across a sync.
#
# Usage: tools/sync_catalog_tests.sh CODING_RULES_DIR ID...      (ID like 0040)
set -eu
src="$1"; shift
for id in "$@"; do
    if grep -qE "^0*${id#"${id%%[!0]*}"} *\|" "$src/catalog/not_implemented.txt" 2>/dev/null; then
        echo "skipped $id: not implemented (catalog/not_implemented.txt)"
        continue
    fi
    keep="$(mktemp -d)"
    for list in tests/catalog/"$id"/*/expected_missing.txt tests/catalog/"$id"/*/known_false.txt; do
        [ -f "$list" ] || continue
        lang="$(basename "$(dirname "$list")")"
        mkdir -p "$keep/$lang" && cp "$list" "$keep/$lang/"
    done
    rm -rf "tests/catalog/$id"
    mkdir -p "tests/catalog/$id"
    cp -r "$src/catalog/tests/$id/." "tests/catalog/$id/"
    cp -r "$keep/." "tests/catalog/$id/" && rm -rf "$keep"
    echo "synced $id"
done
