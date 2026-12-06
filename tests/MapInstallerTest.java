// SPDX-License-Identifier: GPL-2.0-or-later
import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.nzportable.android.DataInstaller;
import org.nzportable.android.MapInstaller;

public class MapInstallerTest {
    static byte[] bsp(int version, byte fill) { byte[] b = new byte[200]; Arrays.fill(b, fill); b[0] = (byte) version; b[1] = b[2] = b[3] = 0; return b; }
    static byte[] text(String s) { return s.getBytes(java.nio.charset.StandardCharsets.UTF_8); }
    static byte[] zip(Object... pairs) throws Exception {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try (ZipOutputStream out = new ZipOutputStream(bytes)) {
            for (int i = 0; i < pairs.length; i += 2) { out.putNextEntry(new ZipEntry((String) pairs[i])); out.write((byte[]) pairs[i + 1]); out.closeEntry(); }
        }
        return bytes.toByteArray();
    }
    static File newRoot() throws Exception {
        File root = Files.createTempDirectory("nzp-map-test").toFile();
        DataInstaller.install(new ByteArrayInputStream(zip(
            "nzp/progs.dat", text("PROGS"), "nzp/maps/ndu.bsp", bsp(29, (byte) 1), "nzp/sound/stock.wav", text("STOCK-SOUND"))), root);
        return root;
    }
    static MapInstaller.Result add(File root, byte[] data) throws Exception { return MapInstaller.install(new ByteArrayInputStream(data), root); }
    static File f(File root, String rel) { return new File(root, "game/nzp/" + rel); }
    static String read(File file) throws Exception { return new String(Files.readAllBytes(file.toPath()), "UTF-8"); }
    static void check(boolean ok, String what) { if (!ok) throw new AssertionError(what); }
    static void rejected(File root, byte[] data, String why) throws Exception {
        String before = snapshot(root);
        try { add(root, data); throw new AssertionError("Accepted: " + why); } catch (IOException expected) { }
        check(snapshot(root).equals(before), "Rejected import changed the game (" + why + ")");
        check(!new File(root, "map-staging").exists() && !new File(root, "map-backup").exists(), "Temp dirs left behind (" + why + ")");
    }
    static String snapshot(File root) throws Exception {
        List<String> all = new ArrayList<>();
        Files.walk(new File(root, "game").toPath()).filter(Files::isRegularFile).forEach(p -> { try { all.add(p + ":" + Arrays.hashCode(Files.readAllBytes(p))); } catch (IOException e) { throw new RuntimeException(e); } });
        Collections.sort(all); return all.toString();
    }

    public static void main(String[] args) throws Exception {
        // 1. Install Standard: archive root is the nzp folder.
        File root = newRoot();
        MapInstaller.Result r = add(root, zip("maps/alley.bsp", bsp(29, (byte) 2), "maps/alley.txt", text("Alley\n"),
            "gfx/menu/custom/alley.tga", text("TGA"), "sound/alley/ambience.wav", text("WAV")));
        check(r.maps.equals(Arrays.asList("alley")) && r.id.equals("alley") && r.installed == 4, "standard layout");
        check(f(root, "maps/alley.bsp").isFile() && f(root, "gfx/menu/custom/alley.tga").isFile(), "files in nzp");
        check(MapInstaller.list(root).size() == 1 && MapInstaller.list(root).get(0).maps.equals(Arrays.asList("alley")), "list");
        check(!new File(root, "map-staging").exists(), "staging removed");

        // 2. Wrapped layouts: Name/nzp/maps and nzp/maps, with macOS junk.
        add(root, zip("Das Alte Haus v1.2/nzp/maps/haus.bsp", bsp(30, (byte) 3), "Das Alte Haus v1.2/nzp/maps/haus.lit", text("LIT"),
            "__MACOSX/Das Alte Haus v1.2/._x", text("junk"), "Das Alte Haus v1.2/nzp/.DS_Store", text("junk")));
        check(f(root, "maps/haus.bsp").isFile() && f(root, "maps/haus.lit").isFile(), "wrapped layout");
        add(root, zip("nzp/maps/yard.bsp", bsp(29, (byte) 4)));
        check(f(root, "maps/yard.bsp").isFile(), "nzp/ layout");
        check(MapInstaller.list(root).size() == 3, "three packs");

        // 3. Dangerous or unusable archives are rejected and leave the game exactly as it was.
        // The staging folder is <files>/map-staging, so ../ and ../../ land in <files> and its parent.
        rejected(root, zip("maps/ok.bsp", bsp(29, (byte) 1), "../escape.bsp", bsp(29, (byte) 1)), "zip slip");
        rejected(root, zip("maps/ok.bsp", bsp(29, (byte) 1), "../../escape.bsp", bsp(29, (byte) 1)), "zip slip 2");
        rejected(root, zip("maps/ok.bsp", bsp(29, (byte) 1), "maps/../../../escape.bsp", bsp(29, (byte) 1)), "zip slip 3");
        rejected(root, zip("/abs/maps/x.bsp", bsp(29, (byte) 1)), "absolute path");
        rejected(root, zip("C:\\evil\\maps\\x.bsp", bsp(29, (byte) 1)), "drive path");
        check(!new File(root.getParentFile(), "escape.bsp").exists() && !new File(root, "escape.bsp").exists(), "zip slip wrote outside");
        rejected(root, zip("maps/bsp2.bsp", concat("BSP2".getBytes("US-ASCII"), new byte[196])), "BSP2");
        rejected(root, zip("maps/my map.bsp", bsp(29, (byte) 1)), "space in name");
        rejected(root, zip("maps/Upper.BSP", bsp(29, (byte) 1)), "upper-case extension");
        rejected(root, zip("maps/tiny.bsp", new byte[10]), "truncated bsp");
        rejected(root, zip("maps/ndu.bsp", bsp(29, (byte) 9)), "collides with stock map");
        rejected(root, zip("sound/only.wav", text("x")), "no maps");
        rejected(root, text("this is not a zip"), "not a zip");

        // 4. Stock files, code and config are never overwritten or installed.
        r = add(root, zip("maps/vault.bsp", bsp(29, (byte) 5), "sound/stock.wav", text("EVIL"), "progs.dat", text("EVIL"), "csprogs.dat", text("EVIL"),
            "autoexec.cfg", text("quit"), "maps/vault.cfg", text("quit"), "lib/libevil.so", text("EVIL"), "sound/vault.wav", text("OK"), "extra.txt", text("x")));
        check(read(f(root, "sound/stock.wav")).equals("STOCK-SOUND"), "stock sound overwritten");
        check(read(new File(root, "game/nzp/progs.dat")).equals("PROGS"), "progs.dat overwritten");
        check(!f(root, "csprogs.dat").exists() && !f(root, "autoexec.cfg").exists() && !f(root, "maps/vault.cfg").exists() && !new File(root, "game/nzp/lib").exists(), "code/config installed");
        check(r.kept == 1 && r.installed == 2 && r.skipped >= 5, "counters kept=" + r.kept + " installed=" + r.installed + " skipped=" + r.skipped);
        MapInstaller.remove(root, "vault");
        check(read(f(root, "sound/stock.wav")).equals("STOCK-SOUND"), "removing a pack deleted a stock file");

        // 5. Update: owned files are replaced, files dropped by the new version disappear, other packs are untouched.
        add(root, zip("maps/alley.bsp", bsp(29, (byte) 7), "maps/alley.txt", text("Alley 1.1\n")));
        check(f(root, "maps/alley.bsp").length() == 200 && Files.readAllBytes(f(root, "maps/alley.bsp").toPath())[10] == 7, "update replaced bsp");
        check(read(f(root, "maps/alley.txt")).equals("Alley 1.1\n"), "update replaced txt");
        check(!f(root, "gfx/menu/custom/alley.tga").exists() && !f(root, "sound/alley").exists(), "stale files/dirs removed on update");
        check(f(root, "maps/haus.bsp").isFile(), "update touched another pack");

        // 6. A failed update keeps the previous version intact.
        rejected(root, zip("maps/alley.bsp", bsp(29, (byte) 8), "maps/other.bsp", new byte[3]), "broken update");
        check(Files.readAllBytes(f(root, "maps/alley.bsp").toPath())[10] == 7, "failed update lost old version");

        // 6b. A commit that fails half-way is rolled back, replaced files and the ownership list included.
        add(root, zip("maps/rb.bsp", bsp(29, (byte) 1), "gfx/x.tga", text("OLD")));
        Files.write(f(root, "sound/a").toPath(), text("a plain file"));   // makes sound/a/b.wav impossible to write
        rejected(root, zip("maps/rb.bsp", bsp(29, (byte) 2), "gfx/x.tga", text("NEW"), "sound/a/b.wav", text("x")), "failure during commit");
        check(read(f(root, "gfx/x.tga")).equals("OLD") && Files.readAllBytes(f(root, "maps/rb.bsp").toPath())[10] == 1, "rollback did not restore");
        Files.delete(f(root, "sound/a").toPath());
        MapInstaller.remove(root, "rb");

        // 7. Shared files survive removal of one owner (two packs shipping the same texture).
        add(root, zip("maps/s1.bsp", bsp(29, (byte) 1), "textures/shared.tga", text("SHARED")));
        add(root, zip("maps/s2.bsp", bsp(29, (byte) 1), "textures/shared.tga", text("SHARED")));
        MapInstaller.remove(root, "s1");
        check(f(root, "textures/shared.tga").isFile() && !f(root, "maps/s1.bsp").exists(), "shared file removed with first owner");
        MapInstaller.remove(root, "s2");
        check(!f(root, "textures").exists() && !f(root, "maps/s2.bsp").exists(), "last owner did not clean up");
        try { MapInstaller.remove(root, "../../x"); throw new AssertionError("bad id accepted"); } catch (IOException expected) { }
        try { MapInstaller.remove(root, "nothere"); throw new AssertionError("missing pack"); } catch (IOException expected) { }

        // 8. Re-importing the game data keeps the maps (and a map the new data ships itself wins).
        DataInstaller.install(new ByteArrayInputStream(zip("nzp/progs.dat", text("PROGS2"), "nzp/maps/ndu.bsp", bsp(29, (byte) 1),
            "nzp/maps/yard.bsp", bsp(29, (byte) 6))), root);
        check(read(new File(root, "game/nzp/progs.dat")).equals("PROGS2"), "game data not replaced");
        check(f(root, "maps/alley.bsp").isFile() && f(root, "maps/haus.bsp").isFile() && f(root, "maps/haus.lit").isFile(), "maps lost on game re-import");
        check(Files.readAllBytes(f(root, "maps/yard.bsp").toPath())[10] == 6, "new game data was overwritten by an old map");
        List<MapInstaller.Pack> packs = MapInstaller.list(root);
        check(packs.size() == 2 && packs.get(0).id.equals("alley") && packs.get(1).id.equals("haus"), "packs after re-import: " + packs.size());
        MapInstaller.remove(root, "alley");
        check(!f(root, "maps/alley.bsp").exists() && f(root, "maps/haus.bsp").isFile(), "remove after re-import");

        // 9. No game data yet.
        File empty = Files.createTempDirectory("nzp-map-empty").toFile();
        try { add(empty, zip("maps/a.bsp", bsp(29, (byte) 1))); throw new AssertionError("installed without game"); } catch (IOException expected) { }
        System.out.println("MapInstaller layout detection, safety rules, update, rollback, removal and game re-import tests passed");
    }
    static byte[] concat(byte[] a, byte[] b) { byte[] c = Arrays.copyOf(a, a.length + b.length); System.arraycopy(b, 0, c, a.length, b.length); return c; }
}
