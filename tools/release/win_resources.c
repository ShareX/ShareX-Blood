// Puts compiled Windows resources (a .res file) into a finished .exe: the ShareX icon, the name and version, and
// the manifest. Whatever the .exe carried before is replaced. It only works on Windows, for .exe files of any
// processor. The answer is 0, or a Windows error code; 1 to 9 are ours, see `WinRes` in ops.blood.
#include <stdint.h>
#include <stddef.h>

#ifdef _WIN32
#include <windows.h>
#include <stdlib.h>
#include <string.h>

static wchar_t *wide(const uint8_t *p, uint64_t n) {
    if (n == 0 || n > 32000) return NULL;
    int need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)p, (int)n, NULL, 0);
    if (need <= 0) return NULL;
    wchar_t *w = (wchar_t *)calloc((size_t)need + 1u, sizeof(wchar_t));
    if (w) MultiByteToWideChar(CP_UTF8, 0, (const char *)p, (int)n, w, need);
    return w;
}

static uint32_t u32_at(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t u16_at(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return v; }

// Only numbered types and names are used here. 0 means something else.
static uint16_t number_at(const uint8_t *p) { return u16_at(p) == 0xFFFFu ? u16_at(p + 2) : 0u; }

static uint32_t put_all(HANDLE h, const uint8_t *res, uint64_t len) {
    uint64_t at = 0;
    uint32_t put = 0;
    while (at + 32u <= len) {
        uint32_t size = u32_at(res + at), head = u32_at(res + at + 4);
        if (head < 32u || head > len - at || size > len - at - head) return 3u;
        const uint8_t *h0 = res + at + 8;
        uint16_t type = number_at(h0), name = number_at(h0 + 4);
        if (size > 0u) { // the first entry of a .res file is empty
            if (type == 0u || name == 0u || head != 32u) return 4u;
            if (!UpdateResourceW(h, MAKEINTRESOURCEW(type), MAKEINTRESOURCEW(name), u16_at(res + at + 22), (void *)(uintptr_t)(res + at + head), size)) return GetLastError();
            put++;
        }
        at += ((uint64_t)head + size + 3u) & ~(uint64_t)3u;
    }
    return put > 0u ? 0u : 5u;
}

uint32_t sharex_win_put_resources(const uint8_t *exe, uint64_t exe_len, const uint8_t *res, uint64_t res_len) {
    wchar_t *path = wide(exe, exe_len);
    if (!path) return 2u;
    uint32_t err = 0;
    // A virus scanner may still hold a program that was just built.
    for (int turn = 0; turn < 10; turn++) {
        if (turn) Sleep(500);
        HANDLE h = BeginUpdateResourceW(path, TRUE);
        if (!h) { err = GetLastError(); continue; }
        err = put_all(h, res, res_len);
        if (!EndUpdateResourceW(h, err != 0u) && err == 0u) { err = GetLastError(); if (!err) err = 6u; }
        if (err == 0u || err < 10u) break;
    }
    free(path);
    return err;
}
#else
uint32_t sharex_win_put_resources(const uint8_t *exe, uint64_t exe_len, const uint8_t *res, uint64_t res_len) {
    (void)exe; (void)exe_len; (void)res; (void)res_len;
    return 1u;
}
#endif
