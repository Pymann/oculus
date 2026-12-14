#!/usr/bin/env bash
# Comparison run: Oculus against clang-tidy and the Clang Static Analyzer (its
# clang-analyzer-* checks, alpha ones included) on the same files, the catalogue
# variants in tests/catalog/ of the rules in tools/tidy_map.tsv.
#
# Compared per variant file, because the tools put a finding on different lines
# (a leak at the allocation or at the end of the scope):
#   bad file   counts as found by a tool when the tool reports there; for Oculus a
#              finding on a line of expected.txt
#   good file  counts as a false finding when the tool reports there
# Per rule and language it prints a Markdown table row and writes the files only one
# of the two tools finds to WORK_DIR/differences.txt.
#
# Usage: tools/run_recall.sh [WORK_DIR] [path/to/oculus]    (default /tmp/oculus-recall)
#   TIDY=clang-tidy-20 picks the clang-tidy binary; CATALOG_ONLY="0422 0447" limits the rules.
set -u
WORK="${1:-/tmp/oculus-recall}"
OCULUS="$(realpath "${2:-out/oculus/oculus}")"
TIDY="${TIDY:-clang-tidy}"
MAP="tools/tidy_map.tsv"
mkdir -p "$WORK"
: > "$WORK/differences.txt"
warn=(--extra-arg=-Wall --extra-arg=-Wextra --extra-arg=-Wconversion --extra-arg=-Wformat-nonliteral
      --extra-arg=-Wformat-security --extra-arg=-Wwritable-strings --extra-arg=-Wno-unused)

# project <dir> <prefix> <std>: compile_commands.json of the bad or good project
project() {
    local dir="$1" prefix="$2" std="$3" first=1 file driver
    printf '['
    for file in "$dir"/*.c "$dir"/*.cpp; do
        [ -e "$file" ] || continue
        file="$(basename "$file")"
        case "$file" in "$prefix"*) ;; bad*|good*) continue ;; *) ;; esac
        case "$file" in *.cpp) driver=clang++ ;; *) driver=clang ;; esac
        [ $first -eq 1 ] || printf ','
        first=0
        printf '\n  { "directory": "%s", "file": "%s", "arguments": ["%s", "-std=%s", "-c", "%s"] }' \
            "$dir" "$file" "$driver" "$std" "$file"
    done
    printf '\n]\n'
}

# files <pattern> <output>: the file names of the findings of that output (sorted)
files() { grep -E "$1" | sed -E 's|^(.*/)?([^/:]+):[0-9]+:[0-9]+: .*|\2|' | sort -u; }

echo "| rule | lang | bad files | Oculus | tidy | both | only Oculus | only tidy | false Oculus | false tidy |"
echo "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|"
grep -v '^#' "$MAP" | while IFS="$(printf '\t')" read -r rule checks; do
    id="$(printf '%04d' "$rule")"
    if [ -n "${CATALOG_ONLY:-}" ]; then case " $CATALOG_ONLY " in *" $id "*) ;; *) continue ;; esac; fi
    for case_dir in tests/catalog/"$id"/*/; do
        [ -d "$case_dir" ] || continue
        case_dir="$(realpath "$case_dir")"
        lang="$(basename "$case_dir")"
        std="$(cat "$case_dir/std.txt")"
        pattern="\\[($(echo "$checks" | sed 's/\./\\./g; s/\*/.*/g; s/,/|/g'))(,[^]]*)?\\]"
        for prefix in bad good; do
            db="$WORK/db/$id-$lang-$prefix"; mkdir -p "$db"
            project "$case_dir" "$prefix" "$std" > "$db/compile_commands.json"
            "$OCULUS" -p "$db" --single-rule "$rule" > "$db/oculus.out" 2>/dev/null
            : > "$db/tidy.out"
            for file in "$case_dir/$prefix"*; do
                case "$file" in *.c|*.cpp) ;; *) continue ;; esac
                "$TIDY" -p "$db" --allow-enabling-analyzer-alpha-checkers --checks="-*,$checks" \
                    "${warn[@]}" "$file" >> "$db/tidy.out" 2>/dev/null
            done
        done
        bad="$WORK/db/$id-$lang-bad"; good="$WORK/db/$id-$lang-good"
        cut -d: -f1 "$case_dir/expected.txt" | sort -u > "$bad/expected"
        # Oculus: a finding on an expected line; tidy: any finding of a mapped check
        sed -n "s|^$case_dir/\([^:]*:[0-9]*\):[0-9]*: OC-$id: .*|\1|p" "$bad/oculus.out" | sort -u > "$bad/oculus.lines"
        cut -d: -f1,2 "$case_dir/expected.txt" | sort -u | comm -12 - "$bad/oculus.lines" | cut -d: -f1 | sort -u > "$bad/oculus"
        files "$pattern" < "$bad/tidy.out" | comm -12 - "$bad/expected" > "$bad/tidy"
        files ": OC-$id: " < "$good/oculus.out" > "$good/oculus"
        files "$pattern" < "$good/tidy.out" > "$good/tidy"
        count() { grep -c . "$@"; }
        both=$(comm -12 "$bad/oculus" "$bad/tidy" | grep -c .)
        only_o=$(comm -23 "$bad/oculus" "$bad/tidy" | grep -c .)
        only_t=$(comm -13 "$bad/oculus" "$bad/tidy" | grep -c .)
        printf '| OC-%s | %s | %d | %d | %d | %d | %d | %d | %d | %d |\n' "$id" "$lang" \
            "$(count "$bad/expected")" "$(count "$bad/oculus")" "$(count "$bad/tidy")" "$both" "$only_o" "$only_t" \
            "$(count "$good/oculus")" "$(count "$good/tidy")"
        {
            comm -23 "$bad/oculus" "$bad/tidy" | sed "s|^|OC-$id/$lang only Oculus: |"
            comm -13 "$bad/oculus" "$bad/tidy" | sed "s|^|OC-$id/$lang only tidy:   |"
            sed "s|^|OC-$id/$lang false tidy:  |" "$good/tidy"
        } >> "$WORK/differences.txt"
    done
done
