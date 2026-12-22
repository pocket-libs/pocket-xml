/* tests/bench.c <file>...: how fast PocketXML reads (.html: as HTML) & writes them */
#define _POSIX_C_SOURCE 199309L
#define PX_IMPLEMENTATION
#include "../pocketxml.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
#define BEST(label, mb, body) do { double best = 1e9; for (int r = 0; r < 7; r++) { double t0 = now(); body; double t = now() - t0; if (t < best) best = t; } printf("  %-22s %8.0f MB/s\n", label, (mb) / best); } while (0)

int main(int argc, char **argv) {
    for (int a = 1; a < argc; a++) {
        FILE *f = fopen(argv[a], "rb");
        fseek(f, 0, SEEK_END); size_t n = (size_t)ftell(f); fseek(f, 0, SEEK_SET);
        char *text = (char *)malloc(n + 1);
        if (fread(text, 1, n, f) != n) return 1;
        fclose(f);
        double mb = n / 1e6;
        unsigned flags = strstr(argv[a], ".html") ? PX_HTML : PX_STRICT;
        printf("%s (%.1f MB)\n", argv[a], mb);
        BEST("pocketxml parse", mb, { px_doc *d = px_parse(text, n, flags, NULL); if (!d) { puts("fail"); exit(1); } px_free(d); });
        px_doc *d = px_parse(text, n, flags, NULL);
        printf("  (%zu nodes)\n", px_node_count(d));
        BEST("pocketxml write", mb, { px_writer w; px_writer_init(&w, 0, flags ? PX_W_HTML : 0); px_write_node(&w, px_root(d)); free(px_writer_finish(&w, NULL)); });
        px_free(d);
        free(text);
    }
    return 0;
}
