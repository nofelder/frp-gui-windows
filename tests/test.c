/* Generates configs and checks editing; output files are fed to real frp "verify". */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/core.h"
#include "../src/fv.h"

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
    /* version protection: admin_port appeared in 0.13.0, TOML needs 0.52.0 */
    char rep[2000] = ""; int lo = fv_find("0.9.3"), hi = fv_find("0.72.1");
    assert(fv_lint("[common]\nserver_addr = x\nadmin_port = 1\n", 1, 1, lo, hi, rep, sizeof rep, 0) == 1 && strstr(rep, "admin_port"));
    rep[0] = 0; assert(fv_lint("[common]\nserver_addr = x\nadmin_port = 1\n", 1, 1, fv_find("0.22.0"), hi, rep, sizeof rep, 0) == 0);
    rep[0] = 0; assert(fv_lint("serverAddr = \"x\"\n", 0, 1, fv_find("0.21.0"), hi, rep, sizeof rep, 0) >= 1);
    rep[0] = 0; assert(fv_lint("serverAddr = \"x\"\nvhostHTTPPort = 80\n", 0, 1, fv_toml_min(), hi, rep, sizeof rep, 0) == 0 && strstr(rep, "vhostHTTPPort"));   /* unknown for frpc: only a hint */
    assert(fv_vista_max() == fv_find("0.21.0") && fv_win7_max() == fv_find("0.54.0"));
    puts("core tests OK");
    return 0;
}
