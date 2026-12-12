package dev.caesarui.gallery;

import android.view.MotionEvent;
import android.view.View;
import android.widget.SeekBar;

/** Explicit drag confirmation: a tap, vertical scroll, or early release never fires. */
final class SlideConfirm {
    private final Kit k;
    private final SeekBar bar;
    private final Runnable accepted;
    private int pointer=-1, value;
    private boolean done, progressMoved;
    SlideConfirm(Kit k,String label,Runnable accepted){
        this.k=k;this.accepted=accepted;
        bar=k.slider(label,100,0,null);
        // Expose the ordinary confirmation dialog separately for accessibility.
        bar.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        bar.setFocusable(false);
        bar.setOnTouchListener(this::touch);
    }
    View view(){return bar;}
    void reset(){done=false;pointer=-1;value=0;bar.setProgress(0);}
    private boolean touch(View view,MotionEvent e){
        final int action=e.getActionMasked();
        if(action==MotionEvent.ACTION_DOWN){
            if(done)return true;
            final boolean rtl=bar.getLayoutDirection()==View.LAYOUT_DIRECTION_RTL;
            final float x=rtl?bar.getWidth()-e.getX():e.getX();
            if(x>k.dp(52))return true;
            pointer=e.getPointerId(0);progressMoved=false;value=0;
            bar.setPressed(true);
            view.getParent().requestDisallowInterceptTouchEvent(true);
            return true;
        }
        if(pointer<0)return true;
        final int i=e.findPointerIndex(pointer);
        if(action==MotionEvent.ACTION_CANCEL || i<0 ||
            (action==MotionEvent.ACTION_POINTER_UP && e.getPointerId(e.getActionIndex())==pointer)){
            end(view,false);return true;
        }
        if(action==MotionEvent.ACTION_MOVE || action==MotionEvent.ACTION_UP) {
            if(e.getY(i)<-k.dp(22)||e.getY(i)>view.getHeight()+k.dp(22)){end(view,false);return true;}
            final float x=bar.getLayoutDirection()==View.LAYOUT_DIRECTION_RTL?bar.getWidth()-e.getX(i):e.getX(i);
            final float left=k.dp(15),span=Math.max(1,bar.getWidth()-2*left);
            value=Math.max(0,Math.min(100,Math.round(100*(x-left)/span)));
            if(action==MotionEvent.ACTION_MOVE && value>15)progressMoved=true;
            bar.setProgress(value);
            if(action==MotionEvent.ACTION_UP)end(view,progressMoved && value>=94);
        }
        return true;
    }
    private void end(View v,boolean success) {
        pointer=-1;bar.setPressed(false);
        v.getParent().requestDisallowInterceptTouchEvent(false);
        done=success;bar.setProgress(success?100:0,!k.reduced);
        if(success)accepted.run();
    }
}
