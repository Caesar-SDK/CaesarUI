package dev.caesarui.gallery;

import android.animation.ObjectAnimator;
import android.app.Activity;
import android.app.AlertDialog;
import android.app.Dialog;
import android.graphics.drawable.ColorDrawable;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.res.Configuration;
import android.graphics.*;
import android.graphics.drawable.Drawable;
import android.os.Build;
import android.os.Bundle;
import android.os.SystemClock;
import android.provider.OpenableColumns;
import android.view.*;
import android.view.accessibility.AccessibilityNodeInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.*;
import android.text.TextWatcher;
import android.text.Editable;
import java.util.Locale;

public final class MainActivity extends Activity {
    private static final String[] IDS={"home","foundations","basic","inputs","navigation","layout","feedback","data",
        "motion","material","charts","theme","templates","performance","accessibility","dpi","desktop","playground"};
    private static final String[] EN={"Overview","Foundations","Basic controls","Inputs","Navigation","Layout","Feedback",
        "Data display","Motion lab","Material lab","Charts","Theme editor","Templates","Performance","Accessibility",
        "Display and DPI","System tools","Playground"};
    private static final String[] ZH={"总览","设计基础","基础控件","表单输入","导航","布局","提示与反馈","数据展示",
        "动效实验室","材质实验室","图表","主题编辑","页面模板","性能测试","无障碍","显示与缩放","系统工具","交互试验场"};
    private static final String[] DESC_EN={"Browse the component library","Color, type and spacing","Buttons and controls",
        "Edit text with your own keyboard","Menus, tabs and links","Cards and sections","Dialogs and progress",
        "Search, sort and select real sample data","Preview easing and spring motion","See translucent surfaces up close",
        "Explore the numbers","Make the gallery yours","Try working example screens","Measure local UI performance",
        "Contrast, touch and focus","Inspect physical and logical pixels","Use Android’s file picker","Mix and test controls"};
    private static final String[] DESC_ZH={"按分类浏览和试用控件","比较配色、字体与间距","试用常见按钮与开关",
        "用手机输入法编辑表单","试用菜单、标签页和链接","查看卡片和分组布局","操作对话框与进度",
        "搜索、排序并选中示例数据","比较缓动和弹簧","对比透明和玻璃材质","交互查看数据",
        "调整外观、强调色和动效","体验可操作的示例页面","测量本机界面性能","检查对比度、触摸和焦点",
        "检查逻辑尺寸和实际像素","打开安卓系统文件选择器","组合控件，边改边看"};
    private static final String[] ICON={"◈","◉","⊞","⌨","↗","▤","◎","▦","↝","◇","▥","✧","⊞","◴","◉","⌗","▱","▰"};
    private static final int[] GROUP={0,0,1,1,1,1,1,1,2,2,2,2,2,3,3,3,3,3};
    private static final int[] COLORS={0xffa873f5,0xff28a9da,0xff15ad98,0xfff47c69};
    private SharedPreferences pref;
    private Kit k;
    private LinearLayout root, area, sidebar;
    private ScrollView scroll;
    private EditText search;
    private TextView title;
    private int current;
    private int appearance, language, accent;
    private boolean reduced, wide, gridWide, clearSearch;
    private String pickedFile;
    private final boolean[] favorites=new boolean[IDS.length];
    private final String[] favoriteKeys=IDS;
    private ObjectAnimator motionAnim;
    private Dialog catalogDialog;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        pref=getSharedPreferences("gallery",MODE_PRIVATE);
        appearance=pref.getInt("appearance",2);
        language=pref.getInt("language",0);
        accent=pref.getInt("accent",0);
        reduced=pref.getBoolean("reduced",false);
        for(int i=0;i<favorites.length;i++) favorites[i]=pref.getBoolean("favorite."+favoriteKeys[i],false);
        current=Math.max(0,Math.min(IDS.length-1,state==null?0:state.getInt("current")));
        pickedFile=state==null?null:state.getString("file");
        rebuild();
    }
    @Override protected void onSaveInstanceState(Bundle state) {
        state.putInt("current",current); state.putString("file",pickedFile); super.onSaveInstanceState(state);
    }
    @Override protected void onDestroy() {
        if(motionAnim!=null)motionAnim.cancel();
        if(catalogDialog!=null)catalogDialog.dismiss();
        super.onDestroy();
    }

    private void save() {
        pref.edit().putInt("appearance",appearance).putInt("language",language)
            .putInt("accent",accent).putBoolean("reduced",reduced).apply();
    }
    private String tr(String en,String zh){return k.tr(en,zh);}
    private String name(int index){return k.zh?ZH[index]:EN[index];}
    private String desc(int index){return k.zh?DESC_ZH[index]:DESC_EN[index];}
    private String group(int i) {
        return k.zh ? new String[]{"开始","组件","实验室","工具"}[i] :
                      new String[]{"Start","Components","Studio","Tools"}[i];
    }
    private int dp(float v){return k.dp(v);}
    private void rebuild() {
        if(catalogDialog!=null)catalogDialog.dismiss();
        if(motionAnim!=null) motionAnim.cancel();
        Configuration cfg=getResources().getConfiguration();
        boolean zh=language==1||(language==0&&"zh".equals(cfg.getLocales().get(0).getLanguage()));
        boolean night=(cfg.uiMode & Configuration.UI_MODE_NIGHT_MASK)==Configuration.UI_MODE_NIGHT_YES;
        int mode=appearance==3?2:appearance==1?1:appearance==0?0:night?0:1;
        boolean still=reduced||(Build.VERSION.SDK_INT>=26&&!android.animation.ValueAnimator.areAnimatorsEnabled());
        k=new Kit(this,zh,mode,COLORS[Math.floorMod(accent,COLORS.length)],still);
        wide=cfg.screenWidthDp>=720;
        gridWide=cfg.screenWidthDp>=580;
        root=k.column(); root.setBackground(k.scene.attach(root)); root.setFocusableInTouchMode(true);
        if(Build.VERSION.SDK_INT>=30) {
            getWindow().setDecorFitsSystemWindows(false);
            getWindow().setStatusBarColor(Color.TRANSPARENT);
            getWindow().setNavigationBarColor(Color.TRANSPARENT);
            root.setOnApplyWindowInsetsListener((v,insets)->{
                android.graphics.Insets b=insets.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
                int ime=insets.getInsets(WindowInsets.Type.ime()).bottom;
                v.setPadding(b.left,b.top,b.right,Math.max(ime,b.bottom));
                return insets;
            });
        } else {
            getWindow().setStatusBarColor(k.bg); getWindow().setNavigationBarColor(k.bg);
            getWindow().getDecorView().setSystemUiVisibility(mode==1?
                View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR|View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR:0);
        }
        final int gutter=wide?24:16;
        LinearLayout mast=k.column();
        mast.setPadding(dp(gutter),dp(5),dp(gutter),dp(10));
        LinearLayout head=k.row(); head.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout identity=k.row();
        identity.setFocusable(true);
        identity.setContentDescription(tr("CaesarUI, go to overview","CaesarUI，回到总览"));
        identity.setOnClickListener(v->go(0));
        BrandGlyph glyph=new BrandGlyph(0);
        identity.addView(glyph,new LinearLayout.LayoutParams(dp(31),dp(31)));
        TextView mark=k.text("CaesarUI",20,k.text);
        mark.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));mark.setIncludeFontPadding(false);
        mark.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        LinearLayout.LayoutParams nameParams=new LinearLayout.LayoutParams(-2,-2);
        nameParams.leftMargin=dp(7);identity.addView(mark,nameParams);
        head.addView(identity,new LinearLayout.LayoutParams(wide?-2:0,dp(48),wide?0:1));
        search=k.input(tr("Search the gallery","搜索展厅"),false);
        search.setSingleLine(true);
        search.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_SEARCH);
        search.setMinHeight(dp(46));
        search.setPadding(dp(14),dp(5),dp(14),dp(5));
        if(wide){
            LinearLayout.LayoutParams field=new LinearLayout.LayoutParams(0,-2,1);
            field.leftMargin=dp(22);field.rightMargin=dp(16);head.addView(search,field);
        }
        FrameLayout theme=iconAction(1,tr("Theme and language","主题与语言"),()->go(index("theme")));
        head.addView(theme,new LinearLayout.LayoutParams(dp(48),dp(48)));
        TextView catalog=k.button(tr("Browse","目录"),this::catalog);
        LinearLayout.LayoutParams cat=new LinearLayout.LayoutParams(-2,dp(48));cat.leftMargin=dp(6);
        head.addView(catalog,cat);
        mast.addView(head);
        if(!wide){
            LinearLayout.LayoutParams field=new LinearLayout.LayoutParams(-1,-2); field.topMargin=dp(4);
            mast.addView(search,field);
        }
        root.addView(mast,new LinearLayout.LayoutParams(-1,-2));
        View divider=new View(this);divider.setBackgroundColor(GlassScene.alpha(k.border,k.mode==2?255:105));
        root.addView(divider,new LinearLayout.LayoutParams(-1,Math.max(1,dp(0.5f))));

        LinearLayout workspace=k.row();
        if(wide) {
            ScrollView rail=new ScrollView(this);
            sidebar=k.column();sidebar.setPadding(dp(12),dp(10),dp(12),dp(16));rail.addView(sidebar);
            rail.setVerticalScrollBarEnabled(false);
            workspace.addView(rail,new LinearLayout.LayoutParams(dp(196),-1));
            View rule=new View(this);rule.setBackgroundColor(k.border);
            workspace.addView(rule,new LinearLayout.LayoutParams(Math.max(1,dp(.5f)),-1));
        } else sidebar=null;
        scroll=new ScrollView(this); scroll.setFillViewport(true); scroll.setClipToPadding(false);
        area=k.column();area.setPadding(dp(gutter),dp(18),dp(gutter),dp(32));
        scroll.addView(area,new ScrollView.LayoutParams(-1,-2));
        workspace.addView(scroll,new LinearLayout.LayoutParams(0,-1,1));
        root.addView(workspace,new LinearLayout.LayoutParams(-1,0,1));
        setContentView(root); root.requestFocus();
        final View attachedRoot=root;
        attachedRoot.post(()->{
            if(root!=attachedRoot || !attachedRoot.isAttachedToWindow()) return;
            if(Build.VERSION.SDK_INT>=30) {
                WindowInsetsController ic=attachedRoot.getWindowInsetsController();
                if(ic!=null) {
                    int flags=WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS|WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS;
                    ic.setSystemBarsAppearance(mode==1?flags:0,flags);
                }
            }
            attachedRoot.requestApplyInsets();
        });
        search.addTextChangedListener(new TextWatcher(){
            public void beforeTextChanged(CharSequence s,int start,int count,int after){}
            public void onTextChanged(CharSequence s,int start,int before,int count){
                if(!clearSearch) { if(s.length()==0) page(); else results(s.toString()); }
            }
            public void afterTextChanged(Editable s){}
        });
        search.setOnEditorActionListener((view,action,event)->{
            if(action==android.view.inputmethod.EditorInfo.IME_ACTION_SEARCH){hideKeyboard();return true;}
            return false;
        });
        page();
    }
    private FrameLayout iconAction(int kind,String label,Runnable press){
        FrameLayout touch=new FrameLayout(this);
        touch.setFocusable(true);touch.setContentDescription(label);
        touch.setOnClickListener(v->press.run());
        BrandGlyph icon=new BrandGlyph(kind);
        icon.setBackground(k.interactive(12,k.field));
        FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(dp(36),dp(36),Gravity.CENTER);
        touch.addView(icon,lp);return touch;
    }
    private final class BrandGlyph extends View {
        final int icon;
        final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        final RectF oval=new RectF();
        BrandGlyph(int kind){super(MainActivity.this);icon=kind;setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO);}
        @Override protected void onDraw(Canvas c){
            float x=getWidth()*.5f,y=getHeight()*.5f;
            float f=Math.min(getWidth(),getHeight())/32f;
            p.setStyle(Paint.Style.STROKE);p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeWidth(f*1.65f);
            if(icon==0){
                for(int i=0;i<3;i++){float r=f*(13-3.6f*i);p.setColor(Kit.mix(k.accent,k.text,i*.20));
                    oval.set(x-r,y-r,x+r,y+r);c.drawArc(oval,28+12*i,302-18*i,false,p);}
            } else if(icon==1){
                p.setColor(k.text);
                if(k.mode==1){
                    c.drawCircle(x,y,f*4,p);
                    for(int i=0;i<8;i++){double a=i*Math.PI/4;float dx=(float)Math.cos(a),dy=(float)Math.sin(a);
                        c.drawLine(x+dx*6.4f*f,y+dy*6.4f*f,x+dx*8.5f*f,y+dy*8.5f*f,p);}
                }else {
                    oval.set(x-7*f,y-7*f,x+7*f,y+7*f);c.drawArc(oval,37,233,false,p);
                    oval.set(x-1*f,y-9.2f*f,x+11*f,y+3f*f);c.drawArc(oval,55,142,false,p);
                }
            } else {p.setColor(k.text);c.drawLine(x-5*f,y-5*f,x+5*f,y+5*f,p);c.drawLine(x-5*f,y+5*f,x+5*f,y-5*f,p);}
        }
    }
    private int index(String id){for(int i=0;i<IDS.length;i++)if(IDS[i].equals(id))return i;return 0;}
    private void hideKeyboard() {
        ((InputMethodManager)getSystemService(Context.INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(search.getWindowToken(),0);
        search.clearFocus();
    }
    private void go(int page){
        hideKeyboard();clearSearch=true;search.setText("");clearSearch=false;
        boolean changed=current!=page;
        current=page;page();
        if(changed && !k.reduced){
            area.setAlpha(.84f);
            area.animate().alpha(1f).setDuration(145)
                .setInterpolator(new android.view.animation.DecelerateInterpolator()).start();
        }
    }
    @Override public void onBackPressed(){
        if(search.length()>0){go(current);return;}
        if(current!=0){go(0);return;}
        super.onBackPressed();
    }
    private AlertDialog themedDialog(AlertDialog.Builder builder) {
        AlertDialog d=builder.create();
        d.setOnShowListener(v->{
            if(d.getWindow()!=null) d.getWindow().setBackgroundDrawable(k.panel(20,k.surface));
            if(d.getButton(AlertDialog.BUTTON_NEGATIVE)!=null) d.getButton(AlertDialog.BUTTON_NEGATIVE).setTextColor(k.accent);
        });
        d.show();return d;
    }
    private void catalog() {
        if(catalogDialog!=null && catalogDialog.isShowing())return;
        hideKeyboard();
        Dialog dialog=new Dialog(this,k.mode==1?android.R.style.Theme_Material_Light_Dialog_NoActionBar:
            android.R.style.Theme_Material_Dialog_NoActionBar);
        catalogDialog=dialog;
        dialog.setOnDismissListener(d->{if(catalogDialog==dialog)catalogDialog=null;});
        dialog.setCancelable(true);
        dialog.setCanceledOnTouchOutside(true);
        dialog.setOnKeyListener((d,key,event)->{
            if(key!=KeyEvent.KEYCODE_BACK)return false;
            if(event.getAction()==KeyEvent.ACTION_UP)dialog.dismiss();
            return true;
        });
        LinearLayout sheet=k.column();
        sheet.setBackground(k.panel(24,k.surface));
        sheet.setPadding(dp(16),dp(10),dp(16),dp(12));
        LinearLayout heading=k.row();
        TextView caption=k.text(tr("Component gallery","组件目录"),21,k.text);
        caption.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
        if(Build.VERSION.SDK_INT>=28) caption.setAccessibilityHeading(true);
        heading.addView(caption,new LinearLayout.LayoutParams(0,dp(48),1));
        heading.addView(iconAction(2,tr("Close","关闭"),dialog::dismiss),new LinearLayout.LayoutParams(dp(48),dp(48)));
        sheet.addView(heading);
        ScrollView list=new ScrollView(this);list.setVerticalScrollBarEnabled(false);
        LinearLayout entries=k.column();entries.setPadding(0,dp(4),0,dp(8));list.addView(entries);
        int g=-1;
        for(int i=0;i<IDS.length;i++){
            if(g!=GROUP[i]){
                g=GROUP[i];TextView groupLabel=k.text(group(g),12,k.muted);
                groupLabel.setPadding(dp(10),dp(12),0,dp(4));k.add(entries,groupLabel,0);
            }
            final int j=i;TextView row=k.button(name(i),()->{dialog.dismiss();go(j);});
            row.setGravity(Gravity.START|Gravity.CENTER_VERTICAL);
            row.setPadding(dp(13),0,dp(13),0);
            row.setMinHeight(dp(48));
            Drawable fill=current==i?k.panel(11,k.field):new ColorDrawable(Color.TRANSPARENT);
            android.graphics.drawable.GradientDrawable mask=new android.graphics.drawable.GradientDrawable();
            mask.setCornerRadius(dp(11));mask.setColor(Color.WHITE);
            row.setBackground(new android.graphics.drawable.RippleDrawable(
                android.content.res.ColorStateList.valueOf(GlassScene.alpha(k.accent,37)),fill,mask));
            row.setSelected(current==i);
            row.setTextColor(current==i?k.accentInk:k.text);
            k.add(entries,row,3);
        }
        sheet.addView(list,new LinearLayout.LayoutParams(-1,0,1));
        dialog.setContentView(sheet); dialog.show();
        android.view.Window w=dialog.getWindow();
        if(w!=null){
            Configuration cfg=getResources().getConfiguration();
            w.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
            w.addFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
            WindowManager.LayoutParams lp=w.getAttributes();
            lp.dimAmount=k.mode==2?.66f:.42f;lp.gravity=Gravity.BOTTOM|Gravity.CENTER_HORIZONTAL;
            lp.width=dp(Math.max(1,Math.min(520,cfg.screenWidthDp-24)));
            lp.height=dp(Math.max(1,Math.min(660,Math.round(cfg.screenHeightDp*.82f))));
            lp.y=dp(8);w.setAttributes(lp);
        }
        if(!k.reduced){
            sheet.setAlpha(.88f);sheet.setTranslationY(dp(8));
            sheet.animate().alpha(1).translationY(0).setDuration(170)
                .setInterpolator(new android.view.animation.DecelerateInterpolator()).start();
        }
    }
    private void nav() {
        if(sidebar==null)return;
        sidebar.removeAllViews();
        int g=-1;
        for(int i=0;i<IDS.length;i++){
            if(g!=GROUP[i]){g=GROUP[i];TextView label=k.text(group(g),12,k.muted); label.setPadding(dp(9),dp(8),0,dp(3));k.add(sidebar,label,2);}
            final int j=i;TextView tab=k.button(name(i),()->go(j),current==i);
            tab.setSelected(current==i);tab.setGravity(Gravity.CENTER);k.add(sidebar,tab,4);
        }
    }
    private void startPage() {
        if(motionAnim!=null){motionAnim.cancel();motionAnim=null;}
        area.animate().cancel();area.setAlpha(1f);
        area.removeAllViews(); scroll.scrollTo(0,0);
    }
    private void header(String titleText,String note,boolean favorite) {
        LinearLayout bar=k.row();bar.setGravity(Gravity.CENTER_VERTICAL);
        title=k.text(titleText,27,k.text);title.setTypeface(null,android.graphics.Typeface.BOLD);
        if(Build.VERSION.SDK_INT>=28)title.setAccessibilityHeading(true);
        bar.addView(title,new LinearLayout.LayoutParams(0,-2,1));
        if(favorite) {
            final int i=current;
            TextView star=k.button(favorites[i]?"★":"☆",()->{
                favorites[i]=!favorites[i];pref.edit().putBoolean("favorite."+favoriteKeys[i],favorites[i]).apply();page();
            });
            star.setContentDescription(favorites[i]?tr("Remove from favorites","取消收藏"):tr("Add to favorites","添加收藏"));
            bar.addView(star,new LinearLayout.LayoutParams(dp(48),dp(48)));
        }
        k.add(area,bar,0);
        TextView subtitle=k.text(note,14,k.muted);
        k.add(area,subtitle,6);
    }
    private void page(){
        nav();startPage();
        header(name(current),desc(current),current!=0);
        String id=IDS[current];
        if("home".equals(id)){home();return;}
        if(ControlPages.render(id,k,area))return;
        if(DataPages.render(id,k,area)){StudioPages.append(id,k,area);return;}
        switch(id) {
            case "theme": theme(); break;
            case "foundations": foundations(); break;
            case "motion": motion(); break;
            case "material": material(); break;
            case "dpi": density(); break;
            case "desktop": systemTools(); break;
            case "playground": playground(); break;
            default: break;
        }
    }
    private void results(String raw){
        startPage();
        String q=raw.trim().toLowerCase(Locale.ROOT);
        header(tr("Search results","搜索结果"),tr("Try ‘slider’, ‘table’ or ‘theme’.","可以搜「滑块」「表格」或「主题」。"),false);
        int hits=0;
        for(int i=0;i<IDS.length;i++){
            String extra=i==3?" slider form keyboard password 滑块 输入法 密码 ":i==7?" table list 表格 列表 ":"";
            if((EN[i]+" "+ZH[i]+" "+DESC_EN[i]+" "+DESC_ZH[i]+" "+IDS[i]+extra).toLowerCase(Locale.ROOT).contains(q)){
                k.add(area,tile(i));hits++;
            }
        }
        if(hits==0) k.add(area,k.text(tr("No matching pages","没找到匹配的页面"),15,k.muted));
    }
    private View tile(int id) {
        LinearLayout row=k.card(null);
        row.setOrientation(LinearLayout.HORIZONTAL);row.setGravity(Gravity.CENTER_VERTICAL);
        row.setBackground(k.scene.panel(row,17,true));
        row.setPadding(dp(10),dp(9),dp(10),dp(9));
        TextView symbol=k.text(ICON[id],19,k.accent);symbol.setGravity(Gravity.CENTER);
        symbol.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        row.addView(symbol,new LinearLayout.LayoutParams(dp(38),dp(46)));
        LinearLayout words=k.column();words.addView(k.text(name(id),16,k.text));
        TextView detail=k.text(desc(id),12,k.muted);words.addView(detail);
        LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(0,-2,1);p.leftMargin=dp(6);
        row.addView(words,p);
        TextView arrow=k.text("›",22,k.muted);arrow.setPadding(dp(6),0,0,0);row.addView(arrow);
        arrow.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        row.setOnClickListener(v->go(id));row.setFocusable(true);
        row.setContentDescription(name(id)+". "+desc(id));
        return row;
    }
    private void home(){
        FrameLayout hero=new FrameLayout(this);
        GlassPreview graphic=new GlassPreview(this,false);
        graphic.position(.78f);
        hero.addView(graphic,new FrameLayout.LayoutParams(-1,-1));
        LinearLayout heroInfo=k.column();
        int screen=getResources().getConfiguration().screenWidthDp;
        int artSpace=Math.max(74,Math.min(270,(int)(screen*.32f)));
        heroInfo.setPadding(dp(18),dp(16),dp(artSpace),dp(15));
        heroInfo.setGravity(Gravity.CENTER_VERTICAL);
        TextView badge=k.text("CAESARUI   /   ANDROID",11,0xffd2ddff);badge.setLetterSpacing(.11f);
        TextView big=k.text(tr("Liquid Glass","液态玻璃"),27,Color.WHITE);big.setTypeface(null,Typeface.BOLD);
        TextView intro=k.text(tr("A component gallery built for touch","为触摸操作设计的原生组件展厅"),13,0xffd5def7);
        k.add(heroInfo,badge,0);k.add(heroInfo,big,4);k.add(heroInfo,intro,3);
        TextView explore=k.button(tr("Explore materials ›","探索材质 ›"),()->go(index("material")),true);
        LinearLayout.LayoutParams cta=new LinearLayout.LayoutParams(-2,-2);explore.setLayoutParams(cta);k.add(heroInfo,explore,10);
        FrameLayout.LayoutParams copy=new FrameLayout.LayoutParams(-1,-1,Gravity.START);
        hero.addView(heroInfo,copy);
        hero.setLayoutParams(new LinearLayout.LayoutParams(-1,dp((gridWide?204:198)*Math.max(1f,getResources().getConfiguration().fontScale))));
        k.add(area,hero,16);
        livePreviews();
        boolean starred=false;for(int i=1;i<favorites.length;i++)starred|=favorites[i];
        if(starred){
            k.add(area,k.text(tr("Favorites","收藏"),19,k.text),20);
            for(int i=1;i<favorites.length;i++)if(favorites[i])k.add(area,tile(i),6);
        }
        for(int i=1;i<=3;i++){
            k.add(area,k.text(group(i),19,k.text),20);
            LinearLayout pair=null;int count=0;
            for(int j=1;j<IDS.length;j++)if(GROUP[j]==i) {
                if(!gridWide){k.add(area,tile(j),7);continue;}
                if(count%2==0){pair=k.row();k.add(area,pair,7);}
                LinearLayout.LayoutParams params=new LinearLayout.LayoutParams(0,-1,1);
                if(count%2!=0)params.leftMargin=dp(8);
                pair.addView(tile(j),params);count++;
            }
            if(gridWide&&count%2!=0&&pair!=null)pair.addView(new Space(this),new LinearLayout.LayoutParams(0,1,1));
        }
        k.add(area,k.button(tr("Design foundations","设计基础"),()->go(1)),12);
    }
    private void livePreviews(){
        k.add(area,k.text(tr("Try the controls","交互组件"),20,k.text),17);
        Configuration cfg=getResources().getConfiguration();
        final int columns=cfg.fontScale>1.25f?1:wide?3:(gridWide||cfg.screenWidthDp>=410)?2:1;
        LinearLayout line=null;
        String[] names={tr("Button","按钮"),tr("Segmented","分段选择"),tr("Switch","开关"),
            tr("Slider","滑块"),tr("Select","下拉选择"),tr("Slide to confirm","滑动确认")};
        int[] destinations={2,4,3,3,3,6};
        for(int i=0;i<names.length;i++){
            final int j=i;
            if(i%columns==0){line=k.row();line.setGravity(Gravity.TOP);k.add(area,line,9);}
            LinearLayout panel=k.card(null);
            panel.setMinimumHeight(dp(122));
            LinearLayout stage=k.column();stage.setGravity(Gravity.CENTER);
            stage.setMinimumHeight(dp(62));
            switch(i){
                case 0: stage.addView(k.button(tr("Try it","立即体验"),()->k.notice(tr("Button pressed","已点按按钮")),true),
                    new LinearLayout.LayoutParams(-2,-2));break;
                case 1: stage.addView(k.segmented(new String[]{tr("D","日"),tr("W","周"),tr("M","月")},1,x->{}),new LinearLayout.LayoutParams(-1,-2));break;
                case 2:
                    LinearLayout toggles=k.row();toggles.setGravity(Gravity.CENTER);
                    for(int toggle=0;toggle<2;toggle++){
                        Switch change=new Switch(this);change.setContentDescription(toggle==0?tr("First switch","第一个开关"):
                            tr("Second switch","第二个开关"));change.setChecked(toggle==0);
                        change.setMinHeight(dp(48));
                        android.content.res.ColorStateList thumb=new android.content.res.ColorStateList(
                            new int[][]{new int[]{android.R.attr.state_checked},new int[0]},new int[]{0xfff9fbff,k.border});
                        android.content.res.ColorStateList track=new android.content.res.ColorStateList(
                            new int[][]{new int[]{android.R.attr.state_checked},new int[0]},new int[]{k.accent,Kit.mix(k.field,k.border,.65)});
                        change.setThumbTintList(thumb);change.setTrackTintList(track);
                        LinearLayout.LayoutParams toggleParams=new LinearLayout.LayoutParams(-2,dp(48));
                        if(toggle!=0)toggleParams.leftMargin=dp(14);
                        toggles.addView(change,toggleParams);
                    }
                    stage.addView(toggles,new LinearLayout.LayoutParams(-1,-2));break;
                case 3:
                    stage.addView(k.slider(names[i],100,64,x->{}),new LinearLayout.LayoutParams(-1,-2));break;
                case 4:
                    final String[] scenes={tr("Northern lights","北极光"),tr("Golden hour","日落时分"),tr("Midnight","午夜")};
                    final TextView selection=k.button(scenes[0]+"  ▾",()->{});
                    selection.setOnClickListener(v->themedDialog(new AlertDialog.Builder(this,k.mode==1?
                        android.R.style.Theme_Material_Light_Dialog_Alert:android.R.style.Theme_Material_Dialog_Alert)
                        .setTitle(names[j]).setItems(scenes,(d,pick)->selection.setText(scenes[pick]+"  ▾"))));
                    stage.addView(selection,new LinearLayout.LayoutParams(-1,-2));break;
                default:
                    FrameLayout rail=new FrameLayout(this);
                    TextView guide=k.text(tr("Slide to send","滑动发送"),13,k.muted);
                    guide.setGravity(Gravity.CENTER);
                    guide.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
                    final SlideConfirm[] slider={null};
                    slider[0]=new SlideConfirm(k,names[i],()->{
                        guide.setText(tr("Sent","已发送"));
                        guide.postDelayed(()->{if(guide.isAttachedToWindow()){
                            slider[0].reset();guide.setText(tr("Slide to send","滑动发送"));
                        }},900);
                    });
                    FrameLayout.LayoutParams track=new FrameLayout.LayoutParams(-1,dp(48),Gravity.CENTER);
                    rail.addView(slider[0].view(),track);
                    FrameLayout.LayoutParams text=new FrameLayout.LayoutParams(-2,-2,Gravity.CENTER);
                    guide.setTranslationY(dp(-12)); rail.addView(guide,text);
                    stage.addView(rail,new LinearLayout.LayoutParams(-1,dp(57)));
                    break;
            }
            k.add(panel,stage,0);
            TextView entry=k.text(names[i]+"  ↗",14,k.text);
            entry.setMinHeight(dp(42));entry.setGravity(Gravity.CENTER_VERTICAL);
            entry.setFocusable(true);entry.setOnClickListener(v->go(destinations[j]));
            k.add(panel,entry,5);
            LinearLayout.LayoutParams param=new LinearLayout.LayoutParams(0,-2,1);
            if(i%columns!=0)param.leftMargin=dp(8);
            line.addView(panel,param);
        }
    }
    private void theme(){
        LinearLayout card=k.card(tr("Appearance","外观"));
        String[] appearances={tr("Dark","深色"),tr("Light","浅色"),tr("System","系统"),tr("High contrast","高对比")};
        k.add(card,k.segmented(appearances,appearance,i->{appearance=i;save();rebuild();}),8);
        k.add(card,k.text(tr("Accent color","强调色"),15,k.text),14);
        k.add(card,k.segmented(new String[]{tr("Iris","鸢尾"),tr("Sky","晴空"),tr("Sea","深海"),tr("Sunset","日落")},
            Math.floorMod(accent,COLORS.length),i->{accent=i;save();rebuild();}),8);
        k.add(card,k.text(tr("Language","语言"),15,k.text),14);
        k.add(card,k.segmented(new String[]{tr("System","跟随系统"),"简体中文","English"},
            Math.max(0,Math.min(2,language)),i->{language=i;save();rebuild();}),8);
        Switch motion=new Switch(this);motion.setText(tr("Reduce motion","减少动效"));motion.setTextColor(k.text);
        motion.setChecked(reduced);motion.setMinHeight(dp(48));
        motion.setOnCheckedChangeListener((v,checked)->{reduced=checked;save();rebuild();});k.add(card,motion,10);
        k.add(area,card,14);
    }
    private void foundations(){
        LinearLayout card=k.card(tr("Color roles","配色角色"));
        String[] labels={tr("Background","背景"),tr("Surface","卡片"),tr("Control","控件"),tr("Accent","强调"),tr("Text","正文")};
        int[] values={k.bg,k.surface,k.field,k.accent,k.text};
        for(int i=0;i<values.length;i++){
            LinearLayout row=k.row();row.setGravity(Gravity.CENTER_VERTICAL);
            View swatch=new View(this);swatch.setBackground(k.panel(11,values[i]));
            row.addView(swatch,new LinearLayout.LayoutParams(dp(36),dp(36)));
            TextView v=k.text(labels[i]+"  "+String.format(Locale.ROOT,"#%06X",values[i]&0xffffff),14,k.text);
            v.setPadding(dp(12),0,0,0);row.addView(v);k.add(card,row,8);
        }
        k.add(area,card,14);
        LinearLayout type=k.card(tr("Type scale","字体层级"));
        for(int size:new int[]{30,23,17,14,12}) k.add(type,k.text(size+" sp  "+tr("Reading test","阅读示例"),size,k.text));
        k.add(area,type,12);
    }
    private void motion(){
        LinearLayout card=k.card(tr("Same action, different motion","同一个动作，不同的节奏"));
        FrameLayout track=new FrameLayout(this);track.setBackground(k.panel(22,k.field));
        View token=new View(this);token.setBackground(k.panel(13,k.accent));
        FrameLayout.LayoutParams knob=new FrameLayout.LayoutParams(dp(37),dp(37),Gravity.CENTER_VERTICAL|Gravity.START);
        knob.leftMargin=dp(8);track.addView(token,knob);
        card.addView(track,new LinearLayout.LayoutParams(-1,dp(58)));
        int[] choice={0};boolean[] last={false};
        k.add(card,k.segmented(new String[]{tr("Smooth","缓动"),tr("Spring","弹簧")},0,i->choice[0]=i),10);
        k.add(card,k.button(tr("Play / reverse","播放 / 反向"),()->{
            last[0]=!last[0];float x=last[0]?Math.max(0,track.getWidth()-token.getWidth()-dp(16)):0;
            if(motionAnim!=null)motionAnim.cancel();
            if(k.reduced){token.setTranslationX(x);return;}
            motionAnim=ObjectAnimator.ofFloat(token,"translationX",x).setDuration(choice[0]==0?260:430);
            motionAnim.setInterpolator(choice[0]==0?new android.view.animation.DecelerateInterpolator():
                    new android.view.animation.OvershootInterpolator(.9f));motionAnim.start();
        },true),10);
        k.add(area,card,14);
    }
    private final class GlassPreview extends View {
        private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        private final boolean interactive;
        private float position=.65f;
        private Bitmap scene;
        private BitmapShader glass;
        private BitmapShader source;
        private Shader gpuLens;
        private float refraction=.68f, frost=.32f, rim=.67f;
        private int material=3;
        private int dragPointer=-1;
        private float downX,downY;
        private boolean dragging;
        private java.util.function.IntConsumer onDrag;
        private final GlassLight lighting=new GlassLight();
        private final Matrix optics=new Matrix();
        private final RectF bounds=new RectF();
        private final Path clip=new Path();
        private final RectF lensRect=new RectF();
        private final RectF lensShadow=new RectF();
        private final RectF buttonSample=new RectF();
        private Shader gpuButton;
        private float coverage=.10f;
        private float buttonFrost=Float.NaN;
        void overrideButtonFrost(float value){buttonFrost=value;invalidate();}
        void preset(int id,float bend,float blur,float highlight,float coating) {
            material=id;refraction=bend;frost=blur;rim=highlight;coverage=coating;invalidate();
        }
        GlassPreview(Context c,boolean interactive) {
            super(c);this.interactive=interactive;
            if(interactive){setFocusable(true);setClickable(true);setContentDescription(tr("Move glass lens","移动镜片"));}
            else setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO);
        }
        void position(float x){position=Math.max(0,Math.min(x,1));invalidate();}
        @Override public boolean onTouchEvent(MotionEvent e){
            if(!interactive)return super.onTouchEvent(e);
            final int action=e.getActionMasked();
            if(action==MotionEvent.ACTION_DOWN){
                dragPointer=e.getPointerId(0);downX=e.getX();downY=e.getY();
                dragging=lensRect.contains(downX,downY);
                if(dragging)getParent().requestDisallowInterceptTouchEvent(true);
            }
            lighting.observe(this,e,k.reduced);
            final int i=e.findPointerIndex(dragPointer);
            if(i>=0&&action==MotionEvent.ACTION_MOVE){
                final float dx=Math.abs(e.getX(i)-downX),dy=Math.abs(e.getY(i)-downY);
                if(!dragging&&dx>ViewConfiguration.get(MainActivity.this).getScaledTouchSlop()&&dx>dy*1.35f){
                    dragging=true;getParent().requestDisallowInterceptTouchEvent(true);
                }
                if(dragging){
                    final float clamp=Math.min(dp(87),getWidth()*.32f)+dp(8);
                    dragTo((e.getX(i)-clamp)/Math.max(1f,getWidth()-2*clamp));
                }
            }
            if(action==MotionEvent.ACTION_UP || action==MotionEvent.ACTION_CANCEL ||
               (action==MotionEvent.ACTION_POINTER_UP&&e.getPointerId(e.getActionIndex())==dragPointer)){
                boolean tap=action==MotionEvent.ACTION_UP&&!dragging&&
                    Math.hypot(e.getX()-downX,e.getY()-downY)<ViewConfiguration.get(MainActivity.this).getScaledTouchSlop();
                if(tap){
                    float clamp=Math.min(dp(87),getWidth()*.32f)+dp(8);
                    dragTo((e.getX()-clamp)/Math.max(1f,getWidth()-2*clamp));performClick();
                }
                dragPointer=-1;dragging=false;getParent().requestDisallowInterceptTouchEvent(false);
            }
            return true;
        }
        private void dragTo(float normalized){
            position(normalized);
            if(onDrag!=null)onDrag.accept(Math.round(position*100));
        }
        @Override public boolean onHoverEvent(MotionEvent e){
            if(interactive)lighting.hover(this,e,k.reduced);
            return super.onHoverEvent(e);
        }
        @Override public boolean onKeyDown(int key,KeyEvent ev){
            if(interactive&&(key==KeyEvent.KEYCODE_DPAD_LEFT||key==KeyEvent.KEYCODE_DPAD_RIGHT)){
                dragTo(position+(key==KeyEvent.KEYCODE_DPAD_LEFT?-.04f:.04f));return true;
            }
            return super.onKeyDown(key,ev);
        }
        @Override protected void onDetachedFromWindow(){
            lighting.detach();dragPointer=-1;super.onDetachedFromWindow();
        }
        @Override public boolean performClick(){super.performClick();return true;}
        @Override public void onInitializeAccessibilityNodeInfo(AccessibilityNodeInfo i){
            super.onInitializeAccessibilityNodeInfo(i);
            if(interactive)i.setRangeInfo(AccessibilityNodeInfo.RangeInfo.obtain(AccessibilityNodeInfo.RangeInfo.RANGE_TYPE_FLOAT,0,1,position));
        }
        @Override protected void onSizeChanged(int w,int h,int oldW,int oldH) {
            if(w<=0||h<=0)return;
            bounds.set(0,0,w,h);
            clip.reset();clip.addRoundRect(bounds,dp(16),dp(16),Path.Direction.CW);
            // Cache a bounded scene once per size. Dragging only transforms its shader.
            final float down=Math.min(1f,Math.min(1280f/w,640f/h));
            int bw=Math.max(1,Math.round(w*down)),bh=Math.max(1,Math.round(h*down));
            scene=Bitmap.createBitmap(bw,bh,Bitmap.Config.ARGB_8888);
            Canvas art=new Canvas(scene);
            art.scale(bw/(float)w,bh/(float)h);
            drawArt(art,w,h);
            glass=new BitmapShader(scene,Shader.TileMode.CLAMP,Shader.TileMode.CLAMP);
            source=new BitmapShader(scene,Shader.TileMode.CLAMP,Shader.TileMode.CLAMP);
            Matrix fit=new Matrix();fit.setScale(w/(float)bw,h/(float)bh);source.setLocalMatrix(fit);
            if(Build.VERSION.SDK_INT>=33){gpuLens=OpticalGlass.create(source);if(interactive)gpuButton=OpticalGlass.create(source);}
        }
        private void drawArt(Canvas c,float w,float h) {
            p.setStyle(Paint.Style.FILL);
            p.setShader(new LinearGradient(0,0,w*.34f,h,
                new int[]{0xff111a35,blend(0xff4b427c,k.accent,.36f),0xffe18e83,0xff232c52},
                new float[]{0,.44f,.69f,1},Shader.TileMode.CLAMP));
            c.drawRect(0,0,w,h,p);p.setShader(null);
            float sx=w*.72f,sy=h*.51f, sr=h*.13f;
            p.setShader(new RadialGradient(sx,sy,sr*2.9f,new int[]{0xaaffd7a8,0x30ffaf81,0x00ffaf81},null,Shader.TileMode.CLAMP));
            c.drawCircle(sx,sy,sr*2.9f,p);p.setShader(null);
            p.setColor(0xffffd9ad);c.drawCircle(sx,sy,sr,p);
            p.setColor(0x85ffffff);
            for(int i=0;i<55;i++){
                float x=((i*197)%653)*w/653f,y=((i*167)%313)*h*.45f/313f;
                c.drawCircle(x,y,i%8==0?dp(1.1f):Math.max(.8f,dp(.55f)),p);
            }
            Path hills=new Path();
            for(int layer=0;layer<5;layer++){
                final float shade=layer/4f;
                hills.reset();hills.moveTo(0,h);
                for(int i=0;i<=130;i++){
                    float u=i/130f;
                    float wave=(float)(Math.sin(u*13+layer*1.8)*.056+Math.cos(u*43+layer*2)*.026
                        +Math.sin(u*81+layer*12)*.011+Math.cos(u*173-layer*6)*.006);
                    float yy=h*(.58f+layer*.051f+wave);
                    hills.lineTo(u*w,yy);
                }
                hills.lineTo(w,h);hills.close();
                p.setShader(new LinearGradient(0,0,w,h*.86f,
                    blend(0xff393d6b,0xff121b32,shade),blend(0xff9679a0,0xff182138,shade),Shader.TileMode.CLAMP));
                c.drawPath(hills,p);p.setShader(null);
            }
            // Short irregular traces on the lake, cached with the landscape.
            final float shore=h*.865f;
            p.setShader(new LinearGradient(0,shore,0,h,0x7c19294d,0xd6101832,Shader.TileMode.CLAMP));
            c.drawRect(0,shore,w,h,p);p.setShader(null);
            for(int i=0;i<140;i++){
                final float dd=((i*213)%389)/389f;
                float yy=shore+(h-shore)*dd;
                float xx=((i*467)%853)/853f*w;
                float length=w*(.004f+dd*.015f)*(.55f+((i*31)%27)/27f);
                float warmth=1f-Math.min(1f,Math.abs(xx-sx)/Math.max(1,w*.15f));
                p.setColor(GlassScene.alpha(blend(0xff719ccc,0xffffceaa,warmth),(int)(12+58*warmth+27*dd)));
                c.drawRect(xx-length*.5f,yy,xx+length*.5f,yy+Math.max(.7f,dp(.5f)),p);
            }
            p.setColor(Color.WHITE);
        }
        @Override protected void onDraw(Canvas c){
            float w=getWidth(),h=getHeight();
            if(scene==null||glass==null) return;
            c.save();c.clipPath(clip);
            p.setStyle(Paint.Style.FILL);p.setFilterBitmap(true);p.setColor(Color.WHITE);
            c.drawBitmap(scene,null,bounds,p);
            float radius=Math.min(dp(49),Math.min(h*.37f,w*.32f));
            float halfW=interactive?Math.min(dp(87),w*.32f):radius;
            float halfH=interactive?Math.min(dp(44),h*.34f):radius;
            float corners=interactive?dp(19):radius;
            float x=halfW+dp(8)+position*Math.max(0,w-2*(halfW+dp(8))),y=h*.57f;
            final float lightX=w*.72f,lightY=h*.51f; // same anchor as drawArt() sun
            final float pointerX=lighting.amount>0?lighting.x:lightX;
            final float pointerY=lighting.amount>0?lighting.y:lightY;
            final boolean hardware=Build.VERSION.SDK_INT>=33 && gpuLens!=null && c.isHardwareAccelerated() && k.mode!=2;
            lensRect.set(x-halfW,y-halfH,x+halfW,y+halfH);
            lensShadow.set(lensRect);lensShadow.offset(dp(2),dp(5));
            p.setColor(0x44070a17);c.drawRoundRect(lensShadow,corners,corners,p);
            optics.setScale(w/scene.getWidth(),h/scene.getHeight());
            optics.postScale(1.29f,1.22f,x,y);
            optics.postTranslate(dp(2),-dp(1.5f));
            glass.setLocalMatrix(optics);
            p.setColor(Color.WHITE);
            if(k.mode==2 || material==0 || material==5) {
                p.setColor(k.surface); c.drawRoundRect(lensRect,corners,corners,p); p.setColor(Color.WHITE);
            } else if(hardware && Build.VERSION.SDK_INT>=33) {
                OpticalGlass.update(gpuLens,x,y,radius,halfW,halfH,corners,refraction,frost,rim,material,
                    lightX,lightY,pointerX,pointerY,lighting.amount,coverage,k.surface);
                p.setShader(gpuLens);c.drawRoundRect(lensRect,corners,corners,p);p.setShader(null);
            } else {
                p.setShader(material==3?glass:source);c.drawRoundRect(lensRect,corners,corners,p);p.setShader(null);
                p.setColor(GlassScene.alpha(k.surface,Math.round(255*coverage)));
                c.drawRoundRect(lensRect,corners,corners,p);
            }
            final float aimX=lightX-x,aimY=lightY-y;
            final float len=Math.max(1f,(float)Math.hypot(aimX,aimY));
            final float keyX=x+aimX/len*halfW*.77f,keyY=y+aimY/len*halfH*.77f;
            if((!hardware || material==0 || material==5) && k.mode!=2){
                p.setColor(Color.WHITE);
                p.setShader(new RadialGradient(keyX,keyY,radius*1.75f,
                    new int[]{GlassScene.alpha(0xffffff,Math.round(21+28*rim)),0x00ffffff},null,Shader.TileMode.CLAMP));
                c.drawRoundRect(lensRect,corners,corners,p);p.setShader(null);
                if(lighting.amount>0f){
                    p.setShader(new RadialGradient(pointerX,pointerY,radius,
                        new int[]{GlassScene.alpha(0xffffff,Math.round(32*lighting.amount*rim)),0x00ffffff},null,Shader.TileMode.CLAMP));
                    c.drawRoundRect(lensRect,corners,corners,p);p.setShader(null);
                }
            }
            p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(1,dp(.8f)));
            p.setColor(k.mode==2?k.border:GlassScene.alpha(0xffffff,55));
            c.drawRoundRect(lensRect,corners,corners,p);
            if(k.mode!=2 && Math.abs(keyX-x)+Math.abs(keyY-y)>.02f){
                p.setShader(new LinearGradient(keyX,keyY,2*x-keyX,2*y-keyY,
                    GlassScene.alpha(0xffffff,Math.round(27+128*rim)),0x00ffffff,Shader.TileMode.CLAMP));
                p.setColor(Color.WHITE);c.drawRoundRect(lensRect,corners,corners,p);p.setShader(null);
            }
            if(interactive){
                // The same material also paints a button-shaped sample, on
                // the same image. Draw the labels after the optical pass.
                final float bx=w*.20f, by=h*.18f, bw=Math.min(dp(52),w*.15f), bh=dp(17);
                buttonSample.set(bx-bw,by-bh,bx+bw,by+bh);
                p.setStyle(Paint.Style.FILL);
                if(k.mode==2||material==0){
                    p.setColor(k.surface);c.drawRoundRect(buttonSample,bh,bh,p);
                }else if(hardware&&gpuButton!=null){
                    OpticalGlass.update(gpuButton,bx,by,bh,bw,bh,bh,refraction,Float.isNaN(buttonFrost)?frost:buttonFrost,rim,material,
                        lightX,lightY,lightX,lightY,0f,coverage,k.surface);
                    p.setColor(Color.WHITE);p.setShader(gpuButton);
                    c.drawRoundRect(buttonSample,bh,bh,p);p.setShader(null);
                }else{
                    p.setColor(Color.WHITE);p.setShader(source);
                    c.drawRoundRect(buttonSample,bh,bh,p);p.setShader(null);
                    p.setColor(GlassScene.alpha(k.surface,Math.round(255*coverage)));
                    c.drawRoundRect(buttonSample,bh,bh,p);
                }
                p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(dp(1));p.setColor(k.mode==2?k.border:0x66ffffff);
                c.drawRoundRect(buttonSample,bh,bh,p);
                p.setStyle(Paint.Style.FILL);p.setTextSize(dp(13));p.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
                p.setTextAlign(Paint.Align.CENTER);
                p.setColor(k.mode==1&&(material==0||coverage>.53f)?k.text:Color.WHITE);
                if(k.mode!=2&&material!=0&&coverage<=.53f)p.setShadowLayer(dp(2),0,dp(1),0xe0151a28);
                c.drawText(k.zh?"按钮":"Button",bx,by-(p.ascent()+p.descent())*.5f,p);
                c.drawText(k.zh?"卡片":"Card",x,y-(p.ascent()+p.descent())*.5f,p);
                p.clearShadowLayer();
            }
            if(!interactive) {
                p.setStyle(Paint.Style.FILL);
                p.setShader(new LinearGradient(0,0,w*.75f,0,new int[]{0xc30b1224,0x5a111729,0x00111729},
                    new float[]{0,.53f,1},Shader.TileMode.CLAMP));
                c.drawRect(0,0,w,h,p);p.setShader(null);
            }
            p.setStyle(Paint.Style.FILL);c.restore();
        }
        private int blend(int a,int b,float t) {
            return Color.rgb(Math.round(Color.red(a)*(1-t)+Color.red(b)*t),
                Math.round(Color.green(a)*(1-t)+Color.green(b)*t),Math.round(Color.blue(a)*(1-t)+Color.blue(b)*t));
        }
    }
    private SeekBar meter(LinearLayout card,String label,int initial,java.util.function.IntConsumer change) {
        LinearLayout row=k.row();row.setGravity(Gravity.CENTER_VERTICAL);
        TextView name=k.text(label,14,k.text);
        row.addView(name,new LinearLayout.LayoutParams(0,-2,1));
        TextView value=k.text(initial+"%",13,k.muted);
        value.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        row.addView(value);
        k.add(card,row,9);
        SeekBar bar=k.slider(label,100,initial,i->{value.setText(i+"%");change.accept(i);});
        k.add(card,bar,0);return bar;
    }
    private void material(){
        LinearLayout card=k.card(tr("Four materials","四种材质"));
        k.add(card,k.text(tr("Same button and card. Only the material changes.",
            "同一个按钮和卡片，只切换表面的材质。"),14,k.muted));
        GlassPreview graphic=new GlassPreview(this,true);
        k.add(card,graphic,10);
        graphic.getLayoutParams().height=dp(197);
        String[] names={tr("Liquid glass","液态玻璃"),tr("Frosted glass","磨砂玻璃"),
            tr("Acrylic","亚克力"),tr("Solid","实色")};
        final int[] ids={3,2,4,0}; // Stable renderer modes, not new material names.
        final int[][] defaults={{78,8,76,10},{24,78,43,27},{8,24,22,60},{0,0,0,100}};
        final int[][] values=new int[4][];
        for(int i=0;i<4;i++)values[i]=defaults[i].clone();
        final int[] mode={0};
        TextView status=k.text(names[0],14,k.muted);
        SeekBar[] meters=new SeekBar[4];
        // Null inherits; zero deliberately disables frosting on the button.
        final Integer[] localFrost=new Integer[4];
        Switch own=new Switch(this);
        own.setText(tr("Override button frost","单独调节按钮磨砂"));
        own.setTextColor(k.text);own.setMinHeight(dp(48));
        final SeekBar[] ownMeter={null}, positionMeter={null};
        final Kit.SliderMaterial[] finishes=Kit.SliderMaterial.values();
        final boolean[] syncing={false};
        Runnable refresh=()->{
            int i=mode[0];int[] v=values[i];
            graphic.preset(ids[i],v[0]/100f,v[1]/100f,v[2]/100f,v[3]/100f);
            boolean glass=ids[i]!=0&&k.mode!=2;
            syncing[0]=true;
            boolean canOverride=glass&&android.os.Build.VERSION.SDK_INT>=33;
            Integer local=localFrost[i];
            own.setEnabled(canOverride);
            own.setChecked(canOverride&&local!=null);
            ownMeter[0].setProgress(local==null?v[1]:local);
            ownMeter[0].setEnabled(own.isChecked());
            graphic.overrideButtonFrost(own.isChecked()?local/100f:Float.NaN);
            syncing[0]=false;
            for(int j=0;j<meters.length;j++)if(meters[j]!=null){
                meters[j].setProgress(v[j]);meters[j].setEnabled(glass&&(j!=1||android.os.Build.VERSION.SDK_INT>=33));
            }
            k.sliderMaterial(positionMeter[0],finishes[i]);
            k.sliderMaterial(ownMeter[0],finishes[i]);
            for(SeekBar bar:meters)k.sliderMaterial(bar,finishes[i]);
            status.setText(names[i]);
        };
        TextView[] pickers=new TextView[4];
        for(int start=0;start<4;start+=2){
            LinearLayout row=k.row();
            for(int j=start;j<start+2;j++){
                final int i=j;
                TextView b=k.button(names[i],()->{
                    mode[0]=i;refresh.run();
                    for(int n=0;n<pickers.length;n++){
                        pickers[n].setSelected(n==i);
                        pickers[n].setBackground(k.interactive(13,n==i?k.accent:k.field));
                        pickers[n].setTextColor(n==i?k.onAccent:k.text);
                    }
                },i==0);
                pickers[i]=b;b.setSelected(i==0);
                LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,dp(48),1);
                if(j!=start)lp.leftMargin=dp(8);
                row.addView(b,lp);
            }
            k.add(card,row,8);
        }
        k.add(card,status,7);
        SeekBar position=meter(card,tr("Lens position","镜片位置"),65,i->graphic.position(i/100f));
        graphic.onDrag=position::setProgress;
        positionMeter[0]=position;
        String[] labels={tr("Refraction","折射强度"),tr("Frost","磨砂强度"),
            tr("Edge light","边缘高光"),tr("Tint coverage","底色覆盖")};
        for(int j=0;j<labels.length;j++){
            final int field=j;
            meters[j]=meter(card,labels[j],values[0][j],value->{
                int i=mode[0];int[] v=values[i];v[field]=value;
                graphic.preset(ids[i],v[0]/100f,v[1]/100f,v[2]/100f,v[3]/100f);
                if(field==1&&!own.isChecked()&&!syncing[0]){
                    syncing[0]=true;ownMeter[0].setProgress(value);syncing[0]=false;
                }
            });
        }
        k.add(card,own,8);
        ownMeter[0]=meter(card,tr("Button frost","按钮磨砂"),values[0][1],value->{
            if(syncing[0]||!own.isChecked())return;
            localFrost[mode[0]]=value;graphic.overrideButtonFrost(value/100f);
        });
        own.setOnCheckedChangeListener((v,checked)->{
            if(syncing[0])return;
            int i=mode[0];localFrost[i]=checked?values[i][1]:null;refresh.run();
        });
        k.add(card,k.button(tr("Reset this material","恢复当前材质"),()->{
            values[mode[0]]=defaults[mode[0]].clone();localFrost[mode[0]]=null;refresh.run();
        }),9);
        refresh.run();
        k.add(area,card,14);
    }
    private void density(){
        LinearLayout card=k.card(tr("Current display","当前显示"));
        android.util.DisplayMetrics m=getResources().getDisplayMetrics();
        Configuration cfg=getResources().getConfiguration();
        k.add(card,k.text(String.format(Locale.ROOT,"%d × %d px    ·    %d dpi",m.widthPixels,m.heightPixels,m.densityDpi),17,k.text));
        k.add(card,k.text(String.format(Locale.ROOT,"%d × %d dp    ·    %d%%",cfg.screenWidthDp,cfg.screenHeightDp,Math.round(cfg.fontScale*100)),15,k.muted));
        k.add(card,k.text(tr("Rotate or resize the window to see the layout adapt.","旋转手机或改变窗口大小，看看布局怎么调整。"),14,k.muted));
        k.add(area,card,14);
    }
    private void systemTools(){
        LinearLayout card=k.card(tr("Android file picker","安卓文件选择器"));
        k.add(card,k.text(pickedFile==null?tr("No file selected","尚未选择文件"):pickedFile,15,k.text));
        k.add(card,k.button(tr("Choose a file","选择文件"),()->{
            Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT);i.setType("*/*");i.addCategory(Intent.CATEGORY_OPENABLE);
            try{startActivityForResult(i,47);}catch(android.content.ActivityNotFoundException e){k.notice(tr("File picker unavailable","系统文件选择器不可用"));}
        },true));
        k.add(card,k.text(tr("Only the file name is displayed. Nothing is copied or uploaded.","只显示文件名，不读文件内容，也不会上传。"),13,k.muted));
        k.add(area,card,14);
    }
    @Override protected void onActivityResult(int request,int result,Intent intent){
        super.onActivityResult(request,result,intent);
        if(request!=47||result!=RESULT_OK||intent==null||intent.getData()==null)return;
        try(android.database.Cursor c=getContentResolver().query(intent.getData(),new String[]{OpenableColumns.DISPLAY_NAME},null,null,null)){
            if(c!=null&&c.moveToFirst())pickedFile=c.getString(0);
        }catch(RuntimeException e){pickedFile=tr("Selected file","已选择文件");}
        if(current==index("desktop"))page();
    }
    private void playground(){
        LinearLayout card=k.card(tr("Edit this example","改一改这个示例"));
        EditText text=k.input(tr("Enter preview text","输入预览文字"),false);
        TextView example=k.button(tr("Preview","预览"),()->k.notice(tr("Button pressed","已点按按钮")),true);
        text.addTextChangedListener(new TextWatcher(){
            public void beforeTextChanged(CharSequence s,int start,int count,int after){}
            public void onTextChanged(CharSequence s,int start,int before,int count){example.setText(s.length()==0?tr("Preview","预览"):s);}
            public void afterTextChanged(Editable s){}
        });
        Switch enabled=new Switch(this);enabled.setText(tr("Button enabled","按钮可用"));enabled.setTextColor(k.text);
        enabled.setChecked(true);enabled.setMinHeight(dp(48));enabled.setOnCheckedChangeListener((v,checked)->{example.setEnabled(checked);example.setAlpha(checked?1f:.55f);});
        k.add(card,text);k.add(card,enabled);k.add(card,example);
        k.add(area,card,14);
    }
}
