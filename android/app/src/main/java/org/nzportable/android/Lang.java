// SPDX-License-Identifier: GPL-2.0-or-later
package org.nzportable.android;
import android.content.Context;
import android.content.res.AssetManager;
import java.io.*;
import java.util.HashMap;
import java.util.Locale;
import java.util.Map;

/** Interface language of the launcher and of the game. One choice drives both: the launcher texts come from the table below and
 *  the engine reads game/nzp/language.txt and game/nzp/lang/<code>.txt (see docs/LOCALIZATION.md). Plain Java and no Android
 *  resources on purpose: scripts/build_apk.py links no R class. */
public final class Lang {
    public static final String[] CODES = {"en", "ru", "uk"};
    public static final String[] FLAGS = {"\uD83C\uDDEC\uD83C\uDDE7", "\uD83C\uDDF7\uD83C\uDDFA", "\uD83C\uDDFA\uD83C\uDDE6"}; // GB, RU, UA
    public static final String[] NAMES = {"English", "\u0420\u0443\u0441\u0441\u043A\u0438\u0439", "\u0423\u043A\u0440\u0430\u0457\u043D\u0441\u044C\u043A\u0430"};
    private static final Map<String,String[]> T = new HashMap<>();
    private static void add(String key,String en,String ru,String uk){T.put(key,new String[]{en,ru,uk});}

    // The choice itself lives outside game/ so that re-importing the game data cannot lose it.
    private static File choice(Context c){return new File(c.getFilesDir(),"language.txt");}
    public static String systemDefault(){String l=Locale.getDefault().getLanguage();return l.equals("ru")||l.equals("uk")?l:"en";}
    public static String current(Context c){
        try(BufferedReader r=new BufferedReader(new FileReader(choice(c)))){String code=r.readLine();if(code!=null&&indexOf(code.trim())>=0)return code.trim();}
        catch(IOException|RuntimeException ignored){}
        return systemDefault();
    }
    public static int indexOf(String code){for(int i=0;i<CODES.length;i++)if(CODES[i].equals(code))return i;return -1;}
    public static void set(Context c,String code){
        if(indexOf(code)<0)return;
        try(FileWriter w=new FileWriter(choice(c))){w.write(code+"\n");}catch(IOException ignored){}
        sync(c);
    }
    /** Copies the game's translation tables into the game folder and tells the engine the language. Cheap; run it before every start,
     *  because installing the game data replaces the whole folder. */
    public static void sync(Context c){
        File nzp=new File(c.getFilesDir(),"game/nzp");
        if(!nzp.isDirectory())return;
        try{
            File dir=new File(nzp,"lang");
            if(!dir.isDirectory()&&!dir.mkdirs())return;
            AssetManager assets=c.getAssets();
            String[] names=assets.list("lang");
            if(names!=null)for(String name:names){
                try(InputStream in=assets.open("lang/"+name);OutputStream out=new FileOutputStream(new File(dir,name))){
                    byte[] buffer=new byte[16*1024];int n;while((n=in.read(buffer))!=-1)out.write(buffer,0,n);}
            }
            try(FileWriter w=new FileWriter(new File(nzp,"language.txt"))){w.write(current(c));}
        }catch(IOException ignored){}
    }
    public static String t(Context c,String key){
        String[] v=T.get(key);
        if(v==null)return key;
        int i=indexOf(current(c));
        return v[i<0||v[i]==null?0:i];
    }
    public static String f(Context c,String key,Object... args){return String.format(Locale.US,t(c,key),args);}

    static{
        add("play","Play","Играть","Грати");
        add("import_zip","Import game data from ZIP","Импортировать игровые данные из ZIP","Імпортувати ігрові дані з ZIP");
        add("import_map","Import map (ZIP)","Импортировать карту (ZIP)","Імпортувати мапу (ZIP)");
        add("my_maps","My maps","Мои карты","Мої мапи");
        add("language","Language","Язык","Мова");
        add("language_title","Language / Язык / Мова","Language / Язык / Мова","Language / Язык / Мова");
        add("gfx_label","Graphics API (applied on start)","Графический API (применяется при запуске)","Графічний API (застосовується під час запуску)");
        add("gfx_vulkan","Vulkan (default)","Vulkan (по умолчанию)","Vulkan (за замовчуванням)");
        add("gfx_gles","OpenGL ES 2.0","OpenGL ES 2.0","OpenGL ES 2.0");
        add("apply_api","Apply graphics API","Применить графический API","Застосувати графічний API");
        add("need_data_first","Import the game data first.","Сначала импортируйте игровые данные.","Спочатку імпортуйте ігрові дані.");
        add("api_save_fail","Could not save the API: %s","Не удалось сохранить API: %s","Не вдалося зберегти API: %s");
        add("api_apply_fail","Could not apply the graphics API.","Не удалось применить графический API.","Не вдалося застосувати графічний API.");
        add("api_saved","API saved. Press Play. The game does not switch to OpenGL by itself: if Vulkan fails to start it reports an error.",
            "API сохранён. Нажмите «Играть». Игра сама не переключается на OpenGL: если Vulkan не запустится, она сообщит об ошибке.",
            "API збережено. Натисніть «Грати». Гра сама не перемикається на OpenGL: якщо Vulkan не запуститься, вона повідомить про помилку.");
        add("import_hint","Import a full PC NZPortable release: the ZIP must contain the nzp folder and progs.dat.",
            "Импортируйте полный PC-релиз NZPortable: ZIP должен содержать папку nzp и progs.dat.",
            "Імпортуйте повний PC-реліз NZPortable: ZIP має містити теку nzp і progs.dat.");
        add("ready","The game is ready. Touch controls and gamepads are supported.","Игра готова. Поддерживаются сенсорное управление и геймпад.","Гра готова. Підтримуються сенсорне керування та геймпад.");
        add("need_data","NZPortable game data is required to play.","Для запуска нужны игровые данные NZPortable.","Для запуску потрібні ігрові дані NZPortable.");
        add("preparing","Preparing the game data. This happens once…","Подготовка игровых данных. Это выполняется один раз…","Підготовка ігрових даних. Це виконується один раз…");
        add("install_error","Install error: %s","Ошибка установки: %s","Помилка встановлення: %s");
        add("map_default","map","карта","мапа");
        add("map_installing","Installing “%s”…","Устанавливаю «%s»…","Встановлюю «%s»…");
        add("map_import_error","Map import error: %s","Ошибка импорта карты: %s","Помилка імпорту мапи: %s");
        add("map_added","Added: %s. In the game open the map selection and the USER tab. The map list refreshes when the game starts.",
            "Добавлено: %s. В игре откройте выбор карты и вкладку USER. Список карт обновляется при запуске игры.",
            "Додано: %s. У грі відкрийте вибір мапи та вкладку USER. Список мап оновлюється під час запуску гри.");
        add("map_kept"," Files already in the game were not overwritten: %d."," Файлы, которые уже есть в игре, не перезаписаны: %d."," Файли, які вже є в грі, не перезаписано: %d.");
        add("map_skipped"," Skipped service files (code, configs, archives): %d."," Пропущено служебных файлов (код, конфиги, архивы): %d."," Пропущено службових файлів (код, конфіги, архіви): %d.");
        add("maps_read_fail","Could not read the map list: %s","Не удалось прочитать список карт: %s","Не вдалося прочитати список мап: %s");
        add("maps_none","No maps added yet. Tap “Import map (ZIP)”.","Добавленных карт пока нет. Нажмите «Импортировать карту (ZIP)».","Доданих мап поки немає. Натисніть «Імпортувати мапу (ZIP)».");
        add("maps_item","%s  (%d files)","%s  (%d файлов)","%s  (%d файлів)");
        add("maps_title","My maps — tap to delete","Мои карты — нажмите, чтобы удалить","Мої мапи — натисніть, щоб видалити");
        add("close","Close","Закрыть","Закрити");
        add("remove_title","Delete the map?","Удалить карту?","Видалити мапу?");
        add("remove_msg","Only the files of this map will be deleted. The game data itself is not touched.","Будут удалены только файлы этой карты. Данные самой игры не затрагиваются.","Буде видалено лише файли цієї мапи. Дані самої гри не зачіпаються.");
        add("delete","Delete","Удалить","Видалити");
        add("cancel","Cancel","Отмена","Скасувати");
        add("remove_fail","Could not delete: %s","Не удалось удалить: %s","Не вдалося видалити: %s");
        add("removed","Deleted: %s","Удалено: %s","Видалено: %s");
        add("zip_open_fail","Could not open the ZIP: %s","Не удалось открыть ZIP: %s","Не вдалося відкрити ZIP: %s");
        add("file_open_fail","Could not open the file: %s","Не удалось открыть файл: %s","Не вдалося відкрити файл: %s");
        // in-game Android dialogs (GameActivity)
        add("lan_connect_title","Connect to LAN server","Подключение к LAN-серверу","Підключення до LAN-сервера");
        add("connect","Connect","Подключиться","Підключитися");
        add("lan_name_title","LAN server name","Имя LAN-сервера","Назва LAN-сервера");
        add("save","Save","Сохранить","Зберегти");
        add("nick_title","Co-op player nickname","Ник игрока в кооперативе","Нікнейм гравця в кооперативі");
        add("nick_msg","Up to 15 characters. Visible to other LAN players.","До 15 символов. Виден другим игрокам по LAN.","До 15 символів. Видно іншим гравцям по LAN.");
    }
    private Lang(){}
}
