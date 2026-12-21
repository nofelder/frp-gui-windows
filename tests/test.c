/* Generates configs and checks editing; output files are fed to real frp "verify". */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/core.h"

static void save(const char *n, const char *s) { FILE *f = fopen(n, "wb"); fputs(s, f); fclose(f); }
static char *fill(const Field *f, int ini, const char *start) {
    char *t = strdup(start);
    for (; f->toml; f++) {
        const char *v = f->num ? "7000" : "abc";
        if (!strcmp(f->toml, "log.level")) v = "info";
        if (strstr(f->toml, "ddr")) v = "127.0.0.1";
        if (!strcmp(f->toml, "subDomainHost")) v = "example.com";
        t = cfg_set(t, ini, f, v);
        char got[256]; assert(cfg_get(t, ini, f, got, sizeof got) && !strcmp(got, v));
    }
    return t;
}
int main(void) {
    for (int ini = 0; ini < 2; ini++) {
        char *c = fill(FRPC_FIELDS, ini, "");
        c = cfg_add_proxy(c, ini, "ssh", "tcp", "127.0.0.1", "22", "6000");
        c = cfg_add_proxy(c, ini, "web", "http", "127.0.0.1", "80", "a.example.com");
        char *s = fill(FRPS_FIELDS, ini, "");
        save(ini ? "frpc.ini" : "frpc.toml", c);
        save(ini ? "frps.ini" : "frps.toml", s);
        assert(cfg_is_ini(c) == ini);
    }
    /* existing [auth] table and comments must survive */
    const Field *tok = &FRPS_FIELDS[2];
    char *t = cfg_set("# keep\nbindPort = 1\n[auth]\nmethod = \"token\"\n", 0, tok, "x\"y");
    assert(strstr(t, "# keep") && strstr(t, "[auth]\ntoken = \"x\\\"y\""));
    t = cfg_set(t, 0, tok, "");
    assert(!strstr(t, "token = "));
    save("frps_table.toml", t);
    puts("core tests OK");
    return 0;
}
