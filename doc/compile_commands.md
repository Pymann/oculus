# Getting a compile_commands.json

Oculus parses every translation unit with exactly the flags the build uses. Those
come from a compilation database, `compile_commands.json`, passed with
`-p BUILD_DIR`. Most build systems can write one:

| build | how |
|---|---|
| CMake | `cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`, then `oculus -p build` |
| Meson | written by default into the build directory |
| Ninja (without CMake) | `ninja -t compdb > compile_commands.json` |
| Make, autotools, scripts | record the build with Bear: `bear -- make`, or with `compiledb make` |
| Zephyr (west) | every `west build` writes `build/compile_commands.json` (CMake) |
| Bazel | the `hedron_compile_commands` rule |
| IDE projects (Keil, IAR, Eclipse) | export the project, or run the IDE's command-line build under Bear |

## One program per database

Oculus takes one compilation database as one linked program: the project rules
(one definition per entity, unused functions, call graph) judge it as a whole. A
build tree with tests, examples or tools holds several programs, and CMake writes
all of them into one `compile_commands.json`. Oculus then reports each further
`main` (OC-0051) and prints a note. Split such a database first, one per program:

```
tools/split_compile_db.py build split      # CMake with Ninja: reads build.ninja
oculus -p split/my_app
```

The script follows the link edges of `build.ninja` (static and shared libraries
of the same tree included) and writes `split/<program>/compile_commands.json`;
a tree without executables (a library) becomes `split/library`. For other
generators, configure a build that holds one program (tests and examples off,
for example `-DBUILD_TESTING=OFF`).

## Without a compilation database

Oculus also takes plain source paths. It then builds one compiler command per file
from these flags, and prints a warning that results may be less accurate:

```
oculus -I include -I third_party -D NDEBUG -D BOARD=2 --std c11 src/*.c
```

or, in `oculus.json`:

```json
{ "fallback": { "include_dirs": ["include"], "defines": ["NDEBUG"],
                "std": "c11", "flags": ["-fno-builtin"] } }
```

The command line adds `-I` and `-D` to the ones of `oculus.json`, and its `--std`
wins. `.c` files are parsed as C, `.cc`, `.cpp`, `.cxx`, `.C` and C++ headers as C++.
What the fallback cannot know: flags that differ from file to file, defines set by
the build system or the toolchain (`-DCONFIG_...`, target macros of a cross compiler),
and the target itself. That is why the compilation database is the normal way to run
Oculus, and the fallback only a convenience for small projects.

## Units that do not compile

A unit that Clang cannot compile cleanly (a missing include path or define, an
unknown type, a flag of another compiler that changes the meaning) is **not checked**:
it gives no findings at all, oculus names it with its first error and exits with 2.
A partial parse would show the rules wrong types and missing declarations, and a
finding from a broken parse is worse than none. Fix the flags (better: use the
compilation database of the real build) and run again.
