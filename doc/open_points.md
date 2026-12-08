# Open points of the rules

Kept up to date with every rules batch. Only rules: each entry says what is open
and what it waits for. Rule numbers are the catalogue ids (Pymann/coding-rules).

## Decisions needed

- **OC-0315 macros_at_global_scope.** Every #define or #undef inside a namespace
  counts, including the configuration macros fmt and gtest define between
  their namespace macros (239 findings in fmt, 206 of them in gtest). It is correct
  by the rule text. Open: should headers that only wrap a namespace be treated
  differently?

- **OC-0451 seeded_prng, test code.** The rule exempts tests that seed with a
  constant on purpose when the project configuration marks the file as test
  code. There is no such key yet, so every constant `srand` seed is reported.
  `rand` without any `srand` and C++ engines are not checked yet (cross-TU).
- **OC-0468 async_safe_signal_handlers, platform.** The POSIX list is always
  used (the platform is assumed to be POSIX). Open: a configuration key for
  non-POSIX targets, where only `_Exit`, `abort`, `quick_exit` and `signal`
  are safe.

- **Target type properties (TODO, OC-0475 and other essential-type rules).**
  The properties of the target's types must be configurable, in particular
  whether plain `char` is signed or unsigned. Only then can an expression
  like `char min = zFormat[1] - '0'` be evaluated correctly. Open: an
  `oculus.json` key, or taking it from the target triple and compile flags
  (`-funsigned-char`, `-fsigned-char`). OC-0475 stays as it is until then.

## Left out on purpose

- **OC-0386** catch_all_handler_last and **OC-0329**
  no_mixed_prefix_concatenation: Clang rejects such code. A unit that does not
  compile is reported as such and is not checked. (0386 is listed in
  catalog/not_implemented.txt; 0329 is not listed yet.)
- **OC-0189** (_Atomic void): only a compile-error example. Same reason.
- **OC-0084** no_pointer_float_cast: only a compile-error example. Same reason.
- **OC-0122** no_implicit_declaration and **OC-0154** conditional_in_one_file:
  only compile-error examples. Same reason.
- **OC-0142** include_form: an `#include` of anything but `<name>` or `"name"`
  does not compile either.

## Deferred: needs more frontend or IR

- **OC-0196**: qualifiers on function types. Clang drops the qualifier before the
  AST, so the IR never sees it.
- **OC-0141** (characters in header names), **OC-0322** (C library headers in
  C++) and **OC-0375** (`std::vector<bool>`): deferred in earlier batches. The
  detailed reasons still need writing up here.

## Scope limits of implemented rules (until phase 2, cross-TU facts)

- **OC-0016** unused parameters: only functions with internal linkage whose
  address is not taken in the unit. Others may be callbacks defined elsewhere.
- **OC-0057** implicit enum values: reported only when an *earlier* enumerator
  has the value. A later explicit alias (`LAST = C`) counts as intended.
- **OC-0063** double initialisation: only lists whose elements are all designated
  and have no ranges. Lists that mix positional and designated elements are not
  checked yet.
- **OC-0286** explicit base construction: classes with dependent bases (templates)
  are not checked, and a base with no data members (an interface that has only a
  vtable) does not count.
- **OC-0337** and **OC-0250** (0/NULL): judged by the implicit conversion above
  the constant, so uses inside templates whose types are not known yet are not
  reported. OC-0250 counts only integral conversions of NULL.
- **OC-0353**: only comparisons where one side is written as `&Class::virtual_fn`;
  two member-pointer variables are not known statically.
- **OC-0273** const member returning a mutable handle: deferred. The exception for
  non-owning views needs a configuration key first (span-like classes return `T*`
  from const members by design).
- **OC-0100** float loop counter: only loops whose whole condition is one
  comparison with the variable as one side, stepped by `++`, `--`, a compound
  assignment or `v = ...v...`. Conditions joined with `&&`/`||` and convergence
  loops such as `while (fabs(x - y) > eps)` are not checked.
- **OC-0255** array decay: only calls of functions not declared in a system header
  (no builtins, no operator calls, no constructors). A `va_list` argument and a
  `?:` that picks between string literals are not reported.
  Project wrappers that take a buffer and its count (imgui's
  `ImFormatString(buf, IM_COUNTOF(buf), ...)`) are reported unless listed in the
  rule's `names` key of oculus.json.
- **OC-0284** and **OC-0049**: a member or definition whose name a macro made with
  `##` (gmock's MOCK_METHOD, Zephyr's K_*_DEFINE buffers) is not reported.
- **OC-0330**: only `T name();` with nothing between the parentheses. A
  parenthesised declarator `T (name);` and the vexing parse with arguments
  (`Widget w(Timer());`) are not reported yet.
- **OC-0078**, **OC-0079**, **OC-0080**, **OC-0081**, **OC-0083**, **OC-0085**:
  explicit casts only (implicit conversions between these pointer types do not
  compile cleanly anyway). A chain such as `(int)(long)p` is reported once, at the
  outermost cast. OC-0080 does not look through common initial sequences:
  `(unixFile *)pFile` in sqlite is reported.
- **OC-0081** and **OC-0082**: the configuration keys of the rule text do not
  exist yet. In C, `uintptr_t` casts are reported, and there is no hardware-access
  header. In C++ only `uintptr_t` is allowed. For OC-0082 no function is marked as
  a callback. Exempt are `malloc`, `calloc`, `realloc`, functions with the
  `malloc` or `alloc_size` attribute, and functions whose name contains `alloc`
  (project wrappers such as `sqlite3_malloc`).
- **OC-0090** explicit_precedence: `&&` against `||`, and shifts or bitwise
  operators against another binary operator. The conditional operator and
  `sizeof` of a non-primary expression are not checked yet. `sizeof *p` is the
  usual idiom, so that part needs a decision first. An operand that one macro
  spells and the outer operator another file position spells is left out.
- **OC-0111** and **OC-0113**: switches with code skipped by `#if` are not judged.
  OC-0113 only knows how a clause ends when the last statement is a jump, a
  throw, a noreturn call, a block or an if/else of such statements. A clause
  ending in a loop, a nested switch or try is not reported. `goto` counts as an
  end. `[[fallthrough]]` is reported: the configuration key does not exist yet.
- **OC-0140**: the `extern "C" {` and `}` around includes do not count as code,
  and neither does code skipped by `#if`. X-macro files cannot be configured yet.
- **OC-0284**: a class whose data members are all public is plain data and is
  not reported, even with a constructor (the rule text's "plain structs whose
  data is all public"; imgui's `ImVec2`).
- **OC-0045**: a literal passed to a function declared in a system header is not
  reported (the configurable list does not exist yet), and neither is a variadic
  argument or a `?:` that picks a literal.
- **OC-0161**: library names only for functions and variables at file scope that
  do not declare again what a system header declares. The list of names is a
  fixed set of common C library functions and objects, not the full library.
  Names that a macro body writes or pastes (Zephyr's `LOG_MODULE_REGISTER`) are
  not reported at the macro's use.
- **OC-0126** use_return_value: the ignorable list of the rule text is not a
  configuration key yet. Built in: the printf family that writes to stdout or to
  memory (`printf`, `sprintf`, `snprintf` and their `v`/wide forms; the
  catalogue reports `fprintf`) and the C functions that return their first
  argument (`memcpy`, `strcpy` and the like). Members and functions of the C++
  standard library count only when marked `[[nodiscard]]` (the catalogue reports
  `empty()` but not `erase()`). A discarded `?:` or comma operand is not checked.
- **OC-0148**: only conditions that are one integer literal or one object-like
  macro whose replacement (through other such macros) is one integer literal.
  Arithmetic conditions such as `#if A + B` are not evaluated.
- **OC-0149**: conditions with `&&`, `||` or `?:` are not checked (their short
  circuit may skip the identifier), nor are the arguments of anything called
  (`__has_include`, `__has_attribute`, function-like macros) or identifiers
  that only a macro of the condition expands to.
- **OC-0153**: GNU line markers (`# 12 "file"`) and the extension directives
  Clang accepts (`#include_next`, `#import`, `#ident`, `#sccs`, `#assert`,
  `#unassert`) count as valid.
- **OC-0369** constant assert: only arguments made of literals, `true`, `false`,
  `!`, `&&`, `||` and parentheses. `assert(sizeof(int) == 4)` is not seen. An
  assert written in a macro body is reported once, at the definition.
- **OC-0061** braced initializers: only the outermost written list is judged,
  and each written list gives at most one finding (at its first sub-object
  without braces). Not checked: lists with designators, the zero initializer,
  anonymous structure or union members, and the members of system-header classes
  (`std::array<int, 3> a = {1, 2, 3}`). A sub-list whose first value is itself a
  braced list is taken as braced.
- **OC-0412** single atomic reference: only `_Atomic` variables named directly
  (not members, not C++ `std::atomic`). A repeat inside a system macro's
  expression (`atomic_store(&a, atomic_load(&a) + 1)`) is not reported, because
  the operand is spelled in the header.
- **OC-0463**: only `pthread_kill` with a constant signal other than 0; `raise`
  and `kill` from a thread function are not checked (no notion of thread
  functions yet).
- **OC-0375**: only written `std::vector<...>` types; an instantiation reached
  only through a template parameter is not reported.
- **OC-0096** lone increment: the other side effect is an assignment, another
  builtin `++`/`--`, `new`, `delete`, `throw`, or a call of a function known to
  have an effect (visible body judged impure, or a library function that is not
  pure). Calls of functions without a visible body outside the system headers,
  calls through pointers and volatile reads are not counted; overloaded `++` on
  iterators (`*out++ = v`) is not checked. Findings in the real projects:
  yyjson 168, fmt 41, sqlite 418, imgui 75, Zephyr 15.
- **OC-0475**: `signed char` named by a typedef (`int8_t`, sqlite's `i8`,
  imgui's `ImS8`) is a small integer, not a character, and is not reported;
  casts to enum types neither. Arguments are only checked for the ctype
  functions (`strchr(s, c)` converts back to char). Implicit widening in
  arithmetic (`c - '0'`) and in initialisation is not reported.
- **OC-0251**: constant operands (`'+' << 16`, enumerators) are not reported.
  An implicit conversion back to the small type (`std::uint8_t x = ~m;`) is
  reported, as the rule asks for a cast.
- **OC-0338**/**OC-0339**: "may outlive the call" is: returned, assigned to a
  member or static variable, given to `std::thread`, `std::jthread` or
  `std::async`, or added to a member container. Other asynchronous APIs and
  local containers are not recognised (no configuration key yet).
- **OC-0406**: thread creation is judged per unit (phase 2 can use the whole
  program); `getenv` is not reported.
- **OC-0409**: any enclosing loop counts; whether its condition re-tests the
  awaited predicate is not checked. `pthread_cond_wait` is not in the rule text
  and not reported.
- **OC-0094** and **OC-0098** (side effects in initializer lists and after
  `&&`/`||`) are not implemented yet: almost every finding would be a call,
  and the rule texts exempt functions without side effects, which needs a
  configuration key (pure functions, project getters) first.
- **OC-0365**: every `delete` is reported, as the rule text says (decided; the
  catalogue's bad example now expects its `delete` too). A pointer given to a constructor of a class with a
  destructor of its own counts as handed to an owner (`std::locale`); owners
  reached through a function call (`listeners()->Append(new L)`) are not
  recognised, and the resource-manager configuration key does not exist yet.
- **OC-0424**: "known to be aligned" is: an allocation result, a variable or
  field with enough declared alignment, a member whose offset in an aligned
  object is a multiple of the target alignment, and container_of with
  `offsetof`. Byte offsets that are aligned by construction (sqlite's
  `ROUND8` layouts within one allocation) are reported.
- **OC-0296** (explicit instantiation after a specialisation) is not
  implemented: Clang keeps no node for such an instantiation, only a warning.
- **OC-0032**: locals hiding class members, and members hiding namespace-scope
  names, are not checked; names of system headers (`timezone`, `optarg`) do
  not count as hidden globals.
- **OC-0031**: the limit is 63 characters (C99); the C90 limit of 31 and the
  configuration key do not exist yet.
- **OC-0332**: only member functions that override nothing; an override that
  hides other overloads of its name is not reported. fmt's formatters that
  derive from `formatter<string_view>` and declare their own `format` are
  reported, as the rule text says.
- **OC-0334**: volatile objects are not reported (the hardware-register
  configuration does not exist yet), and neither are variables whose name a
  macro body writes or pastes (Zephyr's `K_THREAD_STACK_DEFINE`,
  `LOG_MODULE_DECLARE`).
- **OC-0355**: a private copy or move member that is declared and never defined
  (the pre-C++11 way to forbid copying) is left out like a deleted one.
- **OC-0354**: only the "some but not all five declared" part; inconsistent
  copy and move definitions within a full set are not checked.
- **OC-0233**: only a parameter used twice inside one association. A use
  outside the `_Generic` is not reported, because it may be on another branch of
  the macro (Zephyr's cbprintf packing).
- **OC-0281**: only the "defined twice on one path" part; overriders in two
  sibling bases that share a virtual base are not checked. gtest listeners that
  override `EmptyTestEventListener`'s empty definitions are reported, as the
  rule text says.
- **OC-0290**: only templates whose parameters all take any type
  (`format(format_string<T...>, T&&...)` is not reported). Constraints are
  recognised as requires clauses, type constraints and `enable_if` in the
  spelled types.
- **OC-0347**: references to a volatile local (bound or passed by reference)
  count as leaving the function only through `&` and by-reference lambda
  captures.
- **OC-0293** (dependent base names) is not implemented yet.
- **OC-0294**: only named non-member calls (operators and member calls are not
  checked) to functions of the user's. Customisation points meant to be found
  later (fmt's `format_as`, ADL `begin`/`end`) are reported unless listed in the
  rule's `names` key of oculus.json.
- **OC-0307**: "can throw" is a throw, a new, or a call or construction of
  something not noexcept; destructors of temporaries are not considered.
- **OC-0230**: "a type that cannot match" is not checked, only qualified,
  array, function and atomic association types.
- **OC-0280**: private members of bases do not count.
- **OC-0299** (uniform viable set) is not implemented: the candidate set of
  overload resolution is not kept in the AST.
- **OC-0410**: only within one unit (the `signal` call and the thread creation
  in the same translation unit) until cross-TU facts exist.
- **OC-0420, OC-0470, OC-0471**: handlers are only the functions named directly
  in `atexit`, `at_quick_exit` or `signal` of the same unit; `sigaction`
  handlers are not followed. 0420 looks only at calls written in the handler
  itself.
- **OC-0432**: only the direct form `b[strlen(b) - 1]` on a variable filled by
  `fgets` in the same unit; a length kept in a variable is not followed.
- **OC-0468, OC-0469**: only what a handler named in `signal` does itself;
  functions it calls are not followed, and `sigaction` handlers are not seen.
- **OC-0419, OC-0459**: "on the same path" is the order within one function
  (see `late_group_drop` in doc/ir.md); copies of `envp` are not followed.
- **OC-0452**: only `asctime(&variable)`; any comparison of a member of the
  variable counts as a check.
- **OC-0472**: only local pointers initialised from a literal and never
  changed; literals reaching a pointer otherwise are not followed.
- **OC-0470**: `signal(sig, SIG_DFL)` and `SIG_IGN` in a handler are not
  reported; `handlers_persist: true` in oculus.json turns the rule off for
  platforms that keep handlers installed.
- **OC-0022**: the strict reading stays (decided): an octal or hex escape must
  be followed by the end of the literal or another escape, also where the next
  character could not continue it (`"\x1b[0m"`, `"One\0Two"`).
- **OC-0343**: every built-in unary `+` is reported, written literals such as
  `+1.0f` included (decided).
- **OC-0361, OC-0312, OC-0306**: "can throw" is known only for code with a
  body in the unit and for C++ library functions; calls of the user's
  functions defined in other units are not reported (phase 2). A throw inside a
  try block is never reported, whatever its handlers catch. Destructors of
  static objects are not looked at.
- **OC-0314**: only a local `std::thread` built with a function and never named
  again; the other implicit terminate paths are left to their own rules or not
  checked.
- **OC-0435**: a position counts as filled when the unit has an `fgetpos` of the
  same variable and stream anywhere, not on every path.
- **OC-0462**: only stores into `sin_port`/`sin6_port`; buffers given to
  `send`/`recv` are not followed.
- **OC-0460**: the uid and the gid functions are reported (decided; the
  catalogue's bad example now expects its `setgid` too). A path that goes on
  without testing a stored result is not checked yet.
- **OC-0303**: exceptions of types derived from the standard ones (fmt's
  `system_error`, `assertion_failure`) count as user types: their
  construction is followed like any other.
- **OC-0378**: only the half "a forwarding reference passed on without
  std::forward", and only for a single use outside loops and pack expansions;
  `std::forward` applied to something else is not checked yet.
- **OC-0421**: `strto*` is reported only with a null end pointer; whether the
  end pointer and errno are examined afterwards is not checked.
- **OC-0322**: only includes written in C++ files (.cpp, .cc, .hpp and so on);
  plain `.h` headers may be shared with C and are left alone.
- **OC-0433, OC-0456, OC-0458**: the order of statements in one function
  stands in for paths (see doc/ir.md).
- **OC-0014, OC-0180, OC-0121, OC-0010**: within one unit until phase 2.
  OC-0014 looks only at macros of the main file (headers can be used by other
  units); in an amalgamation such as sqlite3.c the public header text is part
  of the main file, so its unused interface macros are reported (55). OC-0180
  only in C and only for objects of the main file with internal linkage.
  OC-0121 follows only direct calls. OC-0010 only sees statements that follow
  a jump in the same block.
- **OC-0086**: only in C (C++ is OC-0337). sqlite writes 0 for null pointers
  throughout (3937 findings); they are correct by the rule text.
- **OC-0177**: only an `fclose` that runs unconditionally before the use in
  the same function (an fclose in a branch, such as an error path that then
  returns, is not followed); paths through other functions are not checked.
- **OC-0138**: only copies within one named variable at constant offsets;
  copies through two different pointers that may alias are not checked.
- **OC-0135**: returns and stores into static objects; addresses stored into
  heap objects or out parameters are not followed.
- **OC-0194**: within one unit; a function counts as non-returning only when
  the CFG shows it, so calls to functions not declared noreturn keep it
  returning.
- **OC-0182**: an argument that is a single macro name is not expanded and
  not reported (Zephyr passes devicetree macros); a minus sign makes the
  argument an expression and is reported.
- **OC-0046, OC-0122, OC-0142, OC-0154, OC-0189, OC-0302, OC-0329, OC-0386,
  OC-0414**: taken from Clang's diagnostics, so they depend on Clang
  reporting the construct; such a unit is still checked by all rules.
- **OC-0179**: only these obsolescent features: functions without a prototype
  (C before C23), a storage class after a type keyword or qualifier (C, not
  after a struct or typedef name), `register` (C++). Others (ungetc at the
  start of a file, realloc to size 0, and so on) are not checked yet.
- **OC-0084, OC-0311, OC-0342**: taken from Clang's diagnostics like batch 38.
- **OC-0200**: only a string literal argument with a constant size that
  reaches its terminator; prefix compares (size up to the characters) and
  strings in arrays are not reported.
- **OC-0201**: type punning with memcpy (sqlite and yyjson copy between
  doubles and 64-bit integers, 37 findings) is reported; it is what the rule
  text forbids.
- **OC-0195**: sqlite passes function names without & throughout (839).
- **OC-0217, OC-0212**: within one function and on named variables only;
  OC-0212 needs every mtx_init of the variable to name its kind.
- **OC-0033**: the limit is 63 characters (31 before C99); the rule text says
  it is configurable, a configuration key is not there yet. Zephyr's
  generated devicetree header has 490 such names (genuine).
- **OC-0259**: only continue in while and do loops; whether a for loop is
  well-formed is not checked yet.
- **OC-0175, OC-0450**: within one function, on local variables.
- **OC-0030**: within one unit; before C99 (yyjson's compile_ansi.c with
  -ansi) the 6 case-insensitive characters make every yyjson_ name clash (50).
- **OC-0352**: many findings (sqlite 5027, yyjson 1031); a C++ object whose
  class has a trivial default constructor counts as initialised.
- **OC-0297**: fmt specialises formatter (primary in base.h) for standard
  types in chrono.h, std.h and so on (54); reported as the rule text says.
- **OC-0222, OC-0224, OC-0404**: within one function (OC-0224 also one call
  deep); OC-0222 only in functions that also unlock the mutex, so lock
  wrappers are not reported.
- **OC-0054**: C only, objects at file scope of the main file; statics that
  a macro defines (Zephyr's LOG_MODULE_REGISTER and the like) are skipped.
- **OC-0058**: definitions in the main file; a parameter passed on to a
  function that takes a pointer to mutable counts as written.
- **OC-0260**: C++ locals of scalar or pointer type with an initializer;
  record and array objects are not checked yet.
- **OC-0147**: parameters next to `<`, `>`, `&`, `*`, `::` and `:` are not
  reported in C++ (template arguments, declarators), nor a parameter that
  is followed by `*` or `&` as a declarator or cast, the whole right side of
  an assignment or initializer, or the middle operand of `?:`.
- **OC-0211**: only the `__c11_atomic` builtins and C11 fences, as stdatomic.h
  maps them; GNU `__atomic` builtins (sqlite) are not reported.
- **OC-0091**: only constant shift amounts; variable amounts need value
  ranges from data flow.
- **OC-0445**: constant zero divisors, and divisions by a parameter that the
  function never checks (any comparison or test of it outside `assert`
  counts as a guard); other variables need value ranges. `-1` with the most negative value is
  not checked yet.
- **OC-0437**: from Clang's format checks, so only functions declared with
  a format attribute (the C library and wrappers that say so).
- **OC-0184**: within one unit (C); other units in phase 2.
- **OC-0188**: only the first use in the source, outside loops, through the
  C11 atomic builtins; allocated atomics are not checked yet.
- **OC-0427**: only writes through a cast of the object's own address, or a
  local pointer initialised with it and never changed; pointers passed on
  to other functions are not followed.
- **OC-0453**: only uses that do not compile (the name is a function-like
  macro used without call); taking the address of errno and redeclaring
  these names are not checked yet.
- **OC-0249**: memcpy and pointer casts only; union members, std::bit_cast
  in templates, and the configurable serialiser exemption are not there yet.
- **OC-0285**: directly in the constructor or destructor; functions called
  from one are not followed yet.
- **OC-0206**: local pointer variables within one function; results stored
  elsewhere (members, globals) are not followed.
- **OC-0400**: sizes that are an unchecked parameter; other size
  expressions and the configurable upper bound need value ranges.
- **OC-0454**: va_arg after va_end within one function; va_arg before
  va_start and a va_list passed to another function are not checked yet.
- **OC-0093**: fmt computes modular inverses in constants (`inv5 * inv5`,
  2 findings); reported as the rule text says. A configuration key for
  intended wrap-around is not there yet.
- **OC-0261**: constants only; flag enums are recognised by their values
  until a configuration key marks them.
- **OC-0174**: literal file names within one function.
- **OC-0035** and **OC-0036**: within one unit (other units in phase 2).
  Decided for C++ (2026-11-29): a name counts with its namespaces, classes,
  scoped enums and specializations, and a function body adds nothing. The same
  local type in two functions, a local type against a parameter of another
  function and types a macro declares at each use are reported (the rule text
  and the catalogue cases `bad_two_functions`, `bad_other_function` and
  `bad_macro` hold this). fmt has ~360 such findings, mostly from
  `FMT_STRING`/`FMT_COMPILE`.
- **OC-0428**: C++ classes with base classes or virtual functions are not
  judged (their layout holds more than the members).
- **OC-0013**: tags of the main file only; a tag defined in a header may be
  used by another unit (phase 2). No finding in the five real projects:
  their typedefs either have the tag's own name or the tag is used.
- **OC-0060**: what Clang's uninitialised-use analysis finds (definite reads
  and reads on the path of one branch); "may be unset" through loops and
  objects passed by address are not reported. No finding in the five real
  projects.
- **OC-0012**: types of the main file only (headers in phase 2, with the list
  of interface headers). Member types of C++ classes (`value_type`,
  `iterator_category`) are not judged: templates use them through `T::name`,
  which no declaration of the unit shows. An enumerator in use counts as a
  use of its enum.
- **OC-0037** and **OC-0038**: C only, within one unit (other units in
  phase 2). Static locals have no linkage and are not counted as internal
  names: with them, sqlite's `static const ... x[]` would make every other
  `x` of the amalgamation a finding (325 instead of 6). Decided: a static
  local has no linkage and is not an internal name; the rule text's
  exception for static locals therefore never comes into play.
- **OC-0235**: a single use that takes the address, binds a reference or is
  an output argument is not reported; functions with code skipped by the
  preprocessor are not judged. No finding in fmt and imgui.
- **OC-0379**: straight-line code in one block; moves inside a branch or a
  loop, and uses in later blocks, are not followed yet. fmt's tests read
  their own classes after a move to check the moved-from state (5
  findings); reported as the rule text says, which exempts only the smart
  pointers.
- **OC-0094** and **OC-0098**: calls count as side effects unless the
  function is known to be pure (see `doc/ir.md`, batch 57); a function
  declared without a body in the unit is not known and is reported, as are
  calls through pointers in the operand itself. Inside a body that is being
  judged, calls through pointers or function objects are taken as pure, and
  copies into the function's own objects (`memcpy(&local, ...)`) are not
  writes. Volatile reads are reported (no configuration key yet). OC-0094 is C
  only: C++ evaluates braced lists in order.
- **OC-0316**: decided 2026-11-29 (rule text, `coding-rules/internal/DECISIONS.md`):
  macros that cannot be a function are not reported; a called parameter is
  exempt in C only. Decided 2026-12-02 with Nikolai: a cast type and `sizeof` of a
  parameter are reported in C too, and the C exemption for constant uses holds
  only where C needs a constant (case label, array size, static initializer,
  enumerator, bit-field width, static assertion). MIN/MAX, likely/unlikely and
  `#ifndef` defaults stay reported (Nikolai content with the decisions).
  Within one unit: a header macro is judged only by units that use it, so a
  header macro nobody uses is not reported (phase 2 could combine the units).
  Findings in the real projects: yyjson 11, fmt 4, sqlite 142, imgui 47,
  Zephyr 22 (expressions such as `MIN`, flag tests, `IM_COUNTOF` in C++).
- **OC-0242**: names are compared within the file or a namespace, within one
  record, and for locals with what they can see (enclosing blocks, parameters,
  members of the class of a method, the enclosing namespaces and the file).
  Macros, template parameters, methods and labels are not compared. Strict
  reading: case-only pairs of a type and a variable (`Db`/`db`) and a parameter
  next to a member with an underscore (`specs`/`specs_`) are reported. Findings
  in the real projects: yyjson 31, fmt 692, sqlite 782, imgui 225, Zephyr 85.
- **OC-0248**: written types only (a typedef, a template parameter, `auto` or
  `decltype` in between is fine); `char`, `bool`, bit-fields and typedef
  declarations are not reported, nor the signature of `main`, of overriding
  methods, operators, conversions, functions also declared in a system header,
  and functions whose address the unit takes (callbacks). A callback
  registered in another unit is still reported (phase 2). Loop counters are
  reported; a project setting to allow `int` counters does not exist yet.
  Findings in the real projects: yyjson 725, fmt 1300, sqlite 7501,
  imgui 6096, Zephyr 1111.
- **OC-0048**: within one unit, each declaration against the previous one
  (phase 2 for other units). Types compare as written: aliases by their
  qualified name (a using-declaration of an alias counts as the alias), the
  rest by the canonical type; top-level qualifiers of parameters, unnamed
  parameters, templates, deduced return types and completed array bounds are
  not compared. Findings in the real projects: yyjson 59, fmt 31, sqlite 135,
  imgui 113, Zephyr 11 (parameter names that differ from the header).
- **OC-0467**: an effect (`++`, `--`, assignment, `new`, `delete`, `throw`, a
  call known to have an effect) written entirely in a macro argument is
  reported when the program holds it more than once within one expansion; an
  argument the macro drops is reported when it contains `++`, `--` or an
  assignment and no other expansion evaluates its text. Parameters that are
  only stringified or pasted do not count as dropped. Findings in the real
  projects: yyjson 2 (`repeat16`), fmt 20 (`EXPECT_PRINTF`), sqlite 44
  (`VVA_ONLY`, `TESTONLY`, `assert` without NDEBUG checks), imgui 0, Zephyr 4.
- **OC-0236** (C++): reported only when the body is known to do nothing; a
  call through a pointer, a member or operator call, a function without a
  visible body that is not known to be pure, statics, lambdas and `try` count
  as effects. Empty bodies, virtual functions, operator functions and bodies
  with code the preprocessor skips are not reported. Findings in the real
  projects: none.
- **OC-0247** (C++): definitions in the main file at namespace scope with
  external linkage whose declarations are all in the main file. Not reported:
  `main`, inline and `constexpr` functions, methods, operators, templates, and
  entities reached by the linker or the runtime (`used`, `constructor`,
  `destructor`, `weak`, `alias`, `section`). ADL hooks such as `format_as` for
  a type of the same file are reported. Findings in the real projects: fmt 74
  (test files), imgui 2.
- **OC-0268** (C and C++): a function body that mixes assembler statements with
  other code. Glue around the assembler is accepted: empty statements, local
  declarations with simple initialisers, `(void)` casts and a return of a
  variable or literal. Not reported: `asm` statements with an empty template
  (compiler barriers), and bodies that come entirely from one macro use.
- **OC-0178** (C): `_Thread_local`/`thread_local` objects and `#include` of
  `<threads.h>` or `<stdatomic.h>`; for C23 also `constexpr` objects, `typeof`
  and `typeof_unqual`, and `_BitInt`. The GNU spellings `__thread` and
  `__typeof__` are extensions and left to OC-0002. Not covered yet: `#embed`
  (the shim records no such directive) and a configurable feature list.
- **OC-0356** (C++): a written constructor that leaves a member of scalar type,
  an array of scalars or a trivial aggregate without a value. A member counts as
  set when the initialiser list or the body names it at all (no path analysis
  yet, so a member set on one path only is not reported). Not reported: members
  with default member initialisers, class-type members with their own
  constructor, references, anonymous unions and structs, delegating and
  defaulted constructors, unions, and constructors that use `this` otherwise,
  call a member function, make a call not resolved in a template, or hold
  skipped preprocessor code. Findings in the real projects: fmt 3, the others 0.
- **OC-0449** (C and C++): so far only the first half. Reported: `malloc`,
  `realloc` or `aligned_alloc` of the C library with a constant, non-zero size
  smaller than the complete type of the pointer the result is converted to (not
  void or character pointers). Open: sizes that are not constant, and the
  wrapping `count * size` multiplication, which needs value ranges.
- **OC-0318** (C++): object-like macros whose body is code (a statement
  keyword, a brace or a semicolon), a type made only of type keywords, names,
  `::`, `*` and `&` with at least one built-in type keyword, or qualifiers,
  specifiers and attributes only (`constexpr`, `inline`, `static`,
  `__attribute__((...))`, `[[...]]`, `__declspec(...)`; strict reading decided
  2026-11-30). Not reported: a macro that only renames another macro, constants
  that could be `constexpr`, bodies with string or character literals.
  Function-like macros are left to OC-0316. Findings in the real projects: fmt 20,
  imgui 7, yyjson 3.
- **OC-0327** (C++): names starting with `_` and an upper-case letter or
  holding `__`, names with characters outside the basic source set, and
  functions and methods named in upper case only (not `extern "C"`), at every
  declaration. Open: upper-case variables and members that are not constants
  (the IR does not carry constness yet), and configurable naming patterns per
  kind of entity. Findings in the real projects: imgui 181 (165 reserved forms
  such as `_TexData` and `stbtt__edge`, 16 upper-case functions), fmt 2 (gtest
  `RUN_ALL_TESTS`).
- **OC-0103** (C and C++): conditions of `if`, `while`, `do`, `for` and `?:`
  and the operands of `!`, `&&` and `||` that are not essentially Boolean,
  reported at every use (decision 2026-11-30): conditions in a user macro body
  at each use of the macro, also `do ... while (0)`, `assert(ptr)`,
  `x && "message"` and C++ conditions that declare a variable. Boolean are:
  `bool`/`_Bool` values (also functions returning them and C++
  `operator bool`), comparisons, logical operators, values whose type is a
  typedef or macro named `bool`, `boolean`, `bool_t` or `boolean_t` (any case;
  a configuration key is still open), `true`/`false`/`TRUE`/`FALSE` from a
  macro, and `__builtin_expect` (`likely`) of a Boolean. Not reported:
  conditions written entirely in system headers, template instantiations (the
  template itself is checked). Findings in the real projects: sqlite 5630,
  imgui 2395, yyjson 1672, Zephyr 278, fmt 150.
- **OC-0074** (C only so far): explicit casts from Boolean to another
  category, to Boolean from a non-Boolean (except the constants 0 and 1), to an
  enum from anything but the same enum, from floating to character, and to
  character from anything but a character or an integer constant. Categories as
  in CONCEPTS.md: enumerators of a named or typedef'd enum belong to that enum,
  character constants are characters, Boolean as in OC-0103. Not reported:
  casts to void, pointer and record operands, signed/unsigned casts (OC-0077).
  A cast written in a user macro body is reported at each use of the macro.
  Composite operands whose operands do not share one category (character
  arithmetic such as `v % 10 + '0'`) have no essential type and are not reported.
  Open: the C++ form (static_cast and C++ categories). Findings in the real projects:
  yyjson 92, Zephyr 23, sqlite 13.
- **OC-0077** (C only so far): explicit casts of a composite expression (binary
  arithmetic or bitwise operator, conditional operator; not an integer constant
  expression) to another category or a wider type. Essential type of the operands
  as in CONCEPTS.md, width by the size of the type; a non-negative integer
  constant takes its partner's category and its smallest width. No report when the
  operands do not share one category, for character or enum arithmetic, signed
  shifts and pointer operands. Open: the C++ form. Findings in the real
  projects: sqlite 68, yyjson 58, Zephyr 27, fmt and imgui 0 (C++).
- **OC-0075** (C only so far): composite values assigned with `=`, initialised,
  passed to a prototyped parameter or returned, to a wider type or another
  category. Same essential type model as OC-0077. Findings: sqlite 416, yyjson 49, Zephyr 45.
- **OC-0076** (C only so far): a composite operand of a binary arithmetic,
  bitwise or comparison operator, a compound assignment or `?:`, whose partner
  has the same category and a wider type. Integer constant partners are not
  judged. A constant cast to a type counts with that type, and a constant shifted
  by a value (`1UL << n`) with its written type. Findings: sqlite 100, Zephyr 7, yyjson 3.
- **OC-0073** (C only so far): operands of `+ - * / %`, `& | ^`, the comparisons,
  the compound assignments of these and the second and third operands of `?:` with
  different essential type categories (two enums count as different unless they
  are the same enum). Not reported: a non-negative integer constant with an
  unsigned operand, `char + int`, `int + char`, `char - int`, pointer operands and
  composite operands without an essential type. `n * sizeof(T)` with a signed `n`
  is reported. `__builtin_expect` counts with its type `long` here. Findings: sqlite 1347,
  yyjson 361, Zephyr 123, fmt and imgui 0 (C++).
- **OC-0072** (C only so far): values stored with `=`, by initialisation, as an
  argument of a prototyped non-builtin function or by `return` into a narrower
  essential type or another category. Constants: a non-negative one into an
  unsigned type that holds it, and one of the same category that fits, are not
  reported; each branch of a `?:` without composite operands is judged on its own;
  a Boolean spelled by a macro on the receiving object counts as Boolean. Not yet:
  elements of braced initialisers and compound assignments. Findings: sqlite 2126,
  yyjson 366, Zephyr 261.
- **OC-0071** (C and C++): `*`, `/`, `%`, unary `-`/`+` with a plain `char`
  operand, `char + char`, `int - char` and characters mixed with Boolean, enum or
  floating operands. Whether the result of `char + int` is used as a character is
  not checked (never reported). Findings: yyjson 9, sqlite 6, fmt 4.
- **OC-0070** (C and C++): Boolean or named-enum operands of `+ - * / %` (also
  compound), unary minus on unsigned, operands of `& | ^ ~ << >>` that are not
  unsigned (non-negative signed constants allowed for `& | ^` and as the right
  operand of a shift, not as the left one: `1 << n`, `15 << 8` are reported). The
  logical operators and conditions are OC-0103. Findings: imgui 5937 (int flag
  typedefs with enum constants), sqlite 1148, yyjson 549, fmt 200, Zephyr 109.
- **OC-0440**: implicit conversions only (explicit casts count as intentional; the
  option to report them is not there yet). The integer's width is its essential
  type (so `u8 + u8` fits a float), a bit-field's width, or for a constant its
  value. Findings: imgui 227, sqlite 12, Zephyr 2.
- **OC-0232** (C): integer constants of signed or unsigned category are not
  reported; enum constants, character constants, Boolean results and promoted
  composites are. Findings: none in the real projects.
- **OC-0218, OC-0219** (C11 threads): found by the typedef names `thrd_t`,
  `mtx_t`, `cnd_t`, `tss_t`. OC-0219 counts an address as staying in its
  function only when it goes straight to an `mtx_`/`cnd_`/`tss_` function.
  Findings: none in the real projects.
- **OC-0241**: a heuristic on the comment text, not a parse. Every line must end in
  `;`, `{` or `}` (or be an `if`/`for`/`while`/`switch` header or `else`), have no
  three plain words in a row, no sentence full stop, no unclosed quote, and one line
  must be a statement (`;` with an operator or call and a name). Consecutive line
  comments are judged together, so a prose comment with a usage example is not
  reported. Comments with documentation markers (`/**`, `///`, `//!`), `@code`,
  `Example`, `e.g.`, `TODO`, `FIXME`, `NOLINT` or license words are left out.
  Findings: imgui 123, sqlite 41, yyjson 6 (formulas written as code), fmt 2.
- **OC-0299** (C++): only the case of an ordinary function chosen over an
  equally good template (both exact matches) is found, and only for templates
  whose parameters take any argument type as it is. Calls that choose the
  template while an ordinary function needs a conversion are the rule's exception.
  Findings: imgui 517 (`ImMin`/`ImMax` overloads next to their templates).
- **OC-0002**: the constructs listed in doc/ir.md batch 86. Not yet: `__int128`,
  `__extension__`, `asm` (OC-0350), type attributes such as `vector_size`.
  Findings: Zephyr 41, fmt 11, yyjson 9, sqlite 3, imgui 2.
- **OC-0001**: what Clang diagnoses as an extension warning on by default
  (pointer types of other signedness, excess initialisers, discarded qualifiers and the
  like). Errors make the unit fail as a whole (reported as such). Flags of the
  project that turn such warnings off (`-Wno-...`) hide them. Translation limits
  are not checked yet. No finding in the real projects.
- **OC-0326**: intra-procedural only; a callee that reads the object through a
  pointer makes it escaped and silent. Initialisers with a constant (`int x = 0;`)
  are not reported, assignments of constants are (`p = 0;` before the end of
  scope). Findings: yyjson 20 (tests), imgui 8, sqlite 3, Zephyr 1, fmt 0, all
  checked by hand as real dead stores.
- **OC-0447**: intra-procedural must-analysis on local pointers only; aliases
  (`q = p; free(p); *q`), struct members, globals, frees inside callees and
  `realloc` are not followed. No finding in the real projects.
- **OC-0214 / OC-0215 / OC-0216**: one function at a time; errno set or read
  in callees is not followed (the program's own calls are taken as possibly
  setting errno). Exception (OC-0216): an internal function that tests errno
  before any call of its own is judged at its call sites in the unit (AIML's
  `hs_blocked` after `recv`/`send`); a function with external linkage or whose
  address is taken still reports such a test. Math functions are not setters. Standard functions that POSIX
  documents as setting errno (fopen, fflush...) count as not setting it.
  Findings: fmt 4 (OC-0216 after fopen and fflush in EINTR retry loops, errno
  read at function entry in gtest; OC-0214 strtoull in gtest), others 0.
- **OC-0102**: only relational comparisons of one object with a literal are
  combined, and only along enclosing `if` and `&&`; constant conditions of other
  forms (`if (0)`, conditions from earlier assignments, loops) are not found.
  No finding in the real projects.
- **OC-0095**: side effects inside called functions and aliasing through
  different pointers are not followed. No finding in the real projects.
- **OC-0473**: only the two shapes in doc/ir.md batch 92; sprintf, strcat and
  sizes from data flow are not followed. No finding in the real projects.
- **OC-0124**: only arguments of known extent; a pointer parameter passed on
  is the caller's contract. No finding in the real projects.
- **OC-0204**: constant lengths and objects of known size only.
  Findings: none (the four sqlite `memset(&p->member, 0, sizeof(*p) -
  offsetof(...))` clear the rest of the struct and are not reported).
- **OC-0474**: only arrays filled by their initialiser; `strncpy` without a
  terminator and printf `%s` arguments are not followed. No finding in the real
  projects.
- **OC-0401**: only addresses visible in the function; pointers received as
  arguments are taken to point into arrays. No finding in the real projects.
- **OC-0439**: only constant values; range guards on variable values are not
  needed because variables of unknown value are not reported. No finding in the
  real projects.
- **OC-0223**: C11 functions only (no pthread); a function that unlocks a
  mutex its callers lock is reported unless listed in the rule's `names` in
  oculus.json (`{ "rule": 223, "names": ["release"] }`). No finding in the real
  projects (none uses C11 threads).
- **OC-0443**: only values of unchanged locals with a constant initialiser;
  value ranges from conditions and arithmetic are not followed. No finding in
  the real projects.
- **OC-0430**: sources and formats in the same function only; input passed in
  through parameters or globals is not followed. No finding in the real
  projects.
- **OC-0011**: whole statements only; calls of functions without effects are
  known only through pure/const attributes. No finding in the real projects.
- **OC-0426**: only `*(T *)&object` shapes with scalar types; accesses
  through pointer variables are not followed. No finding in the real projects.
- **OC-0403**: only the null-destructor half; `tss_delete` while threads still
  hold values is not checked. No finding in the real projects.
- **OC-0422**: one function only; fields, globals and pointers that escape are
  not followed, and a call of an own function with the pointer counts as a test.
  Findings in the real projects: yyjson 11 (tests using unchecked malloc results),
  sqlite, imgui, fmt and Zephyr 0.
- **OC-0436**: one function only; stat/lstat checks belong to OC-0458, and
  paths built in between (snprintf into a buffer) are not followed.
- **OC-0225**: one unit, static objects named directly only; waits through
  pointers or parameters and across units (phase 2) are not checked.
- **OC-0438**: only sqrt, log, log10, log2, acos and asin; a comparison anywhere
  in the function counts as a check. Findings in the real projects: imgui 3
  (ImLog and ImRsqrt wrappers), the other projects 0.
- **OC-0444**: known values only, no value ranges from data flow yet. No
  finding in the real projects.
- **OC-0172**: must-analysis inside one function; resources held on only some
  paths, resources in struct fields and ownership passed to project functions are
  not followed. No finding in the real projects.
- **OC-0455**: names and PEM headers only, no entropy heuristic; the word lists
  are not configurable yet. Findings in the real projects: imgui 1 (demo
  password), the other projects 0.
- **OC-0220, OC-0226**: missing initialisation in the unit only; the order of
  init and use, the success check and objects of other units (phase 2) are not
  checked. No finding in the real projects.
- **OC-0465**: one function; locks held by callers and blocking project
  functions need phase 2. No finding in the real projects.
- **OC-0461**: one function and the structured `if (pid == 0)` shape only. No
  finding in the real projects.
- **OC-0239**: stored results of a fixed list of library calls; errno-reporting
  functions and project functions marked as returning errors are not covered yet.
  No finding in the real projects.
- **OC-0442**: + and - are not checked until value ranges exist; any comparison
  of an operand counts as a check. No finding in the real projects.
- **OC-0130, OC-0131, OC-0132**: known values and named objects only; value
  ranges and pointers through parameters are not followed. No finding in the real
  projects (Zephyr's linker bounds are excluded).
- **OC-0203, OC-0335, OC-0416**: known shapes only (literal copies and constant
  lengths; plain nested blocks; boundary functions fixed, not configurable). No
  finding in the real projects.
- **OC-0221, OC-0405, OC-0407, OC-0411**: one unit, direct uses only; call graph,
  paths of joins and threads started in other units wait for phase 2. No finding in
  the real projects.
- `src/rules/registry.aiml` is over 1000 lines (compiler warning); split it when
  the next rules are registered.
- **OC-0376**: only algorithms with predicate, comparator or equality
  parameters (not `for_each`, `generate`, `transform`), and only callables
  whose body is visible in the project; containers' comparators and hashes
  (template arguments) are not checked yet. No finding in the real projects.
- **OC-0034**: within one unit. Findings in the real projects: sqlite 9
  (`vfsList`, `mem0`, `isOpen`, the `sqlite3ext.h` API names), Zephyr 4
  (`max`, `irq_lock`), fmt 0, yyjson 1 (`expect`).
- **OC-0101**: writes of the counter count only as direct assignments,
  increments and decrements (not through pointers or calls); iterator
  counters are not judged. Linked-list loops (`p = p->next`) and the loops of
  macros such as Zephyr's `K_SPINLOCK` and `SYS_DLIST_FOR_EACH_NODE` are
  reported. Findings: sqlite 447, imgui 99, Zephyr 43, yyjson 38, fmt 32.
- **OC-0288**: only the body is judged, not the member initializers. A
  reference count raised through a member pointer in a copy constructor is a
  write through the new object's member and not reported. Findings: fmt 0
  after these exceptions (move constructors that empty their source).
- **OC-0293**: names of members of instantiated bases only; type names
  (`value_type x;` finding a global typedef) are not checked yet.
- **OC-0275**: not reported, to avoid false positives: functions that use a
  member pointing to mutable data (writing through it changes what the
  object stands for: imgui's `Ctx`, `TexRef._TexData`), and bodies that do
  not use the object at all (handler interfaces of templates such as fmt's
  `on_*` and `parse`; they could be static). Remaining findings: 9 (fmt,
  gtest, imgui).
- **Phase 2 (OC-0050, OC-0051, OC-0052, OC-0237, OC-0367)**: project rules run only
  on a compilation database whose units all compiled (or `-k`). A database is one
  program; a second `main` is reported by OC-0051 (split with
  `oculus split-db`).
  Header declarations count as interface only with `library: true` or without
  `main`. Callers in assembly (Zephyr's start code) are not seen yet.
- **Phase 2 (OC-0425, OC-0245, OC-0295, OC-0278)**: real projects: OC-0425 0
  (sqlite), OC-0245 0, OC-0278 0. OC-0295 reports about 1000 header templates of
  fmt unless `library: true` (then 2 true findings in the tests). Programs with
  one `main` and no `library` count project headers as non-interface, so sqlite
  gives 158 OC-0052 findings for API declared in `sqlite3.h`.
- **Phase 2 call graph (OC-0313, OC-0385, OC-0408, OC-0413) and OC-0418**: flow
  facts per function (doc/ir.md 8.3a). Calls through pointers, virtual dispatch to
  overriders, arrays, objects behind pointers and atomic flags are not followed, so
  races and throws reached only that way are not found. Real projects: no findings
  in sqlite (mutexes reached through pointers), imgui (no threads); fmt and yyjson
  are now split per program (`oculus split-db`) by `tools/run_real_projects.sh`; Zephyr not rerun. The flow facts add about 1 MB of text per fmt test unit.
- **OC-0300** (info): only a throw caught in the same function. fmt: 1 finding,
  a test that throws to get an exception object to format (`std-test.cc`).
- **OC-0003**: only certain undefined behaviour without a rule of its own (const
  object written through a cast, call through a cast function type, delete form
  mismatch, null reference). No finding in sqlite, imgui, yyjson, fmt. The manual
  rules OC-0238, OC-0240 and OC-0321 stay process requirements.
