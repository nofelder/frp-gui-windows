/* frp version knowledge: detect version of a frp binary, check config keys per version. */
#ifndef FV_H
#define FV_H
#include <stddef.h>
typedef struct { int lo, hi; int exact; int role; } FvDetect;   /* indexes into the version list; exact=-1 if unknown */
int fv_count(void);
const char *fv_name(int i);
int fv_find(const char *name);                 /* index or -1 */
int fv_vista_max(void);                        /* last frp that runs on Vista (Go <= 1.10) */
int fv_win7_max(void);                         /* last frp that runs on Windows 7/8 (Go <= 1.20) */
int fv_toml_min(void);                         /* first frp that reads TOML (0.52.0) */
/* role: 1 frpc, 2 frps, 0 = not frp. Content based. */
int fv_role(const unsigned char *d, size_t n);
void fv_detect(const unsigned char *d, size_t n, FvDetect *out);
/* range of versions that know this key: returns 0 if unknown key */
int fv_key_range(int role, const char *key, int *lo, int *hi);
/* check text: returns count of hard problems; messages (one per line) appended to rep */
int fv_lint(const char *text, int ini, int role, int lo, int hi, char *rep, size_t cap, int ru);
#endif
