// Windows native helpers for capture: pointer position (active monitor by pointer),
// visible window enumeration (window snapping and CustomWindow), and child control bounds
// (DetectControls). Returns 0 / empty on non-Windows targets.
#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <dwmapi.h>
#include <math.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAP_SCREEN_MAX 16u

typedef HRESULT (WINAPI *PFN_CapGetDpiForMonitor)(HMONITOR, int, UINT *, UINT *);

static INIT_ONCE               g_cap_init_once = INIT_ONCE_STATIC_INIT;
static PFN_CapGetDpiForMonitor g_cap_get_dpi_for_monitor = NULL;

static BOOL CALLBACK cap_global_init_cb(PINIT_ONCE once, PVOID param, PVOID *ctx) {
    (void)once; (void)param; (void)ctx;
    (void)SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HMODULE shcore = LoadLibraryW(L"shcore.dll");
    if (shcore) {
        g_cap_get_dpi_for_monitor = (PFN_CapGetDpiForMonitor)(void *)GetProcAddress(shcore, "GetDpiForMonitor");
    }
    return TRUE;
}

static void cap_ensure_init(void) {
    InitOnceExecuteOnce(&g_cap_init_once, cap_global_init_cb, NULL, NULL);
}

static double cap_monitor_scale(HMONITOR mon) {
    if (mon && g_cap_get_dpi_for_monitor) {
        UINT dx = 96u, dy = 96u;
        // MDT_EFFECTIVE_DPI == 0
        if (SUCCEEDED(g_cap_get_dpi_for_monitor(mon, 0, &dx, &dy)) && dx >= 48u) {
            return (double)dx / 96.0;
        }
    }
    return 1.0;
}

typedef struct {
    HMONITOR mon[CAP_SCREEN_MAX];
    RECT     rc[CAP_SCREEN_MAX];
    double   scale[CAP_SCREEN_MAX];
    double   min_scale;
    uint32_t n;
} CapMonList;

static BOOL CALLBACK cap_collect_mon(HMONITOR mon, HDC dc, LPRECT rc, LPARAM lp) {
    (void)dc; (void)rc;
    CapMonList *l = (CapMonList *)lp;
    if (l->n >= CAP_SCREEN_MAX) return FALSE;
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi)) return TRUE;
    uint32_t idx = l->n++;
    l->mon[idx] = mon;
    l->rc[idx] = mi.rcMonitor;
    double sc = cap_monitor_scale(mon);
    if (!(sc > 0.0)) sc = 1.0;
    l->scale[idx] = sc;
    return TRUE;
}

// Matches pkg/ui/win/screen_win.c: EnumDisplayMonitors + smallest_scale.
static void cap_read_monitors(CapMonList *list) {
    memset(list, 0, sizeof(*list));
    list->min_scale = 1.0;
    (void)EnumDisplayMonitors(NULL, NULL, cap_collect_mon, (LPARAM)list);
    if (list->n == 0u) return;
    double s = list->scale[0];
    for (uint32_t i = 1u; i < list->n; i++) {
        if (list->scale[i] < s) s = list->scale[i];
    }
    list->min_scale = s > 0.0 ? s : 1.0;
}

// Converts physical screen coordinates into screen_win.c logical desktop points.
static void cap_mon_point_to_desk(const CapMonList *list, POINT p, double *ox, double *oy) {
    HMONITOR home = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
    for (uint32_t i = 0u; i < list->n; i++) {
        if (list->mon[i] == home) {
            double sc = list->scale[i];
            *ox = (double)llround((double)list->rc[i].left / list->min_scale) + (double)(p.x - list->rc[i].left) / sc;
            *oy = (double)llround((double)list->rc[i].top / list->min_scale) + (double)(p.y - list->rc[i].top) / sc;
            return;
        }
    }
    *ox = (double)p.x;
    *oy = (double)p.y;
}

// Matches blood_ui_screen_front_window in pkg/ui/win/screen_win.c.
static void cap_mon_rect_to_desk(const CapMonList *list, RECT r, double *ox, double *oy, double *ow, double *oh) {
    HMONITOR home = MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST);
    for (uint32_t i = 0u; i < list->n; i++) {
        if (list->mon[i] == home) {
            double sc = list->scale[i];
            *ox = (double)llround((double)list->rc[i].left / list->min_scale) + (double)(r.left - list->rc[i].left) / sc;
            *oy = (double)llround((double)list->rc[i].top / list->min_scale) + (double)(r.top - list->rc[i].top) / sc;
            *ow = (double)(r.right - r.left) / sc;
            *oh = (double)(r.bottom - r.top) / sc;
            return;
        }
    }
    *ox = (double)r.left;
    *oy = (double)r.top;
    *ow = (double)(r.right - r.left);
    *oh = (double)(r.bottom - r.top);
}

static int32_t cap_clamp_i32(double v) {
    if (v <= (double)INT32_MIN) return INT32_MIN;
    if (v >= (double)INT32_MAX) return INT32_MAX;
    return (int32_t)llround(v);
}

typedef struct {
    uint8_t *out;
    size_t cap;
    size_t len;
} CapBuf;

static void cap_put_byte(CapBuf *b, uint8_t c) {
    if (b->out && b->len < b->cap) b->out[b->len] = c;
    b->len++;
}

static void cap_put_raw(CapBuf *b, const char *s) {
    while (*s) cap_put_byte(b, (uint8_t)*s++);
}

static void cap_put_esc(CapBuf *b, const char *s) {
    while (*s) {
        unsigned char c = (unsigned char)*s++;
        if (c == '\\') { cap_put_byte(b, '\\'); cap_put_byte(b, '\\'); }
        else if (c == '\t') { cap_put_byte(b, '\\'); cap_put_byte(b, 't'); }
        else if (c == '\n') { cap_put_byte(b, '\\'); cap_put_byte(b, 'n'); }
        else if (c == '\r') { cap_put_byte(b, '\\'); cap_put_byte(b, 'r'); }
        else cap_put_byte(b, c);
    }
}

static void cap_put_i64(CapBuf *b, int64_t v) {
    char tmp[32];
    snprintf(tmp, sizeof(tmp), "%lld", (long long)v);
    cap_put_raw(b, tmp);
}

static void cap_put_f64(CapBuf *b, double v) {
    if (v == 0.0) v = 0.0;
    char tmp[48];
    snprintf(tmp, sizeof(tmp), "%.4f", v);
    cap_put_raw(b, tmp);
}

static char *cap_u16_to_u8(const wchar_t *ws, int wlen) {
    if (!ws || wlen <= 0) {
        char *e = (char *)malloc(1);
        if (e) e[0] = '\0';
        return e;
    }
    int need = WideCharToMultiByte(CP_UTF8, 0, ws, wlen, NULL, 0, NULL, NULL);
    if (need <= 0) {
        char *e = (char *)malloc(1);
        if (e) e[0] = '\0';
        return e;
    }
    char *s = (char *)malloc((size_t)need + 1);
    if (!s) return NULL;
    WideCharToMultiByte(CP_UTF8, 0, ws, wlen, s, need, NULL, NULL);
    s[need] = '\0';
    return s;
}

static int cap_is_cloaked(HWND h) {
    DWORD cloaked = 0;
    if (DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked)) == S_OK) {
        return cloaked != 0;
    }
    return 0;
}

static RECT cap_win_rect(HWND h) {
    RECT r = {0, 0, 0, 0};
    if (DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof(r)) == S_OK) {
        if (r.right > r.left && r.bottom > r.top) return r;
    }
    GetWindowRect(h, &r);
    return r;
}

static int cap_eq_icase(const char *a, const char *b) {
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a++;
        unsigned char cb = (unsigned char)*b++;
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca + 32);
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb + 32);
        if (ca != cb) return 0;
    }
    return *a == '\0' && *b == '\0';
}

int32_t blood_cap_cursor_pos(int32_t *out_xy, size_t len) {
    POINT p = {0, 0};
    if (!out_xy || len < 2) return 0;
    cap_ensure_init();
    if (!GetCursorPos(&p)) return 0;
    CapMonList mons;
    cap_read_monitors(&mons);
    double dx = 0.0, dy = 0.0;
    cap_mon_point_to_desk(&mons, p, &dx, &dy);
    out_xy[0] = cap_clamp_i32(dx);
    out_xy[1] = cap_clamp_i32(dy);
    return 1;
}

typedef struct {
    int64_t ignore_pid;
    const CapMonList *mons;
    CapBuf *buf;
} CapEnumCtx;

static BOOL CALLBACK cap_enum_win(HWND h, LPARAM lp) {
    CapEnumCtx *ctx = (CapEnumCtx *)lp;
    if (!IsWindowVisible(h) || cap_is_cloaked(h)) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (ctx->ignore_pid > 0 && (int64_t)pid == ctx->ignore_pid) return TRUE;
    RECT r = cap_win_rect(h);
    if (r.right <= r.left || r.bottom <= r.top) return TRUE;
    wchar_t cbuf[257];
    int cn = GetClassNameW(h, cbuf, 257);
    char *cls = cap_u16_to_u8(cbuf, cn > 0 ? cn : 0);
    if (cls && (cap_eq_icase(cls, "Progman") || cap_eq_icase(cls, "Button"))) {
        free(cls);
        return TRUE;
    }
    int tlen = GetWindowTextLengthW(h);
    char *title = NULL;
    if (tlen > 0) {
        wchar_t *tbuf = (wchar_t *)malloc(((size_t)tlen + 1) * sizeof(wchar_t));
        if (tbuf) {
            int tn = GetWindowTextW(h, tbuf, tlen + 1);
            title = cap_u16_to_u8(tbuf, tn > 0 ? tn : 0);
            free(tbuf);
        }
    }
    double dx = 0.0, dy = 0.0, dw = 0.0, dh = 0.0;
    cap_mon_rect_to_desk(ctx->mons, r, &dx, &dy, &dw, &dh);
    CapBuf *b = ctx->buf;
    cap_put_i64(b, (int64_t)(uintptr_t)h); cap_put_byte(b, '\t');
    cap_put_i64(b, (int64_t)pid); cap_put_byte(b, '\t');
    cap_put_f64(b, dx); cap_put_byte(b, '\t');
    cap_put_f64(b, dy); cap_put_byte(b, '\t');
    cap_put_f64(b, dw); cap_put_byte(b, '\t');
    cap_put_f64(b, dh); cap_put_byte(b, '\t');
    cap_put_esc(b, cls ? cls : ""); cap_put_byte(b, '\t');
    cap_put_esc(b, title ? title : ""); cap_put_byte(b, '\n');
    free(title);
    free(cls);
    return TRUE;
}

size_t blood_cap_list_windows(int64_t ignore_pid, uint8_t *out, size_t cap) {
    cap_ensure_init();
    CapMonList mons;
    cap_read_monitors(&mons);
    CapBuf b = {out, cap, 0};
    CapEnumCtx ctx = {ignore_pid, &mons, &b};
    EnumWindows(cap_enum_win, (LPARAM)&ctx);
    return b.len;
}

typedef struct {
    const CapMonList *mons;
    CapBuf *buf;
} CapChildCtx;

static BOOL CALLBACK cap_enum_child(HWND h, LPARAM lp) {
    CapChildCtx *ctx = (CapChildCtx *)lp;
    if (!IsWindowVisible(h)) return TRUE;
    RECT r = {0, 0, 0, 0};
    if (!GetWindowRect(h, &r) || r.right <= r.left || r.bottom <= r.top) return TRUE;
    double dx = 0.0, dy = 0.0, dw = 0.0, dh = 0.0;
    cap_mon_rect_to_desk(ctx->mons, r, &dx, &dy, &dw, &dh);
    CapBuf *b = ctx->buf;
    cap_put_f64(b, dx); cap_put_byte(b, '\t');
    cap_put_f64(b, dy); cap_put_byte(b, '\t');
    cap_put_f64(b, dw); cap_put_byte(b, '\t');
    cap_put_f64(b, dh); cap_put_byte(b, '\n');
    return TRUE;
}

size_t blood_cap_list_controls(int64_t handle, uint8_t *out, size_t cap) {
    HWND h = (HWND)(uintptr_t)handle;
    if (!h || !IsWindow(h)) return 0;
    cap_ensure_init();
    CapMonList mons;
    cap_read_monitors(&mons);
    CapBuf b = {out, cap, 0};
    CapChildCtx ctx = {&mons, &b};
    EnumChildWindows(h, cap_enum_child, (LPARAM)&ctx);
    return b.len;
}

#else

#include <stdint.h>
#include <stddef.h>

int32_t blood_cap_cursor_pos(int32_t *out_xy, size_t len) { (void)out_xy; (void)len; return 0; }
size_t blood_cap_list_windows(int64_t ignore_pid, uint8_t *out, size_t cap) { (void)ignore_pid; (void)out; (void)cap; return 0; }
size_t blood_cap_list_controls(int64_t handle, uint8_t *out, size_t cap) { (void)handle; (void)out; (void)cap; return 0; }

#endif
