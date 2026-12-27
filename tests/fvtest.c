/* usage: fvtest <dir with <ver>_<platform>/frpc|frps> : checks detection on real release binaries */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include "../src/fv.h"
static unsigned char *load(const char *p, size_t *n) {
    FILE *f = fopen(p, "rb"); if (!f) return 0;
    fseek(f, 0, SEEK_END); *n = ftell(f); rewind(f);
    unsigned char *b = malloc(*n); fread(b, 1, *n, f); fclose(f); return b;
}
int main(int argc, char **argv) {
    DIR *d = opendir(argv[1]); struct dirent *e; int tot = 0, inr = 0, ex = 0, exok = 0, rolebad = 0, wide = 0;
    while ((e = readdir(d))) {
        char ver[32], plat[32];
        if (sscanf(e->d_name, "%31[0-9.]_%31s", ver, plat) != 2) continue;
        int truth = fv_find(ver);
        for (int r = 1; r <= 2; r++) {
            char p[512]; snprintf(p, sizeof p, "%s/%s/%s", argv[1], e->d_name, r == 1 ? "frpc" : "frps");
            size_t n; unsigned char *b = load(p, &n); if (!b) continue;
            FvDetect o; fv_detect(b, n, &o); free(b); tot++;
            if (o.role != r) { rolebad++; printf("ROLE %s %s got %d\n", e->d_name, r == 1 ? "frpc" : "frps", o.role); continue; }
            if (truth >= o.lo && truth <= o.hi) inr++; else printf("MISS %s r%d class %s..%s\n", e->d_name, r, fv_name(o.lo), fv_name(o.hi));
            if (o.hi - o.lo > 3) wide++;
            if (o.exact >= 0) { ex++; if (o.exact == truth) exok++; else printf("EXACT-WRONG %s r%d got %s\n", e->d_name, r, fv_name(o.exact)); }
        }
    }
    printf("binaries %d: truth inside class %d, role errors %d, classes wider than 4 versions %d, exact found %d (correct %d)\n", tot, inr, rolebad, wide, ex, exok);
    return 0;
}
