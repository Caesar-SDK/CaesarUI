package dev.caesarui.gallery;

import android.content.res.ColorStateList;
import android.graphics.*;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.RippleDrawable;
import android.os.Build;
import android.view.View;
import android.view.ViewTreeObserver;
import java.lang.ref.WeakReference;
import java.util.ArrayList;

/** Shared backdrop and independently sampled glass panels; text stays native above the shader. */
final class GlassScene {
    final Kit kit;
    private Bitmap atlas;
    private int width,height;
    private WeakReference<View> root;
    private final ArrayList<WeakReference<Panel>> cards=new ArrayList<>();
    GlassScene(Kit kit){this.kit=kit;}

    Drawable attach(View view){
        root=new WeakReference<>(view);
        view.addOnLayoutChangeListener((v,l,t,r,b,ol,ot,or,ob)->{
            if(r-l!=or-ol || b-t!=ob-ot){ensure(r-l,b-t);v.invalidate();refresh();}
        });
        view.addOnAttachStateChangeListener(new View.OnAttachStateChangeListener(){
            ViewTreeObserver observer;
            final ViewTreeObserver.OnScrollChangedListener scroll=GlassScene.this::refresh;
            public void onViewAttachedToWindow(View v){
                observer=v.getViewTreeObserver();
                observer.addOnScrollChangedListener(scroll);
            }
            public void onViewDetachedFromWindow(View v){
                if(observer!=null&&observer.isAlive())observer.removeOnScrollChangedListener(scroll);
                observer=null;
            }
        });
        return new Drawable(){
            final Paint paint=new Paint(Paint.FILTER_BITMAP_FLAG);
            public void draw(Canvas canvas){
                android.graphics.Rect rect=getBounds();
                ensure(rect.width(),rect.height());
                if(atlas!=null)canvas.drawBitmap(atlas,null,rect,paint);
                else canvas.drawColor(kit.bg);
            }
            public void setAlpha(int a){paint.setAlpha(a);invalidateSelf();}
            public void setColorFilter(ColorFilter f){paint.setColorFilter(f);invalidateSelf();}
            public int getOpacity(){return PixelFormat.OPAQUE;}
        };
    }
    Drawable panel(View owner,float radius,boolean interactive){
        int corners=kit.dp(radius);
        Panel panel=new Panel(owner,corners,interactive);
        cards.add(new WeakReference<>(panel));
        if(!interactive)return panel;
        android.graphics.drawable.GradientDrawable mask=new android.graphics.drawable.GradientDrawable();
        mask.setColor(Color.WHITE);mask.setCornerRadius(corners);
        return new RippleDrawable(ColorStateList.valueOf(alpha(kit.accent,42)),panel,mask);
    }
    private void refresh(){
        for(int i=cards.size()-1;i>=0;i--){
            Panel d=cards.get(i).get();
            View v=d==null?null:d.owner.get();
            if(v==null){cards.remove(i);continue;}
            if(v.isAttachedToWindow())d.invalidateSelf();
        }
    }
    private void ensure(int w,int h){
        if(w<1||h<1||(atlas!=null&&w==width&&h==height))return;
        width=w;height=h;
        // The desktop draws an independent backdrop too. A small scene atlas
        // bounds the cost on high-DPI tablets; cards sample from the same atlas.
        float scale=Math.min(1,680f/Math.max(w,h));
        int x=Math.max(1,Math.round(w*scale)),y=Math.max(1,Math.round(h*scale));
        atlas=Bitmap.createBitmap(x,y,Bitmap.Config.ARGB_8888);
        Canvas c=new Canvas(atlas);
        Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        c.drawColor(kit.bg);
        if(kit.mode==2)return;
        float max=Math.max(x,y);
        boolean light=kit.mode==1;
        // Keep the dark shell graphite, not a wall of the selected accent.
        int cool=light?0xff8b99b5:0xff6a80ad;
        glow(c,p,x*.17f,y*.14f,max*.60f,Kit.mix(cool,kit.accent,.23f),light?28:34);
        glow(c,p,x*.98f,y*.45f,max*.51f,Kit.mix(cool,kit.accent,.14f),light?19:28);
        glow(c,p,x*.30f,y*.94f,max*.48f,Kit.mix(kit.accent,kit.bg,.65f),light?23:33);
        p.setShader(null);
        // A little texture gives a reference for frosting without making
        // native headings harder to read.
        p.setColor(light?0x09394c70:0x10d9e7ff);
        int step=Math.max(7,Math.round(10*scale*kit.a.getResources().getDisplayMetrics().density));
        for(int yy=step/2;yy<y;yy+=step)for(int xx=step/2;xx<x;xx+=step)
            c.drawCircle(xx,yy,Math.max(.5f,step*.075f),p);
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(Math.max(.7f,x/650f));
        p.setColor(alpha(Kit.mix(cool,kit.accent,.2f),light?10:15));
        for(int i=0;i<4;i++){
            Path wave=new Path();
            wave.moveTo(-x*.1f,y*(.67f+i*.019f));
            wave.cubicTo(x*.21f,y*(.24f+i*.019f),x*.79f,y*(.55f+i*.019f),x*1.1f,y*(.10f+i*.019f));
            c.drawPath(wave,p);
        }
    }
    private static void glow(Canvas c,Paint p,float x,float y,float r,int color,int a){
        p.setShader(new RadialGradient(x,y,r,new int[]{alpha(color,a),alpha(color,a/3),alpha(color,0)},
                new float[]{0,.55f,1},Shader.TileMode.CLAMP));
        c.drawCircle(x,y,r,p);
    }
    static int alpha(int c,int a){return (Math.max(0,Math.min(a,255))<<24)|(c&0xffffff);}
    private final class Panel extends Drawable {
        final WeakReference<View> owner;
        final int radius;
        final boolean compact;
        final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
        final Matrix map=new Matrix();
        final RectF rect=new RectF(),rim=new RectF();
        final int[] at=new int[2], origin=new int[2];
        Bitmap used;
        BitmapShader sample;
        Shader shader;
        boolean shaderFailed;
        int opacity=255;
        Panel(View v,int r,boolean compact){owner=new WeakReference<>(v);radius=r;this.compact=compact;}
        @Override public void draw(Canvas c){
            rect.set(getBounds());
            if(rect.isEmpty())return;
            float rr=Math.max(1f,Math.min(radius,Math.min(rect.width(),rect.height())*.5f));
            View view=owner.get(), base=root==null?null:root.get();
            paint.setStyle(Paint.Style.FILL);paint.setShader(null);
            paint.setColor(alpha(kit.surface,opacity));
            if(kit.mode==2 || view==null || base==null || !view.isAttachedToWindow() ||
                atlas==null || width<1 || height<1){
                c.drawRoundRect(rect,rr,rr,paint);
                stroke(c,rr,kit.mode==2?kit.border:alpha(kit.border,120),kit.mode==2?kit.dp(1):1f);
                return;
            }
            if(used!=atlas){
                used=atlas;
                sample=new BitmapShader(used,Shader.TileMode.CLAMP,Shader.TileMode.CLAMP);
                shader=Build.VERSION.SDK_INT>=33 && !shaderFailed?Gpu.create(sample):null;
                shaderFailed=Build.VERSION.SDK_INT>=33&&shader==null;
            }
            view.getLocationInWindow(at);base.getLocationInWindow(origin);
            map.setScale(width/(float)used.getWidth(),height/(float)used.getHeight());
            map.postTranslate(rect.left-(at[0]-origin[0]),rect.top-(at[1]-origin[1]));
            sample.setLocalMatrix(map);
            final boolean light=kit.mode==1;
            final float lx=width*.17f-at[0]+origin[0]+rect.left;
            final float ly=height*.14f-at[1]+origin[1]+rect.top;
            final GlassLight touch=view instanceof GlassLight.PanelLayout?((GlassLight.PanelLayout)view).light:null;
            final float impact=touch==null?0f:touch.amount;
            final float px=impact>0?touch.x:lx,py=impact>0?touch.y:ly;
            if(Build.VERSION.SDK_INT>=33&&shader!=null&&c.isHardwareAccelerated()){
                Gpu.update(shader,sample,rect,rr,kit,compact,lx,ly,px,py,impact);
                paint.setShader(shader);
                c.drawRoundRect(rect,rr,rr,paint);
                paint.setShader(null);
            } else {
                paint.setShader(sample);c.drawRoundRect(rect,rr,rr,paint);paint.setShader(null);
                paint.setColor(alpha(kit.surface,light?156:127));c.drawRoundRect(rect,rr,rr,paint);
            }
            // One fine rim with a top-left key light. No Android elevation slab.
            final float half=Math.max(.5f,kit.dp(.45f));
            rim.set(rect);rim.inset(half,half);
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(half*1.35f);
            paint.setColor(Color.WHITE);
            float dx=lx-rim.centerX(),dy=ly-rim.centerY();
            float length=(float)Math.hypot(dx,dy);
            if(length<1){dx=1;dy=0;length=1;}
            float xr=dx/length*rim.width()*.5f,yr=dy/length*rim.height()*.5f;
            paint.setShader(new LinearGradient(rim.centerX()+xr,rim.centerY()+yr,
                rim.centerX()-xr,rim.centerY()-yr,alpha(Color.WHITE,light?81:49),
                alpha(kit.border,light?88:67),Shader.TileMode.CLAMP));
            c.drawRoundRect(rim,Math.max(1,rr-half),Math.max(1,rr-half),paint);
            paint.setShader(null);paint.setStyle(Paint.Style.FILL);
        }
        private void stroke(Canvas c,float radius,int tint,float width){
            paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(width);paint.setColor(tint);
            rim.set(rect);rim.inset(width*.5f,width*.5f);
            c.drawRoundRect(rim,radius,radius,paint);paint.setStyle(Paint.Style.FILL);
        }
        @Override public void getOutline(Outline o){o.setRoundRect(getBounds(),radius);}
        @Override public void setAlpha(int a){opacity=a;invalidateSelf();}
        @Override public void setColorFilter(ColorFilter f){paint.setColorFilter(f);invalidateSelf();}
        @Override public int getOpacity(){return PixelFormat.TRANSLUCENT;}
    }
    private static final class Gpu {
        static boolean unsupported,logged;
        static Shader create(BitmapShader sample) {
            if(unsupported)return null;
            try{
                RuntimeShader gpu=new RuntimeShader(PROGRAM);gpu.setInputShader("backdrop",sample);
                if(!logged){logged=true;android.util.Log.i("CaesarUI","Shared glass card renderer initialized");}
                return gpu;
            }catch(IllegalArgumentException | IllegalStateException e){
                unsupported=true;android.util.Log.w("CaesarUI","Card shader fallback",e);return null;
            }
        }
        static void update(Shader shader,BitmapShader sample,RectF b,float radius,Kit k,boolean compact,
                           float lx,float ly,float px,float py,float amount){
            RuntimeShader s=(RuntimeShader)shader;
            s.setInputShader("backdrop",sample);
            s.setFloatUniform("size",b.centerX(),b.centerY(),b.width()*.5f,b.height()*.5f);
            float scale=k.a.getResources().getDisplayMetrics().density;
            s.setFloatUniform("tuning",radius,scale,k.mode==1?1f:0f,compact?.55f:1f);
            s.setFloatUniform("lights",lx,ly,px,py);
            s.setFloatUniform("impact",amount);
            s.setColorUniform("tint",k.surface);
            s.setColorUniform("accent",k.accent);
        }
        private static final String PROGRAM=
            "uniform shader backdrop; uniform float4 size; uniform float4 tuning;"+
            "uniform float4 lights; uniform float impact;"+
            "layout(color) uniform half4 tint; layout(color) uniform half4 accent;"+
            "half4 main(float2 p) {"+
            " float2 d=p-size.xy; float2 q=abs(d)-size.zw+tuning.x;"+
            " float dist=length(max(q,0.0))+min(max(q.x,q.y),0.0)-tuning.x;"+
            " float2 n=max(q,0.0); n=dot(n,n)<0.001 ? (q.x>q.y?float2(1,0):float2(0,1)):normalize(n);"+
            " n*=sign(d); float sc=tuning.y; float rim=1.0-smoothstep(0.0,13.0*sc,-dist);"+
            " float2 xy=p-n*rim*rim*(11.5*sc*tuning.w); float b=2.6*sc;"+
            " half3 scene=backdrop.eval(xy).rgb*0.44;"+
            " scene+=(backdrop.eval(xy+float2(b,0)).rgb+backdrop.eval(xy-float2(b,0)).rgb"+
            "        +backdrop.eval(xy+float2(0,b)).rgb+backdrop.eval(xy-float2(0,b)).rgb)*0.14;"+
            " float2 aim=lights.xy-size.xy; float2 direction=aim/max(length(aim),0.01);"+
            " float direct=max(dot(n,direction),0.0);"+
            " float top=clamp(0.5+0.47*dot(d/max(size.zw,float2(1.0)),direction),0.0,1.0);"+
            " float2 delta=(p-lights.zw)/max(1.0,80.0*sc);"+
            " float touch=impact/(1.0+dot(delta,delta)*3.5);"+
            " float key=direct*direct;"+
            " half3 col=mix(scene,tint.rgb,tuning.z>0.5?half(0.52):half(0.49));"+
            " col=mix(col,accent.rgb,half(top*(tuning.z>0.5?0.018:0.042)));"+
            " col=mix(col,half3(1),half(0.011*top+0.082*pow(rim,5.0)*key+touch*(0.028+0.115*rim)));"+
            " return half4(col,1);"+
            "}";
    }
}
