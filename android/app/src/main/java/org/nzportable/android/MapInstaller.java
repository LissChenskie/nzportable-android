// SPDX-License-Identifier: GPL-2.0-or-later
package org.nzportable.android;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.regex.Pattern;
import java.util.zip.*;

/**
 * Imports community map packs (NZ:P "Install Standard": a ZIP whose root is the contents of the nzp game folder)
 * into files/game/nzp. Pure Java so the ZIP boundary can be tested on the host as well as on Android.
 *
 * What the engine requires (third_party/vril): maps are the *.bsp files in nzp/maps, the list is built once at
 * start-up, BSP version must be 29 or 30, and more than 256 .bsp files there is a fatal error.
 *
 * Safety rules: ZIP paths are confined to a staging directory; only game-content folders are installed; code and
 * config files are never installed; files that already exist in the game and are not owned by a previously imported
 * pack (stock sounds, models, ...) are never overwritten; a failed import is rolled back.
 *
 * Ownership is recorded per pack in files/game/.usermaps/&lt;id&gt;.list (one nzp-relative path per line) so a pack
 * can be updated or removed, and so {@link #carryOver} can keep the maps when the game data itself is re-imported.
 */
public final class MapInstaller {
    static final long MAX_BYTES = 768L * 1024 * 1024;
    static final int MAX_FILES = 20000;
    /** The engine aborts above 256 .bsp files in nzp/maps (stock maps included), so stay clear of it. */
    static final int MAX_BSP_TOTAL = 250;
    private static final int BSP_HEADER_BYTES = 4 + 15 * 8;
    private static final Pattern MAP_NAME = Pattern.compile("[A-Za-z0-9_-]{1,48}");
    private static final Set<String> TOP_DIRS = new HashSet<>(Arrays.asList(
        "maps", "sound", "sounds", "models", "gfx", "textures", "sprites", "music", "progs", "env", "particles"));
    // Never installed from a map pack, wherever they sit: engine/game code, config scripts, archives, native code.
    private static final Set<String> BLOCKED_EXT = new HashSet<>(Arrays.asList(
        "dat", "cfg", "rc", "pak", "pk3", "pk4", "so", "dll", "dylib", "exe", "sh", "bat", "apk", "jar", "dex"));

    public static final class Result {
        public final String id;
        public final List<String> maps;
        /** Files written, files left alone because the game already has them, files ignored as unsafe/non-content. */
        public final int installed, kept, skipped;
        Result(String id, List<String> maps, int installed, int kept, int skipped) {
            this.id = id; this.maps = maps; this.installed = installed; this.kept = kept; this.skipped = skipped;
        }
    }

    public static final class Pack {
        public final String id;
        public final List<String> maps;
        public final int files;
        Pack(String id, List<String> maps, int files) { this.id = id; this.maps = maps; this.files = files; }
    }

    public static Result install(InputStream source, File filesDir) throws IOException {
        File game = new File(filesDir, "game"), nzp = new File(game, "nzp");
        if (!DataInstaller.ready(game)) throw new IOException("Сначала импортируйте игровые данные.");
        File stage = new File(filesDir, "map-staging"), backup = new File(filesDir, "map-backup");
        deleteTree(stage); deleteTree(backup);
        if (!stage.mkdirs()) throw new IOException("Не удалось создать временную папку");
        try {
            int skipped = extract(source, stage);
            File root = findRoot(stage);
            if (root == null) throw new IOException("В архиве не найдена папка maps с файлами .bsp. "
                + "Нужен ZIP, где в корне лежат maps, sound и т.д. (как папка nzp).");

            // Validate every map before touching the game directory.
            File[] bsps = new File(root, "maps").listFiles();
            List<String> maps = new ArrayList<>();
            if (bsps != null) for (File f : bsps) if (f.getName().toLowerCase(Locale.ROOT).endsWith(".bsp")) {
                checkBsp(f); maps.add(f.getName().substring(0, f.getName().length() - 4));
            }
            if (maps.isEmpty()) throw new IOException("В папке maps нет файлов .bsp");
            Collections.sort(maps);
            String id = maps.get(0); // stable across versions of the same pack, unlike the ZIP's file name

            List<String> files = new ArrayList<>();
            walk(root, "", files);
            List<String> plan = new ArrayList<>();
            for (String rel : files) { if (contentPath(rel)) plan.add(rel); else skipped++; }

            Map<String, Set<String>> manifests = readManifests(game);
            Set<String> owned = new HashSet<>();
            for (Set<String> s : manifests.values()) owned.addAll(s);
            Set<String> previous = manifests.containsKey(id) ? manifests.get(id) : Collections.<String>emptySet();

            // Decide per file before anything is moved: our own files are updated, everything else is left alone.
            List<String> write = new ArrayList<>();
            int kept = 0;
            for (String rel : plan) {
                boolean exists = new File(nzp, rel).exists();
                if (exists && !owned.contains(rel)) {
                    if (rel.startsWith("maps/") && rel.endsWith(".bsp"))
                        throw new IOException("Карта «" + rel.substring(5, rel.length() - 4) + "» уже есть в игре "
                            + "(стандартная или из другого набора под тем же именем).");
                    kept++;
                } else write.add(rel);
            }
            Set<String> allBsp = new HashSet<>(maps);
            File[] existing = new File(nzp, "maps").listFiles();
            if (existing != null) for (File f : existing) {
                String n = f.getName();
                if (n.toLowerCase(Locale.ROOT).endsWith(".bsp")) allBsp.add(n.substring(0, n.length() - 4));
            }
            if (allBsp.size() > MAX_BSP_TOTAL)
                throw new IOException("Слишком много карт: игра поддерживает не более " + MAX_BSP_TOTAL + ". Удалите ненужные.");

            commit(game, root, id, write, previous, manifests, backup);
            return new Result(id, maps, write.size(), kept, skipped);
        } finally {
            deleteTree(stage);
        }
    }

    /** Installed packs, newest data on disk; packs whose maps are gone are not listed. */
    public static List<Pack> list(File filesDir) throws IOException {
        File game = new File(filesDir, "game");
        List<Pack> packs = new ArrayList<>();
        for (Map.Entry<String, Set<String>> e : readManifests(game).entrySet()) {
            List<String> maps = new ArrayList<>();
            int files = 0;
            for (String rel : e.getValue()) {
                if (!new File(game, "nzp/" + rel).isFile()) continue;
                files++;
                if (rel.startsWith("maps/") && rel.endsWith(".bsp")) maps.add(rel.substring(5, rel.length() - 4));
            }
            if (maps.isEmpty()) continue;
            Collections.sort(maps);
            packs.add(new Pack(e.getKey(), maps, files));
        }
        Collections.sort(packs, new Comparator<Pack>() {
            @Override public int compare(Pack a, Pack b) { return a.id.compareToIgnoreCase(b.id); }
        });
        return packs;
    }

    /** Removes a pack and every file only it owns; files shared with another pack stay. */
    public static int remove(File filesDir, String id) throws IOException {
        if (!MAP_NAME.matcher(id).matches()) throw new IOException("Недопустимый идентификатор набора");
        File game = new File(filesDir, "game"), nzp = new File(game, "nzp");
        Map<String, Set<String>> manifests = readManifests(game);
        Set<String> mine = manifests.remove(id);
        if (mine == null) throw new IOException("Набор карт не найден");
        Set<String> others = new HashSet<>();
        for (Set<String> s : manifests.values()) others.addAll(s);
        int removed = 0;
        for (String rel : mine) {
            if (others.contains(rel)) continue;
            File f = new File(nzp, rel);
            if (f.isFile() && f.delete()) removed++;
            prune(f.getParentFile(), nzp);
        }
        Files.deleteIfExists(new File(game, ".usermaps/" + id + ".list").toPath());
        return removed;
    }

    /**
     * Called by {@link DataInstaller} while it stages a new game installation: copies every imported map file from the
     * current game into the new one, so re-importing the game data does not delete the player's maps. A file the new
     * game data already contains wins (it is then simply not owned by the pack any more).
     */
    public static void carryOver(File oldGame, File newGame) throws IOException {
        Map<String, Set<String>> manifests = readManifests(oldGame);
        Set<String> carried = new HashSet<>();
        for (Map.Entry<String, Set<String>> e : manifests.entrySet()) {
            Set<String> keep = new LinkedHashSet<>();
            for (String rel : e.getValue()) {
                File src = new File(oldGame, "nzp/" + rel), dst = new File(newGame, "nzp/" + rel);
                if (!src.isFile()) continue;
                if (carried.contains(rel)) { keep.add(rel); continue; } // shared between two packs
                if (dst.exists()) continue;
                mkdirs(dst.getParentFile());
                Files.copy(src.toPath(), dst.toPath());
                carried.add(rel); keep.add(rel);
            }
            if (!keep.isEmpty()) writeManifest(newGame, e.getKey(), keep);
        }
    }

    // ---------------------------------------------------------------- internals

    private static int extract(InputStream source, File stage) throws IOException {
        String root = stage.getCanonicalPath() + File.separator;
        long total = 0; int entries = 0, junk = 0;
        byte[] buffer = new byte[64 * 1024];
        try (ZipInputStream zip = new ZipInputStream(new BufferedInputStream(source))) {
            ZipEntry entry;
            while ((entry = zip.getNextEntry()) != null) {
                if (++entries > MAX_FILES) throw new IOException("В ZIP слишком много файлов");
                String name = entry.getName().replace('\\', '/');
                File target = new File(stage, name);
                if (name.startsWith("/") || name.indexOf(':') >= 0 || !target.getCanonicalPath().startsWith(root))
                    throw new IOException("Небезопасный путь в ZIP");
                if (entry.isDirectory()) continue;
                boolean skip = isJunk(name);
                OutputStream out = null;
                try {
                    if (!skip) { mkdirs(target.getParentFile()); out = new BufferedOutputStream(new FileOutputStream(target)); }
                    int n;
                    while ((n = zip.read(buffer)) != -1) {
                        total += n;
                        if (total > MAX_BYTES) throw new IOException("Архив с картой больше 768 МиБ");
                        if (out != null) out.write(buffer, 0, n);
                    }
                } finally { if (out != null) out.close(); }
                if (skip) junk++;
                zip.closeEntry();
            }
        }
        return junk;
    }

    private static boolean isJunk(String name) {
        String lower = name.toLowerCase(Locale.ROOT);
        String last = lower.substring(lower.lastIndexOf('/') + 1);
        if (lower.startsWith("__macosx/") || lower.contains("/__macosx/") || last.startsWith(".")) return true;
        int dot = last.lastIndexOf('.');
        return dot >= 0 && BLOCKED_EXT.contains(last.substring(dot + 1));
    }

    /** Only files inside a game-content folder directly under the pack root are installed. */
    private static boolean contentPath(String rel) {
        int slash = rel.indexOf('/');
        return slash > 0 && TOP_DIRS.contains(rel.substring(0, slash).toLowerCase(Locale.ROOT));
    }

    /** The pack root is the shallowest folder (up to 3 levels down) holding maps/*.bsp: the ZIP root, nzp/, or Name/nzp/. */
    private static File findRoot(File stage) {
        List<File> level = Collections.singletonList(stage);
        for (int depth = 0; depth <= 3 && !level.isEmpty(); depth++) {
            File best = null; int bestCount = 0;
            List<File> next = new ArrayList<>();
            for (File dir : level) {
                File[] maps = new File(dir, "maps").listFiles();
                int count = 0;
                if (maps != null) for (File f : maps) if (f.getName().toLowerCase(Locale.ROOT).endsWith(".bsp")) count++;
                if (count > bestCount) { best = dir; bestCount = count; }
                File[] kids = dir.listFiles();
                if (kids != null) { Arrays.sort(kids); for (File k : kids) if (k.isDirectory()) next.add(k); }
            }
            if (best != null) return best;
            level = next;
        }
        return null;
    }

    private static void checkBsp(File f) throws IOException {
        String file = f.getName();
        if (!file.endsWith(".bsp") || !MAP_NAME.matcher(file.substring(0, file.length() - 4)).matches())
            throw new IOException("Недопустимое имя файла карты «" + file + "»: допустимы латиница, цифры, _ и -, "
                + "расширение строчными (.bsp).");
        if (f.length() < BSP_HEADER_BYTES) throw new IOException("Файл карты «" + file + "» повреждён");
        byte[] b = new byte[4];
        try (DataInputStream in = new DataInputStream(new FileInputStream(f))) { in.readFully(b); }
        int version = (b[0] & 255) | (b[1] & 255) << 8 | (b[2] & 255) << 16 | (b[3] & 255) << 24;
        if (version != 29 && version != 30) {
            boolean text = true; // "BSP2" and friends read better as text than as a number
            for (byte x : b) if (!(x >= 'A' && x <= 'Z' || x >= '0' && x <= '9')) text = false;
            String shown = text ? new String(b, StandardCharsets.US_ASCII) : Integer.toString(version);
            throw new IOException("Карта «" + file + "» в неподдерживаемом формате (" + shown + "). "
                + "Игра читает только BSP версий 29 и 30; пересоберите карту под NZ:P.");
        }
    }

    private static void commit(File game, File root, String id, List<String> write, Set<String> previous,
                               Map<String, Set<String>> manifests, File backup) throws IOException {
        File nzp = new File(game, "nzp");
        List<File> created = new ArrayList<>();
        List<File[]> replaced = new ArrayList<>(); // {target, backup}
        File manifest = new File(game, ".usermaps/" + id + ".list");
        byte[] oldManifest = manifest.isFile() ? Files.readAllBytes(manifest.toPath()) : null;
        boolean ok = false;
        try {
            // Ownership is written first: if the process dies mid-way a re-import can still take over its own files.
            writeManifest(game, id, new LinkedHashSet<>(write));
            int n = 0;
            for (String rel : write) {
                File src = new File(root, rel), dst = new File(nzp, rel);
                if (dst.exists()) {
                    mkdirs(backup);
                    File saved = new File(backup, Integer.toString(n++));
                    Files.move(dst.toPath(), saved.toPath());
                    replaced.add(new File[]{dst, saved});
                } else created.add(dst);
                mkdirs(dst.getParentFile());
                Files.move(src.toPath(), dst.toPath());
            }
            ok = true;
        } finally {
            if (!ok) {
                for (File f : created) f.delete();
                for (File[] r : replaced) { try { Files.move(r[1].toPath(), r[0].toPath(), StandardCopyOption.REPLACE_EXISTING); } catch (IOException ignored) { } }
                if (oldManifest != null) Files.write(manifest.toPath(), oldManifest); else Files.deleteIfExists(manifest.toPath());
                deleteTree(backup);
            }
        }
        deleteTree(backup);
        // Files an older version of this pack had but the new one dropped.
        Set<String> others = new HashSet<>();
        for (Map.Entry<String, Set<String>> e : manifests.entrySet()) if (!e.getKey().equals(id)) others.addAll(e.getValue());
        Set<String> now = new HashSet<>(write);
        for (String rel : previous) {
            if (now.contains(rel) || others.contains(rel)) continue;
            File f = new File(nzp, rel);
            if (f.isFile()) f.delete();
            prune(f.getParentFile(), nzp);
        }
    }

    private static Map<String, Set<String>> readManifests(File game) throws IOException {
        Map<String, Set<String>> result = new TreeMap<>();
        File[] lists = new File(game, ".usermaps").listFiles();
        if (lists == null) return result;
        for (File list : lists) {
            String name = list.getName();
            if (!name.endsWith(".list") || !MAP_NAME.matcher(name.substring(0, name.length() - 5)).matches()) continue;
            Set<String> paths = new LinkedHashSet<>();
            for (String line : Files.readAllLines(list.toPath(), StandardCharsets.UTF_8)) if (safeRel(line)) paths.add(line);
            result.put(name.substring(0, name.length() - 5), paths);
        }
        return result;
    }

    private static void writeManifest(File game, String id, Set<String> paths) throws IOException {
        File dir = new File(game, ".usermaps");
        mkdirs(dir);
        StringBuilder text = new StringBuilder();
        for (String p : paths) text.append(p).append('\n');
        File tmp = new File(dir, id + ".list.tmp");
        Files.write(tmp.toPath(), text.toString().getBytes(StandardCharsets.UTF_8));
        Files.move(tmp.toPath(), new File(dir, id + ".list").toPath(), StandardCopyOption.REPLACE_EXISTING);
    }

    /** Manifests live in app-private storage, but they are still treated as untrusted when they decide what to delete. */
    private static boolean safeRel(String rel) {
        if (rel.isEmpty() || rel.startsWith("/") || rel.indexOf(':') >= 0 || rel.indexOf('\\') >= 0) return false;
        for (String part : rel.split("/", -1)) if (part.isEmpty() || part.equals(".") || part.equals("..")) return false;
        return contentPath(rel);
    }

    private static void walk(File dir, String prefix, List<String> out) {
        File[] kids = dir.listFiles();
        if (kids == null) return;
        Arrays.sort(kids);
        for (File k : kids) {
            if (k.isDirectory()) walk(k, prefix + k.getName() + "/", out); else out.add(prefix + k.getName());
        }
    }

    private static void prune(File dir, File stop) {
        while (dir != null && !dir.equals(stop)) {
            String[] left = dir.list();
            if (left == null || left.length > 0 || !dir.delete()) return;
            dir = dir.getParentFile();
        }
    }

    private static void mkdirs(File dir) throws IOException {
        if (dir != null && !dir.isDirectory() && !dir.mkdirs()) throw new IOException("Не удалось создать папку " + dir.getName());
    }

    private static void deleteTree(File f) throws IOException {
        if (!f.exists()) return;
        File[] kids = f.listFiles();
        if (kids != null) for (File k : kids) deleteTree(k);
        if (!f.delete()) throw new IOException("Не удалось удалить " + f.getName());
    }

    private MapInstaller() {}
}
