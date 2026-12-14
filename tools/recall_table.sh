#!/usr/bin/env bash
# Turns the per-case lines of `CATALOG_STATS=FILE tests/run_catalog.sh` into a
# Markdown table of recall and precision per rule (Phase 0 of the deeper analysis):
#   recall     found / expected findings of the bad variants
#   precision  found / (found + known false findings on bad and good variants)
# Rules with no expected finding are left out.
#
# Usage: tools/recall_table.sh STATS_FILE [TITLE] > doc/bench/catalog_recall.md
set -eu
stats="$1"
title="${2:-Catalogue recall and precision per rule}"
echo "# $title"
echo
echo "Measured with \`CATALOG_STATS\` of \`tests/run_catalog.sh\` on $(date -u +%Y-%m-%d)."
echo "Missing findings are listed per case in \`tests/catalog/<id>/<lang>/expected_missing.txt\`,"
echo "false findings in \`known_false.txt\`."
echo
sort -k1,1 -k2,2 "$stats" | awk -F'\t' '
    function pct(a, b) { return b > 0 ? sprintf("%d %%", (100 * a + b / 2) / b) : "-" }
    $3 > 0 {
        rows[++n] = sprintf("| OC-%s | %s | %d | %d | %s | %d | %s |", $1, $2, $3, $4, pct($4, $3), $6 + $7, pct($4, $4 + $6 + $7))
        e += $3; f += $4; x += $6 + $7; cases++
        if ($4 == $3) full++
        if ($4 == 0) none++
    }
    END {
        printf "%d cases, %d expected findings, %d found (recall %s), %d false (precision %s).\n", cases, e, f, pct(f, e), x, pct(f, f + x)
        printf "%d cases find every variant, %d find none.\n\n", full, none
        print "| rule | lang | expected | found | recall | false | precision |"
        print "|---|---|---:|---:|---:|---:|---:|"
        for (i = 1; i <= n; i++) print rows[i]
    }'
