#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "core.h"

const Field FRPC_FIELDS[] = {
 {"serverAddr","server_addr","Server address","Адрес сервера",0},
 {"serverPort","server_port","Server port","Порт сервера",1},
 {"auth.token","token","Token","Токен",0},
 {"user","user","User (name prefix)","Пользователь (префикс)",0},
 {"log.to","log_file","Log file","Файл лога",0},
 {"log.level","log_level","Log level (info, debug)","Уровень лога (info, debug)",0},
 {"webServer.addr","admin_addr","Admin address","Адрес админки",0},
 {"webServer.port","admin_port","Admin port","Порт админки",1},
 {"webServer.user","admin_user","Admin user","Логин админки",0},
 {"webServer.password","admin_pwd","Admin password","Пароль админки",0},
 {0,0,0,0,0}};
const Field FRPS_FIELDS[] = {
 {"bindAddr","bind_addr","Bind address","Адрес прослушивания",0},
 {"bindPort","bind_port","Bind port","Порт сервера",1},
 {"auth.token","token","Token","Токен",0},
 {"vhostHTTPPort","vhost_http_port","HTTP vhost port","Порт HTTP",1},
 {"vhostHTTPSPort","vhost_https_port","HTTPS vhost port","Порт HTTPS",1},
 {"subDomainHost","subdomain_host","Subdomain host","Домен для поддоменов",0},
 {"log.to","log_file","Log file","Файл лога",0},
 {"log.level","log_level","Log level (info, debug)","Уровень лога (info, debug)",0},
 {"webServer.port","dashboard_port","Dashboard port","Порт панели",1},
 {"webServer.user","dashboard_user","Dashboard user","Логин панели",0},
 {"webServer.password","dashboard_pwd","Dashboard password","Пароль панели",0},
 {0,0,0,0,0}};

typedef struct { char *p; size_t n, cap; } Buf;
static void add(Buf *b, const char *s, size_t n) {
    if (b->n + n + 1 > b->cap) {
        b->cap = (b->n + n) * 2 + 64;
        b->p = realloc(b->p, b->cap);
        if (!b->p) exit(1);
    }
    memcpy(b->p + b->n, s, n); b->n += n; b->p[b->n] = 0;
}
static void adds(Buf *b, const char *s) { add(b, s, strlen(s)); }

/* copy of line without surrounding blanks and CR/LF */
static void trim(const char *s, size_t n, char *out, size_t cap) {
    while (n && isspace((unsigned char)*s)) s++, n--;
    while (n && isspace((unsigned char)s[n-1])) n--;
    if (n >= cap) n = cap - 1;
    memcpy(out, s, n); out[n] = 0;
}
static size_t linelen(const char *s) {
    const char *e = strchr(s, '\n');
    return e ? (size_t)(e - s + 1) : strlen(s);
}

int cfg_is_ini(const char *t) {
    for (size_t n; *t; t += n) {
        char l[64]; n = linelen(t); trim(t, n, l, sizeof l);
        if (!strcmp(l, "[common]")) return 1;
    }
    return 0;
}

/* Find key. Returns line start or NULL. sec_end gets the insert point of the
   owning table (if it exists); short_key tells which name to insert there. */
static const char *find(const char *t, int ini, const Field *f,
                        const char **ins, const char **ins_key) {
    const char *key = ini ? f->ini : f->toml, *dot = ini ? NULL : strchr(key, '.');
    char sec[128] = "";
    int rootdone = 0;
    size_t n;
    *ins = NULL; *ins_key = key;
    for (const char *p = t; *p; p += n) {
        char l[1024]; n = linelen(p); trim(p, n, l, sizeof l);
        if (l[0] == '[') {
            if (!ini && !rootdone) { rootdone = 1; if (!*ins) *ins = p; }
            char *e = strchr(l, ']'); if (e) *e = 0;
            snprintf(sec, sizeof sec, "%.127s", l + 1);
            if (ini && !strcmp(sec, "common")) *ins = p + n;
            if (dot && strlen(sec) == (size_t)(dot - key) && !strncmp(sec, key, dot - key))
                *ins = p + n, *ins_key = dot + 1;
            continue;
        }
        char *eq = strchr(l, '=');
        if (!eq || l[0] == '#' || l[0] == ';') continue;
        char k[128], full[300]; trim(l, eq - l, k, sizeof k);
        if (ini) { if (strcmp(sec, "common")) continue; strcpy(full, k); }
        else snprintf(full, sizeof full, "%s%s%s", sec, *sec ? "." : "", k);
        if (!strcmp(full, key)) return p;
    }
    return NULL;
}

int cfg_get(const char *t, int ini, const Field *f, char *out, size_t cap) {
    const char *ins, *ik, *p = find(t, ini, f, &ins, &ik);
    out[0] = 0;
    if (!p) return 0;
    char l[1024], v[1024]; trim(p, linelen(p), l, sizeof l);
    char *s = strchr(l, '=') + 1;
    trim(s, strlen(s), v, sizeof v);
    size_t j = 0;
    if (!ini && (v[0] == '"' || v[0] == '\'')) {
        char q = v[0];
        for (s = v + 1; *s && *s != q && j + 1 < cap; s++) {
            if (q == '"' && *s == '\\' && s[1]) s++;
            out[j++] = *s;
        }
        out[j] = 0;
    } else {
        if (!ini && (s = strchr(v, '#'))) *s = 0;
        trim(v, strlen(v), out, cap);
    }
    return 1;
}

static void value(Buf *b, int ini, int num, const char *v) {
    if (ini || (num && v[strspn(v, "0123456789")] == 0)) { adds(b, v); return; }
    add(b, "\"", 1);
    for (; *v; v++) {
        if (*v == '"' || *v == '\\') add(b, "\\", 1);
        add(b, v, 1);
    }
    add(b, "\"", 1);
}

char *cfg_set(const char *t, int ini, const Field *f, const char *v) {
    const char *ins, *ik, *p = find(t, ini, f, &ins, &ik);
    Buf b = {0}; add(&b, "", 0);
    const char *at, *rest;
    if (p) {
        at = p; rest = p + linelen(p);
    } else {
        if (!*v) { adds(&b, t); return b.p; }
        if (ini && !ins) { adds(&b, "[common]\n"); at = rest = t; }
        else at = rest = ins ? ins : t + strlen(t);
    }
    add(&b, t, at - t);
    if (b.n && b.p[b.n-1] != '\n') add(&b, "\n", 1);
    if (*v) {
        if (p) { /* keep the key exactly as written */
            const char *eq = strchr(p, '=');
            add(&b, p, eq - p); adds(&b, "= ");
        } else { adds(&b, ik); adds(&b, " = "); }
        value(&b, ini, f->num, v);
        add(&b, "\n", 1);
    }
    adds(&b, rest);
    return b.p;
}

static void pair(Buf *b, int ini, const char *k, const char *v, int num) {
    if (!*v) return;
    adds(b, k); adds(b, " = "); value(b, ini, num, v); add(b, "\n", 1);
}

char *cfg_add_proxy(const char *t, int ini, const char *name, const char *type,
                    const char *ip, const char *lport, const char *remote) {
    Buf b = {0}; adds(&b, t);
    if (b.n && b.p[b.n-1] != '\n') add(&b, "\n", 1);
    int web = !strcmp(type, "http") || !strcmp(type, "https");
    if (ini) { adds(&b, "\n["); adds(&b, name); adds(&b, "]\n"); }
    else { adds(&b, "\n[[proxies]]\n"); pair(&b, 0, "name", name, 0); }
    pair(&b, ini, "type", type, 0);
    pair(&b, ini, ini ? "local_ip" : "localIP", ip, 0);
    pair(&b, ini, ini ? "local_port" : "localPort", lport, 1);
    if (!web) pair(&b, ini, ini ? "remote_port" : "remotePort", remote, 1);
    else if (*remote) {
        if (ini) pair(&b, 1, "custom_domains", remote, 0);
        else { adds(&b, "customDomains = ["); value(&b, 0, 0, remote); adds(&b, "]\n"); }
    }
    return b.p;
}
