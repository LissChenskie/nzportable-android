// SPDX-License-Identifier: GPL-2.0-or-later
/* Language tables: the real i18n.c on the host. Checks lookup rules and, for both shipped languages, that every Cyrillic letter
 * of every translation has a glyph (a missing letter would be drawn as garbage). Run from the repository root. */
#include "i18n_stub.h"
#include "../third_party/vril/source/i18n.h"
#include <assert.h>

int com_filesize;
char com_gamedir[MAX_OSPATH] = ".";
static const char *current_language = "en";
static byte file_buffer[1 << 20];

byte *COM_LoadTempFile(char *path) {
    char real[300];
    if (!strcmp(path, "language.txt")) { memcpy(file_buffer, current_language, strlen(current_language)); com_filesize = (int)strlen(current_language); return file_buffer; }
    snprintf(real, sizeof(real), "android/app/src/main/assets/%s", path);
    FILE *f = fopen(real, "rb");
    if (!f) return NULL;
    com_filesize = (int)fread(file_buffer, 1, sizeof(file_buffer), f);
    fclose(f);
    return file_buffer;
}
void COM_WriteFile(char *a, void *b, int c) { (void)a; (void)b; (void)c; }
void Con_Printf(const char *fmt, ...) { (void)fmt; }
void Cvar_RegisterVariable(cvar_t *v) { (void)v; }
void Cmd_AddCommand(char *n, void (*f)(void)) { (void)n; (void)f; }
int Cmd_Argc(void) { return 0; }
char *Cmd_Argv(int i) { (void)i; return ""; }

static void check_glyphs(const char *code) {
    char path[128];
    snprintf(path, sizeof(path), "android/app/src/main/assets/lang/%s.txt", code);
    FILE *f = fopen(path, "rb");
    assert(f);
    static unsigned char text[1 << 20];
    const size_t n = fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    text[n] = 0;
    int cyrillic = 0, lines = 0;
    for (size_t i = 0; i < n; i++) {
        if (text[i] == '\n') lines++;
        if (text[i] >= 0x80) {
            int cp;
            const int used = I18N_DecodeCyrillic(text + i, &cp);
            if (!used) { fprintf(stderr, "%s: byte 0x%02X at %zu is not a supported letter\n", path, text[i], i); assert(0); }
            i += (size_t)used - 1;
            cyrillic++;
        }
    }
    assert(cyrillic > 1000 && lines > 300);
    printf("%s: %d lines, %d Cyrillic letters, all have a glyph\n", code, lines, cyrillic);
}

static void lookups(const char *code) {
    current_language = code;
    I18N_Init();
    assert(I18N_Active());
    assert(!strcmp(I18N_Language(), code));
    const char *t = I18N_Translate("main menu");                   /* case-insensitive */
    assert(strcmp(t, "main menu") != 0 && !strcmp(t, I18N_Translate("MAIN MENU")));
    assert(!strcmp(I18N_Translate("Never translated text"), "Never translated text"));
    char kept[256];
    snprintf(kept, sizeof(kept), "%s", I18N_Translate("LAN HOST  192.168.1.5:26000"));     /* pattern, the capture is kept */
    assert(strstr(kept, "192.168.1.5:26000"));
    snprintf(kept, sizeof(kept), "%s", I18N_Translate("Press X to buy Y"));
    assert(strstr(kept, "X") && strstr(kept, "Y"));
    snprintf(kept, sizeof(kept), "%s", I18N_Translate("You Survived 7 Rounds"));
    assert(strstr(kept, "7"));
    snprintf(kept, sizeof(kept), "%s", I18N_Translate("You Survived 1 Round"));
    assert(strstr(kept, "1"));
}

int main(void) {
    assert(I18N_GlyphCount() >= 37);
    int cp;
    assert(I18N_DecodeCyrillic((const unsigned char *)"\xD1\x8F", &cp) == 2 && I18N_GlyphIndex(cp) == I18N_GlyphIndex(0x42F));   /* я folds to Я */
    assert(I18N_DecodeCyrillic((const unsigned char *)"\xD2\x91", &cp) == 2 && I18N_GlyphIndex(cp) == I18N_GlyphIndex(0x490));   /* ґ */
    assert(I18N_DecodeCyrillic((const unsigned char *)"\xD0\x80", &cp) == 0);                /* Ѐ is not drawn */
    assert(I18N_DecodeCyrillic((const unsigned char *)"A", &cp) == 0);
    current_language = "en";
    I18N_Init();
    assert(!I18N_Active() && !strcmp(I18N_Translate("MAIN MENU"), "MAIN MENU"));
    lookups("ru");
    lookups("uk");
    check_glyphs("ru");
    check_glyphs("uk");
    printf("i18n: lookup rules, patterns and glyph coverage passed\n");
    return 0;
}
