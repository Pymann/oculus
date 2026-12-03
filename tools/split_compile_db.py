#!/usr/bin/env python3
"""Split a CMake/Ninja compilation database into one database per program.

compile_commands.json does not say which units are linked together, so a build
tree with several executables (tests, examples, tools) holds several `main`.
This reads the link edges of build.ninja, follows static and shared libraries
built in the same tree, and writes OUT/<program>/compile_commands.json with the
units of each executable.  Units that no executable links are written to
OUT/library/compile_commands.json when the tree has no executable at all.

Usage: split_compile_db.py BUILD_DIR OUT_DIR [PROGRAM ...]
"""
import json
import os
import re
import sys

LINK = re.compile(r"^build (\S+)[^:]*: (C|CXX)_(EXECUTABLE|STATIC_LIBRARY|SHARED_LIBRARY|SHARED_MODULE)_LINKER\S*(.*)$")


def ninja_lines(path):
    """Logical lines of a ninja file ($ at the end continues a line)."""
    text = open(path, encoding="utf-8", errors="replace").read()
    return text.replace("$\n", "").splitlines()


def link_edges(build_dir):
    edges = {}
    kinds = {}
    for line in ninja_lines(os.path.join(build_dir, "build.ninja")):
        hit = LINK.match(line)
        if not hit:
            continue
        target, kind, rest = hit.group(1), hit.group(3), hit.group(4)
        explicit, _, tail = rest.partition("|")
        implicit = tail.partition("||")[0]
        edges[target] = explicit.split() + implicit.split()
        kinds[target] = kind
    return edges, kinds


def objects_of(target, edges, seen):
    objs = []
    for dep in edges.get(target, []):
        if dep in edges:
            if dep not in seen:
                seen.add(dep)
                objs += objects_of(dep, edges, seen)
        elif dep.endswith((".o", ".obj")):
            objs.append(dep)
    return objs


def main(argv):
    if len(argv) < 3:
        print(__doc__.strip(), file=sys.stderr)
        return 2
    build_dir, out_dir, wanted = argv[1], argv[2], set(argv[3:])
    units = json.load(open(os.path.join(build_dir, "compile_commands.json")))
    by_output = {}
    for unit in units:
        if "output" in unit:
            by_output[os.path.normpath(unit["output"])] = unit
    edges, kinds = link_edges(build_dir)
    programs = sorted(t for t, k in kinds.items() if k == "EXECUTABLE"
                      and (not wanted or os.path.basename(t) in wanted))
    if not programs:
        programs = ["library"]
        sets = {"library": units}
    else:
        sets = {}
        for prog in programs:
            objs = objects_of(prog, edges, set())
            sets[prog] = [by_output[o] for o in map(os.path.normpath, objs) if o in by_output]
    for prog in programs:
        name = os.path.basename(prog)
        target = os.path.join(out_dir, name)
        os.makedirs(target, exist_ok=True)
        with open(os.path.join(target, "compile_commands.json"), "w") as out:
            json.dump(sets[prog], out, indent=1)
        print(f"{name}: {len(sets[prog])} unit(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
