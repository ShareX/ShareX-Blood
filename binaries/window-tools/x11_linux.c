// Linux X11 live backend for window-tools (EWMH client list, properties, TopMost, Opacity).
// Returns unavailable on Wayland sessions so XWayland is never mistaken for an X11 desktop.
#ifdef __linux__

#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <limits.h>

typedef struct {
    uint8_t *out;
    size_t cap;
    size_t len;
} WtBuf;

static int wt_x_failed = 0;

static int wt_x_error_handler(Display *dpy, XErrorEvent *ev) {
    (void)dpy;
    (void)ev;
    wt_x_failed = 1;
    return 0;
}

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

static void wt_put_rect(WtBuf *b, int32_t x, int32_t y, int32_t w, int32_t h) {
    wt_put_i64(b, x); wt_put_byte(b, ',');
    wt_put_i64(b, y); wt_put_byte(b, ',');
    wt_put_i64(b, w); wt_put_byte(b, ',');
    wt_put_i64(b, h);
}

static void wt_put_kv(WtBuf *b, const char *k, const char *v) {
    wt_put_raw(b, k);
    wt_put_byte(b, '=');
    wt_put_escaped(b, v ? v : "");
    wt_put_byte(b, '\n');
}

static int wt_is_wayland(void) {
    const char *wl = getenv("WAYLAND_DISPLAY");
    return wl && wl[0] != '\0';
}

static int wt_is_blank(const char *s) {
    if (!s) return 1;
    while (*s) {
        if (*s != ' ' && *s != '\t' && *s != '\r' && *s != '\n') return 0;
        s++;
    }
    return 1;
}

static Display *wt_open_x(void) {
    if (wt_is_wayland()) return NULL;
    return XOpenDisplay(NULL);
}

static unsigned char *wt_get_prop(
    Display *dpy, Window w, Atom prop, unsigned long max_words,
    Atom *actual_type, int *actual_fmt, unsigned long *nitems
) {
    unsigned long bytes_after = 0;
    unsigned char *data = NULL;
    wt_x_failed = 0;
    int (*old)(Display *, XErrorEvent *) = XSetErrorHandler(wt_x_error_handler);
    int rc = XGetWindowProperty(
        dpy, w, prop, 0, (long)max_words, False, AnyPropertyType,
        actual_type, actual_fmt, nitems, &bytes_after, &data
    );
    XSync(dpy, False);
    XSetErrorHandler(old);
    if (rc != Success || wt_x_failed || !data || *actual_type == None) {
        if (data) XFree(data);
        *nitems = 0;
        return NULL;
    }
    return data;
}

static char *wt_dup_latin1(const unsigned char *bytes, size_t n) {
    while (n > 0 && bytes[n - 1] == '\0') n--;
    char *out = (char *)malloc(n * 2 + 1);
    if (!out) return NULL;
    size_t j = 0;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = bytes[i];
        if (c < 0x80) {
            out[j++] = (char)c;
        } else {
            out[j++] = (char)(0xC0 | (c >> 6));
            out[j++] = (char)(0x80 | (c & 0x3F));
        }
    }
    out[j] = '\0';
    return out;
}

static char *wt_dup_utf8(const unsigned char *bytes, size_t n) {
    while (n > 0 && bytes[n - 1] == '\0') n--;
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, bytes, n);
    out[n] = '\0';
    return out;
}

static char *wt_x_title(Display *dpy, Window w, Atom net_wm_name) {
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0;
    unsigned char *data = wt_get_prop(dpy, w, net_wm_name, 1024, &type, &fmt, &n);
    if (data && fmt == 8 && n > 0) {
        char *s = (type == XA_STRING) ? wt_dup_latin1(data, n) : wt_dup_utf8(data, n);
        XFree(data);
        if (s && s[0] != '\0') return s;
        free(s);
    } else if (data) {
        XFree(data);
    }
    data = wt_get_prop(dpy, w, XA_WM_NAME, 1024, &type, &fmt, &n);
    if (data && fmt == 8 && n > 0) {
        char *s = (type == XA_STRING) ? wt_dup_latin1(data, n) : wt_dup_utf8(data, n);
        XFree(data);
        return s ? s : wt_dup_utf8((const unsigned char *)"", 0);
    }
    if (data) XFree(data);
    return wt_dup_utf8((const unsigned char *)"", 0);
}

static void wt_x_wm_class(Display *dpy, Window w, char **out_inst, char **out_cls) {
    *out_inst = NULL;
    *out_cls = NULL;
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0;
    unsigned char *data = wt_get_prop(dpy, w, XA_WM_CLASS, 256, &type, &fmt, &n);
    if (!data || fmt != 8 || n == 0) {
        if (data) XFree(data);
        *out_inst = wt_dup_utf8((const unsigned char *)"", 0);
        *out_cls = wt_dup_utf8((const unsigned char *)"", 0);
        return;
    }
    size_t sep = 0;
    while (sep < n && data[sep] != 0) sep++;
    *out_inst = wt_dup_latin1(data, sep);
    if (sep + 1 < n) {
        size_t start = sep + 1;
        size_t end = start;
        while (end < n && data[end] != 0) end++;
        *out_cls = wt_dup_latin1(data + start, end - start);
    } else {
        *out_cls = wt_dup_utf8((const unsigned char *)"", 0);
    }
    XFree(data);
}

static uint32_t wt_x_pid(Display *dpy, Window w, Atom net_wm_pid) {
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0;
    unsigned char *data = wt_get_prop(dpy, w, net_wm_pid, 1, &type, &fmt, &n);
    uint32_t pid = 0;
    if (data && fmt == 32 && n >= 1) {
        unsigned long *vals = (unsigned long *)data;
        pid = (uint32_t)vals[0];
    }
    if (data) XFree(data);
    return pid;
}

static int wt_x_is_local(Display *dpy, Window w, Atom client_machine) {
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0;
    unsigned char *data = wt_get_prop(dpy, w, client_machine, 64, &type, &fmt, &n);
    if (!data || fmt != 8 || n == 0) {
        if (data) XFree(data);
        return 1;
    }
    char *machine = wt_dup_latin1(data, n);
    XFree(data);
    if (!machine || machine[0] == '\0') {
        free(machine);
        return 1;
    }
    char host[256];
    memset(host, 0, sizeof(host));
    int ok = (gethostname(host, sizeof(host) - 1) == 0);
    int same = !ok || (strcasecmp(machine, host) == 0);
    free(machine);
    return same;
}

static void wt_x_proc_info(uint32_t pid, char **out_name, char **out_file) {
    *out_name = wt_dup_utf8((const unsigned char *)"", 0);
    *out_file = wt_dup_utf8((const unsigned char *)"", 0);
    if (pid == 0) return;

    char path[64];
    char comm[128];
    memset(comm, 0, sizeof(comm));
    snprintf(path, sizeof(path), "/proc/%u/comm", (unsigned)pid);
    FILE *f = fopen(path, "r");
    if (f) {
        if (fgets(comm, sizeof(comm), f)) {
            size_t l = strlen(comm);
            while (l > 0 && (comm[l - 1] == '\n' || comm[l - 1] == '\r')) comm[--l] = '\0';
        }
        fclose(f);
    }

    char exe[PATH_MAX];
    memset(exe, 0, sizeof(exe));
    snprintf(path, sizeof(path), "/proc/%u/exe", (unsigned)pid);
    ssize_t rl = readlink(path, exe, sizeof(exe) - 1);
    const char *base = "";
    char base_buf[PATH_MAX];
    if (rl > 0) {
        exe[rl] = '\0';
        const char *slash = strrchr(exe, '/');
        const char *raw = slash ? slash + 1 : exe;
        snprintf(base_buf, sizeof(base_buf), "%s", raw);
        const char *suf = " (deleted)";
        size_t bl = strlen(base_buf);
        size_t sl = strlen(suf);
        if (bl > sl && strcmp(base_buf + bl - sl, suf) == 0) {
            base_buf[bl - sl] = '\0';
        }
        base = base_buf;
    }

    free(*out_file);
    *out_file = wt_dup_utf8((const unsigned char *)base, strlen(base));
    free(*out_name);
    if (strlen(comm) >= 15 && strlen(base) > strlen(comm) && strncmp(base, comm, strlen(comm)) == 0) {
        *out_name = wt_dup_utf8((const unsigned char *)base, strlen(base));
    } else {
        *out_name = wt_dup_utf8((const unsigned char *)comm, strlen(comm));
    }
}

static int wt_x_client_rect(Display *dpy, Window root, Window w, int32_t *x, int32_t *y, int32_t *rw, int32_t *rh) {
    Window out_root = 0;
    int gx = 0, gy = 0;
    unsigned int gw = 0, gh = 0, bw = 0, depth = 0;
    wt_x_failed = 0;
    int (*old)(Display *, XErrorEvent *) = XSetErrorHandler(wt_x_error_handler);
    Status s1 = XGetGeometry(dpy, w, &out_root, &gx, &gy, &gw, &gh, &bw, &depth);
    int tx = 0, ty = 0;
    Window child = 0;
    Status s2 = s1 ? XTranslateCoordinates(dpy, w, root, 0, 0, &tx, &ty, &child) : 0;
    XSync(dpy, False);
    XSetErrorHandler(old);
    if (!s1 || !s2 || wt_x_failed) return 0;
    *x = tx;
    *y = ty;
    *rw = (int32_t)gw;
    *rh = (int32_t)gh;
    return 1;
}

static void wt_x_frame_rect(
    Display *dpy, Window w, Atom net_frame_extents,
    int32_t cx, int32_t cy, int32_t cw, int32_t ch,
    int32_t *fx, int32_t *fy, int32_t *fw, int32_t *fh
) {
    int32_t l = 0, r = 0, t = 0, b = 0;
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0;
    unsigned char *data = wt_get_prop(dpy, w, net_frame_extents, 4, &type, &fmt, &n);
    if (data && fmt == 32 && n >= 4) {
        unsigned long *vals = (unsigned long *)data;
        unsigned long cap = (unsigned long)(INT32_MAX / 4);
        l = (int32_t)(vals[0] > cap ? cap : vals[0]);
        r = (int32_t)(vals[1] > cap ? cap : vals[1]);
        t = (int32_t)(vals[2] > cap ? cap : vals[2]);
        b = (int32_t)(vals[3] > cap ? cap : vals[3]);
    }
    if (data) XFree(data);
    *fx = cx - l;
    *fy = cy - t;
    *fw = cw + l + r;
    *fh = ch + t + b;
}

static Window *wt_x_clients(Display *dpy, Window root, Atom stacking, Atom plain, unsigned long *out_n) {
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0;
    unsigned char *data = wt_get_prop(dpy, root, stacking, 4096, &type, &fmt, &n);
    if (!data || fmt != 32 || n == 0) {
        if (data) XFree(data);
        data = wt_get_prop(dpy, root, plain, 4096, &type, &fmt, &n);
    }
    if (!data || fmt != 32 || n == 0) {
        if (data) XFree(data);
        *out_n = 0;
        return NULL;
    }
    Window *list = (Window *)malloc(n * sizeof(Window));
    if (!list) {
        XFree(data);
        *out_n = 0;
        return NULL;
    }
    unsigned long *vals = (unsigned long *)data;
    // Reverse so frontmost windows come first.
    for (unsigned long i = 0; i < n; i++) {
        list[i] = (Window)vals[n - 1 - i];
    }
    XFree(data);
    *out_n = n;
    return list;
}

static int wt_x_has_atom(Display *dpy, Window w, Atom prop, Atom target) {
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0;
    unsigned char *data = wt_get_prop(dpy, w, prop, 64, &type, &fmt, &n);
    int found = 0;
    if (data && fmt == 32) {
        unsigned long *vals = (unsigned long *)data;
        for (unsigned long i = 0; i < n; i++) {
            if ((Atom)vals[i] == target) { found = 1; break; }
        }
    }
    if (data) XFree(data);
    return found;
}

static char *wt_x_atom_names(Display *dpy, Window w, Atom prop) {
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0;
    unsigned char *data = wt_get_prop(dpy, w, prop, 64, &type, &fmt, &n);
    if (!data || fmt != 32 || n == 0) {
        if (data) XFree(data);
        return wt_dup_utf8((const unsigned char *)"", 0);
    }
    unsigned long *vals = (unsigned long *)data;
    size_t cap = 256, len = 0;
    char *out = (char *)malloc(cap);
    if (!out) { XFree(data); return NULL; }
    out[0] = '\0';
    for (unsigned long i = 0; i < n; i++) {
        Atom atom = (Atom)vals[i];
        if (atom == None) continue;
        wt_x_failed = 0;
        int (*old)(Display *, XErrorEvent *) = XSetErrorHandler(wt_x_error_handler);
        char *name = XGetAtomName(dpy, atom);
        XSync(dpy, False);
        XSetErrorHandler(old);
        if (wt_x_failed || !name) {
            if (name) XFree(name);
            continue;
        }
        size_t nl = strlen(name);
        if (len + nl + 2 > cap) {
            cap = (cap + nl + 2) * 2;
            char *next = (char *)realloc(out, cap);
            if (!next) { XFree(name); break; }
            out = next;
        }
        if (len > 0) out[len++] = '|';
        memcpy(out + len, name, nl);
        len += nl;
        out[len] = '\0';
        XFree(name);
    }
    XFree(data);
    return out;
}

int32_t blood_wt_available(void) {
    Display *dpy = wt_open_x();
    if (!dpy) return 0;
    XCloseDisplay(dpy);
    return 1;
}

size_t blood_wt_list(int64_t ignore_pid, uint8_t *out, size_t cap) {
    Display *dpy = wt_open_x();
    if (!dpy) return 0;
    Window root = DefaultRootWindow(dpy);
    Atom a_stack = XInternAtom(dpy, "_NET_CLIENT_LIST_STACKING", False);
    Atom a_plain = XInternAtom(dpy, "_NET_CLIENT_LIST", False);
    Atom a_name = XInternAtom(dpy, "_NET_WM_NAME", False);
    Atom a_pid = XInternAtom(dpy, "_NET_WM_PID", False);
    Atom a_wtype = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
    Atom a_desk = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
    Atom a_dock = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DOCK", False);
    Atom a_ext = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
    Atom a_mach = XInternAtom(dpy, "WM_CLIENT_MACHINE", False);

    WtBuf b = {out, cap, 0};
    unsigned long n = 0;
    Window *clients = wt_x_clients(dpy, root, a_stack, a_plain, &n);
    for (unsigned long i = 0; i < n; i++) {
        Window w = clients[i];
        if (wt_x_has_atom(dpy, w, a_wtype, a_desk) || wt_x_has_atom(dpy, w, a_wtype, a_dock)) continue;
        int32_t cx = 0, cy = 0, cw = 0, ch = 0;
        if (!wt_x_client_rect(dpy, root, w, &cx, &cy, &cw, &ch) || cw <= 0 || ch <= 0) continue;
        char *title = wt_x_title(dpy, w, a_name);
        if (wt_is_blank(title)) { free(title); continue; }
        int local = wt_x_is_local(dpy, w, a_mach);
        uint32_t pid = local ? wt_x_pid(dpy, w, a_pid) : 0;
        if (ignore_pid > 0 && pid > 0 && (int64_t)pid == ignore_pid) { free(title); continue; }
        char *inst = NULL, *cls = NULL;
        wt_x_wm_class(dpy, w, &inst, &cls);
        char *pname = NULL, *pfile = NULL;
        if (pid > 0) wt_x_proc_info(pid, &pname, &pfile);
        int32_t fx = cx, fy = cy, fw = cw, fh = ch;
        wt_x_frame_rect(dpy, w, a_ext, cx, cy, cw, ch, &fx, &fy, &fw, &fh);

        wt_put_i64(&b, (int64_t)(uint64_t)w);
        wt_put_byte(&b, '\t');
        wt_put_i64(&b, fx); wt_put_byte(&b, '\t');
        wt_put_i64(&b, fy); wt_put_byte(&b, '\t');
        wt_put_i64(&b, fw); wt_put_byte(&b, '\t');
        wt_put_i64(&b, fh); wt_put_byte(&b, '\t');
        wt_put_escaped(&b, title ? title : ""); wt_put_byte(&b, '\t');
        wt_put_escaped(&b, cls ? cls : ""); wt_put_byte(&b, '\t');
        wt_put_escaped(&b, pname ? pname : ""); wt_put_byte(&b, '\n');

        free(pname); free(pfile); free(inst); free(cls); free(title);
    }
    free(clients);
    XCloseDisplay(dpy);
    return b.len;
}

int64_t blood_wt_active(void) {
    Display *dpy = wt_open_x();
    if (!dpy) return 0;
    Window root = DefaultRootWindow(dpy);
    Atom a_act = XInternAtom(dpy, "_NET_ACTIVE_WINDOW", False);
    Atom type = None;
    int fmt = 0;
    unsigned long n = 0;
    unsigned char *data = wt_get_prop(dpy, root, a_act, 1, &type, &fmt, &n);
    int64_t out = 0;
    if (data && fmt == 32 && n >= 1) {
        out = (int64_t)(uint64_t)((unsigned long *)data)[0];
    }
    if (data) XFree(data);
    XCloseDisplay(dpy);
    return out;
}

size_t blood_wt_details(int64_t handle, uint8_t *out, size_t cap) {
    if (handle <= 0) return 0;
    Display *dpy = wt_open_x();
    if (!dpy) return 0;
    Window root = DefaultRootWindow(dpy);
    Window w = (Window)(uint64_t)handle;

    int32_t cx = 0, cy = 0, cw = 0, ch = 0;
    if (!wt_x_client_rect(dpy, root, w, &cx, &cy, &cw, &ch)) {
        XCloseDisplay(dpy);
        return 0;
    }

    Atom a_name = XInternAtom(dpy, "_NET_WM_NAME", False);
    Atom a_pid = XInternAtom(dpy, "_NET_WM_PID", False);
    Atom a_mach = XInternAtom(dpy, "WM_CLIENT_MACHINE", False);
    Atom a_ext = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
    Atom a_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom a_above = XInternAtom(dpy, "_NET_WM_STATE_ABOVE", False);
    Atom a_wtype = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
    Atom a_op = XInternAtom(dpy, "_NET_WM_WINDOW_OPACITY", False);

    char *title = wt_x_title(dpy, w, a_name);
    char *inst = NULL, *cls = NULL;
    wt_x_wm_class(dpy, w, &inst, &cls);
    int local = wt_x_is_local(dpy, w, a_mach);
    uint32_t pid = local ? wt_x_pid(dpy, w, a_pid) : 0;
    char *pname = NULL, *pfile = NULL;
    if (pid > 0) wt_x_proc_info(pid, &pname, &pfile);
    int32_t fx = cx, fy = cy, fw = cw, fh = ch;
    wt_x_frame_rect(dpy, w, a_ext, cx, cy, cw, ch, &fx, &fy, &fw, &fh);
    int top_most = wt_x_has_atom(dpy, w, a_state, a_above);
    uint32_t alpha = 255;
    Atom type = None; int fmt = 0; unsigned long n = 0;
    unsigned char *odata = wt_get_prop(dpy, w, a_op, 1, &type, &fmt, &n);
    if (odata && fmt == 32 && n >= 1) {
        unsigned long raw = ((unsigned long *)odata)[0] & 0xFFFFFFFFUL;
        alpha = (uint32_t)((uint64_t)raw * 255ULL / 0xFFFFFFFFULL);
    }
    if (odata) XFree(odata);
    char *types = wt_x_atom_names(dpy, w, a_wtype);
    char *states = wt_x_atom_names(dpy, w, a_state);

    WtBuf b = {out, cap, 0};
    wt_put_kv(&b, "title", title ? title : "");
    wt_put_kv(&b, "class", cls ? cls : "");
    wt_put_kv(&b, "instance", inst ? inst : "");
    wt_put_kv(&b, "proc", pname ? pname : "");
    wt_put_kv(&b, "file", pfile ? pfile : "");
    wt_put_raw(&b, "pid="); wt_put_u32(&b, pid); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "rect="); wt_put_rect(&b, fx, fy, fw, fh); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "client="); wt_put_rect(&b, cx, cy, cw, ch); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "style=0\n");
    wt_put_raw(&b, "ex_style=0\n");
    wt_put_raw(&b, "top_most="); wt_put_i64(&b, top_most ? 1 : 0); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "opacity="); wt_put_u32(&b, alpha); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "minimized=0\n");
    wt_put_raw(&b, "mon="); wt_put_rect(&b, fx, fy, fw, fh); wt_put_byte(&b, '\n');
    wt_put_raw(&b, "work="); wt_put_rect(&b, fx, fy, fw, fh); wt_put_byte(&b, '\n');
    wt_put_kv(&b, "types", types ? types : "");
    wt_put_kv(&b, "states", states ? states : "");

    free(types); free(states); free(pname); free(pfile); free(inst); free(cls); free(title);
    XCloseDisplay(dpy);
    return b.len;
}

int32_t blood_wt_set_topmost(int64_t handle, int32_t on) {
    if (handle <= 0) return 0;
    Display *dpy = wt_open_x();
    if (!dpy) return 0;
    Window root = DefaultRootWindow(dpy);
    Window w = (Window)(uint64_t)handle;
    Atom a_state = XInternAtom(dpy, "_NET_WM_STATE", False);
    Atom a_above = XInternAtom(dpy, "_NET_WM_STATE_ABOVE", False);

    wt_x_failed = 0;
    int (*old)(Display *, XErrorEvent *) = XSetErrorHandler(wt_x_error_handler);
    XWindowAttributes attrs;
    if (!XGetWindowAttributes(dpy, w, &attrs)) {
        XSync(dpy, False);
        XSetErrorHandler(old);
        XCloseDisplay(dpy);
        return 0;
    }
    XEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.xclient.type = ClientMessage;
    ev.xclient.serial = 0;
    ev.xclient.send_event = True;
    ev.xclient.window = w;
    ev.xclient.message_type = a_state;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = on ? 1 : 0; // _NET_WM_STATE_ADD / _REMOVE
    ev.xclient.data.l[1] = (long)a_above;
    ev.xclient.data.l[2] = 0;
    ev.xclient.data.l[3] = 2; // source indication: pager/tool
    ev.xclient.data.l[4] = 0;
    XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XSync(dpy, False);
    XSetErrorHandler(old);
    if (wt_x_failed) {
        XCloseDisplay(dpy);
        return 0;
    }
    struct timespec ts = {0, 10000000L}; // 10 ms
    int ok = 0;
    for (int i = 0; i < 5; i++) {
        if (wt_x_has_atom(dpy, w, a_state, a_above) == (on != 0)) {
            ok = 1;
            break;
        }
        nanosleep(&ts, NULL);
    }
    XCloseDisplay(dpy);
    return ok;
}

int32_t blood_wt_set_opacity(int64_t handle, int32_t alpha) {
    if (handle <= 0) return 0;
    Display *dpy = wt_open_x();
    if (!dpy) return 0;
    Window w = (Window)(uint64_t)handle;
    Atom a_op = XInternAtom(dpy, "_NET_WM_WINDOW_OPACITY", False);
    if (alpha < 0) alpha = 0;
    if (alpha > 255) alpha = 255;

    wt_x_failed = 0;
    int (*old)(Display *, XErrorEvent *) = XSetErrorHandler(wt_x_error_handler);
    if (alpha == 255) {
        XDeleteProperty(dpy, w, a_op);
    } else {
        unsigned long prop_val = (unsigned long)((uint64_t)(unsigned)alpha * 0xFFFFFFFFULL / 255ULL);
        XChangeProperty(dpy, w, a_op, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&prop_val, 1);
    }
    XSync(dpy, False);
    XSetErrorHandler(old);
    int ok = !wt_x_failed;
    XCloseDisplay(dpy);
    return ok;
}

int32_t blood_wt_set_borderless(
    int64_t handle, uint32_t style, uint32_t ex_style,
    int32_t x, int32_t y, int32_t w, int32_t h,
    int32_t restore_first, int32_t has_rect
) {
    (void)handle; (void)style; (void)ex_style;
    (void)x; (void)y; (void)w; (void)h;
    (void)restore_first; (void)has_rect;
    return 0; // Borderless Win32 style stripping is Windows-only.
}

int64_t blood_wt_window_at_point(int32_t px, int32_t py, int64_t ignored) {
    Display *dpy = wt_open_x();
    if (!dpy) return 0;
    Window root = DefaultRootWindow(dpy);
    Atom a_stack = XInternAtom(dpy, "_NET_CLIENT_LIST_STACKING", False);
    Atom a_plain = XInternAtom(dpy, "_NET_CLIENT_LIST", False);
    Atom a_ext = XInternAtom(dpy, "_NET_FRAME_EXTENTS", False);
    unsigned long n = 0;
    Window *clients = wt_x_clients(dpy, root, a_stack, a_plain, &n);
    int64_t found = 0;
    for (unsigned long i = 0; i < n; i++) {
        Window w = clients[i];
        int64_t wh = (int64_t)(uint64_t)w;
        if (wh == ignored) continue;
        wt_x_failed = 0;
        int (*old)(Display *, XErrorEvent *) = XSetErrorHandler(wt_x_error_handler);
        XWindowAttributes attrs;
        int ok = XGetWindowAttributes(dpy, w, &attrs);
        XSync(dpy, False);
        XSetErrorHandler(old);
        if (!ok || wt_x_failed || attrs.map_state != IsViewable) continue;
        int32_t cx = 0, cy = 0, cw = 0, ch = 0;
        if (!wt_x_client_rect(dpy, root, w, &cx, &cy, &cw, &ch)) continue;
        int32_t fx = cx, fy = cy, fw = cw, fh = ch;
        wt_x_frame_rect(dpy, w, a_ext, cx, cy, cw, ch, &fx, &fy, &fw, &fh);
        int64_t r = (int64_t)fx + (int64_t)fw;
        int64_t b = (int64_t)fy + (int64_t)fh;
        if (fw > 0 && fh > 0 && (int64_t)px >= (int64_t)fx && (int64_t)py >= (int64_t)fy && (int64_t)px < r && (int64_t)py < b) {
            found = wh;
            break;
        }
    }
    free(clients);
    XCloseDisplay(dpy);
    return found;
}

#endif // __linux__
