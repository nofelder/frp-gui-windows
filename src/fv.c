#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "fv.h"
#include "fvdata.h"

int fv_count(void) { return FV_N; }
const char *fv_name(int i) { return i >= 0 && i < FV_N ? FV_NAMES[i] : "?"; }
int fv_find(const char *s) { for (int i = 0; i < FV_N; i++) if (!strcmp(FV_NAMES[i], s)) return i; return -1; }
int fv_vista_max(void) { return FV_VISTA_MAX; }
int fv_win7_max(void) { return FV_WIN7_MAX; }
int fv_toml_min(void) { return FV_I052; }

static const unsigned char *mem(const unsigned char *h, size_t n, const char *k) {
    size_t m = strlen(k);
    if (m > n) return NULL;
    for (const unsigned char *p = h, *e = h + n - m + 1; p < e; p++) {
        p = memchr(p, k[0], e - p);
        if (!p) return NULL;
        if (!memcmp(p, k, m)) return p;
    }
    return NULL;
}

int fv_role(const unsigned char *d, size_t n) {
    if (!mem(d, n, "fatedier/frp")) return 0;
    int c = mem(d, n, "server_addr") != 0, s = mem(d, n, "dashboard_port") != 0;
    if (c && !s) return 1;
    if (s && !c) return 2;
    if (mem(d, n, "frpc is the client")) return 1;
    if (mem(d, n, "frps is the server")) return 2;
    return c ? 1 : s ? 2 : 0;
}

void fv_detect(const unsigned char *d, size_t n, FvDetect *o) {
    static int score[FV_N];
    o->role = fv_role(d, n); o->lo = 0; o->hi = FV_N - 1; o->exact = -1;
    if (!o->role) return;
    memset(score, 0, sizeof score);
    for (int k = 0; k < FV_NKEYS; k++) {
        const FvKey *f = &FV_KEYS[k];
        if (f->role != o->role || (f->lo == 0 && f->hi == FV_N - 1)) continue;  /* only keys that tell versions apart */
        int has = mem(d, n, f->key) != 0;
        for (int i = 0; i < FV_N; i++) score[i] += has == (i >= f->lo && i <= f->hi);
    }
    int best = 0;
    for (int i = 0; i < FV_N; i++) if (score[i] > best) best = score[i];
    o->lo = FV_N; o->hi = 0;
    for (int i = 0; i < FV_N; i++) if (score[i] >= best - 1) { if (i < o->lo) o->lo = i; if (i > o->hi) o->hi = i; }
    /* exact version: "frp<ver>" in the binary, trailing digits of neighbouring data tolerated */
    for (const unsigned char *p = d, *e = d + n; (p = mem(p, e - p, "frp")) != NULL; p += 3) {
        char v[32]; size_t j = 0; const unsigned char *q = p + 3;
        while (q < e && j < 20 && (isdigit(*q) || *q == '.')) v[j++] = *q++;
        v[j] = 0;
        for (size_t l = j; l >= 5; l--) {             /* longest known version that is a prefix */
            char c = v[l]; v[l] = 0;
            int i = fv_find(v); v[l] = c;
            if (i >= o->lo && i <= o->hi) { o->exact = i; return; }
        }
    }
    /* fallback: any known version string inside the class; accepted only if exactly one is found */
    for (int i = o->lo; o->lo > FV_VISTA_MAX && i <= o->hi; i++) {   /* very old servers carry stale version strings */
        size_t l = strlen(FV_NAMES[i]);
        for (const unsigned char *p = d, *e = d + n; (p = mem(p, e - p, FV_NAMES[i])) != NULL; p += l) {
            int before = p > d && (isdigit(p[-1]) || p[-1] == '.'), after = p + l < e && (isdigit(p[l]) || p[l] == '.');
            if (before || after) continue;
            if (o->exact >= 0 && o->exact != i) { o->exact = -2; i = o->hi; break; }   /* ambiguous */
            o->exact = i; break;
        }
        if (o->exact == -2) break;
    }
    if (o->exact < 0) o->exact = -1;
}

int fv_key_range(int role, const char *key, int *lo, int *hi) {
    for (int k = 0; k < FV_NKEYS; k++)
        if (FV_KEYS[k].role == role && !strcmp(FV_KEYS[k].key, key)) { *lo = FV_KEYS[k].lo; *hi = FV_KEYS[k].hi; return 1; }
    return 0;
}

static void say(char *rep, size_t cap, const char *fmt, const char *a, const char *b, const char *c) {
    size_t n = strlen(rep);
    if (n + 2 < cap) snprintf(rep + n, cap - n, fmt, a, b, c);
}

int fv_lint(const char *t, int ini, int role, int lo, int hi, char *rep, size_t cap, int ru) {
    int bad = 0, unknown = 0;
    if (!ini && lo < FV_I052) {
        say(rep, cap, ru ? "TOML читает только frp %s и новее, а выбран диапазон от %s.\n" : "TOML needs frp %s or newer, but the range starts at %s.\n",
            FV_NAMES[FV_I052], FV_NAMES[lo], ""); bad++;
    }
    char seen[4096] = "|";
    for (size_t n; *t; t += n) {
        const char *e = strchr(t, '\n'); n = e ? (size_t)(e - t + 1) : strlen(t);
        char l[512]; size_t m = n < sizeof l - 1 ? n : sizeof l - 1; memcpy(l, t, m); l[m] = 0;
        char *s = l; while (isspace((unsigned char)*s)) s++;
        if (*s == '#' || *s == ';' || *s == '[' || !*s) continue;
        char *eq = strchr(s, '='); if (!eq) continue;
        while (eq > s && isspace((unsigned char)eq[-1])) eq--;
        *eq = 0;
        char *key = strrchr(s, '.'); key = key ? key + 1 : s;
        if (strlen(key) < 3 || !strncmp(key, "plugin", 6) || !strncmp(key, "meta", 4)) continue;
        char tag[160]; snprintf(tag, sizeof tag, "|%.150s|", key);
        if (strstr(seen, tag)) continue;                       /* report each key once */
        if (strlen(seen) + strlen(tag) < sizeof seen) strcat(seen, tag + 1);
        int a, b;
        if (!fv_key_range(role, key, &a, &b)) {
            if (!ini && !strpbrk(key, "ABCDEFGHIJKLMNOPQRSTUVWXYZ")) continue;   /* plain TOML words (level, port...) are not listed */
            if (++unknown <= 6) say(rep, cap, ru ? "? %s: неизвестный параметр (возможно, опечатка)\n" : "? %s: unknown parameter (typo?)\n", key, "", "");
        } else if (a > lo) {
            say(rep, cap, ru ? "%s: нет в frp %s (есть с %s)\n" : "%s: missing in frp %s (since %s)\n", key, FV_NAMES[lo], FV_NAMES[a]); bad++;
        } else if (b < hi) {
            say(rep, cap, ru ? "%s: нет в frp %s (убран после %s)\n" : "%s: missing in frp %s (removed after %s)\n", key, FV_NAMES[hi], FV_NAMES[b]); bad++;
        }
    }
    return bad;
}
