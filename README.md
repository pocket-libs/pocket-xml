<h1 align="center">
    PocketXML
</h1>

<p align="center">
    <b>Small, fast & portable<br>XML & HTML reading & writing, in a single C header</b>
    <br><br>
    <img src="https://img.shields.io/github/license/pocket-libs/pocket-xml?style=for-the-badge">
    <img src="https://img.shields.io/badge/language-C-6489E2.svg?style=for-the-badge" alt="Language"/>
    <a href="https://github.com/pocket-libs/pocket-xml/actions/workflows/ci.yml" style="text-decoration: none; display: inline-block;"><img src="https://img.shields.io/github/actions/workflow/status/pocket-libs/pocket-xml/ci.yml?branch=main&label=tests&style=for-the-badge" alt="Tests"/></a>
</p>

---

<!--ts-->

* [What does this library do?](#what-does-this-library-do)
* [How do I use it?](#how-do-i-use-it)
    * [Reading](#reading)
    * [Writing](#writing)
    * [Options](#options)
* [What's in it?](#whats-in-it)
* [How fast is it?](#how-fast-is-it)
* [Testing](#testing)
* [Limitations](#limitations)
* [License](#license)

<!--te-->

---

### What does this library do?

It reads XML - strictly (well-formed, or an error saying what's wrong and where) or leniently - and HTML, the way it's written in the wild: unquoted attributes, `<br>`, `<p>`s and `<li>`s nobody closes, `<script>`s full of `<`s, `&nbsp;` and every other named entity. What you get is a compact tree you can walk. It also writes XML & HTML - on one line, or indented - from your own data or from a tree it read. No dependencies: one header file, in C99 (it compiles as C++ too).

It reads XML just as Nim's `xmlparser` does (the one Arturo uses), and HTML the way browsers do, more or less. Unlike Nim's `htmlparser`, it doesn't stumble over a `</div>` that closes a `<p>` nobody closed (Nim's lets the `<p>` swallow the `</div>`, so the rest of the page nests one level deeper per row, until the stack overflows).

### How do I use it?

Include it, and define `PX_IMPLEMENTATION` in exactly one `.c` file (or just compile `pocketxml.c`).

#### Reading

```c
#define PX_IMPLEMENTATION
#include "pocketxml.h"

px_error err;
px_doc *doc = px_parse(text, len, PX_STRICT, &err);       /* or PX_HTML */
if (!doc) {
    printf("%s, at line %zu, column %zu\n", err.msg, err.line, err.column);
    return;
}
const px_node *catalog = px_element(px_root(doc), NULL, 0);    /* the root element */
for (const px_node *book = px_element(catalog, "book", 4); book; book = px_next(book)) {
    if (px_type_of(book) != PX_ELEMENT) continue;
    const char *id = px_attr(book, "id", 2, NULL);
    const px_node *title = px_element(book, "title", 5);
    printf("%s: %s\n", id, px_value(px_child(title), NULL));
}
px_free(doc);
```

| type | what's in it |
|---|---|
| `PX_DOCUMENT` | the root: everything at the top level (the root element, comments, `<?xml ...?>`, `<!DOCTYPE ...>`) |
| `PX_ELEMENT` | `px_name` (its tag); `px_attributes` (then `px_next`), or `px_attr` by name; `px_child` (then `px_next`), or `px_element` by tag |
| `PX_TEXT` | `px_value`: entities resolved, line breaks as `\n` |
| `PX_CDATA`, `PX_COMMENT`, `PX_DOCTYPE` | `px_value` |
| `PX_PI` | `<?px_name px_value?>` |
| `PX_ATTRIBUTE` | `px_name`, `px_value` |

Every name & value is NUL-terminated (and its length is there too). The document keeps its own copy of the text; with `px_parse_insitu`, it's parsed right in your buffer instead (no copy).

#### Writing

```c
px_writer w;
px_writer_init(&w, 2, 0);           /* indent: 0 - all on one line; PX_W_HTML: as HTML */
px_begin(&w, "book", 4);
    px_attribute(&w, "id", 2, "b1", 2);
    px_begin(&w, "title", 5);  px_text(&w, "Dune & more", (size_t)-1);  px_end(&w);
px_end(&w);
size_t len;
char *xml = px_writer_finish(&w, &len);    /* malloc'ed: free() it */
```

...or a whole tree (or part of it): `px_write_node(&w, node)`. And `px_escape` escapes a string (`& < >` - and `" '`, if asked to).

#### Options

Reading (or'ed together):

| | |
|---|---|
| `PX_STRICT` | well-formed XML, or an error: one root element, tags that match, quoted attributes (no duplicates), known entities... |
| `PX_LENIENT` | XML, forgiving: unclosed or mismatched tags, a stray `<` or `&`, unknown entities (kept as written), attributes unquoted or without a value |
| `PX_HTML` | HTML: tag & attribute names lowercased, void elements (`<br>`, `<img>`...), ends implied (`<p>`, `<li>`, `<dt>`/`<dd>`, `<td>`/`<th>`/`<tr>`, `<option>`...), raw text (`<script>`, `<style>`), text without tags (`<textarea>`, `<title>`), all 2,125 named entities |
| `PX_TRIM` | whitespace-only text: left out |

At compile time: `PX_STATIC` (everything `static`), `PX_NO_HTML_ENTITIES` (no named-entity table: about 50K less), `PX_MAX_DEPTH` (default: 4096), `PX_MALLOC`/`PX_REALLOC`/`PX_FREE`.

### What's in it?

- **The tree:** a flat array of 32-byte nodes, in document order - an element's attributes right after it, then its children, and each element knowing how many nodes it spans: walking is just moving forward, skipping a whole element is one addition. One allocation for the nodes, one for the text. Nothing is recursive - reading or writing - so deep documents are fine.
- **Text:** found 8 bytes at a time (SWAR), entities resolved in place. Only when an entity turns out longer than what it's written as (`&nGt;`: 6 bytes, from 5) and nothing before it has shrunk does that one text go somewhere of its own.
- **Errors:** what's wrong, and where - offset, line & column.

### How fast is it?

Against Nim's `xmlparser` & `htmlparser` (`-d:danger`), on an x86-64 Mac:

| document | | PocketXML | Nim | |
|---|---|---:|---:|---:|
| XML (24.9 MB: a catalog - attributes, text, entities, comments) | read | 230 MB/s | 49 MB/s | **4.7x** |
| | write | 308 MB/s | 134 MB/s | **2.3x** |
| HTML (16.9 MB: rows of divs, links, lists, entities) | read | 191 MB/s | 40 MB/s | **4.8x** |
| | write | 300 MB/s | 113 MB/s | **2.7x** |

(For the HTML, every tag had to be closed: with the `<p>`s and `<li>`s left open, as they usually are, Nim's `htmlparser` crashed.)

### Testing

```sh
make test               # everything below
                        #   api:  what's well-formed & what's not, HTML's rules, the API, writing (ASan + UBSan)
                        #   cxx:  the same, built as C++
                        #   fuzz: documents broken at random, read in every mode (ASan + UBSan) - & what's
                        #         read, written & read back: the very same tree (ROUNDS=...)
make bench FILES="..."  # reading & writing speed (.html files: read as HTML)
make tables             # the header's HTML5 entity table, generated again
```

Every push is tested on Linux (amd64 & arm64, GCC & Clang), macOS (arm64 & Intel), Windows (MinGW, and MSVC on amd64 & arm64) and 32-bit Linux. `tools/gen_xml.py` makes random documents, to check against other implementations: every one of them is read just as Nim's `xmlparser` reads it.

### Limitations

- The whole document is read into memory: there's no streaming (SAX-style) reader
- Documents are read-only: to change one, write a new one (`px_write_node` takes any part of a tree)
- Namespaces aren't resolved: prefixes are just part of the names (`ns:tag`, `xmlns:ns`)
- DTDs aren't processed: a `<!DOCTYPE>` is kept as it is, entities it declares aren't expanded (and aren't known, in `PX_STRICT`), and default attributes aren't added
- UTF-8 only: the `encoding` in `<?xml ...?>` is ignored, and invalid bytes are kept as they are
- HTML: the tree is built with a simplified version of the HTML5 rules - the ends HTML implies, void elements, raw text - but no `<html>`, `<head>` or `<body>` that aren't there, no "adoption agency" for misnested formatting tags, no foster parenting in tables
- Up to 65,535 attributes per element
- No XPath or CSS selectors

> [!IMPORTANT]
> For anything else, have a look at the [open issues](https://github.com/pocket-libs/pocket-xml/issues) - or open a new one!

---

### License

MIT License
Copyright (c) 2026 Yanis Zafirópulos

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to
deal in the Software without restriction, including without limitation the
rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
sell copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
IN THE SOFTWARE.
