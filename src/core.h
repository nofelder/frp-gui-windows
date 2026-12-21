/* Portable config logic (UTF-8). Edits keep all unrelated lines and comments. */
#ifndef CORE_H
#define CORE_H
#include <stddef.h>
typedef struct { const char *toml, *ini, *en, *ru; int num; } Field;
extern const Field FRPC_FIELDS[], FRPS_FIELDS[];
int  cfg_is_ini(const char *text);
/* returns 1 if found; value is unquoted */
int  cfg_get(const char *text, int ini, const Field *f, char *out, size_t cap);
/* set/replace value; empty value removes the key. Returns malloc'ed text. */
char *cfg_set(const char *text, int ini, const Field *f, const char *val);
char *cfg_add_proxy(const char *text, int ini, const char *name, const char *type,
                    const char *ip, const char *lport, const char *remote);
#endif
