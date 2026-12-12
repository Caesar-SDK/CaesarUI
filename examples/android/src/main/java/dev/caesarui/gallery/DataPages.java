package dev.caesarui.gallery;

import android.app.AlertDialog;
import android.graphics.*;
import android.text.Editable;
import android.text.TextWatcher;
import android.text.TextUtils;
import android.view.*;
import android.widget.*;
import java.util.*;

final class DataPages {
    private static final String[] EN={"Atlas","Aurora","Cedar","Delta","Ember","Fjord","Grove","Harbor"};
    private static final String[] ZH={"星图","极光","雪松","三角洲","余烬","峡湾","林地","港湾"};
    private static final WeakHashMap<android.app.Activity,State> states=new WeakHashMap<>();
    private static final class State {
        final String[] aliases=new String[240];
        final boolean[] stars=new boolean[3],read=new boolean[3];
        final ArrayList<String> folders=new ArrayList<>(Arrays.asList("Design","Exports","Prototypes"));
        int selected=-1;boolean inbox=true,compact=false;
    }
    private static State state(Kit k){State s=states.get(k.a);if(s==null){s=new State();states.put(k.a,s);}return s;}
    static boolean render(String id,Kit k,LinearLayout body){
        switch(id){case "data":data(k,body);return true;case "charts":charts(k,body);return true;
            case "templates":templates(k,body);return true;case "performance":performance(k,body);return true;default:return false;}
    }
    private static String t(Kit k,String en,String zh){return k.tr(en,zh);}
    private static LinearLayout card(Kit k,LinearLayout p,String en,String zh){LinearLayout c=k.card(t(k,en,zh));k.add(p,c);return c;}
    private static void note(Kit k,LinearLayout p,String en,String zh){k.add(p,k.text(t(k,en,zh),14,k.muted));}
    private static TextView action(Kit k,LinearLayout row,String text,Runnable r){
        TextView b=k.button(text,r);b.setMinimumWidth(0);b.setMaxLines(2);
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-2,1);
        if(row.getChildCount()>0)lp.setMarginStart(k.dp(6));
        row.addView(b,lp);return b;
    }
    private static void watch(EditText e,Runnable r){
        e.addTextChangedListener(new TextWatcher(){
            public void beforeTextChanged(CharSequence s,int start,int count,int after){}
            public void onTextChanged(CharSequence s,int start,int before,int count){r.run();}
            public void afterTextChanged(Editable s){}
        });
    }
    private static String id(int i){return String.format(Locale.ROOT,"%03d",i+1);}
    private static int units(int i){return (i*37+23)%853+12;}
    private static String name(Kit k,int i){
        String a=state(k).aliases[i];return a==null?(k.zh?ZH:EN)[i%EN.length]+" "+id(i):a;
    }
    private static String status(Kit k,int i){return i%3==0?t(k,"Ready","就绪"):i%3==1?t(k,"Review","待检查"):t(k,"Queued","排队中");}
    private static int statusColor(Kit k,int i){return i%3==0?(k.mode==1?0xff146653:0xff7ce4c3):i%3==1?(k.mode==1?0xff8a510e:0xfff3be76):k.accentInk;}
    private static View row(Kit k,int i,Runnable open){
        LinearLayout row=k.row();boolean selected=state(k).selected==i;
        row.setMinimumHeight(k.dp(57));row.setPaddingRelative(k.dp(11),k.dp(5),k.dp(11),k.dp(5));
        row.setBackground(k.interactive(11,selected?Kit.mix(k.field,k.accent,.22):Kit.mix(k.surface,k.field,i%2==0?.25:.10)));
        row.setFocusable(true);row.setSelected(selected);row.setOnClickListener(v->open.run());
        String title=name(k,i), value=Integer.toString(units(i)),meta="#"+id(i)+"   ·   "+status(k,i);
        row.setContentDescription(title+", "+meta+", "+value+" "+t(k,"items; rename","项，可重命名"));
        View glyph=new View(k.a){
            final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
            protected void onDraw(Canvas c){
                float y=(getHeight()-k.dp(16))*.5f;
                p.setColor(Kit.mix(k.accent,k.text,.22));c.drawRoundRect(0,y,k.dp(11),y+k.dp(8),k.dp(2),k.dp(2),p);
                p.setColor(k.accent);c.drawRoundRect(0,y+k.dp(3),k.dp(20),y+k.dp(16),k.dp(3),k.dp(3),p);
            }
        };
        glyph.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        row.addView(glyph,new LinearLayout.LayoutParams(k.dp(29),k.dp(27)));
        LinearLayout stack=k.column();TextView label=k.text(title,15,selected?k.accentInk:k.text);
        label.setTypeface(null,Typeface.BOLD);label.setSingleLine();label.setEllipsize(TextUtils.TruncateAt.END);
        stack.addView(label);stack.addView(k.text(meta,12,statusColor(k,i)));
        row.addView(stack,new LinearLayout.LayoutParams(0,-2,1));
        TextView count=k.text(value,14,k.text);count.setTypeface(Typeface.MONOSPACE);count.setGravity(Gravity.END);
        row.addView(count,new LinearLayout.LayoutParams(k.dp(54),-2));return row;
    }
    private static void data(Kit k,LinearLayout body){
        LinearLayout panel=card(k,body,"Data table","数据表格");
        note(k,panel,"Search or sort 240 collections. Tap a row to rename it.","搜索或排序 240 条样例，轻点一行可重命名。");
        EditText q=k.input(t(k,"Name, ID or status","名称、编号或状态"),false);q.setSingleLine(true);k.add(panel,q);
        int[] page={0},sort={0};boolean[] ready={false};Runnable[] paint={null};
        LinearLayout sortbar=k.row(),table=k.column(),header=k.row(),rows=k.column(),pager=k.row();
        action(k,sortbar,t(k,"Sort","排序"),()->{sort[0]=(sort[0]+1)%3;page[0]=0;paint[0].run();});
        TextView filter=action(k,sortbar,t(k,"Ready filter","就绪筛选"),()->{ready[0]=!ready[0];page[0]=0;paint[0].run();});
        TextView title=k.text("",12,k.muted),count=k.text("",12,k.muted),caption=k.text("",12,k.muted);
        title.setAccessibilityHeading(true);count.setAccessibilityHeading(true);
        header.setPaddingRelative(k.dp(11),k.dp(4),k.dp(11),k.dp(4));header.setMinimumHeight(k.dp(33));
        header.addView(title,new LinearLayout.LayoutParams(0,-2,1));header.addView(count);
        table.setPadding(k.dp(4),k.dp(3),k.dp(4),k.dp(4));table.setBackground(k.panel(14,Kit.mix(k.surface,k.field,.48)));
        table.addView(header);table.addView(rows);
        k.add(panel,sortbar);k.add(panel,table,12);k.add(panel,caption);k.add(panel,pager);
        TextView previous=action(k,pager,t(k,"Previous","上一页"),()->{page[0]--;paint[0].run();});
        TextView next=action(k,pager,t(k,"Next","下一页"),()->{page[0]++;paint[0].run();});
        paint[0]=()->{
            ArrayList<Integer> records=new ArrayList<>();String query=q.getText().toString().trim().toLowerCase(Locale.ROOT);
            for(int n=0;n<240;n++)if((!ready[0]||n%3==0)&&(name(k,n)+" "+id(n)+" "+status(k,n)+" "+EN[n%EN.length]+" "+ZH[n%ZH.length]).toLowerCase(Locale.ROOT).contains(query))records.add(n);
            if(sort[0]!=0){Comparator<Integer> comp=Comparator.comparingInt(DataPages::units);records.sort(sort[0]==1?comp:comp.reversed());}
            int pages=Math.max(1,(records.size()+7)/8);page[0]=Math.max(0,Math.min(page[0],pages-1));
            title.setText(t(k,"Collection","集合名称")+(sort[0]==0?" ↑":""));
            count.setText(t(k,"Count","条目数")+(sort[0]==0?"":sort[0]==1?" ↑":" ↓"));
            filter.setSelected(ready[0]);previous.setEnabled(page[0]>0);next.setEnabled(page[0]+1<pages);
            caption.setText(t(k,"Results","结果")+"  "+records.size()+"   ·   "+(page[0]+1)+"/"+pages+(ready[0]?t(k,"   ·   Ready only","   ·   仅就绪"):""));
            rows.removeAllViews();if(records.isEmpty())note(k,rows,"No matching collections.","没有匹配的数据。");
            for(int j=8*page[0];j<Math.min(8*(page[0]+1),records.size());j++){
                final int i=records.get(j);
                k.add(rows,row(k,i,()->{
                    state(k).selected=i;
                    EditText edit=k.input(t(k,"Collection name","集合名称"),false);edit.setText(name(k,i));edit.setSingleLine();edit.setSelectAllOnFocus(true);
                    LinearLayout wrap=k.column();wrap.setPadding(k.dp(20),0,k.dp(20),0);wrap.addView(edit);
                    AlertDialog d=new AlertDialog.Builder(k.a).setTitle(t(k,"Rename collection","重命名集合")).setView(wrap)
                            .setNegativeButton(t(k,"Cancel","取消"),null).setPositiveButton(t(k,"Save","保存"),(x,o)->{
                                String v=edit.getText().toString().trim();if(!v.isEmpty())state(k).aliases[i]=v;
                            }).create();
                    d.setOnDismissListener(x->paint[0].run());d.show();
                }),3);
            }
        };
        watch(q,paint[0]);paint[0].run();
    }
    private static void charts(Kit k,LinearLayout body){
        LinearLayout panel=card(k,body,"Interactive charts","交互图表");
        note(k,panel,"Tap a point or use the buttons to browse the built-in sample.","点按图表，或用下方按钮逐项查看内置样例。");
        TextView detail=k.text("",14,k.text);
        detail.setTypeface(Typeface.MONOSPACE);detail.setPadding(k.dp(11),k.dp(7),k.dp(11),k.dp(7));
        detail.setBackground(k.panel(11,Kit.mix(k.surface,k.accent,.1)));
        Chart plot=new Chart(k,detail);
        k.add(panel,k.segmented(new String[]{t(k,"Line","折线"),t(k,"Bars","柱状"),t(k,"Donut","环形")},0,i->{plot.type=i;plot.select(0);}),12);
        k.add(panel,detail);
        plot.setLayoutParams(new LinearLayout.LayoutParams(-1,k.dp(206)));plot.setBackground(k.panel(14,Kit.mix(k.surface,k.field,.45)));k.add(panel,plot);
        LinearLayout r=k.row();action(k,r,t(k,"Previous value","上一项"),()->plot.select(plot.selected-1));
        action(k,r,t(k,"Next value","下一项"),()->plot.select(plot.selected+1));k.add(panel,r);plot.select(0);
    }
    private static final class Chart extends View {
        final Kit k;final TextView detail;int type=0,selected=0;
        final float[] data={24,36,31,60,48,67,54},shares={48,32,20};
        final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);final Path line=new Path(),fill=new Path();final RectF oval=new RectF();
        Chart(Kit k,TextView detail){super(k.a);this.k=k;this.detail=detail;setFocusable(true);setClickable(true);}
        void select(int x){
            int n=type==2?shares.length:data.length;selected=(x%n+n)%n;
            String text=type==2?(k.zh?new String[]{"渲染","输入","其他"}:new String[]{"Rendering","Input","Other"})[selected]+"   ·   "+(int)shares[selected]+"%"
                    :t(k,"Sample","采样")+" "+(selected+1)+"   ·   "+(int)data[selected]+" ms";
            detail.setText(text);setContentDescription(text);invalidate();
        }
        protected void onDraw(Canvas c){
            float l=k.dp(34),r=getWidth()-k.dp(14),top=k.dp(16),bottom=getHeight()-k.dp(25);
            if(r<=l||bottom<=top)return;
            p.setStyle(Paint.Style.FILL);p.setTypeface(Typeface.MONOSPACE);p.setTextSize(k.dp(10));
            if(type==2){
                float x=getWidth()*.5f,y=getHeight()*.5f,rad=Math.min(x,y)-k.dp(24);
                if(rad<=0)return;
                oval.set(x-rad,y-rad,x+rad,y+rad);int[] cols={k.accentInk,0xff359b8a,0xffca8b53};float angle=-90;
                p.setStyle(Paint.Style.STROKE);
                for(int i=0;i<3;i++){p.setStrokeWidth(k.dp(i==selected?23:15));p.setColor(cols[i]);c.drawArc(oval,angle+2,shares[i]*3.6f-4,false,p);angle+=shares[i]*3.6f;}
                p.setStyle(Paint.Style.FILL);p.setTextAlign(Paint.Align.CENTER);p.setTextSize(k.dp(22));p.setColor(k.text);
                c.drawText((int)shares[selected]+"%",x,y-(p.ascent()+p.descent())*.5f,p);return;
            }
            float dx=(r-l)/data.length;
            for(int i=0;i<5;i++){
                float y=top+(bottom-top)*i/4f;p.setColor(Kit.mix(k.field,k.border,.46));p.setStrokeWidth(k.dp(1));c.drawLine(l,y,r,y,p);
                p.setTextAlign(Paint.Align.RIGHT);p.setColor(k.muted);c.drawText(""+(80-i*20),l-k.dp(7),y+k.dp(3),p);
            }
            float selectedX=l+dx*(selected+.5f);p.setColor(Kit.mix(k.field,k.accent,.29));c.drawLine(selectedX,top,selectedX,bottom,p);
            if(type==0){
                line.reset();float x=l+dx/2,y=bottom-(bottom-top)*data[0]/80;line.moveTo(x,y);
                for(int i=1;i<data.length;i++){float nx=l+dx*(i+.5f),ny=bottom-(bottom-top)*data[i]/80,mid=(x+nx)/2;line.cubicTo(mid,y,mid,ny,nx,ny);x=nx;y=ny;}
                fill.set(line);fill.lineTo(x,bottom);fill.lineTo(l+dx/2,bottom);fill.close();
                p.setShader(new LinearGradient(0,top,0,bottom,(k.accent&0xffffff)|0x75000000,k.accent&0xffffff,Shader.TileMode.CLAMP));
                c.drawPath(fill,p);p.setShader(null);p.setColor(k.accentInk);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(k.dp(2));c.drawPath(line,p);p.setStyle(Paint.Style.FILL);
            }
            for(int i=0;i<data.length;i++){
                float x=l+dx*(i+.5f),y=bottom-(bottom-top)*data[i]/80;
                if(type==1){p.setColor(i==selected?k.accentInk:Kit.mix(k.field,k.accent,.7));c.drawRoundRect(x-dx*.25f,y,x+dx*.25f,bottom,k.dp(4),k.dp(4),p);}
                else if(i==selected){p.setColor(k.accentInk);c.drawCircle(x,y,k.dp(5),p);p.setColor(k.surface);c.drawCircle(x,y,k.dp(2.6f),p);}
                p.setTextAlign(Paint.Align.CENTER);p.setColor(i==selected?k.accentInk:k.muted);c.drawText(""+(i+1),x,bottom+k.dp(15),p);
            }
        }
        public boolean performClick(){super.performClick();return true;}
        public boolean onTouchEvent(MotionEvent e){
            if(e.getActionMasked()==MotionEvent.ACTION_UP){
                if(type==2){double angle=(Math.toDegrees(Math.atan2(e.getY()-getHeight()/2f,e.getX()-getWidth()/2f))+450)%360;
                    int i=0;while(i<shares.length-1 && angle>=shares[i]*3.6){angle-=shares[i]*3.6;i++;}select(i);
                }else select(Math.max(0,Math.min(data.length-1,(int)((e.getX()-k.dp(34))*data.length/Math.max(1,getWidth()-k.dp(48))))));
                return performClick();
            }
            return true;
        }
    }
    private static void performance(Kit k,LinearLayout body){
        LinearLayout panel=card(k,body,"UI timing","界面计时");
        note(k,panel,"Frame callback cadence and sort timing are separate. Neither measures GPU time.","帧回调和排序耗时分别统计，都不是 GPU 耗时。");
        TextView frames=k.text(t(k,"Tap to sample 45 frame callbacks.","点按采集 45 次帧回调。"),14,k.text),sort=k.text("",14,k.text);
        boolean[] running={false};
        k.add(panel,k.button(t(k,"Sample frame cadence","采集帧回调"),()->{
            if(running[0])return;running[0]=true;
            Choreographer.getInstance().postFrameCallback(new Choreographer.FrameCallback(){
                final long[] values=new long[45];long last;int n;
                public void doFrame(long now){
                    if(!frames.isAttachedToWindow()){running[0]=false;return;}
                    if(last!=0)values[n++]=now-last;last=now;
                    if(n<values.length){Choreographer.getInstance().postFrameCallback(this);return;}
                    Arrays.sort(values);frames.setText(String.format(Locale.getDefault(),"%s %.1f ms · P95 %.1f ms",t(k,"Median gap","间隔中位数"),values[22]/1e6,values[42]/1e6));running[0]=false;
                }
            });
        }));
        k.add(panel,frames);
        k.add(panel,k.button(t(k,"Time a local sort","测量本地排序"),()->new Thread(()->{
            int[] v=new int[50_000];Random rand=new Random(17);for(int i=0;i<v.length;i++)v[i]=rand.nextInt();
            long start=System.nanoTime();Arrays.sort(v);long elapsed=System.nanoTime()-start;
            k.a.runOnUiThread(()->{if(sort.isAttachedToWindow())sort.setText(String.format(Locale.getDefault(),"%s %.2f ms",t(k,"Sort 50,000 integers","排序 50,000 个整数"),elapsed/1e6));});
        },"caesarui-sort").start()));k.add(panel,sort);
    }
    private static void templates(Kit k,LinearLayout body){
        LinearLayout panel=card(k,body,"Page templates","页面模板");
        note(k,panel,"Only local demo state changes, never your actual devices or files.","示例仅修改演示数据，不会操作真实设备或文件。");
        LinearLayout page=k.column(),a=k.row(),b=k.row();
        action(k,a,t(k,"Settings","设置"),()->template(k,page,0));action(k,a,t(k,"Devices","设备"),()->template(k,page,1));
        action(k,b,t(k,"Files","文件"),()->template(k,page,2));action(k,b,t(k,"Inbox","消息"),()->template(k,page,3));
        k.add(panel,a);k.add(panel,b);k.add(panel,page,12);template(k,page,0);
    }
    private static void template(Kit k,LinearLayout page,int type){
        State s=state(k);page.removeAllViews();
        if(type==0){
            for(int i=0;i<2;i++){final int n=i;Switch v=new Switch(k.a);
                v.setText(i==0?t(k,"Show demo notifications","显示演示通知"):t(k,"Compact device list","紧凑设备列表"));
                v.setTextColor(k.text);v.setMinHeight(k.dp(48));v.setChecked(i==0?s.inbox:s.compact);
                v.setOnCheckedChangeListener((x,y)->{if(n==0)s.inbox=y;else s.compact=y;});k.add(page,v);}
        }else if(type==1){
            String[] names=k.zh?new String[]{"办公室电脑","客厅平板","出差笔记本"}:new String[]{"Office workstation","Living room tablet","Travel laptop"};
            for(int i=0;i<names.length;i++){final int n=i;k.add(page,k.button((s.stars[n]?"★  ":"")+names[n]+(s.compact?"":"  ·  "+(n==2?t(k,"Offline","离线"):t(k,"Online","在线"))),()->{s.stars[n]=!s.stars[n];template(k,page,1);}));}
        }else if(type==2){
            EditText input=k.input(t(k,"New folder name","新文件夹名称"),false);k.add(page,input);
            k.add(page,k.button(t(k,"Add folder","添加文件夹"),()->{
                String value=input.getText().toString().trim();if(value.isEmpty()||s.folders.contains(value)){input.setError(t(k,"Enter a new name.","请输入一个新的名称。"));return;}
                s.folders.add(value);template(k,page,2);
            }));
            for(String f:s.folders)k.add(page,k.button("▸  "+f,()->new AlertDialog.Builder(k.a).setTitle(f).setMessage(t(k,"This sample folder is empty.","这是一个空的演示文件夹。")).setPositiveButton(t(k,"Done","完成"),null).show()));
        }else{
            if(!s.inbox){note(k,page,"Notifications are off in the demo settings.","演示设置已关闭通知。");return;}
            String[] msgs=k.zh?new String[]{"导出完成","三台设备在线","配置已保存"}:new String[]{"Export completed","Three devices online","Profile saved"};
            for(int i=0;i<msgs.length;i++){final int n=i;k.add(page,k.button((s.read[n]?"✓  ":"●  ")+msgs[n],()->{s.read[n]=!s.read[n];template(k,page,3);}));}
            k.add(page,k.button(t(k,"Mark all as read","全部设为已读"),()->{Arrays.fill(s.read,true);template(k,page,3);}));
        }
    }
}
