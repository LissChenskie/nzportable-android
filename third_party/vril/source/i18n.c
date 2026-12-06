// SPDX-License-Identifier: GPL-2.0-or-later
#include "nzportable_def.h"
#include "i18n.h"
#include "i18n_font.h"
#include <ctype.h>

#define I18N_MAX_ENTRIES 4096
#define I18N_MAX_PATTERNS 256
#define I18N_MAX_SEGMENTS 5
#define I18N_RING 16
#define I18N_RING_SIZE 1024

typedef struct { char *key; char *value; unsigned int hash; } i18n_entry;
typedef struct { char *segment[I18N_MAX_SEGMENTS]; int segments; char *value; } i18n_pattern;

static char language[8] = "en";
static i18n_entry entries[I18N_MAX_ENTRIES];
static int entry_count;
static int table[I18N_MAX_ENTRIES * 2];            /* open addressing, index+1 into entries, 0 empty */
static i18n_pattern patterns[I18N_MAX_PATTERNS];
static int pattern_count;
static char ring[I18N_RING][I18N_RING_SIZE];
static int ring_next;
static cvar_t i18n_log_missing = {"language_log_missing", "0"};

static unsigned int hash_fold(const char *s) {
    unsigned int h = 2166136261u;
    for (; *s; s++) h = (h ^ (unsigned char)tolower((unsigned char)*s)) * 16777619u;
    return h;
}
static int equal_fold(const char *a, const char *b) {
    for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    return *a == *b;
}
static int prefix_fold(const char *s, const char *prefix, int n) {
    for (int i = 0; i < n; i++) if (!s[i] || tolower((unsigned char)s[i]) != tolower((unsigned char)prefix[i])) return 0;
    return 1;
}
static char *dup_range(const char *s, int n) { char *r = (char *)malloc((size_t)n + 1); memcpy(r, s, (size_t)n); r[n] = 0; return r; }

static void clear_table(void) {
    for (int i = 0; i < entry_count; i++) { free(entries[i].key); free(entries[i].value); }
    for (int i = 0; i < pattern_count; i++) { for (int k = 0; k < patterns[i].segments; k++) free(patterns[i].segment[k]); free(patterns[i].value); }
    entry_count = pattern_count = 0;
    memset(table, 0, sizeof(table));
}

static void add_entry(const char *key, int key_len, const char *value, int value_len) {
    if (!key_len || !value_len) return;
    char *k = dup_range(key, key_len), *v = dup_range(value, value_len);
    if (strstr(k, "{}")) {                                  /* pattern: literal segments around the placeholders */
        if (pattern_count >= I18N_MAX_PATTERNS) { free(k); free(v); return; }
        i18n_pattern *p = &patterns[pattern_count];
        const char *c = k;
        p->segments = 0;
        for (;;) {
            const char *hit = strstr(c, "{}");
            if (p->segments >= I18N_MAX_SEGMENTS) break;
            p->segment[p->segments++] = dup_range(c, hit ? (int)(hit - c) : (int)strlen(c));
            if (!hit) break;
            c = hit + 2;
        }
        p->value = v;
        pattern_count++;
        free(k);
        return;
    }
    if (entry_count >= I18N_MAX_ENTRIES) { free(k); free(v); return; }
    unsigned int h = hash_fold(k);
    int slot = (int)(h % (I18N_MAX_ENTRIES * 2));
    while (table[slot]) {                                   /* a later line replaces an earlier one */
        i18n_entry *e = &entries[table[slot] - 1];
        if (e->hash == h && equal_fold(e->key, k)) { free(e->key); free(e->value); e->key = k; e->value = v; return; }
        slot = (slot + 1) % (I18N_MAX_ENTRIES * 2);
    }
    entries[entry_count] = (i18n_entry){k, v, h};
    table[slot] = ++entry_count;
}

static void load_table(const char *code) {
    clear_table();
    if (!strcmp(code, "en")) return;
    char path[64];
    snprintf(path, sizeof(path), "lang/%s.txt", code);
    byte *data = COM_LoadTempFile(path);
    if (!data) { Con_Printf("language: %s not found, using English\n", path); return; }
    int size = com_filesize;
    int pos = 0;
    while (pos < size) {
        int end = pos;
        while (end < size && data[end] != '\n') end++;
        int line_end = end;
        if (line_end > pos && data[line_end - 1] == '\r') line_end--;
        const char *line = (const char *)data + pos;
        int len = line_end - pos;
        if (pos == 0 && len >= 3 && !memcmp(line, "\xEF\xBB\xBF", 3)) { line += 3; len -= 3; }   /* BOM */
        if (len > 0 && line[0] != '#') {
            int tab = 0;
            while (tab < len && line[tab] != '\t') tab++;
            if (tab < len) add_entry(line, tab, line + tab + 1, len - tab - 1);
        }
        pos = end + 1;
    }
    Con_Printf("language: %s, %d texts, %d patterns\n", code, entry_count, pattern_count);
}

static void read_language_file(char *out, int size) {
    snprintf(out, (size_t)size, "en");
    byte *data = COM_LoadTempFile("language.txt");
    if (!data) return;
    int n = 0;
    while (n < com_filesize && n < size - 1 && isalpha(data[n])) { out[n] = (char)tolower(data[n]); n++; }
    out[n] = 0;
    if (!n) snprintf(out, (size_t)size, "en");
}

static void set_language(const char *code) {
    if (strlen(code) < 2 || strlen(code) > 3) return;
    snprintf(language, sizeof(language), "%s", code);
    load_table(language);
}

static void I18N_Language_f(void) {
    if (Cmd_Argc() < 2) { Con_Printf("language is \"%s\" (en, ru, uk)\n", language); return; }
    set_language(Cmd_Argv(1));
    COM_WriteFile("language.txt", (void *)language, (int)strlen(language));
}

void I18N_Init(void) {
    char code[8];
    Cvar_RegisterVariable(&i18n_log_missing);
    Cmd_AddCommand("language", I18N_Language_f);
    read_language_file(code, sizeof(code));
    set_language(code);
}

const char *I18N_Language(void) { return language; }
int I18N_Active(void) { return entry_count + pattern_count > 0; }

static void log_missing(const char *s) {
    static unsigned int seen[1024];
    static int seen_count;
    int letters = 0;
    for (const char *p = s; *p; p++) if (isalpha((unsigned char)*p)) letters++;
    if (letters < 3) return;
    unsigned int h = hash_fold(s);
    for (int i = 0; i < seen_count; i++) if (seen[i] == h) return;
    if (seen_count >= 1024) return;
    seen[seen_count++] = h;
    char path[MAX_OSPATH + 64];
    snprintf(path, sizeof(path), "%s/lang/missing_%s.txt", com_gamedir, language);
    FILE *f = fopen(path, "a");
    if (f) { fprintf(f, "%s\t\n", s); fclose(f); }
}

static const char *match_pattern(const i18n_pattern *p, const char *s) {
    const char *capture[I18N_MAX_SEGMENTS];
    int capture_len[I18N_MAX_SEGMENTS];
    int n = p->segments;
    int first = (int)strlen(p->segment[0]);
    if (!prefix_fold(s, p->segment[0], first)) return NULL;
    const char *pos = s + first;
    if (n == 1) return *pos ? NULL : p->value;
    for (int i = 1; i < n; i++) {
        const char *seg = p->segment[i];
        int seg_len = (int)strlen(seg);
        const char *hit;
        if (i == n - 1) {                                   /* the last segment is a suffix */
            int rest = (int)strlen(pos);
            if (rest < seg_len) return NULL;
            hit = pos + rest - seg_len;
            if (!prefix_fold(hit, seg, seg_len)) return NULL;
        } else {
            hit = NULL;
            for (const char *c = pos; *c || !seg_len; c++) if (prefix_fold(c, seg, seg_len)) { hit = c; break; }
            if (!hit) return NULL;
        }
        capture[i - 1] = pos;
        capture_len[i - 1] = (int)(hit - pos);
        pos = hit + seg_len;
    }
    char *out = ring[ring_next];
    ring_next = (ring_next + 1) % I18N_RING;
    int o = 0, index = 0;
    for (const char *v = p->value; *v && o < I18N_RING_SIZE - 1; v++) {
        if (v[0] == '{' && v[1] == '}') {
            if (index < n - 1) for (int k = 0; k < capture_len[index] && o < I18N_RING_SIZE - 1; k++) out[o++] = capture[index][k];
            index++;
            v++;
        } else out[o++] = *v;
    }
    out[o] = 0;
    return out;
}

const char *I18N_Translate(const char *s) {
    if (!s || !*s) return s;
    if (!strcmp(language, "en")) return s;
    if (entry_count + pattern_count > 0) {
        unsigned int h = hash_fold(s);
        int slot = (int)(h % (I18N_MAX_ENTRIES * 2));
        while (table[slot]) {
            const i18n_entry *e = &entries[table[slot] - 1];
            if (e->hash == h && equal_fold(e->key, s)) return e->value;
            slot = (slot + 1) % (I18N_MAX_ENTRIES * 2);
        }
        for (int i = 0; i < pattern_count; i++) {
            const char *r = match_pattern(&patterns[i], s);
            if (r) return r;
        }
    }
    if (i18n_log_missing.value != 0) log_missing(s);
    return s;
}

/* ---- Cyrillic glyphs ---- */
int I18N_GlyphCount(void) { return I18N_GLYPH_COUNT; }
int I18N_GlyphWidth(int index) { return i18n_glyphs[index].width; }
const unsigned char *I18N_GlyphRows(int index) { return i18n_glyphs[index].rows; }

int I18N_GlyphIndex(int cp) {
    if (cp >= 0x430 && cp <= 0x44F) cp -= 0x20;             /* lower case folds to capitals */
    else if (cp == 0x451) cp = 0x401;
    else if (cp == 0x454) cp = 0x404;
    else if (cp == 0x456) cp = 0x406;
    else if (cp == 0x457) cp = 0x407;
    else if (cp == 0x491) cp = 0x490;
    for (int i = 0; i < I18N_GLYPH_COUNT; i++) if (i18n_glyphs[i].cp == cp) return i;
    return -1;
}

int I18N_DecodeCyrillic(const unsigned char *s, int *codepoint) {
    if ((s[0] == 0xD0 || s[0] == 0xD1 || s[0] == 0xD2) && (s[1] & 0xC0) == 0x80) {
        int cp = ((s[0] & 0x1F) << 6) | (s[1] & 0x3F);
        if (I18N_GlyphIndex(cp) >= 0) { *codepoint = cp; return 2; }
    }
    return 0;
}
