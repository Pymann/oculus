#!/usr/bin/env bash
# Runs the unit tests (JIT) and the end-to-end tests against a built oculus.
#
# Usage: tests/run_tests.sh [path/to/oculus]     (default: out/oculus/oculus)
# Run from the repository root; `aiml` must be on PATH (`. <venv>/env`).
set -u

OCULUS="${1:-out/oculus/oculus}"
fails=0

for t in tests/unit/test_*.aiml; do
    if aiml "$t"; then :; else
        echo "FAIL $t (exit $?)"
        fails=$((fails + 1))
    fi
done

# expect <name> <want exit> <want stdout file or -> <command...>
expect() {
    local name="$1" want_rc="$2" want_out="$3"
    shift 3
    local out rc
    out="$("$@" 2>&1)"
    rc=$?
    if [ "$rc" -ne "$want_rc" ]; then
        echo "FAIL $name: exit $rc, want $want_rc"; echo "$out"
        fails=$((fails + 1)); return
    fi
    if [ "$want_out" != "-" ] && [ "$out" != "$(cat "$want_out")" ]; then
        echo "FAIL $name: output differs"; diff <(echo "$out") "$want_out"
        fails=$((fails + 1)); return
    fi
    echo "PASS $name"
}

# --fix-rules 24 changes only the digraphs: the diff has pair[2] and no nullptr.
fix_rules_filter() {
    local diff
    diff="$("$OCULUS" --frontend "$1" --std c++17 --fix-dry-run --fix-rules 24 "$2" 2>/dev/null)"
    echo "$diff" | grep -qF 'int pair[2] = {1, 2};' || return 1
    if echo "$diff" | grep -qF nullptr; then return 1; fi
    return 0
}

# With use_tabs the body of a member function is indented by two tabs.
format_with_tabs() {
    printf '{"formatter": {"use_tabs": true}}' > "$1/tabs.json"
    "$OCULUS" format --config "$1/tabs.json" "$2" | grep -q "$(printf '^\t\tint total = 0;$')"
}

FIX=tests/e2e/fixture
FB=tests/e2e/fallback
expect version 0 - "$OCULUS" --version
expect no-input 2 - "$OCULUS"
expect bad-format 2 - "$OCULUS" -p "$FIX" --format xml
expect bad-frontend 2 - "$OCULUS" -p "$FIX" --frontend xml

# Both Clang paths (doc/inprocess_frontend.md) must give the same results.
for fe in inproc json; do
    expect "text/$fe" 1 tests/e2e/expected_text.txt "$OCULUS" -p "$FIX" --config "$FIX/oculus.json" --frontend $fe
    expect "csv/$fe" 1 tests/e2e/expected_csv.txt "$OCULUS" -p "$FIX" --config "$FIX/oculus.json" --format csv --frontend $fe
    expect "threshold/$fe" 0 - "$OCULUS" -p "$FIX" --config "$FIX/oculus.json" --threshold error --frontend $fe
    expect "default-limit/$fe" 0 - "$OCULUS" -p "$FIX" --frontend $fe
    expect "paths/$fe" 0 - "$OCULUS" "$FIX/short.cpp" --frontend $fe

    # Plain paths without compile_commands.json: the fallback flags must reach Clang.
    expect "fallback-cli/$fe" 1 tests/e2e/expected_fallback.txt sh -c "\"$OCULUS\" --frontend $fe -I $FB/inc -D WITH_FIELDS --std c11 $FB/main.c 2>/dev/null"
    expect "fallback-config/$fe" 1 tests/e2e/expected_fallback.txt sh -c "\"$OCULUS\" --frontend $fe --config $FB/oculus.json $FB/main.c 2>/dev/null"
    expect "fallback-no-define/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe -I $FB/inc $FB/main.c 2>/dev/null"
    # Without the include path the unit does not compile: no findings, exit 2.
    expect "unclean-no-findings/$fe" 2 - sh -c "out=\$(\"$OCULUS\" --frontend $fe -D WITH_FIELDS $FB/main.c 2>/dev/null); rc=\$?; [ -z \"\$out\" ] && exit \$rc; echo \"\$out\"; exit 9"

    # Rule keys of oculus.json: names for OC-0255 and OC-0294, handlers_persist
    # for OC-0470 (tests/e2e/rule_keys).
    RK=tests/e2e/rule_keys
    for rk in "255 pointer_count.cpp c++20" "294 late_lookup.cpp c++20" "470 reinstall.c c17"; do
        set -- $rk
        expect "rule-key-$1-off/$fe" 1 - sh -c "\"$OCULUS\" --frontend $fe --std $3 --single-rule $1 $RK/$2 2>/dev/null | grep -q OC-0$1 && exit 1"
        expect "rule-key-$1-on/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std $3 --single-rule $1 --config $RK/oculus.json $RK/$2 2>/dev/null | grep -q OC-0$1 && exit 1; exit 0"
    done

    # The project's own naming rules, custom_rules.naming of oculus.json
    # (tests/e2e/naming): one rule per entry with its id (OC-9001...), kinds,
    # linkage, include and exclude globs, main exempt; a broken entry is a config
    # error. The global switch: custom_rules.enabled false, --custom-rules over it,
    # --no-custom-rules.
    NM=tests/e2e/naming
    NMF="$NM/src/pharma/dose.c $NM/src/pharma/vendor/lib.c $NM/src/other/tool.c"
    expect "naming/$fe" 0 tests/e2e/expected_naming.txt sh -c "\"$OCULUS\" --frontend $fe --config $NM/oculus.json $NMF 2>/dev/null | grep OC-9"
    expect "naming-single/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 9001 --config $NM/oculus.json $NMF 2>/dev/null | grep -q OC-9001"
    expect "naming-none/$fe" 1 - sh -c "\"$OCULUS\" --frontend $fe $NMF 2>/dev/null | grep -q OC-9"
    expect "naming-bad-config/$fe" 2 - sh -c "\"$OCULUS\" --frontend $fe --config $NM/bad_kind.json $NM/src/other/tool.c 2>/dev/null"
    expect "naming-off/$fe" 1 - sh -c "\"$OCULUS\" --frontend $fe --config $NM/off.json $NMF 2>/dev/null | grep -q OC-9"
    expect "naming-on/$fe" 0 tests/e2e/expected_naming.txt sh -c "\"$OCULUS\" --frontend $fe --custom-rules --config $NM/off.json $NMF 2>/dev/null | grep OC-9"
    expect "naming-cli-off/$fe" 1 - sh -c "\"$OCULUS\" --frontend $fe --no-custom-rules --config $NM/oculus.json $NMF 2>/dev/null | grep -q OC-9"


    # Pointer casts in the patterns of class templates (tests/e2e/templates):
    # the alignment check once overflowed the stack there; a crash is exit > 2.
    TP="$(realpath tests/e2e/templates)"
    expect "template-layout/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c++17 $TP/layout.cpp >/dev/null 2>&1; [ \$? -le 1 ]"

    # False positives seen on real code (tests/e2e/false_positives): none of
    # these may give a finding of the rule.
    FP="$(realpath tests/e2e/false_positives)"
    expect "fp-pure-helpers/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 98 $FP/pure_helpers.cpp 2>/dev/null); [ \$? -eq 0 ] && [ -z \"\$out\" ]"
    expect "fp-manipulators/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 195 $FP/manipulators.cpp 2>/dev/null); [ \$? -eq 0 ] && [ -z \"\$out\" ]"
    expect "fp-library-nulls/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 337 $FP/library_nulls.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0337) -eq 1 ] && echo \"\$out\" | grep -q 'library_nulls.cpp:16:'"
    expect "fp-atomic-effect/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 236 $FP/atomic_effect.c 2>/dev/null); ! echo \"\$out\" | grep -q OC-0236"
    expect "fp-restored-context/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 135 $FP/restored_context.c 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0135) -eq 1 ] && echo \"\$out\" | grep -q 'restored_context.c:26:'"
    expect "fp-logic-library-calls/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 98 $FP/logic_library_calls.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0098) -eq 1 ] && echo \"\$out\" | grep -q 'logic_library_calls.cpp:53:'"
    expect "fp-range-for-const/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 260 $FP/range_for_const.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0260) -eq 1 ] && echo \"\$out\" | grep -q 'range_for_const.cpp:9:'"
    expect "fp-boolean-typedefs/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 103 $FP/boolean_typedefs.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0103) -eq 1 ] && echo \"\$out\" | grep -q 'boolean_typedefs.cpp:24:'"
    expect "fp-ignored-results/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 126 $FP/ignored_results.c 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0126) -eq 2 ] && echo \"\$out\" | grep -q 'ignored_results.c:18:' && echo \"\$out\" | grep -q 'ignored_results.c:19:'"
    expect "fp-c-linkage/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 262 $FP/c_linkage/api.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0262) -eq 1 ] && echo \"\$out\" | grep -q 'api.cpp:5:'"
    expect "c-linkage-null/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 337 $FP/c_linkage/body.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0337) -eq 1 ] && echo \"\$out\" | grep -q 'body.cpp:9:'"
    expect "c-linkage-cast/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 254 $FP/c_linkage/body.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0254) -eq 1 ] && echo \"\$out\" | grep -q 'body.cpp:10:'"
    expect "fp-std-increment/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 96 $FP/std_increment.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0096) -eq 1 ] && echo \"\$out\" | grep -q 'std_increment.cpp:15:'"
    expect "fp-lambda-params/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 16 $FP/lambda_params.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0016) -eq 1 ] && echo \"\$out\" | grep -q 'lambda_params.cpp:9:'"
    expect "fp-owned-member/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 275 $FP/owned_member.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0275) -eq 1 ] && echo \"\$out\" | grep -q 'owned_member.cpp:14:'"
    expect "fp-math-sums/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 438 $FP/math_sums.c 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0438) -eq 1 ] && echo \"\$out\" | grep -q 'math_sums.c:16:'"
    expect "fp-logic-unseen/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 98 $FP/logic_unseen.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0098) -eq 3 ] && echo \"\$out\" | grep -q 'logic_unseen.cpp:11:' && echo \"\$out\" | grep -q 'logic_unseen.cpp:15:' && echo \"\$out\" | grep -q 'logic_unseen.cpp:18:'"
    expect "fp-released-pointer/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 371 $FP/released_pointer.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0371) -eq 1 ] && echo \"\$out\" | grep -q 'released_pointer.cpp:16:'"
    expect "fp-masked-float/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 440 $FP/masked_float.c 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0440) -eq 2 ] && echo \"\$out\" | grep -q 'masked_float.c:7:' && echo \"\$out\" | grep -q 'masked_float.c:8:'"
    expect "fp-kept-state/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 54 $FP/kept_state.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0054) -eq 3 ] && echo \"\$out\" | grep -q 'kept_state.cpp:21:' && echo \"\$out\" | grep -q 'kept_state.cpp:6:' && echo \"\$out\" | grep -q 'kept_state.cpp:7:'"
    expect "fp-long-suffix/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 328 $FP/long_suffix.c 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0328) -eq 2 ] && echo \"\$out\" | grep -q 'long_suffix.c:7:' && echo \"\$out\" | grep -q 'long_suffix.c:8:'"
    expect "fp-case-block/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 113 $FP/case_block.c 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0113) -eq 1 ] && echo \"\$out\" | grep -q 'case_block.c:12:'"
    expect "fp-atomic-query/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 98 $FP/atomic_query.c 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0098) -eq 2 ] && echo \"\$out\" | grep -q 'atomic_query.c:12:' && echo \"\$out\" | grep -q 'atomic_query.c:13:'"
    expect "assert-place/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 369 $FP/assert_place.c 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0369) -eq 3 ] && echo \"\$out\" | grep -q 'assert_place.c:9:' && echo \"\$out\" | grep -q 'assert_place.c:7:' && echo \"\$out\" | grep -q 'assert_place.c:11:'"
    expect "fp-math-sums-vector/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 438 $FP/math_sums_vector.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0438) -eq 1 ] && echo \"\$out\" | grep -q 'math_sums_vector.cpp:17:'"
    expect "fp-errno-helper/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 216 $FP/errno_helper.c 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0216) -eq 1 ] && echo \"\$out\" | grep -q 'errno_helper.c:9:'"
    expect "fp-socket-address/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c11 --single-rule 80 $FP/socket_address.c 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0080) -eq 1 ] && echo \"\$out\" | grep -q 'socket_address.c:20:'"
    expect "fp-nested-lambda/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 98 $FP/nested_lambda.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0098) -eq 1 ] && echo \"\$out\" | grep -q 'nested_lambda.cpp:13:'"
    expect "fp-released-resources/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 172 $FP/released_resources.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0172) -eq 2 ] && echo \"\$out\" | grep -q 'released_resources.cpp:40:' && echo \"\$out\" | grep -q 'released_resources.cpp:46:'"
    expect "fp-skipped-modification/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 260 $FP/skipped_modification.cpp 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0260) -eq 1 ] && echo \"\$out\" | grep -q 'skipped_modification.cpp:10:' && [ \$(\"$OCULUS\" --frontend $fe --std c++17 --single-rule 58 $FP/skipped_modification.cpp 2>/dev/null | grep -c OC-0058) -eq 0 ]"
    LRDB="$(mktemp -d)"
    printf '[{"directory": "%s", "file": "use.cpp", "arguments": ["clang++", "-std=c++17", "-isystem", "include", "-c", "use.cpp"]}]\n' "$FP/library_results" > "$LRDB/compile_commands.json"
    expect "library-results/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe -p $LRDB --single-rule 126 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0126) -eq 2 ] && echo \"\$out\" | grep -q 'use.cpp:11:' && echo \"\$out\" | grep -q 'use.cpp:12:'"
    SMDB="$(mktemp -d)"
    printf '[{"directory": "%s", "file": "use.c", "arguments": ["clang", "-std=c11", "-isystem", "include", "-c", "use.c"]}]\n' "$FP/sysmacro" > "$SMDB/compile_commands.json"
    expect "fp-system-macro-cast/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe -p $SMDB --single-rule 85 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0085) -eq 1 ] && echo \"\$out\" | grep -q 'use.c:7:'"
    rm -rf "$SMDB" "$LRDB"
    FPDB="$(mktemp -d)"
    printf '[{"directory": "%s", "file": "src/sys/first.cpp", "arguments": ["clang++", "-std=c++17", "-c", "src/sys/first.cpp"]},{"directory": "%s", "file": "src/main.cpp", "arguments": ["clang++", "-std=c++17", "-Isrc", "-c", "src/main.cpp"]}]\n' "$FP/spellings" "$FP/spellings" > "$FPDB/compile_commands.json"
    expect "fp-header-spellings/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe -p $FPDB --single-rule 50 2>/dev/null | grep -q OC-0050 && exit 1; exit 0"
    BN="$FP/by_name"
    printf '[{"directory": "%s", "file": "main.c", "arguments": ["clang", "-std=c11", "-c", "main.c"]},{"directory": "%s", "file": "lib.c", "arguments": ["clang", "-std=c11", "-c", "lib.c"]}]\n' "$BN" "$BN" > "$FPDB/compile_commands.json"
    expect "fp-called-by-name/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe -p $FPDB --single-rule 237 2>/dev/null); echo \"\$out\" | grep -q \"'plugin_entry'\" && exit 1; echo \"\$out\" | grep -q \"'never_called'\" || exit 2; exit 0"
    BU="$FP/built_names"
    printf '[{"directory": "%s", "file": "main.cpp", "arguments": ["clang++", "-std=c++17", "-c", "main.cpp"]},{"directory": "%s", "file": "runtime.cpp", "arguments": ["clang++", "-std=c++17", "-c", "runtime.cpp"]}]\n' "$BU" "$BU" > "$FPDB/compile_commands.json"
    expect "fp-built-names/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe -p $FPDB --single-rule 237 2>/dev/null); [ \$(echo \"\$out\" | grep -c OC-0237) -eq 1 ] && echo \"\$out\" | grep -q \"'rt_never_called'\""
    rm -rf "$FPDB"

    # Phase 2 programs (tests/e2e/programs): a compilation database holds one
    # program; two `main` in it are reported by OC-0051 and noted on stderr.
    # `oculus split-db` splits it by the link edges of build.ninja
    # (tests/e2e/split), one database per program.
    PG="$(realpath tests/e2e/programs)"
    PGDB="$(mktemp -d)"
    printf '[' > "$PGDB/compile_commands.json"
    sep=''
    for unit in a/main.c a/twice.c b/main.c lib/helper.c; do
        dir="${unit%%/*}"; [ "$dir" = lib ] && dir=core; [ "$dir" = a ] && dir=app_a; [ "$dir" = b ] && dir=app_b
        printf '%s{"directory": "%s", "file": "%s", "output": "CMakeFiles/%s.dir/%s.o", "arguments": ["clang", "-std=c11", "-c", "%s"]}' "$sep" "$PG" "$unit" "$dir" "$unit" "$unit" >> "$PGDB/compile_commands.json"
        sep=','
    done
    printf ']\n' >> "$PGDB/compile_commands.json"
    cp tests/e2e/split/build.ninja "$PGDB/"
    expect "programs-main/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe -p $PGDB --single-rule 51 2>&1 | grep -q 'b/main.c:14:5: OC-0051: a second .main.' || exit 3; \"$OCULUS\" --frontend $fe -p $PGDB --single-rule 51 2>&1 | grep -q 'note: 2 units define main' || exit 4"
    expect "programs-split/$fe" 0 - sh -c "\"$OCULUS\" split-db -p $PGDB -o $PGDB/split >/dev/null || exit 2; out=\$(\"$OCULUS\" --frontend $fe -p $PGDB/split/app_a --single-rule 51 2>&1); echo \"\$out\" | grep -q 'lib/helper.c:1:5: OC-0051' || exit 3; echo \"\$out\" | grep -q main && exit 4; out=\$(\"$OCULUS\" --frontend $fe -p $PGDB/split/app_b --single-rule 237 2>/dev/null); echo \"\$out\" | grep -q 'b/main.c:9:5: OC-0237' || exit 5; exit 0"
    rm -rf "$PGDB"

    # Findings in a macro body: at each use by default; once at the macro with
    # --no-macro-uses, and with the number of uses with --count-macro-uses or oculus.json.
    MU="$(realpath tests/e2e/macro_uses)"
    expect "macro-uses-each/$fe" 0 - sh -c "[ \$(\"$OCULUS\" --frontend $fe --single-rule 103 $MU/flags.c 2>/dev/null | wc -l) -eq 3 ]"
    expect "macro-uses-once/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --single-rule 103 --no-macro-uses $MU/flags.c 2>/dev/null); [ \"\$out\" = \"$MU/flags.c:2:21: OC-0103: this condition is not Boolean; compare it explicitly, for example with != 0 or != NULL (in macro FLAG_ON)\" ]"
    expect "macro-uses-count/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --single-rule 103 --config $MU/oculus.json $MU/flags.c 2>/dev/null); [ \"\$out\" = \"$MU/flags.c:2:21: OC-0103: this condition is not Boolean; compare it explicitly, for example with != 0 or != NULL (macro FLAG_ON used 3 times)\" ]"

    # --loc: lines per language, statistics, files and functions; -o writes the
    # report to a file; --format sarif is SARIF 2.1.0 JSON,
    # --format html a single page
    expect "loc/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --loc $MU/flags.c 2>/dev/null | grep -q '^C  *1  *1  *0  *9\$'"
    expect "loc-stats/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --loc $MU/flags.c 2>/dev/null | grep -q '^complexity per function, SUM: 1 1.00 1 1 1.00 0.00\$'"
    OUTDIR="$(mktemp -d)"
    expect "output-file/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 103 -o $OUTDIR/f.txt $MU/flags.c 2>/dev/null; [ \$? -eq 1 ] && [ \$(wc -l < $OUTDIR/f.txt) -eq 3 ]"
    expect "sarif/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 103 --format sarif $MU/flags.c 2>/dev/null > $OUTDIR/r.sarif; grep -q '\"version\": \"2.1.0\"' $OUTDIR/r.sarif && [ \$(grep -c '\"ruleId\": \"OC-0103\"' $OUTDIR/r.sarif) -eq 3 ]"
    expect "html/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 103 --format html $MU/flags.c 2>/dev/null > $OUTDIR/r.html; grep -q '<table class=\"paged\" id=\"findings\">' $OUTDIR/r.html && grep -q '\"rules\":\[\[\"OC-0103\",\"safety.c90-.4.1.boolean_condition\",\"safety\"\]\]' $OUTDIR/r.html && [ \$(grep -o '\[0,[0-9]*,[0-9]*,0,\"error\",0,\"\",[0-9]\]' $OUTDIR/r.html | wc -l) -eq 3 ] && grep -q '<div class=\"pager\">' $OUTDIR/r.html && grep -q '<td>safety.c90-.4.1.boolean_condition</td>' $OUTDIR/r.html && grep -q 'Analysis time' $OUTDIR/r.html"
    expect "loc-html/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --loc --format html $MU/flags.c 2>/dev/null | grep -q 'id=\"files\"'"
    # The source view of the HTML report: the lines around each finding, the
    # line with the user's macros expanded and the #define of the macro.
    expect "html-source/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 103 --format html $MU/flags.c 2>/dev/null > $OUTDIR/s.html; grep -q '<script type=\"application/json\" id=\"sources\">' $OUTDIR/s.html && grep -q '\"7\":\"    sum += FLAG_ON(2);\"' $OUTDIR/s.html && grep -q '\\[0,7,\"sum += (flags ? (2) : 0);\",\"FLAG_ON\",0,2\\]' $OUTDIR/s.html && grep -q ',\"error\",0,\"\",1\]' $OUTDIR/s.html"
    rm -rf "$OUTDIR"

    # Baseline and run store (tests/e2e/baseline): v2 shifts the finding of v1's
    # area by three lines and reformats it (unchanged), drops the one in volume
    # (fixed) and adds one in perimeter (new).  Fingerprint paths are relative to
    # --source-root, so both versions are calc.c.
    BL="$(realpath tests/e2e/baseline)"
    BLT="$(mktemp -d)"
    V1="--frontend $fe --single-rule 11 --source-root $BL/v1 $BL/v1/calc.c"
    V2="--frontend $fe --single-rule 11 --source-root $BL/v2 $BL/v2/calc.c"
    expect "baseline-save/$fe" 0 - sh -c "\"$OCULUS\" $V1 --save-baseline $BLT/base.json >/dev/null 2>&1; [ \$? -eq 1 ] && grep -q '\"fingerprint\": \"[0-9a-f]\\{32\\}\"' $BLT/base.json"
    expect "baseline-text/$fe" 0 - sh -c "out=\$(\"$OCULUS\" $V2 --baseline $BLT/base.json 2>/dev/null); rc=\$?; [ \$rc -eq 1 ] && [ \"\$out\" = \"$BL/v2/calc.c:17:5: OC-0011: this statement has no effect: removing it would not change the program\" ]"
    expect "baseline-same/$fe" 0 - sh -c "out=\$(\"$OCULUS\" $V1 --baseline $BLT/base.json 2>/dev/null); [ \$? -eq 0 ] && [ -z \"\$out\" ]"
    expect "baseline-json/$fe" 0 - sh -c "\"$OCULUS\" $V2 --baseline $BLT/base.json --format json 2>/dev/null > $BLT/r.json; [ \$(grep -c '\"baseline_state\": \"unchanged\"' $BLT/r.json) -eq 1 ] && [ \$(grep -c '\"baseline_state\": \"new\"' $BLT/r.json) -eq 1 ] && [ \$(grep -c '\"baseline_state\": \"absent\"' $BLT/r.json) -eq 1 ] && grep -q '\"function_name\": \"perimeter\"' $BLT/r.json"
    expect "baseline-sarif/$fe" 0 - sh -c "\"$OCULUS\" $V2 --baseline $BLT/base.json --format sarif 2>/dev/null > $BLT/r.sarif; grep -q '\"baselineState\": \"new\"' $BLT/r.sarif && grep -q '\"baselineState\": \"unchanged\"' $BLT/r.sarif && grep -q '\"baselineState\": \"absent\"' $BLT/r.sarif && grep -q '\"partialFingerprints\": { \"oculus/v1\"' $BLT/r.sarif"
    expect "baseline-html/$fe" 0 - sh -c "\"$OCULUS\" $V2 --baseline $BLT/base.json --format html 2>/dev/null > $BLT/r.html; grep -q 'Fixed since the baseline' $BLT/r.html && grep -q ',\"new\",[0-9]*\]' $BLT/r.html && grep -q '<select id=\"state\">' $BLT/r.html"
    expect "baseline-missing/$fe" 2 - "$OCULUS" $V2 --baseline $BLT/nothing.json
    expect "store-first/$fe" 0 - sh -c "\"$OCULUS\" $V1 --store $BLT/store --tag baseline >/dev/null 2>&1; [ \$? -eq 1 ] && git --git-dir=$BLT/store cat-file -e runs:findings.json && git --git-dir=$BLT/store cat-file -e runs:metrics.json && git --git-dir=$BLT/store cat-file -e baseline:run.json"
    expect "store-second/$fe" 0 - sh -c "out=\$(\"$OCULUS\" $V2 --store $BLT/store 2>&1 >/dev/null); [ \$? -eq 1 ] && echo \"\$out\" | grep -q 'against the baseline baseline (.*): 1 new, 1 fixed' && [ \$(git --git-dir=$BLT/store rev-list --count runs) -eq 2 ] && git --git-dir=$BLT/store show runs:run.json | grep -q '\"new_findings\": 1'"
    expect "store-revision/$fe" 0 - sh -c "out=\$(\"$OCULUS\" $V2 --store $BLT/store --baseline runs --no-record 2>/dev/null); [ \$? -eq 0 ] && [ -z \"\$out\" ] && [ \$(git --git-dir=$BLT/store rev-list --count runs) -eq 2 ]"
    expect "store-bad-revision/$fe" 2 - "$OCULUS" $V2 --store $BLT/store --baseline no-such-run
    expect "store-tag-needs-store/$fe" 2 - "$OCULUS" $V2 --tag baseline
    # The trend of the store (two runs so far), then a recorded HTML report with its trend
    expect "trend-text/$fe" 0 - sh -c "out=\$(\"$OCULUS\" trend --store $BLT/store); [ \$? -eq 0 ] && [ \$(echo \"\$out\" | wc -l) -eq 3 ] && echo \"\$out\" | head -1 | grep -q '^Date  *Commit  *Findings  *New  *Fixed' && echo \"\$out\" | tail -1 | grep -q '  2    1      1  '"
    expect "trend-csv/$fe" 0 - sh -c "out=\$(\"$OCULUS\" trend --store $BLT/store --format csv --last 1); [ \$(echo \"\$out\" | wc -l) -eq 2 ] && echo \"\$out\" | tail -1 | grep -q ',2,1,1,0,1,'"
    expect "trend-json/$fe" 0 - sh -c "\"$OCULUS\" trend --store $BLT/store --format json | grep -q '\"mean_complexity\": 1.0'"
    expect "trend-html/$fe" 0 - sh -c "\"$OCULUS\" trend --store $BLT/store --format html -o $BLT/t.html && [ \$(grep -o '<figure class=\"chart\">' $BLT/t.html | wc -l) -eq 4 ] && grep -q '<table class=\"sortable\" id=\"trend-runs\">' $BLT/t.html"
    expect "trend-no-store/$fe" 2 - "$OCULUS" trend --store $BLT/nothing
    expect "store-html-trend/$fe" 0 - sh -c "\"$OCULUS\" $V2 --store $BLT/store --format html -o $BLT/r.html 2>/dev/null; [ \$? -eq 1 ] && grep -q '<h2 id=\"trend\" class=\"part\">Trend</h2><p class=\"muted\">3 recorded run' $BLT/r.html"
    rm -rf "$BLT"

    # Inline suppressions (tests/e2e/suppressions/calc.c): a justified
    # oculus-ignore on the line or alone on the line above takes the finding out;
    # one without a justification or for another rule does not.
    SUP="$(realpath tests/e2e/suppressions)"
    SUPT="$(mktemp -d)"
    expect "suppress-text/$fe" 0 - sh -c "out=\$(\"$OCULUS\" --frontend $fe --single-rule 11 $SUP/calc.c 2>$SUPT/err); [ \$? -eq 1 ] && [ \"\$(echo \"\$out\" | cut -d: -f2 | tr '\n' ' ')\" = '17 24 ' ] && grep -q 'calc.c:16: oculus-ignore without a justification suppresses nothing' $SUPT/err"
    expect "suppress-json/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 11 --format json $SUP/calc.c 2>/dev/null > $SUPT/r.json; [ \$(grep -c '\"justification\": \"kept to test' $SUPT/r.json) -eq 2 ]"
    expect "suppress-sarif/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 11 --format sarif $SUP/calc.c 2>/dev/null > $SUPT/r.sarif; [ \$(grep -c '\"suppressions\": \[ { \"kind\": \"inSource\", \"justification\": \"kept to test' $SUPT/r.sarif) -eq 2 ]"
    expect "suppress-html/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 11 --format html $SUP/calc.c 2>/dev/null > $SUPT/r.html; grep -q 'id=\"deviation-records\"' $SUPT/r.html && grep -q '<td>kept to test a comment on the line above</td>' $SUPT/r.html"
    expect "suppress-all-gone/$fe" 0 - sh -c "sed -e 's|// oculus-ignore OC-0011\$|// oculus-ignore OC-0011: justified now|' -e 's|OC-0248: names|OC-0011: names|' $SUP/calc.c > $SUPT/calc.c; out=\$(\"$OCULUS\" --frontend $fe --single-rule 11 $SUPT/calc.c 2>/dev/null); [ \$? -eq 0 ] && [ -z \"\$out\" ]"
    rm -rf "$SUPT"

    # Compliance overview (tests/e2e/compliance/guideline.json, a made-up guideline):
    # violated, with deviations, compliant and not checked.
    CG="$(realpath tests/e2e/compliance/guideline.json)"
    CMT="$(mktemp -d)"
    expect "compliance-violated/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 11 $SUP/calc.c --compliance $CG --format json -o $CMT/r.json 2>$CMT/err; [ \$? -eq 1 ] && grep -q 'compliance with Example guideline: 0 compliant, 0 with deviations, 2 violated, 2 not checked (of 4)' $CMT/err && grep -q '\"status\": \"violated\"' $CMT/r.json && grep -q '\"unchecked\": \[' $CMT/r.json && grep -q '\"OC-9999\"' $CMT/r.json"
    expect "compliance-deviations/$fe" 0 - sh -c "sed -e 's|// oculus-ignore OC-0011\$|// oculus-ignore OC-0011: justified now|' -e 's|OC-0248: names|OC-0011: names|' $SUP/calc.c > $CMT/calc.c; \"$OCULUS\" --frontend $fe --single-rule 11 $CMT/calc.c --compliance $CG 2>&1 >/dev/null | grep -q '0 compliant, 2 with deviations, 0 violated, 2 not checked'"
    expect "compliance-compliant/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 11 $FIX/short.cpp --compliance $CG --format html -o $CMT/r.html 2>$CMT/err; [ \$? -eq 0 ] && grep -q '2 compliant, 0 with deviations, 0 violated, 2 not checked' $CMT/err && grep -q '<h2 id=\"compliance\" class=\"part\">Compliance: Example guideline</h2>' $CMT/r.html && grep -q '<td class=\"state-absent\">compliant</td>' $CMT/r.html"
    # per OC rule that ran: how deep it checks against what a complete check needs, and the variants not found yet
    expect "compliance-depth/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 11 $FIX/short.cpp --compliance $CG --format json 2>/dev/null | grep -q '\"OC-0011: T[0-4] of T3\"'"
    expect "compliance-missing/$fe" 2 - "$OCULUS" --frontend $fe $SUP/calc.c --compliance $CMT/none.json
    rm -rf "$CMT"

    # Incremental analysis (--cache): unchanged units come from the cache with
    # the same report; a changed source, a changed header and other settings
    # scan again.
    CT="$(mktemp -d)"
    cp "$BL/v1/calc.c" "$CT/a.c"; cp "$SUP/calc.c" "$CT/b.c"; cp -r "$FB" "$CT/fb"
    CA="--frontend $fe --single-rule 11 $CT/a.c $CT/b.c"
    "$OCULUS" $CA > "$CT/plain.txt" 2>/dev/null
    expect "cache-first/$fe" 0 - sh -c "out=\$(\"$OCULUS\" $CA --cache $CT/c 2>$CT/err); [ \$? -eq 1 ] && [ \"\$out\" = \"\$(cat $CT/plain.txt)\" ] && grep -q 'cache $CT/c: 0 unit(s) unchanged, 2 scanned' $CT/err"
    expect "cache-hit/$fe" 0 - sh -c "out=\$(\"$OCULUS\" $CA --cache $CT/c 2>$CT/err); [ \$? -eq 1 ] && [ \"\$out\" = \"\$(cat $CT/plain.txt)\" ] && grep -q 'cache $CT/c: 2 unit(s) unchanged, 0 scanned' $CT/err"
    cp "$BL/v2/calc.c" "$CT/a.c"
    "$OCULUS" $CA > "$CT/plain2.txt" 2>/dev/null
    expect "cache-changed-source/$fe" 0 - sh -c "out=\$(\"$OCULUS\" $CA --cache $CT/c 2>$CT/err); [ \"\$out\" = \"\$(cat $CT/plain2.txt)\" ] && ! cmp -s $CT/plain.txt $CT/plain2.txt && grep -q 'cache $CT/c: 1 unit(s) unchanged, 1 scanned' $CT/err"
    expect "cache-other-rule/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 380 $CT/a.c $CT/b.c --cache $CT/c 2>&1 >/dev/null | grep -q '0 unit(s) unchanged, 2 scanned'"
    CF="--frontend $fe -I $CT/fb/inc -D WITH_FIELDS --std c11 $CT/fb/main.c --cache $CT/c"
    "$OCULUS" $CF >/dev/null 2>&1
    expect "cache-header-same/$fe" 0 - sh -c "\"$OCULUS\" $CF 2>&1 >/dev/null | grep -q '1 unit(s) unchanged, 0 scanned'"
    echo "/* changed */" >> "$CT/fb/inc/defs.h"
    expect "cache-header-changed/$fe" 0 - sh -c "\"$OCULUS\" $CF 2>&1 >/dev/null | grep -q '0 unit(s) unchanged, 1 scanned'"
    "$OCULUS" $CA --cache $CT/c >/dev/null 2>&1; "$OCULUS" $CA --format html 2>/dev/null | sed "s/Analysis time [^<]*//" > $CT/plain.html
    expect "cache-html/$fe" 0 - sh -c "\"$OCULUS\" $CA --cache $CT/c --format html 2>$CT/err | sed 's/Analysis time [^<]*//' > $CT/r.html; grep -q '2 unit(s) unchanged' $CT/err && grep -q 'id=\"metrics\"' $CT/r.html && cmp -s $CT/r.html $CT/plain.html"
    rm -rf "$CT"

    # Automatic fixes (doc/autofix.md, tests/e2e/fixes): the dry run's diff and
    # --fix give the expected file, which still compiles and has nothing left to fix.
    FXD=tests/e2e/fixes
    FXT="$(mktemp -d)"
    cp "$FXD/token_fixes.cpp" "$FXT/token_fixes.cpp"
    expect "fix-dry-run/$fe" 1 - sh -c "\"$OCULUS\" --frontend $fe --std c++17 --fix-dry-run $FXT/token_fixes.cpp 2>/dev/null > $FXT/fix.diff"
    expect "fix-diff-applies/$fe" 0 - sh -c "patch -s -o $FXT/patched.cpp $FXT/token_fixes.cpp < $FXT/fix.diff && diff $FXD/token_fixes.fixed.cpp $FXT/patched.cpp"
    expect "fix-unchanged-by-dry-run/$fe" 0 - cmp "$FXD/token_fixes.cpp" "$FXT/token_fixes.cpp"
    expect "fix/$fe" 1 - sh -c "\"$OCULUS\" --frontend $fe --std c++17 --fix $FXT/token_fixes.cpp > /dev/null 2>&1"
    expect "fix-result/$fe" 0 - diff "$FXD/token_fixes.fixed.cpp" "$FXT/token_fixes.cpp"
    expect "fix-nothing-left/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c++17 --fix-dry-run $FXT/token_fixes.cpp 2>/dev/null"
    expect "fix-compiles/$fe" 0 - "$("${LLVM_CONFIG:-llvm-config}" --bindir)/clang++" -std=c++17 -fsyntax-only "$FXT/token_fixes.cpp"
    expect "fix-rules-filter/$fe" 0 - fix_rules_filter "$fe" "$FXD/token_fixes.cpp"
    expect "fix-rules-unknown/$fe" 2 - sh -c "\"$OCULUS\" --frontend $fe --fix --fix-rules 108 $FXD/token_fixes.cpp 2>/dev/null"
    expect "fix-and-dry-run/$fe" 2 - sh -c "\"$OCULUS\" --frontend $fe --fix --fix-dry-run $FXD/token_fixes.cpp 2>/dev/null"
    # OC-0109: nested bodies end at the same place, so the first run braces the
    # outer one and the second run the inner one.
    cp "$FXD/brace_fixes.c" "$FXT/brace_fixes.c"
    expect "fix-braces/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c11 --fix --fix-rules 109 $FXT/brace_fixes.c > /dev/null 2>&1; exit 0"
    expect "fix-braces-result/$fe" 0 - diff "$FXD/brace_fixes.fixed.c" "$FXT/brace_fixes.c"
    expect "fix-braces-again/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c11 --fix --fix-rules 109 $FXT/brace_fixes.c > /dev/null 2>&1; exit 0"
    expect "fix-braces-second/$fe" 0 - diff "$FXD/brace_fixes.second.c" "$FXT/brace_fixes.c"
    expect "fix-braces-none-left/$fe" 1 - sh -c "\"$OCULUS\" --frontend $fe --std c11 --single-rule 109 $FXT/brace_fixes.c 2>/dev/null | grep -q OC-0109"
    # OC-0254 and OC-0103: the frontend picks the named cast and the comparison.
    cp "$FXD/casts_conditions.cpp" "$FXT/casts_conditions.cpp"
    cp "$FXD/conditions.c" "$FXT/conditions.c"
    expect "fix-casts/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c++17 --fix --fix-rules 103,254 $FXT/casts_conditions.cpp > /dev/null 2>&1; exit 0"
    expect "fix-casts-result/$fe" 0 - diff "$FXD/casts_conditions.fixed.cpp" "$FXT/casts_conditions.cpp"
    expect "fix-casts-compile/$fe" 0 - "$("${LLVM_CONFIG:-llvm-config}" --bindir)/clang++" -std=c++17 -fsyntax-only "$FXT/casts_conditions.cpp"
    expect "fix-conditions-c/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c11 --fix --fix-rules 103 $FXT/conditions.c > /dev/null 2>&1; exit 0"
    expect "fix-conditions-c-result/$fe" 0 - diff "$FXD/conditions.fixed.c" "$FXT/conditions.c"
    expect "fix-conditions-c-compile/$fe" 0 - "$("${LLVM_CONFIG:-llvm-config}" --bindir)/clang" -std=c11 -fsyntax-only "$FXT/conditions.c"
    # OC-0260 by default; OC-0352 and OC-0126 only when named.
    cp "$FXD/const_locals.cpp" "$FXT/const_locals.cpp"
    expect "fix-const/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c++17 --fix $FXT/const_locals.cpp > /dev/null 2>&1; exit 0"
    expect "fix-const-result/$fe" 0 - diff "$FXD/const_locals.fixed.cpp" "$FXT/const_locals.cpp"
    expect "fix-const-compile/$fe" 0 - "$("${LLVM_CONFIG:-llvm-config}" --bindir)/clang++" -std=c++17 -fsyntax-only "$FXT/const_locals.cpp"
    cp "$FXD/init_discard.c" "$FXT/init_discard.c"
    cp "$FXD/init_discard.cpp" "$FXT/init_discard.cpp"
    expect "fix-optin-not-default/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c11 --fix $FXT/init_discard.c > /dev/null 2>&1; cmp -s $FXD/init_discard.c $FXT/init_discard.c"
    expect "fix-optin-c/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c11 --fix --fix-rules 126,352 $FXT/init_discard.c > /dev/null 2>&1; exit 0"
    expect "fix-optin-c-result/$fe" 0 - diff "$FXD/init_discard.fixed.c" "$FXT/init_discard.c"
    expect "fix-optin-c-compile/$fe" 0 - "$("${LLVM_CONFIG:-llvm-config}" --bindir)/clang" -std=c11 -fsyntax-only "$FXT/init_discard.c"
    expect "fix-optin-cpp/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c++17 --fix --fix-rules 126,352 $FXT/init_discard.cpp > /dev/null 2>&1; exit 0"
    expect "fix-optin-cpp-result/$fe" 0 - diff "$FXD/init_discard.fixed.cpp" "$FXT/init_discard.cpp"
    expect "fix-optin-cpp-compile/$fe" 0 - "$("${LLVM_CONFIG:-llvm-config}" --bindir)/clang++" -std=c++17 -fsyntax-only "$FXT/init_discard.cpp"
    rm -rf "$FXT"

    if tests/run_catalog.sh "$OCULUS" $fe; then :; else fails=$((fails + 1)); fi
done

# oculus format (src/format): the expected layout, --check, -i, idempotence; on
# every catalogue example the layout keeps the tokens (no exit 2) and a second
# run changes nothing.
FMD=tests/e2e/format
expect format-stdout 0 "$FMD/formatted.cpp" "$OCULUS" format "$FMD/messy.cpp"
expect format-check-messy 1 - sh -c "\"$OCULUS\" format --check $FMD/messy.cpp > /dev/null"
expect format-check-clean 0 - "$OCULUS" format --check "$FMD/formatted.cpp"
FMT="$(mktemp -d)"
cp "$FMD/messy.cpp" "$FMT/messy.cpp"
expect format-in-place 0 - "$OCULUS" format -i "$FMT/messy.cpp"
expect format-in-place-result 0 - diff "$FMD/formatted.cpp" "$FMT/messy.cpp"
expect format-usage 2 - sh -c "\"$OCULUS\" format 2>/dev/null"
expect format-tabs 0 - format_with_tabs "$FMT" "$FMD/messy.cpp"
mkdir -p "$FMT/catalog"
n=0
for src in $(find tests/catalog -type f \( -name '*.c' -o -name '*.cpp' -o -name '*.h' -o -name '*.hpp' \) | sort); do
    n=$((n + 1)); cp "$src" "$FMT/catalog/$n.${src##*.}"
done
expect format-catalog-tokens 0 - "$OCULUS" format -i $FMT/catalog/*
expect format-catalog-idempotent 0 - "$OCULUS" format --check $FMT/catalog/*
rm -rf "$FMT"

# `oculus testgen` (doc/testgen.md): suite and harness of tests/testgen/sample,
# built, recorded and checked; a mutant of the sample must fail.
expect testgen 0 - sh -c "bash tests/testgen/run_testgen.sh \"$OCULUS\" >/dev/null"

# `oculus flow-stats`: the control flow graphs of both frontends and reaching
# definitions on them (src/flow); two reads may see no value in reads.c.
for fe in inproc json; do
    expect "flow-stats/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe flow-stats tests/e2e/flow/reads.c | grep -q 'functions 4 blocks 21 events 25 definitions 5 rounds 9 unset-reads 2 '"
done
expect flow-stats-usage 2 - "$OCULUS" flow-stats

# The library model of the catalogue becomes the table of the path engine
# (tools/gen_library_model.aiml).
libgen="$(mktemp -d)"
expect lib-model 0 - sh -c "aiml tools/gen_library_model.aiml -- $libgen/table.aiml tests/e2e/lib/model.json && grep 'table.set' $libgen/table.aiml | tr -d ' \\n' | grep -qxF -- '-call:[table.set,\"take\",1090519040]-call:[table.set,\"drop\",257]-call:[table.set,\"grow\",1073872896]-call:[table.set,\"store\",33554432]'"
expect lib-model-twice 1 - aiml tools/gen_library_model.aiml -- "$libgen/twice.aiml" tests/e2e/lib/twice.json
expect lib-model-usage 2 - aiml tools/gen_library_model.aiml -- "$libgen/none.aiml"
rm -rf "$libgen"
# The path engine behind OC-0422 (src/flow/path_engine.aiml): tests that agree
# or disagree, a switch, the arms of a conditional, a copy; and nothing where the
# conditions rule the null path out.
for fe in inproc json; do
    expect "paths-null/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 422 tests/e2e/flow/paths_null.c 2>/dev/null | cut -d: -f2,3 | tr '\\n' ' ' | grep -qx '13:16 27:16 38:16 48:5 '"
    expect "paths-clean/$fe" 0 - "$OCULUS" --frontend "$fe" --single-rule 422 tests/e2e/flow/paths_clean.c
    # where the reported state comes from: behind the message, in JSON, and as a SARIF code flow
    expect "paths-origin/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 422 tests/e2e/flow/paths_null.c 2>/dev/null | sed -n 's/.*(\\(.*\\))\$/\\1/p' | tr '\\n' '|' | grep -qx '8:16: set to null here|22:9: found null by this test|36:16: set to null here|46:10: this value is null in some cases|'"
    expect "paths-origin-sarif/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 447 --format sarif tests/e2e/flow/paths_memory.c 2>/dev/null | grep -c '\"codeFlows\".*\"startLine\": 10, \"startColumn\": 14 .*\"released here\".*\"startLine\": 13, \"startColumn\": 17' | grep -qx 1"
    expect "paths-certainty/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 422 --format json tests/e2e/flow/paths_null.c 2>/dev/null | grep '\"certainty\"' | sort | uniq -c | tr -s ' ' | tr '\\n' '|' | grep -qx ' 1 \"certainty\": \"may\"| 3 \"certainty\": \"must\"|'"
    expect "paths-origin-json/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --single-rule 447 --format json tests/e2e/flow/paths_memory.c 2>/dev/null | grep -c '\"origin_note\": \"released here\"' | grep -qx 3"
    # released memory that is read (OC-0447) and a return that still holds memory or a stream (OC-0172)
    expect "paths-memory/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_memory.c 2>/dev/null | grep -E 'OC-(0447|0172|0422)' | cut -d: -f2-4 | tr -d ' ' | tr '\\n' ' ' | grep -qx '13:17:OC-0447 23:12:OC-0447 31:16:OC-0447 47:12:OC-0172 57:1:OC-0172 '"
    # function summaries: helpers that return null, read through or release their argument or hand out memory;
    # and helpers that do not return, only return for a non-null argument, or keep the pointer
    expect "paths-calls/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_calls.c 2>/dev/null | grep -E 'OC-(0447|0172|0422)' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '19:5:OC-0422 31:22:OC-0422 43:12:OC-0447 60:12:OC-0172 '"
    # divisors: zero on a path, behind a test that leaves zero in, after a loop that never ran, after a test that found zero
    expect "paths-divide/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_divide.c 2>/dev/null | grep -E 'OC-0445' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '10:20:OC-0445 18:20:OC-0445 28:18:OC-0445 37:20:OC-0445 '"
    # shift amounts: the width on a path, a test that allows the width, a loop that runs one too far
    expect "paths-shift/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_shift.c 2>/dev/null | grep -E 'OC-0091' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '12:21:OC-0091 20:18:OC-0091 28:23:OC-0091 '"
    # reads of a local that a path reaches unset: a loop that may not run, a flag that does not cover the case
    expect "paths-unset/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_unset.c 2>/dev/null | grep -E 'OC-0060' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '12:12:OC-0060 27:16:OC-0060 '"
    # freed pointers that are an object's address on a path, were moved, or come from a helper that returns an object
    expect "paths-free/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_free.c 2>/dev/null | grep -E 'OC-0173' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '18:10:OC-0173 31:10:OC-0173 43:10:OC-0173 '"
    # fields of a local record: null in some cases, zero from the brace list, never set
    expect "paths-fields/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_fields.c 2>/dev/null | grep -E 'OC-(0422|0445|0060)' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '17:19:OC-0422 29:20:OC-0445 36:12:OC-0060 '"
    # fields behind a pointer: used after free, null by a test; not after a call, a store or a new pointer
    expect "paths-arrow/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_arrow.c 2>/dev/null | grep -E 'OC-(0422|0447|0172|0173)' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '15:5:OC-0447 24:27:OC-0422 '"
    # attributes: a null argument for a nonnull parameter, returns_nonnull needs no test, malloc gives memory that may be null and has to be released
    expect "paths-attrs/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_attrs.c 2>/dev/null | grep -E 'OC-(0422|0447|0172|0173)' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '20:14:OC-0422 32:5:OC-0422 43:12:OC-0172 '"
    # errno not reset before a call that sets it: inside a helper the caller tests after, on one branch only; correlated conditions are fine
    expect "paths-errno/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_errno.c 2>/dev/null | grep -E 'OC-0214' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '52:13:OC-0214 6:12:OC-0214 '"
    # a pointer to a local object of a block that has ended: branch, copy, nested block, the next round of a loop
    expect "paths-lifetime/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_lifetime.c 2>/dev/null | grep -E 'OC-0335' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '11:12:OC-0335 23:12:OC-0335 35:19:OC-0335 59:18:OC-0335 '"
    # signed int operations that overflow on one path: branch, compound, product, negation, constant first, constants given to a helper; wide types and other paths are fine
    expect "paths-overflow/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_overflow.c 2>/dev/null | grep -E 'OC-(0444|0130)' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '12:12:OC-0444 18:5:OC-0444 30:12:OC-0444 39:12:OC-0444 45:12:OC-0444 73:12:OC-0444 89:18:OC-0130 '"
    # an index outside an array of known size on a path or past a test; one past the end as an address, guarded and compared indexes are fine
    expect "paths-index/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_index.c 2>/dev/null | grep -E 'OC-0130' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '12:19:OC-0130 20:25:OC-0130 32:19:OC-0130 69:19:OC-0130 '"
    # a local char array read as a string without a null: overwritten terminator, strncpy, memcpy, printf %s; terminated, bounded and padded are fine
    expect "paths-terminator/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_terminator.c 2>/dev/null | grep -E 'OC-0474' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '13:19:OC-0474 20:16:OC-0474 27:19:OC-0474 33:32:OC-0474 '"
    # a string copied with its null into malloc(strlen(s)): direct, through a length variable and a pointer copy; one byte more is fine
    expect "paths-short/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_short.c 2>/dev/null | grep -E 'OC-0473' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '11:22:OC-0473 24:18:OC-0473 '"
    # a C++ assert ends the paths on which its condition fails
    expect "paths-assert/$fe" 1 - sh -c "\"$OCULUS\" --frontend $fe --std c++17 tests/e2e/flow/paths_assert.cpp 2>/dev/null | grep -E 'OC-(0091|0445)'"
    # memory from a new expression given to free; delete, a deleting helper and nothrow new are fine
    expect "paths-new/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --std c++17 tests/e2e/flow/paths_new.cpp 2>/dev/null | grep -E 'OC-(0173|0422|0447|0172)' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '17:15:OC-0173 25:15:OC-0173 '"
    # the address of a local without a value goes to a helper that reads through it first
    expect "paths-address/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_address.c 2>/dev/null | grep -E 'OC-0060' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '19:20:OC-0060 25:17:OC-0060 '"
    # results of helpers as divisor and shift amount: zero on some path, the width on every path
    expect "paths-results/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/flow/paths_results.c 2>/dev/null | grep -E 'OC-(0445|0091)' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '24:20:OC-0445 29:18:OC-0091 35:18:OC-0091 '"
    # library_model of oculus.json: the project's allocator, its free and a function that writes through its argument
    expect "paths-model/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe --config tests/e2e/model/oculus.json tests/e2e/model/alloc.c 2>/dev/null | grep -E 'OC-(0422|0447|0172|0173)' | cut -d: -f2-4 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '11:5:OC-0422 22:12:OC-0447 32:12:OC-0172 44:14:OC-0422 '"
    expect "paths-model-none/$fe" 1 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/model/alloc.c 2>/dev/null | grep -E 'OC-(0422|0447|0172|0173)'"
    # across units: a null result and a release of a function another unit defines; one unit alone reports neither
    xunit="$(mktemp -d)"
    printf '[\n{"directory":"%s","file":"use.c","arguments":["clang","-std=c11","-c","use.c"]},\n{"directory":"%s","file":"store.c","arguments":["clang","-std=c11","-c","store.c"]}\n]\n' "$PWD/tests/e2e/xunit" "$PWD/tests/e2e/xunit" > "$xunit/compile_commands.json"
    expect "paths-xunit/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe -p $xunit 2>/dev/null | grep -E 'use.c:.*OC-(0422|0447|0172)' | sed 's/.*use.c://' | cut -d: -f1-3 | tr -d ' ' | sort | tr '\\n' ' ' | grep -qx '11:5:OC-0422 22:13:OC-0447 '"
    expect "paths-xunit-number/$fe" 0 - sh -c "\"$OCULUS\" --frontend $fe -p $xunit 2>/dev/null | grep -E 'use.c:.*OC-0091' | sed 's/.*use.c://' | cut -d: -f1-3 | tr -d ' ' | tr '\\n' ' ' | grep -qx '45:18:OC-0091 '"
    expect "paths-xunit-alone/$fe" 1 - sh -c "\"$OCULUS\" --frontend $fe tests/e2e/xunit/use.c 2>/dev/null | grep -E 'OC-(0422|0447|0172)'"
    rm -rf "$xunit"
done

# Without its JSON worker oculus must fail the unit, not report it clean.
lonely="$(mktemp -d)"
mkdir -p "$lonely/bin" "$lonely/lib"
cp "$OCULUS" "$lonely/bin/oculus"
cp "$(dirname "$OCULUS")/../lib/liboculus_clang.so" "$lonely/lib/"
expect no-worker 2 - "$lonely/bin/oculus" "$FIX/short.cpp" --frontend json
rm -rf "$lonely"

if [ "$fails" -gt 0 ]; then echo "$fails test(s) failed"; exit 1; fi
echo "all tests passed"
