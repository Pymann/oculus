#!/usr/bin/env bash
# End-to-end check of `oculus testgen` (doc/testgen.md) on tests/testgen/sample:
#   1. the generated suite equals tests/testgen/expected_sensor.yaml, and a second
#      run into a fresh directory writes the same bytes (deterministic);
#   2. the harness and the runtime build into a test binary (with coverage when
#      clang and llvm-profdata are there);
#   3. --record fills the expectation tensors, a second --record changes nothing,
#      and the normal run passes every cell;
#   4. running testgen again keeps the recorded expectations;
#   5. a changed limit in a copy of the sample makes the run fail (exit 1);
#   6. `oculus testgen report` makes the HTML report of both runs (exit 0 and 1),
#      with the coverage as LCOV when there is one.  TESTGEN_REPORT=FILE.html keeps
#      the report (and FILE_mutant.html).
#   7. tests/testgen/sample_c (floating point, strings, structs by value and by
#      pointer, out pointers, globals, a function pointer, a fixed array) from a
#      file list: the suite equals expected_controller.yaml, the harness builds
#      with -Werror, record and check pass without a crash, and a mutant of the
#      clamp in ctl_sample is caught.
#   8. tests/testgen/sample_cpp (C++: namespaces, overloads, references, methods
#      with an object built through the constructor, a fake for an abstract
#      class, exceptions as `throws`): the suite equals expected_meter.yaml, the
#      C++ harness builds with -Werror, record and check pass without a crash, and
#      a mutant of the clamp in meter::poll is caught.
#   8b. tests/testgen/sample_cpp/holders.cpp (smart pointers, std::optional,
#      std::map, a union, T **, void *): the suite equals expected_holders.yaml,
#      the harness builds, record and check pass, a mutant is caught.
#   9. tests/testgen/sample_tpl (templates and std types, with the instantiations
#      of its oculus.json): the suite equals expected_stats.yaml, the harness
#      builds with -Werror, record and check pass, and a mutant of stats::label
#      is caught.
#  10. tests/testgen/sample_stub/pump.c (stub arguments, return sequences): the
#      suite equals expected_pump.yaml, the recorded suite holds the stubs'
#      arguments, the hand-written prime_sequence.yaml passes, and a mutant of
#      the argument and one of the retry loop are caught.
# Usage: tests/testgen/run_testgen.sh OCULUS   (exit 0 when all checks pass)
set -u
OCULUS="$(realpath "$1")"
HERE="$(cd "$(dirname "$0")" && pwd)"
SAMPLE="$HERE/sample"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
CC="${CC:-$(command -v clang || command -v cc)}"
fails=0
fail() { echo "FAIL testgen: $*"; fails=$((fails + 1)); }

db() { # db DIR SOURCE_DIR: a compilation database for sensor.c in SOURCE_DIR
    mkdir -p "$1"
    printf '[\n  { "directory": "%s", "file": "sensor.c", "arguments": ["cc", "-std=c99", "-c", "sensor.c"] }\n]\n' "$2" > "$1/compile_commands.json"
}
db "$WORK/build" "$SAMPLE"

"$OCULUS" testgen -p "$WORK/build" -o "$WORK/one" 2>"$WORK/said.txt" || fail "generate: exit $? ($(cat "$WORK/said.txt"))"
"$OCULUS" testgen -p "$WORK/build" -o "$WORK/two" 2>/dev/null || fail "generate again: exit $?"
diff -u "$HERE/expected_sensor.yaml" "$WORK/one/sensor.yaml" || fail "suite differs from expected_sensor.yaml"
cmp -s "$WORK/one/sensor.yaml" "$WORK/two/sensor.yaml" || fail "suite not deterministic"
cmp -s "$WORK/one/sensor_harness.c" "$WORK/two/sensor_harness.c" || fail "harness not deterministic"
# A file list instead of a compilation database, as for the analysis.
"$OCULUS" testgen --std c99 -I "$SAMPLE" -o "$WORK/list" "$SAMPLE/sensor.c" 2>/dev/null || fail "generate from a file list: exit $?"
cmp -s "$WORK/one/sensor.yaml" "$WORK/list/sensor.yaml" || fail "the suite from a file list differs"

cover=()
if "$CC" --version 2>/dev/null | grep -q clang && command -v llvm-profdata >/dev/null; then
    cover=(-fprofile-instr-generate -fcoverage-mapping)
fi
build() { # build OUT_DIR SOURCE_DIR
    "$CC" -std=c99 -Wall -Wextra -Werror -I"$1" -I"$2" "${cover[@]}" \
        "$1/sensor_harness.c" "$1/oc_testrt.c" -o "$1/sensor_test"
}
build "$WORK/one" "$SAMPLE" || { fail "build"; exit 1; }

cd "$WORK/one" || exit 1
export LLVM_PROFILE_FILE="$WORK/prof/run-%m.profraw"
./sensor_test --suite sensor.yaml --record --quiet || fail "record: exit $?"
cp sensor.yaml recorded.yaml
./sensor_test --suite sensor.yaml --record --quiet || fail "record again: exit $?"
cmp -s sensor.yaml recorded.yaml || fail "a second --record changed the suite"
./sensor_test --suite sensor.yaml --result result.json --quiet || fail "check: exit $?"
grep -q '"failed": [1-9]' result.json && fail "check: failed cells in result.json"

"$OCULUS" testgen -p "$WORK/build" -o "$WORK/one" 2>/dev/null || fail "regenerate: exit $?"
cmp -s sensor.yaml recorded.yaml || fail "regenerating dropped the recorded expectations"

# A mutant: the upper limit 125 becomes 126.  The recorded tensors must catch it.
mkdir -p "$WORK/mutant"
cp "$SAMPLE"/*.h "$WORK/mutant/"
sed 's/#define TEMP_MAX 125/#define TEMP_MAX 126/' "$SAMPLE/sensor.c" > "$WORK/mutant/sensor.c"
mkdir -p "$WORK/mutant_out"
cp "$WORK/one/sensor_harness.c" "$WORK/one/oc_testrt.c" "$WORK/one/oc_testrt.h" "$WORK/mutant_out/"
cp recorded.yaml "$WORK/mutant_out/sensor.yaml"
build "$WORK/mutant_out" "$WORK/mutant" || fail "build mutant"
(cd "$WORK/mutant_out" && ./sensor_test --suite sensor.yaml --result result.json --quiet >/dev/null)
[ $? -eq 1 ] || fail "the mutant TEMP_MAX 126 was not caught"
"$OCULUS" testgen report -o "$WORK/mutant.html" "$WORK/mutant_out/result.json"
[ $? -eq 1 ] || fail "report: the failed cells of the mutant must give exit 1"
grep -q 'outside\|expected 125' "$WORK/mutant.html" || fail "report: the mutant's failures are not listed"

# The HTML report of the check run, with the coverage when there is one.
lcov=()
if [ ${#cover[@]} -gt 0 ]; then
    llvm-profdata merge -o "$WORK/all.profdata" "$WORK"/prof/run-*.profraw
    llvm-cov report "$WORK/one/sensor_test" -instr-profile="$WORK/all.profdata" "$SAMPLE/sensor.c" | tail -1
    llvm-cov export -format=lcov "$WORK/one/sensor_test" -instr-profile="$WORK/all.profdata" "$SAMPLE/sensor.c" > "$WORK/cover.info"
    lcov=(--coverage "$WORK/cover.info")
fi
"$OCULUS" testgen report "${lcov[@]}" -o "$WORK/report.html" "$WORK/one/result.json" || fail "report: exit $?"
grep -q '<b>202</b>cells' "$WORK/report.html" || fail "report: not 202 cells"
[ -n "${TESTGEN_REPORT:-}" ] && cp "$WORK/report.html" "$TESTGEN_REPORT" && cp "$WORK/mutant.html" "${TESTGEN_REPORT%.html}_mutant.html"
# 7. The C sample with every parameter shape of doc/testgen.md section 4.
SAMPLE_C="$HERE/sample_c"
"$OCULUS" testgen --std c99 -I "$SAMPLE_C" -o "$WORK/ctl" "$SAMPLE_C/controller.c" 2>/dev/null || fail "controller: generate: exit $?"
diff -u "$HERE/expected_controller.yaml" "$WORK/ctl/controller.yaml" || fail "controller: suite differs from expected_controller.yaml"
build_c() { # build_c OUT_DIR SOURCE_DIR
    "$CC" -std=c99 -Wall -Wextra -Werror -I"$1" -I"$2" "${cover[@]}" \
        "$1/controller_harness.c" "$1/oc_testrt.c" -o "$1/controller_test"
}
build_c "$WORK/ctl" "$SAMPLE_C" || fail "controller: build"
(cd "$WORK/ctl" && ./controller_test --suite controller.yaml --record --quiet) || fail "controller: record: exit $?"
(cd "$WORK/ctl" && ./controller_test --suite controller.yaml --result result.json --quiet) || fail "controller: check: exit $?"
grep -q '"crashed": [1-9]' "$WORK/ctl/result.json" && fail "controller: crashed cells"
mkdir -p "$WORK/ctl_mutant" "$WORK/ctl_mutant_out"
cp "$SAMPLE_C"/*.h "$WORK/ctl_mutant/"
sed 's/value > 1000 ? 1000 : value/value > 1001 ? 1001 : value/' "$SAMPLE_C/controller.c" > "$WORK/ctl_mutant/controller.c"
cp "$WORK/ctl/controller_harness.c" "$WORK/ctl/oc_testrt.c" "$WORK/ctl/oc_testrt.h" "$WORK/ctl/controller.yaml" "$WORK/ctl_mutant_out/"
build_c "$WORK/ctl_mutant_out" "$WORK/ctl_mutant" || fail "controller: build mutant"
(cd "$WORK/ctl_mutant_out" && ./controller_test --suite controller.yaml --quiet >/dev/null)
[ $? -eq 1 ] || fail "controller: the mutant clamp 1001 was not caught"
"$OCULUS" testgen report -o "$WORK/ctl.html" "$WORK/ctl/result.json" || fail "controller: report: exit $?"
[ -n "${TESTGEN_REPORT:-}" ] && cp "$WORK/ctl.html" "${TESTGEN_REPORT%.html}_controller.html"

# 8. The C++ sample: the harness is C++, the runtime stays C.
SAMPLE_CPP="$HERE/sample_cpp"
CXX="${CXX:-$(command -v clang++ || command -v c++)}"
"$OCULUS" testgen --std c++17 -I "$SAMPLE_CPP" -o "$WORK/cpp" "$SAMPLE_CPP/meter.cpp" 2>/dev/null || fail "meter: generate: exit $?"
diff -u "$HERE/expected_meter.yaml" "$WORK/cpp/meter.yaml" || fail "meter: suite differs from expected_meter.yaml"
build_cpp() { # build_cpp OUT_DIR SOURCE_DIR
    "$CC" -std=c99 -Wall -Wextra -Werror -c "$1/oc_testrt.c" -o "$1/oc_testrt.o" &&
    "$CXX" -std=c++17 -Wall -Wextra -Werror -I"$1" -I"$2" "${cover[@]}" \
        "$1/meter_harness.cpp" "$1/oc_testrt.o" -o "$1/meter_test"
}
build_cpp "$WORK/cpp" "$SAMPLE_CPP" || fail "meter: build"
(cd "$WORK/cpp" && ./meter_test --suite meter.yaml --record --quiet) || fail "meter: record: exit $?"
(cd "$WORK/cpp" && ./meter_test --suite meter.yaml --result result.json --quiet) || fail "meter: check: exit $?"
grep -q '"crashed": [1-9]' "$WORK/cpp/result.json" && fail "meter: crashed cells"
grep -q 'std::overflow_error' "$WORK/cpp/meter.yaml" || fail "meter: the overflow_error of checked_div was not recorded"
mkdir -p "$WORK/cpp_mutant" "$WORK/cpp_mutant_out"
cp "$SAMPLE_CPP"/*.hpp "$WORK/cpp_mutant/"
sed 's/value > 100 ? 100 : value/value > 101 ? 101 : value/' "$SAMPLE_CPP/meter.cpp" > "$WORK/cpp_mutant/meter.cpp"
cp "$WORK/cpp/meter_harness.cpp" "$WORK/cpp/oc_testrt.c" "$WORK/cpp/oc_testrt.h" "$WORK/cpp/meter.yaml" "$WORK/cpp_mutant_out/"
build_cpp "$WORK/cpp_mutant_out" "$WORK/cpp_mutant" || fail "meter: build mutant"
(cd "$WORK/cpp_mutant_out" && ./meter_test --suite meter.yaml --quiet >/dev/null)
[ $? -eq 1 ] || fail "meter: the mutant clamp 101 was not caught"
"$OCULUS" testgen report -o "$WORK/cpp.html" "$WORK/cpp/result.json" || fail "meter: report: exit $?"
[ -n "${TESTGEN_REPORT:-}" ] && cp "$WORK/cpp.html" "${TESTGEN_REPORT%.html}_meter.html"

# 8b. Holders, unions and pointers to pointers.
"$OCULUS" testgen --std c++17 -I "$SAMPLE_CPP" -o "$WORK/hold" "$SAMPLE_CPP/holders.cpp" 2>/dev/null || fail "holders: generate: exit $?"
diff -u "$HERE/expected_holders.yaml" "$WORK/hold/holders.yaml" || fail "holders: suite differs from expected_holders.yaml"
build_hold() { # build_hold OUT_DIR SOURCE_DIR
    "$CC" -std=c99 -Wall -Wextra -Werror -c "$1/oc_testrt.c" -o "$1/oc_testrt.o" &&
    "$CXX" -std=c++17 -Wall -Wextra -Werror -I"$1" -I"$2" "${cover[@]}" \
        "$1/holders_harness.cpp" "$1/oc_testrt.o" -o "$1/holders_test"
}
build_hold "$WORK/hold" "$SAMPLE_CPP" || fail "holders: build"
(cd "$WORK/hold" && ./holders_test --suite holders.yaml --record --quiet) || fail "holders: record: exit $?"
(cd "$WORK/hold" && ./holders_test --suite holders.yaml --result result.json --quiet) || fail "holders: check: exit $?"
grep -q '"crashed": [1-9]' "$WORK/hold/result.json" && fail "holders: crashed cells"
# a map to strings: the key "name" finds the value, whose length is returned
sed -n '/^  holders::alias_length:/,$p' "$WORK/hold/holders.yaml" | grep -q -- '- \[0, 1, 5, 72, 6, 4\]' || fail "holders: alias_length"
mkdir -p "$WORK/hold_mutant" "$WORK/hold_mutant_out"
cp "$SAMPLE_CPP"/*.hpp "$WORK/hold_mutant/"
sed 's/config->limit + 10/config->limit + 11/' "$SAMPLE_CPP/holders.cpp" > "$WORK/hold_mutant/holders.cpp"
cp "$WORK/hold/holders_harness.cpp" "$WORK/hold/oc_testrt.c" "$WORK/hold/oc_testrt.h" "$WORK/hold/holders.yaml" "$WORK/hold_mutant_out/"
build_hold "$WORK/hold_mutant_out" "$WORK/hold_mutant" || fail "holders: build mutant"
(cd "$WORK/hold_mutant_out" && ./holders_test --suite holders.yaml --quiet >/dev/null)
[ $? -eq 1 ] || fail "holders: the mutant limit + 11 was not caught"
"$OCULUS" testgen report -o "$WORK/hold.html" "$WORK/hold/result.json" || fail "holders: report: exit $?"
[ -n "${TESTGEN_REPORT:-}" ] && cp "$WORK/hold.html" "${TESTGEN_REPORT%.html}_holders.html"

# 9. Templates and std types, instantiations from testgen.instantiate.
SAMPLE_TPL="$HERE/sample_tpl"
"$OCULUS" testgen --config "$SAMPLE_TPL/oculus.json" --std c++17 -I "$SAMPLE_TPL" -o "$WORK/tpl" "$SAMPLE_TPL/stats.cpp" 2>/dev/null || fail "stats: generate: exit $?"
diff -u "$HERE/expected_stats.yaml" "$WORK/tpl/stats.yaml" || fail "stats: suite differs from expected_stats.yaml"
grep -q '^  stats::Accumulator<double>::add:' "$WORK/tpl/stats.yaml" || fail "stats: the configured instantiation Accumulator<double> is missing"
build_tpl() { # build_tpl OUT_DIR SOURCE_DIR
    "$CC" -std=c99 -Wall -Wextra -Werror -c "$1/oc_testrt.c" -o "$1/oc_testrt.o" &&
    "$CXX" -std=c++17 -Wall -Wextra -Werror -I"$1" -I"$2" "${cover[@]}" \
        "$1/stats_harness.cpp" "$1/oc_testrt.o" -o "$1/stats_test"
}
build_tpl "$WORK/tpl" "$SAMPLE_TPL" || fail "stats: build"
(cd "$WORK/tpl" && ./stats_test --suite stats.yaml --record --quiet) || fail "stats: record: exit $?"
(cd "$WORK/tpl" && ./stats_test --suite stats.yaml --result result.json --quiet) || fail "stats: check: exit $?"
grep -q '"crashed": [1-9]' "$WORK/tpl/result.json" && fail "stats: crashed cells"
grep -q '"ampere"' "$WORK/tpl/stats.yaml" || fail "stats: the text output of stats::label was not recorded"
mkdir -p "$WORK/tpl_mutant" "$WORK/tpl_mutant_out"
cp "$SAMPLE_TPL"/*.hpp "$WORK/tpl_mutant/"
sed 's/return "ampere";/return "amp";/' "$SAMPLE_TPL/stats.cpp" > "$WORK/tpl_mutant/stats.cpp"
cp "$WORK/tpl/stats_harness.cpp" "$WORK/tpl/oc_testrt.c" "$WORK/tpl/oc_testrt.h" "$WORK/tpl/stats.yaml" "$WORK/tpl_mutant_out/"
build_tpl "$WORK/tpl_mutant_out" "$WORK/tpl_mutant" || fail "stats: build mutant"
(cd "$WORK/tpl_mutant_out" && ./stats_test --suite stats.yaml --quiet >/dev/null)
[ $? -eq 1 ] || fail "stats: the mutant label \"amp\" was not caught"
"$OCULUS" testgen report -o "$WORK/tpl.html" "$WORK/tpl/result.json" || fail "stats: report: exit $?"
[ -n "${TESTGEN_REPORT:-}" ] && cp "$WORK/tpl.html" "${TESTGEN_REPORT%.html}_stats.html"

# 10. Stub arguments and return sequences: every stub records its arguments per
# call (expect `args`), a `sequence` axis returns one value per call.
SAMPLE_STUB="$HERE/sample_stub"
"$OCULUS" testgen --std c99 -I "$SAMPLE_STUB" -o "$WORK/stub" "$SAMPLE_STUB/pump.c" 2>/dev/null || fail "pump: generate: exit $?"
diff -u "$HERE/expected_pump.yaml" "$WORK/stub/pump.yaml" || fail "pump: suite differs from expected_pump.yaml"
cp "$SAMPLE_STUB/prime_sequence.yaml" "$WORK/stub/"
build_stub() { # build_stub OUT_DIR SOURCE_DIR
    "$CC" -std=c99 -Wall -Wextra -Werror -I"$1" -I"$2" "${cover[@]}" \
        "$1/pump_harness.c" "$1/oc_testrt.c" -o "$1/pump_test"
}
build_stub "$WORK/stub" "$SAMPLE_STUB" || fail "pump: build"
(cd "$WORK/stub" && ./pump_test --suite pump.yaml --record --quiet) || fail "pump: record: exit $?"
(cd "$WORK/stub" && ./pump_test --suite pump.yaml --result result.json --quiet) || fail "pump: check: exit $?"
grep -q '"crashed": [1-9]' "$WORK/stub/result.json" && fail "pump: crashed cells"
grep -q '^        pump_log.level:' "$WORK/stub/pump.yaml" || fail "pump: the arguments of pump_log were not recorded"
(cd "$WORK/stub" && ./pump_test --suite prime_sequence.yaml --result sequence.json --quiet) || fail "pump: the sequence suite failed"
grep -q '"passed": 3' "$WORK/stub/sequence.json" || fail "pump: the sequence suite did not pass 3 cells"
stub_mutant() { # stub_mutant NAME SED SUITE: the mutant must fail SUITE
    mkdir -p "$WORK/stub_$1" "$WORK/stub_$1_out"
    cp "$SAMPLE_STUB"/*.h "$WORK/stub_$1/"
    sed "$2" "$SAMPLE_STUB/pump.c" > "$WORK/stub_$1/pump.c"
    cp "$WORK/stub/pump_harness.c" "$WORK/stub/oc_testrt.c" "$WORK/stub/oc_testrt.h" "$WORK/stub/$3" "$WORK/stub_$1_out/"
    build_stub "$WORK/stub_$1_out" "$WORK/stub_$1" || fail "pump: build mutant $1"
    (cd "$WORK/stub_$1_out" && ./pump_test --suite "$3" --result result.json --quiet >/dev/null)
}
stub_mutant channel 's/pump_read(channel)/pump_read(channel ^ 1)/' pump.yaml
[ $? -eq 1 ] || fail "pump: the mutant channel ^ 1 was not caught"
grep -q 'pump_read.channel \[' "$WORK/stub_channel_out/result.json" || fail "pump: the wrong channel is not named"
stub_mutant tries 's/tries < 3/tries < 2/' prime_sequence.yaml
[ $? -eq 1 ] || fail "pump: the mutant of two tries was not caught by the sequence"
"$OCULUS" testgen report -o "$WORK/stub.html" "$WORK/stub/result.json" || fail "pump: report: exit $?"
[ -n "${TESTGEN_REPORT:-}" ] && cp "$WORK/stub.html" "${TESTGEN_REPORT%.html}_pump.html"

# 11. Building objects: a struct with a factory is made by it and released by
# its paired function; a class without a constructor without arguments comes
# from a fixture, a singleton from its accessor; exit() is a state of its own
# whose code is recorded (`exits`) and checked.
SAMPLE_BUILD="$HERE/sample_build"
"$OCULUS" testgen --std c99 -I "$SAMPLE_BUILD" -o "$WORK/pool" "$SAMPLE_BUILD/pool.c" 2>/dev/null || fail "pool: generate: exit $?"
grep -q 'oc_p0 = pool_new(8);' "$WORK/pool/pool_harness.c" || fail "pool: the pool is not made by pool_new"
grep -q '        pool_free(oc_p0);' "$WORK/pool/pool_harness.c" || fail "pool: the pool is not released by pool_free"
grep -q 'oc_p0 = reader_new((char \*)"oc", (sizeof("oc") - 1));' "$WORK/pool/pool_harness.c" || fail "pool: the reader's factory does not get a text and its length"
grep -q 'oc_p0 = store_db_open((char \*)"oc", 8);' "$WORK/pool/pool_harness.c" || fail "pool: a name and a value size are not a text and its length"
build_pool() { # build_pool OUT_DIR SOURCE_DIR
    "$CC" -std=c99 -Wall -Wextra -Werror -I"$1" -I"$2" "${cover[@]}" \
        "$1/pool_harness.c" "$1/oc_testrt.c" -o "$1/pool_test"
}
build_pool "$WORK/pool" "$SAMPLE_BUILD" || fail "pool: build"
(cd "$WORK/pool" && ./pool_test --suite pool.yaml --record --quiet) || fail "pool: record: exit $?"
sed -n '/^  reader_next:/,/^  [A-Za-z]/p' "$WORK/pool/pool.yaml" | grep -q '111' || fail "pool: reader_next never reads the o of the text"
# a getter on a handle: the setter of its stem stores the cell's key first
grep -q 'if (arg\[1\].value == 1 && arg\[2\].text != 0) { (void)dict_put(oc_p0, (char \*)arg\[2\].text, oc_seed_bytes(), 8); }' "$WORK/pool/pool_harness.c" || fail "pool: no seed call for dict_get"
sed -n '/^  dict_get:/,/^  [A-Za-z]/p' "$WORK/pool/pool.yaml" | grep -q 'handle.seed: { enum: \[none, key\] }' || fail "pool: no seed leaf for dict_get"
sed -n '/^  dict_get:/,/^  [A-Za-z]/p' "$WORK/pool/pool.yaml" | grep -q '1000' || fail "pool: dict_get never finds its key"
(cd "$WORK/pool" && ./pool_test --suite pool.yaml --result result.json --quiet) || fail "pool: check: exit $?"
grep -q '"crashed": [1-9]' "$WORK/pool/result.json" && fail "pool: crashed cells"
grep -q '"exited": [1-9]' "$WORK/pool/result.json" || fail "pool: no exited cells counted"
grep -q '^      exits:' "$WORK/pool/pool.yaml" || fail "pool: the exit codes were not recorded"
mkdir -p "$WORK/pool_mutant" "$WORK/pool_mutant_out"
cp "$SAMPLE_BUILD"/pool.h "$WORK/pool_mutant/"
sed 's/exit(3)/exit(4)/' "$SAMPLE_BUILD/pool.c" > "$WORK/pool_mutant/pool.c"
cp "$WORK/pool/pool_harness.c" "$WORK/pool/oc_testrt.c" "$WORK/pool/oc_testrt.h" "$WORK/pool/pool.yaml" "$WORK/pool_mutant_out/"
build_pool "$WORK/pool_mutant_out" "$WORK/pool_mutant" || fail "pool: build mutant"
(cd "$WORK/pool_mutant_out" && ./pool_test --suite pool.yaml --result result.json --quiet >/dev/null)
[ $? -eq 1 ] || fail "pool: the mutant exit(4) was not caught"
grep -q 'exit(4), expected exit(3)' "$WORK/pool_mutant_out/result.json" || fail "pool: the wrong exit code is not named"
"$OCULUS" testgen --std c++17 -I "$SAMPLE_BUILD" -o "$WORK/store" "$SAMPLE_BUILD/store.cpp" 2>/dev/null || fail "store: generate: exit $?"
grep -q 'cannot be built\|no public constructor' "$WORK/store/store.yaml" && fail "store: a function was skipped for want of an object"
grep -q 'static Store &oc_obj = \*new Store(oc_fix_Arena(), {});' "$WORK/store/store_harness.cpp" || fail "store: no fixture for Store"
grep -q 'return Registry::instance();' "$WORK/store/store_harness.cpp" || fail "store: the singleton is not reached through instance()"
"$CC" -std=c99 -Wall -Wextra -Werror -c "$WORK/store/oc_testrt.c" -o "$WORK/store/oc_testrt.o" &&
"$CXX" -std=c++17 -Wall -Wextra -Werror -I"$WORK/store" -I"$SAMPLE_BUILD" "${cover[@]}" \
    "$WORK/store/store_harness.cpp" "$WORK/store/oc_testrt.o" -o "$WORK/store/store_test" || fail "store: build"
(cd "$WORK/store" && ./store_test --suite store.yaml --record --quiet) || fail "store: record: exit $?"
(cd "$WORK/store" && ./store_test --suite store.yaml --result result.json --quiet) || fail "store: check: exit $?"
grep -q '"crashed": [1-9]' "$WORK/store/result.json" && fail "store: crashed cells"
grep -q '"name": "Registry::count"' "$WORK/store/result.json" || fail "store: Registry::count was not tested"
# a pimpl class whose constructor, destructor and Impl are in another unit:
# Impl is completed empty, the structors are stubbed, the unit links
"$OCULUS" testgen --std c++17 -I "$SAMPLE_BUILD" -o "$WORK/driver" "$SAMPLE_BUILD/driver.cpp" 2>/dev/null || fail "driver: generate: exit $?"
grep -q '^struct Engine::Impl {};' "$WORK/driver/driver_harness.cpp" || fail "driver: Engine::Impl is not completed"
grep -q 'Engine::Engine() : Part(nullptr)' "$WORK/driver/driver_harness.cpp" || fail "driver: the stub constructor does not initialize its base Part"
"$CC" -std=c99 -Wall -Wextra -Werror -c "$WORK/driver/oc_testrt.c" -o "$WORK/driver/oc_testrt.o" &&
"$CXX" -std=c++17 -Wall -Wextra -Werror -I"$WORK/driver" -I"$SAMPLE_BUILD" \
    "$WORK/driver/driver_harness.cpp" "$WORK/driver/oc_testrt.o" -o "$WORK/driver/driver_test" || fail "driver: build"
(cd "$WORK/driver" && ./driver_test --suite driver.yaml --record --quiet) || fail "driver: record: exit $?"
(cd "$WORK/driver" && ./driver_test --suite driver.yaml --result result.json --quiet) || fail "driver: check: exit $?"
grep -q '"name": "drive"' "$WORK/driver/result.json" || fail "driver: drive was not tested"
# a pointer to a class without a public constructor that the function tests
# for null: called with null only, not skipped
"$OCULUS" testgen --std c++17 -I "$SAMPLE_BUILD" -o "$WORK/node" "$SAMPLE_BUILD/node.cpp" 2>/dev/null || fail "node: generate: exit $?"
grep -q '      node: { pointer: \[null\] }' "$WORK/node/node.yaml" || fail "node: the pointer is not null only"
grep -q 'skipped' "$WORK/node/node.yaml" && fail "node: a function was skipped"
"$CC" -std=c99 -Wall -Wextra -Werror -c "$WORK/node/oc_testrt.c" -o "$WORK/node/oc_testrt.o" &&
"$CXX" -std=c++17 -Wall -Wextra -Werror -I"$WORK/node" -I"$SAMPLE_BUILD" \
    "$WORK/node/node_harness.cpp" "$WORK/node/oc_testrt.o" -o "$WORK/node/node_test" || fail "node: build"
(cd "$WORK/node" && ./node_test --suite node.yaml --record --quiet) || fail "node: record: exit $?"
(cd "$WORK/node" && ./node_test --suite node.yaml --result result.json --quiet) || fail "node: check: exit $?"
grep -q '"crashed": [1-9]' "$WORK/node/result.json" && fail "node: crashed cells"

# text by reference: a vector of strings from the words of a text, a reference
# to an array of char (also of a template instantiation) and to a char pointer;
# the template itself is not a function of the suite
"$OCULUS" testgen --std c++17 -o "$WORK/words" "$SAMPLE_BUILD/words.cpp" 2>/dev/null || fail "words: generate: exit $?"
grep -q '      words: { strings: \[.*, a b, x y z\] }' "$WORK/words/words.yaml" || fail "words: no word lists"
grep -q '  literal_size<4U>:' "$WORK/words/words.yaml" || fail "words: no instantiation"
grep -q '  literal_size:' "$WORK/words/words.yaml" && fail "words: the template itself is in the suite"
grep -q 'skipped' "$WORK/words/words.yaml" && fail "words: a function was skipped"
"$CC" -std=c99 -Wall -Wextra -Werror -c "$WORK/words/oc_testrt.c" -o "$WORK/words/oc_testrt.o" &&
"$CXX" -std=c++17 -Wall -Wextra -Werror -I"$WORK/words" -I"$SAMPLE_BUILD" \
    "$WORK/words/words_harness.cpp" "$WORK/words/oc_testrt.o" -o "$WORK/words/words_test" || fail "words: build"
(cd "$WORK/words" && ./words_test --suite words.yaml --record --quiet) || fail "words: record: exit $?"
(cd "$WORK/words" && ./words_test --suite words.yaml --result result.json --quiet) || fail "words: check: exit $?"
grep -q '"crashed": [1-9]' "$WORK/words/result.json" && fail "words: crashed cells"
# count_long("x y z", 0) counts three words
grep -q '{ at: \[6, 1\], value: 3 }' "$WORK/words/words.yaml" || fail "words: the words of x y z"

# lambdas: called on a copy of the closure the unit made (the harness includes
# oc_unit/handlers.cpp), one per use of a macro that spells a lambda; a lambda
# that captures by reference is called where count_with makes it; a lambda
# inside a lambda is reached through it
"$OCULUS" testgen --std c++17 -o "$WORK/handlers" "$SAMPLE_BUILD/handlers.cpp" 2>/dev/null || fail "handlers: generate: exit $?"
for key in register_all::lambda_34_26 register_all::lambda_40_27 register_all::lambda_41_5_30_27 register_all::lambda_42_5_30_27 make_adder::lambda_47_12 lambda_50_21 count_with::lambda_66_17 apply_twice::lambda_78_18::lambda_79_22 apply_twice::lambda_83_16::lambda_84_21 answer::lambda_93_12; do
    grep -q "^  $key:" "$WORK/handlers/handlers.yaml" || fail "handlers: no $key"
done
grep -q 'skipped' "$WORK/handlers/handlers.yaml" && fail "handlers: a function was skipped"
grep -q '(oc_lambda_keep<__LINE__ \* 1048576LL + [0-9]*>() \* \[step\]' "$WORK/handlers/oc_unit/handlers.cpp" || fail "handlers: the copy does not keep the closure"
grep -q '(oc_lambda_keep<__LINE__ \* 1048576LL + [0-9]*>() \* \[bias\] { return bias + 42; })();' "$WORK/handlers/oc_unit/handlers.cpp" || fail "handlers: the copy does not wrap the lambda answer calls"
"$CC" -std=c99 -Wall -Wextra -Werror -c "$WORK/handlers/oc_testrt.c" -o "$WORK/handlers/oc_testrt.o" &&
"$CXX" -std=c++17 -Wall -Wextra -Werror -I"$WORK/handlers" -I"$SAMPLE_BUILD" \
    "$WORK/handlers/handlers_harness.cpp" "$WORK/handlers/oc_testrt.o" -o "$WORK/handlers/handlers_test" || fail "handlers: build"
(cd "$WORK/handlers" && ./handlers_test --suite handlers.yaml --record --quiet) || fail "handlers: record: exit $?"
(cd "$WORK/handlers" && ./handlers_test --suite handlers.yaml --result result.json --quiet) || fail "handlers: check: exit $?"
grep -q '"crashed": [1-9]' "$WORK/handlers/result.json" && fail "handlers: crashed cells"
# the size of the list of items: one per item, with weight 0
sed -n '/^  lambda_50_21:/,/^  weigh_none:/p' "$WORK/handlers/handlers.yaml" | grep -q 'returns: \[0, 1, 2, 3\]' || fail "handlers: weigh"
# bump(step) on the fresh seen of count_with(limit): limit 0 caps at 0, else step
sed -n '/^  count_with::lambda_66_17:/,$p' "$WORK/handlers/handlers.yaml" | grep -q 'oracle: recorded' || fail "handlers: count_with's lambda not recorded"
# a lambda inside a lambda: made by the call of the outer one with the cell's
# value (INT_MIN * 2 wraps to 0, plus INT_MAX)
sed -n '/^  apply_twice::lambda_78_18::lambda_79_22:/,/^  apply_twice::lambda_83_16:/p' "$WORK/handlers/handlers.yaml" | grep -q '{ at: \[0, 0, 2\], value: 2147483647 }' || fail "handlers: the inner lambda of apply_twice"
# the lambda answer calls where it is written: bias 0 gives 42
sed -n '/^  answer::lambda_93_12:/,$p' "$WORK/handlers/handlers.yaml" | grep -q 'returns: \[-2147483606, 42, ' || fail "handlers: the lambda in answer"
# a mutant: make_adder's lambda adds step + 1; the recorded closure must catch it
sed -i 's/value + step;/value + step + 1;/' "$WORK/handlers/oc_unit/handlers.cpp"
"$CXX" -std=c++17 -I"$WORK/handlers" -I"$SAMPLE_BUILD" \
    "$WORK/handlers/handlers_harness.cpp" "$WORK/handlers/oc_testrt.o" -o "$WORK/handlers/handlers_mutant" || fail "handlers: mutant build"
(cd "$WORK/handlers" && ./handlers_mutant --suite handlers.yaml --quiet) && fail "handlers: the mutant of make_adder's lambda passed"

# a class whose objects only a static factory makes: area gets a Shape from
# Box::make; a lambda in a function template is skipped; weigh gets an Expr
# of one of its subclasses; Counter's private methods are opened; vectors of
# structs and of unique_ptrs get their size as the leaf
"$OCULUS" testgen --std c++17 -o "$WORK/shapes" "$SAMPLE_BUILD/shapes.cpp" 2>/dev/null || fail "shapes: generate: exit $?"
grep -q 'static Shape &oc_obj = \*Box::make(oc_fix_Context());' "$WORK/shapes/shapes_harness.cpp" || fail "shapes: no fixture from Box::make"
sed -n '/^  sort_numbers<int>::lambda_29_50:/,/^  sort_all:/p' "$WORK/shapes/shapes.yaml" | grep -q 'skipped: "a lambda in a template"' || fail "shapes: the lambda in a template not skipped"
"$CC" -std=c99 -Wall -Wextra -Werror -c "$WORK/shapes/oc_testrt.c" -o "$WORK/shapes/oc_testrt.o" &&
"$CXX" -std=c++17 -Wall -Wextra -Werror -I"$WORK/shapes" -I"$SAMPLE_BUILD" \
    "$WORK/shapes/shapes_harness.cpp" "$WORK/shapes/oc_testrt.o" -o "$WORK/shapes/shapes_test" || fail "shapes: build"
(cd "$WORK/shapes" && ./shapes_test --suite shapes.yaml --record --quiet) || fail "shapes: record: exit $?"
(cd "$WORK/shapes" && ./shapes_test --suite shapes.yaml --result result.json --quiet) || fail "shapes: check: exit $?"
sed -n '/^  area:/,/^  sort_numbers<int>:/p' "$WORK/shapes/shapes.yaml" | grep -q 'oracle: recorded' || fail "shapes: area not recorded"
# weigh(const Expr &): Expr is abstract through Node::rank; Literal or Variable
grep -q 'node.kind: { enum: \[Literal, Variable\] }' "$WORK/shapes/shapes.yaml" || fail "shapes: no subclass leaf for weigh"
sed -n '/^  weigh:/,$p' "$WORK/shapes/shapes.yaml" | grep -q '{ at: \[1, 1, [0-9]\], value: 7 }' || fail "shapes: weigh of a Variable"
# private methods: both overloads of bump, clamp, and the lambda in twice
for key in 'Counter::bump(int)' 'Counter::bump(int, int)' Counter::clamp Counter::twice 'Counter::twice::lambda_[0-9]*_[0-9]*'; do
    grep -q "^  $key:" "$WORK/shapes/shapes.yaml" || fail "shapes: no $key"
done
sed -n '/^  Counter::clamp:/,/^  Counter::twice:/p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[0, 0, 2147483647' || fail "shapes: Counter::clamp"
# vectors of value-initialised structs and of owned new structs, 0..3 items
sed -n '/^  count_masks:/,/^  count_owned:/p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[0, 1, 2, 3\]' || fail "shapes: count_masks"
sed -n '/^  count_owned:/,/^  rank_of:/p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[0, 10, 20, 30\]' || fail "shapes: count_owned"
# a unique_ptr to the abstract Node: the fake's rank (the stub's values) or -1
sed -n '/^  rank_of:/,$p' "$WORK/shapes/shapes.yaml" | grep -q 'Node::rank: { bounds' || fail "shapes: rank_of has no stub axis"
sed -n '/^  rank_of:/,$p' "$WORK/shapes/shapes.yaml" | grep -q -- '- \[-2147483648, 0, 2147483647\]' || fail "shapes: rank_of"
# the stub current_context returns the fixture's Context (bits 8)
sed -n '/^  context_bits:/,$p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[8\]' || fail "shapes: context_bits"
# a reference to a pointer: the fixture's Box (width 8) or null; null after
sed -n '/^  take_shape:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[8, -1\]' || fail "shapes: take_shape"
sed -n '/^  take_shape:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'shape: \[NULL, NULL\]' || fail "shapes: take_shape's pointer after the call"
# a buffer of floats from the integer items: null, [], [0], [1, 2, 3], [1e6 x3]
sed -n '/^  sum_floats:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[-1.0, 0.0, 0.0, 6.0, 3000000.0\]' || fail "shapes: sum_floats"
# the Station fixture's null unique_ptr gets the fake gen::Source (in namespace
# gen), so the stub axis of level is the result (base 0)
grep -q 'oc_obj.source.reset(&oc_fixfake_gen_Source());' "$WORK/shapes/shapes_harness.cpp" || fail "shapes: Station's source not filled"
grep -q 'if (oc_obj.levels.empty()) oc_obj.levels.emplace_back(&oc_fix_gen_Level());' "$WORK/shapes/shapes_harness.cpp" || fail "shapes: Station's levels not filled"
grep -q 'oc_obj.spares.emplace_back' "$WORK/shapes/shapes_harness.cpp" && fail "shapes: the fake of gen::Source owned twice"
grep -q '^namespace gen {' "$WORK/shapes/shapes_harness.cpp" || fail "shapes: fake of gen::Source not in namespace gen"
sed -n '/^  station_reading:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[-2147483648, 0, 2147483647\]' || fail "shapes: station_reading"
# a std::string member: a text leaf with the compared texts
grep -q 'sym.type_name: { strings: \[.*"dyn_array<", "dyn_array<[a-z]*>", "map", "list"\] }' "$WORK/shapes/shapes.yaml" || fail "shapes: no text leaf for Symbol::type_name (whole type, literal of the copy)"
sed -n '/^  classify:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'value: 1 }' || fail "shapes: classify never sees the prefix"
sed -n '/^  classify:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'value: 2 }' || fail "shapes: classify never sees map"
sed -n '/^  classify:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'value: 3 }' || fail "shapes: classify never sees the text compared with the copy"
sed -n '/^  run_command:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'cmd.verb: { strings: \[.*"stop"\] }' || fail "shapes: no field leaves on the fixture of Command"
sed -n '/^  run_command:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'value: 1 }' || fail "shapes: run_command never sees the verb stop"
sed -n '/^  run_command:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'value: 2 }' || fail "shapes: run_command never sees a code above 10"
# a class made from a text by its static parse: a text leaf
sed -n '/^  document_size:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'doc: { strings: \[' || fail "shapes: document_size has no text leaf"
sed -n '/^  document_size:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[0, 1, 5, ' || fail "shapes: Document::parse does not make the object"
# the cases of a switch on static_cast<NodeKind>(node.kind) are branches of nodes.kind
sed -n '/^  node_width:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'nodes.kind: { .*branches: \[2, 3, 4, 8, 9, 10, 16, 17, 18\]' || fail "shapes: no case values for nodes.kind"
# a member the function casts: a kind leaf with the subclasses it casts to
sed -n '/^  classify_statement:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'stmt.head.kind: { enum: \[given, Word, Number\] }' || fail "shapes: no kind leaf for Statement::head"
# a subclass the function casts to comes first, even when declared ninth
sed -n '/^  step_cost:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'op.kind: { enum: \[StepLast, StepOne,' || fail "shapes: cast subclass not first for step_cost"
# an abstract parameter the function casts: its subclasses, not the fake
sed -n '/^  base_cost:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'op.kind: { enum: \[StepLast, StepOne,' || fail "shapes: abstract parameter not built from its subclasses for base_cost"
# a std::string field of an object a stub returns: a leaf on its fixture
sed -n '/^  binding_kind:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'oc_fix_Binding().type_name: { strings: \[.*"process"' || fail "shapes: no fixture state leaf for Binding::type_name"
grep -q 'oc_fix_Binding().type_name = std::string(' "$WORK/shapes/shapes_harness.cpp" || fail "shapes: the fixture state is not set"
grep -q 'oc_fix_Resolver_Entry' "$WORK/shapes/shapes_harness.cpp" && fail "shapes: a fixture for a private nested class"
grep -q 'oc_fix_Kid' "$WORK/shapes/shapes_harness.cpp" && fail "shapes: a fixture for a class local to a function"
# the fields a method reads of its own object: leaves this-><field>, private ones opened
sed -n '/^  Builder::finish:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'this->kind_: { strings: \["", "a", "let"\] }' || fail "shapes: no object state leaf for Builder::kind_"
sed -n '/^  Builder::finish:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'this->speed: { enum: \[slow, fast' || fail "shapes: no object state leaf for Builder::speed"
grep -q 'template struct oc_opener<oc_acc_Builder_finish_kind_, &Builder::kind_>;' "$WORK/shapes/shapes_harness.cpp" || fail "shapes: the private field Builder::kind_ is not opened"
grep -q 'template struct oc_opener_auto<oc_acc_Builder_finish_mode_, &Builder::mode_>;' "$WORK/shapes/shapes_harness.cpp" || fail "shapes: the field Builder::mode_ of a private type is not opened"
sed -n '/^  Builder::finish:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -o 'value: [12345] }' | sort -u | wc -l | grep -q '^5$' || fail "shapes: Builder::finish does not reach all its branches"
sed -n '/^  binding_kind:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'oc_fix_Binding().owned: { bounds: \[0, 1\] }' || fail "shapes: no fixture state leaf for the bool Binding::owned"
sed -n '/^  binding_kind:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'oc_fix_Binding().where: { enum: \[local, global' || fail "shapes: no fixture state leaf for the enum Binding::where"
sed -n '/^  binding_kind:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -o 'value: [45] }' | sort -u | wc -l | grep -q '^2$' || fail "shapes: binding_kind never returns 4 and 5"
sed -n '/^  binding_kind:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'oc_fix_Binding().type_name: { strings: \["", "a", "process", "list<"' || fail "shapes: the fixture state leaf holds more than the compared texts"
# a list of children: two slot leaves, and two Numbers give 12
sed -n '/^  count_numbers:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'call.args\[1\].kind: { enum: \[none, Token, Number, Word\] }' || fail "shapes: no slot leaves for Call::args"
sed -n '/^  count_numbers:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'value: 12 }' || fail "shapes: count_numbers never sees two Numbers"
# ... also in a local object, whose list is released after the call
sed -n '/^  block_weight:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'block.items\[0\].kind: { enum: \[none, Token, Word, Number\] }' || fail "shapes: no slot leaves for Block::items"
grep -q '^    for (auto &oc_e : oc_p0.items) { (void)oc_e.release(); }$' "$WORK/shapes/shapes_harness.cpp" || fail "shapes: Block::items not released after the call"
# a dispatch on the parts of a name: the joined texts reach both branches
sed -n '/^  dispatch_call:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q '"sys.exe", "gl.draw"\]' || fail "shapes: no joined texts for dispatch_call"
sed -n '/^  dispatch_call:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[.*1, 2\]' || fail "shapes: dispatch_call never reaches its branches"
sed -n '/^  classify_statement:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'value: 1 }' || fail "shapes: classify_statement never sees a Word"
sed -n '/^  classify_statement:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'value: 2 }' || fail "shapes: classify_statement never sees a Number"
sed -n '/^  count_spaces:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'len: { length_of: text }' || fail "shapes: count_spaces' len is not the length of text"
grep -q 'count_spaces(.*strlen(arg\[0\].text)' "$WORK/shapes/shapes_harness.cpp" || fail "shapes: count_spaces' len not from strlen"
sed -n '/^  is_readme:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'file: { strings: \[.*"README.md"\] }' || fail "shapes: no text axis for the path of is_readme"
sed -n '/^  is_readme:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[0, .*, 1\]' || fail "shapes: is_readme never sees README.md"
# main(argc, argv) as oc_unit_main: argc counts the arguments that are not null
"$OCULUS" testgen --std c99 -o "$WORK/cli" "$SAMPLE_BUILD/cli.c" 2>/dev/null || fail "cli: generate: exit $?"
grep -q 'argv1: { strings: \[null, .*"build", "--fast"\] }' "$WORK/cli/cli.yaml" || fail "cli: no argument axis with build and --fast"
"$CC" -std=c99 -Wall -Wextra -Werror -c "$WORK/cli/oc_testrt.c" -o "$WORK/cli/oc_testrt.o" &&
"$CC" -std=c99 -Wall -Wextra -Werror -I"$WORK/cli" -I"$SAMPLE_BUILD" \
    "$WORK/cli/cli_harness.c" "$WORK/cli/oc_testrt.o" -o "$WORK/cli/cli_test" || fail "cli: build"
(cd "$WORK/cli" && ./cli_test --suite cli.yaml --record --quiet) || fail "cli: record: exit $?"
grep -q '^        - \[1, 1, 1, ' "$WORK/cli/cli.yaml" || fail "cli: main without arguments does not return 1"
grep -q '^        - \[2, 2, 2, .*, 3\]' "$WORK/cli/cli.yaml" || fail "cli: main build / build --fast"
# a function that keeps hanging: after --hang-limit timeouts its other cells
# are not run
"$OCULUS" testgen --std c99 -o "$WORK/hangs" "$SAMPLE_BUILD/hangs.c" 2>/dev/null || fail "hangs: generate: exit $?"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$WORK/hangs" -I"$SAMPLE_BUILD" \
    "$WORK/hangs/hangs_harness.c" "$WORK/cli/oc_testrt.o" -o "$WORK/hangs/hangs_test" || fail "hangs: build"
(cd "$WORK/hangs" && ./hangs_test --suite hangs.yaml --record --hang-limit 2 > record.txt 2>&1)
grep -q 'cells not run after 2 timeouts' "$WORK/hangs/record.txt" || fail "hangs: cells run after the hang limit"
# the project's own fixture (testgen.fixtures): Station from test_station() of
# testgen.fixture_header, its null source still filled; base 5
mkdir -p "$WORK/own"
printf 'inline Station &test_station() { static Station station(5); return station; }\n' > "$WORK/own/own_fixtures.hpp"
printf 'inline EmitContext &test_context() { static int level = 0; static EmitContext context(level); return context; }\n' >> "$WORK/own/own_fixtures.hpp"
printf '{ "testgen": { "fixtures": { "Station": "test_station()", "EmitContext": "test_context()" }, "fixture_header": "own_fixtures.hpp", "texts": ["say \\"hi\\"\\\\n"], "text_files": ["sample_input.txt"], "corpus": ["corpus/*.txt"] } }\n' > "$WORK/own/oculus.json"
printf 'from a file\n' > "$WORK/own/sample_input.txt"
mkdir -p "$WORK/own/corpus"
printf 'pipeline: build\nstages: 3\ntimeout: 5\n' > "$WORK/own/corpus/a_keys.txt"
printf 'nothing of the kind\n' > "$WORK/own/corpus/b_other.txt"
"$OCULUS" testgen --std c++17 --config "$WORK/own/oculus.json" -o "$WORK/own" "$SAMPLE_BUILD/shapes.cpp" 2>/dev/null || fail "own fixtures: generate: exit $?"
grep -q '^#include "own_fixtures.hpp"' "$WORK/own/shapes_harness.cpp" || fail "own fixtures: header not included"
grep -q 'static Station &oc_obj = test_station();' "$WORK/own/shapes_harness.cpp" || fail "own fixtures: Station not from test_station()"
# the project's own sample texts (testgen.texts) in every text axis
sed -n '/^  count_spaces:/,/^  [A-Za-z]/p' "$WORK/own/shapes.yaml" | grep -qF '"say \"hi\"\\n"' || fail "own texts: not in count_spaces' text axis"
# testgen.text_files: a file's content is one more sample text
sed -n '/^  count_spaces:/,/^  [A-Za-z]/p' "$WORK/own/shapes.yaml" | grep -qF '"from a file\n"' || fail "own text files: not in count_spaces' text axis"
"$CXX" -std=c++17 -Wall -Wextra -Werror -I"$WORK/own" -I"$WORK/shapes" -I"$SAMPLE_BUILD" \
    "$WORK/own/shapes_harness.cpp" "$WORK/shapes/oc_testrt.o" -o "$WORK/own/shapes_test" || fail "own fixtures: build"
(cd "$WORK/own" && ./shapes_test --suite shapes.yaml --record --quiet) || fail "own fixtures: record: exit $?"
sed -n '/^  station_reading:/,/^  [A-Za-z]/p' "$WORK/own/shapes.yaml" | grep -q 'returns: \[-2147483643, 5, ' || fail "own fixtures: station_reading"
# a reference member built from a fixture (Emitter::ctx): the fields the
# method reads are leaves of that fixture; two leaves are combined in pairs
# (strict and drops together)
sed -n '/^  Emitter::emit:/,/^  [A-Za-z]/p' "$WORK/own/shapes.yaml" | grep -q 'oc_fix_EmitContext().strict: { bounds: \[0, 1\] }' || fail "own fixtures: no fixture state leaf for the reference member Emitter::ctx"
sed -n '/^  Emitter::emit:/,/^  [A-Za-z]/p' "$WORK/own/shapes.yaml" | grep -o 'value: [0123] }' | sort -u | wc -l | grep -q '^4$' || fail "own fixtures: Emitter::emit does not reach all its branches"
# a parameter naming a file to read gets the copy of each text file
sed -n '/^  first_line_length:/,/^  [A-Za-z]/p' "$WORK/own/shapes.yaml" | grep -q '"oc_texts/0_sample_input.txt"' || fail "own text files: no path for first_line_length"
sed -n '/^  first_line_length:/,/^  [A-Za-z]/p' "$WORK/own/shapes.yaml" | grep -q 'returns: \[.*, 11\]' || fail "own text files: first_line_length never reads the copy"
# testgen.corpus: the file that holds the function's words, not the other one
sed -n '/^  count_keys:/,/^  [A-Za-z]/p' "$WORK/own/shapes.yaml" | grep -qF '"pipeline: build\nstages: 3\ntimeout: 5\n"' || fail "own corpus: the matching file is not a text of count_keys"
sed -n '/^  count_keys:/,/^  [A-Za-z]/p' "$WORK/own/shapes.yaml" | grep -qF 'nothing of the kind' && fail "own corpus: an unrelated file is a text of count_keys"
sed -n '/^  count_keys:/,/^  [A-Za-z]/p' "$WORK/own/shapes.yaml" | grep -q 'returns: \[.*7.*\]' || fail "own corpus: count_keys never sees all its keys"
# Holder::pick names the public Holder::Mode, Holder::peek the private Secret
sed -n '/^  Holder::pick:/,/^  Holder::peek:/p' "$WORK/shapes/shapes.yaml" | grep -q 'returns: \[1, 2, 1\]' || fail "shapes: Holder::pick"
sed -n '/^  Holder::peek:/,/^  [A-Za-z]/p' "$WORK/shapes/shapes.yaml" | grep -q 'skipped: "a private method with a private type of its class' || fail "shapes: Holder::peek not skipped"

# testgen.real: a function of another unit is not stubbed; the test binary
# links its real definition
mkdir -p "$WORK/real"
printf '{ "testgen": { "real": ["^real_twice$"] } }\n' > "$WORK/real/oculus.json"
"$OCULUS" testgen --std c99 --config "$WORK/real/oculus.json" -I "$SAMPLE_BUILD" -o "$WORK/real" "$SAMPLE_BUILD/real_a.c" 2>/dev/null || fail "real: generate: exit $?"
grep -q 'real_twice' "$WORK/real/real_a.yaml" && fail "real: real_twice is still a stub"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$WORK/real" -I"$SAMPLE_BUILD" \
    "$WORK/real/real_a_harness.c" "$SAMPLE_BUILD/real_b.c" "$WORK/real/oc_testrt.c" -o "$WORK/real/real_test" || fail "real: build with real_b.c"
(cd "$WORK/real" && ./real_test --suite real_a.yaml --record --quiet) || fail "real: record: exit $?"
sed -n '/^  real_sum:/,/^  [A-Za-z]/p' "$WORK/real/real_a.yaml" | grep -q 'returns: \[7, 7, 7' || fail "real: real_sum does not run the real real_twice"
"$OCULUS" testgen --std c99 -I "$SAMPLE_BUILD" -o "$WORK/real_stub" "$SAMPLE_BUILD/real_a.c" 2>/dev/null || fail "real: generate without: exit $?"
grep -q 'real_twice' "$WORK/real_stub/real_a.yaml" || fail "real: real_twice is not a stub without testgen.real"

# 12. The memory mode: linked with oc_memrt.c, --memory finds the overflow, the
# double free and the leak of heap.c; --fail-alloc 1 lets the first allocation
# of each call fail: heap_checked returns -1, heap_unchecked crashes.
SAMPLE_MEM="$HERE/sample_memory"
"$OCULUS" testgen --std c99 -I "$SAMPLE_MEM" -o "$WORK/mem" "$SAMPLE_MEM/heap.c" 2>/dev/null || fail "heap: generate: exit $?"
[ -f "$WORK/mem/oc_memrt.c" ] || fail "heap: oc_memrt.c was not copied"
grep -q '    oc_mem_call(1);' "$WORK/mem/heap_harness.c" || fail "heap: the call is not marked for the memory mode"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$WORK/mem" -I"$SAMPLE_MEM" \
    "$WORK/mem/heap_harness.c" "$WORK/mem/oc_testrt.c" -o "$WORK/mem/heap_plain" || fail "heap: build without the memory mode"
(cd "$WORK/mem" && ./heap_plain --suite heap.yaml --memory --quiet 2>/dev/null)
[ $? -eq 2 ] || fail "heap: --memory without oc_memrt.c is not refused"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$WORK/mem" -I"$SAMPLE_MEM" \
    "$WORK/mem/heap_harness.c" "$WORK/mem/oc_testrt.c" "$WORK/mem/oc_memrt.c" -o "$WORK/mem/heap_test" -ldl -rdynamic || fail "heap: build"
(cd "$WORK/mem" && ./heap_test --suite heap.yaml --record --memory --quiet)
[ $? -eq 1 ] || fail "heap: record --memory did not fail"
(cd "$WORK/mem" && ./heap_test --suite heap.yaml --memory --result result.json --quiet)
[ $? -eq 1 ] || fail "heap: check --memory did not fail"
grep -q '"crashed": [1-9]' "$WORK/mem/result.json" && fail "heap: crashed cells in the memory mode"
grep -q '"memory: double free (a block of 8 bytes allocated at heap_twice+' "$WORK/mem/result.json" || fail "heap: the double free is not named"
grep -q '"memory: memset of 12 bytes at offset 0: overflow (a block of 8 bytes' "$WORK/mem/result.json" || fail "heap: the overflow is not named"
grep -q '"leak: 1 block(s), 16 bytes not freed (the first allocated at heap_keep+' "$WORK/mem/result.json" || fail "heap: the leak is not named"
grep -A40 '"name": "heap_label"' "$WORK/mem/result.json" | grep -m1 '"memory_errors"' | grep -q '"leaking_cells": 0' || fail "heap: the block heap_label returns counts as a leak"
grep -A40 '"name": "heap_sum"' "$WORK/mem/result.json" | grep -m1 '"memory_errors"' | grep -q '"memory_errors": 0, "leaking_cells": 0' || fail "heap: heap_sum is not clean"
(cd "$WORK/mem" && ./heap_test --suite heap.yaml --fail-alloc 1 --result failing.json --quiet 2>/dev/null)
grep -A1 '"name": "heap_checked"' "$WORK/mem/failing.json" | grep -q '"failed": [1-9][0-9]*, "crashed": 0' || fail "heap: heap_checked did not return -1 on a failed allocation"
grep -A1 '"name": "heap_unchecked"' "$WORK/mem/failing.json" | grep -q '"crashed": [1-9]' || fail "heap: heap_unchecked did not crash on a failed allocation"

[ "$fails" -eq 0 ] && echo "testgen: all checks passed"
exit $((fails > 0))
