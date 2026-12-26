#!/usr/bin/env python3
"""The variables and blocks that the debug info records, ours beside the original's: a function
can match and still lack a local, a block or an inline function.

    python tools/records.py                          every function in src/: only those that differ
    python tools/records.py FILE.cpp [NAME ...]      one file, or some of its functions (readable or mangled names)
    -a                                               the ones that agree, too
    -f                                               both lists in full: "{ }" is a block, a variable stands in front of its block

What one side has more is the smallest number of blocks and variables that have to go before the two are the same. A block is given by its lines, `822-841`;
`Vector.h:101` is a line of a header. In optimised code a variable without a register has no record, but its block has: "{ }". docs/records.md says which functions
differ and why."""
import bisect
import os
import sys

import build
import compare
import demangle
import show
import stabs

TOO_BIG = 1500000                                        # comparing two trees takes time by the product of their sizes


class Node:
    """A block with what is in it, or a variable"""
    def __init__(self, what, begin=None):
        self.what, self.begin, self.end, self.children = what, begin, begin, []

    def same(self, other):
        return self.what == other.what and len(self.children) == len(other.children) and all(a.same(b) for a, b in zip(self.children, other.children))

    def __str__(self):
        return self.what if self.what != "{ }" else "{ " + (self.begin if self.begin == self.end else f"{self.begin} to {self.end}") + " }"


def tree(records):
    """The function's blocks. A block is given by the lines that its two addresses belong to"""
    lines = sorted((address, what) for address, _n, kind, what in records if kind == "line")
    addresses = [address for address, _what in lines]
    root = Node("function")
    path = [root]
    for address, _n, kind, what in sorted(records, key=lambda r: r[1]):
        if kind == "line":
            continue
        if kind in "{}":
            i = max(0, bisect.bisect_right(addresses, address) - 1)
            line, header = lines[i][1] if lines else ("?", "")
            line = (os.path.basename(header) + ":" if header else "") + str(line)
        if kind == "{":
            path[-1].children.append(Node("{ }", line))
            path.append(path[-1].children[-1])
        elif kind == "}":
            path.pop().end = line
        else:
            path[-1].children.append(Node(f"{what[1]} {what[2]}"))
    return root


def shortened(a, b):
    """Both trees without what is equal at their beginnings and ends"""
    while True:
        for end in (0, -1):
            while a.children and b.children and a.children[end].same(b.children[end]):
                a.children.pop(end)
                b.children.pop(end)
        if len(a.children) != 1 or len(b.children) != 1 or a.children[0].what != b.children[0].what:
            return a, b
        a, b = a.children[0], b.children[0]


def in_order(root):
    """The nodes, children first; for each the first one below it; and those that aren't the first child of another"""
    nodes, first = [], []

    def walk(node):
        lowest = [walk(child) for child in node.children]
        nodes.append(node)
        first.append(lowest[0] if lowest else len(nodes) - 1)
        return first[-1]

    walk(root)
    return nodes, first, sorted({f: i for i, f in enumerate(first)}.values())


def difference(a, b):
    """What a and b have more than the other: the edit distance of two trees (Zhang and Shasha), where a node can only go or come"""
    a, b = shortened(a, b)
    nodes_a, first_a, roots_a = in_order(a)
    nodes_b, first_b, roots_b = in_order(b)
    if len(nodes_a) * len(nodes_b) > TOO_BIG:
        return None
    whole = {}

    def table(i, j):
        i0, j0 = first_a[i], first_b[j]
        t = [[x + y if not x or not y else 0 for y in range(j - j0 + 2)] for x in range(i - i0 + 2)]
        for x in range(1, i - i0 + 2):
            for y in range(1, j - j0 + 2):
                p, q = i0 + x - 1, j0 + y - 1
                one = min(t[x - 1][y], t[x][y - 1]) + 1
                if first_a[p] == i0 and first_b[q] == j0:
                    whole[p, q] = t[x][y] = min(one, t[x - 1][y - 1] if nodes_a[p].what == nodes_b[q].what else one)
                else:
                    t[x][y] = min(one, t[first_a[p] - i0][first_b[q] - j0] + whole[p, q])
        return t

    for i in roots_a:
        for j in roots_b:
            table(i, j)
    more_a, more_b, todo = [], [], [(len(nodes_a) - 1, len(nodes_b) - 1)]
    while todo:
        i, j = todo.pop()
        t, i0, j0 = table(i, j), first_a[i], first_b[j]
        x, y = i - i0 + 1, j - j0 + 1
        while x or y:
            p, q = i0 + x - 1, j0 + y - 1
            if x and t[x][y] == t[x - 1][y] + 1:
                more_a.append(nodes_a[p])
                x -= 1
            elif y and t[x][y] == t[x][y - 1] + 1:
                more_b.append(nodes_b[q])
                y -= 1
            elif first_a[p] == i0 and first_b[q] == j0:
                x, y = x - 1, y - 1
            else:
                todo.append((p, q))
                x, y = first_a[p] - i0, first_b[q] - j0
    return more_a[::-1], more_b[::-1]


def in_full(node, depth=0):
    for child in node.children:
        print("    " + "  " * depth + str(child))
        in_full(child, depth + 1)


def readable(name):
    d = demangle.demangle(name)
    return (d.cls + "::" if d.cls else "") + (d.method or d.kind) if d else name


def main():
    sys.setrecursionlimit(10000)
    options = {a for a in sys.argv[1:] if a in ("-a", "-f")}
    args = [a for a in sys.argv[1:] if a not in options]
    known = build.sources()
    units = [args[0].replace("\\", "/").removeprefix("src/")] if args else known
    units = [next((s for s in known if s.endswith("/" + u)), u) for u in units]                         # Game.cpp is enough
    if units[0] not in known:
        print(f"not in {build.SRC}: {units[0]}")
        return 2
    if not build.build(units if args else None):
        return 2
    retail = compare.Retail()
    original = show.cached_records(retail.elf, compare.retail_path())
    same = other = variables = 0
    for unit in units:
        elf = stabs.Elf(build.obj_path(unit))
        records = show.debug_records(elf)
        ours = {name: address for address, _size, name, is_function, _global in elf.symbols() if is_function}
        for f in retail.funcs:
            if f["file"] != unit or f["name"] not in ours or args[1:] and not {f["name"], readable(f["name"])} & set(args[1:]):
                continue
            theirs, mine = tree(original.get(int(f["address"], 16), [])), tree(records.get(ours[f["name"]], []))
            agree = theirs.same(mine)
            same += agree
            other += not agree
            if agree and "-a" not in options:
                continue
            print(f"{unit} {readable(f['name'])}" + (": the same" if agree else ""))
            if "-f" in options:
                for who, side in (("original", theirs), ("ours", mine))[:1 if agree else 2]:
                    print(f"  {who}:")
                    in_full(side)
            elif not agree:
                more = difference(theirs, mine)
                if more is None:
                    print("  too big to be compared; -f shows both lists")
                    continue
                variables += any(node.what != "{ }" for side in more for node in side)
                for who, side in zip(("the original", "ours"), more):
                    if side:
                        print(f"  {who} has more: " + ", ".join(map(str, side)))
    print(f"{same} of {same + other} functions with the same records" + (f"; of the {other} others {other - variables} differ only in blocks" if other else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
