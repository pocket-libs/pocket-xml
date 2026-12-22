/* tests/api.c: what's well-formed & what's not, HTML, the API, writing */
#define PX_IMPLEMENTATION
#include "../pocketxml.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("%s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int ok(const char *s, unsigned flags) {
    px_doc *d = px_parse(s, (size_t)-1, flags, NULL);
    px_free(d);
    return d != NULL;
}

/* parsed, then written back (on one line) */
static char *again(const char *s, unsigned flags, int indent, unsigned wflags) {
    px_doc *d = px_parse(s, (size_t)-1, flags, NULL);
    if (!d) return NULL;
    px_writer w;
    px_writer_init(&w, indent, wflags);
    px_write_node(&w, px_root(d));
    px_free(d);
    return px_writer_finish(&w, NULL);
}

static int is(char *got, const char *want) {
    int r = got && strcmp(got, want) == 0;
    if (!r) printf("  got:  %s\n  want: %s\n", got ? got : "(null)", want);
    free(got);
    return r;
}

int main(void) {
    const char *good[] = {
        "<a/>", "<a></a>", " <?xml version='1.0'?>\n<!DOCTYPE a [<!ENTITY x 'y'>]>\n<!-- c -->\n<a/>\n<!-- d -->",
        "<a b='1' c=\"2\"/>", "<a>&lt;&gt;&amp;&quot;&apos;&#65;&#x41;</a>", "<a><![CDATA[<&>]]></a>",
        "<ns:a xmlns:ns='u'><ns:b/></ns:a>", "\xEF\xBB\xBF<a/>", "<a>x<?pi y?>z</a>", "<a  b = '1' />"
    };
    const char *bad[] = {
        "", "text", "<a>", "</a>", "<a></b>", "<a/><b/>", "<a/>x", "<a b=1/>", "<a b/>", "<a b='1' b='2'/>",
        "<a>&nbsp;</a>", "<a>&bogus;</a>", "<a>&#0;</a>", "<a>a & b</a>", "<a>a < b</a>", "<a b='<'/>",
        "<a><!-- x</a>", "<a><![CDATA[x</a>", "<a/><!DOCTYPE a>", "<1a/>", "<a b='1'c='2'", "<a><b></a></b>"
    };
    for (size_t i = 0; i < sizeof good / sizeof *good; i++) {
        if (!ok(good[i], PX_STRICT)) { printf("should be well-formed: %s\n", good[i]); failures++; }
    }
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
        if (ok(bad[i], PX_STRICT)) { printf("shouldn't be well-formed: %s\n", bad[i]); failures++; }
        if (!ok(bad[i], PX_LENIENT)) { printf("should be fine, leniently: %s\n", bad[i]); failures++; }
    }
    /* where */
    {
        px_error e;
        CHECK(!px_parse("<a>\n  <b>é</c>\n</a>", (size_t)-1, PX_STRICT, &e));
        CHECK(e.line == 2 && e.column == 7 && strcmp(e.msg, "mismatched end tag") == 0);
        CHECK(!px_parse("<a>\n<b>&x;</b></a>", (size_t)-1, PX_STRICT, &e) && e.line == 2 && e.column == 4);
    }
    /* the API */
    {
        px_doc *d = px_parse("<?xml version=\"1.0\"?><lib n='3'><book id='a' lang=\"en\">One &amp; <i>Two</i></book>"
                             "<!-- c --><book id='b'/></lib>", (size_t)-1, PX_STRICT, NULL);
        const px_node *doc = px_root(d);
        CHECK(px_type_of(doc) == PX_DOCUMENT && px_len(doc) == 2);
        CHECK(px_type_of(px_child(doc)) == PX_PI && strcmp(px_name(px_child(doc), NULL), "xml") == 0);
        const px_node *lib = px_element(doc, NULL, 0);
        CHECK(lib && strcmp(px_name(lib, NULL), "lib") == 0 && px_len(lib) == 3 && px_attribute_count(lib) == 1);
        const px_node *b1 = px_element(lib, "book", (size_t)-1);
        size_t n;
        CHECK(strcmp(px_attr(b1, "lang", 4, &n), "en") == 0 && n == 2);
        CHECK(px_attr(b1, "nope", (size_t)-1, NULL) == NULL);
        CHECK(strcmp(px_value(px_child(b1), &n), "One & ") == 0 && n == 6);
        const px_node *i = px_next(px_child(b1));
        CHECK(px_type_of(i) == PX_ELEMENT && strcmp(px_value(px_child(i), NULL), "Two") == 0 && px_next(i) == NULL);
        const px_node *c = px_next(b1);
        CHECK(px_type_of(c) == PX_COMMENT && strcmp(px_value(c, NULL), " c ") == 0);
        const px_node *b2 = px_next(c);
        CHECK(strcmp(px_attr(b2, "id", 2, NULL), "b") == 0 && px_child(b2) == NULL && px_next(b2) == NULL);
        int count = 0;
        for (const px_node *a = px_attributes(b1); a; a = px_next(a)) count++;
        CHECK(count == 2);
        px_free(d);
    }
    /* HTML */
    CHECK(is(again("<!DOCTYPE html><HTML><Body CLASS=x><P>one<p>two<BR>three<ul><li>a<li>b</ul>"
                   "<img src=a.png alt><input disabled></body></html>", PX_HTML, 0, PX_W_HTML),
             "<!DOCTYPE html><html><body class=\"x\"><p>one</p><p>two<br>three</p><ul><li>a</li><li>b</li></ul>"
             "<img src=\"a.png\" alt=\"\"><input disabled=\"\"></body></html>"));
    CHECK(is(again("<table><tr><td>1<td>2<tr><td>3</table>", PX_HTML, 0, PX_W_HTML),
             "<table><tr><td>1</td><td>2</td></tr><tr><td>3</td></tr></table>"));
    CHECK(is(again("<script>if (a < b && c) x = '</p>';</script><style>p>a{}</style>", PX_HTML, 0, PX_W_HTML),
             "<script>if (a < b && c) x = '</p>';</script><style>p>a{}</style>"));
    CHECK(is(again("<p>&nbsp;&copy;&NotEqualTilde;&amp &unknown; a < b &nGt;</p><textarea><b>&lt;</textarea>", PX_HTML, 0, PX_W_HTML),
             "<p>\xC2\xA0\xC2\xA9\xE2\x89\x82\xCC\xB8&amp;amp &amp;unknown; a &lt; b \xE2\x89\xAB\xE2\x83\x92</p><textarea>&lt;b&gt;&lt;</textarea>"));
    CHECK(is(again("<div><span>x</div>y</span>", PX_HTML, 0, PX_W_HTML), "<div><span>x</span></div>y"));
    CHECK(is(again("<select><option>a<option>b<optgroup><option>c</select>", PX_HTML, 0, PX_W_HTML),
             "<select><option>a</option><option>b</option><optgroup><option>c</option></optgroup></select>"));
    /* writing */
    CHECK(is(again("<a x=\"1 &lt; 2\"><b>t</b><c><d/></c><!-- k --></a>", PX_STRICT, 2, 0),
             "<a x=\"1 &lt; 2\">\n  <b>t</b>\n  <c>\n    <d/>\n  </c>\n  <!-- k -->\n</a>"));
    CHECK(is(again("<a>\n  <b>x <i>y</i> z</b>\n  <c/>\n</a>", PX_STRICT, 4, 0),
             "<a>\n    <b>x <i>y</i> z</b>\n    <c/>\n</a>"));
    {
        px_writer w;
        px_writer_init(&w, 0, 0);
        px_pi(&w, "xml", 3, "version=\"1.0\"", (size_t)-1);
        px_begin(&w, "r", 1);
        px_attribute(&w, "q", 1, "\"'<&>", (size_t)-1);
        px_text(&w, "a<b&c>d\"e'", (size_t)-1);
        px_cdata(&w, "<raw>", 5);
        px_begin(&w, "e", 1);
        px_end(&w);
        px_end(&w);
        CHECK(is(px_writer_finish(&w, NULL),
                 "<?xml version=\"1.0\"?><r q=\"&quot;&apos;&lt;&amp;&gt;\">a&lt;b&amp;c&gt;d\"e'<![CDATA[<raw>]]><e/></r>"));
        CHECK(is(px_escape("<a href=\"x\">'&'</a>", (size_t)-1, 1, NULL), "&lt;a href=&quot;x&quot;&gt;&apos;&amp;&apos;&lt;/a&gt;"));
    }
    /* trimming, line breaks */
    {
        px_doc *d = px_parse("<a>\r\n  <b> x\r\ny </b>\r\n</a>", (size_t)-1, PX_TRIM, NULL);
        const px_node *a = px_element(px_root(d), NULL, 0);
        CHECK(px_len(a) == 1 && strcmp(px_value(px_child(px_child(a)), NULL), " x\ny ") == 0);
        px_free(d);
    }
    /* entities: every one of them - & numbers */
    {
        char out[16];
        CHECK(px_entity("amp", 3, 0, out) == 1 && out[0] == '&');
        CHECK(px_entity("nbsp", 4, 0, out) == 0 && px_entity("nbsp", 4, 1, out) == 2);
        CHECK(px_entity("#x1F600", 7, 0, out) == 4 && memcmp(out, "\xF0\x9F\x98\x80", 4) == 0);
        CHECK(px_entity("#xD800", 6, 0, out) == 0 && px_entity("#xD800", 6, 1, out) == 3);
        for (int i = 0; i < PX__ENTITIES; i++) {
            const char *name = px__ent_names[i / PX__ENTITY_CHUNK] + px__ent_off[i];
            size_t n = px_entity(name, strlen(name), 1, out);
            if (n == 0) { printf("entity %s: %zu bytes\n", name, n); failures++; }
        }
    }
    /* (&nGt; - longer than it's written: in text & attributes, first thing or not) */
    {
        px_doc *d = px_parse("<a b='&nGt;&nGt;x' c='&lt;&nGt;'>&nGt;&nLt;<i/>&lt;&nGt;</a>", (size_t)-1, PX_HTML, NULL);
        const px_node *a = px_element(px_root(d), NULL, 0);
        CHECK(strcmp(px_attr(a, "b", 1, NULL), "\xE2\x89\xAB\xE2\x83\x92\xE2\x89\xAB\xE2\x83\x92x") == 0);
        CHECK(strcmp(px_attr(a, "c", 1, NULL), "<\xE2\x89\xAB\xE2\x83\x92") == 0);
        CHECK(strcmp(px_value(px_child(a), NULL), "\xE2\x89\xAB\xE2\x83\x92\xE2\x89\xAA\xE2\x83\x92") == 0);
        CHECK(strcmp(px_value(px_next(px_next(px_child(a))), NULL), "<\xE2\x89\xAB\xE2\x83\x92") == 0);
        px_free(d);
    }
    /* deep: refused, not a crash */
    {
        size_t depth = 100000;
        char *s = (char *)malloc(depth * 7 + 1), *p = s;
        for (size_t i = 0; i < depth; i++) { memcpy(p, "<a>", 3); p += 3; }
        for (size_t i = 0; i < depth; i++) { memcpy(p, "</a>", 4); p += 4; }
        *p = 0;
        px_error e;
        CHECK(px_parse(s, (size_t)(p - s), PX_STRICT, &e) == NULL && strcmp(e.msg, "nested too deep") == 0);
        free(s);
    }
    printf("%s: %d failures\n", failures ? "FAILED" : "ok", failures);
    return failures != 0;
}
