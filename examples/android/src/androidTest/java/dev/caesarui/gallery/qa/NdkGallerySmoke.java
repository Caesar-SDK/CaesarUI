
package dev.caesarui.gallery.qa;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.graphics.Bitmap;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;
import android.os.Bundle;
import android.os.SystemClock;
import android.os.Handler;
import android.os.Looper;
import android.view.PixelCopy;
import android.view.SurfaceView;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import android.view.MotionEvent;
import android.view.View;
import java.io.File;
import java.io.FileOutputStream;
import java.lang.reflect.Field;
import java.lang.reflect.Method;

public final class NdkGallerySmoke extends Instrumentation {
    private static final String TARGET="dev.caesarui.gallery";
    private Activity activity;
    private View view;
    private Method probe, page, rect, tilt;
    private File out;
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    private static void check(boolean ok,String message){if(!ok)throw new AssertionError(message);}
    private static Field field(Object o,String key) throws Exception {
        Field f=o.getClass().getDeclaredField(key);f.setAccessible(true);return f;
    }
    private Method method(String name,Class<?>... args) throws Exception{
        Method m=view.getClass().getDeclaredMethod(name,args);m.setAccessible(true);return m;
    }
    private int[] state() throws Exception{
        int[] d=(int[])probe.invoke(view);check(d!=null&&d.length>=13,"No live JNI state");return d;
    }
    private void gotoPage(int p,int m,int t) throws Exception{
        page.invoke(view,p,m,t);SystemClock.sleep(230);
        check(state()[1]==p,"C++ page did not activate: "+p);
    }
    private Bitmap screenshot(String name) throws Exception{
        SystemClock.sleep(120);
        Bitmap b=Bitmap.createBitmap(view.getWidth(),view.getHeight(),Bitmap.Config.ARGB_8888);
        CountDownLatch done=new CountDownLatch(1);
        int[] status={-1};
        PixelCopy.request((SurfaceView)view,b,r->{status[0]=r;done.countDown();},new Handler(Looper.getMainLooper()));
        check(done.await(3,TimeUnit.SECONDS)&&status[0]==PixelCopy.SUCCESS,"Gallery surface screenshot unavailable");
        try(FileOutputStream stream=new FileOutputStream(new File(out,name+".png"))){
            check(b.compress(Bitmap.CompressFormat.PNG,100,stream),"Screenshot save failed");
        }
        return b;
    }
    private void snap(String name) throws Exception{screenshot(name).recycle();}
    private void send(long down,int action,float x,float y){
        runOnMainSync(()->{
            MotionEvent e=MotionEvent.obtain(down,SystemClock.uptimeMillis(),action,x,y,0);
            try{check(view.dispatchTouchEvent(e),"GL input rejected touch "+action);}
            finally{e.recycle();}
        });
    }
    private void swipeSlider() throws Exception{
        float[] hit=(float[])rect.invoke(view,0);
        check(hit!=null&&hit[2]-hit[0]>100&&hit[3]>hit[1],"Missing shared slider geometry");
        int before=state()[3];
        long time=SystemClock.uptimeMillis();
        float l=hit[0],w=hit[2]-l,y=(hit[1]+hit[3])*.5f;
        send(time,MotionEvent.ACTION_DOWN,l+w*.12f,y);
        SystemClock.sleep(120);
        send(time,MotionEvent.ACTION_MOVE,l+w*.85f,y);
        SystemClock.sleep(140);
        send(time,MotionEvent.ACTION_UP,l+w*.85f,y);
        SystemClock.sleep(280);
        int after=state()[3];
        check(Math.abs(after-before)>100&&after>730,"Touch did not move C++ slider: "+before+" -> "+after);
    }
    private void verifySegmentDragBelow() throws Exception{
        final float[] hit=(float[])rect.invoke(view,3);
        check(hit!=null&&hit[2]>hit[0]&&hit[3]>hit[1],"Missing segmented control bounds");
        int before=state()[12],target=before==2?0:2;
        float w=hit[2]-hit[0],y=(hit[1]+hit[3])*.5f,below=hit[3]+(hit[3]-hit[1]);
        float startX=hit[0]+w*(before+.5f)/3,x=hit[0]+w*(target+.5f)/3;
        long time=SystemClock.uptimeMillis();
        send(time,MotionEvent.ACTION_DOWN,startX,y);
        send(time,MotionEvent.ACTION_MOVE,startX,below);
        SystemClock.sleep(140);
        send(time,MotionEvent.ACTION_MOVE,x,below);
        SystemClock.sleep(250);
        check(state()[12]==before,"Segment changed before release");
        snap("segment-drag-below");
        send(time,MotionEvent.ACTION_UP,x,below);
        SystemClock.sleep(300);
        check(state()[12]==target,"Segment did not follow or commit below control");
        snap("segment-drag-settled");
    }
    private void verifyDateDetent() throws Exception{
        final float[] hit=(float[])rect.invoke(view,2);
        check(hit!=null&&hit[2]>hit[0]&&hit[3]>hit[1],"Missing shared date wheel geometry");
        float x=hit[0]+(hit[2]-hit[0])*.55f,y=(hit[1]+hit[3])*.5f,row=(hit[3]-hit[1])*36f/178f;
        check(y>0&&y<view.getHeight(),"Date lens clipped on test display");
        int day=state()[11];
        long time=SystemClock.uptimeMillis();
        send(time,MotionEvent.ACTION_DOWN,x,y);
        SystemClock.sleep(300);
        snap("date-lens-pressed");
        send(time,MotionEvent.ACTION_MOVE,x,y-row*.64f);
        SystemClock.sleep(180);
        send(time,MotionEvent.ACTION_MOVE,x,y-row*.50f);
        SystemClock.sleep(150);
        check(state()[11]==day,"Date was committed while held");
        snap("date-lens-over-text");
        send(time,MotionEvent.ACTION_UP,x,y-row*.50f);
        SystemClock.sleep(170);
        check(state()[11]==day+1,"Date did not settle to the latched row");
        SystemClock.sleep(420);
        check(state()[11]==day+1,"Date reel coasted after release");
        snap("date-lens-settled");
    }
    private static int change(int a,int b){
        return Math.abs(((a>>16)&255)-((b>>16)&255))+
               Math.abs(((a>>8)&255)-((b>>8)&255))+Math.abs((a&255)-(b&255));
    }
    private void verifyTilt() throws Exception{
        SensorManager sensors=(SensorManager)field(activity,"sensors").get(activity);
        SensorEventListener listener=(SensorEventListener)field(activity,"tilt").get(activity);
        if(sensors!=null)runOnMainSync(()->sensors.unregisterListener(listener));
        gotoPage(0,0,1);
        float[] lens=(float[])rect.invoke(view,1);
        check(lens!=null&&lens[2]-lens[0]>100,"No overview lens geometry on test tablet");
        tilt.invoke(view,0f,0f);SystemClock.sleep(650);
        Bitmap a=screenshot("overview-dark-neutral");
        tilt.invoke(view,.83f,-.57f);SystemClock.sleep(650);
        check(state()[8]>600&&state()[9]<-400,"Tilt did not reach the C++ filter");
        Bitmap b=screenshot("overview-dark-tilt");
        float cx=(lens[0]+lens[2])*.5f,cy=(lens[1]+lens[3])*.5f,r=(lens[2]-lens[0])*.5f;
        int edge=0,core=0;
        for(int y=Math.max(0,(int)(cy-r));y<Math.min(a.getHeight(),cy+r);y+=2){
            for(int x=Math.max(0,(int)(cx-r));x<Math.min(a.getWidth(),cx+r);x+=2){
                float q=((x-cx)*(x-cx)+(y-cy)*(y-cy))/(r*r);
                if(change(a.getPixel(x,y),b.getPixel(x,y))<=8)continue;
                if(q>.67f&&q<.99f)edge++;
                if(q<.20f)core++;
            }
        }
        a.recycle();b.recycle();
        check(edge>60&&core<edge/10+5,"Tilt did not stay on the glass edge: edge="+edge+", core="+core);
        tilt.invoke(view,0f,0f);
    }
    private void verifyRotation() throws Exception{
        final int prior=activity.getRequestedOrientation();
        try{
            runOnMainSync(()->activity.setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT));
            for(int i=0;i<30&&view.getWidth()>=view.getHeight();i++)SystemClock.sleep(120);
            check(view.getHeight()>view.getWidth(),"Tablet did not enter portrait");
            gotoPage(0,0,1);check(state()[4]>0,"No GLES optics after portrait resize");snap("overview-portrait");
        }finally{runOnMainSync(()->activity.setRequestedOrientation(prior));}
        for(int i=0;i<30&&view.getWidth()<=view.getHeight();i++)SystemClock.sleep(120);
        check(view.getWidth()>view.getHeight(),"Tablet did not return to landscape");
        gotoPage(0,0,1);check(state()[4]>0,"No GLES optics after landscape resize");
    }
    @Override public void onStart(){
        Bundle result=new Bundle();
        try{
            Intent intent=new Intent().setClassName(TARGET,TARGET+".NdkGalleryActivity").addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            activity=startActivitySync(intent);waitForIdleSync();SystemClock.sleep(1050);
            view=(View)field(activity,"gallery").get(activity);
            check(view!=null&&view.isShown(),"NDK view missing");
            probe=method("snapshot");page=method("renderValidationPage",int.class,int.class,int.class);
            rect=method("captureValidationRect",int.class);tilt=method("setTilt",float.class,float.class);
            out=new File(activity.getExternalFilesDir(null),"ndk-smoke");
            check(out.isDirectory()||out.mkdirs(),"Cannot create visual output directory");
            int[] first=state();
            check(first[0]>12&&first[1]==0&&first[4]>0&&first[5]==1,"Cold launch is not using native optical renderer");
            check(first[10]==1,"Chinese title font missing native glyphs");
            verifyTilt();
            for(int i=0;i<=18;i++)gotoPage(i,0,1);
            gotoPage(9,0,1);
            swipeSlider();
            verifyDateDetent();
            verifySegmentDragBelow();
            for(int k=0;k<4;k++){
                gotoPage(9,k,k==3?0:1);
                int[] d=state();
                check(d[2]==k&&(k==3?d[4]==0:d[4]>0),"Incorrect material or optical pass at "+k);
                snap(new String[]{"material-liquid","material-frosted","material-acrylic","material-light-solid"}[k]);
            }
            gotoPage(0,0,1);
            verifyRotation();
            result.putString("stream","\nPASS NDK pages=19, cold launch, touch drag (including below segments), date detent, four materials, Chinese glyphs, tilt edge pixels, portrait and landscape\n");
            finish(Activity.RESULT_OK,result);
        }catch(Throwable e){
            result.putString("stream","\nFAIL NDK "+android.util.Log.getStackTraceString(e)+"\n");
            finish(Activity.RESULT_CANCELED,result);
        }
    }
}
