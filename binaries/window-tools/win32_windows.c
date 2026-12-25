// Windows live backend for window-tools (Inspect Window, TopMost, Opacity, Borderless).
// Matches ShareX Canary sharex-tools/src/sys/inspect_window/windows.rs and borderless_window.rs.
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
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t *out;
    size_t cap;
    size_t len;
} WtBuf;

static void wt_put_byte(WtBuf *b, uint8_t c) {
    if (b->out && b->len < b->cap) {
        b->out[b->len] = c;
    }
    b->len++;
}

static void wt_put_raw(WtBuf *b, const char *s) {
    while (*s) {
        wt_put_byte(b, (uint8_t)*s++);
    }
}

static void wt_put_escaped(WtBuf *b, const char *s) {
    while (*s) {
        unsigned char c = (unsigned char)*s++;
        if (c == '\\') { wt_put_byte(b, '\\'); wt_put_byte(b, '\\'); }
        else if (c == '\t') { wt_put_byte(b, '\\'); wt_put_byte(b, 't'); }
        else if (c == '\n') { wt_put_byte(b, '\\'); wt_put_byte(b, 'n'); }
        else if (c == '\r') { wt_put_byte(b, '\\'); wt_put_byte(b, 'r'); }
        else { wt_put_byte(b, c); }
    }
}

static void wt_put_i64(WtBuf *b, int64_t v) {
    char tmp[32];
    snprintf(tmp, sizeof(tmp), "%lld", (long long)v);
    wt_put_raw(b, tmp);
}

static void wt_put_u32(WtBuf *b, uint32_t v) {
    char tmp[32];
    snprintf(tmp, sizeof(tmp), "%u", (unsigned)v);
    wt_put_raw(b, tmp);
}

static void wt_put_rect(WtBuf *b, RECT r) {
    wt_put_i64(b, r.left);
    wt_put_byte(b, ',');
    wt_put_i64(b, r.top);
    wt_put_byte(b, ',');
    wt_put_i64(b, r.right - r.left);
    wt_put_byte(b, ',');
    wt_put_i64(b, r.bottom - r.top);
}

static void wt_put_kv(WtBuf *b, const char *k, const char *v) {
    wt_put_raw(b, k);
    wt_put_byte(b, '=');
    wt_put_escaped(b, v ? v : "");
    wt_put_byte(b, '\n');
}

static char *wt_utf16_to_utf8(const wchar_t *ws, int wlen) {
    if (!ws || wlen <= 0) {
        char *empty = (char *)malloc(1);
        if (empty) empty[0] = '\0';
        return empty;
    }
    int need = WideCharToMultiByte(CP_UTF8, 0, ws, wlen, NULL, 0, NULL, NULL);
    if (need <= 0) {
        char *empty = (char *)malloc(1);
        if (empty) empty[0] = '\0';
        return empty;
    }
    char *s = (char *)malloc((size_t)need + 1);
    if (!s) return NULL;
    int written = WideCharToMultiByte(CP_UTF8, 0, ws, wlen, s, need, NULL, NULL);
    if (written <= 0 || written > need) {
        free(s);
        char *empty = (char *)malloc(1);
        if (empty) empty[0] = '\0';
        return empty;
    }
    s[written] = '\0';
    return s;
}

static char *wt_window_text(HWND h) {
    int len = GetWindowTextLengthW(h);
    if (len <= 0) return wt_utf16_to_utf8(NULL, 0);
    wchar_t *wbuf = (wchar_t *)malloc(((size_t)len + 1) * sizeof(wchar_t));
    if (!wbuf) return wt_utf16_to_utf8(NULL, 0);
    int n = GetWindowTextW(h, wbuf, len + 1);
    char *out = wt_utf16_to_utf8(wbuf, n > 0 ? n : 0);
    free(wbuf);
    return out;
}

static char *wt_class_name(HWND h) {
    wchar_t wbuf[257];
    int n = GetClassNameW(h, wbuf, 257);
    return wt_utf16_to_utf8(wbuf, n > 0 ? n : 0);
}

static int wt_is_blank(const char *s) {
    if (!s) return 1;
    while (*s) {
        if (*s != ' ' && *s != '\t' && *s != '\r' && *s != '\n') return 0;
        s++;
    }
    return 1;
}

static int wt_is_cloaked(HWND h) {
    DWORD cloaked = 0;
    if (DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked)) == S_OK) {
        return cloaked != 0;
    }
    return 0;
}

static RECT wt_window_rect(HWND h) {
    RECT r = {0, 0, 0, 0};
    if (DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof(r)) == S_OK) {
        if (r.right > r.left && r.bottom > r.top) return r;
    }
    GetWindowRect(h, &r);
    return r;
}

static RECT wt_client_rect(HWND h) {
    RECT r = {0, 0, 0, 0};
    GetClientRect(h, &r);
    POINT p = {r.left, r.top};
    ClientToScreen(h, &p);
    RECT out = {p.x, p.y, p.x + (r.right - r.left), p.y + (r.bottom - r.top)};
    return out;
}

static uint32_t wt_pid(HWND h) {
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    return (uint32_t)pid;
}

static void wt_process_names(uint32_t pid, char **out_stem, char **out_file) {
    *out_stem = NULL;
    *out_file = NULL;
    if (pid == 0) return;
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc) return;
    wchar_t wbuf[1024];
    DWORD len = 1024;
    if (QueryFullProcessImageNameW(proc, 0, wbuf, &len) && len > 0) {
        char *full = wt_utf16_to_utf8(wbuf, (int)len);
        if (full) {
            const char *slash = strrchr(full, '\\');
            const char *fslash = strrchr(full, '/');
            const char *base = full;
            if (slash && slash + 1 > base) base = slash + 1;
            if (fslash && fslash + 1 > base) base = fslash + 1;
            *out_file = _strdup(base);
            const char *dot = strrchr(base, '.');
            if (dot && dot > base) {
                size_t slen = (size_t)(dot - base);
                char *stem = (char *)malloc(slen + 1);
                if (stem) {
                    memcpy(stem, base, slen);
                    stem[slen] = '\0';
                    *out_stem = stem;
                }
            } else {
                *out_stem = _strdup(base);
            }
            free(full);
        }
    }
    CloseHandle(proc);
}

static int wt_eq_icase(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a++;
        unsigned char cb = (unsigned char)*b++;
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca + 32);
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb + 32);
        if (ca != cb) return 0;
    }
    return *a == '\0' && *b == '\0';
}

typedef struct {
    int64_t ignore_pid;
    WtBuf *buf;
} WtEnumCtx;

static BOOL CALLBACK wt_enum_cb(HWND h, LPARAM lp) {
    WtEnumCtx *ctx = (WtEnumCtx *)lp;
    if (!IsWindowVisible(h) || wt_is_cloaked(h)) return TRUE;
    uint32_t pid = wt_pid(h);
    if (ctx->ignore_pid > 0 && (int64_t)pid == ctx->ignore_pid) return TRUE;
    RECT r = wt_window_rect(h);
    if (r.right <= r.left || r.bottom <= r.top) return TRUE;
    char *cls = wt_class_name(h);
    if (wt_eq_icase(cls, "Progman") || wt_eq_icase(cls, "Button")) {
        free(cls);
        return TRUE;
    }
    char *title = wt_window_text(h);
    if (wt_is_blank(title)) {
        free(title);
        free(cls);
        return TRUE;
    }
    char *stem = NULL;
    char *file = NULL;
    wt_process_names(pid, &stem, &file);

    WtBuf *b = ctx->buf;
    wt_put_i64(b, (int64_t)(uintptr_t)h);
    wt_put_byte(b, '\t');
    wt_put_i64(b, r.left);
    wt_put_byte(b, '\t');
    wt_put_i64(b, r.top);
    wt_put_byte(b, '\t');
    wt_put_i64(b, r.right - r.left);
    wt_put_byte(b, '\t');
    wt_put_i64(b, r.bottom - r.top);
    wt_put_byte(b, '\t');
    wt_put_escaped(b, title ? title : "");
    wt_put_byte(b, '\t');
    wt_put_escaped(b, cls ? cls : "");
    wt_put_byte(b, '\t');
    wt_put_escaped(b, stem ? stem : "");
    wt_put_byte(b, '\n');

    free(stem);
    free(file);
    free(title);
    free(cls);
    return TRUE;
}

int32_t blood_wt_available(void) {
    return 1;
}

size_t blood_wt_list(int64_t ignore_pid, uint8_t *out, size_t cap) {
    WtBuf b = {out, cap, 0};
    WtEnumCtx ctx = {ignore_pid, &b};
    EnumWindows(wt_enum_cb, (LPARAM)&ctx);
    return b.len;
}

int64_t blood_wt_active(void) {
    HWND h = GetForegroundWindow();
    return (int64_t)(uintptr_t)h;
}

size_t blood_wt_details(int64_t handle, uint8_t *out, size_t cap) {
    HWND h = (HWND)(uintptr_t)handle;
    if (!h || !IsWindow(h)) return 0;

    WtBuf b = {out, cap, 0};
    char *title = wt_window_text(h);
    char *cls = wt_class_name(h);
    uint32_t pid = wt_pid(h);
    char *stem = NULL;
    char *file = NULL;
    wt_process_names(pid, &stem, &file);
    RECT r = wt_window_rect(h);
    RECT cr = wt_client_rect(h);
    uint32_t style = (uint32_t)GetWindowLongPtrW(h, GWL_STYLE);
    uint32_t ex_style = (uint32_t)GetWindowLongPtrW(h, GWL_EXSTYLE);
    int top_most = (ex_style & WS_EX_TOPMOST) != 0;
    BYTE alpha = 255;
    if (ex_style & WS_EX_LAYERED) {
        if (!GetLayeredWindowAttributes(h, NULL, &alpha, NULL)) {
            alpha = 255;
        }
    }
    int minimized = IsIconic(h) != 0;
    RECT mon_r = r;
    RECT work_r = r;
    HMONITOR mon = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
    if (mon) {
        MONITORINFO mi;
        memset(&mi, 0, sizeof(mi));
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(mon, &mi)) {
            mon_r = mi.rcMonitor;
            work_r = mi.rcWork;
        }
    }

    wt_put_kv(&b, "title", title ? title : "");
    wt_put_kv(&b, "class", cls ? cls : "");
    wt_put_kv(&b, "instance", "");
    wt_put_kv(&b, "proc", stem ? stem : "");
    wt_put_kv(&b, "file", file ? file : "");
    wt_put_raw(&b, "pid="); wt_put_u32(&b, pid); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "rect="); wt_put_rect(&b, r); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "client="); wt_put_rect(&b, cr); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "style="); wt_put_u32(&b, style); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "ex_style="); wt_put_u32(&b, ex_style); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "top_most="); wt_put_i64(&b, top_most ? 1 : 0); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "opacity="); wt_put_u32(&b, (uint32_t)alpha); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "minimized="); wt_put_i64(&b, minimized ? 1 : 0); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "mon="); wt_put_rect(&b, mon_r); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "work="); wt_put_rect(&b, work_r); wt_put_byte(&b, '\n');
    wt_put_kv(&b, "types", "");
    wt_put_kv(&b, "states", "");

    free(stem);
    free(file);
    free(title);
    free(cls);
    return b.len;
}

int32_t blood_wt_set_topmost(int64_t handle, int32_t on) {
    HWND h = (HWND)(uintptr_t)handle;
    if (!h || !IsWindow(h)) return 0;
    HWND after = on ? HWND_TOPMOST : HWND_NOTOPMOST;
    return SetWindowPos(h, after, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE) ? 1 : 0;
}

int32_t blood_wt_set_opacity(int64_t handle, int32_t alpha) {
    HWND h = (HWND)(uintptr_t)handle;
    if (!h || !IsWindow(h)) return 0;
    if (alpha < 0) alpha = 0;
    if (alpha > 255) alpha = 255;
    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    if (alpha < 255) {
        SetWindowLongPtrW(h, GWL_EXSTYLE, ex | WS_EX_LAYERED);
        return SetLayeredWindowAttributes(h, 0, (BYTE)alpha, LWA_ALPHA) ? 1 : 0;
    }
    SetLastError(0);
    LONG_PTR prev = SetWindowLongPtrW(h, GWL_EXSTYLE, ex & ~(LONG_PTR)WS_EX_LAYERED);
    if (prev == 0 && GetLastError() != 0) {
        return 0;
    }
    return 1;
}

int32_t blood_wt_set_borderless(
    int64_t handle,
    uint32_t style,
    uint32_t ex_style,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h_px,
    int32_t restore_first,
    int32_t has_rect
) {
    HWND h = (HWND)(uintptr_t)handle;
    if (!h || !IsWindow(h)) return 0;
    if (restore_first && IsIconic(h)) {
        ShowWindow(h, SW_RESTORE);
    }
    SetWindowLongPtrW(h, GWL_STYLE, (LONG_PTR)style);
    SetWindowLongPtrW(h, GWL_EXSTYLE, (LONG_PTR)ex_style);
    UINT flags = SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_NOZORDER;
    if (!has_rect) {
        flags |= SWP_NOMOVE | SWP_NOSIZE;
    }
    return SetWindowPos(h, NULL, x, y, w, h_px, flags) ? 1 : 0;
}

int64_t blood_wt_window_at_point(int32_t x, int32_t y, int64_t ignored) {
    POINT p = {x, y};
    HWND h = WindowFromPoint(p);
    if (!h) return 0;
    HWND root = GetAncestor(h, GA_ROOT);
    if (root) h = root;
    int64_t val = (int64_t)(uintptr_t)h;
    return val == ignored ? 0 : val;
}

#else

#include <stdint.h>
#include <stddef.h>

int32_t blood_wt_available(void) { return 0; }
size_t blood_wt_list(int64_t ignore_pid, uint8_t *out, size_t cap) { (void)ignore_pid; (void)out; (void)cap; return 0; }
int64_t blood_wt_active(void) { return 0; }
size_t blood_wt_details(int64_t handle, uint8_t *out, size_t cap) { (void)handle; (void)out; (void)cap; return 0; }
int32_t blood_wt_set_topmost(int64_t handle, int32_t on) { (void)handle; (void)on; return 0; }
int32_t blood_wt_set_opacity(int64_t handle, int32_t alpha) { (void)handle; (void)alpha; return 0; }
int32_t blood_wt_set_borderless(
    int64_t handle,
    uint32_t style,
    uint32_t ex_style,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h_px,
    int32_t restore_first,
    int32_t has_rect
) {
    (void)handle; (void)style; (void)ex_style; (void)x; (void)y;
    (void)w; (void)h_px; (void)restore_first; (void)has_rect;
    return 0;
}
int64_t blood_wt_window_at_point(int32_t x, int32_t y, int64_t ignored) { (void)x; (void)y; (void)ignored; return 0; }

#endif // _WIN32
