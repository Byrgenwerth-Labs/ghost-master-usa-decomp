"""small.py NAME... | FILE.h | FILE.cpp [-n N]: a first version in C++ of the short optimised functions, from their instructions

NAME: mangled or plain (Entity::get_pos). FILE: every function of that header or source file with at most N instructions (default 14) that this can read: straight code of loads,
stores, sums, comparisons and calls, as in the methods that read or set a member. What it can't read is named at the end. The bytes decide whether it is right: a quotient can
be a product, `a != 0` can be `a`. src/ is not touched.
"""
import collections
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compare
import demangle
import stabs

E = collections.namedtuple("E", "s prec t")                  # text, precedence, type node (a pointer's is ("ptr", node))
UNARY, POST = 14, 15
FLOAT = {0: "+", 1: "-", 2: "*", 3: "/"}
VOID = ("void",)


class Unreadable(Exception):
    pass


def par(e, prec):
    return e.s if e.prec >= prec else f"({e.s})"


def number(bits):
    f = struct.unpack("<f", struct.pack("<I", bits))[0]
    for digits in range(1, 10):
        t = f"{f:.{digits}g}"
        if struct.pack("<f", float(t)) == struct.pack("<I", bits):
            break
    if "e" in t and 1e-5 < abs(f) < 1e9:
        t = f"{f:.{max(0, digits)}f}".rstrip("0")
        t = t + "0" if t.endswith(".") else t
    return (t if "." in t or "e" in t else t + ".0") + "f"


class Code:
    def __init__(self, retail, ty, f, row):
        self.r, self.ty, self.f, self.row = retail, ty, f, row
        self.R, self.F, self.out, self.types = {}, {}, [], {}
        d = demangle.demangle(f.name)
        self.cls = d.cls if d else None
        ret = ty.strip(f.ret)
        n = 4
        self.result, self.copied = {}, []
        self.by_value = ret[0] == "record" and ret[1].size > 8
        if self.by_value:
            self.R[4], n = E("$result", POST, None), 5
        nf = 12
        for name, node, *_ in f.params:
            if ty.strip(node)[0] == "float" or self.float(node):
                self.F[nf] = E(name, POST, node)
                nf += 1
            else:
                e = E(name, POST, node)
                if ty.strip(node)[0] == "reference":
                    e = E("&" + name, UNARY, ("ptr", ty.strip(node)[1]))
                self.R[n] = e
                n += 1
        self.R[0] = E("0", POST, None)
        self.this = self.ty.strip(self.R[5 if self.by_value else 4].t) if f.params and f.params[0][0] == "this" else None

    def float(self, node):
        return bool(node) and self.ty.decl(self.ty.strip(node) if self.ty.strip(node)[0] != "record" else node).strip() == "float" or self.prim(node) == "float"

    def prim(self, node):
        try:
            return self.ty.primitive(self.ty.strip(node)) or self.ty.primitive(node) or ""
        except (IndexError, TypeError, KeyError):
            return ""

    # -- places

    def member(self, node, off, size, flt, path, arrow):
        """The member `off` bytes behind the start of a value of this type, as text behind `path`"""
        node = self.ty.strip(node)
        if node[0] in ("const", "volatile"):
            return self.member(node[1], off, size, flt, path, arrow)
        if node[0] == "record":
            rec, best = node[1], None
            if path and off == 0 and size == 0 and not self.index:
                return E(path, POST, node)
            for f in rec.fields:
                if f.offset is None or f.name.startswith("_vptr") or f.name.startswith("_vb"):
                    continue
                at, have = f.offset // 8, (f.bits + 7) // 8
                if at <= off < at + max(have, 1):
                    name = path + arrow + f.name if path else f.name
                    got = self.member(f.type, off - at, size, flt, name if f.name else path, "." if f.name else arrow)
                    if got and (best is None):
                        best = got
            if best:
                return best
            for b in rec.bases:
                at, base = b.offset // 8, self.ty.strip(b.type)
                if base[0] == "record" and at <= off < at + base[1].size:
                    return self.member(b.type, off - at, size, flt, path, arrow)
            return E(path, POST, node) if path and off == 0 and size == 0 else None
        if node[0] == "array":
            one = (self.ty.bits(node[2]) or self.array_size(node[2])) // 8
            if size == 0 and off == 0 and not self.index:
                return E(path, POST, node)
            if not one:
                return None
            if self.index and self.index[1] == one and off < one:
                k, self.index = self.index[0], None
                return self.member(node[2], off, size, flt, f"{path}[{k}]", ".")
            return self.member(node[2], off % one, size, flt, f"{path}[{off // one}]", ".")
        if off:
            return None
        bits = self.ty.bits(node)
        if size and bits and bits // 8 != size:
            return None
        return E(path, POST, node)

    def array_size(self, node):
        node = self.ty.strip(node)
        return node[1] * (self.ty.bits(node[2]) or self.array_size(node[2])) if node[0] == "array" else 0

    index = None                                             # (text, step) of an array's element that is being looked for

    def place(self, base, off, size, flt):
        if base is not None and base.t and base.t[0] == "element":
            _word, base, k, step = base.t
            t = self.ty.strip(base.t) if base.t else ("", )
            if t[0] == "ptr" and (self.ty.bits(t[1]) or 0) // 8 == step:
                return self.place(E(f"&{par(base, POST)}[{k}]", UNARY, base.t), off, size, flt)
            if t[0] == "array" and (self.ty.bits(t[2]) or self.array_size(t[2])) // 8 == step:
                return self.place(E(f"&{base.s}[{k}]", UNARY, ("ptr", t[2])), off, size, flt)
            self.index = k, step
            try:
                got = self.place(base, off, size, flt)
                if self.index:
                    raise Unreadable(f"no array with elements of {step} bytes at 0x{off:X}")
                return got
            finally:
                self.index = None
        if base is None:
            raise Unreadable("an unknown address")
        if base.t is None:
            raise Unreadable(f"an address without a type: {base.s}")
        t = self.ty.strip(base.t)
        if t[0] not in ("ptr", "reference"):
            raise Unreadable(f"{base.s} is no pointer")
        path, arrow = base.s, "->"
        if base.s == "this":
            path = ""
        elif base.s.startswith("&"):
            path, arrow = base.s[1:], "."
        elif base.prec < POST:
            path = f"({base.s})"
        got = self.member(t[1], off, size, flt, path, arrow)
        if got is None and self.ty.strip(t[1])[0] != "record":
            one = (self.ty.bits(t[1]) or 0) // 8
            if one and one == size and off % one == 0:
                k = off // one
                return E(f"{par(base, POST)}[{k}]" if k else (base.s[1:] if base.s[0] == "&" else f"*{par(base, UNARY)}"), POST if k else UNARY, t[1])
        if got is None:
            raise Unreadable(f"{base.s} has no member of {size} bytes at 0x{off:X}")
        return got

    def variable(self, addr, size):
        for a in (addr, ):
            v = self.r.at.get(a)
            row = VARS.get(a)
            if row:
                return row
        for at, (name, node, room) in VARS.items():
            if at <= addr < at + room:
                got = self.member(node, addr - at, size, False, name, ".")
                if got:
                    return got.s, got.t, size
        raise Unreadable(f"nothing known at 0x{addr:X}")

    # -- calls

    def call(self, addr):
        f = self.r.by_addr.get(addr)
        if f is None:
            raise Unreadable(f"calls {self.r.name(addr)}")
        d = demangle.demangle(f["name"])
        proto = FUNCS.get(addr)
        if proto is None or d is None:
            raise Unreadable(f"calls {f['name']}")
        ret, params, unit = proto
        n, nf, args, obj = 4, 12, [], None
        if unit.strip(ret)[0] == "record" and unit.strip(ret)[1].size > 8:
            raise Unreadable(f"{f['name']} returns a structure")
        for name, node, *_ in params:
            if self.__class__.is_float(unit, node):
                v = self.F.get(nf)
                nf += 1
            else:
                v = self.R.get(n)
                n += 1
            if v is None:
                raise Unreadable(f"an argument of {f['name']} isn't known")
            v = self.address(v) if v.t and v.t[0] == "element" else v
            if name == "this":
                obj = v
            elif unit.strip(node)[0] == "reference":
                args.append(v.s[1:] if v.s.startswith("&") else f"*{par(v, UNARY)}")
            else:
                args.append(v.s)
        name = d.method or d.cls
        if d.kind in ("constructor", "destructor") or name.startswith("operator"):
            raise Unreadable(f"calls {f['name']}")
        if obj is not None:
            if obj.s != "this":
                name = (obj.s[1:] + "." if obj.s.startswith("&") else par(obj, POST) + "->") + name
        elif d.cls and d.cls != self.cls:
            name = f"{d.cls}::{name}"
        text = f"{name}({', '.join(args)})"
        for k in list(range(1, 16)) + [24, 25]:
            self.R.pop(k, None)
        self.F.clear()
        kind = self.ty.strip(ret)
        node = translate(self.ty, unit, ret)
        e = E(text, POST, node)
        if unit.strip(ret)[0] == "reference":
            e = E("&" + text, UNARY, ("ptr", node[1]) if node else None)
        self.R[2] = self.F[0] = e
        self.pending = text
        self.out.append(text + ";")

    @staticmethod
    def is_float(ty, node):
        return ty.decl(node).split(" ")[-1] in ("float", "MgcReal") and ty.strip(node)[0] not in ("ptr", "reference")

    # -- instructions

    def step(self, w):
        op, rs, rt, rd, sa, fn = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31, w >> 6 & 31, w & 63
        imm = (w & 0xFFFF) - (0x10000 if w & 0x8000 else 0)
        R, F = self.R, self.F
        if w == 0:
            return
        if op == 15:
            R[rt] = E(f"0x{(w & 0xFFFF) << 16:X}", POST, ("lui", (w & 0xFFFF) << 16))
        elif op == 13 and R.get(rs) and R[rs].t and R[rs].t[0] == "lui":
            v = R[rs].t[1] | (w & 0xFFFF)
            R[rt] = E(f"0x{v:X}", POST, ("lui", v))
        elif op == 13 and rs == 0:
            R[rt] = E(str(w & 0xFFFF), POST, None)
        elif op in (9, 25) and rs == 29:
            return
        elif op == 9 and rs == 0:
            R[rt] = E(str(imm), POST, None)
        elif op == 9 and rs == 28 or op == 9 and R.get(rs) and R[rs].t and R[rs].t[0] == "lui":
            addr = (self.r.gp if rs == 28 else R[rs].t[1]) + imm
            name, node, _room = self.variable(addr, 0)
            R[rt] = E(name, POST, node) if self.ty.strip(node)[0] == "array" else E("&" + name, UNARY, ("ptr", node))
        elif op == 9:
            b = self.get(rs)
            if b.t and self.ty.strip(b.t)[0] == "ptr" and self.ty.strip(self.ty.strip(b.t)[1])[0] == "record":
                got = self.place(b, imm, 0, False)
                R[rt] = got if self.ty.strip(got.t)[0] == "array" else E("&" + got.s, UNARY, ("ptr", got.t))
            else:
                R[rt] = E(f"{par(b, 12)} {'-' if imm < 0 else '+'} {abs(imm)}", 12, b.t)
        elif op in (32, 33, 35, 36, 37, 55, 49):
            size = {32: 1, 36: 1, 33: 2, 37: 2, 35: 4, 49: 4, 55: 8}[op]
            if rs == 29:
                if op == 55 and rt == 31 or op == 49 or op == 55:
                    return
                raise Unreadable("the stack")
            v = self.fixed(rs, imm, size) or self.place(R.get(rs), imm, size, op == 49)
            (F if op == 49 else R)[rt] = v
        elif op in (40, 41, 43, 57, 63):
            size = {40: 1, 41: 2, 43: 4, 57: 4, 63: 8}[op]
            if rs == 29:
                return
            v = (F if op == 57 else R).get(rt)
            if v is None:
                raise Unreadable("stores an unknown value")
            if self.by_value and R.get(rs) and R[rs].s == "$result":
                self.result[imm] = "0.0f" if rt == 0 and op == 43 else v.s
                return
            to = self.fixed(rs, imm, size) or self.place(R.get(rs), imm, size, op == 57)
            s = v.s
            if op == 43 and rt == 0 and self.is_float(self.ty, to.t):
                s = "0.0f"
            elif rt == 0 and self.ty.strip(to.t)[0] == "ptr":
                s = "NULL"
            m = re.match(re.escape(to.s) + r" ([-+*/&|^]) (.*)$", s)
            self.out.append(f"{to.s} {m[1]}= {m[2]};" if m else f"{to.s} = {s};")
        elif op in (31, 30):                                # sq, lq of a saved register
            if rs != 29:
                raise Unreadable("a quadword")
        elif op == 0 and fn in (33, 45, 37) and rt == 0:
            R[rd] = self.get(rs)
        elif op == 0 and fn in (33, 45) and rs == 0:
            R[rd] = self.get(rt)
        elif op == 0 and fn == 33 and (self.scaled(rs) or self.scaled(rt)):
            a, b = (rt, rs) if self.scaled(rs) else (rs, rt)
            R[rd] = E("?", POST, ("element", self.get(a), *self.scaled(b)))
        elif op == 0 and fn == 24 and rd and R.get(rt) and re.fullmatch(r"\d+", R[rt].s):
            R[rd] = E(f"{par(self.get(rs), 13)} * {R[rt].s}", 13, ("scaled", par(self.get(rs), 0), int(R[rt].s)))
        elif op == 0 and fn == 60:                          # dsll32 in front of dsra32: nothing in 32 bits
            R[rd] = self.get(rt)
        elif op == 0 and fn in (62, 63):
            R[rd] = self.get(rt)
        elif op == 0 and fn in (33, 35, 36, 37, 38):
            o = {33: "+", 35: "-", 36: "&", 37: "|", 38: "^"}[fn]
            a, b = self.get(rs), self.get(rt)
            if fn == 33 and b.t and self.ty.strip(b.t)[0] == "ptr":
                a, b = b, a
            R[rd] = E(f"{par(a, 12)} {o} {par(b, 13)}", 12 if o in "+-" else 7, a.t)
        elif op == 0 and fn == 39 and 0 in (rs, rt):
            R[rd] = E("~" + par(self.get(rs or rt), UNARY), UNARY, None)
        elif op in (26, 27) and self.by_value:              # ldl, ldr: a vector copied as it is
            if op == 27:
                self.copied.append(self.place(R.get(rs), imm, 0, False).s if not self.copied else None)
        elif op in (44, 45) and self.by_value and R.get(rs) and R[rs].s == "$result":
            return
        elif op == 0 and fn == 43 and rs == 0:
            a = self.get(rt)
            t = self.ty.strip(a.t)[0] if a.t else ""
            R[rd] = E(re.sub(r"^\((.*)\) \^ (.*)$|^(.*) \^ (.*)$", lambda m: f"{m[1] or m[3]} != {m[2] or m[4]}", a.s) if " ^ " in a.s else f"{par(a, 10)} != {'NULL' if t == 'ptr' else 0}", 9, None)
        elif op == 0 and fn in (42, 43):
            R[rd] = E(f"{par(self.get(rs), 11)} < {par(self.get(rt), 11)}", 10, None)
        elif op == 0 and fn in (0, 2, 3):
            a = self.get(rt)
            R[rd] = E(f"{par(a, 13)} {'*' if fn == 0 else '>>'} {1 << sa if fn == 0 else sa}", 13 if fn == 0 else 11, ("scaled", a.s, 1 << sa) if fn == 0 else a.t)
        elif op == 11 and imm == 1:
            a = self.get(rs)
            R[rt] = E(a.s.replace(" ^ ", " == "), 9, None) if " ^ " in a.s and a.prec == 7 else E("!" + par(a, UNARY), UNARY, None)
        elif op in (10, 11):
            R[rt] = E(f"{par(self.get(rs), 11)} < {imm}", 10, None)
        elif op == 14 and imm == 1 and self.get(rs).prec in (9, 10):
            s = self.get(rs).s
            turned = {" < ": " >= ", " == ": " != ", " != ": " == "}
            o = next(x for x in turned if x in s)
            R[rt] = E(s.replace(o, turned[o]), 9, None)
        elif op in (12, 13, 14):
            R[rt] = E(f"{par(self.get(rs), 7)} {'&|^'[op - 12]} {w & 0xFFFF}", 7, None)
        elif op == 17 and rs == 4:                          # mtc1
            v = self.get(rt)
            if v.t and v.t[0] == "lui":
                F[rd] = E(number(v.t[1]), POST, None)
            elif rt == 0:
                F[rd] = E("0.0f", POST, None)
            else:
                F[rd] = v._replace(t=None)
        elif op == 17 and rs == 0:
            R[rt] = self.fget(rd)
        elif op == 17 and rs == 16 and fn in FLOAT:
            a, b = self.fget(rd), self.fget(rt)
            p = 12 if fn < 2 else 13
            F[sa] = E(f"{par(a, p)} {FLOAT[fn]} {par(b, p + 1)}", p, a.t)
        elif op == 17 and rs == 16 and fn == 6:
            F[sa] = self.fget(rd)
        elif op == 17 and rs == 16 and fn == 7:
            F[sa] = E("-" + par(self.fget(rd), UNARY), UNARY, None)
        elif op == 17 and rs == 16 and fn == 36:
            F[sa] = E("(int) " + par(self.fget(rd), UNARY), UNARY, None)
        elif op == 17 and rs == 20 and fn == 32:
            F[sa] = self.fget(rd)
        else:
            raise Unreadable(f"the instruction 0x{w:08X}")

    def scaled(self, r):
        e = self.R.get(r)
        return e.t[1:] if e and e.t and e.t[0] == "scaled" else None

    def address(self, e):
        """&array[k], for the address of an element that was worked out with an index"""
        _word, base, k, step = e.t
        t = self.ty.strip(base.t) if base.t else ("",)
        if t[0] == "array":
            return E(f"&{par(base, POST)}[{k}]", UNARY, ("ptr", t[2]))
        if t[0] == "ptr" and (self.ty.bits(t[1]) or 0) // 8 == step:
            return E(f"&{par(base, POST)}[{k}]", UNARY, base.t)
        self.index = k, step
        try:
            got = self.place(base, 0, 0, False)
            if self.index is None:
                return E("&" + got.s, UNARY, ("ptr", got.t))
        finally:
            self.index = None
        raise Unreadable("the address of an unknown element")

    def fixed(self, rs, imm, size):
        b = self.R.get(rs)
        if rs == 28 or b and b.t and b.t[0] == "lui":
            name, node, _room = self.variable((self.r.gp if rs == 28 else b.t[1]) + imm, size)
            return E(name, POST, node)
        return None

    def get(self, r):
        if self.R.get(r) is None:
            raise Unreadable("an unknown value")
        return self.R[r]

    def fget(self, r):
        if self.F.get(r) is None:
            raise Unreadable("an unknown value")
        return self.F[r]

    def run(self):
        words = struct.unpack(f"<{self.f.size // 4}I", self.r.elf.read(self.f.addr, self.f.size // 4 * 4))
        i, self.pending = 0, None
        while i < len(words):
            w = words[i]
            op = w >> 26
            if w == 0x03E00008:                              # jr ra
                if i + 1 < len(words):
                    self.step(words[i + 1])
                out = self.done()                            # a call whose result is used further on isn't a statement of its own
                return [line for i, line in enumerate(out) if not (line.endswith(");") and any(line[:-1] in later for later in out[i + 1:]))]
            if op == 3:
                self.step(words[i + 1])
                self.call((w & 0x3FFFFFF) << 2)
                i += 2
                continue
            if op in (1, 2, 4, 5, 6, 7, 20, 21, 22, 23) or op == 0 and w & 63 in (8, 9) or op == 17 and w >> 21 & 31 == 8:
                raise Unreadable("a jump" if op else "a call through a pointer")
            self.step(w)
            i += 1
        raise Unreadable("no end")

    def joined(self):
        """a.x = b.x; a.y = b.y; ... of a whole vector as a = b"""
        out, i = [], 0
        while i < len(self.out):
            for parts in ("xyzw", "xyz"):
                run = [re.fullmatch(r"(.*)\.(\w) = (.*)\.(\w);", x) for x in self.out[i:i + len(parts)]]
                if len(run) == len(parts) and all(m and m[2] == m[4] == c and m[1] == run[0][1] and m[3] == run[0][3] for m, c in zip(run, parts)):
                    out.append(f"{run[0][1]} = {run[0][3]};")
                    i += len(parts)
                    break
            else:
                out.append(self.out[i])
                i += 1
        self.out = out

    def done(self):
        self.joined()
        ret = self.ty.strip(self.f.ret)
        if self.by_value:
            if self.copied and not self.result:
                return self.out + [f"return {self.copied[0]};"]
            parts, name = [self.result.get(k) for k in (0, 4, 8, 12)], self.ty.decl(self.f.ret).strip()
            if name not in ("Vec3", "Vec4") or None in parts:
                raise Unreadable("returns a structure")
            stem = parts[0][:-2] if parts[0].endswith(".x") else parts[0][:-1] if parts[0] in ("x",) else None
            if stem is not None and all(p == f"{stem}.{c}" for p, c in zip(parts, "xyz")) and parts[3] in ("1.0f", f"{stem}.w", f"{stem}.fuckwad"):
                return self.out + [f"return {stem};"]
            return self.out + [f"return {name}({', '.join(parts[:3] if name == 'Vec3' or parts[3] == '1.0f' else parts)});"]
        if ret[0] == "void" or self.ty.decl(self.f.ret).strip() == "void":
            return self.out
        v = (self.F.get(0) if self.is_float(self.ty, self.f.ret) else self.R.get(2))
        if v is None:
            raise Unreadable("returns an unknown value")
        s = v.s
        if v.t and v.t[0] == "element":                      # the address of an element
            v = self.address(v)
            s = v.s
        if s == "this" and ret[0] == "ptr" and self.ty.strip(ret[1])[0] != "record":              # char *get_name() { return m_name; }
            got = self.member(self.this[1], 0, 1, False, "", "")
            s = re.sub(r"\[0\]$", "", got.s) if got else s
        if ret[0] == "reference":
            array = v.t and self.ty.strip(v.t)[0] == "array"
            s = s[1:] if s.startswith("&") else s if array else "*" + par(v, UNARY)
        if ret[0] == "ptr" and s == "0":
            s = "NULL"
        if self.ty.decl(self.f.ret).strip() == "bool":
            s = {"0": "false", "1": "true"}.get(s, s)
        if self.is_float(self.ty, self.f.ret) and re.fullmatch(r"-?\d+", s):
            s += ".0f"
        if self.out and self.out[-1] == s.lstrip("&") + ";":
            self.out.pop()
        return self.out + [f"return {s};"]


def translate(ty, unit, node):
    """A type of another file as this one knows it: by its name"""
    try:
        return find_type(ty, unit.decl(node))
    except Exception:
        return None


def find_type(ty, text):
    text = text.replace("const ", "").strip()
    stars = 0
    while text.endswith(("*", "&")):
        stars, text = stars + 1, text[:-1].strip()
    for n, (_kind, name) in ((n, v) for n, v in ty.name.items()):
        if name == text:
            node = ("ref", n)
            for _ in range(stars):
                node = ("ptr", node)
            return node
    return None


VARS, FUNCS = {}, {}


def main():
    args, most = [], 14
    it = iter(sys.argv[1:])
    for a in it:
        if a == "-n":
            most = int(next(it))
        else:
            args.append(a)
    if not args:
        raise SystemExit(__doc__)
    retail = compare.Retail()
    retail.by_addr = {int(f["address"], 16): f for f in retail.funcs}
    rows, want = [], {}
    for f in retail.funcs:
        plain = re.sub(r"\(.*", "", f["prototype"]).split(" ")[-1].lstrip("*&")
        for a in args:
            if a in (f["name"], plain) or a.endswith(".h") and f["header"].endswith("/" + a.split("/")[-1]) or a.endswith((".cpp", ".c")) and f["file"].endswith("/" + a.split("/")[-1]) and not f["header"]:
                if f["kind"] != "made by the compiler":
                    want.setdefault(f["name"], f)
    units = list(stabs.units(retail.elf))
    where = {n: a for a, _s, n, fn, _g in retail.elf.symbols() if not fn}
    sizes = {a: s for a, s, _n, fn, _g in retail.elf.symbols() if not fn}
    for _src, _adr, ty, _o, funcs, glob in units:
        for f in funcs:
            FUNCS.setdefault(f.addr, (f.ret, f.params, ty))
    left = collections.Counter()
    by_addr = {int(f["address"], 16): f for f in want.values()}
    bad = []
    for src, _adr, ty, _o, funcs, glob in units:
        mine = [f for f in funcs if f.addr in by_addr]
        if not mine:
            continue
        VARS.clear()
        for _s2, _a2, ty2, _o2, _f2, glob2 in units:
            for n, node, scope, value in glob2:
                addr = value if scope else where.get(n)
                if addr and "$" not in n:
                    t = node if ty2 is ty else translate(ty, ty2, node)
                    if t:
                        VARS.setdefault(addr, (n, t, sizes.get(addr, 4) or 4))
        for f in mine:
            row = by_addr[f.addr]
            if f.size // 4 > most and args[0] not in (f.name,):
                bad.append((f.name, f"{f.size // 4} instructions"))
                continue
            try:
                body = Code(retail, ty, f, row).run()
            except (Unreadable, KeyError, IndexError, TypeError, AttributeError) as e:
                bad.append((f.name, f"{f.size // 4} instructions: {e}"))
                continue
            inline = "inline " if row["header"] else ""
            first = f.lines[0][1] if f.lines else 0
            rows.append((row["header"] or src, first, f"{inline}{row['prototype']}\n{{\n" + "".join(f"    {s}\n" for s in body) + "}\n"))
    here = None
    for h, line, text in sorted(rows):
        if h != here:
            print(f"// ---------------------------------------------------------------- {h}\n")
        here = h
        print(text)
    for n, why in bad:
        print(f"// not read: {n}: {why}")


if __name__ == "__main__":
    main()
