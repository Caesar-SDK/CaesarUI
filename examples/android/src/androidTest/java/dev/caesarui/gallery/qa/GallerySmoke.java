package dev.caesarui.gallery.qa;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.os.Bundle;
import android.view.View;
import android.view.ViewGroup;
import android.widget.EditText;
import android.widget.TextView;
import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicReference;

public final class GallerySmoke extends Instrumentation {
    private static final String TARGET="dev.caesarui.gallery";
    private static final String[] EN={"Overview","Foundations","Basic controls","Inputs","Navigation","Layout","Feedback",
        "Data display","Motion lab","Material lab","Charts","Theme editor","Templates","Performance","Accessibility",
        "Display and DPI","System tools","Playground"};
    private static final String[] ZH={"总览","设计基础","基础控件","表单输入","导航","布局","提示与反馈","数据展示",
        "动效实验室","材质实验室","图表","主题编辑","页面模板","性能测试","无障碍","显示与缩放","系统工具","交互试验场"};
    private String visual;
    @Override public void onCreate(Bundle args){
        super.onCreate(args);
        visual=args==null?null:args.getString("visual");
        start();
    }
    private void main(Runnable r) throws Throwable {
        AtomicReference<Throwable> error=new AtomicReference<>();
        runOnMainSync(()->{try{r.run();}catch(Throwable e){error.set(e);}});
        if(error.get()!=null)throw error.get();
        waitForIdleSync();
    }
    private static void collect(View v,ArrayList<TextView> out){
        if(v.getVisibility()!=View.VISIBLE)return;
        if(v instanceof TextView)out.add((TextView)v);
        if(v instanceof ViewGroup){
            ViewGroup g=(ViewGroup)v;
            for(int i=0;i<g.getChildCount();i++)collect(g.getChildAt(i),out);
        }
    }
    private static ArrayList<TextView> labels(Activity a){
        ArrayList<TextView> list=new ArrayList<>();collect(a.findViewById(android.R.id.content),list);return list;
    }
    private static void click(Activity a,String en,String zh) {
        for(TextView t:labels(a)) if((en.contentEquals(t.getText())||zh.contentEquals(t.getText())) && t.isClickable()){
            if(t instanceof android.widget.CompoundButton){
                android.widget.CompoundButton toggle=(android.widget.CompoundButton)t;
                boolean before=toggle.isChecked();toggle.performClick();
                require(before!=toggle.isChecked(),"toggle not handled: "+en);
            }else require(t.performClick(),"click not handled: "+en);
            return;
        }
        throw new AssertionError("action not found: "+en);
    }
    private static boolean label(Activity a,String en,String zh){
        return labels(a).stream().anyMatch(t->en.contentEquals(t.getText())||zh.contentEquals(t.getText()));
    }
    private static View first(View v,java.util.function.Predicate<View> match){
        if(match.test(v))return v;
        if(v instanceof ViewGroup){ViewGroup g=(ViewGroup)v;
            for(int i=0;i<g.getChildCount();i++){View result=first(g.getChildAt(i),match);if(result!=null)return result;}}
        return null;
    }
    private void go(Activity a,java.lang.reflect.Method go,int i) throws Throwable {
        main(()->{try{go.invoke(a,i);}catch(Exception e){throw new RuntimeException(e);}});
    }
    private void drag(View v,float to,boolean split) {
        long time=android.os.SystemClock.uptimeMillis();
        float x0=2, x1=v.getWidth()*to,y=v.getHeight()*.5f;
        int[] actions=split?new int[]{0,2,1}:new int[]{0,1};
        for(int i=0;i<actions.length;i++){
            float x=i==0?x0:i==1&&split?x1*.85f:x1;
            android.view.MotionEvent event=android.view.MotionEvent.obtain(time,time+i*25,actions[i],x,y,0);
            try{v.dispatchTouchEvent(event);}finally{event.recycle();}
        }
    }
    private void send(View v,int action,float x,float y,long start) {
        android.view.MotionEvent e=android.view.MotionEvent.obtain(start,android.os.SystemClock.uptimeMillis(),action,x,y,0);
        try{v.dispatchTouchEvent(e);}finally{e.recycle();}
    }
    private String lighting(Activity a,java.lang.reflect.Method go) throws Throwable {
        // Use a known visual palette for the pixel assertion, without
        // altering the user's saved appearance.
        java.lang.reflect.Field appearance=a.getClass().getDeclaredField("appearance");
        appearance.setAccessible(true);
        java.lang.reflect.Method rebuild=a.getClass().getDeclaredMethod("rebuild");
        rebuild.setAccessible(true);
        int previous=appearance.getInt(a);
        main(()->{try{appearance.setInt(a,0);rebuild.invoke(a);}catch(Exception e){throw new RuntimeException(e);}});
        try { return compareLight(a,go); }
        finally {
            main(()->{try{appearance.setInt(a,previous);rebuild.invoke(a);}catch(Exception e){throw new RuntimeException(e);}});
        }
    }
    private String compareLight(Activity a,java.lang.reflect.Method go) throws Throwable {
        go(a,go,9);
        final View[] target={null};
        for(int attempt=0;attempt<15;attempt++){
            final View[] measured={null};
            main(()->{
                View found=first(a.findViewById(android.R.id.content),v->v.getClass().getSimpleName().equals("GlassPreview"));
                if(found!=null&&found.isAttachedToWindow()&&found.isHardwareAccelerated()&&found.getWidth()>0)
                    measured[0]=found;
            });
            if(measured[0]!=null){target[0]=measured[0];break;}
            android.os.SystemClock.sleep(45);
        }
        main(()->{
            View content=a.findViewById(android.R.id.content);
            View slider=first(content,v->v instanceof android.widget.SeekBar &&
                ("Lens position".contentEquals(v.getContentDescription()==null?"":v.getContentDescription()) ||
                 "镜片位置".contentEquals(v.getContentDescription()==null?"":v.getContentDescription())));
            require(slider instanceof android.widget.SeekBar,"missing lens position slider");
            ((android.widget.SeekBar)slider).setProgress(50);
        });
        View v=target[0];
        require(v!=null,"glass did not receive a hardware layout within the frame deadline");
        java.lang.reflect.Field field=v.getClass().getDeclaredField("lighting");field.setAccessible(true);
        Object motion=field.get(v);
        java.lang.reflect.Field amount=motion.getClass().getDeclaredField("amount");amount.setAccessible(true);
        long pulse=android.os.SystemClock.uptimeMillis();
        float x=v.getWidth()*.50f,y1=v.getHeight()*.39f,y2=v.getHeight()*.72f;
        final int[] screen=new int[2]; main(()->{v.getLocationOnScreen(screen);send(v,0,x,y1,pulse);});
        require(amount.getFloat(motion)>0.95f,"touch did not move the reflection");
        android.os.SystemClock.sleep(90);
        Bitmap first=getUiAutomation().takeScreenshot();
        main(()->send(v,2,x,y2,pulse));
        android.os.SystemClock.sleep(90);
        Bitmap second=getUiAutomation().takeScreenshot();
        main(()->send(v,1,x,y2,pulse));
        require(first!=null && second!=null,"glass pixel capture failed");
        int x0=Math.max(0,screen[0]+Math.round(v.getWidth()*.32f)), x1=Math.min(first.getWidth(),screen[0]+Math.round(v.getWidth()*.68f));
        int y0=Math.max(0,screen[1]+Math.round(v.getHeight()*.25f)),y3=Math.min(first.getHeight(),screen[1]+Math.round(v.getHeight()*.85f));
        Bitmap a1=first.getConfig()==Bitmap.Config.HARDWARE?first.copy(Bitmap.Config.ARGB_8888,false):first;
        Bitmap a2=second.getConfig()==Bitmap.Config.HARDWARE?second.copy(Bitmap.Config.ARGB_8888,false):second;
        int differences=0;
        for(int py=y0;py<y3;py+=5)for(int px=x0;px<x1;px+=5){
            int c=a1.getPixel(px,py),d=a2.getPixel(px,py);
            if(Math.abs(android.graphics.Color.red(c)-android.graphics.Color.red(d))+
                Math.abs(android.graphics.Color.blue(c)-android.graphics.Color.blue(d))>7) differences++;
        }
        a1.recycle();a2.recycle();if(first!=a1)first.recycle();if(second!=a2)second.recycle();
        require(differences>10,"same-position lens changed only "+differences+" sampled pixels as the touch moved");
        android.os.SystemClock.sleep(360);
        waitForIdleSync();
        require(amount.getFloat(motion)<.02f,"touch light stayed latched after release");
        return "glass pixels follow the touch; returned to ambient after release ("+differences+" sampled pixels)";
    }
    private void snap(Activity a,String name) throws Exception {
        // Wait for the page entrance/ripple to settle, then crop to app content below system status icons.
        android.os.SystemClock.sleep(210);
        Bitmap full=getUiAutomation().takeScreenshot();
        require(full!=null,"visual screenshot missing");
        View root=a.findViewById(android.R.id.content);
        int[] pt=new int[2];root.getLocationOnScreen(pt);
        android.graphics.Rect area=new android.graphics.Rect();
        root.getWindowVisibleDisplayFrame(area);
        int l=Math.max(0,Math.max(pt[0],area.left)), t=Math.max(0,Math.max(pt[1],area.top));
        int r=Math.min(full.getWidth(),Math.min(pt[0]+root.getWidth(),area.right));
        int b=Math.min(full.getHeight(),Math.min(pt[1]+root.getHeight(),area.bottom));
        require(r>l&&b>t,"app viewport unavailable for visual test");
        Bitmap image=Bitmap.createBitmap(full,l,t,r-l,b-t);
        java.io.File dir=new java.io.File(a.getExternalFilesDir(null),"visual-"+visual);
        require(dir.isDirectory()||dir.mkdirs(),"visual output folder");
        try(java.io.OutputStream stream=new java.io.FileOutputStream(new java.io.File(dir,name+".png"))){
            require(image.compress(Bitmap.CompressFormat.PNG,100,stream),"visual image encoding");
        } finally {if(image!=full)image.recycle();full.recycle();}
    }
    private void checkHero(Activity a) throws Throwable {
        main(()->{
            for(TextView t:labels(a)){
                String s=String.valueOf(t.getText());
                if("Liquid Glass".equals(s)||"液态玻璃".equals(s)){
                    require(t.getLayout()!=null && t.getLayout().getLineCount()>0,"home hero title has no measured layout");
                    for(int i=0;i<t.getLayout().getLineCount();i++)
                        require(t.getLayout().getEllipsisCount(i)==0,"home hero title ellipsized");
                    require(t.getBottom()<=((View)t.getParent()).getHeight(),"home hero title clipped vertically");
                    return;
                }
            }
            throw new AssertionError("home hero title missing");
        });
    }
    private void visualRound(Activity a,java.lang.reflect.Method go) throws Throwable {
        if(visual==null || !visual.matches("[a-zA-Z0-9-]{1,24}"))return;
        java.lang.reflect.Field theme=a.getClass().getDeclaredField("appearance");
        java.lang.reflect.Field language=a.getClass().getDeclaredField("language");
        java.lang.reflect.Method rebuild=a.getClass().getDeclaredMethod("rebuild");
        theme.setAccessible(true);language.setAccessible(true);rebuild.setAccessible(true);
        int prior=theme.getInt(a),priorLanguage=language.getInt(a);
        try{
            for(int m=0;m<2;m++){
                final int mode=m;
                main(()->{try{theme.setInt(a,mode);language.setInt(a,mode==0?1:2);rebuild.invoke(a);}
                    catch(Exception e){throw new RuntimeException(e);}});
                for(int page:new int[]{0,3,7,9,10}){
                    go(a,go,page);
                    snap(a,(m==0?"dark-zh-":"light-en-")+page);
                    if(page==9){
                        String[] styles={"Frosted glass","Acrylic","Solid"};
                        String[] localized={"磨砂玻璃","亚克力","实色"};
                        for(int j=0;j<styles.length;j++){
                            final int i=j;
                            main(()->click(a,styles[i],localized[i]));
                            snap(a,(m==0?"dark-zh-":"light-en-")+"material-"+j);
                            if(m==1&&j==2)main(()->{
                                View root=a.findViewById(android.R.id.content);
                                android.widget.SeekBar slider=(android.widget.SeekBar)first(root,w->
                                    w instanceof android.widget.SeekBar && "Lens position".contentEquals(
                                        w.getContentDescription()==null?"":w.getContentDescription()));
                                require(slider!=null,"light solid slider missing");
                                android.graphics.drawable.Drawable thumb=slider.getThumb();
                                android.graphics.Rect old=thumb.copyBounds();
                                Bitmap probe=Bitmap.createBitmap(40,30,Bitmap.Config.ARGB_8888);
                                thumb.setBounds(0,0,40,30);
                                thumb.draw(new android.graphics.Canvas(probe));
                                thumb.setBounds(old);
                                require(probe.getPixel(20,15)==android.graphics.Color.WHITE,"light solid slider must be white");
                                probe.recycle();
                            });
                        }
                    }
                    if(page==0){
                        checkHero(a);
                        main(()->click(a,"Browse","目录"));
                        snap(a,(m==0?"dark-zh-":"light-en-")+"catalog");
                        java.lang.reflect.Field dialog=a.getClass().getDeclaredField("catalogDialog");
                        dialog.setAccessible(true);
                        main(()->{
                            try{
                                android.app.Dialog shown=(android.app.Dialog)dialog.get(a);
                                require(shown!=null&&shown.isShowing(),"catalog missing");
                                View close=first(shown.getWindow().getDecorView(),v->v.isClickable()&&
                                    ("Close".contentEquals(v.getContentDescription()==null?"":v.getContentDescription())||
                                     "关闭".contentEquals(v.getContentDescription()==null?"":v.getContentDescription())));
                                require(close!=null&&close.performClick(),"catalog close action missing");
                            }catch(ReflectiveOperationException e){throw new RuntimeException(e);}
                        });
                        require(dialog.get(a)==null,"catalog was not dismissed before other captures");
                    }
                }
            }
        } finally {
            main(()->{try{theme.setInt(a,prior);language.setInt(a,priorLanguage);rebuild.invoke(a);}
                catch(Exception e){throw new RuntimeException(e);}});
        }
    }
    private static void require(boolean condition,String message){if(!condition)throw new AssertionError(message);}
    @Override public void onStart(){
        Bundle report=new Bundle();
        Activity a=null;
        try {
            Intent launch=new Intent().setClassName(TARGET,TARGET+".MainActivity").addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            a=startActivitySync(launch);
            final Activity activity=a;
            main(()->activity.getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON));
            waitForIdleSync();
            android.app.KeyguardManager keyguard=(android.app.KeyguardManager)a.getSystemService(android.content.Context.KEYGUARD_SERVICE);
            require(keyguard==null || !keyguard.isDeviceLocked(),"Unlock the device before running visual tests.");
            java.lang.reflect.Method go=a.getClass().getDeclaredMethod("go",int.class);
            go.setAccessible(true);
            StringBuilder seen=new StringBuilder();
            for(int page=0;page<EN.length;page++){
                final int ix=page;
                main(()->{try{go.invoke(activity,ix);}catch(Exception e){throw new RuntimeException(e);}});
                main(()->{
                    View root=activity.findViewById(android.R.id.content);
                    require(root.isAttachedToWindow() && root.getWidth()>0 && root.getHeight()>0,"live layout missing at "+EN[ix]);
                    ArrayList<TextView> labels=new ArrayList<>();collect(root,labels);
                    boolean title=false;int editors=0;
                    for(TextView label:labels){
                        String text=String.valueOf(label.getText());
                        if((text.equals(EN[ix])||text.equals(ZH[ix])) && label.getTextSize()>=26f*activity.getResources().getDisplayMetrics().scaledDensity)title=true;
                        if(label instanceof EditText)editors++;
                    }
                    require(title && labels.size()>=5,"missing page content at "+EN[ix]);
                    if(ix==3)require(editors>=3,"expected native editors on Inputs");
                });
                seen.append(seen.length()==0?"":", ").append(EN[page]);
            }
            go(a,go,7);
            main(()->click(activity,"Tree","树形"));
            main(()->{
                click(activity,"▸  Collection 1","▸  集合 1");
                require(label(activity,"Sample 1.1","样本 1.1"),"expanded tree does not show its first child");
                click(activity,"Calendar","日历");
                require(label(activity,"Today","今天"),"calendar missing callbacks");
                click(activity,"Next","下月");click(activity,"Today","今天");
                click(activity,"Virtual list","虚拟列表");
                View list=first(activity.findViewById(android.R.id.content),v->v instanceof android.widget.ListView);
                require(list instanceof android.widget.ListView && ((android.widget.ListView)list).getCount()==5000,"virtual rows not bound");
            });
            go(a,go,10);
            main(()->{
                click(activity,"Gauge","仪表");click(activity,"Next","下一点");
                require(label(activity,"Sample 2 · 65%","样本 2 · 65%"),"chart selection did not update");
            });
            go(a,go,9);
            main(()->{
                String[] en={"Frosted glass","Acrylic","Solid","Liquid glass"};
                String[] zh={"磨砂玻璃","亚克力","实色","液态玻璃"};
                View root=activity.findViewById(android.R.id.content);
                android.widget.SeekBar frost=(android.widget.SeekBar)first(root,w->w instanceof android.widget.SeekBar &&
                    ("Frost".contentEquals(w.getContentDescription()==null?"":w.getContentDescription())||
                     "磨砂强度".contentEquals(w.getContentDescription()==null?"":w.getContentDescription())));
                require(frost!=null,"frost slider missing");
                for(int i=0;i<en.length;i++){
                    final int n=i;click(activity,en[i],zh[i]);
                    require(labels(activity).stream().anyMatch(t->!t.isClickable() &&
                        (en[n].contentEquals(t.getText())||zh[n].contentEquals(t.getText()))),"material picker did not update");
                    if(i==2)require(!frost.isEnabled(),"solid exposes glass frost");
                }
                int original=frost.getProgress();
                frost.setProgress(0);
                click(activity,en[0],zh[0]);require(frost.getProgress()!=0,"frost overrides leaked to another material");
                click(activity,en[3],zh[3]);require(frost.getProgress()==0,"explicit zero was lost");
                click(activity,"Reset this material","恢复当前材质");require(frost.getProgress()==original,"reset did not restore preset");
                require(label(activity,"Edge light","边缘高光"),"material slider labels missing");
                if(android.os.Build.VERSION.SDK_INT>=33 && frost.isEnabled()){
                    click(activity,"Override button frost","单独调节按钮磨砂");
                    android.widget.SeekBar local=(android.widget.SeekBar)first(root,w->w instanceof android.widget.SeekBar &&
                        ("Button frost".contentEquals(w.getContentDescription()==null?"":w.getContentDescription())||
                         "按钮磨砂".contentEquals(w.getContentDescription()==null?"":w.getContentDescription())));
                    require(local!=null&&local.isEnabled(),"local frost slider missing");
                    local.setProgress(0);frost.setProgress(60);
                    require(local.getProgress()==0,"shared edit overwrote local zero");
                    click(activity,"Override button frost","单独调节按钮磨砂");
                    require(!local.isEnabled()&&local.getProgress()==60,"removing local frost did not re-inherit");
                    click(activity,"Reset this material","恢复当前材质");
                }
            });
            String lightingReport=lighting(a,go);
            go(a,go,6);
            main(()->{
                View v=first(activity.findViewById(android.R.id.content),w->w instanceof android.widget.SeekBar &&
                    ("Slide to confirm".contentEquals(w.getContentDescription()==null?"":w.getContentDescription())||
                     "滑动确认".contentEquals(w.getContentDescription()==null?"":w.getContentDescription())));
                require(v!=null && v.getWidth()>0,"slide control is not laid out");
                drag(v,.36f,true);
                require(!label(activity,"Confirmed by dragging.","已通过拖动确认。"),"early release confirmed");
                drag(v,.98f,false);
                require(!label(activity,"Confirmed by dragging.","已通过拖动确认。"),"tap confirmed");
                drag(v,.98f,true);
                require(label(activity,"Confirmed by dragging.","已通过拖动确认。"),"full slide did not confirm");
                click(activity,"Reset confirmation","重置确认");
                require(!label(activity,"Confirmed by dragging.","已通过拖动确认。"),"reset did not clear state");
            });
            go(a,go,17);
            main(()->{
                ArrayList<TextView> labels=new ArrayList<>();collect(activity.findViewById(android.R.id.content),labels);
                for(TextView t:labels)if(t instanceof EditText){
                    EditText edit=(EditText)t;
                    edit.setText("图库");
                    edit.setText("slider");
                    return;
                }
                throw new AssertionError("search field missing");
            });
            main(()->{
                ArrayList<TextView> labels=new ArrayList<>();collect(activity.findViewById(android.R.id.content),labels);
                require(labels.stream().anyMatch(t->"Search results".contentEquals(t.getText())||"搜索结果".contentEquals(t.getText())),
                        "live search did not render a results page");
                require(labels.stream().anyMatch(t->"Inputs".contentEquals(t.getText())||"表单输入".contentEquals(t.getText())),
                        "search failed to show Inputs");
            });
            visualRound(a,go);
            report.putString("stream","\nPASS pages=18, form/search, list/tree/calendar, chart/material, slide-confirm\n"+seen+"\n"+lightingReport+"\n");
            a.finish();
            finish(Activity.RESULT_OK,report);
        } catch(Throwable error) {
            if(a!=null)a.finish();
            report.putString("stream","\nFAIL: "+android.util.Log.getStackTraceString(error));
            finish(Activity.RESULT_CANCELED,report);
        }
    }
}
