// Headless text for pkg/draw on macOS: CoreText picks the font and shapes runs,
// CoreGraphics supplies glyph outlines, CoreFoundation manages strings and lists.
// Matches text_linux.c and text_win.c float/string buffer layout. See contracts/draw.md.
#ifdef __APPLE__

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>

#define MAX_TEXT 16384u
#define MAX_FAMILY 128u
#define TAB_SPACES 8.0f
#define BOLD_FLAG 1u
#define ITALIC_FLAG 2u
#define STACK_GLYPHS 64

typedef struct {
    float *out;
    size_t cap;
    size_t len;
    float ox;
    float shift_y;
    int open;
} Sink;

static void put(Sink *s, float v) {
    if (s->out && s->len < s->cap) s->out[s->len] = v;
    s->len++;
}

static void put_pt(Sink *s, CGPoint p) {
    put(s, s->ox + (float)p.x);
    put(s, -(float)p.y - s->shift_y);
}

static void path_apply_cb(void *info, const CGPathElement *el) {
    Sink *s = (Sink *)info;
    switch (el->type) {
    case kCGPathElementMoveToPoint:
        if (s->open) put(s, 4.0f);
        s->open = 1;
        put(s, 0.0f);
        put_pt(s, el->points[0]);
        break;
    case kCGPathElementAddLineToPoint:
        put(s, 1.0f);
        put_pt(s, el->points[0]);
        break;
    case kCGPathElementAddQuadCurveToPoint:
        put(s, 2.0f);
        put_pt(s, el->points[0]);
        put_pt(s, el->points[1]);
        break;
    case kCGPathElementAddCurveToPoint:
        put(s, 3.0f);
        put_pt(s, el->points[0]);
        put_pt(s, el->points[1]);
        put_pt(s, el->points[2]);
        break;
    case kCGPathElementCloseSubpath:
        put(s, 4.0f);
        s->open = 0;
        break;
    }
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

static int is_control(uint8_t b) {
    return b < 0x20u || b == 0x7Fu;
}

static CTFontRef create_base_font(const char *name, float size_px) {
    CTFontRef font = NULL;
    if (!name || !name[0] || eq_icase_ascii(name, "sans-serif") || eq_icase_ascii(name, "system-ui")) {
        font = CTFontCreateUIFontForLanguage(kCTFontUIFontSystem, (CGFloat)size_px, NULL);
    } else if (eq_icase_ascii(name, "serif")) {
        font = CTFontCreateWithName(CFSTR("Times New Roman"), (CGFloat)size_px, NULL);
    } else if (eq_icase_ascii(name, "monospace")) {
        font = CTFontCreateWithName(CFSTR("Menlo"), (CGFloat)size_px, NULL);
    } else {
        CFStringRef cf_name = CFStringCreateWithCString(kCFAllocatorDefault, name, kCFStringEncodingUTF8);
        if (cf_name) {
            font = CTFontCreateWithName(cf_name, (CGFloat)size_px, NULL);
            CFRelease(cf_name);
        }
    }
    if (!font) font = CTFontCreateWithName(CFSTR("Helvetica"), (CGFloat)size_px, NULL);
    if (!font) font = CTFontCreateUIFontForLanguage(kCTFontUIFontSystem, (CGFloat)size_px, NULL);
    return font;
}

static CTFontRef create_styled_font(const char *name, float size_px, uint32_t style) {
    CTFontRef base = create_base_font(name, size_px);
    if (!base) return NULL;
    CTFontSymbolicTraits want = 0;
    if (style & BOLD_FLAG) want |= kCTFontTraitBold;
    if (style & ITALIC_FLAG) want |= kCTFontTraitItalic;
    if (!want) return base;

    CTFontRef styled = CTFontCreateCopyWithSymbolicTraits(base, 0.0, NULL, want, want);
    if (styled) {
        CFRelease(base);
        return styled;
    }
    // If combined bold+italic is unavailable, try each requested trait separately.
    if ((want & kCTFontTraitBold) && (want & kCTFontTraitItalic)) {
        styled = CTFontCreateCopyWithSymbolicTraits(base, 0.0, NULL, kCTFontTraitBold, kCTFontTraitBold);
        if (!styled) styled = CTFontCreateCopyWithSymbolicTraits(base, 0.0, NULL, kCTFontTraitItalic, kCTFontTraitItalic);
        if (styled) {
            CFRelease(base);
            return styled;
        }
    }
    return base;
}

// Decodes UTF-8 into a UTF-16 code-unit index -> UTF-8 byte offset map matching CFString.
static size_t *build_utf16_to_utf8(const uint8_t *text, size_t text_len, size_t *utf16_len_out) {
    size_t *map = (size_t *)malloc((text_len + 1u) * sizeof(size_t));
    if (!map) return NULL;
    size_t u16 = 0;
    size_t i = 0;
    while (i < text_len) {
        size_t start = i;
        uint32_t c = text[i];
        int more = 0;
        if (c < 0x80u) {
            more = 0;
        } else if ((c & 0xE0u) == 0xC0u) {
            c &= 0x1Fu;
            more = 1;
        } else if ((c & 0xF0u) == 0xE0u) {
            c &= 0x0Fu;
            more = 2;
        } else if ((c & 0xF8u) == 0xF0u) {
            c &= 0x07u;
            more = 3;
        }
        i++;
        while (more-- > 0 && i < text_len && (text[i] & 0xC0u) == 0x80u) {
            c = (c << 6) | (text[i++] & 0x3Fu);
        }
        if (u16 < text_len) map[u16++] = start;
        if (c > 0xFFFFu && u16 < text_len) map[u16++] = start;
    }
    map[u16] = text_len;
    *utf16_len_out = u16;
    return map;
}

static float space_advance(CTFontRef font, float size_px) {
    UniChar sp = (UniChar)' ';
    CGGlyph glyph = 0;
    if (CTFontGetGlyphsForCharacters(font, &sp, &glyph, 1) && glyph != 0) {
        CGSize adv = CGSizeZero;
        CTFontGetAdvancesForGlyphs(font, kCTFontOrientationHorizontal, &glyph, &adv, 1);
        if (adv.width > 0.0) return (float)adv.width;
    }
    return size_px * 0.28f;
}

static float *write_header(Sink *sink, CTFontRef font, float size_px) {
    float ascent = (float)CTFontGetAscent(font);
    float descent = (float)CTFontGetDescent(font);
    float under_at = -(float)CTFontGetUnderlinePosition(font);
    float under_w = (float)CTFontGetUnderlineThickness(font);
    if (under_w < 1.0f) under_w = size_px / 14.0f;
    if (under_at <= 0.0f) under_at = size_px / 9.0f;
    const float head[7] = {ascent, descent, under_at - under_w * 0.5f, under_w, 0.0f, 0.0f, 0.0f};
    for (int i = 0; i < 7; i++) put(sink, head[i]);
    return sink->out;
}

// Shapes one line. Writes, when it fits in `cap`:
//   ascent, descent, underline offset below the baseline, underline thickness, width,
//   cluster count, path value count,
//   then (byte offset, x, advance) per cluster,
//   then the glyph outlines (0 move, 1 line, 2 quad, 3 cubic, 4 close), baseline at y = 0.
// Returns the number of values the answer needs, or 0 when there is no usable font.
size_t blood_draw_text_shape(const uint8_t *family, size_t family_len, const uint8_t *text, size_t text_len,
                             float size_px, uint32_t style, float *out, size_t cap) {
    if (text_len > MAX_TEXT || family_len > MAX_FAMILY || !(size_px >= 1.0f) || size_px > 2000.0f) return 0;
    char name[MAX_FAMILY + 1];
    if (family_len) memcpy(name, family, family_len);
    name[family_len] = '\0';

    CTFontRef primary = create_styled_font(name, size_px, style);
    if (!primary) return 0;

    Sink sink = {out, cap, 0, 0.0f, 0.0f, 0};
    (void)write_header(&sink, primary, size_px);

    if (text_len == 0) {
        CFRelease(primary);
        return sink.len;
    }

    size_t result = 0;
    size_t utf16_len = 0;
    size_t *u16_to_u8 = build_utf16_to_utf8(text, text_len, &utf16_len);
    float *clusters = (float *)malloc(text_len * 3u * sizeof(float));
    CFStringRef cf_text = CFStringCreateWithBytes(kCFAllocatorDefault, text, (CFIndex)text_len, kCFStringEncodingUTF8, false);
    CFDictionaryRef attrs = NULL;
    CFAttributedStringRef attr_str = NULL;
    CTLineRef line = NULL;

    if (!u16_to_u8 || !clusters || !cf_text) goto done;

    const void *keys[1] = {kCTFontAttributeName};
    const void *vals[1] = {primary};
    attrs = CFDictionaryCreate(kCFAllocatorDefault, keys, vals, 1,
                               &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (!attrs) goto done;
    attr_str = CFAttributedStringCreate(kCFAllocatorDefault, cf_text, attrs);
    if (!attr_str) goto done;
    line = CTLineCreateWithAttributedString(attr_str);
    if (!line) goto done;

    float space = space_advance(primary, size_px);
    CFArrayRef runs = CTLineGetGlyphRuns(line);
    CFIndex run_count = CFArrayGetCount(runs);
    size_t cluster_count = 0;

    // Pass 0 writes cluster entries before outlines; Pass 1 writes glyph outlines.
    for (int pass = 0; pass < 2; pass++) {
        float pen = 0.0f;
        size_t path_start = sink.len;
        for (CFIndex r = 0; r < run_count; r++) {
            CTRunRef run = (CTRunRef)CFArrayGetValueAtIndex(runs, r);
            CFIndex gcount = CTRunGetGlyphCount(run);
            if (gcount <= 0) continue;

            CFDictionaryRef run_attrs = CTRunGetAttributes(run);
            CTFontRef run_font = (CTFontRef)CFDictionaryGetValue(run_attrs, kCTFontAttributeName);
            if (!run_font) run_font = primary;
            CTFontSymbolicTraits run_traits = CTFontGetSymbolicTraits(run_font);
            int embolden = (style & BOLD_FLAG) && !(run_traits & kCTFontTraitBold);
            int oblique = (style & ITALIC_FLAG) && !(run_traits & kCTFontTraitItalic);

            CGGlyph stack_glyphs[STACK_GLYPHS];
            CGSize stack_advs[STACK_GLYPHS];
            CGPoint stack_pos[STACK_GLYPHS];
            CFIndex stack_idx[STACK_GLYPHS];
            CGGlyph *glyphs = stack_glyphs;
            CGSize *advs = stack_advs;
            CGPoint *positions = stack_pos;
            CFIndex *indices = stack_idx;
            int heap = 0;

            if (gcount > STACK_GLYPHS) {
                glyphs = (CGGlyph *)malloc((size_t)gcount * sizeof(CGGlyph));
                advs = (CGSize *)malloc((size_t)gcount * sizeof(CGSize));
                positions = (CGPoint *)malloc((size_t)gcount * sizeof(CGPoint));
                indices = (CFIndex *)malloc((size_t)gcount * sizeof(CFIndex));
                heap = 1;
                if (!glyphs || !advs || !positions || !indices) {
                    free(glyphs);
                    free(advs);
                    free(positions);
                    free(indices);
                    goto done;
                }
            }

            CFRange all = CFRangeMake(0, 0);
            CTRunGetGlyphs(run, all, glyphs);
            CTRunGetAdvances(run, all, advs);
            CTRunGetPositions(run, all, positions);
            CTRunGetStringIndices(run, all, indices);

            CGAffineTransform shear = {1.0, 0.0, 0.21255656, 1.0, 0.0, 0.0};
            for (CFIndex g = 0; g < gcount; g++) {
                CFIndex u16_i = indices[g];
                size_t byte_off = (u16_i >= 0 && (size_t)u16_i < utf16_len) ? u16_to_u8[u16_i] : (text_len - 1u);
                uint8_t first = text[byte_off];
                float advance = (float)advs[g].width + (embolden ? size_px / 24.0f : 0.0f);
                if (is_control(first)) {
                    advance = 0.0f;
                    if (first == '\t' && space > 0.0f) {
                        advance = (floorf(pen / (TAB_SPACES * space)) + 1.0f) * TAB_SPACES * space - pen;
                    }
                }
                if (pass == 0) {
                    float byte_f = (float)byte_off;
                    if (cluster_count && clusters[(cluster_count - 1u) * 3u] == byte_f) {
                        clusters[(cluster_count - 1u) * 3u + 2u] += advance;
                    } else if (cluster_count < text_len) {
                        clusters[cluster_count * 3u] = byte_f;
                        clusters[cluster_count * 3u + 1u] = pen;
                        clusters[cluster_count * 3u + 2u] = advance;
                        cluster_count++;
                    }
                } else if (!is_control(first)) {
                    const CGAffineTransform *xform = oblique ? &shear : NULL;
                    CGPathRef path = CTFontCreatePathForGlyph(run_font, glyphs[g], xform);
                    if (path) {
                        sink.ox = pen;
                        sink.shift_y = (float)positions[g].y;
                        sink.open = 0;
                        CGPathApply(path, &sink, path_apply_cb);
                        if (sink.open) {
                            put(&sink, 4.0f);
                            sink.open = 0;
                        }
                        CGPathRelease(path);
                    }
                }
                pen += advance;
            }

            if (heap) {
                free(glyphs);
                free(advs);
                free(positions);
                free(indices);
            }
        }
        if (pass == 0) {
            for (size_t i = 0; i < cluster_count * 3u; i++) put(&sink, clusters[i]);
            if (out && cap > 5) {
                out[4] = pen;
                out[5] = (float)cluster_count;
            }
        } else if (out && cap > 6) {
            out[6] = (float)(sink.len - path_start);
        }
    }
    result = sink.len;

done:
    if (line) CFRelease(line);
    if (attr_str) CFRelease(attr_str);
    if (attrs) CFRelease(attrs);
    if (cf_text) CFRelease(cf_text);
    free(clusters);
    free(u16_to_u8);
    CFRelease(primary);
    return result;
}

static int compare_names(const void *a, const void *b) {
    return strcasecmp(*(const char *const *)a, *(const char *const *)b);
}

// Lists installed font family names, sorted and deduplicated, one per line.
// Returns total bytes needed; writes only when need <= cap.
size_t blood_draw_font_families(uint8_t *out, size_t cap) {
    CFArrayRef fams = CTFontManagerCopyAvailableFontFamilyNames();
    if (!fams) return 0;
    CFIndex total = CFArrayGetCount(fams);
    size_t need = 0;
    char **names = total > 0 ? (char **)malloc((size_t)total * sizeof(char *)) : NULL;
    size_t count = 0;
    if (names) {
        for (CFIndex i = 0; i < total; i++) {
            CFStringRef s = (CFStringRef)CFArrayGetValueAtIndex(fams, i);
            if (!s) continue;
            char buf[MAX_FAMILY + 1];
            if (!CFStringGetCString(s, buf, (CFIndex)sizeof(buf), kCFStringEncodingUTF8)) continue;
            if (!buf[0] || buf[0] == '.' || strchr(buf, '\n')) continue;
            size_t len = strlen(buf);
            char *copy = (char *)malloc(len + 1u);
            if (!copy) break;
            memcpy(copy, buf, len + 1u);
            names[count++] = copy;
        }
        qsort(names, count, sizeof(char *), compare_names);
        size_t kept = 0;
        for (size_t i = 0; i < count; i++) {
            if (kept && strcasecmp(names[kept - 1u], names[i]) == 0) {
                free(names[i]);
                names[i] = NULL;
                continue;
            }
            if (kept != i) {
                names[kept] = names[i];
                names[i] = NULL;
            }
            need += strlen(names[kept]) + 1u;
            kept++;
        }
        if (out && need <= cap) {
            uint8_t *dst = out;
            for (size_t i = 0; i < kept; i++) {
                size_t len = strlen(names[i]);
                memcpy(dst, names[i], len);
                dst[len] = '\n';
                dst += len + 1u;
            }
        }
        for (size_t i = 0; i < kept; i++) free(names[i]);
    }
    free(names);
    CFRelease(fams);
    return need;
}

#else

#include <stddef.h>
#include <stdint.h>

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
