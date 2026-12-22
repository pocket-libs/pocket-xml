#!/usr/bin/env python3
# tools/gen_xml.py <seed> [size]: a random well-formed XML document - entities,
# comments, CDATA, processing instructions, whitespace, non-ASCII...
import random, sys
random.seed(int(sys.argv[1]))
size = int(sys.argv[2]) if len(sys.argv) > 2 else 60
NAMES = ["a", "b", "item", "x-y", "ns:tag", "_u", "élan", "data.v", "q1"]
TEXT = ["hello", " ", "\n", "\t", "world", "&amp;", "&lt;", "&gt;", "&quot;", "&apos;", "&#65;", "&#x263A;",
        "&#128512;", "é", "日本", ">", "'", '"', "x  y", "\r\n"]
def text():
    return "".join(random.choice(TEXT) for _ in range(random.randint(0, 6)))
def attrs():
    out, used = [], set()
    for _ in range(random.randint(0, 3)):
        n = random.choice(NAMES)
        if n in used: continue
        used.add(n)
        v = "".join(random.choice([t for t in TEXT if t not in ('"', "\r\n")]) for _ in range(random.randint(0, 4)))
        sp = random.choice([" ", "  ", "\n  "])
        out.append('%s%s%s=%s"%s"' % (sp, n, random.choice(["", " "]), random.choice(["", " "]), v))
    return "".join(out)
def element(depth):
    n = random.choice(NAMES)
    if random.random() < 0.15: return "<%s%s%s/>" % (n, attrs(), random.choice(["", " "]))
    body = []
    for _ in range(random.randint(0, 5 if depth < 7 else 0)):
        k = random.random()
        if k < 0.4: body.append(text())
        elif k < 0.8: body.append(element(depth + 1))
        elif k < 0.88: body.append("<!--%s-->" % random.choice([" c ", "", "a-b", "<x>"]))
        elif k < 0.95: body.append("<![CDATA[%s]]>" % random.choice(["", "<y>&amp;", "]", "a]]b"[:2]]))
        else: body.append("<?pi %s?>" % random.choice(["", "data", "x=1"]))
    return "<%s%s>%s</%s%s>" % (n, attrs(), "".join(body), n, random.choice(["", " "]))
doc = ""
if random.random() < 0.5: doc += '<?xml version="1.0" encoding="UTF-8"?>\n'
if random.random() < 0.3: doc += "<!DOCTYPE root [<!ELEMENT root ANY>]>\n"
if random.random() < 0.3: doc += "<!-- top -->\n"
doc += "<root>" + "".join(element(0) for _ in range(size)) + "</root>"
if random.random() < 0.5: doc += "\n"
sys.stdout.write(doc)
