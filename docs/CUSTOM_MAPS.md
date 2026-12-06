# Custom maps / Пользовательские карты

The launcher can import community maps from the NZ:P
[Map Releases](https://github.com/nzp-team/nzportable/discussions/categories/map-releases) board.

**По-русски:** в лаунчере нажмите **«Импортировать карту (ZIP)»**, выберите скачанный архив — карта появится в игре
во вкладке **USER** выбора карты. **«Мои карты»** — список и удаление.

## Using it

1. Import the game data first (the map buttons stay disabled until the game is installed).
2. Download a map ZIP from a release post (the `DOWNLOAD` link). Posts labelled **Meets Install Standard** are the
   safest choice.
3. Launcher → **Импортировать карту (ZIP)** → pick the file. The status line reports the maps added.
4. Start the game: **SOLO / COOP → map select → USER**. The engine builds the map list when the game starts, so a map
   imported while the game is running appears after the game is closed and started again.
5. **Мои карты** lists imported packs; tapping one asks for confirmation and removes only that pack's files.

Re-importing the game data (**«Импортировать игровые данные из ZIP»**) keeps the imported maps.

## What a map ZIP must look like

The NZ:P [Install Standard](https://github.com/nzp-team/nzportable/discussions/159): the archive root is the contents of
the `nzp` folder, so opening it shows `maps/`, `sound/`, … directly. The importer also finds the pack when it is wrapped
(`nzp/maps/…` or `Map Name/nzp/maps/…`, up to three levels deep). Only **ZIP** is supported (not RAR/7z).

Typical contents:

| Path | Purpose |
| --- | --- |
| `maps/<name>.bsp` | the map (required) |
| `maps/<name>.txt` | title, description, author, thumbnail/settings flags (read by the engine's map menu) |
| `maps/<name>.lit`, `.ent` … | lighting / extras |
| `gfx/menu/custom/<name>.*` | menu thumbnail |
| `sound/`, `models/`, `textures/`, `sprites/`, `music/`, `progs/`, `env/`, `particles/`, `gfx/` | map assets |

## Rules the importer enforces

The engine (`third_party/vril/source/menu/menu_custommaps.c`, `gl_model.c`) dictates most of these:

- **BSP version 29 or 30 only.** Anything else (for example BSP2) would abort the game when the map loads, so the pack
  is rejected up front with the detected format.
- **Map file names**: Latin letters, digits, `_` and `-`, up to 48 characters, lower-case `.bsp`. Spaces or other
  characters are rejected (they break the `map` command and the file lookup).
- **At most 250 `.bsp` files in total** (stock maps included). The engine aborts at 256.
- **A map may not take the name of a stock map**, or of a map from a different pack.
- **Nothing outside game-content folders is installed**, and `.dat` (QuakeC programs, e.g. `progs.dat`), `.cfg`, `.rc`,
  `.pak/.pk3/.pk4`, native libraries, scripts and hidden files are always skipped, so a map pack cannot replace game
  logic or run console scripts. The launcher reports how many files were skipped.
- **Existing game files are never overwritten** (stock sounds, models, textures). The launcher reports how many were left
  alone. Files that belong to an earlier import of the *same* pack are replaced, so updating a map works.
- ZIP entries cannot escape the app directory (`../`, absolute or drive paths are rejected); limits: 20 000 files,
  768 MiB unpacked.
- **All or nothing**: everything is validated before the game folder is touched, and a failure part-way restores the
  previous state.

## How it is stored

Files are written into `files/game/nzp` (what the engine scans). Ownership is recorded per pack in
`files/game/.usermaps/<id>.list` (one `nzp`-relative path per line, `<id>` = the pack's first map name), which is what
makes update, removal and "keep maps when the game data is re-imported" possible. A file shared by two packs is only
deleted when the last one is removed. No storage permission is requested; the file comes from the system document picker.

## Tests

`tests/MapInstallerTest.java` (run by `tests/run_host_tests.sh`) covers the three archive layouts, zip-slip variants, bad
BSP versions/names, the stock-file and code/config protections, update with dropped files, rollback of a commit that fails
half-way, shared files, removal, and map retention across a game-data re-import.

Not covered by automated tests: the launcher screens themselves, and loading a real community map on a device.
