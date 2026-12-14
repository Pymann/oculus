#!/usr/bin/env bash
# Runs a built oculus on the NIST Juliet Test Suite for C/C++ 1.3 (public domain,
# loaded at a pinned commit into WORK_DIR, never committed) and measures, per CWE of
# tools/juliet_map.tsv, how many test cases the mapped OC rules find.
#
# Every test case is scanned twice: with -DOMITGOOD (only its flawed code) and with
# -DOMITBAD (only its fixed code).  A finding of a mapped rule in a file of the test
# case counts as found in the first run and as false in the second.
#
# Usage: tools/run_juliet.sh [WORK_DIR] [MAX_CASES_PER_CWE]   (default /tmp/oculus-juliet, 300)
#   MAX_CASES_PER_CWE takes an even sample of N test cases (every k-th in name
#   order, so all flow variants and data types are in it); 0 takes all.
#   Writes WORK_DIR/juliet.tsv (cwe cases found false) and prints a Markdown table.
set -u
OCULUS="$(realpath "${OCULUS:-out/oculus/oculus}")"
MAP="$(realpath tools/juliet_map.tsv)"
WORK="${1:-/tmp/oculus-juliet}"
MAX="${2:-300}"
mkdir -p "$WORK"
cd "$WORK" || exit 2
if [ ! -d juliet ]; then
    git init -q juliet && git -C juliet remote add origin https://github.com/arichardson/juliet-test-suite-c.git
fi
git -C juliet fetch -q --depth 1 origin f88433e3443648a17671398797a04ea1f8e1a274 && git -C juliet checkout -q FETCH_HEAD || exit 2
support="$WORK/juliet/testcasesupport"
: > juliet.tsv

# testcase <file name>: the test case a file belongs to (CWE..._01, CWE..._51 of _51a.c)
testcase() { sed -E 's/^(CWE.*_[0-9][0-9])[a-e]?(_.*)?\.(c|cpp)$/\1/'; }

# database <dir> <define> <file list>: compile_commands.json of one run
database() {
    local dir="$1" define="$2" first=1 f driver std
    printf '['
    while read -r f; do
        case "$f" in *.cpp) driver=clang++; std=c++11 ;; *) driver=clang; std=c99 ;; esac
        [ $first -eq 1 ] || printf ','
        first=0
        printf '\n  { "directory": "%s", "file": "%s", "arguments": ["%s", "-std=%s", "-D%s", "-I%s", "-c", "%s"] }' \
            "$dir" "$f" "$driver" "$std" "$define" "$support" "$f"
    done < "$3"
    printf '\n]\n'
}

grep -v '^#' "$MAP" | while IFS="$(printf '\t')" read -r cwe rules; do
    dir="$(ls -d "$WORK"/juliet/testcases/CWE"${cwe}"_* 2>/dev/null | head -1)"
    [ -n "$dir" ] || continue
    pattern="$(echo "$rules" | sed -E 's/([0-9]+)/OC-0*\1/g; s/,/|/g')"
    # Linux only: no Windows variants
    find "$dir" \( -name '*.c' -o -name '*.cpp' \) | grep -v -E 'w32|wchar_t_.*(listen|connect)_socket' | sort > "$WORK/files.$cwe"
    xargs -n1 basename < "$WORK/files.$cwe" | testcase | sort -u > "$WORK/cases.$cwe"
    # an even sample over the whole CWE: every k-th test case in name order
    if [ "$MAX" -gt 0 ]; then
        awk -v max="$MAX" 'NR == FNR { n++; next } { k = n > max ? n / max : 1; if (FNR - 1 >= taken * k) { print; taken++ } }' \
            "$WORK/cases.$cwe" "$WORK/cases.$cwe" > "$WORK/cases.tmp" && mv "$WORK/cases.tmp" "$WORK/cases.$cwe"
    fi
    awk 'NR == FNR { keep[$0] = 1; next } { n = $0; sub(/.*\//, "", n); t = n
         if (match(t, /^CWE.*_[0-9][0-9]/)) t = substr(t, 1, RLENGTH); if (t in keep) print }' \
        "$WORK/cases.$cwe" "$WORK/files.$cwe" > "$WORK/run.$cwe"
    for side in bad good; do
        [ $side = bad ] && define=OMITGOOD || define=OMITBAD
        db="$WORK/db/$cwe-$side"; mkdir -p "$db"
        database "$dir" "$define" <(sed "s|^$dir/||" "$WORK/run.$cwe") > "$db/compile_commands.json"
        "$OCULUS" -p "$db" --jobs "${JOBS:-4}" > "$WORK/out.$cwe.$side" 2> "$WORK/err.$cwe.$side"
        grep -E ": ($pattern): " "$WORK/out.$cwe.$side" | sed -E 's|^.*/||; s|:.*||' | testcase | sort -u > "$WORK/hit.$cwe.$side"
    done
    cases=$(grep -c . "$WORK/cases.$cwe")
    found=$(comm -12 "$WORK/cases.$cwe" "$WORK/hit.$cwe.bad" | grep -c .)
    false=$(comm -12 "$WORK/cases.$cwe" "$WORK/hit.$cwe.good" | grep -c .)
    printf '%s\t%s\t%s\t%s\t%s\n' "$cwe" "$rules" "$cases" "$found" "$false" >> juliet.tsv
    echo "CWE-$cwe ($rules): $found of $cases found, $false with false findings" >&2
done

echo "| CWE | OC rules | test cases | found | recall | cases with false findings |"
echo "|---|---|---:|---:|---:|---:|"
awk -F'\t' '{ r = $3 > 0 ? int((100 * $4 + $3 / 2) / $3) : 0
              printf "| CWE-%s | %s | %d | %d | %d %% | %d |\n", $1, $2, $3, $4, r, $5 }' juliet.tsv
