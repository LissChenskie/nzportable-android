# Language / Язык / Мова

The launcher has a **language button** (a flag, the language name, a drop-down arrow). It lists 🇬🇧 English, 🇷🇺 Русский and 🇺🇦 Українська.
One choice switches **the launcher, the Android dialogs and the text inside the game**. Without a choice the phone's language is used (ru, uk, otherwise English).
The choice is stored in `files/language.txt`, outside the game folder, so importing the game data again does not lose it.

## How the game is translated

The game's text comes from three places: the launcher/dialogs (Java), the touch menus (C, in this repository) and the QuakeC `progs.dat` of the
PC release (HUD prompts, messages). `progs.dat` is not part of this repository and is not modified. Instead the engine translates **at draw time**:

1. `Lang.sync()` copies `assets/lang/*.txt` to `game/nzp/lang/` and writes the code to `game/nzp/language.txt` before every start.
2. `I18N_Init()` (`third_party/vril/source/i18n.c`, called from `Draw_Init`) reads `language.txt` and loads `lang/<code>.txt`.
3. Every string that reaches `Draw_ColoredString` / `getTextWidth` goes through `I18N_Translate()`. A string with no entry is drawn as before.
   The touch menus translate before they measure and wrap (`tm_set_translator`), so long hints wrap in the language they are shown in.
4. Cyrillic is drawn from a second glyph texture built from `i18n_font.h` (the game's `gfx/charset` has no Cyrillic). Letters are capitals
   (lower case is folded to capitals, like the all-caps menus); texts are UTF-8.

## Translation files

`assets/lang/ru.txt`, `uk.txt`: one entry per line, `English<TAB>translation`. `#` starts a comment.
* Keys match the whole string, ignoring case.
* `{}` in a key matches any text and is put back, in order, where the translation has `{}`:
  `Press {} to {}	Нажмите {}, чтобы {}`.
* Only ASCII punctuation and Russian/Ukrainian letters are available in the font; `scripts/lang_catalog.py` flattens `—`, `«»`, `…`.

The files are generated from `scripts/lang_catalog.py` (edit it, then run `python3 scripts/lang_catalog.py`). The glyphs come from
`scripts/gen_cyrillic_font.py` -> `i18n_font.h`.

## Texts that are still English

Strings that live only in `progs.dat` are not known to this repository. To find them: in the in-game console run
`language_log_missing 1`, play, and collect `game/nzp/lang/missing_<code>.txt` (`Android/data/org.nzportable.android/files` has the game folder
under `files/game` in the app's private storage; use `adb run-as`). Every untranslated text is listed once with an empty translation after the TAB.
Add the lines to `scripts/lang_catalog.py` (or paste them into `ru.txt` / `uk.txt`) and rebuild.

Also: `language ru` in the console switches the language at once (and saves it); `language en` goes back.

## Adding a language

1. Add the code, flag and name to `Lang.CODES/FLAGS/NAMES` and a column to the table in `Lang.java`.
2. Add the column to `scripts/lang_catalog.py` and generate `<code>.txt`.
3. Latin-based languages work with the game font as it is (accented letters need glyphs added to `i18n_font.h`); other scripts need more glyphs.

## Tests

`tests/test_i18n.c` (in `tests/run_host_tests.sh`) builds the real `i18n.c` on the host, checks the lookup rules and the patterns, and checks that
**every letter of every shipped translation has a glyph**.
