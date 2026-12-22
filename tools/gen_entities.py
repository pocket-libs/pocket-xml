#!/usr/bin/env python3
# tools/gen_entities.py: the HTML5 named character references, as C tables -
# names (sorted, NUL-separated), where each one starts & what it stands for
# (one code point - or two: the second from a little table of its own)
import html.entities, sys
ents = sorted((k[:-1], v) for k, v in html.entities.html5.items() if k.endswith(";"))
names = b""
offs, cps, seconds = [], [], []
for name, value in ents:
    offs.append(len(names))
    names += name.encode() + b"\0"
    cp = ord(value[0])
    if len(value) == 2:
        if ord(value[1]) not in seconds: seconds.append(ord(value[1]))
        cp |= (seconds.index(ord(value[1])) + 1) << 21
    assert len(value) <= 2
    cps.append(cp)
assert len(names) < 65536 and len(seconds) < 2047
out = []
out.append("#define PX__ENTITIES %d\n" % len(ents))
out.append("static const char px__ent_names[] =")
line = '    "'
for name, _ in ents:
    piece = name + "\\0"
    if len(line) + len(piece) > 100:
        out.append(line + '"'); line = '    "'
    line += piece
out.append(line + '";')
def table(ctype, name, values, per, fmt):
    out.append("static const %s %s[%d] = {" % (ctype, name, len(values)))
    for i in range(0, len(values), per):
        out.append("    " + ", ".join(fmt % v for v in values[i:i+per]) + ",")
    out.append("};")
table("uint16_t", "px__ent_off", offs, 12, "%d")
table("uint32_t", "px__ent_cp", cps, 8, "0x%x")
table("uint32_t", "px__ent_cp2", seconds, 8, "0x%x")
sys.stdout.write("\n".join(out) + "\n")
