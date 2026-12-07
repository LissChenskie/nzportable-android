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
    private String L(String key){return Lang.t(this,key);}
    private String L(String key,Object... args){return Lang.f(this,key,args);}
    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        Lang.sync(this);
        build();
        if(!DataInstaller.ready(new File(getFilesDir(),"game"))){
            try{InputStream packaged=getAssets().open("bootstrap/game-data.zip");install(packaged);}
            catch(IOException e){status.setText(L("import_hint"));}
        }
    }
    /** Language button: flags of the languages, a tap on one switches the launcher and the whole game. */
    private void showLanguages(){
        final String now=Lang.current(this);
        String[] labels=new String[Lang.CODES.length];
        for(int i=0;i<labels.length;i++)labels[i]=Lang.FLAGS[i]+"  "+Lang.NAMES[i];
        ArrayAdapter<String> adapter=new ArrayAdapter<String>(this,android.R.layout.simple_list_item_single_choice,labels){
            @Override public android.view.View getView(int position,android.view.View convert,android.view.ViewGroup parent){
                TextView row=(TextView)super.getView(position,convert,parent);
                row.setText(getItem(position));row.setTextSize(22);row.setMinHeight(96);row.setGravity(android.view.Gravity.CENTER_VERTICAL);
                return row;}
        };
        new AlertDialog.Builder(this).setTitle(L("language_title"))
            .setSingleChoiceItems(adapter,Math.max(0,Lang.indexOf(now)),(dialog,which)->{
                dialog.dismiss();
                if(!Lang.CODES[which].equals(now)){Lang.set(this,Lang.CODES[which]);build();}})
            .setNegativeButton(L("cancel"),null).show();
    }
    private void build(){
        LinearLayout box=new LinearLayout(this);box.setOrientation(LinearLayout.VERTICAL);box.setPadding(40,24,40,24);box.setBackgroundColor(Color.rgb(17,23,27));
        TextView title=new TextView(this);title.setText("NZPortable");title.setTextSize(32);title.setTextColor(Color.WHITE);box.addView(title);
        Button languageButton=new Button(this);
        languageButton.setText(Lang.FLAGS[Math.max(0,Lang.indexOf(Lang.current(this)))]+"  "+L("language")+"  \u25BE");languageButton.setAllCaps(false);
        box.addView(languageButton);languageButton.setOnClickListener(v->showLanguages());
        status=new TextView(this);status.setTextColor(Color.LTGRAY);status.setTextSize(17);box.addView(status);
        play=new Button(this);play.setText(L("play"));box.addView(play);play.setOnClickListener(v->{Lang.sync(this);startActivity(new Intent(this,GameActivity.class));});
        importZip=new Button(this);importZip.setText(L("import_zip"));box.addView(importZip);
        importZip.setOnClickListener(v->{Intent pick=new Intent(Intent.ACTION_OPEN_DOCUMENT);pick.setType("application/zip");pick.addCategory(Intent.CATEGORY_OPENABLE);startActivityForResult(pick,7);});
        // Community maps (NZ:P "Map Releases"): a ZIP whose root is the nzp folder. See docs/CUSTOM_MAPS.md.
        importMap=new Button(this);importMap.setText(L("import_map"));box.addView(importMap);
        importMap.setOnClickListener(v->{Intent pick=new Intent(Intent.ACTION_OPEN_DOCUMENT);pick.setType("*/*"); // providers label ZIPs inconsistently
            pick.putExtra(Intent.EXTRA_MIME_TYPES,new String[]{"application/zip","application/x-zip-compressed","application/octet-stream"});
            pick.addCategory(Intent.CATEGORY_OPENABLE);startActivityForResult(pick,8);});
        manageMaps=new Button(this);manageMaps.setText(L("my_maps"));box.addView(manageMaps);
        manageMaps.setOnClickListener(v->showMaps());
        TextView graphicsLabel=new TextView(this);graphicsLabel.setText(L("gfx_label"));graphicsLabel.setTextColor(Color.WHITE);graphicsLabel.setTextSize(17);box.addView(graphicsLabel);
        Spinner graphics=new Spinner(this);
        ArrayAdapter<String> choices=new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,
            new String[]{L("gfx_vulkan"),L("gfx_gles")});
        graphics.setAdapter(choices);box.addView(graphics);
        File preference=new File(getFilesDir(),"game/nzp/graphics-api.txt");
        try(BufferedReader reader=new BufferedReader(new FileReader(preference))){
            int selected=Integer.parseInt(reader.readLine().trim());graphics.setSelection(selected==2?1:0); // 0 (old Auto) and 1 mean Vulkan
        }catch(IOException|RuntimeException ignored){}
        Button apply=new Button(this);apply.setText(L("apply_api"));box.addView(apply);
        apply.setOnClickListener(v->{
            if(!DataInstaller.ready(new File(getFilesDir(),"game"))){status.setText(L("need_data_first"));return;}
            File temporary=new File(preference.getPath()+".tmp");
            try(FileOutputStream output=new FileOutputStream(temporary)){
                output.write(((graphics.getSelectedItemPosition()+1)+"\n").getBytes("UTF-8")); // 1 Vulkan, 2 GLES2
                output.getFD().sync(); // was swallowed by the comment above, so the file was renamed without being flushed
            }catch(IOException error){status.setText(L("api_save_fail",error.getMessage()));return;}
            if(!temporary.renameTo(preference)){status.setText(L("api_apply_fail"));return;}
            status.setText(L("api_saved"));
        });
        // The launcher is landscape-only and short; with the map buttons the column no longer always fits.
        ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);scroll.setBackgroundColor(Color.rgb(17,23,27));scroll.addView(box);
        setContentView(scroll);refresh();
    }
    private void refresh(){boolean ready=DataInstaller.ready(new File(getFilesDir(),"game"));play.setEnabled(ready&&!busy);importZip.setEnabled(!busy);importMap.setEnabled(ready&&!busy);manageMaps.setEnabled(ready&&!busy);
        if(!busy)status.setText(ready?L("ready"):L("need_data"));}
    private void install(InputStream stream){busy=true;refresh();status.setText(L("preparing"));
        worker.execute(()->{String error=null;try{DataInstaller.install(stream,getFilesDir());}catch(IOException e){error=e.getMessage();}
            final String result=error;runOnUiThread(()->{busy=false;Lang.sync(this);refresh();if(result!=null)status.setText(L("install_error",result));});});}
    private static String message(Exception e){return e.getMessage()!=null?e.getMessage():e.toString();}
    private static String join(List<String> names){StringBuilder b=new StringBuilder();for(String n:names){if(b.length()>0)b.append(", ");b.append(n);}return b.toString();}
    private String displayName(Uri uri){
        try(Cursor c=getContentResolver().query(uri,new String[]{OpenableColumns.DISPLAY_NAME},null,null,null)){
            if(c!=null&&c.moveToFirst()&&c.getString(0)!=null)return c.getString(0);
        }catch(RuntimeException ignored){}
        return L("map_default");
    }
    private void installMap(InputStream stream,String label){busy=true;refresh();status.setText(L("map_installing",label));
        worker.execute(()->{MapInstaller.Result result=null;String error=null;
            try{result=MapInstaller.install(stream,getFilesDir());}catch(IOException|RuntimeException e){error=message(e);}
            finally{try{stream.close();}catch(IOException ignored){}}
            final MapInstaller.Result done=result;final String failed=error;
            runOnUiThread(()->{busy=false;refresh();
                if(failed!=null){status.setText(L("map_import_error",failed));return;}
                StringBuilder text=new StringBuilder(L("map_added",join(done.maps)));
                if(done.kept>0)text.append(L("map_kept",done.kept));
                if(done.skipped>0)text.append(L("map_skipped",done.skipped));
                status.setText(text);});});}
    private void showMaps(){
        final List<MapInstaller.Pack> packs;
        try{packs=MapInstaller.list(getFilesDir());}catch(IOException e){status.setText(L("maps_read_fail",message(e)));return;}
        if(packs.isEmpty()){status.setText(L("maps_none"));return;}
        String[] items=new String[packs.size()];
        for(int i=0;i<items.length;i++)items[i]=L("maps_item",join(packs.get(i).maps),packs.get(i).files);
        new AlertDialog.Builder(this).setTitle(L("maps_title"))
            .setItems(items,(dialog,which)->confirmRemove(packs.get(which))).setNegativeButton(L("close"),null).show();
    }
    private void confirmRemove(final MapInstaller.Pack pack){
        new AlertDialog.Builder(this).setTitle(L("remove_title"))
            .setMessage(join(pack.maps)+"\n\n"+L("remove_msg"))
            .setPositiveButton(L("delete"),(dialog,which)->{busy=true;refresh();
                worker.execute(()->{String error=null;try{MapInstaller.remove(getFilesDir(),pack.id);}catch(IOException e){error=message(e);}
                    final String failed=error;runOnUiThread(()->{busy=false;refresh();
                        status.setText(failed!=null?L("remove_fail",failed):L("removed",join(pack.maps)));});});})
            .setNegativeButton(L("cancel"),null).show();
    }
    @Override protected void onActivityResult(int request,int result,Intent data){super.onActivityResult(request,result,data);
        if(request==7&&result==RESULT_OK&&data!=null&&data.getData()!=null){try{InputStream input=getContentResolver().openInputStream(data.getData());
            if(input!=null)install(input);}catch(IOException e){status.setText(L("zip_open_fail",e.getMessage()));}}
        if(request==8&&result==RESULT_OK&&data!=null&&data.getData()!=null){Uri uri=data.getData();
            try{InputStream input=getContentResolver().openInputStream(uri);if(input!=null)installMap(input,displayName(uri));}
            catch(IOException|RuntimeException e){status.setText(L("file_open_fail",message(e)));}}}
    @Override protected void onDestroy(){worker.shutdown();super.onDestroy();}
}
