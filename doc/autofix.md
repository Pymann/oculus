# Automatic fixes and formatting (draft, not final)

Which OC rules Oculus can fix by itself, how a fix is built and applied, and how a
formatter fits in. Token fixes, the OC-0109 brace fix, `--fix` and `--fix-dry-run` are
implemented in `src/fix/`; the rest is the plan.

## 1. What "safe" means

A fix is applied by `--fix` without asking only when it

1. keeps the meaning of the program: the same types, the same overload chosen, the
   same values; in practice the compiler emits the same machine code;
2. depends only on code Clang has seen. Code in `#if` branches that are switched off
   (other platforms, `__EMSCRIPTEN__`, debug builds) is invisible to the scan. A fix
   whose correctness depends on how a name is used elsewhere (`const`, `static`,
   removing an "unused" entity) can break exactly those branches, so it is not safe
   when the function or file has skipped code (`IrNode.has_skipped_code`, the
   skipped-name check of OC-0260/OC-0058);
3. is local: one finding, one place, no change in another file or translation unit;
4. can be checked: every edit carries the text it expects (`old_text`); when the
   file no longer holds it there, the edit is not applied.

Fixes that change behaviour (even for the better) or need a decision (a name, a
type, an error path) are not automatic. Oculus may later offer them as
suggestions (SARIF `fixes`, an IDE quick fix), never in `--fix`.

## 2. Classification of the rules

Counts are the findings of one large C++ code base (85,000 findings) to show
where a fix pays off. Classes:

- **A, token fix**: rewrite one token at the finding's place; needs only the
  finding's position and the line's text. Implemented.
- **B, range fix**: needs the extent of a statement, expression or declaration
  (the IR has begin positions only; section 4 adds end positions). Safe by
  construction.
- **C, range fix with conditions**: safe only when the conditions listed hold;
  `--fix` applies them only when the rule can check those conditions itself.
- **D, not automatic**: a design change or a decision is needed.

### A: token fixes (implemented)

| Rule | Fix | Why it is safe |
|---|---|---|
| OC-0044 no_lowercase_l_suffix (2,265) | `100l` -> `100L`, `1.5f` -> `1.5F` | the suffix's case does not matter to the language |
| OC-0043 unsigned_literal_suffix (167) | `0xFFFFFFFF` -> `0xFFFFFFFFU` | only hexadecimal, octal and binary literals: a literal that already has an unsigned type gets the same type with U. A decimal literal is left alone (with U it can get a smaller type) |
| OC-0337 nullptr_only (1,593) | `NULL`, `0` -> `nullptr` | the rule fires only where the constant is converted to a pointer; `nullptr` converts to the same null pointer and cannot pick an integer overload the old code did not pick. A user macro (`NIL`) or `(void*)0` is left alone |
| OC-0195 explicit_function_address (1,242) | `on_error` -> `&on_error` | a function designator decays to the same pointer; not applied after `::`, `.`, `->` or when `&` is written already |
| OC-0024 no_digraphs | `<%` -> `{`, `<:` -> `[`, `%:` -> `#` ... | digraphs and their tokens are the same token |

### B: range fixes (OC-0109, OC-0254 and OC-0103 implemented)

| Rule | Fix | Needs |
|---|---|---|
| OC-0109 braced_bodies (9,550), **implemented** | `if (c) x;` -> `if (c) { x; }`; a body on a line of its own gets ` {` after the `)`, `else` or `do` and `}` on a new line | end of the body statement including its `;` (`IrNode.end_line`, `end_column`); begin and end in the same file, not in a macro; no directive inside the body |
| OC-0254 no_c_style_cast (7,522), **implemented** | `(T)e`, `T(e)` -> `static_cast<T>(e)` / `const_cast` / `reinterpret_cast` | the frontend picks the cast from Clang's cast kind: a bit cast between object pointers or between pointer and integer becomes `reinterpret_cast`, a cast that only drops qualifiers `const_cast`, the rest `static_cast`. A cast that would need two named casts (drops qualifiers and converts) is left alone, and so is a cast inside a macro |
| OC-0103 boolean_condition (7,964), **implemented** | `if (p)` -> `if (p != nullptr)` (C: `NULL` when it is defined), `if (n)` -> `if (n != 0)` (`0U` for unsigned, `'\0'` for char), `!x` -> `x == 0` | the condition's type; parentheses when the operand is not a primary expression, and around `x == 0` unless it stands alone in a condition. Floating, enum and bool conditions and condition variables are left alone |
| OC-0126 use_return_value (3,010), **implemented, opt-in** | `f();` -> `static_cast<void>(f());` (C: `(void)f();`) | the call's range. Mechanical, but it hides a possibly missing error check: only with `--fix-rules 126` |
| OC-0282 marked_override | `void run();` -> `void run() override;` | the end of the declarator before `;`, `= 0` or the body |
| OC-0258 null_statement_alone | `a = 1;;` -> `a = 1;` | only after `;` or `}`; after `)` the `;` may be a loop's body |
| OC-0114 switch_has_default, OC-0110 final_else | add `default: break;`, `else { }` | safe but adds code someone has to read; opt-in |

### C: with conditions

| Rule | Fix | Condition |
|---|---|---|
| OC-0260 const_if_unmodified (8,953), **implemented** | `int n = f();` -> `const int n = f();`, `int *p = q;` -> `int *const p = q;` | the function has no skipped `#if` code that writes the name (already checked by the rule) and the declaration declares one variable. `const` goes before the type, or before the name when the declarator makes a pointer (a leading `const` would qualify what it points to) |
| OC-0058 pointer_to_const_if_possible | `char *s` -> `const char *s` | as OC-0260; for parameters also every declaration of the function in the project (phase 2) |
| OC-0352 initialize_all_variables (2,631), **implemented, opt-in** | `int n;` -> `int n = 0;` (`0U`, `0.0F`, `'\0'`, `false`, `nullptr` or `NULL` by type), arrays and structures `T t{};` (C: `= {0}`) | not for enums, C `_Bool`, C unions, atomics and variably modified types. It changes a read of an indeterminate value into a read of 0, which is the intended behaviour but not "the same program": only with `--fix-rules 352` |
| OC-0346 single_declarator (562) | `int a, *b;` -> `int a; int *b;` | the declaration specifiers can be repeated (no tag definition, no attribute on the group) |
| OC-0053 static_on_internal_decls | add `static` to the redeclaration | the declaration's begin |
| OC-0262 global_namespace_contents (2,497) | wrap file-local entities into an unnamed namespace | only `static` functions and objects of a source file |

### D: not automatic

OC-0108 single_exit, OC-0248 sized_numeric_types (the right fixed-size type is a
decision), OC-0133 pointer arithmetic, OC-0078/0080/0081 pointer casts, OC-0331,
OC-0349 unscoped enums (changes every use), OC-0161 reserved names (renames across
files), OC-0328 long_long_suffix (on LP64 `L` -> `LL` changes the type from long
to long long), OC-0042 octal literals (the value has to be rewritten, decimal or
hex is a choice), OC-0023 trigraphs (meaning depends on the language mode), all
metric rules, all flow, thread, library and resource rules.

## 3. How a fix runs

```
scan -> findings -> fold macro uses -> suppressions -> [fix] -> baseline -> report
```

- `src/fix/token_fixes.aiml`: class A, `token_fix(finding, line)` gives the edits.
- `src/fix/range_fixes.aiml`: class B, `range_fix(finding, lines)` from the end
  position the rule put into the finding (`Finding.end_line`, `end_column`).
- `src/fix/apply_fixes.aiml`: `Fixer.plan(findings, rules)` collects the edits of
  the findings of the chosen rules; `Fixer.write` writes the files.
- A finding is fixed as a whole (all its edits or none). Findings in a user macro
  body (reported at a use) and suppressed findings (`oculus-ignore`) are not fixed.
- The same edit from several units (a header) is applied once.
- An edit that overlaps or touches an edit taken before is left for the next run:
  the order of two insertions at one place cannot be decided safely, and after
  the first fix the second rule reports again on the changed text. `--fix` says
  how many are left; running it again fixes them.
- Edits are applied from the files' current content; an edit whose `old_text` is
  not found at its place is skipped.

Command line:

```
oculus -p build --fix                 apply the fixes, report what is left
oculus -p build --fix-dry-run         print the fixes as a unified diff (no context
                                      lines); exit 1 when there is something to fix
oculus -p build --fix --fix-rules 44,337   only these rules' fixes
```

The report of a `--fix` run lists the findings that were not fixed; the exit code
counts them. The diff applies with `patch -p0` or `git apply --unidiff-zero`.

## 4. End positions in the IR (class B and C)

`IrNode` had a begin position only. The frontends now give `end_line` and
`end_column` for unbraced bodies (OC-0109); the other range fixes need the same
for the nodes they report:

- `end`: the position after the last token (`Lexer::getLocForEndOfToken`), and
  for a statement that ends with `;` the position after the `;`;
- `range_in_file`: begin and end lie in the same file and neither in a macro;
  rules fix only such nodes.

The rule copies the end into the finding (`Finding.end_line`, `end_column`; the
unit cache keeps it), and `range_fix` builds the edits from it and the file's
lines.

Fixes that need more than the extent (the cast kind of OC-0254, the type of an
OC-0103 condition) are computed by the frontend, which has the types: it gives
each file a list `fix_marks` (`;code:line:col:begin_line:begin_col:end_line:end_col:text`,
`%` `;` and line breaks escaped). The rule attaches the mark of its code and
position to the finding (`attach_fix`, `Finding.fix_line`, `fix_column`,
`fix_text`), and `range_fix` replaces the range with the text.

## 5. Formatter

Decided: an own formatter in AIML (`src/format/`), not Clang's libFormat. It is a
separate command, not part of `--fix`: it changes white space only, and it runs on
files that do not compile and without a compilation database.

```
oculus format [-i | --check] [--config FILE] FILES...
    (none)    the formatted text to stdout
    -i        rewrite the files that change
    --check   one line `FILE: not formatted` per file that would change; exit 1
```

- `format_lexer.aiml`: our own tokenizer (not Clang). A directive with its
  continuation lines, a block comment and a raw string are one token each.
- `format_layout.aiml`: the white space between the tokens. Version 1 keeps the
  line breaks (empty lines limited to `max_blank_lines`) and sets
  - the indentation: one level per brace (a switch two with `indent_case_labels`,
    a namespace or `extern "C"` none without `indent_namespaces`), the body of an
    `if`, `else`, loop or `do` without braces one level deeper (an `else` at its
    `if`), one more inside parentheses and for a statement continued after or
    before an operator, `case`/`default` and access specifiers one less,
    directives in column 1;
  - the spaces on a line: none inside `()` and `[]`, before `,` `;` `)` `]`, around
    `.` `->` `::`; one after `,` and `;`, between `if`/`for`/`while`/`switch`/`catch`
    and `(`, before a `{` after `)`, `else`, `do` or `try`, around assignments,
    comparisons, `||`, `?`, `/`, `%`, `|`, `^`. Operators whose meaning depends on
    context (`*`, `&`, `&&`, `+`, `-`, `<`, `>`, `<<`, `>>`, `:`) keep the spacing
    as written (collapsed to one space).
- `format_command.aiml`: lexes the result again; if its tokens or its line
  structure differ from the file's, the file is not written (exit 2). This makes a
  layout bug visible instead of changing the program.

Style: the `formatter` section of `oculus.json`:

```json
{ "formatter": { "indent_width": 4, "use_tabs": false, "max_blank_lines": 1,
                 "indent_case_labels": true, "indent_namespaces": false,
                 "space_before_control_paren": true } }
```

Next: a column limit with line breaking (penalties for breaks at operators,
after `(` and `,`, alignment of arguments), brace placement (attach or own line),
alignment of trailing comments and declarations, both branches of `#if` with
different nesting, a rule finding per unformatted file, and `--fix` running the
formatter on the lines it changed.
