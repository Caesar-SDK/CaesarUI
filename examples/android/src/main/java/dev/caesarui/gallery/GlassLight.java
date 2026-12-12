package dev.caesarui.gallery;

import android.animation.ValueAnimator;
import android.view.MotionEvent;
import android.view.View;
import android.view.animation.DecelerateInterpolator;
import android.widget.LinearLayout;

/** A local reflection, not a painted stripe. Leaves native gesture handling intact. */
final class GlassLight {
    float x,y,amount;
    private int pointer=-1;
    private ValueAnimator fade;

    void move(View v,float x,float y,boolean reduced) {
        if(fade!=null){fade.cancel();fade=null;}
        this.x=x;this.y=y;
        // Direct feedback follows the user's finger even in reduced motion;
        // that preference disables the independent fade, not pointer tracking.
        amount=1f;
        v.invalidate();
    }
    void release(View v,boolean reduced) {
        if(fade!=null){fade.cancel();fade=null;}
        if(amount<=0)return;
        if(reduced||!v.isAttachedToWindow()){amount=0;v.invalidate();return;}
        fade=ValueAnimator.ofFloat(amount,0);
        fade.setDuration(210);
        fade.setInterpolator(new DecelerateInterpolator());
        fade.addUpdateListener(anim->{amount=(float)anim.getAnimatedValue();v.invalidate();});
        fade.start();
    }
    void observe(View v,MotionEvent e,boolean reduced) {
        switch(e.getActionMasked()){
            case MotionEvent.ACTION_DOWN:
                pointer=e.getPointerId(0);move(v,e.getX(0),e.getY(0),reduced);break;
            case MotionEvent.ACTION_MOVE:
                final int i=e.findPointerIndex(pointer);
                if(i>=0)move(v,e.getX(i),e.getY(i),reduced);
                break;
            case MotionEvent.ACTION_POINTER_UP:
                if(e.getPointerId(e.getActionIndex())!=pointer)break;
                // Fall through: a secondary finger cannot steal the light.
            case MotionEvent.ACTION_CANCEL:
            case MotionEvent.ACTION_UP:
                pointer=-1;release(v,reduced);break;
            default:break;
        }
    }
    void hover(View v,MotionEvent e,boolean reduced){
        if(pointer>=0)return;
        int action=e.getActionMasked();
        if(action==MotionEvent.ACTION_HOVER_ENTER||action==MotionEvent.ACTION_HOVER_MOVE)
            move(v,e.getX(),e.getY(),reduced);
        else if(action==MotionEvent.ACTION_HOVER_EXIT)release(v,reduced);
    }
    void detach(){
        if(fade!=null){fade.cancel();fade=null;}
        pointer=-1;amount=0;
    }
    static final class PanelLayout extends LinearLayout {
        final Kit kit;
        final GlassLight light=new GlassLight();
        PanelLayout(Kit k){super(k.a);kit=k;}
        @Override public boolean dispatchTouchEvent(MotionEvent e){
            light.observe(this,e,kit.reduced);
            boolean handled=super.dispatchTouchEvent(e);
            if(!handled&&e.getActionMasked()==MotionEvent.ACTION_DOWN)light.release(this,kit.reduced);
            return handled;
        }
        @Override public boolean dispatchHoverEvent(MotionEvent e){
            light.hover(this,e,kit.reduced);return super.dispatchHoverEvent(e);
        }
        @Override protected void onDetachedFromWindow(){light.detach();super.onDetachedFromWindow();}
    }
}
