#!/usr/bin/env python3
# tools/gen_entities.py: the HTML5 named character references, as C tables -
# names (sorted, NUL-separated), where each one starts & what it stands for
# (one code point - or two: the second from a little table of its own)
import html.entities, sys
ents = sorted((k[:-1], v) for k, v in html.entities.html5.items() if k.endswith(";"))
# (names, NUL-separated, in chunks of 256 - no string literal past ~2K: C99
# compilers only have to take 4095 characters, MSVC ~16K)
CHUNK = 256
chunks = []
offs, cps, seconds = [], [], []
for i, (name, value) in enumerate(ents):
    if i % CHUNK == 0: chunks.append(b"")
    offs.append(len(chunks[-1]))
    chunks[-1] += name.encode() + b"\0"
    cp = ord(value[0])
    if len(value) == 2:
        if ord(value[1]) not in seconds: seconds.append(ord(value[1]))
        cp |= (seconds.index(ord(value[1])) + 1) << 21
    assert len(value) <= 2
    cps.append(cp)
assert max(len(c) for c in chunks) < 4000 and len(seconds) < 2047
out = []
out.append("#define PX__ENTITIES %d" % len(ents))
out.append("#define PX__ENTITY_CHUNK %d" % CHUNK)
for k, c in enumerate(chunks):
    out.append("static const char px__ent_names%d[] =" % k)
    line = '    "'
    for name in c.decode().split("\0")[:-1]:
        piece = name + "\\0"
        if len(line) + len(piece) > 100:
            out.append(line + '"'); line = '    "'
        line += piece
    out.append(line + '";')
out.append("static const char *const px__ent_names[%d] = {" % len(chunks))
out.append("    " + ", ".join("px__ent_names%d" % k for k in range(len(chunks))))
out.append("};")
def table(ctype, name, values, per, fmt):
    out.append("static const %s %s[%d] = {" % (ctype, name, len(values)))
    for i in range(0, len(values), per):
        out.append("    " + ", ".join(fmt % v for v in values[i:i+per]) + ",")
    out.append("};")
table("uint16_t", "px__ent_off", offs, 12, "%d")
table("uint32_t", "px__ent_cp", cps, 8, "0x%x")
table("uint32_t", "px__ent_cp2", seconds, 8, "0x%x")
sys.stdout.write("\n".join(out) + "\n")
