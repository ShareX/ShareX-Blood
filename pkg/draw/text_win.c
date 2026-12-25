// Headless text for pkg/draw on Windows: Win32 GDI picks the font and returns glyph outlines.
// Matches text_linux.c's exact float/string buffer layout. See contracts/draw.md.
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
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TEXT 16384u
#define MAX_FAMILY 128u
#define TAB_SPACES 8.0f
#define BOLD_FLAG 1u
#define ITALIC_FLAG 2u
#define DESIGN_EM 2048

typedef struct {
    float *out;
    size_t cap;
    size_t len;
    float ox;
    float scale;
} Sink;

static void put(Sink *s, float v) {
    if (s->out && s->len < s->cap) s->out[s->len] = v;
    s->len++;
}

static float fx_to_f(FIXED f) {
    return (float)f.value + (float)f.fract / 65536.0f;
}

static void put_pt(Sink *s, POINTFX p) {
    put(s, s->ox + fx_to_f(p.x) * s->scale);
    put(s, -fx_to_f(p.y) * s->scale);
}

static uint32_t decode_utf8(const uint8_t *s, size_t n, size_t *at) {
    size_t i = *at;
    uint32_t c = s[i];
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if (more) c &= 0x3Fu >> more;
    i++;
    while (more-- > 0 && i < n) c = (c << 6) | (s[i++] & 0x3Fu);
    *at = i;
    return c;
}

static int is_control(uint32_t cp) {
    return cp < 0x20u || cp == 0x7Fu;
}

static int eq_icase_ascii(const char *a, const char *b) {
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a++;
        unsigned char cb = (unsigned char)*b++;
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca + 32);
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb + 32);
        if (ca != cb) return 0;
    }
    return *a == '\0' && *b == '\0';
}

static void map_family_w(const char *utf8, wchar_t *out, int out_cap) {
    const char *pick = utf8;
    if (!pick || !pick[0] || eq_icase_ascii(pick, "sans-serif") || eq_icase_ascii(pick, "system-ui")) {
        pick = "Segoe UI";
    } else if (eq_icase_ascii(pick, "serif")) {
        pick = "Times New Roman";
    } else if (eq_icase_ascii(pick, "monospace")) {
        pick = "Consolas";
    }
    int n = MultiByteToWideChar(CP_UTF8, 0, pick, -1, out, out_cap);
    if (n <= 0) {
        static const wchar_t fallback[] = L"Segoe UI";
        size_t flen = sizeof(fallback) / sizeof(fallback[0]);
        if (out_cap > 0) {
            size_t copy = flen < (size_t)out_cap ? flen : (size_t)out_cap;
            memcpy(out, fallback, copy * sizeof(wchar_t));
            out[out_cap - 1] = L'\0';
        }
    }
}

static void emit_native_outline(Sink *s, const uint8_t *buf, DWORD bytes) {
    size_t pos = 0;
    while (pos + sizeof(TTPOLYGONHEADER) <= (size_t)bytes) {
        const TTPOLYGONHEADER *hdr = (const TTPOLYGONHEADER *)(buf + pos);
        if (hdr->cb < sizeof(TTPOLYGONHEADER) || pos + hdr->cb > (size_t)bytes) break;
        if (hdr->dwType == TT_POLYGON_TYPE) {
            put(s, 0.0f);
            put_pt(s, hdr->pfxStart);
            size_t cpos = pos + sizeof(TTPOLYGONHEADER);
            size_t end = pos + hdr->cb;
            while (cpos + sizeof(TTPOLYCURVE) <= end) {
                const TTPOLYCURVE *curve = (const TTPOLYCURVE *)(buf + cpos);
                size_t need = (size_t)sizeof(WORD) * 2 + (size_t)curve->cpfx * sizeof(POINTFX);
                if (curve->cpfx == 0 || cpos + need > end) break;
                if (curve->wType == TT_PRIM_LINE) {
                    for (WORD i = 0; i < curve->cpfx; i++) {
                        put(s, 1.0f);
                        put_pt(s, curve->apfx[i]);
                    }
                } else if (curve->wType == TT_PRIM_QSPLINE) {
                    for (WORD i = 0; i + 1u < curve->cpfx; i++) {
                        POINTFX ctrl = curve->apfx[i];
                        POINTFX dst = curve->apfx[i + 1u];
                        if (i + 2u < curve->cpfx) {
                            float mx = (fx_to_f(ctrl.x) + fx_to_f(dst.x)) * 0.5f;
                            float my = (fx_to_f(ctrl.y) + fx_to_f(dst.y)) * 0.5f;
                            put(s, 2.0f);
                            put_pt(s, ctrl);
                            put(s, s->ox + mx * s->scale);
                            put(s, -my * s->scale);
                        } else {
                            put(s, 2.0f);
                            put_pt(s, ctrl);
                            put_pt(s, dst);
                        }
                    }
                } else if (curve->wType == TT_PRIM_CSPLINE) {
                    for (WORD i = 0; i + 2u < curve->cpfx; i = (WORD)(i + 3u)) {
                        put(s, 3.0f);
                        put_pt(s, curve->apfx[i]);
                        put_pt(s, curve->apfx[i + 1u]);
                        put_pt(s, curve->apfx[i + 2u]);
                    }
                }
                cpos += need;
            }
            put(s, 4.0f);
        }
        pos += hdr->cb;
    }
}

static UINT glyph_arg_for_cp(HDC hdc, uint32_t cp, UINT *flags_out) {
    if (cp <= 0xFFFFu) {
        *flags_out = GGO_NATIVE;
        return (UINT)cp;
    }
    if (cp > 0x10FFFFu) {
        *flags_out = GGO_NATIVE;
        return (UINT)'?';
    }
    wchar_t pair[2];
    uint32_t v = cp - 0x10000u;
    pair[0] = (wchar_t)(0xD800u + (v >> 10));
    pair[1] = (wchar_t)(0xDC00u + (v & 0x3FFu));
    WORD idx[2] = {0, 0};
    DWORD got = GetGlyphIndicesW(hdc, pair, 2, idx, GGI_MARK_NONEXISTING_GLYPHS);
    if (got >= 1 && idx[0] != 0xFFFFu) {
        *flags_out = GGO_NATIVE | GGO_GLYPH_INDEX;
        return (UINT)idx[0];
    }
    *flags_out = GGO_NATIVE;
    return (UINT)'?';
}

// Shapes one line using Win32 GDI outlines at high design EM to avoid integer rounding.
// Returns the number of floats needed, or 0 when no usable font exists.
size_t blood_draw_text_shape(const uint8_t *family, size_t family_len, const uint8_t *text, size_t text_len,
                             float size_px, uint32_t style, float *out, size_t cap) {
    if (text_len > MAX_TEXT || family_len > MAX_FAMILY || !(size_px >= 1.0f) || size_px > 2000.0f) return 0;
    char name[MAX_FAMILY + 1];
    if (family_len) memcpy(name, family, family_len);
    name[family_len] = '\0';

    HDC hdc = CreateCompatibleDC(NULL);
    if (!hdc) return 0;

    LOGFONTW lf;
    ZeroMemory(&lf, sizeof(lf));
    lf.lfHeight = -DESIGN_EM;
    lf.lfWeight = (style & BOLD_FLAG) ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = (style & ITALIC_FLAG) ? TRUE : FALSE;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfOutPrecision = OUT_OUTLINE_PRECIS;
    lf.lfQuality = ANTIALIASED_QUALITY;
    map_family_w(name, lf.lfFaceName, LF_FACESIZE);

    HFONT font = CreateFontIndirectW(&lf);
    if (!font) {
        DeleteDC(hdc);
        return 0;
    }
    HGDIOBJ old_font = SelectObject(hdc, font);

    float ascent = size_px * 0.8f;
    float descent = size_px * 0.2f;
    float under_at = size_px / 9.0f;
    float under_w = size_px / 14.0f;

    UINT otm_size = GetOutlineTextMetricsW(hdc, 0, NULL);
    OUTLINETEXTMETRICW *otm = otm_size >= sizeof(OUTLINETEXTMETRICW) ? (OUTLINETEXTMETRICW *)malloc(otm_size) : NULL;
    float scale = size_px / (float)DESIGN_EM;
    if (otm && GetOutlineTextMetricsW(hdc, otm_size, otm) > 0) {
        // The HFONT was created with lfHeight = -DESIGN_EM, so GDI scales all returned
        // metrics and outlines to DESIGN_EM regardless of the font's native otmEMSquare.
        ascent = (float)otm->otmTextMetrics.tmAscent * scale;
        descent = (float)otm->otmTextMetrics.tmDescent * scale;
        float pos = -(float)otm->otmsUnderscorePosition * scale;
        float thick = (float)otm->otmsUnderscoreSize * scale;
        if (pos > 0.0f) under_at = pos;
        if (thick > 0.0f) under_w = thick;
    } else {
        TEXTMETRICW tm;
        if (GetTextMetricsW(hdc, &tm)) {
            ascent = (float)tm.tmAscent * scale;
            descent = (float)tm.tmDescent * scale;
        }
    }
    free(otm);
    if (under_w < 1.0f) under_w = size_px / 14.0f;
    if (under_at <= 0.0f) under_at = size_px / 9.0f;

    MAT2 id = { {0, 1}, {0, 0}, {0, 0}, {0, 1} };
    GLYPHMETRICS gm_sp;
    ZeroMemory(&gm_sp, sizeof(gm_sp));
    float space = size_px * 0.28f;
    if (GetGlyphOutlineW(hdc, (UINT)' ', GGO_METRICS, &gm_sp, 0, NULL, &id) != GDI_ERROR) {
        space = (float)gm_sp.gmCellIncX * scale;
    }

    Sink sink = {out, cap, 0, 0.0f, scale};
    const float head[7] = {ascent, descent, under_at - under_w * 0.5f, under_w, 0.0f, 0.0f, 0.0f};
    for (int i = 0; i < 7; i++) put(&sink, head[i]);

    size_t max_clusters = text_len ? text_len : 1;
    float *clusters = (float *)malloc(max_clusters * 3 * sizeof(float));
    if (!clusters) {
        SelectObject(hdc, old_font);
        DeleteObject(font);
        DeleteDC(hdc);
        return 0;
    }
    size_t cluster_count = 0;
    uint8_t *gbuf = NULL;
    DWORD gbuf_cap = 0;

    // Pass 0 writes cluster entries; Pass 1 writes glyph outlines.
    for (int pass = 0; pass < 2; pass++) {
        float pen = 0.0f;
        size_t at = 0;
        size_t path_start = sink.len;
        while (at < text_len) {
            size_t start = at;
            uint32_t cp = decode_utf8(text, text_len, &at);
            float advance = 0.0f;
            if (is_control(cp)) {
                if (cp == '\t' && space > 0.0f) {
                    advance = (floorf(pen / (TAB_SPACES * space)) + 1.0f) * TAB_SPACES * space - pen;
                }
            } else {
                UINT flags = GGO_NATIVE;
                UINT glyph_arg = glyph_arg_for_cp(hdc, cp, &flags);
                GLYPHMETRICS gm;
                ZeroMemory(&gm, sizeof(gm));
                DWORD need = GetGlyphOutlineW(hdc, glyph_arg, flags, &gm, 0, NULL, &id);
                if (need == GDI_ERROR) {
                    // Fallback metrics for missing glyphs or space-like characters.
                    if (GetGlyphOutlineW(hdc, glyph_arg, GGO_METRICS | (flags & GGO_GLYPH_INDEX), &gm, 0, NULL, &id) != GDI_ERROR) {
                        advance = (float)gm.gmCellIncX * scale;
                    } else {
                        advance = space;
                    }
                } else {
                    advance = (float)gm.gmCellIncX * scale;
                    if (pass == 1 && need > 0 && need <= 16u * 1024u * 1024u) {
                        if (need > gbuf_cap) {
                            DWORD next_cap = need + 1024u;
                            uint8_t *nb = (uint8_t *)realloc(gbuf, next_cap);
                            if (nb) {
                                gbuf = nb;
                                gbuf_cap = next_cap;
                            }
                        }
                        if (gbuf && gbuf_cap >= need) {
                            ZeroMemory(&gm, sizeof(gm));
                            DWORD got = GetGlyphOutlineW(hdc, glyph_arg, flags, &gm, gbuf_cap, gbuf, &id);
                            if (got != GDI_ERROR && got > 0) {
                                sink.ox = pen;
                                emit_native_outline(&sink, gbuf, got);
                            }
                        }
                    }
                }
            }
            if (pass == 0 && cluster_count < text_len) {
                clusters[cluster_count * 3] = (float)start;
                clusters[cluster_count * 3 + 1] = pen;
                clusters[cluster_count * 3 + 2] = advance;
                cluster_count++;
            }
            pen += advance;
        }
        if (pass == 0) {
            for (size_t i = 0; i < cluster_count * 3; i++) put(&sink, clusters[i]);
            if (out && cap > 5) {
                out[4] = pen;
                out[5] = (float)cluster_count;
            }
        } else if (out && cap > 6) {
            out[6] = (float)(sink.len - path_start);
        }
    }

    free(gbuf);
    free(clusters);
    SelectObject(hdc, old_font);
    DeleteObject(font);
    DeleteDC(hdc);
    return sink.len;
}

typedef struct {
    char **names;
    size_t count;
    size_t cap;
} FontList;

static int cmp_names(const void *a, const void *b) {
    return _stricmp(*(const char *const *)a, *(const char *const *)b);
}

static int CALLBACK enum_font_cb(const LOGFONTW *lf, const TEXTMETRICW *tm, DWORD type, LPARAM lp) {
    (void)tm;
    (void)type;
    FontList *list = (FontList *)lp;
    if (!lf || !lf->lfFaceName[0] || lf->lfFaceName[0] == L'@' || lf->lfFaceName[0] == L'.') return 1;
    char utf8[MAX_FAMILY + 1];
    int n = WideCharToMultiByte(CP_UTF8, 0, lf->lfFaceName, -1, utf8, (int)sizeof(utf8), NULL, NULL);
    if (n <= 1 || strchr(utf8, '\n')) return 1;
    if (list->count == list->cap) {
        size_t next = list->cap ? list->cap * 2 : 128;
        char **nn = (char **)realloc(list->names, next * sizeof(char *));
        if (!nn) return 0;
        list->names = nn;
        list->cap = next;
    }
    char *copy = (char *)malloc((size_t)n);
    if (!copy) return 0;
    memcpy(copy, utf8, (size_t)n);
    list->names[list->count++] = copy;
    return 1;
}

// Lists installed font family names, sorted and deduplicated, one per line.
// Returns total bytes needed; writes only when need <= cap.
size_t blood_draw_font_families(uint8_t *out, size_t cap) {
    HDC hdc = CreateCompatibleDC(NULL);
    if (!hdc) return 0;
    LOGFONTW lf;
    ZeroMemory(&lf, sizeof(lf));
    lf.lfCharSet = DEFAULT_CHARSET;
    FontList list = {NULL, 0, 0};
    EnumFontFamiliesExW(hdc, &lf, enum_font_cb, (LPARAM)&list, 0);
    DeleteDC(hdc);

    size_t need = 0;
    if (list.count > 0) {
        qsort(list.names, list.count, sizeof(char *), cmp_names);
        size_t kept = 0;
        for (size_t i = 0; i < list.count; i++) {
            if (kept && _stricmp(list.names[kept - 1], list.names[i]) == 0) {
                free(list.names[i]);
                list.names[i] = NULL;
                continue;
            }
            if (kept != i) {
                list.names[kept] = list.names[i];
                list.names[i] = NULL;
            }
            need += strlen(list.names[kept]) + 1;
            kept++;
        }
        if (out && need <= cap) {
            uint8_t *dst = out;
            for (size_t i = 0; i < kept; i++) {
                size_t len = strlen(list.names[i]);
                memcpy(dst, list.names[i], len);
                dst[len] = '\n';
                dst += len + 1;
            }
        }
        for (size_t i = 0; i < kept; i++) free(list.names[i]);
    }
    free(list.names);
    return need;
}

#else

#include <stdint.h>
#include <stddef.h>

size_t blood_draw_text_shape(const uint8_t *family, size_t family_len, const uint8_t *text, size_t text_len,
                             float size_px, uint32_t style, float *out, size_t cap) {
    (void)family; (void)family_len; (void)text; (void)text_len;
    (void)size_px; (void)style; (void)out; (void)cap;
    return 0;
}

size_t blood_draw_font_families(uint8_t *out, size_t cap) {
    (void)out; (void)cap;
    return 0;
}

#endif
