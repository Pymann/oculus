# Test generation (`oculus testgen`), prototype

Status: prototype on a feature branch. C only. Not part of the analyzer's rule
pipeline and not yet a product commitment.

## 1. Purpose

`oculus testgen` derives unit tests for the functions of a C translation unit
from the same IR the rules use (`doc/ir.md`). It is a second backend on that IR:
the frontend (in-process shim or `--frontend json`) fills `RuleInformation`, and
instead of rules a test model builder reads it.

The tests are data, not code: one YAML suite per unit describes a **parameter
matrix** per function (axes of values, never single cases) and the expected
results as **tensors** over that matrix. A small generated C harness and a fixed
runtime turn suite plus unit into one test binary. No test framework
(GoogleTest, doctest, Unity, ...) is used.

## 2. Command line

```
oculus testgen -p BUILD_DIR [-o OUT_DIR] [PATHS ...]
oculus testgen [-I DIR] [-D NAME[=VALUE]] [--std STD] [-o OUT_DIR] FILES ...
```

- `-p BUILD_DIR`: directory with `compile_commands.json`.
- `-o OUT_DIR`: output directory, default `testgen` (config `testgen.output`).
- `PATHS`: restrict to these sources (default: every unit of the database).
- Without `-p`, the arguments are a file list as for the analysis: each file is
  a unit, compiled with the `fallback` flags of `oculus.json` plus `-I`, `-D`
  and `--std` of the command line (`oculus testgen --std c99 -I include src/a.c`).
- `--frontend json` is honoured like for a scan.

Per unit `<stem>.c` it writes:

| File | Content |
|---|---|
| `<stem>.yaml` | the suite: parameter matrices, later the expectation tensors |
| `<stem>_harness.c` | adapters per function, stubs, enum tables; includes the unit (`<stem>_harness.cpp` for a C++ unit); `-DOC_SKIP_<function>` leaves the adapter of one function out of the build (the test binary then says so and keeps its suite entry as it is) |
| `oc_testrt.c`, `oc_testrt.h` | fixed runtime (copied from `out/lib/testgen/`) |
| `oc_memrt.c` | the memory mode (section 5.2), linked only when wanted |

When `<stem>.yaml` exists already, the `expect:` block of every function whose
axes are unchanged is kept; functions whose axes changed lose it and are named
on stderr.

Build and run (any C99 compiler on a POSIX host; coverage with clang):

```
clang -std=c99 -fprofile-instr-generate -fcoverage-mapping \
      -I<include dirs of the unit> -o sensor_test sensor_harness.c oc_testrt.c
export LLVM_PROFILE_FILE=sensor-%m.profraw         # %m: every cell merges into one file
./sensor_test --suite sensor.yaml --record          # fill the tensors (recorded oracle)
./sensor_test --suite sensor.yaml --result res.json # check: exit 0 pass, 1 failures, 2 error
llvm-profdata merge -o sensor.profdata *.profraw
llvm-cov report ./sensor_test -instr-profile=sensor.profdata sensor.c
```

Each cell runs in a forked process that writes its coverage when it ends.
Give `LLVM_PROFILE_FILE` a `%m`: the cells then merge their counters into one
file under a lock. With `%p` alone a forked process keeps its parent's file
name, so the cells append to one file; it grows by the whole profile per cell
(gigabytes for a large unit), and cells that end at the same time (a function
that starts worker threads or processes) leave it unreadable.

A C++ unit: the runtime stays C, the harness is C++:

```
cc -std=c99 -c oc_testrt.c
c++ -std=c++17 -I. -I<source dir> meter_harness.cpp oc_testrt.o -o meter_test
```

Runtime options: `--suite FILE` (required), `--record`, `--result FILE`
(JSON: per function its axes with their values, the totals, and per cell its
index, state, returned and expected value, stub call counts and problem),
`--no-fork` (run cells in-process, for debuggers), `--quiet`, `--memory`,
`--fail-alloc N` (section 5.2) and `--hang-limit N` (timeouts of a function
after which its other cells are not run, default 8, section 5.1).

### 2.1 Report

```
llvm-cov export -format=lcov ./sensor_test -instr-profile=sensor.profdata sensor.c > sensor.info
oculus testgen report [--coverage sensor.info] [-o report.html] res.json [more results ...]
```

One self-contained HTML page in the style of the analysis report
(`src/testgen/test_report.aiml`, reusing the style, script and table helpers of
`src/report/html_report.aiml`):

- totals (functions, cells, passed, failed, crashed, timed out, exited,
  unchecked, line and branch coverage);
- a sortable table of the functions: matrix shape, combine, oracle, cell counts,
  line and branch coverage of the function;
- every failed or crashed cell with its argument and stub values;
- per function its axes with all values, for two axes the result tensor as a
  grid (rows the first axis, columns the second, each run cell with its return
  value, coloured by state), and every cell;
- the coverage per file and the source with hits and branches per line.

The coverage is an LCOV trace file, so gcov based tools work as well. Per
function coverage counts the lines from the function's first line to the line
before the next function of the file. Exit code: 0 all cells passed or were
recorded, 1 failed, crashed or timed-out cells, 2 error.

## 3. Pipeline

```
compile_commands.json -> Frontend -> RuleInformation (IR)
    -> TestgenBuild      (src/testgen/build_group.aiml)     TestUnit / TestFunction / TestAxis / TestStub
    -> suite_writer + suite_merge                           <stem>.yaml
    -> harness_writer                                       <stem>_harness.c
test binary = unit + harness + oc_testrt.c
    -> expands each matrix, runs each cell in a forked child, compares with the tensors
```

Code layout: `src/testgen/` (settings, model, builder, writers, command),
`src/testgen/runtime/` (the C runtime, shipped to `out/lib/testgen/` by
the build hook `worker/llvm_hook.aiml`), tests in `tests/testgen/`.

## 4. What the generator derives

Only functions **defined in the main file** of the unit are considered. A
function is skipped (with a reason on stderr) if a parameter is not supported
(section 9). A lambda's call operator is tested on a kept copy of a closure
the unit made (section 4.3, **Lambdas**). A
return type testgen cannot read does not skip the function: it is still called
(coverage, crashes, exits) and the value dropped; the suite says so in a comment
(`# the returned value is not read: ...`). A type of an unnamed namespace,
spelled `(anonymous namespace)::T` by Clang, is written `T`: the harness
includes the source.

### 4.1 Axes per parameter

| Parameter type | Axis |
|---|---|
| signed / unsigned integer of width w | `bounds: [min, 0, max]` (unsigned: `[0, max]`), `branches`, `random` |
| `_Bool` | `bounds: [0, 1]` |
| enum | `enum: [all enumerators, max + 1]` (one invalid value) |
| pointer to (const) integer | `buffers: [null, [], [0], [1, 2, 3], [max, max, max]]` |
| pointer to (const) float or double | `buffers: [null, [], [0], [1, 2, 3], [1000000, 1000000, 1000000]]`, the items converted |
| integer named `len`, `length`, `size`, `count`, `num`, `n` or `*_len`, `*_size`, `*_count`, next to a buffer or a text | `length_of: <buffer>`, no own axis (a text's length is its `strlen`, 0 for null) |
| `float`, `double` | `bounds: [-max, -1.0, -0.0, 0.0, tiny, 1.0, max, nan, inf, -inf]`, `branches`, `random` |
| `const char *` | `strings: [null, "", "a", "hello", <72 characters>, "\u00e4\u00f6\u00fc", literals]` |
| struct by value | one leaf per field, named `param.field` (nested `param.inner.field`, up to 3 levels) |
| pointer to struct | `pointer: [object, null]` plus one leaf per field; not const: the fields are outputs too |
| pointer to scalar, not const | `pointer: [object, null]`; the pointee is an output (`out`) |
| fixed array field of up to 8 scalars | one leaf per element (`window.samples[0]`) |
| function pointer | `pointer: [object]`; a stub `function.param` whose return value is an axis |
| union (by value or pointer) | the leaves of its first named member (the one C initialises) |
| `T **` | `pointer: [object, null]`; the harness passes `{object, NULL, NULL, NULL}` (an out parameter or an argv-like list); the first pointer is an output |
| `void *` | `pointer: [object, null]`; zeroed memory of the harness (`oc_blob`, 1 KiB) |
| `void *` followed by a length (`len`, `size`, `n`, `*_len` ...) | a buffer of bytes, like `unsigned char *` |

Every parameter is a group of scalar **leaves**; each leaf is one axis of the
matrix. A pointer leaf gets `null` only when the function tests the pointer
against null; otherwise a valid pointer is taken as a precondition and only
`object` is tried. Pointer fields inside structs and arrays longer than 8 are
not split into leaves (the field stays zero).

- Floating `branches` are written `c-`, `c`, `c+`: the next representable value
  below c, c, and the next above, for every constant c the parameter is
  compared with.
- String `literals`: the string literals the parameter is compared with through
  `strcmp`, `strncmp`, `strcasecmp`, `strncasecmp`.
- **Globals**: every global variable of scalar type the function uses (outside
  system headers) is a leaf under `globals:`, set before the call and read
  back after it as an output. A global the unit only declares (`extern`) is
  defined by the harness.

- `branches`: for every comparison or `switch` case of the parameter against a
  constant c in the function body, the values c-1, c, c+1 (inside the type's
  range). This hits every edge of a simple decision.
- `random: { count, seed }`: `count` values (config `testgen.random_values`,
  default 20) drawn by the runtime with splitmix64. The seed is the CRC-32 of
  `function.param`, so the values never change between runs and do not shift
  when other functions change.
- The axis is ordered bounds, then branches, then random; duplicates are removed.

So an `int32` parameter gets about 3 + branches + 20 values, never its 2^32 values.

**Outputs** are read after each call: `returns` (a struct return gives
`returns.<field>`, a pointer return `object` or `NULL`), the fields behind a
writable struct pointer, the pointee of a writable scalar pointer, and the
globals. Each output is one tensor in `expect`.

### 4.2 Stubs

Callees that are declared but not defined in the unit and not in a system
header (here `hal_read`, `hal_led`) get a stub in the harness. A stub with a
return value is an **axis** of the matrix (`stubs:`), its values derived like a
parameter's (bounds, plus branches from constants its result is compared with).
Every stub counts its calls; the `calls:` list names the stubs whose call
counts are checked. The branch values of a stub's axis come from the constants
the function compares the local holding the stub result with. A function
pointer parameter gets a static stub in the harness (`oc_fp_<function>_<param>`)
that is passed as the argument.

So that the harness links, every other function the unit declares in the
project (the main file, or a header below the compile command's directory or
the unit's own) and nobody defines gets a plain stub too, without record or
axis: a base class constructor, the methods behind a vtable, a function only an
untested function calls. A zero object is returned (C++: an object in zeroed
static memory, so no constructor is needed). Not stubbed: templates, deleted,
defaulted and pure functions, friends, conversion operators, functions in an
anonymous namespace, constructors of classes with const or reference members,
and functions of libraries outside the project (they come from the library).
A call into such a library is not stubbed either: the test runs the library's
code (the harness links the library), so a function that builds LLVM IR gets
real types and values instead of zeroed ones.
A stub constructor gives a base without a constructor without arguments its
arguments (`Engine::Engine() : Part(nullptr)`, pointers null, scalars `{}`). A
class that holds a `std::unique_ptr` to a record the unit only declares (the
pimpl `struct Impl;`) gets that record completed empty in the harness
(`struct Engine::Impl {};`), so its constructor and destructor can be stubbed.
Template instantiations are tested only from headers of the project, not from
those of libraries.

Every stub also **records its arguments** per call, for the first 8 calls of a
cell and up to 6 arguments: integers, `bool`, enums and floating point by value
(a reference to one too), pointers as `object` or `NULL`; structs and other
types are not recorded. The arguments of a stub `X` are checked with
`expect.args."X.<argument>"` (section 5.1). An unnamed argument is called
`oc_arg<n>`, an argument of a function pointer stub `oc_a<n>`.

A stub axis may give a **sequence** of return values instead of one value per
cell: `pump_read: { sequence: [[-1, -1, 7], [5]] }` has two values; in the
first cell the stub returns -1, -1 and then 7 for every later call, in the
second 5 for every call. The generator writes plain values; sequences are
written by hand (`tests/testgen/sample_stub/prime_sequence.yaml`).

**Factories.** A pointer parameter to a struct that has a factory defined in the
unit (`T *t_new(...)`, also `_create`, `_make`, `_alloc`, `_open`, `new_`,
`create_`, `make_`, `alloc_`, matched by the returned type) is not a zeroed
struct with field leaves: the null leaf stays, otherwise the harness calls the
factory and, after the function and its outputs, the paired release function
(`void t_free(T *)`, also `_drop`, `_destroy`, `_release`, `_delete`, `_close`),
unless the function under test is that release function. A `void *` handle
taken first gets the object of the factory of the function's name stem
(`aiml_hashmap_put(void *h, ...)`: `aiml_hashmap_new`, released by
`aiml_hashmap_free`; the longest stem wins). Factory arguments are fixed: 8 for
an integer (a small capacity, not 0), 1.0, for a text the first of
`testgen.texts` (`"oc"` without, and for a name, path or key, since a file of
that name may be made), and for a length right after it (`n`, `size`, a name
ending in `len` or `length`, `buf_size`; not `val_size`) that text's length
(`reader_new(text, len)`), a null pointer, the enum value 0. A factory with a struct passed by value is not
used.

A getter on such a handle (`_get`, `_has`, `_contains`, `_lookup`, `_find`,
`_remove`, `_delete`, `_del`, with any suffix) whose text key comes second
would only look into an empty object. When a setter of the same stem
(`_set`, `_put`, `_add`, `_insert`; the one with the getter's suffix first,
`get_str` to `put_str`) takes the same key type second, the handle gets the
leaf `<handle>.seed: { enum: [none, key] }`: with `key` the harness calls the
setter on the new handle with the cell's key first
(`dict_put(oc_p0, key, oc_seed_bytes(), 8)`; its other arguments are factory
arguments, a void pointer the 256 zeroed bytes of the runtime), so the getter
finds it (`src/testgen/seed_calls.aiml`).

### 4.3 C++

A C++ unit (from the frontend's language) gets a C++ harness. What changes:

- **Names**: the suite key is the qualified name (`meter::Gauge::read`); an
  overloaded function adds its signature (`meter::clamp(int, int, int)`).
  Stubs are named the same way (`meter::hal::read_adc`).
- **Which functions**: free functions and methods (public, protected and
  private) defined in the main file. Constructors and destructors are tested
  through the methods.
- **Templates**: a template itself is not called; every instantiation the
  unit makes is a function of its own (`stats::bound<int>`,
  `stats::Accumulator<double>::add`), also when the template is defined in a
  project header. More instantiations are listed in `testgen.instantiate`
  (section 7): the generator then parses `OUT_DIR/<stem>_instances.cpp`, which
  includes the unit and adds them.
- **Standard library types**: `std::string`, `std::string_view` and
  `std::filesystem::path` (by value or reference) get a `strings` axis without
  null, plus the literals the parameter is compared with by `==` or `!=`, also
  through a method's result (`file.string() == "README.md"`); through a reference to non-const
  the text is an output. A `std::vector` of integers gets a `buffers` axis
  without null; through a reference to non-const its `size()` is an output.
  A vector of strings gets a `strings` axis without null whose texts are split
  at spaces (`"a b"` is `{"a", "b"}`, `""` the empty vector), plus `a b` and
  `x y z`.
  A `std::string` member of a struct or class leaf (public, C++) is a text
  leaf without null (`sym.type_name`), with the literals the function compares
  that member with (`sym->type_name == "map"`, the prefix of
  `type_name.rfind("dyn_array<", 0)`); after the call, or in a returned
  record, it is a text output.
  Two additions apply to every text axis. A local copy of a parameter or member
  (`std::string base = sym->type_name;`) passes on what it is compared with:
  `base == "list"` adds `"list"` to `sym.type_name`. The two parts of a
  text split at the character a `find` or `rfind` looks for
  (`base = name.substr(0, dot)`, `method = name.substr(dot + 1)`) are joined
  again where one condition compares both (`base == "sys" && method == "exe"`
  adds `"sys.exe"` to `name`; at most 32 per function). A literal that ends in
  `<` or `:` is a template prefix and comes a second time as a whole type,
  completed with the word literal that the function compares with the most
  variables (`"dyn_array<string>"`; `int` when there is no such word), so a
  test such as `rfind("dyn_array<", 0) == 0 && back() == '>'` holds as well.
  A returned `std::string` is the text output `returns`, a returned vector
  `returns.size()`.
- **Holders**: `std::unique_ptr<T>` and `std::shared_ptr<T>` get a pointer leaf
  (`null` when the function tests it: `!p`, `p == nullptr`) and the leaves of
  `T` (its fields, or `p.value` for a scalar); a `unique_ptr` by value is moved
  in; a smart pointer to an abstract class holds a new object of its fake
  subclass (no leaves besides the pointer). `std::optional<T>` of a scalar gets `x.has_value()` and `x.value()`.
  `std::map` from integers gets `m.keys` (buffers) and from strings `m.key`
  (strings, null: an empty map, plus the literals used with `find`, `at`,
  `count` or `[]`); every key maps to the one value `m.value` (a scalar, or
  a string as strings without null). As outputs: a
  returned smart pointer is `returns` (object or NULL), an optional
  `returns.has_value()` and `returns.value()`, a map `returns.size()`. Text outputs are written quoted and compared exactly (at
  most 127 bytes).
- **References**: no null value; `const T &` is passed like `T`; `T &` to a
  scalar or struct is also an output after the call.
  `const char (&)[N]` gets a `strings` axis without null, copied into a local
  `char[N]` (cut to N-1 characters); `const char *&` a `strings` axis with
  null. A function template whose parameters depend on non-type parameters
  only (`template <unsigned N> f(const char (&)[N])`) is left out like any
  template; its instantiations are tested.
- **Lambdas**: the call operator of a lambda gets a matrix of its own, keyed
  `<enclosing function>::lambda_<line>_<column>` (`lambda_<line>_<column>` at
  namespace scope; in a macro the place of the use, then the place in the
  macro body). The harness includes a copy of the unit,
  `OUT_DIR/oc_unit/<file>`, in which `(oc_lambda_keep<__LINE__ * 2^20 + S>() * `
  is written where each such lambda is spelled and `)` after its closing brace,
  on the same lines (so `[] { ... }()` stays a call of it; `#line` keeps
  the source's name and lines; in a macro body `__LINE__` tells the uses
  apart). A cell first calls the enclosing function with the cell's values for
  its parameters (leaves `<enclosing>.<leaf>`, the object of a method too; its
  result and exceptions ignored). A lambda that captures only by copy is then
  called on a kept copy of the first closure made there; a lambda that captures
  by reference or `this` is called where it is made, while what it captures is
  alive, and the enclosing function is left by an exception. A lambda inside
  another lambda is reached by calling that one with its leaves
  (`<outer lambda>.<leaf>`; one level). A lambda at namespace scope is made
  before main. When the values do not reach the
  lambda, the cell exits with code 125 (`OC_LAMBDA_NOT_MADE`). Left out:
  generic lambdas, lambdas in templates, three lambdas deep, in class or
  variable initializers, called or used by an operator where they are written
  when the end of the lambda is not known, and lambdas of a macro used twice on one line or in a template. The build still
  adds `-I <directory of the source>` for the unit's own includes; an LCOV
  trace of the copy is read as the source (`testgen report` follows its
  `#line`; `llvm-cov` names the copy).
- **Parameters without a name** get the leaf name `unnamed<position>` and any
  value of their type.
- **Vectors of pointers**: `std::vector<T *>` gets the leaf `<name>.size()`
  (0 to 3); the items point to value-initialised objects of `T`, or of the
  fake subclass when `T` is abstract, null when neither can be made. Other
  vectors get the same size leaf: a vector of `std::unique_ptr<T>` or
  `std::shared_ptr<T>` holds new objects of `T` (or of its fake subclass, else
  null pointers), a vector of structs, floats, enums or standard containers
  holds value-initialised items (a struct that cannot be value-initialised is
  not supported).
- **Methods**: the harness builds the object with the first public constructor
  that is not a copy or move constructor; its parameters are leaves
  `object.<param>` before the method's own. A class without a declared
  constructor is value-initialised. After a method that is not `const`, every
  public `const` getter without parameters is an output (`object.count()`).
  A static method is called without an object.
  A field of the class that the method reads (`if (kind_ == "let")`) is a
  leaf `this-><field>` under `globals:`, set on the object once it is built:
  a `std::string` the method compares with a text literal (the empty text,
  `"a"` and those texts), a `bool`, an enum, an integer it compares with a
  constant (its limits and those values). A private or protected field is
  reached through a member pointer from an explicit instantiation of
  `oc_opener`, as a private method is (`src/testgen/object_state.aiml`, at
  most 8 per method; the leaves do not change the combination). A field whose
  type is declared inside the class (a private nested enum) uses
  `oc_opener_auto`, whose `oc_open` has a deduced return type, and the value
  is cast to `std::remove_reference_t<decltype(..)>` of the field.
- **Exceptions**: a function with `throw T(..)` in its body has the output
  `throws`, an enum of `none`, the thrown types and `other`; the harness calls
  it in `try` and catches each type. An exception from a function that does
  not throw itself ends the cell as crashed.
- **Stubs**: a function or method declared but not defined in the unit is
  defined by the harness under its qualified name (the link seam), a `const`
  method with its `const`.
- **Fakes**: a reference or pointer parameter to an abstract class (one with
  pure virtual methods) gets an object of a fake subclass `oc_fake_<class>`.
  Each pure virtual method is overridden and forwards to the stub of the
  method (`meter::Sensor::read`), so its return value is an axis like any
  stub's. Pure methods inherited from a base class are not overridden yet.
  When the function `dynamic_cast`s to a subclass of the abstract class, the
  parameter gets the objects of its concrete subclasses instead (the enum leaf
  `p.kind`, the cast targets first, see section 4.3), so that each branch of
  the casts is reached; the fake is the fallback when no subclass object can
  be made (`src/testgen/subclass_builder.aiml`, `add_abstract`).
- **Fixtures**: a class without a public constructor without arguments, passed
  by reference or pointer or as the object of a method, comes from a fixture
  function `oc_fix_<class>()` of the harness (`src/testgen/fixture_builder.aiml`):
  a public static method without parameters that returns the class by reference
  or pointer (`Logger::instance()`), else the first public constructor whose
  arguments can be given: a fixture for a reference to a class (recursively,
  depth 4, `CompilerContext(LLVMContext &, Module &, IRBuilder<> &)`), its
  address or a null pointer for a pointer, `{}` for a scalar or a class with a
  constructor without arguments. Without either, a public static factory of
  the class or of a class derived from it (6 levels) that returns a non-const
  pointer and takes at most 4 parameters that fixtures or `{}` can give
  (`Box::make(Context &)` for `Shape`, `Type::getVoidTy(LLVMContext &)`); the
  one with the fewest parameters is taken, a value-initialised argument (`{}`,
  such as an empty `ArrayRef`) counting as three more, the class itself before
  a derived one; members of template instances are not used. The object is made once per
  cell (the cell's forked process) and never destroyed. A fixture that fails
  near the depth limit is tried again when it is needed nearer the top.
  Passed through a pointer, the fixture's object gets the leaves of its public
  fields like a struct (`cmd.verb`, `cmd.code` for `const Command *cmd`), set
  on the object before the call when the pointer leaf is `object`.
- **Fixture members** (`src/testgen/member_fill.aiml`): after a fixture's
  object is made, each public data member that is a null `std::unique_ptr` or
  a null pointer to another class of the project gets that class's fixture
  object; else the object of its first concrete subclass (`oc_fixsub_<class>()`,
  so an `IfStmt`'s `cond` holds a real expression node); else, for an abstract
  class with a constructor without arguments, a
  fixture `oc_fixfake_<class>()` holding a new object of its fake subclass
  (`ctx.gen` set up after construction, `Station::source` in the sample).
  An empty `std::vector` of `std::unique_ptr` or of pointers to such a class
  gets one element the same way (`CallExpr::args` holds one expression, so a
  builtin that wants one argument gets past its check); here a related class
  is allowed (the children of a tree node), only never the object itself.
- **Objects made from a text** (`src/testgen/text_factory.aiml`): a class
  passed by value or by const reference that gives no field leaves (a handle
  such as `YAML::Node`, or only private fields) but has a free function or
  static method returning it by value from one text (`const std::string &` or
  `const char *`; names with load, parse, from or read first, such as
  `YAML::Load` or `Document::parse`) gets a text leaf; the harness makes the
  object from that text (`oc_from_text`), the value-initialised object for
  null or when the function throws.
- **Cast members** (`src/testgen/cast_members.aiml`): when a fixture's object
  passed through a pointer has a public `std::unique_ptr` or pointer member to
  a class of the project, and the function `dynamic_cast`s to subclasses of
  that class, the member gets an enum leaf `<param>.<member>.kind`: `given`
  keeps the member's object, every other value puts the fixture object of one
  of those subclasses there (`stmt.head.kind: { enum: [given, Word, Number] }`),
  so the branch behind each cast is reached.
- **List members** (`src/testgen/list_members.aiml`): a public
  `std::vector<std::unique_ptr<T>>` member of such an object (the children of
  a syntax tree node) gets two enum leaves `<param>.<member>[0].kind` and
  `[1].kind`: `none` leaves the slot out, every other value puts the fixture
  object of `T` or of one of its concrete subclasses there (those the function
  casts to first; at most 8; never the object's own class), so the list holds
  0, 1 or 2 objects (`call.args[1].kind: { enum: [none, Token, Number, Word]
  }`). The same holds for a struct the harness makes itself (a pointer or
  reference whose fields are set per case, `block.items[0].kind`). The objects
  in the list stay owned by their fixtures (released before the list is
  emptied, and after the call for a struct of the harness).
  Other members of the class's own type or of a related class stay null, and an
  object already given to one `unique_ptr` member is not given to a second one
  (it would be deleted twice). The same
  fake fixtures are what a stub returning a pointer to an abstract class of the
  project returns. A fake of a class in a namespace is declared in that
  namespace, where the types its methods name without qualification are found.
- **main** (`src/testgen/main_builder.aiml`): the harness compiles the unit
  with `main` renamed to `oc_unit_main`, and `main(int argc, char **argv)` is
  tested like a function. `argv` holds the program name `oc_prog` and up to
  two arguments, one text axis each (`argv1`, `argv2`: null leaves the
  argument out, and the second with it); `argc` counts them and has no axis.
  The texts are the usual ones plus every string literal the function compares
  with anything, at most 40 (its subcommands and options: `"build"`,
  `"--fast"`). A `main` without parameters is not tested.
- **Private and protected methods** (and static ones) are tested like public
  ones, called through a pointer to the method: the harness declares a tag
  struct `oc_acc_<function>` with the pointer type and a friend `oc_open`, and
  explicitly instantiates the runtime's `oc_opener<tag, &Class::method>` (the
  access of names in an explicit instantiation is not checked), all inside the
  adapter's `OC_SKIP_` guard. A method whose signature names a private or
  protected type of its own class is skipped. A lambda in such a method is
  reached the same way.
- **References to pointers** (`T *&`, T a class): a pointer leaf; the
  pointer points to the object of T's fixture (null only when T has none) and
  is an output after the call (`shape: [NULL, ...]`).
- **Stubs returning a pointer to a class** of the project (C++, below the
  project's directories) return the object of the class's fixture when it has one (a value-initialised object, or one built as
  above; for an abstract class the fake fixture), else a pointer to zeroed static memory.
  A public `std::string` field of such a class that the function compares
  with a text literal (`found->type_name == "process"`) is a text leaf under
  `globals:` with the empty text, `"a"` and the compared texts only
  (`oc_fix_Binding().type_name: { strings: ["", "a", "process", "list<"]
  }`); a public `bool` or enum field it reads is a leaf of its values
  (`oc_fix_Binding().owned: { bounds: [0, 1] }`). The leaves are set on the
  fixture's object before the call, so the branches
  behind the comparison are reached (`src/testgen/fixture_state.aiml`, at
  most 8 per function). The same holds for the class of a non-const
  reference member the function reads (`ctx` of `Compiler(CompilerContext&
  ctx)`, whose object is built from `oc_fix_CompilerContext()`):
  `oc_fix_CompilerContext().memV3: { bounds: [0, 1] }`. The leaves do not
  count when the combination is chosen, but a function (not a lambda) with
  `each` and two or more state leaves is combined `pairwise`, since two of
  them often guard one branch together (`ctx.memV3 &&
  ctx.lifetimeDropsEnabled`).
- **Subclasses**: a reference or pointer to a class that has no fixture (it
  is abstract through a pure method it inherits, `Expr` under `Node`, or has no
  usable constructor) gets the object of one of its concrete subclasses
  (`src/testgen/subclass_builder.aiml`): the enum leaf `<param>.kind` names the
  subclass (`node.kind: { enum: [Literal, Variable] }`), each object comes from
  the subclass's fixture. At most 8 subclasses (24 tried), in declaration
  order; the subclasses the function `dynamic_cast`s to come first, even when
  declared later, up to 16 of them (`op.kind: { enum: [StepLast, StepOne, ...] }`). The generator does not see the access of a base: a subclass that does
  not derive publicly gives a null pointer (`oc_upcast` of the runtime).
  A pointer to a class for which no fixture can be made is passed as null
  only (`pointer: [null]`) when the function tests it for null; otherwise the
  function is skipped.

### 4.4 Combination

The matrix is the product of its axes; `combine` says which cells run:

- `each`: one axis varies at a time, the others take rotating values (always
  for one axis).
- `full`: the whole product, chosen when there is no random axis and the
  product is at most `max_cases`.
- `pairwise`: every pair of values of two axes at least once (greedy), the
  default for several axes.

`max_cases` (default 64, config `testgen.max_cases`) caps a function; random
cells are dropped first. The expansion is deterministic, so a cell index
always means the same values.

## 5. Suite format

The suite is plain YAML, written by the generator and editable by hand
(the runtime reads a subset: block mappings, inline lists and inline maps).

```yaml
suite: sensor.c
generated_by: oculus testgen
max_cases: 64
functions:
  clamp_temp:
    line: 9
    params:
      raw: { bounds: [-2147483648, 0, 2147483647], branches: [-41, -40, -39, 124, 125, 126], random: { count: 20, seed: 3748174558 } }
    combine: each
    expect:
      oracle: recorded
      returns: [-40, 0, 125, -40, -40, -39, 124, 125, 125, 125, ...]
  read_sensor:
    line: 45
    params:
      channel: { bounds: [-2147483648, 0, 2147483647], branches: [-1, 1, 2, 3, 4], random: { count: 20, seed: 415259705 } }
    stubs:
      hal_read: { bounds: [-2147483648, 0, 2147483647], branches: [-1, 1] }
    calls: [hal_read, hal_led]
    combine: pairwise
    expect:
      oracle: recorded
      returns:
        - { at: [0, 0], value: -1000 }
        - { at: [0, 1], value: -1000 }
      calls:
        hal_read:
          - { at: [0, 0], value: 0 }
  checksum:
    line: 59
    params:
      buf: { buffers: [null, [], [0], [1, 2, 3], [255, 255, 255]] }
      len: { length_of: buf }
    combine: each
    expect:
      oracle: recorded
      returns: [0, 0, 0, 6, 253]
```

The same format for the shapes of section 4.1 (from
`tests/testgen/expected_controller.yaml`, shortened):

```yaml
  ctl_update:
    params:
      config: { pointer: [object, null] }
      config.kp: { bounds: [-max, -1.0, -0.0, 0.0, tiny, 1.0, max, nan, inf, -inf], random: { count: 20, seed: 1683511013 } }
      config.mode: { enum: [MODE_OFF, MODE_HEAT, MODE_COOL, 3] }
      error: { bounds: [-max, ...], random: { count: 20, seed: 2127722327 } }
      out: { pointer: [object, null] }
    globals:
      ctl_error_count: { bounds: [-2147483648, 0, 2147483647], random: { count: 20, seed: 858036112 } }
  ctl_parse_mode:
    params:
      name: { strings: [null, "", "a", "hello", "...", "\u00e4\u00f6\u00fc", "heat", "cool", "off"] }
      mode: { pointer: [object] }
  ctl_sample:
    params:
      filter: { pointer: [object] }
      raw: { bounds: [-2147483648, 0, 2147483647], random: { count: 20, seed: 3880775207 } }
    stubs:
      filter: { bounds: [-2147483648, 0, 2147483647], branches: [-1, 1, 999, 1000, 1001] }
    calls: [filter]
```

The harness includes the unit by its base name; build the test binary with
`-I <directory of the source>`.

### 5.1 Expectation tensors

An expectation is a tensor with one dimension per axis (params, then stubs);
index i of a dimension is the i-th value of that axis.

- **Dense** form when the cells form a full grid and the rank is at most 2:
  rank 1 an inline list, rank 2 one row `- [..]` per value of the first axis.
- **Sparse** form otherwise (pairwise, each with several axes, rank > 2):
  a list of `{ at: [i, j, ...], value: v }`.

This choice is fixed (dense for a full grid with at most 2 axes, sparse
otherwise) and not configurable.

Tensors in `expect`:

- `returns`: the return value per cell (enums as enumerator names).
- `outputs.<name>`: every other output (section 4.1) per cell.
- `tolerance: t`: floating outputs match when they differ by at most t.
  Without it the comparison is exact (bit for bit, NaN equals NaN, -0.0 is not
  0.0).
- `calls.<stub>`: the call count of the stub per cell.
- `args.<stub>.<argument>`: the values of one stub argument per cell, each a
  list with one item per call (`[3, 3, 3]` for three calls with 3); the list is
  as long as the call count, at most 8. `--record` writes it for every stub of
  `calls` with recorded arguments, and in the sparse form leaves out the cells
  without a call:

  ```yaml
  expect:
    calls:
      pump_read: [[3, 1, 3]]
    args:
      pump_read.channel: [[[3, 3, 3], [3], [3, 3, 3]]]
      pump_log.text: [[[object], [object], [NULL]]]
  ```
- `returns_in: [lo, hi]`: a property for every cell, independent of the oracle.
- `oracle: recorded | specified`: `--record` rewrites `recorded` blocks only; a
  function marked `specified` is never overwritten, its tensors are the
  specification written by a person.

A cell is passed, failed (any tensor or property differs), crashed (a signal
in the forked child), timeout (the 5 s alarm), exited or unchecked (no tensor
entry). After 8 of the last 16 cells of one function timed out, its other
cells are not run and count as timed out, so a function that hangs for many inputs does not cost 5 s per cell,
while a slow one that times out now and then on a busy machine keeps running
(`--hang-limit N` sets the number, 0 runs every cell). A cell whose function calls `exit()` is no crash: `--record` writes its
exit code into the sparse tensor `exits` (`- { at: [3], value: 1 }`) and the
check passes the cell when the code is the same, fails it for another code
(`exit(4), expected exit(3)`), for an exit where a return was recorded and for
a return where an exit was. The result counts `exited` and `timed_out` per
function. A crashing cell writes its coverage counters from the signal handler
(`__llvm_profile_write_file` or `__gcov_dump`), so the lines it ran before the
crash count.

### 5.2 Memory mode

`oc_memrt.c` is a fixed part of the runtime like `oc_testrt.c`: written once,
copied next to every harness, the same for every unit. A test binary linked
with it has a memory mode that `--memory` switches on (without the switch every
call goes straight to the C library; without the file `--memory` is refused):

```
cc -std=c99 -I. -I<source dir> -o heap_test heap_harness.c oc_testrt.c oc_memrt.c -ldl -rdynamic
./heap_test --suite heap.yaml --memory --result res.json
./heap_test --suite heap.yaml --fail-alloc 1 --result oom.json
```

It replaces `malloc`, `calloc`, `realloc` and `free` (operator new and delete
use them) for the code under test. Each block gets a guard zone of 32 bytes
before and after, new memory is filled with 0xCD, and a table keeps its size,
state and the place that allocated it; a freed block stays filled with 0xDD in
a quarantine of 2048 blocks before it really goes back. `memcpy`, `memmove`,
`memset` and `strcpy` are checked against the block they write into. Per cell:

| Finding | How | Effect |
|---|---|---|
| overflow | a guard zone changed (at free, at the end of the cell), or a checked copy writes past the end of its block | `memory: ...`, fails the run |
| double free | free or realloc of a block in the quarantine | `memory: double free ...`, fails the run (the free is not passed on, so there is no crash) |
| bad free | free of a pointer inside a block | `memory: ...`, fails the run |
| write after free | a quarantined block no longer all 0xDD at the end of the cell | `memory: write after free ...`, fails the run |
| leak | a block the calling thread allocated during the call (between the adapter's `oc_mem_call(1)` and `oc_mem_call(0)`) that nothing reaches when the call returns | `leak: N block(s), B bytes not freed (the first allocated at ..., called from ...)`, counted, does not fail |

Findings go into the `failures` of the result (problem `memory: ...` or
`leak: ...`) and to stderr (`MEMORY f(args): ...`, `LEAK f(args): ...`); each
function's JSON gets `memory_errors`, `leaking_cells` and `leaked_bytes`, the
summary line `memory: E cells with errors, L cells leaked B bytes`. The place is
the first frame outside the runtime and the C and C++ libraries:
`heap_keep+0x19` (`box_leak(int)+0x19` for C++) when the binary is linked with
`-rdynamic`, else `heap_test+0x2786` for `addr2line -f -e heap_test 0x2786`.
With `--memory` every block is tracked from the start of the program (a
constructor of `oc_memrt.c` reads the arguments), so what the unit builds
before the first cell can be followed too. Reachable means: some word of the
adapter's stack frame (its locals, the returned value) or registers, of the
globals and `thread_local` variables of the program and its libraries, of the
environment, of the thread's pthread keys, of a block from before the call (a
fixture, a factory's object, a global table), or of a block reached from those
holds an address in the block (a pointer into it counts: a refcounted string's header comes first). A
returned object, a cache a global holds and a buffer stdio keeps are therefore
no leak; a block only another thread's stack holds would be one, so blocks
other threads allocate during the call (a sound server's) are not counted. The
scan is conservative: a stale word that looks like an address hides a leak.

`--fail-alloc N` (implies `--memory`) makes the Nth allocation of each call
return null (operator new then throws `std::bad_alloc`): a function that checks
the result returns its error value (a failed cell against the recorded suite),
one that does not crashes. glibc only (`__libc_malloc`); aligned allocations
(`posix_memalign`, aligned new) and memory the C library allocates for itself
(`strdup`, `fopen`) are not checked. A copy the compiler inlines (small constant
sizes, `_FORTIFY_SOURCE`) is not checked either; the guard zones still catch it
at free.

## 6. Oracles

1. **No crash**: every cell must return; true for any suite, no expectation needed.
2. **Properties** (`returns_in`): hand-written ranges per function.
3. **Recorded** (`--record`): today's behaviour frozen as a regression baseline;
   catches every later change in the matrix, but freezes existing bugs too.
4. **Specified**: tensors written or reviewed by a person; the only stage that
   finds a bug in today's code.

Example from the sample: `scale_percent(value, full)` computes `value * 100u`
and overflows for `value > 42949672`. A recorded oracle freezes the wrong
results and `returns_in: [0, 100]` alone would not catch values that wrap into
range; only a specified tensor does.

## 7. Configuration

`oculus.json` section `testgen` (`src/testgen/testgen_settings.aiml`):

```json
{
  "testgen": {
    "output": "testgen",
    "random_values": 20,
    "max_cases": 64,
    "instantiate": ["template class stats::Accumulator<double>;"],
    "fixtures": { "CompilerContext": "test_context()" },
    "fixture_header": "tests/oc_fixtures.hpp",
    "texts": ["{\"name\": [1, 2.5, true, null]}", "--verbose -o out.txt"],
    "text_files": ["tests/data/small_config.yaml"],
    "corpus": ["tests/samples/*.yaml"],
    "corpus_pick": 2,
    "real": ["^parser::"]
  }
}
```

`instantiate` (C++ only): explicit instantiations, as written in C++, to test
besides the ones the unit makes (section 4.3).

`fixtures` (C++ only): the project's own fixtures, by qualified class name: a
C++ expression that gives a reference to the object, used instead of the
generated fixture (section 4.3), for objects that need a set-up the generator
cannot derive (a code generator with an insertion point). `fixture_header` is
the header that declares them; the harness includes it, as written, after the
unit when one of them is used. Null members of the object still get objects.

`texts`: the project's own sample texts, added to every text axis (`char *`
and `std::string` parameters, `std::string` members): inputs the generic texts
never are, such as a JSON document for a parser or a command line.
`text_files`: files whose content is one more such text each (a small input
file of the project, such as a configuration or a source the project's own
parser reads); a relative path is relative to the directory of `oculus.json`.
At most 4096 bytes a file, since every text axis repeats each text in the suite
and the harness. Each file is copied to `OUT_DIR/oc_texts/<n>_<name>`, and a
parameter whose name says it is a file to read (it contains `file` or `path`
but not `out`, `dest`, `target`, `write` or `save`, such as `filename`) also
gets the copies' paths, relative to the suite's directory, where the test
binary runs: a function that reads its input from a file reads the sample.

`corpus`: glob patterns (relative to the directory of `oculus.json`) of a
larger set of sample files, such as the test inputs of the project, which
would make every text axis too long. A text axis gets only the `corpus_pick`
files (default 2) whose content holds the most words of the string literals
of its function (words of 3 or more letters, digits, `_` and `-`; at least 2
of them): a function that looks for `"pipeline"`, `"stages"` and `"timeout"`
gets the file that has those keys. At most 4096 bytes a file (larger ones
are left out) and 512 files.

`real`: regular expressions on qualified names (`parser::read_config`, or
the name in C). A function of the project that another unit defines and that
one of them matches gets no stub, neither an axis nor a link stub: the test
binary is linked with its real definition (the objects or an archive of the
project's other units, given to the build of the harness). Useful where the
stubbed results cut a function short, such as a compiler driver whose parser
and rewriting steps are other units.

Everything else lives in the suite, which is the place to edit axes, combine
mode, `calls`, properties and the oracle per function.

## 8. Configuration complexity

The full analysis is in the architecture proposal (separate document). In short,
the dimensions a real project has to configure, ordered by cost:

| Dimension | Cost | Prototype |
|---|---|---|
| Target and host (cross compiler, run on host vs. target or simulator) | high | host only, POSIX fork |
| Stubs and dependencies (what to stub, link seams, static functions) | high | automatic for undefined callees |
| Hardware access (registers, volatile, ISRs) | high | not supported |
| Oracle (recorded vs. specified, review process) | high | recorded and specified |
| Value choice (random count, seeds, branch values) | medium | config + suite |
| Combination and case budget | medium | `combine`, `max_cases` |
| Types (structs, floats, strings, out params) | medium | C: scalars, floats, strings, structs, out pointers, globals, function pointers, small fixed arrays; C++: references, objects, fakes, exceptions |
| Build integration (compile flags per unit, includes) | medium | from `compile_commands.json` |
| Coverage tool and thresholds | low | clang source-based coverage |
| Result formats (JSON, HTML, JUnit) | low | JSON, HTML report |
| Suite maintenance (merge on regeneration) | low | `expect` kept when axes are unchanged |

## 9. Prototype results and limits

Sample `tests/testgen/sample/sensor.c` (6 functions, 2 stubs), checked by
`tests/testgen/run_testgen.sh` (part of `tests/run_tests.sh`):

- 6 functions with a matrix, 0 skipped; 202 cells, 0 crashed.
- llvm-cov on `sensor.c`: 100 % of lines (56), regions (51), functions (6),
  branches (32).
- Suite and harness are byte-identical across runs; a second `--record`
  changes nothing; regenerating keeps the recorded tensors.
- A mutant (`TEMP_MAX` 125 → 126) fails the check (exit 1).
- The harness compiles with `-Wall -Wextra -Werror` under clang and gcc.

Sample `tests/testgen/sample_c/controller.c` (8 functions: float and double,
structs by value and by pointer, a struct return, out pointers, an extern and a
static global, strings compared with `strcmp`, a function pointer, a fixed
array), generated from a file list:

- 8 functions with a matrix, 0 skipped; 706 cells, 0 crashed.
- A mutant of the clamp in `ctl_sample` (1000 → 1001) fails the check.

Sample `tests/testgen/sample_cpp/meter.cpp` (12 functions: overloads,
references, a class with a constructor, getter and static method, an abstract
interface, a link seam stub, two exception types):

- 12 functions with a matrix, 0 skipped; 0 crashed. `checked_div` records
  `std::invalid_argument` for a zero divisor and `std::overflow_error` for
  `INT_MIN / -1`.
- The harness compiles with `-Wall -Wextra -Werror` under clang++ and g++.
- A mutant of the clamp in `meter::poll` (100 → 101) fails the check.

Sample `tests/testgen/sample_tpl/stats.cpp` with its `oculus.json` (templates
in the header, `std::string` and `std::vector` parameters and returns):

- 13 functions with a matrix: `bound<int>` and `Accumulator<int>` from the
  unit, `bound<double>` and `Accumulator<double>` from `testgen.instantiate`;
  0 crashed.
- A mutant of a returned text in `stats::label` fails the check.

Sample `tests/testgen/sample_stub/pump.c` (two stubs, one called in a loop):

- 2 functions with a matrix, 0 crashed; the recorded suite holds the
  arguments of `pump_read` and `pump_log` per call.
- The hand-written `prime_sequence.yaml` (a `sequence` axis, `args` for every
  call) passes its 3 cells.
- A mutant that passes the wrong channel to `pump_read` fails the recorded
  suite (`pump_read.channel [...]`); one that gives up after two reads fails
  the sequence suite.

Samples `tests/testgen/sample_build/pool.c` and `store.cpp` (a struct with a
factory, a function that exits, a class without a constructor without
arguments, a singleton):

- `pool_add` gets its pool from `pool_new(8)` and releases it with
  `pool_free`; `pool_check` records `exits` for its negative codes, and a
  mutant that exits with 4 instead of 3 fails (`exit(4), expected exit(3)`).
- `fits(const Store &, int)` gets `Store` from a fixture built on a fixture of
  `Arena`; `Registry::count` runs on `Registry::instance()`; 0 crashed.

Run on the AIML compiler and runtime (`masterv2`, 102 units): crash-time
coverage, fixtures (`CompilerContext`, `Logger`), factories (`aiml_*_new`) and
the large units (`builtin_registry.cpp`, 254000 IR nodes, in 75 s) raised the
covered lines from 14496 to 31452; on the 91 files of the earlier run from
24.8 to 31.1 % of the lines and from 67.7 to 78.3 % of the functions
(`http_map` 60 to 89 %, `binary_io_runtime` 53 to 68 % of the lines).
The next run (types of anonymous namespaces, unreadable return values dropped,
pimpl classes and bases with arguments stubbed) builds and runs all 102 units
(the five that did not link before: 0 to 826 lines) and raises the covered
lines from 31496 to 32822. The memory mode over all of them finds one heap
overflow (`aiml_str_split_fill` grows a list of capacity 0 to 0 and writes the
first element past the block) and leaks in three units, two of them blocks of
library threads (PulseAudio, a dump thread).

Not supported yet:

- Standard library types other than strings, vectors, smart pointers,
  optionals of scalars and maps to scalars or strings (`std::set`,
  `std::variant`, maps with several values); the items of a vector other than
  integers and strings are not axes (only its size);
  template instantiations whose arguments the unit never names, unless listed
  in `testgen.instantiate`.
- C++: pure virtual methods inherited from a base class, fixtures for classes
  whose public constructors take types the generator cannot build (rvalue
  references, classes by value without a constructor without arguments), and
  coverage per function in the report (LLVM names C++ functions by their mangled
  names).
- Factories: fixed arguments only (no axes), no factory of a struct passed by
  value, none from another unit (its stub would return a null pointer).
- Side effects: the functions run for real (files, processes, network); run
  generated suites of real projects in a sandbox.
- Arrays longer than 8 elements, structs as
  whole instances (every field is its own axis; a struct with many fields
  makes a large pairwise matrix that `max_cases` cuts).
- Stub arguments: strings only as null or not (not their text), structs not
  at all, at most 8 calls and 6 arguments per stub; return sequences only by
  hand, the generator does not derive them; stubs do not write through pointer
  arguments (out parameters of a callee stay as the function under test left
  them).
- Branch values only from direct comparisons and `case` labels of a parameter
  (or of a local holding a stub result), no data flow.
- POSIX host only (fork, alarm); no target or simulator runner.
- Dense tensors only for a full grid of rank at most 2.
- Not built: JUnit output, a build fragment
  (CMake/Make) for the test binaries, suites embedded for targets without a
  file system.
