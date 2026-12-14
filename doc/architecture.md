# Oculus: architecture draft (not final)

This is the cleaned-up version of the first rough diagrams (programme structure,
rule model, CLI and configuration, language selection, rule information). It
records what is decided and lists what is still open. Nothing here is final;
`CLAUDE.md` has the short list of decisions.

## 1. Scope

- Languages: C and C++ only. No Python or other languages, no shebang detection.
- Target standard: open (MISRA C:2012, a newer edition, C++).
- Name: Oculus only. Binary `oculus`, config file `oculus.json`. The working name
  "rulescan" is gone.

## 2. Frontend

Clang is the frontend. **How Oculus binds to Clang is not decided.** The three
options:

| Option | What it sees | Speed | Stability across LLVM versions |
|---|---|---|---|
| Python `clang.cindex` | libclang C API only | slowest: one Python call per cursor | stable |
| libclang C API, called natively (C, C++, or AIML via `extern: "C"`) | libclang C API only | fast | stable |
| LibTooling / AST matchers (C++) | the full Clang AST | fast | changes with every LLVM major |

The libclang C API does not expose the whole AST. Implicit casts, many
expression kinds (they come back as `UnexposedExpr`) and parts of the type
information are missing. Rules about implicit conversions and expression types
need exactly that information. The old `exodus analyze` (now in
`Pymann/coding-rules/legacy-exodus-analyze`) used libclang from Python plus
tree-sitter and ran into these limits.

**Recommendation:** a small C++ worker on LibTooling that does nothing but parse
one TU, run the single-pass matchers and write Oculus' own IR. Everything else
(rules on the IR, metrics, merge, report) works on that IR and can be written in
any language. The LLVM version dependency is then confined to the worker.
If the rest is written in AIML, this also avoids the problem that AIML's FFI
only speaks the C ABI and cannot call the C++ LibTooling API directly.

Implementation language: AIML v2 (the `masterv2` line of `Pymann/aiml`), built
with `aiml build`. The parts are wired by one class group, `ScanRuntime`
(`src/runtime.aiml`, aiml spec/58). The frontend sits behind the `Frontend`
interface. **Decided and implemented:** LibTooling, reached in-process through
the shim `liboculus_clang.so` (default, `doc/inprocess_frontend.md`, about half the
time of the JSON path) or through the JSON worker `oculus-clang`
(`worker/oculus_clang.cpp`, `--frontend json`, one process per TU). Both are chosen
in `ClangFrontend` (`src/frontend/clang_frontend.aiml`) and fill the
RuleInformation of `doc/ir.md`. `StubFrontend` (text only)
remains for tests.

## 3. Pipeline

```mermaid
flowchart TD
    cli(["oculus -p build/ [PATHS ...]"])
    cfg[("oculus.json")]
    cdb[("compile_commands.json")]
    opts{{"ScanOptions (model)<br/>serialisable"}}
    plan["Planner<br/>TU list, number of workers"]
    w["TU worker (one process per TU)<br/>parse, matchers, AST to IR, drop AST"]
    ir{{"IR per TU (immutable)"}}
    pool["Thread pool on the IR<br/>expensive analyses, metrics"]
    out{{"per TU: findings + facts"}}
    merge["Phase 2: cross-TU merge<br/>facts to findings"]
    rep["Reporter<br/>text / json / csv / sarif / html"]
    exit(["Exit 0 clean, 1 findings, 2 error"])
    cli --> opts
    cfg -.-> opts
    cdb -.-> plan
    opts --> plan
    plan -->|"starts"| w
    w --> ir
    ir --> pool
    pool --> out
    w -->|"matcher findings"| out
    out --> merge
    merge --> rep
    rep --> exit
```

1. **Input.** `compile_commands.json` (`-p DIR`) is the source of the TUs and of
   their flags (includes, defines, `-std`, `-x`). Plain paths without a
   compilation database work only with flags from `oculus.json` and give
   worse results; Oculus warns about that.
2. **Workers.** One process per TU. The number running at once is
   `min(--jobs, free RAM / expected peak per TU)`; `--jobs` is only the upper
   limit. A crash in one TU costs only that TU; Oculus reports it and exits with 2.
3. **Inside a worker.** Parse the TU, run all AST matchers in one pass, convert
   every function to the own IR in that same pass, then drop the AST.
   Clang allocates all AST nodes in one arena per `ASTContext`, so the AST can only
   be dropped as a whole after the conversion, not function by function.
4. **Thread pool.** Expensive analyses (data flow, value ranges) and metrics run
   in a thread pool on the immutable IR. The Clang AST is never touched from
   more than one thread; it is not thread-safe, and after step 3 it no longer
   exists.
5. **Output of a TU.** Findings plus serialisable facts (declarations, definitions,
   calls, external linkage) for phase 2. Rules keep no state across TUs.
6. **Phase 2.** Merges the facts of all TUs and produces the cross-TU findings
   (e.g. one definition per external object).
7. **Report.** Text format, one finding per line:
   `file:line:col: RULE-ID: message`; a finding of the path engine ends in
   `(line:col: note)`, the place the reported state comes from (doc/ir.md
   section 6). JSON and CSV carry the same fields plus
   severity; SARIF 2.1.0 (`--format sarif`, `src/report/sarif.aiml`) has one run
   with the rules that have findings and one result per finding (info -> note,
   warn -> warning, error -> error). The report goes to stdout or, with
   `-o FILE` (`output` in oculus.json), to a file. `--format html`
   (`src/report/html_report.aiml`) writes one self-contained page without
   external files: analysis time, totals per severity, findings per rule (id and
   rule key such as `safety.c90-.4.1.boolean_condition`) and per file, the
   findings table (sortable, filter by text, severity, category and baseline
   state, paged: 100 to 1000 rows a page, the rows built in the browser from one
   JSON block that holds file names, rules and messages once each) and the `--loc`
   metrics (languages, statistics, the 25 most complex functions, files). Paths
   are shown relative to the directory all of them share.
   A click on a finding opens its source view below the row: the lines
   around it, the line with the user's macros expanded and, for a finding in
   a macro body, the `#define` (`src/report/html_source.aiml`,
   `src/report/macro_expand.aiml`). Only these lines go into the page, as one
   JSON block; the expansion reads the user's `#define` lines (the scan
   records where they are) and handles object-like and function-like macros,
   `#`, `##` and `__VA_ARGS__`, not system macros and not which of several
   conditional definitions was active.
8. **Baseline and run store.** Findings in JSON, SARIF and HTML, and in every
   run with a baseline or store, carry the enclosing function and a fingerprint
   (`src/report/fingerprint.aiml`): the first 32 hex digits of SHA-256 over
   rule, file relative to `--source-root` (default `.`), function, the code line
   with its white space collapsed and the message with numbers replaced by `#`;
   equal keys in a file are numbered by line and column. The fingerprint does
   not contain the line number, so findings keep it when lines are added or
   removed above them. `--baseline` compares a run with an earlier JSON report
   (`--format json`, or `--save-baseline FILE` alongside any format), or with a
   revision of the store: each finding is `new` or `unchanged`, each finding of
   the baseline left over is `absent` (fixed) (`src/report/baseline.aiml`).
   Text and CSV then list only the new findings, JSON marks all of them
   (`baseline_state`) and lists the fixed ones under `fixed`, SARIF sets
   `baselineState` (new, unchanged, absent) and `partialFingerprints`
   (`oculus/v1`), HTML adds new/fixed tiles, a baseline column with a filter
   and the table "Fixed since the baseline". The exit code counts only new
   findings. `--store DIR` keeps every run as a commit of a bare git
   repository (created if `DIR` does not exist; `src/report/run_store.aiml`,
   git plumbing only, no work tree): `findings.json`, `metrics.json` (the
   `--loc` JSON) and `run.json` (counts per severity and rule, new and fixed,
   the baseline, the git commit and branch of the sources, and the metrics:
   files, code and comment lines, functions, mean and largest cyclomatic
   complexity) on the branch
   `runs` (`--store-branch`), the run before as parent. `--tag NAME` points a
   tag at the run; without `--baseline` a run is compared with the tag
   `baseline`, else with the run before. `--baseline` takes any revision
   (`baseline`, `v1.2`, `runs~3`, a commit) when it is no file. `--no-record`
   compares without committing. The history of findings and metrics over the
   runs is `git log runs` of the store; `oculus trend` reads it
   (`src/report/trend.aiml`, `src/report/trend_render.aiml`): one row per run,
   oldest first, as text, JSON, CSV or an HTML page with one chart per measure
   (findings, new and fixed, code lines, mean complexity; a tooltip per point)
   and the runs as a table. The HTML report of a run recorded in a store has
   the same part for the last 100 runs, this run included (it is recorded
   before the page is written).
9. **Inline suppressions.** A comment `// oculus-ignore OC-0248: reason` (or
   `/* ... */`, several ids separated by commas) on the line of a finding, or
   alone on the line above it, takes that rule's finding out of the report
   (`src/report/suppressions.aiml`). The justification after the colon is
   mandatory: a comment without one suppresses nothing and is a warning on
   stderr. A suppressed finding is a deviation: it does not count for the exit
   code and is not listed in text and CSV; JSON lists it under `suppressed`
   with its `justification`, SARIF as a result with `suppressions` (kind
   `inSource`, the justification), HTML as a deviation record (rule, rule key,
   place, function, justification, line of the comment, message). Against a
   baseline a suppressed finding is not "fixed"; `run.json` of the store
. **Incremental analysis.** `--cache DIR` (key `cache`) keeps what each
   translation unit gave as `DIR/units/<key>.json` (`src/scan/unit_cache.aiml`):
   its findings before the merge of shared headers, its files and functions for
   the metrics, its macros for the source view and its facts for phase 2. The
   next run takes a unit from there without parsing it when its compile command
   and working directory, the settings (SHA-256 of the oculus binary and of the
   Clang shim and worker, `--loc`, `--single-rule`, `--threshold`,
   `--frontend`, the rule settings and fallback flags, whether the project rules
   run) and the SHA-256 of every file the unit read last time are the same;
   every other unit is scanned and its entry replaced. The project rules always
   run on the facts of all units, cached or not, so the report equals that of
   a full scan. Not noticed: a new header that would now be found earlier on the
   include path; delete `DIR` then. A unit the frontend could not scan at all
. **Compliance overview.** `--compliance FILE` (key `compliance`) reads a
   guideline file: the rule numbers of one guideline in its order and the OC
   rules that check each (`src/report/compliance_model.aiml`). The file is not
   part of this repository; coding-rules writes it (`build_catalog.aiml
   --guidelines`), and it holds numbers only. Per number the run says
   `compliant` (an OC rule of it ran, no finding), `deviations` (no finding, but
   findings taken out by `oculus-ignore` with a justification), `violated`
   (findings) or `not checked` (none of its OC rules ran: not implemented, off,
   another `--single-rule`, below `--threshold`, or a project rule when phase 2
   did not run). The HTML report shows the overview as a part with tiles and a
   table, the JSON report has it under `compliance`, stderr gets one line of
   counts. Units that could not be checked mark the overview incomplete.
   Per OC rule that ran the overview also states how deep it checks against what a
   complete check needs (`depth`, for example `OC-0060: T2 of T3`) and the variants
   of the catalogue it does not find yet (`limits`); doc/bench/README.md, "Depth per
   rule".

## 4. Rules and metrics

```mermaid
flowchart TD
    spec{{"RuleSpec (model)<br/>id, key, title, category, subcategory<br/>severity, on_by_default, languages, standards"}}
    rule[["Rule (interface)<br/>spec() -> RuleSpec<br/>on_ir(function) / on_match(node)<br/>facts() for phase 2"]]
    base["RuleBase<br/>implements Rule, holds RuleSpec"]
    r1["one class per rule"]
    met[["MetricProvider (interface)<br/>LOC, cyclomatic complexity, nesting depth"]]
    thr["threshold rules<br/>(ordinary Rules on metric values)"]
    f{{"Finding (model)<br/>file, line, col, rule_id, severity, text"}}
    spec ---|"carried by"| base
    base -->|"implements"| rule
    r1 -->|"extends"| base
    met --> thr
    thr -->|"extends"| base
    rule -.->|"reports"| f
```

- There is only `Rule`. No `MisraRule`, no `CertRule`, and no classes or
  identifiers named after MISRA or CERT.
- Metrics are not rules. A `MetricProvider` produces values; a threshold rule
  turns a value above its limit into a finding.
- Line counting is our own code. No cloc, neither linked nor as an external
  program. (Lizard, MIT, may serve as a reference for complexity.)
- The rule logic is language-independent where possible: a nesting-depth or
  complexity rule works on the IR and does not care whether the IR came from C or
  C++. Only the frontend differs.
- The data a rule needs from the IR (the "RuleInformation" idea) is part of the
  IR design; it never holds pointers into the Clang AST.

## 5. Rule identity and catalogue

- **The id is a number** and never changes, not even when a standard is updated
  or a rule moves to another chapter. Shown as `OC-0042`. Configuration and
  suppressions use the id.
- Next to the id each rule has a readable **key** per language:
  `<category>.<language><from>-<to>.<chapter>.<subchapter>.<shortname>`, for example
  `style.c90-.4.2.no_goto` and `style.cpp98-.4.2.no_goto` (both OC-0104). Category is
  `style`, `safety`, `security` or `metric`; chapters are our own structure. The key
  may change when a version range changes; the id does not. A rule for C and C++ has
  one id and one key per language.
- The catalogue lives in `Pymann/coding-rules/catalog` (private). The format is
  defined in `catalog/FORMAT.md` there; `catalog/catalog.json` is the generated
  file Oculus will build in; `catalog/REQUIREMENTS.md` lists what the rules need
  from the frontend and the IR (types and implicit conversions for 174 of 435 rules,
  which decides the binding in section 2).
- Mapping to MISRA C / C++ by number only, kept internal in `Pymann/coding-rules`.
  It is not shipped and not shown in the output. No MISRA or CERT rule texts in
  this repository; every message is our own wording.
- **Custom rules** are the project's own, written in its `oculus.json` (section
  6). They have ids 9000 to 9999, a range the catalogue never uses, and the key
  `custom.<section>.<shortname>` (category `custom`), so they are shown, switched,
  graded and suppressed like every other rule.

## 6. CLI and configuration

```
oculus [-p BUILD_DIR] [PATHS ...]
    --config FILE        default: oculus.json in the project root
    --format text|json|csv|sarif|html
    --threshold info|warn|error
    --jobs N             upper limit, see section 3
    --single-rule ID
    -o, --output FILE    the report to FILE instead of stdout
    --loc                line counts and function sizes instead of findings
    --baseline FILE|REV  report only new findings against an earlier JSON report or store revision
    --save-baseline FILE also write the JSON report (with fingerprints) to FILE
    --store DIR          keep the run as a commit of the bare git repository DIR
    --store-branch NAME  its branch (default runs); --tag NAME marks the run
    --no-record          compare with the store, do not commit
    --source-root DIR    fingerprint paths relative to DIR (default .)
    --cache DIR          incremental: unchanged units come from the unit cache in DIR
    --compliance FILE    per rule of the guideline in FILE: compliant, deviations, violated, not checked
    --custom-rules, --no-custom-rules   the custom rules on or off (over custom_rules.enabled)
    --fix                apply the automatic fixes to the files (doc/autofix.md)
    --fix-dry-run        print the automatic fixes as a unified diff instead of the report
    --fix-rules LIST     only the fixes of these rules (44,337 or OC-0044,...)

oculus split-db -p BUILD_DIR -o OUT_DIR

oculus trend [--store DIR] [--store-branch NAME] [--last N] [--format text|json|csv|html] [-o FILE]

oculus format [-i | --check] [--config FILE] FILES...
```

`trend` takes the store and branch from `oculus.json` when they are not given;
`--last N` keeps the last N runs.

`split-db` (`src/scan/program_split.aiml`) writes one compilation database per
program of a CMake/Ninja build tree, `OUT_DIR/<program>/compile_commands.json`, from
the link steps of `build.ninja` (doc/compile_commands.md, "One program per
database").

`--loc` (`src/metrics/loc_report.aiml`) runs only the frontend, no rules. For
every user source file and header of the database (each header once): language
(`C`, `C++` by the unit, `C/C++ Header`), blank, comment and code lines from
Oculus' own lexer classes (a line with code and a comment is code). For every
function definition: physical lines, cyclomatic complexity and nesting depth as
OC-0382 and OC-0383 count them. Totals per language and `SUM`, and per language
the statistics (count, mean, min, max, median, population standard deviation) of
blank, comment and code lines per file and of lines, complexity and nesting per
function. Text, JSON, CSV or HTML (not SARIF); files outside the database are not counted.

- One configuration format: JSON (`oculus.json`). No YAML.
- Precedence: CLI over file over default.
- Two different things that the first draft mixed up:
  - **catalogue** (which rules exist, their attributes): `Pymann/coding-rules`,
    built into Oculus;
  - **project configuration** (which rules are on, which severity, thresholds):
    the `rules` list of `oculus.json`, one entry per rule id:

    ```json
    { "rules": [ { "rule": 42, "enabled": false }, { "rule": 7, "severity": "error" } ] }
    ```

    Keys of a rule entry besides `enabled` and `severity`: `limit` (size
    rules), `percent` and `minimum` (OC-0388), `names` (functions a rule leaves
    alone: pointer-and-count wrappers for OC-0255, customisation points such as
    `format_as` for OC-0294) and `handlers_persist` (OC-0470: the platform keeps
    signal handlers installed, as glibc's `signal` does).

    **Library model** of the project: `library_model` says what the path engine
    cannot see of the project's own functions (its allocator, its release
    function), in the form of the catalogue's library model (doc/ir.md section
    7.2): `{ "library_model": [ { "name": "app_alloc", "null_on_failure": true,
    "returns_resource": "memory" }, { "name": "app_free", "releases": [0] } ] }`.

    **Custom rules** (section 5) are written under `custom_rules`. `enabled`
    (default true; `--no-custom-rules` and `--custom-rules` override it) switches
    all of them on or off. `naming` holds naming rules
    (src/rules/naming_conventions.aiml), each a rule of its own:

    ```json
    { "custom_rules": { "enabled": true, "naming": [
        { "id": 9001, "shortname": "ph_function_prefix", "severity": "error",
          "title": "Exported functions of the pharma module start with PH_",
          "kinds": ["function"], "linkage": "external", "pattern": "PH_[A-Za-z0-9_]+",
          "include": ["src/pharma/**"], "exclude": ["**/vendor/**"],
          "exempt": ["PH_legacy_.*"] },
        { "id": 9002, "shortname": "ph_macros", "kinds": ["macro"], "pattern": "PH_[A-Z0-9_]+" } ] } }
    ```

    Findings: `OC-9001`, key `custom.naming.ph_function_prefix`; the `rules` list
    switches and grades them by id. `kinds`: function, method, global_variable,
    local_variable, parameter, field, typedef, struct, union, enum, class,
    enum_constant, macro, namespace. `pattern` must match the whole name (the linear
    regex of the AIML runtime, no look-around); `exempt` patterns too. `linkage`
    (`external`, `internal`) narrows functions and variables. `include` and
    `exclude` are globs on the declaring file: `*` and `?` within a path segment,
    `**` across directories, a glob without a leading `/` matches at any directory
    boundary, a directory covers everything below it; no `include` means every file.
    `message` replaces the default text, `severity` defaults to warn. A name is
    checked at the first declaration of its entity in a unit; `main`, operators,
    constructors and destructors are left out. A broken entry (id outside the
    range or used twice, shortname not snake_case or used twice, unknown kind,
    bad pattern) is a configuration error (exit 2).

    Phase 2 keys (doc/ir.md section 8): `library` (true: functions and objects
    declared in a project header are called from outside the project), `exported`
    (names called from outside the source, such as assembly or linker scripts). A
    compilation database holds one program: a second `main` is an OC-0051 finding
    and a note on stderr (doc/compile_commands.md, "One program per database"). `-k` / `--keep-going` runs the project rules
    although units had compile errors.

    Baseline keys (section 3, step 8): `store`, `store_branch`, `baseline` and
    `source_root`, overridden by `--store`, `--store-branch`, `--baseline` and
    `--source-root`.

    `cache` (section 3, step 10), overridden by `--cache`.
    `compliance` (section 3, step 11), overridden by `--compliance`.

    Findings in a user macro body (doc/ir.md section 5, "(via macro NAME)"):
    `macro_use_findings` (default true; `--no-macro-uses` sets it false) reports
    them at every use of the macro; false reports each once, at the place in the
    macro body, with "(in macro NAME)". `count_macro_uses` (`--count-macro-uses`)
    adds "(macro NAME used N times)" to the finding at the macro body, for a
    report of how often a violation is applied; with uses still reported it is an
    extra finding at the body. A finding whose code `##` builds stays at its use.

- Language per TU: from the compilation database (`-x`, `-std`, `clang` versus
  `clang++`). Fallback by suffix: `.c` is C; `.cc`, `.cpp`, `.cxx` are C++;
  a header takes the language of the TU that includes it. `--lang` overrides.
  The rule set for the TU is then the catalogue filtered by `languages` and
  `standards`. The `PickPool` cascade from the first draft can implement this
  selection (AIML spec 57); shebang and Python are dropped.

## 7. State of the skeleton

Done: CLI (`sys.arg_dump`), `oculus.json`, `compile_commands.json`, the
`ScanRuntime` group, `Rule` and `MetricProvider` interfaces, the registry, one
example rule (OC-0380 file_length from the catalogue), the line metric, text/JSON/CSV output, exit codes, unit and
end-to-end tests in CI. The Clang worker and RuleInformation (files, types with
their sugar chain, declarations with origin and written type specifiers), and the
first AST rule on it, OC-0040 bitfield_type, tested in CI against its catalogue
examples.

Not yet: the IR beyond files, types and declarations (statements, expressions,
preprocessor events, CFG), running several workers at once (the scanner starts
one worker per unit, one after another), the thread pool, phase 2, loading the catalogue from
`Pymann/coding-rules`. An unknown or malformed flag exits with 1 instead of 2,
because `sys.arg_dump` ends the process itself.

## 8. Open

- Target standard.
- IR design, including what rules need from it (RuleInformation): draft in
  `doc/ir.md`.
- Rule interface details: per TU versus per file, how matcher rules and IR rules
  share one interface.
- Format of the phase 2 facts.
