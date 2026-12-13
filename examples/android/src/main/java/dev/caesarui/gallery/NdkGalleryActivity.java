
package dev.caesarui.gallery;

import android.app.Activity;
import android.content.Intent;
import android.content.res.Configuration;
import android.database.Cursor;
import android.graphics.Color;
import android.os.Build;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;
import android.view.Surface;
import android.os.Bundle;
import android.provider.OpenableColumns;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.widget.FrameLayout;
import android.widget.TextView;

public final class NdkGalleryActivity extends Activity {
    private NdkGalleryView gallery;
    private FrameLayout root;
    private SensorManager sensors;
    private Sensor rotation;
    private boolean calibrated;
    private int screenAngle=-1;
    private long lastTilt;
    private float centerX,centerY;
    private final float[] matrix=new float[9], remapped=new float[9], angles=new float[3];
    private final SensorEventListener tilt=new SensorEventListener(){
        @Override public void onAccuracyChanged(Sensor s,int value){}
        @Override public void onSensorChanged(SensorEvent event){
            if(gallery==null||event.timestamp-lastTilt<32_000_000L)return;
            lastTilt=event.timestamp;
            int direction=gallery.getDisplay()==null?Surface.ROTATION_0:gallery.getDisplay().getRotation();
            if(direction!=screenAngle){calibrated=false;screenAngle=direction;}
            SensorManager.getRotationMatrixFromVector(matrix,event.values);
            final int ax,ay;
            switch(direction){
                case Surface.ROTATION_90:ax=SensorManager.AXIS_Y;ay=SensorManager.AXIS_MINUS_X;break;
                case Surface.ROTATION_180:ax=SensorManager.AXIS_MINUS_X;ay=SensorManager.AXIS_MINUS_Y;break;
                case Surface.ROTATION_270:ax=SensorManager.AXIS_MINUS_Y;ay=SensorManager.AXIS_X;break;
                default: ax=SensorManager.AXIS_X;ay=SensorManager.AXIS_Y;
            }
            if(!SensorManager.remapCoordinateSystem(matrix,ax,ay,remapped))return;
            SensorManager.getOrientation(remapped,angles);
            if(!calibrated){centerX=angles[2];centerY=angles[1];calibrated=true;gallery.setTilt(0,0);return;}
            gallery.setTilt(softTilt(angles[2]-centerX),softTilt(angles[1]-centerY));
        }
    };
    private static float softTilt(float radians){
        float shortest=(float)Math.atan2(Math.sin(radians),Math.cos(radians));
        if(Math.abs(shortest)<.025f)return 0;
        return Math.max(-1,Math.min(1,(shortest-Math.copySign(.025f,shortest))/.38f));
    }
    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        sensors=(SensorManager)getSystemService(SENSOR_SERVICE);
        if(sensors!=null){
            rotation=sensors.getDefaultSensor(Sensor.TYPE_GAME_ROTATION_VECTOR);
            if(rotation==null)rotation=sensors.getDefaultSensor(Sensor.TYPE_ROTATION_VECTOR);
        }
        if(Build.VERSION.SDK_INT>=30)getWindow().setDecorFitsSystemWindows(false);
        root=new FrameLayout(this);
        root.setBackgroundColor(Color.rgb(15,18,25));
        root.setOnApplyWindowInsetsListener((v,insets)->{
            if(Build.VERSION.SDK_INT>=30){
                android.graphics.Insets sys=insets.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
                int ime=insets.getInsets(WindowInsets.Type.ime()).bottom;
                v.setPadding(sys.left,sys.top,sys.right,Math.max(ime,sys.bottom));
            }else v.setPadding(insets.getSystemWindowInsetLeft(),insets.getSystemWindowInsetTop(),
                    insets.getSystemWindowInsetRight(),insets.getSystemWindowInsetBottom());
            return insets;
        });
        setContentView(root);
        try{
            gallery=new NdkGalleryView(this);
            root.addView(gallery,new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,ViewGroup.LayoutParams.MATCH_PARENT));
            gallery.requestFocus();
        }catch(UnsatisfiedLinkError error){showRenderError();}
        applyPolicy();root.requestApplyInsets();
    }
    private void applyPolicy(){
        boolean light=(getResources().getConfiguration().uiMode&Configuration.UI_MODE_NIGHT_MASK)!=Configuration.UI_MODE_NIGHT_YES;
        if(gallery!=null)gallery.updatePolicy(light);
        if(Build.VERSION.SDK_INT>=30){
            WindowInsetsController c=getWindow().getInsetsController();
            if(c!=null){
                int mask=WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS|WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS;
                c.setSystemBarsAppearance(0,mask);
            }
        }
    }
    @Override public void onConfigurationChanged(Configuration config){super.onConfigurationChanged(config);applyPolicy();}
    @Override protected void onPause(){
        if(sensors!=null)sensors.unregisterListener(tilt);
        if(gallery!=null){gallery.setTilt(0,0);gallery.onPause();}
        super.onPause();
    }
    @Override protected void onResume(){
        super.onResume();if(gallery!=null)gallery.onResume();applyPolicy();
        calibrated=false;lastTilt=0;
        if(sensors!=null&&rotation!=null)sensors.registerListener(tilt,rotation,SensorManager.SENSOR_DELAY_GAME);
    }
    @Override protected void onDestroy(){if(gallery!=null)gallery.shutdown();super.onDestroy();}
    void showRenderError(){
        if(isFinishing())return;
        TextView message=new TextView(this);message.setTextColor(Color.WHITE);message.setTextSize(17);
        message.setPadding(36,36,36,36);
        message.setText("CaesarUI C++ could not start. This build needs ARM64 and OpenGL ES 3.0.");
        root.addView(message);
    }
    void pickDocument(){
        if(isFinishing())return;
        Intent pick=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*");
        try{startActivityForResult(pick,47);}
        catch(android.content.ActivityNotFoundException ignored){if(gallery!=null)gallery.setPickedFile("File picker unavailable");}
    }
    @Override protected void onActivityResult(int request,int code,Intent data){
        super.onActivityResult(request,code,data);
        if(request!=47||code!=RESULT_OK||data==null||data.getData()==null||gallery==null)return;
        try(Cursor cur=getContentResolver().query(data.getData(),new String[]{OpenableColumns.DISPLAY_NAME},null,null,null)){
            if(cur!=null&&cur.moveToFirst())gallery.setPickedFile(cur.getString(0));
        }catch(RuntimeException ignored){gallery.setPickedFile("Selected file");}
    }
}
