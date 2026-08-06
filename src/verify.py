#!/usr/bin/env python3
"""
verify.py -- check the reconstructed sources against the Ghidra disassembly.

Needs a dump of the Ghidra database in the working directory.  With the
GhidraMCP HTTP server running (default 127.0.0.1:8089), regenerate it with:

    H=http://127.0.0.1:8089
    curl -s "$H/list_functions?limit=500" > funcs.txt
    curl -s "$H/list_strings?limit=3000"  > strings.txt
    mkdir -p dec asm
    while read -r line; do
        n="${line%% at *}"; a="${line##* at }"
        curl -s "$H/decompile_function?address=0x$a"           > "dec/${a}_${n}.c"
        curl -s "$H/disassemble_function?address=0x$a&limit=4000" > "asm/${a}_${n}.s"
    done < funcs.txt

Then run this script from that directory.  It performs eight checks; see the
Verification section of README.md for what each one covers and for the known
false positives in check F.
"""

import glob, os, re, sys, json, urllib.request

SRC = "/Users/sarnau/GitHub/Atari ST VT100 Module"

# ---- Ghidra function table -------------------------------------------------
addr2name, name2addr = {}, {}
for line in open("funcs.txt"):
    if " at " not in line: continue
    n, a = line.rsplit(" at ", 1)
    a = a.strip().lower()
    addr2name[a] = n.strip()
    name2addr.setdefault(n.strip(), a)

# Functions outside the cartridge (ROM entry points) -- no source expected.
EXTERNAL = {"Linea_Initialization", "Linea_TextBlt"}

# Ghidra name -> name used in the reconstruction (documented renames).
RENAME = {
    "VT52_send_esc_p_reverse_video@00fa0704": "VT52_send_esc_q_normal_video",
    "v_clswk@00fa6824": "v_clsvwk",
}

# ---- read the reconstruction ----------------------------------------------
csrc, asrc = {}, {}
for f in glob.glob(SRC + "/src/*.c"):
    csrc[os.path.basename(f)] = open(f).read()
for f in glob.glob(SRC + "/src/*.s"):
    asrc[os.path.basename(f)] = open(f).read()

def strip_c(s):
    return re.sub(r"/\*.*?\*/", " ", s, flags=re.S)

def blank_literals(s):
    """Replace the contents of string and char literals with spaces so that
    brace counting cannot be thrown off by a '}' inside one."""
    out, i, n = [], 0, len(s)
    while i < n:
        c = s[i]
        if c in "\"'":
            q = c; out.append(c); i += 1
            while i < n and s[i] != q:
                if s[i] == "\\":
                    out.append(" "); i += 1
                if i < n:
                    out.append(" "); i += 1
            if i < n: out.append(q); i += 1
        else:
            out.append(c); i += 1
    return "".join(out)

def strip_asm(s):
    return "\n".join(re.sub(r"(^\*.*$)|(;.*$)", "", l) for l in s.split("\n"))

allc = "".join(strip_c(v) for v in csrc.values())
alla = "".join(strip_asm(v) for v in asrc.values())
allsrc = allc + "\n" + alla

# where each reconstructed function is defined
defined = {}
for fn, txt in csrc.items():
    t = strip_c(txt)
    for m in re.finditer(r"^(?:static\s*\n)?(?:[A-Za-z_][\w \t\*]*?\n)?([A-Za-z_]\w*)\s*\(", t, re.M):
        defined.setdefault(m.group(1), set()).add(fn)
for fn, txt in asrc.items():
    t = strip_asm(txt)
    for m in re.finditer(r"^([A-Za-z_]\w*):", t, re.M):
        defined.setdefault(m.group(1), set()).add(fn)

print("=" * 72)
print("A.  FUNCTION COVERAGE")
print("=" * 72)
missing = []
for a, n in sorted(addr2name.items(), key=lambda kv: kv[0]):
    want = RENAME.get(f"{n}@{a}", n)
    if want in EXTERNAL:
        continue
    if want not in defined:
        missing.append((a, n, want))
if missing:
    for a, n, w in missing:
        print(f"  MISSING  {a}  {n}" + ("" if n == w else f"  (as {w})"))
else:
    print(f"  all {len(addr2name)-len(EXTERNAL)} cartridge functions have a definition")
print()

print("=" * 72)
print("B.  STRING LITERALS")
print("=" * 72)

rom = open("/Users/sarnau/GitHub/Atari ST VT100 Module/VT100.bin", "rb").read()
BASE = 0xFA0000

# Take every NUL-terminated printable run of length >= 2 out of the string area.
strings = []
for line in open("strings.txt"):
    m = re.match(r"([0-9a-f]{8}): \"(.*)\"\s*$", line.strip())
    if m:
        strings.append((int(m.group(1), 16), m.group(2)))

# Ghidra renders the escapes; rebuild the literal from the ROM instead.
def rom_string(addr):
    off = addr - BASE
    end = rom.index(b"\x00", off)
    return rom[off:end]

# Every literal that appears in the reconstruction, decoded back to bytes.
def c_literals(text):
    out = []
    for m in re.finditer(r'"((?:\\.|[^"\\])*)"', text):
        s = m.group(1)
        b = bytearray()
        i = 0
        while i < len(s):
            if s[i] == "\\":
                c = s[i + 1]
                if c == "0" and i + 3 < len(s) and s[i+2:i+4].isdigit() is False:
                    b.append(0); i += 2; continue
                if c.isdigit():
                    j = i + 1
                    while j < len(s) and j < i + 4 and s[j] in "01234567": j += 1
                    b.append(int(s[i+1:j], 8)); i = j; continue
                b.append({"n":10,"r":13,"t":9,"\\":92,'"':34,"'":39,"e":27}.get(c, ord(c)))
                i += 2
            else:
                b.append(ord(s[i])); i += 1
        out.append(bytes(b))
    return out

have = set(c_literals(allc))
# assembler dc.b "..." strings too
for m in re.finditer(r'dc\.b\s+"([^"]*)"', alla):
    have.add(m.group(1).encode())

# some literals are built by concatenation in the ROM's data area only
IGNORE_ADDR = set()
notfound = []
seen = set()
for addr, _ in strings:
    lit = rom_string(addr)
    if len(lit) < 2 or lit in seen:
        continue
    seen.add(lit)
    if lit in have:
        continue
    # allow a reconstruction literal that contains this one (e.g. "\r\n" appended)
    if any(lit in h for h in have):
        continue
    notfound.append((addr, lit))

print(f"  {len(seen)} distinct ROM strings, {len(seen)-len(notfound)} found in the reconstruction")
for addr, lit in notfound:
    print(f"  NOT FOUND  {addr:06x}  {lit!r}")
print()

print("=" * 72)
print("C.  CALL GRAPH")
print("=" * 72)

# ---- callees according to the disassembly ---------------------------------
rom_calls = {}
for f in glob.glob("asm/*.s"):
    base = os.path.basename(f)[:-2]
    a, n = base.split("_", 1)
    callees = set()
    for line in open(f):
        for m in re.finditer(r"\b(?:jsr|bsr\.[bwsl]?|bsr)\s+(?:0x)?([0-9a-f]{8})", line):
            t = m.group(1).lower()
            if t in addr2name and t != a:
                callees.add(RENAME.get(f"{addr2name[t]}@{t}", addr2name[t]))
    rom_calls[RENAME.get(f"{n}@{a}", n)] = callees

# ---- callees according to the reconstruction ------------------------------
def c_body(text, name):
    t = strip_c(text)
    m = re.search(r"^(?:static\s*\n)?(?:[A-Za-z_][\w \t\*]*?\n)?" + re.escape(name) + r"\s*\(", t, re.M)
    if not m: return None
    tb = blank_literals(t)
    i = tb.find("{", m.end())
    if i < 0: return None
    d, j = 0, i
    while j < len(tb):
        if tb[j] == "{": d += 1
        elif tb[j] == "}":
            d -= 1
            if d == 0: return t[i:j+1]
        j += 1
    return t[i:]

def asm_body(text, name):
    t = strip_asm(text)
    m = re.search(r"^" + re.escape(name) + r":", t, re.M)
    if not m: return None
    rest = t[m.end():]
    nxt = re.search(r"^[A-Za-z_]\w*:", rest, re.M)
    return rest[:nxt.start()] if nxt else rest

def body_of(name):
    for fn, txt in csrc.items():
        b = c_body(txt, name)
        if b is not None: return b
    for fn, txt in asrc.items():
        b = asm_body(txt, name)
        if b is not None: return b
    return None

known = set(defined)

# Functions the reconstruction factored out; fold their callees into the caller.
FACTORED = {
    "VT100_Parser": ["VT100_reverse_index"],
    "terminal_keyboard_loop": ["send_cursor_key", "send_return"],
}
# Deliberate deviations, with the reason.
EXPECTED = {
    ("main", "v_clswk"): "v_clsvwk/v_clswk pair: both are called",
}

problems = 0
for name, want in sorted(rom_calls.items()):
    if name in EXTERNAL: continue
    b = body_of(name)
    if b is None:
        print(f"  ?? no body found for {name}"); problems += 1; continue
    for extra in FACTORED.get(name, []):
        eb = body_of(extra)
        if eb: b += eb
    got = {k for k in known if re.search(r"\b" + re.escape(k) + r"\b", b)}
    got.discard(name)
    for extra in FACTORED.get(name, []):
        got.discard(extra)
    miss = want - got
    if miss:
        print(f"  {name}: missing calls to {sorted(miss)}")
        problems += 1

print(f"\n  {len(rom_calls)} functions compared, {problems} with missing callees")

print()
print("=" * 72)
print("D.  SPURIOUS CALLS  (in the reconstruction, not in the ROM)")
print("=" * 72)

# Names that are macros / data / types in the reconstruction, not calls.
NOTCALL = set(EXTERNAL) | {
    "main", "sub_open_vwk",            # reached from asm / indirectly
}
# Indirect calls the ROM makes through vt100_callback_ptr: the parser installs
# the address, so a textual reference is expected but there is no jsr.
CALLBACKS = {
    "VT52_send_esc_A_cursor_up", "VT52_send_esc_B_cursor_down",
    "VT52_send_esc_C_cursor_right", "VT52_send_esc_D_cursor_left",
    "VT100_Erase_J", "VT100_Erase_K", "VT100_SetModes", "VT100_ResetModes",
    "VT100_Character_Attributes", "VT100_Reports", "VT100_Programmable_LEDs",
    "RS232_Busy_IRQ", "rcvrint", "txrint",
    "PATCHED_VBL_IRQ", "PATCHED_GEMDOS_TRAP", "PATCH_NEW_PEXEC",
    "app_launcher_app", "CA_RUN", "CA_INIT",
}
FACTORED_NAMES = {"VT100_reverse_index", "send_cursor_key", "send_return"}

spurious = 0
for name, want in sorted(rom_calls.items()):
    if name in EXTERNAL: continue
    b = body_of(name)
    if b is None: continue
    for extra in FACTORED.get(name, []):
        eb = body_of(extra)
        if eb: b += eb
    got = {k for k in known if re.search(r"\b" + re.escape(k) + r"\b", b)}
    got -= {name} | NOTCALL | CALLBACKS | FACTORED_NAMES | set(FACTORED.get(name, []))
    extra = got - want
    if extra:
        print(f"  {name}: reconstruction also calls {sorted(extra)}")
        spurious += 1
print(f"\n  {spurious} functions with calls the ROM does not make")

print()
print("=" * 72)
print("E.  GEMDOS / BIOS / XBIOS OPCODES PER FUNCTION")
print("=" * 72)

def traps(text):
    out = set()
    for fn in ("gemdos", "bios", "xbios", "xbios_from_IRQ"):
        for m in re.finditer(r"\b" + fn + r"\s*\(\s*(0x[0-9a-fA-F]+|\d+)", text):
            out.add((fn.replace("_from_IRQ", ""), int(m.group(1), 0)))
    return out

bad = 0
for f in sorted(glob.glob("dec/*.c")):
    base = os.path.basename(f)[:-2]
    a, n = base.split("_", 1)
    name = RENAME.get(f"{n}@{a}", n)
    if name in EXTERNAL: continue
    want = traps(open(f).read())
    if not want: continue
    b = body_of(name)
    if b is None: continue
    for extra in FACTORED.get(name, []):
        eb = body_of(extra)
        if eb: b += eb
    got = traps(b)
    miss, plus = want - got, got - want
    if miss or plus:
        print(f"  {name}:")
        if miss: print(f"        ROM only: {sorted(miss)}")
        if plus: print(f"        src only: {sorted(plus)}")
        bad += 1
print(f"\n  {bad} functions with a trap opcode mismatch")

print()
print("=" * 72)
print("F.  NUMERIC CONSTANTS PER FUNCTION")
print("=" * 72)

# #define NAME <integer>  from the headers and the sources
DEFS = {}
# NAME equ <value> from the assembler sources and includes
for f in glob.glob(SRC + "/include/*.i") + glob.glob(SRC + "/src/*.s"):
    for m in re.finditer(r"^(\w+)\s+equ\s+\$?([0-9A-Fa-f]+|\d+)\s*(?:;|$)", open(f).read(), re.M):
        try:
            DEFS[m.group(1)] = int(m.group(2), 16 if "$" in m.group(0) else 10)
        except ValueError:
            pass
for f in glob.glob(SRC + "/include/*.h") + glob.glob(SRC + "/src/*.c"):
    for m in re.finditer(r"^#define\s+(\w+)\s+\(?(-?(?:0x[0-9A-Fa-f]+|\d+))[UL]*\)?\s*(?:/\*|$)",
                         open(f).read(), re.M):
        DEFS[m.group(1)] = int(m.group(2), 0)

def consts(text, expand):
    vals = set()
    t = text
    if expand:
        for name, v in DEFS.items():
            if re.search(r"\b" + name + r"\b", t):
                vals.add(v)
    for m in re.finditer(r"0x([0-9A-Fa-f]+)|\$([0-9A-Fa-f]+)|%([01]+)|(?<![\w.$%])(\d+)(?![\w.])", t):
        if m.group(1):   v = int(m.group(1), 16)
        elif m.group(2): v = int(m.group(2), 16)
        elif m.group(3): v = int(m.group(3), 2)
        else:            v = int(m.group(4))
        vals.add(v)
        if expand:
            # a mask written in the source as its complement (~0x02) matches
            # the ROM's literal form (0xfd)
            vals.add((~v) & 0xFF)
            vals.add((~v) & 0xFFFF)
    for m in re.finditer(r"'(\\?.)'", t):
        c = m.group(1)
        vals.add({"n":10,"r":13,"t":9,"0":0,"e":27,"a":7,"b":8,"f":12,"v":11}.get(c[1], ord(c[1])) if c.startswith("\\") else ord(c))
    # escapes inside string literals count as constants too
    for m in re.finditer(r"\\(\d{1,3})", t):
        vals.add(int(m.group(1), 8))
    return {v for v in vals if 1 < v < 0xC00000}

bad = 0
for f in sorted(glob.glob("dec/*.c")):
    base = os.path.basename(f)[:-2]
    a, n = base.split("_", 1)
    name = RENAME.get(f"{n}@{a}", n)
    if name in EXTERNAL: continue
    dec = strip_c(open(f).read())          # comments carry stray digits
    dec = re.sub(r"//.*", " ", dec)
    # Ghidra models the unrolled loops and the skewed stack writes with
    # synthetic indices; those are not constants in the source.
    dec = re.sub(r"CONCAT\d+", " ", dec)
    dec = re.sub(r"SUB\d+", " ", dec)
    dec = re.sub(r"p_cmdlin\[[^\]]*\]", " ", dec)
    # drop Ghidra's own noise: variable names like uVar3, addresses, casts
    dec = re.sub(r"\b(?:local|uVar|sVar|iVar|lVar|piVar|plVar|pcVar|bVar|pPVar|pVar|undefined|extraout)\w*", " ", dec)
    dec = re.sub(r"\b00[0-9a-f]{6}\b", " ", dec)
    dec = re.sub(r"->field\d+_0x[0-9a-f]+", " ", dec)
    dec = re.sub(r"switch\s*\([^)]*\[[^\]]*\]\)", " ", dec)   # jump-table index
    dec = re.sub(r"= 0x[0-9a-f]+;\s*\n\s*plVar\d* =", "=", dec) # table walk setup
    want = consts(dec, expand=False)
    b = body_of(name)
    if b is None: continue
    for extra in FACTORED.get(name, []):
        eb = body_of(extra)
        if eb: b += eb
    got = consts(b, expand=True)
    miss = want - got
    if miss:
        print(f"  {name}: in ROM decompile only -> {sorted(hex(v) for v in miss)}")
        bad += 1
print(f"\n  {bad} functions with constants not found in the reconstruction")

print()
print("=" * 72)
print("G.  DISPATCH TABLE CASE COVERAGE")
print("=" * 72)

def rom_longs(addr, n):
    off = addr - BASE
    return [int.from_bytes(rom[off+i*4:off+i*4+4], "big") for i in range(n)]

TABLES = [
    ("control codes",   0xFA7462, 12, "VT100_Parser",              "char"),
    ("ESC x",           0xFA74C2, 16, "VT100_Parser",              "char"),
    ("ESC ( x",         0xFA758A,  6, "VT100_Parser",              "char"),
    ("ESC ) x",         0xFA755A,  6, "VT100_Parser",              "char"),
    ("CSI final",       0xFA75BA, 19, "VT100_Parser",              "char"),
    ("SET-UP A keys",   0xFA766A, 19, "setup_mode_a_tabs",         "scan"),
    ("SET-UP B keys",   0xFA7792, 20, "setup_mode_b_flags",        "scan"),
    ("SET-UP C keys",   0xFA78C2, 10, "setup_mode_c_function_keys","scan"),
]

def case_values(body):
    """Every value reachable as a case label, with #defines and simple
    NAME+n arithmetic expanded."""
    vals = set()
    for m in re.finditer(r"case\s+([^:]+):", body):
        e = m.group(1).strip()
        e2 = re.sub(r"\b([A-Za-z_]\w*)\b", lambda k: str(DEFS.get(k.group(1), "None")), e)
        e2 = re.sub(r"'(\\?.)'", lambda k: str(
            {"n":10,"r":13,"t":9,"0":0,"e":27,"a":7,"b":8,"f":12,"v":11}.get(k.group(1)[1], ord(k.group(1)[1]))
            if k.group(1).startswith("\\") else ord(k.group(1))), e)
        e2 = re.sub(r"\b([A-Za-z_]\w*)\b", lambda k: str(DEFS.get(k.group(1), "None")), e2)
        try:
            v = eval(e2, {"__builtins__": {}}, {})
            if isinstance(v, int): vals.add(v)
        except Exception:
            pass
    return vals

bad = 0
for label, addr, cnt, fname, kind in TABLES:
    values  = rom_longs(addr, cnt)
    targets = rom_longs(addr + cnt * 4, cnt)
    body = body_of(fname) or ""
    for extra in FACTORED.get(fname, []):
        eb = body_of(extra)
        if eb: body += eb
    have = case_values(body)

    # the final entry is the no-match default, not a real case value
    real = [(v, t) for v, t in list(zip(values, targets))[:-1]]
    miss = [v for v, t in real if v not in have]
    dup  = [v for v, t in real if values.count(v) > 1]
    status = "ok" if not miss else "MISSING " + ", ".join(
        (repr(chr(v)) if 32 <= v < 127 else hex(v)) for v in miss)
    print(f"  {label:<16} {cnt-1:2d} cases in {fname:<28} {status}")
    if miss: bad += 1

    # the default target must be the last jump-table entry
    if len(set(targets)) < 2:
        print(f"      (warning: degenerate table)")
print(f"\n  {bad} tables with unhandled cases")

print()
print("=" * 72)
print("H.  CASE GROUPING  (values sharing one ROM handler)")
print("=" * 72)

def case_groups(body):
    """Runs of consecutive case labels with no statement between them."""
    groups, cur = [], []
    for m in re.finditer(r"(case\s+[^:]+:|\bdefault:)|(\S)", body):
        if m.group(1):
            if m.group(1).startswith("case"):
                cur.append(m.group(1)[4:-1].strip())
            else:
                if cur: groups.append(cur); cur = []
        elif cur is not None and m.group(2) and not m.group(2).isspace():
            if cur: groups.append(cur); cur = []
    if cur: groups.append(cur)
    return groups

def val_of(e):
    e2 = re.sub(r"'(\\?.)'", lambda k: str(
        {"n":10,"r":13,"t":9,"0":0,"e":27,"a":7,"b":8,"f":12,"v":11}.get(k.group(1)[1], ord(k.group(1)[1]))
        if k.group(1).startswith("\\") else ord(k.group(1))), e)
    e2 = re.sub(r"\b([A-Za-z_]\w*)\b", lambda k: str(DEFS.get(k.group(1), "None")), e2)
    try:
        v = eval(e2, {"__builtins__": {}}, {})
        return v if isinstance(v, int) else None
    except Exception:
        return None

bad = 0
for label, addr, cnt, fname, kind in TABLES:
    values  = rom_longs(addr, cnt)
    targets = rom_longs(addr + cnt * 4, cnt)
    body = body_of(fname) or ""
    for extra in FACTORED.get(fname, []):
        eb = body_of(extra)
        if eb: body += eb

    # ROM: value -> handler address (drop the trailing default entry)
    pairs = list(zip(values, targets))[:-1]
    rom_group = {}
    for v, t in pairs:
        rom_group.setdefault(t, set()).add(v)
    rom_group = {t: vs for t, vs in rom_group.items() if len(vs) > 1}

    # source: sets of values that share a case-label run
    src_runs = [{val_of(e) for e in g} - {None} for g in case_groups(body)]

    for t, vs in sorted(rom_group.items()):
        ok = any(vs <= run for run in src_runs)
        if not ok:
            shown = ", ".join(repr(chr(v)) if 32 <= v < 127 else hex(v) for v in sorted(vs))
            print(f"  {label}: {{{shown}}} share handler {t:06x} but are not grouped")
            bad += 1
    print(f"  {label:<16} {len(rom_group)} shared-handler group(s) checked")
print(f"\n  {bad} grouping mismatches")
