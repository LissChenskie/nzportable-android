// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
/* Interface language. The game's text (menus, HUD, prompts coming from the QuakeC progs) is translated at draw time:
 * nzp/lang/<code>.txt holds "English text<TAB>translation" lines, the active code is read from nzp/language.txt
 * (written by the Android launcher). Every string that reaches Draw_ColoredString / getTextWidth goes through
 * I18N_Translate, so a string that has no entry is simply drawn as before. See docs/LOCALIZATION.md. */

void I18N_Init(void);                                   /* after the file system and Draw_Init's charset are up */
const char *I18N_Language(void);                        /* "en", "ru", "uk" */
int I18N_Active(void);                                  /* 1 when a non-English table is loaded */
/* The translation of s (case-insensitive exact match, then "{}" patterns), or s itself. The result lives until a few more
 * calls; copy it if it has to stay. Never NULL for non-NULL input. */
const char *I18N_Translate(const char *s);
/* Cyrillic glyph support: UTF-8 decoding for the font code in r_draw.c. */
int I18N_DecodeCyrillic(const unsigned char *s, int *codepoint);  /* bytes used, 0 when not a supported Cyrillic letter */
int I18N_GlyphIndex(int codepoint);                     /* slot in the glyph texture (capitals; lower case folds), -1 none */
int I18N_GlyphWidth(int index);
const unsigned char *I18N_GlyphRows(int index);
int I18N_GlyphCount(void);
