// SPDX-License-Identifier: GPL-2.0-or-later
package org.nzportable.android;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.provider.OpenableColumns;
import android.widget.*;
import android.graphics.Color;
import java.io.*;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class LauncherActivity extends Activity {
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private TextView status;private Button play,importZip,importMap,manageMaps;private boolean busy;
    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        LinearLayout box=new LinearLayout(this);box.setOrientation(LinearLayout.VERTICAL);box.setPadding(40,24,40,24);box.setBackgroundColor(Color.rgb(17,23,27));
        TextView title=new TextView(this);title.setText("NZPortable");title.setTextSize(32);title.setTextColor(Color.WHITE);box.addView(title);
        status=new TextView(this);status.setTextColor(Color.LTGRAY);status.setTextSize(17);box.addView(status);
        play=new Button(this);play.setText("Играть");box.addView(play);play.setOnClickListener(v->startActivity(new Intent(this,GameActivity.class)));
        importZip=new Button(this);importZip.setText("Импортировать игровые данные из ZIP");box.addView(importZip);
        importZip.setOnClickListener(v->{Intent pick=new Intent(Intent.ACTION_OPEN_DOCUMENT);pick.setType("application/zip");pick.addCategory(Intent.CATEGORY_OPENABLE);startActivityForResult(pick,7);});
        // Community maps (NZ:P "Map Releases"): a ZIP whose root is the nzp folder. See docs/CUSTOM_MAPS.md.
        importMap=new Button(this);importMap.setText("Импортировать карту (ZIP)");box.addView(importMap);
        importMap.setOnClickListener(v->{Intent pick=new Intent(Intent.ACTION_OPEN_DOCUMENT);pick.setType("*/*"); // providers label ZIPs inconsistently
            pick.putExtra(Intent.EXTRA_MIME_TYPES,new String[]{"application/zip","application/x-zip-compressed","application/octet-stream"});
            pick.addCategory(Intent.CATEGORY_OPENABLE);startActivityForResult(pick,8);});
        manageMaps=new Button(this);manageMaps.setText("Мои карты");box.addView(manageMaps);
        manageMaps.setOnClickListener(v->showMaps());
        TextView graphicsLabel=new TextView(this);graphicsLabel.setText("Графический API (применяется при запуске)");graphicsLabel.setTextColor(Color.WHITE);graphicsLabel.setTextSize(17);box.addView(graphicsLabel);
        Spinner graphics=new Spinner(this);
        ArrayAdapter<String> choices=new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,
            new String[]{"Vulkan (по умолчанию)","OpenGL ES 2.0"});
        graphics.setAdapter(choices);box.addView(graphics);
        File preference=new File(getFilesDir(),"game/nzp/graphics-api.txt");
        try(BufferedReader reader=new BufferedReader(new FileReader(preference))){
            int selected=Integer.parseInt(reader.readLine().trim());graphics.setSelection(selected==2?1:0); // 0 (old Auto) and 1 mean Vulkan
        }catch(IOException|RuntimeException ignored){}
        Button apply=new Button(this);apply.setText("Применить графический API");box.addView(apply);
        apply.setOnClickListener(v->{
            if(!DataInstaller.ready(new File(getFilesDir(),"game"))){status.setText("Сначала импортируйте игровые данные.");return;}
            File temporary=new File(preference.getPath()+".tmp");
            try(FileOutputStream output=new FileOutputStream(temporary)){
                output.write(((graphics.getSelectedItemPosition()+1)+"\n").getBytes("UTF-8")); // 1 Vulkan, 2 GLES2
                output.getFD().sync(); // was swallowed by the comment above, so the file was renamed without being flushed
            }catch(IOException error){status.setText("Не удалось сохранить API: "+error.getMessage());return;}
            if(!temporary.renameTo(preference)){status.setText("Не удалось применить графический API.");return;}
            status.setText("API сохранён. Нажмите «Играть». Игра сама не переключается на OpenGL: если Vulkan не запустится, она сообщит об ошибке.");
        });
        // The launcher is landscape-only and short; with the map buttons the column no longer always fits.
        ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);scroll.setBackgroundColor(Color.rgb(17,23,27));scroll.addView(box);
        setContentView(scroll);refresh();
        if(!DataInstaller.ready(new File(getFilesDir(),"game"))){
            try{InputStream packaged=getAssets().open("bootstrap/game-data.zip");install(packaged);}
            catch(IOException e){status.setText("Импортируйте полный PC-релиз NZPortable: ZIP должен содержать папку nzp и progs.dat.");}
        }
    }
    private void refresh(){boolean ready=DataInstaller.ready(new File(getFilesDir(),"game"));play.setEnabled(ready&&!busy);importZip.setEnabled(!busy);importMap.setEnabled(ready&&!busy);manageMaps.setEnabled(ready&&!busy);
        if(!busy)status.setText(ready?"Игра готова. Поддерживаются сенсорное управление и геймпад.":"Для запуска нужны игровые данные NZPortable.");}
    private void install(InputStream stream){busy=true;refresh();status.setText("Подготовка игровых данных. Это выполняется один раз…");
        worker.execute(()->{String error=null;try{DataInstaller.install(stream,getFilesDir());}catch(IOException e){error=e.getMessage();}
            final String result=error;runOnUiThread(()->{busy=false;refresh();if(result!=null)status.setText("Ошибка установки: "+result);});});}
    private static String message(Exception e){return e.getMessage()!=null?e.getMessage():e.toString();}
    private static String join(List<String> names){StringBuilder b=new StringBuilder();for(String n:names){if(b.length()>0)b.append(", ");b.append(n);}return b.toString();}
    private String displayName(Uri uri){
        try(Cursor c=getContentResolver().query(uri,new String[]{OpenableColumns.DISPLAY_NAME},null,null,null)){
            if(c!=null&&c.moveToFirst()&&c.getString(0)!=null)return c.getString(0);
        }catch(RuntimeException ignored){}
        return "карта";
    }
    private void installMap(InputStream stream,String label){busy=true;refresh();status.setText("Устанавливаю «"+label+"»…");
        worker.execute(()->{MapInstaller.Result result=null;String error=null;
            try{result=MapInstaller.install(stream,getFilesDir());}catch(IOException|RuntimeException e){error=message(e);}
            finally{try{stream.close();}catch(IOException ignored){}}
            final MapInstaller.Result done=result;final String failed=error;
            runOnUiThread(()->{busy=false;refresh();
                if(failed!=null){status.setText("Ошибка импорта карты: "+failed);return;}
                StringBuilder text=new StringBuilder("Добавлено: "+join(done.maps)+". В игре откройте выбор карты и вкладку USER. Список карт обновляется при запуске игры.");
                if(done.kept>0)text.append(" Файлы, которые уже есть в игре, не перезаписаны: "+done.kept+".");
                if(done.skipped>0)text.append(" Пропущено служебных файлов (код, конфиги, архивы): "+done.skipped+".");
                status.setText(text);});});}
    private void showMaps(){
        final List<MapInstaller.Pack> packs;
        try{packs=MapInstaller.list(getFilesDir());}catch(IOException e){status.setText("Не удалось прочитать список карт: "+message(e));return;}
        if(packs.isEmpty()){status.setText("Добавленных карт пока нет. Нажмите «Импортировать карту (ZIP)».");return;}
        String[] items=new String[packs.size()];
        for(int i=0;i<items.length;i++)items[i]=join(packs.get(i).maps)+"  ("+packs.get(i).files+" файлов)";
        new AlertDialog.Builder(this).setTitle("Мои карты — нажмите, чтобы удалить")
            .setItems(items,(dialog,which)->confirmRemove(packs.get(which))).setNegativeButton("Закрыть",null).show();
    }
    private void confirmRemove(final MapInstaller.Pack pack){
        new AlertDialog.Builder(this).setTitle("Удалить карту?")
            .setMessage(join(pack.maps)+"\n\nБудут удалены только файлы этой карты. Данные самой игры не затрагиваются.")
            .setPositiveButton("Удалить",(dialog,which)->{busy=true;refresh();
                worker.execute(()->{String error=null;try{MapInstaller.remove(getFilesDir(),pack.id);}catch(IOException e){error=message(e);}
                    final String failed=error;runOnUiThread(()->{busy=false;refresh();
                        status.setText(failed!=null?"Не удалось удалить: "+failed:"Удалено: "+join(pack.maps));});});})
            .setNegativeButton("Отмена",null).show();
    }
    @Override protected void onActivityResult(int request,int result,Intent data){super.onActivityResult(request,result,data);
        if(request==7&&result==RESULT_OK&&data!=null&&data.getData()!=null){try{InputStream input=getContentResolver().openInputStream(data.getData());
            if(input!=null)install(input);}catch(IOException e){status.setText("Не удалось открыть ZIP: "+e.getMessage());}}
        if(request==8&&result==RESULT_OK&&data!=null&&data.getData()!=null){Uri uri=data.getData();
            try{InputStream input=getContentResolver().openInputStream(uri);if(input!=null)installMap(input,displayName(uri));}
            catch(IOException|RuntimeException e){status.setText("Не удалось открыть файл: "+message(e));}}}
    @Override protected void onDestroy(){worker.shutdown();super.onDestroy();}
}
