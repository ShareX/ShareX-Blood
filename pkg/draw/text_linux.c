// Headless text for pkg/draw: Fontconfig picks the font, HarfBuzz shapes, FreeType gives the
// glyph outlines. No window, no GPU, no glyph atlas. See contracts/draw.md.
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <fontconfig/fontconfig.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MULTIPLE_MASTERS_H
#include FT_OUTLINE_H
#include FT_TRUETYPE_TABLES_H
#include <hb-ft.h>
#include <hb.h>

#define MAX_FACES 32
#define MAX_TEXT 16384u
#define MAX_FAMILY 128u
#define MAX_AXES 16u
#define TAB_SPACES 8.0f
#define MISS_CAP 512u
#define BOLD 1u
#define ITALIC 2u

typedef struct {
    char *file;
    int index;
    int embolden;
    int oblique;
    char *variations;
    FT_Face face;
    uint64_t used;
} Face;

typedef struct {
    float *out;
    size_t cap;
    size_t len;
    float ox;
    int open;
} Sink;

typedef struct {
    char family[MAX_FAMILY + 1];
    uint32_t style;
    uint32_t cp;
    uint8_t used;
} MissEntry;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static FT_Library library;
static Face faces[MAX_FACES];
static int face_count;
static uint64_t uses;
static MissEntry miss_cache[MISS_CAP];
static size_t miss_count;

static uint32_t miss_hash(const char *family, uint32_t style, uint32_t cp) {
    uint32_t h = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)family; *p; p++) {
        h ^= *p;
        h *= 16777619u;
    }
    h ^= style;
    h *= 16777619u;
    h ^= cp;
    h *= 16777619u;
    return h;
}

static int miss_has(const char *family, uint32_t style, uint32_t cp) {
    uint32_t mask = MISS_CAP - 1u;
    uint32_t idx = miss_hash(family, style, cp) & mask;
    for (uint32_t n = 0; n < MISS_CAP; n++) {
        const MissEntry *e = &miss_cache[idx];
        if (!e->used) return 0;
        if (e->cp == cp && e->style == style && strcmp(e->family, family) == 0) return 1;
        idx = (idx + 1u) & mask;
    }
    return 0;
}

static void miss_put(const char *family, uint32_t style, uint32_t cp) {
    if (miss_count >= (MISS_CAP * 3u) / 4u) {
        memset(miss_cache, 0, sizeof miss_cache);
        miss_count = 0;
    }
    uint32_t mask = MISS_CAP - 1u;
    uint32_t idx = miss_hash(family, style, cp) & mask;
    for (uint32_t n = 0; n < MISS_CAP; n++) {
        MissEntry *e = &miss_cache[idx];
        if (!e->used) {
            size_t len = strlen(family);
            if (len > MAX_FAMILY) len = MAX_FAMILY;
            memcpy(e->family, family, len);
            e->family[len] = 0;
            e->style = style;
            e->cp = cp;
            e->used = 1;
            miss_count++;
            return;
        }
        if (e->cp == cp && e->style == style && strcmp(e->family, family) == 0) return;
        idx = (idx + 1u) & mask;
    }
}

static void put(Sink *s, float v) {
    if (s->len < s->cap) s->out[s->len] = v;
    s->len++;
}

static void drop_face(Face *f) {
    if (f->face) FT_Done_Face(f->face);
    free(f->file);
    free(f->variations);
    memset(f, 0, sizeof *f);
}

// Moves a variable font to the axis values Fontconfig chose, such as "wght=700".
static void set_axes(FT_Face face, const char *text) {
    FT_MM_Var *mm = NULL;
    if (!*text || !FT_HAS_MULTIPLE_MASTERS(face) || FT_Get_MM_Var(face, &mm)) return;
    FT_Fixed at[MAX_AXES];
    if (mm->num_axis <= MAX_AXES && !FT_Get_Var_Design_Coordinates(face, mm->num_axis, at)) {
        while (*text) {
            size_t n = strcspn(text, ",");
            hb_variation_t v;
            if (hb_variation_from_string(text, (int)n, &v)) {
                for (FT_UInt i = 0; i < mm->num_axis; i++) {
                    FT_Var_Axis *axis = &mm->axis[i];
                    float low = axis->minimum / 65536.0f, high = axis->maximum / 65536.0f;
                    if (axis->tag != v.tag || !(v.value == v.value)) continue;
                    at[i] = (FT_Fixed)((v.value < low ? low : v.value > high ? high : v.value) * 65536.0f);
                }
            }
            text += n + (text[n] == ',');
        }
        FT_Set_Var_Design_Coordinates(face, mm->num_axis, at);
    }
    FT_Done_MM_Var(library, mm);
}

// The best installed outline font for the family and style, optionally one that has `cp`.
// `keep1` and `keep2` are faces still in use: they are never the one that makes room.
static Face *match_face(const char *family, uint32_t style, uint32_t cp, const Face *keep1, const Face *keep2) {
    FcPattern *p = FcPatternCreate();
    if (!p) return NULL;
    FcPatternAddString(p, FC_FAMILY, (const FcChar8 *)family);
    FcPatternAddInteger(p, FC_WEIGHT, (style & BOLD) ? FC_WEIGHT_BOLD : FC_WEIGHT_REGULAR);
    FcPatternAddInteger(p, FC_SLANT, (style & ITALIC) ? FC_SLANT_ITALIC : FC_SLANT_ROMAN);
    FcPatternAddBool(p, FC_OUTLINE, FcTrue);
    if (cp) {
        FcCharSet *cs = FcCharSetCreate();
        if (cs) {
            FcCharSetAddChar(cs, cp);
            FcPatternAddCharSet(p, FC_CHARSET, cs);
            FcCharSetDestroy(cs);
        }
    }
    FcConfigSubstitute(NULL, p, FcMatchPattern);
    FcDefaultSubstitute(p);
    FcResult result;
    FcPattern *m = FcFontMatch(NULL, p, &result);
    FcPatternDestroy(p);
    if (!m) return NULL;

    FcChar8 *file = NULL;
    int index = 0, weight = FC_WEIGHT_REGULAR, slant = FC_SLANT_ROMAN;
    FcBool outline = FcFalse;
    FcChar8 *axes = NULL;
    Face *found = NULL;
    if (FcPatternGetString(m, FC_FILE, 0, &file) != FcResultMatch) goto done;
    if (FcPatternGetBool(m, FC_OUTLINE, 0, &outline) != FcResultMatch || !outline) goto done;
    FcPatternGetInteger(m, FC_INDEX, 0, &index);
    if (FcPatternGetString(m, FC_FONT_VARIATIONS, 0, &axes) != FcResultMatch) axes = (FcChar8 *)"";
    FcPatternGetInteger(m, FC_WEIGHT, 0, &weight);
    FcPatternGetInteger(m, FC_SLANT, 0, &slant);
    int embolden = (style & BOLD) && weight < FC_WEIGHT_DEMIBOLD;
    int oblique = (style & ITALIC) && slant == FC_SLANT_ROMAN;
    for (int i = 0; i < face_count; i++) {
        Face *f = &faces[i];
        if (f->file && f->index == index && f->embolden == embolden && f->oblique == oblique &&
            strcmp(f->file, (const char *)file) == 0 && strcmp(f->variations, (const char *)axes) == 0) {
            found = f;
            goto done;
        }
    }
    FT_Face face;
    if (FT_New_Face(library, (const char *)file, index, &face)) goto done;
    char *file_copy = strdup((const char *)file), *axes_copy = strdup((const char *)axes);
    if (!file_copy || !axes_copy) {
        free(file_copy);
        free(axes_copy);
        FT_Done_Face(face);
        goto done;
    }
    set_axes(face, axes_copy);
    Face *slot = NULL;
    if (face_count < MAX_FACES) {
        slot = &faces[face_count++];
    } else {
        for (int i = 0; i < MAX_FACES; i++) {
            if (&faces[i] != keep1 && &faces[i] != keep2 && (!slot || faces[i].used < slot->used)) slot = &faces[i];
        }
        drop_face(slot);
    }
    slot->file = file_copy;
    slot->variations = axes_copy;
    slot->index = index;
    slot->embolden = embolden;
    slot->oblique = oblique;
    slot->face = face;
    found = slot;
done:
    if (found) found->used = ++uses;
    FcPatternDestroy(m);
    return found;
}

static int has_char(const Face *f, uint32_t cp) {
    return FT_Get_Char_Index(f->face, cp) != 0;
}

static Face *resolve_face(const char *family, uint32_t style, uint32_t cp,
                          Face *primary, const Face *keep, Face **fallback) {
    if (cp <= 0x20 || has_char(primary, cp)) return primary;
    if (*fallback && has_char(*fallback, cp)) return *fallback;
    if (miss_has(family, style, cp)) return primary;
    Face *other = match_face(family, style, cp, primary, keep);
    if (other && has_char(other, cp)) {
        *fallback = other;
        return other;
    }
    miss_put(family, style, cp);
    return primary;
}

static uint32_t decode(const uint8_t *s, size_t n, size_t *at) {
    size_t i = *at;
    uint32_t c = s[i];
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if (more) c &= 0x3Fu >> more;
    i++;
    while (more-- > 0 && i < n) c = (c << 6) | (s[i++] & 0x3Fu);
    *at = i;
    return c;
}

// Joiners, variation selectors and combining marks stay with the font of the letter before them.
static int sticks(uint32_t cp) {
    return cp == 0x200C || cp == 0x200D || (cp >= 0x0300 && cp <= 0x036F) ||
           (cp >= 0xFE00 && cp <= 0xFE0F) || (cp >= 0x1F3FB && cp <= 0x1F3FF);
}

// Tabs, carriage returns and other control characters take space or none, but draw nothing.
static int is_control(uint32_t cp) {
    return cp < 0x20 || cp == 0x7F;
}

static float shift_y;

static void point(Sink *s, const FT_Vector *p) {
    put(s, s->ox + p->x / 64.0f);
    put(s, -p->y / 64.0f - shift_y);
}

static int move_at(const FT_Vector *to, void *user) {
    Sink *s = user;
    if (s->open) put(s, 4);
    s->open = 1;
    put(s, 0);
    point(s, to);
    return 0;
}

static int line_at(const FT_Vector *to, void *user) {
    Sink *s = user;
    put(s, 1);
    point(s, to);
    return 0;
}

static int conic_at(const FT_Vector *c, const FT_Vector *to, void *user) {
    Sink *s = user;
    put(s, 2);
    point(s, c);
    point(s, to);
    return 0;
}

static int cubic_at(const FT_Vector *c1, const FT_Vector *c2, const FT_Vector *to, void *user) {
    Sink *s = user;
    put(s, 3);
    point(s, c1);
    point(s, c2);
    point(s, to);
    return 0;
}

static void set_size(Face *f, float px) {
    FT_Set_Char_Size(f->face, 0, (FT_F26Dot6)(px * 64.0f + 0.5f), 72, 72);
    FT_Matrix m = {0x10000, f->oblique ? 0x366A : 0, 0, 0x10000};
    FT_Set_Transform(f->face, &m, NULL);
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
    name[family_len] = 0;
    if (!family_len) strcpy(name, "sans-serif");

    pthread_mutex_lock(&lock);
    size_t result = 0;
    float *clusters = NULL;
    hb_buffer_t *buffer = NULL;
    if (!library && FT_Init_FreeType(&library)) goto done;
    Face *primary = match_face(name, style, 0, NULL, NULL);
    if (!primary) primary = match_face("sans-serif", style, 0, NULL, NULL);
    if (!primary) goto done;
    set_size(primary, size_px);
    // Not `metrics.ascender`: FreeType rounds that to whole pixels.
    float ascent = (float)FT_MulFix(primary->face->ascender, primary->face->size->metrics.y_scale) / 64.0f;
    float descent = -(float)FT_MulFix(primary->face->descender, primary->face->size->metrics.y_scale) / 64.0f;
    float under_at = -(float)FT_MulFix(primary->face->underline_position, primary->face->size->metrics.y_scale) / 64.0f;
    float under_w = (float)FT_MulFix(primary->face->underline_thickness, primary->face->size->metrics.y_scale) / 64.0f;
    if (under_w < 1.0f) under_w = size_px / 14.0f;
    if (under_at <= 0.0f) under_at = size_px / 9.0f;

    Sink sink = {out, cap, 0, 0.0f, 0};
    const float head[7] = {ascent, descent, under_at - under_w / 2.0f, under_w, 0, 0, 0};
    for (int i = 0; i < 7; i++) put(&sink, head[i]);

    buffer = hb_buffer_create();
    clusters = malloc((text_len ? text_len : 1) * 3 * sizeof *clusters);
    if (!clusters) goto done;
    size_t cluster_count = 0;

    // First pass: the clusters, so they sit before the outlines. Second pass: the outlines.
    for (int pass = 0; pass < 2; pass++) {
        float pen = 0.0f;
        size_t at = 0;
        size_t path_start = sink.len;
        Face *fallback = NULL;
        while (at < text_len) {
            size_t start = at, peek = at;
            uint32_t cp = decode(text, text_len, &peek);
            Face *face = resolve_face(name, style, cp, primary, primary, &fallback);
            at = peek;
            while (at < text_len) {
                size_t next = at;
                uint32_t c = decode(text, text_len, &next);
                if (!sticks(c)) {
                    Face *next_face = resolve_face(name, style, c, primary, face, &fallback);
                    if (next_face != face) break;
                }
                at = next;
            }
            set_size(face, size_px);
            hb_font_t *font = hb_ft_font_create_referenced(face->face);
            hb_ft_font_set_load_flags(font, FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP);
            hb_buffer_clear_contents(buffer);
            hb_buffer_add_utf8(buffer, (const char *)text, (int)text_len, (unsigned)start, (int)(at - start));
            hb_buffer_guess_segment_properties(buffer);
            hb_shape(font, buffer, NULL, 0);
            float space = hb_font_get_glyph_h_advance(font, FT_Get_Char_Index(face->face, ' ')) / 64.0f;
            unsigned n = 0;
            hb_glyph_info_t *info = hb_buffer_get_glyph_infos(buffer, &n);
            hb_glyph_position_t *pos = hb_buffer_get_glyph_positions(buffer, &n);
            for (unsigned g = 0; g < n; g++) {
                float advance = pos[g].x_advance / 64.0f + (face->embolden ? size_px / 24.0f : 0.0f);
                uint8_t first = text[info[g].cluster];
                if (is_control(first)) {
                    advance = 0.0f;
                    if (first == '\t' && space > 0.0f) advance = (floorf(pen / (TAB_SPACES * space)) + 1.0f) * TAB_SPACES * space - pen;
                }
                if (pass == 0) {
                    float byte = (float)info[g].cluster;
                    if (cluster_count && clusters[(cluster_count - 1) * 3] == byte) {
                        clusters[(cluster_count - 1) * 3 + 2] += advance;
                    } else if (cluster_count < text_len) {
                        clusters[cluster_count * 3] = byte;
                        clusters[cluster_count * 3 + 1] = pen;
                        clusters[cluster_count * 3 + 2] = advance;
                        cluster_count++;
                    }
                } else if (!is_control(first) &&
                           !FT_Load_Glyph(face->face, info[g].codepoint, FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP) &&
                           face->face->glyph->format == FT_GLYPH_FORMAT_OUTLINE) {
                    FT_Outline *o = &face->face->glyph->outline;
                    if (face->embolden) FT_Outline_Embolden(o, (FT_Pos)(size_px * 64.0f / 24.0f));
                    FT_Outline_Funcs funcs = {move_at, line_at, conic_at, cubic_at, 0, 0};
                    sink.ox = pen + pos[g].x_offset / 64.0f;
                    shift_y = pos[g].y_offset / 64.0f;
                    FT_Outline_Decompose(o, &funcs, &sink);
                    if (sink.open) put(&sink, 4);
                    sink.open = 0;
                }
                pen += advance;
            }
            hb_font_destroy(font);
        }
        if (pass == 0) {
            for (size_t i = 0; i < cluster_count * 3; i++) put(&sink, clusters[i]);
            if (cap > 5) {
                out[4] = pen;
                out[5] = (float)cluster_count;
            }
        } else if (cap > 6) {
            out[6] = (float)(sink.len - path_start);
        }
    }
    result = sink.len;
done:
    free(clusters);
    if (buffer) hb_buffer_destroy(buffer);
    pthread_mutex_unlock(&lock);
    return result;
}

static int compare_names(const void *a, const void *b) { return strcasecmp(*(const char *const *)a, *(const char *const *)b); }

// The names of the installed font families, each once, one per line. Returns the bytes that they need; more than `cap`
// means that nothing was written.
size_t blood_draw_font_families(uint8_t *out, size_t cap) {
    pthread_mutex_lock(&lock);
    size_t need = 0;
    FcPattern *pattern = FcPatternCreate();
    FcObjectSet *objects = FcObjectSetBuild(FC_FAMILY, (char *)NULL);
    FcFontSet *set = pattern && objects ? FcFontList(NULL, pattern, objects) : NULL;
    const char **names = set && set->nfont > 0 ? malloc((size_t)set->nfont * sizeof *names) : NULL;
    if (names) {
        size_t count = 0;
        for (int i = 0; i < set->nfont; i++) {
            FcChar8 *name = NULL;
            if (FcPatternGetString(set->fonts[i], FC_FAMILY, 0, &name) != FcResultMatch || !name || !name[0] || name[0] == '.') continue;
            if (strlen((const char *)name) > MAX_FAMILY || strchr((const char *)name, '\n')) continue;
            names[count++] = (const char *)name;
        }
        qsort(names, count, sizeof *names, compare_names);
        size_t kept = 0;
        for (size_t i = 0; i < count; i++) {
            if (kept && strcasecmp(names[kept - 1], names[i]) == 0) continue;
            names[kept++] = names[i];
            need += strlen(names[i]) + 1;
        }
        if (need <= cap) {
            for (size_t i = 0; i < kept; i++) {
                size_t n = strlen(names[i]);
                memcpy(out, names[i], n);
                out[n] = '\n';
                out += n + 1;
            }
        }
    }
    free(names);
    if (set) FcFontSetDestroy(set);
    if (objects) FcObjectSetDestroy(objects);
    if (pattern) FcPatternDestroy(pattern);
    pthread_mutex_unlock(&lock);
    return need;
}
