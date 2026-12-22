/* tests/fuzz.c [rounds]: documents, broken at random - parsed in every mode
 * (nothing may crash or leak), & what's parsed, written & parsed back: the same */
#define PX_IMPLEMENTATION
#include "../pocketxml.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long long seed = 0x9E3779B97F4A7C15ULL;
static unsigned rnd(void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return (unsigned)seed; }

static const char *pieces[] = {
    "<a>", "</a>", "<b x='1'>", "</b>", "<c/>", "<br>", "<p>", "<li>", "</p>", "<script>", "</script>",
    "<td>", "<tr>", "<table>", "text", " ", "\n", "\r\n", "&amp;", "&lt;", "&#65;", "&#x263A;", "&nbsp;",
    "&bogus;", "&nGt;", "&nLt;&nGt;", "&", "<", ">", "\"", "'", "=", "<!-- c -->", "<!--", "-->", "<![CDATA[x]]>", "<![CDATA[",
    "<?pi d?>", "<?", "?>", "<!DOCTYPE html>", "<!x>", "<d e=f g>", "<D E=\"&quot;\">", "</D>", "é", "/>",
    "<textarea>&lt;</textarea>", "<style>a<b</style>", "\0", "<a\n b = \"v\"\n>", "</ a>", "</>", "<>"
};

static int same(const px_node *a, const px_node *b) {
    /* (the trees: equal - node by node) */
    if (a->span != b->span) return 0;
    for (uint32_t i = 0; i < a->span; i++) {
        const px_node *x = a + i, *y = b + i;
        if (x->type != y->type || x->nlen != y->nlen || x->vlen != y->vlen || x->attrs != y->attrs || x->last != y->last) return 0;
        if (x->nlen && memcmp(x->name, y->name, x->nlen)) return 0;
        if (x->type != PX_ELEMENT && x->type != PX_DOCUMENT && x->vlen && memcmp(x->value, y->value, x->vlen)) return 0;
    }
    return 1;
}

int main(int argc, char **argv) {
    long rounds = argc > 1 ? atol(argv[1]) : 100000, parsed = 0, failures = 0;
    static char buf[4096];
    unsigned modes[] = {PX_STRICT, PX_LENIENT, PX_HTML, PX_HTML | PX_TRIM, PX_LENIENT | PX_TRIM};
    for (long r = 0; r < rounds; r++) {
        size_t len = 0;
        int k = (int)(rnd() % 30);
        for (int i = 0; i < k; i++) {
            const char *s = pieces[rnd() % (sizeof pieces / sizeof *pieces)];
            size_t n = s[0] ? strlen(s) : 1;
            if (len + n >= sizeof buf) break;
            memcpy(buf + len, s, n);
            len += n;
        }
        for (size_t m = 0; m < sizeof modes / sizeof *modes; m++) {
            px_error e;
            px_doc *d = px_parse(buf, len, modes[m], &e);
            if (!d) { if (!e.msg) { printf("no message\n"); failures++; } continue; }
            parsed++;
            /* written (on one line - text as it is), & read back */
            if (!(modes[m] & PX_HTML)) {
                px_writer w;
                px_writer_init(&w, 0, 0);
                px_write_node(&w, px_root(d));
                size_t ol;
                char *out = px_writer_finish(&w, &ol);
                px_doc *d2 = px_parse(out, ol, modes[m], &e);
                if (!d2 || !same(px_root(d), px_root(d2))) {
                    if (failures++ < 5) printf("round trip (mode %u):\n%.*s\n=> %s\n", modes[m], (int)len, buf, out);
                }
                px_free(d2);
                free(out);
            }
            /* (pretty: may only change whitespace - parses, anyway) */
            px_writer w;
            px_writer_init(&w, 2, (modes[m] & PX_HTML) ? PX_W_HTML : 0);
            px_write_node(&w, px_root(d));
            free(px_writer_finish(&w, NULL));
            px_free(d);
        }
    }
    printf("%s: %ld failures (%ld parsed)\n", failures ? "FAILED" : "ok", failures, parsed);
    return failures != 0;
}
