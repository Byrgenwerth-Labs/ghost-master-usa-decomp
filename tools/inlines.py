"""inlines.py [HEADER [-a]]: the functions of the game's headers, and where the compiler put them into others

Without HEADER: a table of the headers: how many functions of each have code of their own, how many files have lines of it, how many line records come from inlining, and how
many of its lines belong to no function with a record ("lines without a name"). With HEADER (Vector.h): its functions in the order of their lines, each with the number of files and
line records, whether src/ has it, and the shortest function that it was put into. A function without code of its own has no name in the debug info: only its lines, and often the
type of its `this`, are known. -a: every function that contains it.
"""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build
import compare
import show

GAP = 4                                                      # more lines than this between two of them: another function


def ranges(retail, records, header):
    """[(first line, last line, function)] of the header's functions that have code. The end is the last line in front of the next function's first one that any copy has"""
    first = {}
    for f in retail.funcs:
        if f["header"] != header or f["kind"] == "made by the compiler":
            continue
        lines = [w[0] for _a, _j, k, w in records.get(int(f["address"], 16), []) if k == "line" and w[1] == header]
        if lines:
            unopt = retail.slow.get(f["file"], False)
            have = first.get(f["name"])
            start = lines[0]
            end = max(lines) if unopt else None
            if not have:
                first[f["name"]] = [start, end, f]
            else:
                have[0] = min(have[0], start)
                have[1] = end if have[1] is None else have[1]
    return sorted(first.values(), key=lambda r: r[0])


def written(header):
    path = os.path.join(build.SRC, header)
    if not os.path.exists(path):
        return ""
    with open(path, encoding="utf-8") as f:
        return f.read()


def main():
    retail = compare.Retail()
    retail.slow = {f["file"]: f["optimised"] == "no" for f in compare.table("files.csv")}
    records = show.cached_records(retail.elf, compare.retail_path())
    args = [a for a in sys.argv[1:] if not a.startswith("-")]
    use = collections.defaultdict(lambda: collections.defaultdict(lambda: collections.defaultdict(int)))         # header, line, function's address: records
    rows = {int(f["address"], 16): f for f in retail.funcs}
    for a, f in rows.items():
        for _a, _j, k, w in records.get(a, []):
            if k == "line" and w[1]:
                use[w[1]][w[0]][a] += 1
    named = {h: ranges(retail, records, h) for h in use}
    if args:
        header = next((h for h in use if h == args[0] or h.endswith("/" + args[0])), None)
        if not header:
            raise SystemExit(f"no line records of {args[0]}")
        parts(header, use[header], named[header], rows, "-a" in sys.argv)
        return
    out = []
    for h, lines in use.items():
        starts = [r[0] for r in named[h]]
        here = {a for n in lines for a in lines[n]}
        into = {a for a in here if rows[a]["header"] != h}
        count = sum(k for n in lines for a, k in lines[n].items() if a in into)
        text = written(h)
        out.append((len({rows[a]["file"] for a in into}), count, h, len(named[h]), len(pieces(lines, named[h])[1]), sum(name_in(text, r[2]) for r in named[h])))
    print("files  records  named  nameless  in src  header        (files and records: only where it was put into another function)")
    for files, count, h, n, nameless, done in sorted(out, reverse=True):
        print(f"{files:5d}  {count:7d}  {n:5d}  {nameless:8d}  {done:6d}  {h}")


def name_in(text, f):
    m = re.search(r"([\w$~]+|operator[^\w\s(]+|operator \w+)\(", f["prototype"].split("::")[-1] if "::" in f["prototype"].split("(")[0] else f["prototype"])
    return bool(m) and (m[1] + "(") in text


def pieces(lines, named):
    """-> ([(first, last, function row)], [(first, last)]): the lines of the functions with a name, and the runs of lines that belong to none"""
    todo, have = sorted(lines), []
    for i, (start, end, f) in enumerate(named):
        stop = named[i + 1][0] if i + 1 < len(named) else 10 ** 9
        if end is None:                                      # only optimised copies: they have the lines of others, too
            end, last = start, start
            for n in todo:
                if start < n < stop and n - last <= GAP:
                    end = last = n
        have.append((start, end, f))
    rest, run = [], []
    for n in todo:
        if any(s <= n <= e for s, e, _f in have):
            continue
        if run and (n - run[-1] > GAP or any(run[-1] < s <= n for s, _e, _f in have)):
            rest.append((run[0], run[-1]))
            run = []
        run.append(n)
    if run:
        rest.append((run[0], run[-1]))
    return have, rest


def parts(header, lines, named, rows, every):
    have, rest = pieces(lines, named)
    text = written(header)
    print(f"{header}: {len(have)} functions with a name, {len(rest)} runs of lines without one")
    print("  lines       files  records  src")
    for start, end, f in sorted(have + [(a, b, None) for a, b in rest], key=lambda r: r[0]):
        users = collections.Counter()
        for n in lines:
            if start <= n <= end:
                for a, k in lines[n].items():
                    if rows[a]["header"] != header or f and rows[a]["name"] != f["name"]:
                        users[a] += k
        files = {rows[a]["file"] for a in users}
        short = min(users, key=lambda a: int(rows[a]["size"]), default=None)
        name = f["prototype"] if f else "?"
        mark = "yes" if f and name_in(text, f) else "" if f else "?"
        where = f"in {rows[short]['name'][:44]} ({rows[short]['size']})" if short else ""
        print(f"  {start:5d}-{end:<5d} {len(files):5d}  {sum(users.values()):7d}  {mark:3s}  {name[:90]:90s} {where}")
        if every:
            for a in sorted(users, key=lambda a: int(rows[a]["size"]))[:40]:
                print(f"{'':32s}{rows[a]['name'][:70]} ({rows[a]['size']} bytes, {rows[a]['file'].split('/')[-1]})")


if __name__ == "__main__":
    main()
