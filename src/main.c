/* FRP Config Editor - plain Win32, Windows Vista and newer. */
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "core.h"
#include "fv.h"

#define NF 11
enum { ID_ROLE = 100, ID_TARGET, ID_LANG, ID_NAME, ID_OPEN, ID_SAVE, ID_NEW,
       ID_FRPC, ID_FRPC_B, ID_FRPS, ID_FRPS_B, ID_APPLY, ID_READ, ID_CHECK,
       ID_PTYPE, ID_PADD, ID_TEXT, ID_VLO, ID_VHI, ID_STATUS, ID_F = 200, ID_L = 300 };

static HWND wnd;
static HFONT font, mono;
static int en, role, target, dirty, loading, vlo, vhi;   /* role: 0 frpc, 1 frps */
static wchar_t curfile[MAX_PATH], settings[MAX_PATH];
static char orig[NF][512];

#define T(e, r) (en ? L##e : L##r)
static HWND item(int id) { return GetDlgItem(wnd, id); }

static char *to8(const wchar_t *w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, 0, 0, 0, 0);
    char *s = malloc(n); WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, 0, 0); return s;
}
static wchar_t *to16(const char *s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, 0, 0);
    wchar_t *w = malloc(n * sizeof *w); MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n); return w;
}
static char *get8(int id) {
    int n = GetWindowTextLengthW(item(id)) + 1;
    wchar_t *w = malloc(n * sizeof *w); GetWindowTextW(item(id), w, n);
    char *s = to8(w); free(w); return s;
}
static void set8(int id, const char *s) {
    wchar_t *w = to16(s); loading++; SetWindowTextW(item(id), w); loading--; free(w);
}
/* editor text without CR */
static char *text(void) {
    char *s = get8(ID_TEXT), *d = s;
    for (char *p = s; *p; p++) if (*p != '\r') *d++ = *p;
    *d = 0; return s;
}
static void set_text(const char *s) {
    char *c = malloc(strlen(s) * 2 + 1), *d = c;
    for (; *s; s++) { if (*s == '\r') continue; if (*s == '\n') *d++ = '\r'; *d++ = *s; }
    *d = 0; set8(ID_TEXT, c); free(c);
}

static const Field *fields(void) { return role ? FRPS_FIELDS : FRPC_FIELDS; }
/* 1 = INI, 0 = TOML, -1 = JSON/YAML (form disabled) */
static int format(const char *t) {
    if (cfg_is_ini(t)) return 1;
    const wchar_t *e = wcsrchr(curfile, L'.');
    if (e && (!_wcsicmp(e, L".json") || !_wcsicmp(e, L".yaml") || !_wcsicmp(e, L".yml"))) return -1;
    while (*t == ' ' || *t == '\n') t++;
    if (*t == '{') return -1;
    if (!*t) return vlo < fv_toml_min();      /* empty: decided by the frp range */
    return 0;
}
static int form_ok(const char *t) {
    if (format(t) >= 0) return 1;
    MessageBoxW(wnd, T("The form supports TOML and INI only. Edit JSON/YAML as text.",
        "Форма работает только с TOML и INI. JSON/YAML правьте как текст."), L"FRP", MB_ICONINFORMATION);
    return 0;
}

static void read_fields(void) {
    char *t = text(); int ini = format(t);
    const Field *f = fields();
    for (int i = 0; i < NF; i++) {
        orig[i][0] = 0;
        if (ini >= 0 && f[i].toml) cfg_get(t, ini, &f[i], orig[i], sizeof orig[i]);
        set8(ID_F + i, orig[i]);
    }
    free(t);
}
/* write only the fields the user changed */
static void apply_fields(void) {
    char *t = text(); int ini = format(t), changed = 0;
    const Field *f = fields();
    for (int i = 0; ini >= 0 && i < NF && f[i].toml; i++) {
        char *v = get8(ID_F + i);
        if (strcmp(v, orig[i])) {
            char *n = cfg_set(t, ini, &f[i], v); free(t); t = n; changed = 1;
        }
        free(v);
    }
    if (changed) { set_text(t); dirty = 1; read_fields(); }
    free(t);
}

/* 1 if every frp version of the selected range knows the key; first/last tell what is wrong otherwise */
static int key_ok(const Field *f, int ini, int *a, int *b) {
    const char *k = ini ? f->ini : f->toml, *d = strrchr(k, '.');
    if (d) k = d + 1;
    *a = 0; *b = fv_count() - 1;
    if (!ini && vlo < fv_toml_min()) { *a = fv_toml_min(); return 0; }
    if (!fv_key_range(role + 1, k, a, b)) return 1;       /* not in the table: do not block */
    return *a <= vlo && *b >= vhi;
}
static void labels(void) {
    const Field *f = fields(); int n = 0;
    char *t = text(); int ini = format(t); free(t);
    while (f[n].toml) n++;
    for (int i = 0; i < NF; i++) {
        int ok = 1, a = 0, b = 0;
        if (i < n) {
            wchar_t *w = to16(en ? f[i].en : f[i].ru), buf[200];
            if (ini >= 0) ok = key_ok(&f[i], ini, &a, &b);
            if (ok) lstrcpynW(buf, w, 200);
            else if (a > vlo) wsprintfW(buf, T("%.60s (frp %S+)", "%.60s (frp %S+)"), w, fv_name(a));
            else wsprintfW(buf, T("%.60s (up to %S)", "%.60s (до %S)"), w, fv_name(b));
            SetWindowTextW(item(ID_L + i), buf); free(w);
        }
        ShowWindow(item(ID_L + i), i < n ? SW_SHOW : SW_HIDE);
        ShowWindow(item(ID_F + i), i < n ? SW_SHOW : SW_HIDE);
        EnableWindow(item(ID_F + i), ok);
    }
    EnableWindow(item(ID_PTYPE), !role); EnableWindow(item(ID_PADD), !role);
    for (int i = 0; i < 5; i++) EnableWindow(item(ID_L + 20 + i), !role);
    for (int i = 0; i < 4; i++) EnableWindow(item(ID_F + 20 + i), !role);
}

static void status(const wchar_t *s) { SetWindowTextW(item(ID_STATUS), s); }
static void range_info(void) {
    wchar_t b[300];
    if (vlo == vhi) wsprintfW(b, T("frp %S selected. Fields that this version does not know are disabled.", "Выбрана версия frp %S. Параметры, которых в ней нет, отключены."), fv_name(vlo));
    else wsprintfW(b, T("frp %S - %S: only parameters known to ALL these versions are enabled.", "frp %S - %S: включены только параметры, известные ВСЕМ этим версиям."), fv_name(vlo), fv_name(vhi));
    status(b);
}
static void set_range(int lo, int hi) {
    vlo = lo; vhi = hi;
    SendMessageW(item(ID_VLO), CB_SETCURSEL, lo, 0); SendMessageW(item(ID_VHI), CB_SETCURSEL, hi, 0);
}
static void preset(void) {
    int n = fv_count();
    switch (target) {
    case 0: set_range(fv_toml_min(), n - 1); break;                  /* Windows 10/11 */
    case 1: set_range(fv_find("0.22.0"), fv_win7_max()); break;      /* Windows 7/8 */
    case 2: set_range(0, fv_vista_max()); break;                     /* Vista */
    case 4: break;                                                   /* custom range: keep */
    default: set_range(0, n - 1);                                    /* universal */
    }
}
static void range_changed(void) { labels(); read_fields(); range_info(); }

static void translate(void) {
    static const struct { int id; const wchar_t *en, *ru; } s[] = {
        {ID_L+30, L"Edit:", L"Что правим:"}, {ID_L+31, L"Target OS:", L"Целевая ОС:"},
        {ID_L+32, L"Config name:", L"Имя конфига:"}, {ID_OPEN, L"Open...", L"Открыть..."},
        {ID_SAVE, L"Save as...", L"Сохранить как..."}, {ID_NEW, L"New", L"Новый"},
        {ID_L+33, L"frpc (file/folder):", L"frpc (файл/папка):"},
        {ID_L+34, L"frps (file/folder):", L"frps (файл/папка):"},
        {ID_APPLY, L"Fields \x2192 text", L"Поля \x2192 текст"},
        {ID_READ, L"Text \x2192 fields", L"Текст \x2192 поля"},
        {ID_CHECK, L"Check with frp", L"Проверить через frp"},
        {ID_L+20, L"Name", L"Имя"}, {ID_L+21, L"Local IP", L"Локальный IP"},
        {ID_L+22, L"Local port", L"Лок. порт"}, {ID_L+23, L"Remote port / domain", L"Внешний порт / домен"},
        {ID_L+24, L"Type", L"Тип"}, {ID_L+35, L"frp", L"frp"}, {ID_L+36, L"-", L"-"}, {ID_PADD, L"Add proxy", L"Добавить прокси"}, {ID_LANG, L"Русский", L"English"}};
    for (unsigned i = 0; i < sizeof s / sizeof *s; i++)
        SetWindowTextW(item(s[i].id), en ? s[i].en : s[i].ru);
    SendMessageW(item(ID_TARGET), CB_RESETCONTENT, 0, 0);
    const wchar_t *tg[] = { L"Windows 10/11", L"Windows 7/8", L"Windows Vista",
        T("Universal (all versions)", "Универсал (все версии)"), T("Custom range", "Свой диапазон") };
    for (int i = 0; i < 5; i++) SendMessageW(item(ID_TARGET), CB_ADDSTRING, 0, (LPARAM)tg[i]);
    SendMessageW(item(ID_TARGET), CB_SETCURSEL, target, 0);
    labels();
}

static HWND mk(const wchar_t *cls, DWORD style, int x, int y, int w, int h, int id) {
    DWORD ex = !wcscmp(cls, L"EDIT") ? WS_EX_CLIENTEDGE : 0;
    HWND c = CreateWindowExW(ex, cls, L"", WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                             wnd, (HMENU)(INT_PTR)id, GetModuleHandleW(0), 0);
    SendMessageW(c, WM_SETFONT, (WPARAM)font, 0);
    return c;
}
#define LABEL(x,y,w,id) mk(L"STATIC", 0, x, y+3, w, 20, id)
#define EDIT(x,y,w,id)  mk(L"EDIT", WS_TABSTOP | ES_AUTOHSCROLL, x, y, w, 23, id)
#define BTN(x,y,w,id)   mk(L"BUTTON", WS_TABSTOP, x, y, w, 25, id)
#define COMBO(x,y,w,id) mk(L"COMBOBOX", WS_TABSTOP | CBS_DROPDOWNLIST, x, y, w, 160, id)

static void create(void) {
    LABEL(10,10,80,ID_L+30); COMBO(95,10,100,ID_ROLE);
    LABEL(210,10,80,ID_L+31); COMBO(295,10,190,ID_TARGET); LABEL(495,10,35,ID_L+35); COMBO(530,10,95,ID_VLO); LABEL(632,10,12,ID_L+36); COMBO(648,10,95,ID_VHI); BTN(790,9,90,ID_LANG);
    LABEL(10,44,85,ID_L+32); EDIT(95,44,460,ID_NAME);
    BTN(565,43,90,ID_NEW); BTN(660,43,90,ID_OPEN); BTN(755,43,125,ID_SAVE);
    LABEL(10,76,120,ID_L+33); EDIT(135,76,700,ID_FRPC); BTN(845,75,35,ID_FRPC_B);
    LABEL(10,106,120,ID_L+34); EDIT(135,106,700,ID_FRPS); BTN(845,105,35,ID_FRPS_B);
    for (int i = 0; i < NF; i++) { LABEL(10,142+i*28,160,ID_L+i); EDIT(175,142+i*28,180,ID_F+i); }
    BTN(10,455,110,ID_APPLY); BTN(125,455,110,ID_READ); BTN(240,455,140,ID_CHECK);
    mk(L"EDIT", WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL |
       ES_AUTOHSCROLL | ES_WANTRETURN, 390, 142, 490, 338, ID_TEXT);
    SendMessageW(item(ID_TEXT), WM_SETFONT, (WPARAM)mono, 0);
    SendMessageW(item(ID_TEXT), EM_SETLIMITTEXT, 1 << 20, 0);
    LABEL(10,490,120,ID_L+20); LABEL(140,490,80,ID_L+24);
    LABEL(245,490,120,ID_L+21); LABEL(375,490,90,ID_L+22); LABEL(475,490,160,ID_L+23);
    EDIT(10,514,120,ID_F+20); COMBO(140,514,95,ID_PTYPE); EDIT(245,514,120,ID_F+21);
    EDIT(375,514,90,ID_F+22); EDIT(475,514,200,ID_F+23); BTN(690,513,190,ID_PADD);
    const wchar_t *types[] = { L"tcp", L"udp", L"http", L"https" };
    for (int i = 0; i < 4; i++) SendMessageW(item(ID_PTYPE), CB_ADDSTRING, 0, (LPARAM)types[i]);
    SendMessageW(item(ID_PTYPE), CB_SETCURSEL, 0, 0);
    SendMessageW(item(ID_ROLE), CB_ADDSTRING, 0, (LPARAM)L"frpc");
    SendMessageW(item(ID_ROLE), CB_ADDSTRING, 0, (LPARAM)L"frps");
    SendMessageW(item(ID_ROLE), CB_SETCURSEL, role, 0);
    SetWindowTextW(item(ID_FRPC_B), L"..."); SetWindowTextW(item(ID_FRPS_B), L"...");
    set8(ID_F+21, "127.0.0.1");
    mk(L"STATIC", SS_LEFTNOWORDWRAP, 10, 552, 870, 20, ID_STATUS);
    for (int i = 0; i < fv_count(); i++) {
        wchar_t v[24]; wsprintfW(v, L"%S", fv_name(i));
        SendMessageW(item(ID_VLO), CB_ADDSTRING, 0, (LPARAM)v); SendMessageW(item(ID_VHI), CB_ADDSTRING, 0, (LPARAM)v);
    }
    preset();
    wchar_t p[MAX_PATH];
    GetPrivateProfileStringW(L"app", L"frpc", L"", p, MAX_PATH, settings); SetWindowTextW(item(ID_FRPC), p);
    GetPrivateProfileStringW(L"app", L"frps", L"", p, MAX_PATH, settings); SetWindowTextW(item(ID_FRPS), p);
    translate(); range_info();
}

static int pick(wchar_t *path, const wchar_t *filter, int save) {
    OPENFILENAMEW o = { sizeof o };
    o.hwndOwner = wnd; o.lpstrFilter = filter; o.lpstrFile = path; o.nMaxFile = MAX_PATH;
    o.Flags = OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o);
}
#define CFG_FILTER L"FRP config\0*.toml;*.ini;*.json;*.yaml;*.yml\0*.*\0*.*\0"

static char *read_file(const wchar_t *path) {
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return 0;
    DWORD n = GetFileSize(h, 0), got = 0;
    char *s = n < (1 << 19) ? malloc(n + 1) : 0;
    if (s && !ReadFile(h, s, n, &got, 0)) { free(s); s = 0; }
    CloseHandle(h);
    if (s) { s[got] = 0; if (got >= 3 && !memcmp(s, "\xEF\xBB\xBF", 3)) memmove(s, s + 3, got - 2); }
    return s;
}
static int write_file(const wchar_t *path, const char *s) {
    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) return 0;
    DWORD w, n = (DWORD)strlen(s);
    int ok = WriteFile(h, s, n, &w, 0) && w == n;
    CloseHandle(h); return ok;
}


static int may_discard(void);
static void open_file(const wchar_t *path);

static unsigned char *read_big(const wchar_t *path, size_t *n) {
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return 0;
    DWORD sz = GetFileSize(h, 0), got = 0;
    unsigned char *b = sz && sz < (160u << 20) ? malloc(sz + 1) : 0;
    if (b && !ReadFile(h, b, sz, &got, 0)) { free(b); b = 0; }
    CloseHandle(h);
    if (b) { b[got] = 0; *n = got; }
    return b;
}

/* run a program, wait up to 10 s, return its output (malloc) and exit code */
static char *run_capture(const wchar_t *exe, const wchar_t *args, DWORD *code) {
    wchar_t dir[MAX_PATH], out[MAX_PATH], cmd[3*MAX_PATH];
    static int seq;
    GetTempPathW(MAX_PATH - 40, dir);
    wsprintfW(out, L"%sfrpedit%u_%d.log", dir, GetCurrentProcessId(), ++seq);
    SECURITY_ATTRIBUTES sa = { sizeof sa, 0, TRUE };
    HANDLE h = CreateFileW(out, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, 0);
    STARTUPINFOW si = { sizeof si }; PROCESS_INFORMATION pi;
    si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = si.hStdError = h;
    wsprintfW(cmd, L"\"%s\" %s", exe, args);
    *code = 1;
    if (CreateProcessW(exe, cmd, 0, 0, TRUE, CREATE_NO_WINDOW, 0, 0, &si, &pi)) {
        if (WaitForSingleObject(pi.hProcess, 10000) != WAIT_OBJECT_0) TerminateProcess(pi.hProcess, 1);
        else GetExitCodeProcess(pi.hProcess, code);
        CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    }
    CloseHandle(h);
    char *s = read_file(out); DeleteFileW(out);
    return s;
}

/* before saving/checking: complain about parameters the selected frp versions do not know */
static int lint_ok(void) {
    char *t = text(); int ini = format(t), bad; char rep[3000] = "";
    if (ini < 0) { free(t); return 1; }
    bad = fv_lint(t, ini, role + 1, vlo, vhi, rep, sizeof rep, !en);
    free(t);
    if (!rep[0]) return 1;
    wchar_t *w = to16(rep), *m = malloc((wcslen(w) + 300) * sizeof *m), hd[160];
    wsprintfW(hd, T("frp %S - %S:\n\n", "frp %S - %S:\n\n"), fv_name(vlo), fv_name(vhi));
    lstrcpyW(m, hd); lstrcatW(m, w);
    if (bad) lstrcatW(m, T("\nThese parameters will not work on some selected frp versions. Continue anyway?",
                            "\nЭти параметры не заработают на части выбранных версий frp. Продолжить всё равно?"));
    int r = bad ? MessageBoxW(wnd, m, T("Version check", "Проверка версий"), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) : IDYES;
    if (!bad) MessageBoxW(wnd, m, T("Version check", "Проверка версий"), MB_OK | MB_ICONINFORMATION);
    free(w); free(m);
    return r == IDYES;
}

static const char *arch_name(const unsigned char *b, size_t n, int *pe) {
    *pe = 0;
    if (n > 0x40 && b[0] == 'M' && b[1] == 'Z') {
        unsigned o = b[0x3c] | b[0x3d] << 8 | b[0x3e] << 16;
        if (o + 6 < n && !memcmp(b + o, "PE\0\0", 4)) {
            unsigned m = b[o + 4] | b[o + 5] << 8; *pe = 1;
            return m == 0x14c ? "Windows x86" : m == 0x8664 ? "Windows x64" : m == 0xaa64 ? "Windows arm64" : m == 0x1c4 ? "Windows arm" : "Windows";
        }
    }
    if (n > 20 && !memcmp(b, "\x7f""ELF", 4)) {
        int le = b[5] == 1; unsigned m = le ? b[18] | b[19] << 8 : b[19] | b[18] << 8;
        switch (m) {
        case 3: return "Linux x86"; case 62: return "Linux x64"; case 40: return "Linux arm"; case 183: return "Linux arm64";
        case 8: return le ? "Linux mipsle (OpenWrt/ramips)" : "Linux mips (big-endian)";
        case 10: return "Linux mipsle"; case 243: return "Linux riscv64"; case 8 | 0x100: return "Linux mips";
        default: return "Linux";
        }
    }
    return NULL;
}

static void inspect_binary(const wchar_t *path) {
    size_t n; int pe; wchar_t m[400];
    unsigned char *b = read_big(path, &n);
    const char *arch = b ? arch_name(b, n, &pe) : NULL;
    if (!arch) { free(b); status(T("This file is not a program.", "Это не программа.")); return; }
    FvDetect d; fv_detect(b, n, &d);
    if (!d.role) {
        wsprintfW(m, T("%S: not a frp binary.", "%S: это не бинарник frp."), arch); status(m); free(b); return;
    }
    free(b);
    int exact = d.exact;
    if (pe) {                         /* a confirmed frp exe can say its version itself */
        DWORD code; char *o = run_capture(path, L"-v", &code);
        if (o && code == 0) { char v[32]; if (sscanf(o, "%31[0-9.]", v) == 1 && fv_find(v) >= 0) exact = fv_find(v); }
        free(o);
    }
    int lo = d.lo, hi = d.hi;
    if (exact >= 0) lo = hi = exact;
    role = d.role - 1; SendMessageW(item(ID_ROLE), CB_SETCURSEL, role, 0);
    set_range(lo, hi);
    target = 4; SendMessageW(item(ID_TARGET), CB_SETCURSEL, 4, 0);
    if (pe) SetWindowTextW(item(role ? ID_FRPS : ID_FRPC), path);
    range_changed();
    const char *os = hi <= fv_vista_max() ? "Vista+" : hi <= fv_win7_max() ? "Windows 7+" : "Windows 10+";
    if (exact >= 0) wsprintfW(m, T("%S %S, %S. Runs on %S. Fields adjusted to this version.", "%S %S, %S. Работает на %S. Поля подстроены под эту версию."),
                              role ? "frps" : "frpc", fv_name(exact), arch, os);
    else wsprintfW(m, T("%S %S - %S (exact version unknown), %S. Fields adjusted to this range.", "%S %S - %S (точная версия не определена), %S. Поля подстроены под этот диапазон."),
                   role ? "frps" : "frpc", fv_name(lo), fv_name(hi), arch);
    status(m);
}

static void drop(const wchar_t *path) {
    unsigned char h[4] = {0}; DWORD got = 0;
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    if (f == INVALID_HANDLE_VALUE) return;
    ReadFile(f, h, 4, &got, 0); CloseHandle(f);
    if (got >= 2 && ((h[0] == 'M' && h[1] == 'Z') || !memcmp(h, "\x7f""ELF", 4))) { SetCursor(LoadCursorW(0, (LPCWSTR)IDC_WAIT)); inspect_binary(path); }
    else if (may_discard()) open_file(path);
}

static void open_file(const wchar_t *path) {
    char *s = read_file(path);
    /* refuse non UTF-8 files: saving them would corrupt the text */
    if (!s || !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, 0, 0)) {
        MessageBoxW(wnd, T("Cannot read the file (it must be UTF-8, under 512 KB).",
            "Не удалось прочитать файл (нужна кодировка UTF-8, до 512 КБ)."), L"FRP", MB_ICONERROR);
        free(s); return;
    }
    lstrcpynW(curfile, path, MAX_PATH);
    set_text(s); dirty = 0;
    const wchar_t *b = wcsrchr(path, L'\\'); loading++; SetWindowTextW(item(ID_NAME), b ? b+1 : path); loading--;
    if (strstr(s, "bindPort") || strstr(s, "bind_port")) role = 1;
    else if (strstr(s, "serverAddr") || strstr(s, "server_addr")) role = 0;
    SendMessageW(item(ID_ROLE), CB_SETCURSEL, role, 0);
    int f = format(s);
    if (f == 0 && vlo < fv_toml_min()) {          /* TOML is read only by frp 0.52.0 and newer */
        set_range(fv_toml_min(), vhi < fv_toml_min() ? fv_count() - 1 : vhi);
        MessageBoxW(wnd, T("This is a TOML config: the frp range was moved to 0.52.0 and newer.\nOlder frp (Vista, Windows 7 before 0.52) needs INI.",
            "Это TOML-конфиг: диапазон frp сдвинут на 0.52.0 и новее.\nСтарый frp (Vista, часть Windows 7) читает только INI."), L"FRP", MB_ICONINFORMATION);
    }
    labels(); read_fields();
    { wchar_t m[200]; wsprintfW(m, T("Config detected: %S, %S.", "Определён конфиг: %S, %S."), role ? "frps (server)" : "frpc (client)",
        f == 1 ? "INI" : f == 0 ? "TOML" : "JSON/YAML (text only)"); status(m); }
    free(s);
}

static void save_as(void) {
    apply_fields();
    if (!lint_ok()) return;
    char *t = text(); wchar_t path[MAX_PATH] = L""; int ini = format(t);
    GetWindowTextW(item(ID_NAME), path, MAX_PATH - 8);
    if (!*path) lstrcpyW(path, role ? L"frps" : L"frpc");
    if (!wcschr(path, L'.')) lstrcatW(path, ini == 1 ? L".ini" : L".toml");
    if (pick(path, CFG_FILTER, 1)) {
        if (write_file(path, t)) {
            lstrcpynW(curfile, path, MAX_PATH); dirty = 0;
            const wchar_t *b = wcsrchr(path, L'\\'); loading++; SetWindowTextW(item(ID_NAME), b ? b+1 : path); loading--;
        } else MessageBoxW(wnd, T("Save failed.", "Не удалось сохранить."), L"FRP", MB_ICONERROR);
    }
    free(t);
}
static int may_discard(void) {
    return !dirty || MessageBoxW(wnd, T("Discard unsaved changes?", "Отменить несохранённые изменения?"),
                                 L"FRP", MB_YESNO | MB_ICONQUESTION) == IDYES;
}

/* run "<frp> verify -c <temp copy>" and show what it says */
static void check(void) {
    apply_fields();
    if (!lint_ok()) return;
    wchar_t exe[MAX_PATH], dir[MAX_PATH], cfg[MAX_PATH], args[MAX_PATH + 16];
    GetWindowTextW(item(role ? ID_FRPS : ID_FRPC), exe, MAX_PATH - 16);
    DWORD a = GetFileAttributesW(exe);
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY))
        lstrcatW(exe, role ? L"\\frps.exe" : L"\\frpc.exe");
    if (GetFileAttributesW(exe) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(wnd, T("Set the path to frpc/frps above first (or drop the exe onto the window).",
            "Сначала укажи путь к frpc/frps выше (или перетащи exe на окно)."), L"FRP", MB_ICONINFORMATION);
        return;
    }
    char *t = text();
    GetTempPathW(MAX_PATH - 40, dir);
    wsprintfW(cfg, L"%sfrpedit%u%s", dir, GetCurrentProcessId(), format(t) == 1 ? L".ini" : L".toml");
    write_file(cfg, t); free(t);
    wsprintfW(args, L"verify -c \"%s\"", cfg);
    DWORD code; char *s = run_capture(exe, args, &code);
    wchar_t *w = to16(s && *s ? s : "(no output)");
    MessageBoxW(wnd, w, code ? T("frp: errors", "frp: ошибки") : L"frp: OK", code ? MB_ICONERROR : MB_ICONINFORMATION);
    free(s); free(w); DeleteFileW(cfg);   /* the copy holds the token */
}

static void add_proxy(void) {
    char *name = get8(ID_F+20), *ip = get8(ID_F+21), *lp = get8(ID_F+22), *rp = get8(ID_F+23);
    char type[8]; const char *types[] = { "tcp", "udp", "http", "https" };
    strcpy(type, types[SendMessageW(item(ID_PTYPE), CB_GETCURSEL, 0, 0)]);
    apply_fields();
    char *t = text();
    if (!*name || !*lp || !*rp) MessageBoxW(wnd, T("Fill in name, local port and remote port/domain.",
        "Заполни имя, локальный порт и внешний порт/домен."), L"FRP", MB_ICONINFORMATION);
    else if (form_ok(t)) {
        char *n = cfg_add_proxy(t, format(t), name, type, ip, lp, rp);
        set_text(n); free(n); dirty = 1; read_fields();
    }
    free(t); free(name); free(ip); free(lp); free(rp);
}

static void save_settings(void) {
    wchar_t p[MAX_PATH], n[8];
    GetWindowTextW(item(ID_FRPC), p, MAX_PATH); WritePrivateProfileStringW(L"app", L"frpc", p, settings);
    GetWindowTextW(item(ID_FRPS), p, MAX_PATH); WritePrivateProfileStringW(L"app", L"frps", p, settings);
    wsprintfW(n, L"%d", en); WritePrivateProfileStringW(L"app", L"english", n, settings);
    wsprintfW(n, L"%d", target == 4 ? 0 : target); WritePrivateProfileStringW(L"app", L"target", n, settings);
}

static LRESULT CALLBACK child_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    WNDPROC o = (WNDPROC)GetPropW(h, L"orig");
    if (m == WM_DROPFILES) return SendMessageW(GetParent(h), m, w, l);
    return CallWindowProcW(o, h, m, w, l);
}
static BOOL CALLBACK accept_drops(HWND h, LPARAM l) {
    (void)l; DragAcceptFiles(h, TRUE);
    SetPropW(h, L"orig", (HANDLE)SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)child_proc));
    return TRUE;
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    wnd = h;
    switch (m) {
    case WM_CREATE: create(); DragAcceptFiles(h, TRUE); EnumChildWindows(h, accept_drops, 0); return 0;
    case WM_COMMAND: {
        int id = LOWORD(w), ev = HIWORD(w);
        if (id == ID_TEXT && ev == EN_CHANGE && !loading) dirty = 1;
        else if (id == ID_ROLE && ev == CBN_SELCHANGE) { role = (int)SendMessageW(item(id), CB_GETCURSEL, 0, 0); labels(); read_fields(); }
        else if (id == ID_TARGET && ev == CBN_SELCHANGE) { target = (int)SendMessageW(item(id), CB_GETCURSEL, 0, 0); preset(); range_changed(); }
        else if ((id == ID_VLO || id == ID_VHI) && ev == CBN_SELCHANGE) {
            vlo = (int)SendMessageW(item(ID_VLO), CB_GETCURSEL, 0, 0); vhi = (int)SendMessageW(item(ID_VHI), CB_GETCURSEL, 0, 0);
            if (vlo > vhi) { if (id == ID_VLO) vhi = vlo; else vlo = vhi; set_range(vlo, vhi); }
            target = 4; SendMessageW(item(ID_TARGET), CB_SETCURSEL, 4, 0);
            range_changed();
        }
        else if (id == ID_LANG) { en = !en; translate(); }
        else if (id == ID_APPLY) { char *t = text(); if (form_ok(t)) apply_fields(); free(t); }
        else if (id == ID_READ) read_fields();
        else if (id == ID_CHECK) check();
        else if (id == ID_PADD) add_proxy();
        else if (id == ID_SAVE) save_as();
        else if (id == ID_NEW && may_discard()) { curfile[0] = 0; set_text(""); set8(ID_NAME, ""); dirty = 0; read_fields(); }
        else if (id == ID_OPEN && may_discard()) { wchar_t p[MAX_PATH] = L""; if (pick(p, CFG_FILTER, 0)) open_file(p); }
        else if (id == ID_FRPC_B || id == ID_FRPS_B) {
            wchar_t p[MAX_PATH] = L"";
            if (pick(p, L"*.exe\0*.exe\0", 0)) SetWindowTextW(item(id - 1), p);
        }
        return 0; }
    case WM_DROPFILES: { wchar_t f[MAX_PATH]; DragQueryFileW((HDROP)w, 0, f, MAX_PATH); DragFinish((HDROP)w); drop(f); return 0; }
    case WM_CLOSE: if (may_discard()) { save_settings(); DestroyWindow(h); } return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR args, int show) {
    (void)prev; (void)args;
    int argc; wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    GetModuleFileNameW(0, settings, MAX_PATH - 8);
    wchar_t *dot = wcsrchr(settings, L'.'); if (dot) *dot = 0;
    lstrcatW(settings, L".ini");
    en = GetPrivateProfileIntW(L"app", L"english", PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_RUSSIAN, settings);
    target = GetPrivateProfileIntW(L"app", L"target", 0, settings) & 3;
    NONCLIENTMETRICSW nm = { sizeof nm };
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof nm, &nm, 0);
    font = CreateFontIndirectW(&nm.lfMessageFont);
    mono = CreateFontW(-13, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, FIXED_PITCH, L"Consolas");
    WNDCLASSW c = {0};
    c.lpfnWndProc = proc; c.hInstance = inst; c.lpszClassName = L"FrpCfgEdit";
    c.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); c.hIcon = LoadIconW(0, (LPCWSTR)IDI_APPLICATION);
    c.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassW(&c);
    RECT r = { 0, 0, 890, 580 };
    DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&r, st, FALSE);
    RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    int px = wa.left + (wa.right - wa.left - ww) / 2, py = wa.top + (wa.bottom - wa.top - wh) / 2;
    CreateWindowW(c.lpszClassName, L"FRP Config Editor 0.2.0", st, px < wa.left ? wa.left : px, py < wa.top ? wa.top : py,
                  ww, wh, 0, 0, inst, 0);
    ShowWindow(wnd, show);
    if (argv && argc > 1) drop(argv[1]);    /* file (config or frp binary) dropped onto the exe */
    MSG msg;
    while (GetMessageW(&msg, 0, 0, 0) > 0)
        if (!IsDialogMessageW(wnd, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}
