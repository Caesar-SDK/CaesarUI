
package dev.caesarui.gallery;

import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.graphics.Rect;
import android.opengl.GLSurfaceView;
import android.os.Build;
import android.text.Editable;
import android.text.InputType;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.ViewConfiguration;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;
import android.view.inputmethod.InputMethodManager;
import java.util.Locale;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

/** The window and IME are Android; the complete gallery and its state run in NDK code. */
final class NdkGalleryView extends GLSurfaceView implements GLSurfaceView.Renderer {
    static { System.loadLibrary("caesarui_android"); }
    private static native long create(float density,boolean zh,boolean light);
    private static native boolean init(long handle);
    private static native void resize(long handle,int w,int h);
    private static native int render(long handle);
    private static native void destroy(long handle);
    private static native void touch(long handle,int action,float x,float y);
    private static native void scroll(long handle,float x,float y,float dy);
    private static native void text(long handle,String value);
    private static native void key(long handle,int kind,boolean down);
    private static native void fileName(long handle,String value);
    private static native String copyText(long handle);
    private static native int[] probe(long handle);
    private static native void validationPage(long handle,int page,int material,int theme);
    private static native float[] validationRect(long handle,int target);
    private static native void tilt(long handle,float x,float y);
    private static native void policy(long handle,boolean light,boolean reduced);

    private final NdkGalleryActivity host;
    private final float density;
    private final int slop;
    private long handle; // Owned exclusively by the GL thread.
    private int pointer=-1;
    // Gesture arbitration lives on the GL thread with ImGui, not in a
    // potentially stale UI-thread snapshot from before ACTION_DOWN.
    private float startX,startY,lastY;
    private boolean panning, awaitingDownFrame, itemActive;
    private volatile boolean wantsKeyboard, destroyed, keyboardArmed;
    private boolean keyboardShown, renderReady;
    private long lastFrame;
    private boolean usingSystemLight, reduceMotion;
    private final AtomicReference<int[]> diagnostic=new AtomicReference<>();

    NdkGalleryView(NdkGalleryActivity a) {
        super(a);host=a;
        density=getResources().getDisplayMetrics().density;
        slop=ViewConfiguration.get(a).getScaledTouchSlop();
        usingSystemLight=(getResources().getConfiguration().uiMode&0x30)!=0x20;
        reduceMotion=Build.VERSION.SDK_INT>=26&&!android.animation.ValueAnimator.areAnimatorsEnabled();
        setEGLContextClientVersion(3);
        setEGLConfigChooser(8,8,8,8,0,0);
        setPreserveEGLContextOnPause(true);
        setFocusable(true);setFocusableInTouchMode(true);setClickable(true);
        setContentDescription("CaesarUI C++ / Dear ImGui");
        setRenderer(this);
        setRenderMode(RENDERMODE_CONTINUOUSLY);
    }
    @Override public void onSurfaceCreated(GL10 unused,EGLConfig conf) {
        if(destroyed)return;
        if(handle==0){
            Locale locale=getResources().getConfiguration().getLocales().get(0);
            handle=create(density,"zh".equals(locale.getLanguage()),usingSystemLight);
        }
        renderReady=init(handle);
        policy(handle,usingSystemLight,reduceMotion);
        lastFrame=0;
        if(!renderReady)post(host::showRenderError);
    }
    @Override public void onSurfaceChanged(GL10 unused,int w,int h) {
        if(handle!=0&&renderReady)resize(handle,w,h);
    }
    @Override public void onDrawFrame(GL10 unused) {
        if(handle==0||!renderReady||destroyed)return;
        // Avoid burning 120/144 Hz even when the platform uses a high refresh display.
        long n=System.nanoTime();
        if(lastFrame!=0&&n-lastFrame<13_000_000L){
            try{Thread.sleep(Math.max(1,(15_000_000L-(n-lastFrame))/1_000_000L));}
            catch(InterruptedException e){Thread.currentThread().interrupt();}
        }
        lastFrame=System.nanoTime();
        int state=render(handle);
        itemActive=(state&2)!=0;
        if((state&16)!=0)awaitingDownFrame=false;
        boolean keyboard=keyboardArmed&&(state&1)!=0;
        if(wantsKeyboard!=keyboard){
            wantsKeyboard=keyboard;
            post(()->requestKeyboard(keyboard));
        }
        if((state&4)!=0)post(host::pickDocument);
        if((state&8)!=0){
            String copied=copyText(handle);
            if(copied!=null)post(()->{
                ClipboardManager clipboard=(ClipboardManager)getContext().getSystemService(Context.CLIPBOARD_SERVICE);
                if(clipboard!=null)clipboard.setPrimaryClip(ClipData.newPlainText("CaesarUI",copied));
            });
        }
    }

    void updatePolicy(boolean light){
        usingSystemLight=light;
        reduceMotion=Build.VERSION.SDK_INT>=26&&!android.animation.ValueAnimator.areAnimatorsEnabled();
        final boolean reduced=reduceMotion;
        queueEvent(()->{if(handle!=0)policy(handle,light,reduced);});
    }
    void setTilt(float x,float y){queueEvent(()->{if(handle!=0)tilt(handle,x,y);});}
    void setPickedFile(String name){queueEvent(()->{if(handle!=0)fileName(handle,name);});}
    void renderValidationPage(int page,int material,int theme){
        queueEvent(()->{if(handle!=0)validationPage(handle,page,material,theme);});
    }
    float[] captureValidationRect(int target) throws InterruptedException{
        AtomicReference<float[]> rect=new AtomicReference<>();
        CountDownLatch done=new CountDownLatch(1);
        queueEvent(()->{rect.set(handle==0?null:validationRect(handle,target));done.countDown();});
        return done.await(2,TimeUnit.SECONDS)?rect.get():null;
    }
    int[] snapshot() throws InterruptedException {
        CountDownLatch done=new CountDownLatch(1);
        queueEvent(()->{diagnostic.set(handle==0?null:probe(handle));done.countDown();});
        return done.await(2,TimeUnit.SECONDS)?diagnostic.get():null;
    }
    void shutdown() {
        if(destroyed)return;destroyed=true;
        queueEvent(()->{if(handle!=0){destroy(handle);handle=0;}renderReady=false;});
    }
    private void requestKeyboard(boolean show){
        if(destroyed||show!=wantsKeyboard||show==keyboardShown||!hasWindowFocus())return;
        InputMethodManager ime=(InputMethodManager)getContext().getSystemService(Context.INPUT_METHOD_SERVICE);
        if(ime==null)return;
        keyboardShown=show;
        if(show){requestFocus();ime.restartInput(this);ime.showSoftInput(this,InputMethodManager.SHOW_IMPLICIT);}
        else ime.hideSoftInputFromWindow(getWindowToken(),0);
    }
    @Override public boolean onCheckIsTextEditor(){return true;}
    @Override public InputConnection onCreateInputConnection(EditorInfo out) {
        out.inputType=InputType.TYPE_CLASS_TEXT;out.imeOptions=EditorInfo.IME_FLAG_NO_EXTRACT_UI|EditorInfo.IME_ACTION_DONE;
        out.initialSelStart=0;out.initialSelEnd=0;
        return new BaseInputConnection(this,true){
            private final Editable edit=Editable.Factory.getInstance().newEditable("");
            @Override public Editable getEditable(){return edit;}
            @Override public boolean commitText(CharSequence value,int cursor){
                if(value!=null&&value.length()!=0)sendText(value.toString());
                if(edit.length()!=0)edit.clear();
                return true;
            }
            @Override public boolean deleteSurroundingText(int before,int after) {
                if(edit.length()>0)return super.deleteSurroundingText(before,after);
                for(int i=0;i<Math.min(32,before);i++)pulse(0);
                for(int i=0;i<Math.min(32,after);i++)pulse(8);
                return true;
            }
            @Override public boolean performEditorAction(int action){pulse(1);return true;}
            @Override public boolean sendKeyEvent(KeyEvent event){return dispatchKeyEvent(event);}
        };
    }
    private void sendText(String value){queueEvent(()->{if(handle!=0)text(handle,value);});}
    private void pulse(int code){queueEvent(()->{if(handle!=0){key(handle,code,true);key(handle,code,false);}});}
    @Override public boolean dispatchKeyEvent(KeyEvent event){
        final int mapped;
        switch(event.getKeyCode()){
            case KeyEvent.KEYCODE_DEL:mapped=0;break;
            case KeyEvent.KEYCODE_ENTER:mapped=1;break;
            case KeyEvent.KEYCODE_ESCAPE:mapped=2;break;
            case KeyEvent.KEYCODE_TAB:mapped=3;break;
            case KeyEvent.KEYCODE_DPAD_LEFT:mapped=4;break;
            case KeyEvent.KEYCODE_DPAD_RIGHT:mapped=5;break;
            case KeyEvent.KEYCODE_DPAD_UP:mapped=6;break;
            case KeyEvent.KEYCODE_DPAD_DOWN:mapped=7;break;
            case KeyEvent.KEYCODE_FORWARD_DEL:mapped=8;break;
            default:
                int c=event.getUnicodeChar();
                if(event.getAction()==KeyEvent.ACTION_DOWN&&wantsKeyboard&&Character.isValidCodePoint(c)&&c>=32){
                    sendText(new String(Character.toChars(c)));return true;
                }
                return super.dispatchKeyEvent(event);
        }
        boolean down=event.getAction()==KeyEvent.ACTION_DOWN;
        queueEvent(()->{if(handle!=0)key(handle,mapped,down);});return true;
    }
    private void mouse(int a,float x,float y){queueEvent(()->{if(handle!=0)touch(handle,a,x,y);});}
    private void wheel(float x,float y,float d){queueEvent(()->{if(handle!=0)scroll(handle,x,y,d);});}
    private void gesture(int action,float x,float y){
        queueEvent(()->{
            if(handle==0)return;
            if(action==0){
                awaitingDownFrame=true;panning=false;startX=x;startY=y;lastY=y;
                touch(handle,0,x,y);
            }else if(action==2){
                float dx=x-startX,dy=y-startY;
                if(!panning&&!awaitingDownFrame&&!itemActive&&
                    Math.abs(dy)>slop&&Math.abs(dy)>Math.abs(dx)*1.35f){
                    panning=true;touch(handle,3,0,0);
                }
                if(panning)scroll(handle,x,y,(y-lastY)/Math.max(18,density*34));
                else touch(handle,2,x,y);
                lastY=y;
            }else{
                if(!panning)touch(handle,action,x,y);
                awaitingDownFrame=false;panning=false;
            }
        });
    }
    @Override public boolean onTouchEvent(MotionEvent e) {
        int a=e.getActionMasked();
        if(a==MotionEvent.ACTION_DOWN){
            keyboardArmed=true;
            requestFocus();
            pointer=e.getPointerId(0);
            gesture(0,e.getX(),e.getY());return true;
        }
        int i=e.findPointerIndex(pointer);
        if(i<0)return true;
        float x=e.getX(i),y=e.getY(i);
        if(a==MotionEvent.ACTION_MOVE){
            gesture(2,x,y);return true;
        }
        if(a==MotionEvent.ACTION_UP||a==MotionEvent.ACTION_CANCEL||
          (a==MotionEvent.ACTION_POINTER_UP&&e.getPointerId(e.getActionIndex())==pointer)){
            gesture(a==MotionEvent.ACTION_CANCEL||a==MotionEvent.ACTION_POINTER_UP?3:1,x,y);
            pointer=-1;return true;
        }
        return true;
    }
    @Override public boolean onGenericMotionEvent(MotionEvent event){
        if(event.getActionMasked()==MotionEvent.ACTION_SCROLL){
            wheel(event.getX(),event.getY(),event.getAxisValue(MotionEvent.AXIS_VSCROLL));return true;
        }
        if(event.getActionMasked()==MotionEvent.ACTION_HOVER_MOVE){mouse(2,event.getX(),event.getY());return true;}
        return super.onGenericMotionEvent(event);
    }
}
