#!/usr/bin/env bash
# Runs the catalogue test cases of tests/catalog/<id>/<language>/ (copied from
# Pymann/coding-rules by tools/sync_catalog_tests.sh) against a built oculus.
#
# Per case: the `bad` project (bad* files plus helper files) must give exactly the
# findings of expected.txt (file:line:col) for that rule, the `good` project
# (good* files plus helpers) none.  Each project gets its own
# compile_commands.json with the standard of std.txt.
#
# Known gaps stay visible instead of being left out of the examples:
#   expected_missing.txt  findings of expected.txt that Oculus does not give yet
#   known_false.txt       findings Oculus gives although the example has none there
# Both are Oculus' own files (tools/sync_catalog_tests.sh keeps them).  A case passes
# when the findings are exactly expected - missing + known false; a gap that closes
# fails the case until its line is removed, so the lists never go stale.
# Each bad project reports "found F of E"; with CATALOG_STATS=FILE one line per case
# is appended to FILE (tab-separated: id lang expected found missing false_bad
# false_good), the input of tools/recall_table.sh.
#
# CATALOG_RECORD=1 writes both lists from the current findings instead of comparing
# (for a new or changed example: review the result before committing it).
# CATALOG_ONLY="0422 0447" limits the run to those rule ids.
#
# Usage: tests/run_catalog.sh [path/to/oculus] [inproc|json]
set -u
OCULUS="$(realpath "${1:-out/oculus/oculus}")"
# Which Clang path to test: inproc (default) or json.
FRONTEND="${2:-inproc}"
fails=0
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

# project <dir> <prefix> <std> <out compile_commands.json>
write_db() {
    local dir="$1" prefix="$2" std="$3" first=1 file driver
    printf '[\n'
    for file in "$dir"/*.c "$dir"/*.cpp; do
        [ -e "$file" ] || continue
        file="$(basename "$file")"
        case "$file" in "$prefix"*) ;; bad*|good*) continue ;; *) ;; esac
        case "$file" in *.cpp) driver=clang++ ;; *) driver=clang ;; esac
        [ $first -eq 1 ] || printf ',\n'
        first=0
        printf '  { "directory": "%s", "file": "%s", "arguments": ["%s", "-std=%s", "-c", "%s"] }' \
            "$dir" "$file" "$driver" "$std" "$file"
    done
    printf '\n]\n'
}

# listed <file>: its non-empty lines, sorted (nothing if the file is missing)
listed() { [ -f "$1" ] && grep -v '^[[:space:]]*$' "$1" | sort -u; true; }
# count <lines>: number of non-empty lines
count() { printf '%s' "$1" | grep -c . ; true; }
# in_project <bad|good>: the file:line:col lines of stdin that lie in that project
in_project() {
    local other; [ "$1" = bad ] && other=good || other=bad
    grep -v "^$other" | grep . ; true
}

for case_dir in tests/catalog/*/*/; do
    case_dir="$(realpath "$case_dir")"
    id="$(basename "$(dirname "$case_dir")")"
    if [ -n "${CATALOG_ONLY:-}" ]; then case " $CATALOG_ONLY " in *" $id "*) ;; *) continue ;; esac; fi
    lang="$(basename "$case_dir")"
    rule=$((10#$id))
    std="$(cat "$case_dir/std.txt")"
    ne=0; nm=0; fb=0; missing=""
    for prefix in bad good; do
        db="$work/$id-$lang-$prefix"
        mkdir -p "$db"
        write_db "$case_dir" "$prefix" "$std" > "$db/compile_commands.json"
        config=()
        [ -f "$case_dir/oculus.json" ] && config=(--config "$case_dir/oculus.json")
        out="$("$OCULUS" -p "$db" --frontend "$FRONTEND" --single-rule "$rule" "${config[@]}" 2>&1)"
        rc=$?
        if [ $rc -eq 2 ]; then
            echo "FAIL $id/$lang $prefix: oculus error"; echo "$out"; fails=$((fails + 1)); continue
        fi
        got="$(printf '%s\n' "$out" | sed -n "s|^$case_dir/\([^:]*:[0-9]*:[0-9]*\): OC-$id: .*|\1|p" | sort -u)"
        if [ -n "${CATALOG_RECORD:-}" ]; then
            if [ "$prefix" = bad ]; then
                expected="$(listed "$case_dir/expected.txt")"
                rec_missing="$(comm -23 <(printf '%s\n' "$expected") <(printf '%s\n' "$got") | grep . || true)"
                rec_false="$(comm -13 <(printf '%s\n' "$expected") <(printf '%s\n' "$got") | grep . || true)"
            else
                rec_false="$(printf '%s\n%s\n' "$rec_false" "$got" | grep . | sort -u || true)"
                for list in expected_missing known_false; do
                    [ "$list" = expected_missing ] && val="$rec_missing" || val="$rec_false"
                    if [ -n "$val" ]; then printf '%s\n' "$val" > "$case_dir/$list.txt"; else rm -f "$case_dir/$list.txt"; fi
                done
                echo "RECORDED $id/$lang: $(count "$rec_missing") missing, $(count "$rec_false") known false"
            fi
            continue
        fi
        # known false findings of this project: those in its own files and in helpers
        falsely="$(in_project "$prefix" < <(listed "$case_dir/known_false.txt"))"
        if [ "$prefix" = bad ]; then
            expected="$(listed "$case_dir/expected.txt")"
            missing="$(listed "$case_dir/expected_missing.txt")"
            stale="$(comm -13 <(printf '%s\n' "$expected") <(printf '%s\n' "$missing") | grep . || true)"
            if [ -n "$stale" ]; then
                echo "FAIL $id/$lang: expected_missing.txt lists findings that expected.txt has not:"
                printf '%s\n' "$stale"; fails=$((fails + 1)); continue
            fi
            want="$(printf '%s\n%s\n' "$(comm -23 <(printf '%s\n' "$expected") <(printf '%s\n' "$missing"))" "$falsely" | grep . | sort -u)"
        else
            want="$falsely"
        fi
        if [ "$got" != "$want" ]; then
            echo "FAIL $id/$lang $prefix: findings differ (< wanted, > given)"
            diff <(printf '%s\n' "$want") <(printf '%s\n' "$got")
            closed="$(comm -12 <(printf '%s\n' "${missing:-}") <(printf '%s\n' "$got") | grep . || true)"
            [ "$prefix" = bad ] && [ -n "$closed" ] && echo "  found now, remove from expected_missing.txt: $(echo $closed)"
            printf '%s\n' "$out"
            fails=$((fails + 1)); continue
        fi
        nfalse="$(count "$falsely")"
        if [ "$prefix" = bad ]; then
            ne="$(count "$expected")"; nm="$(count "$missing")"; fb="$nfalse"
            echo "PASS $id/$lang bad (found $((ne - nm)) of $ne$([ "$nfalse" -gt 0 ] && echo ", $nfalse known false"))"
        else
            echo "PASS $id/$lang good ($( [ "$nfalse" -gt 0 ] && echo "$nfalse known false" || echo "0 findings"))"
            if [ -n "${CATALOG_STATS:-}" ]; then
                printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$id" "$lang" "$ne" "$((ne - nm))" "$nm" "$fb" "$nfalse" >> "$CATALOG_STATS"
            fi
        fi
    done
done
if [ "$fails" -gt 0 ]; then echo "$fails catalogue case(s) failed"; exit 1; fi
echo "all catalogue cases passed"
