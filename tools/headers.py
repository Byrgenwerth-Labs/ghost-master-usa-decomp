"""headers.py [HEADER.h...]: compare the inline functions of the headers in src/ with the original's copies, before the .cpp files that have them are written
headers.py --nameless: those that the original never emitted, which only the functions that call them prove
headers.py --diff NAME: one of them side by side with the original (NAME as compare.py takes it)

For each file of the original that has code from these headers it compiles a file that only includes them and makes the compiler write the inline functions out: it takes the address of
each, or defines the class's first virtual function that isn't inline, because the file with that one gets all inline functions of the class. A function that matches here is right. It
counts in compare.py as soon as its .cpp file exists. The functions of templates aren't among them: they need a use.
"""
import collections
import contextlib
import io
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build
import compare

ROOT = compare.ROOT
WORK = os.path.join(ROOT, "build", "headers")

# without optimisation a function has two jumps too many in front of its end, until one that returns a variable was compiled. In the game's files a header does that
FIRST = "int first_value;\nint first()\n{\n    return first_value;\n}\n"


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if not os.path.exists(path) or open(path, encoding="utf-8", newline="").read() != text:
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)


def key_methods(retail):
    """{class: the definition of its first virtual function that is neither inline nor pure, with an empty body}"""
    outside = {re.sub(r"\(.*", "", f["prototype"]).split(" ")[-1].lstrip("*&") for f in retail.funcs if not f["header"] and "::" in f["prototype"].split("(")[0]}
    with open(os.path.join(ROOT, "include", "types.h"), encoding="utf-8") as f:
        text = f.read()
    out = {}
    for m in re.finditer(r"^(?:class|struct) (\w+)[^;\n]*\{\n(.*?)^\};", text, re.S | re.M):
        for d in re.finditer(r"^    virtual ([^;]*);", m[2], re.M):
            name = re.search(r"(~?\w+|operator[^(]+)\(", d[1])
            if "= 0" in d[1] or f"{m[1]}::{name[1]}" not in outside:
                continue
            ret = d[1][:name.start()].strip()
            out[m[1]] = f"{ret} {m[1]}::{d[1][name.start():]} {{ {'' if ret in ('void', '') else 'return 0; '}}}".strip()
            break
    return out


def uses():
    """{mangled name: the line that takes the function's address}, as tools/extract.py wrote them"""
    lines = build.read(os.path.join(ROOT, "build", "check_names.cpp")).decode().split("\n")[4:]
    return dict(zip(build.read(os.path.join(ROOT, "build", "check_names.txt")).decode().split(), lines))


def nameless():
    """The inline functions of src/'s headers that the original never emitted: no name in the records, and no copy to compare with. The functions that call them prove them"""
    known = collections.Counter()
    plain = lambda t: re.sub(r"\s+", "", re.sub(r"\bconst\b|\b(?:ulong|u_int|unsigned int)\b", "", t))
    of = lambda text: (text.split("(")[0].split(" ")[-1].lstrip("*&"), text.count(","), "()" in text)
    for f in compare.table("functions.csv"):
        if f["header"]:
            known[(f["header"], *of(f["prototype"]))] += 1
    total = 0
    for h in build.tree(build.SRC, build.HEADERS):
        out = []
        for line in open(os.path.join(build.SRC, h), encoding="utf-8").read().split("\n"):
            m = re.match(r"inline (.*\))(?: const)?$", line)
            if m and (h, *of(m[1])) not in known:
                out.append(re.sub(r"^.*?([\w:~]+(?:operator[^(]+)?\(.*)$", r"\1", m[1]))
        if out:
            total += len(out)
            print(f"{h}: {', '.join(out)}")
    print(total, "functions")
    return 0


def main():
    args, diff = sys.argv[1:], None
    if args[:1] == ["--nameless"]:
        return nameless()
    if args[:1] == ["--diff"]:
        diff, args = args[1], []
    src = build.SRC
    ours = [h for h in build.tree(src, build.HEADERS)]
    texts = {h: open(os.path.join(src, h), encoding="utf-8", newline="").read().replace("\r\n", "\n") for h in ours}
    want = {h for h in ours if not args or h.split("/")[-1] in args or h in args}
    retail = compare.Retail()
    units = collections.defaultdict(set)
    rows = {}
    for f in retail.funcs:
        if f["header"] in want and f["kind"] != "made by the compiler" and "<" not in f["prototype"].split("(")[0]:
            if diff and f["name"] != diff:
                continue
            units[f["file"]].add(f["header"])
            rows[f["file"], f["name"]] = f
    for h, t in texts.items():
        write(os.path.join(WORK, "src", h), t)
    keys, address = key_methods(retail), uses()
    for u, hs in units.items():
        stub, classes = [], []
        for (unit, name), f in rows.items():
            cls = f["prototype"].split("(")[0].split(" ")[-1].lstrip("*&").rpartition("::")[0]
            if unit != u:
                continue
            if cls in keys:
                classes += [cls] * (cls not in classes)
            elif name in address:
                stub.append(address[name])
            elif f["kind"] == "constructor":
                stub.append(f"{cls} *make_{len(stub)}({f['prototype'].split('(', 1)[1]} {{ return new {cls}({', '.join(re.findall(r'(\w+)(?:,|\)$)', f['prototype'].split('(', 1)[1]))}); }}")
        stub += [keys[c] for c in classes]
        write(os.path.join(WORK, "src", u), FIRST + '#define private public\n#define protected public\n#include "library.h"\n#include "functions.h"\n#include "globals.h"\n' + "".join(f'#include "{h.split("/")[-1]}"\n' for h in sorted(hs)) + "\n".join(stub) + "\n")
    for u in build.tree(os.path.join(WORK, "src"), (".cpp",)):
        if u not in units:
            os.remove(os.path.join(WORK, "src", u))          # of an earlier run
    build.SRC, build.BUILD = os.path.join(WORK, "src"), WORK
    if diff:
        return compare.main()
    text = io.StringIO()
    with contextlib.redirect_stdout(text), contextlib.redirect_stderr(text):
        build.build()
    said = []
    for line in text.getvalue().split("\n"):                 # each error once, however many files have the header
        line = re.sub(r"^c:", "C:", line)
        if line and line not in said and not re.search(r"^\s+from |^In file included|warning:|reported only once|function it appears in|^compiled|within this context", line):
            said.append(line)
    print("\n".join(said[:60]))
    result, broken = collections.defaultdict(dict), []
    for u in units:
        if not os.path.exists(build.obj_path(u)):
            broken.append(u.split("/")[-1])
            continue
        o = compare.Obj(u, retail)
        for name, start, size in o.functions():
            f = rows.get((u, name))
            if f:
                state, lines = o.compare(name, start, size)
                wrong = sum(n in ("differs", "length") or n.startswith("!") for _w, _o, n in lines)
                old = result[f["header"]].get(name)
                if not old or old[0] != "match" or state != "match":
                    result[f["header"]][name] = "match" if state == "match" else f"{wrong} of {len(lines)} differ", u
    if broken:
        print(f"{len(broken)} files don't compile: {' '.join(broken)}")
    names = collections.defaultdict(set)
    for (u, name), f in rows.items():
        names[f["header"]].add(name)
    for h in sorted(want):
        good = sum(v[0] == "match" for v in result[h].values())
        print(f"{h}: {good} of {len(names[h])} functions with code match")
        for name in sorted(names[h]):
            state = result[h].get(name)
            if not state or state[0] != "match":
                print(f"    {name}: " + (f"{state[0]}   ({state[1].split('/')[-1]})" if state else "missing"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
