/* tests/dump.c <file> [html]: the tree, one node a line - attributes sorted,
 * text escaped (for comparing with other parsers) */
#define PX_IMPLEMENTATION
#include "../pocketxml.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void str(const char *s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '\n') fputs("\\n", stdout);
        else if (c == '\r') fputs("\\r", stdout);
        else if (c == '\t') fputs("\\t", stdout);
        else if (c == '\\') fputs("\\\\", stdout);
        else putchar(c);
    }
}
static int bynames(const void *a, const void *b) {
    const px_node *x = *(const px_node *const *)a, *y = *(const px_node *const *)b;
    return strcmp(x->name, y->name);
}
static void dump(const px_node *n, int depth) {
    for (const px_node *c = px_child(n); c; c = px_next(c)) {
        int top = n->type == PX_DOCUMENT;
        if (top && c->type != PX_ELEMENT) continue;    /* (as Nim: only the root element) */
        for (int i = 0; i < depth; i++) fputs("  ", stdout);
        size_t len;
        switch (c->type) {
            case PX_ELEMENT: {
                printf("E %s", c->name);
                const px_node *as[256];
                size_t k = 0;
                for (const px_node *a = px_attributes(c); a && k < 256; a = px_next(a)) as[k++] = a;
                qsort(as, k, sizeof *as, bynames);
                for (size_t i = 0; i < k; i++) { printf(" %s=\"", as[i]->name); str(as[i]->value, as[i]->vlen); putchar('"'); }
                putchar('\n');
                dump(c, depth + 1);
                continue;
            }
            case PX_TEXT: {
                /* (adjacent texts: one - as they'd be merged) */
                fputs("T ", stdout);
                const px_node *t = c;
                for (;;) {
                    const char *v = px_value(t, &len);
                    str(v, len);
                    const px_node *nx = px_next(t);
                    if (!nx || nx->type != PX_TEXT) break;
                    t = nx;
                }
                c = t;
                putchar('\n');
                continue;
            }
            case PX_CDATA: fputs("D ", stdout); break;
            case PX_COMMENT: fputs("C ", stdout); break;
            case PX_PI: for (int i = 0; i < depth; i++) {} fputs("P ", stdout); break;
            default: fputs("? ", stdout); break;
        }
        const char *v = px_value(c, &len);
        str(v, len);
        putchar('\n');
    }
}
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "rb");
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc((size_t)n + 1);
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) return 2;
    px_error e;
    px_doc *d = px_parse(buf, (size_t)n, argc > 2 ? PX_HTML : PX_STRICT, &e);
    if (!d) { printf("ERROR %s (%zu:%zu)\n", e.msg, e.line, e.column); return 0; }
    dump(px_root(d), 0);
    px_free(d);
    free(buf);
    return 0;
}
