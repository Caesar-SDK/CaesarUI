package dev.caesarui.gallery;

import android.graphics.*;
import android.view.*;
import android.widget.*;
import java.time.LocalDate;
import java.time.YearMonth;
import java.time.format.DateTimeFormatter;
import java.util.Locale;

/** Additional, working specimens from the desktop catalogue. */
final class StudioPages {
    private StudioPages() {}
    static void append(String page, Kit k, LinearLayout body) {
        if("data".equals(page)) data(k,body);
        else if("charts".equals(page)) charts(k,body);
        else if("performance".equals(page)) performance(k,body);
    }
    private static String t(Kit k,String en,String zh){return k.tr(en,zh);}
    private static void partition(Kit k,LinearLayout host,String[] names,int repeat,java.util.function.IntConsumer selected){
        for(int i=0;i<names.length;i+=repeat){
            LinearLayout row=k.row();
            for(int j=i;j<Math.min(names.length,i+repeat);j++){
                final int n=j;
                TextView b=k.button(names[j],()->selected.accept(n));
                LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(0,k.dp(48),1);
                if(j>i)p.leftMargin=k.dp(6);
                row.addView(b,p);
            }
            k.add(host,row,6);
        }
    }
    private static void data(Kit k,LinearLayout body){
        LinearLayout card=k.card(t(k,"Data patterns","数据组件"));
        final String[] names={t(k,"Virtual list","虚拟列表"),t(k,"Tree","树形"),t(k,"Calendar","日历"),
            t(k,"Timeline","时间线"),t(k,"Carousel","轮播"),t(k,"Log","日志")};
        final LinearLayout drawer=k.column();
        final TextView active=k.text(names[0],15,k.accent);
        java.util.function.IntConsumer select=i->{
            active.setText(names[i]);drawer.removeAllViews();
            switch(i){
                case 0: virtualList(k,drawer);break;
                case 1: tree(k,drawer);break;
                case 2: calendar(k,drawer);break;
                case 3: timeline(k,drawer);break;
                case 4: carousel(k,drawer);break;
                case 5: logs(k,drawer);break;
            }
        };
        partition(k,card,names,3,select);k.add(card,active,8);k.add(card,drawer,8);k.add(body,card,16);
        select.accept(0);
    }
    private static void virtualList(Kit k,LinearLayout host){
        TextView summary=k.text(t(k,"5,000 rows · views are reused while scrolling","5,000 行 · 滚动时复用行视图"),13,k.muted);
        k.add(host,summary);
        final ListView list=new ListView(k.a){
            @Override public boolean dispatchTouchEvent(MotionEvent ev){
                // The bounded list owns its own vertical gestures.
                if(ev.getActionMasked()==MotionEvent.ACTION_DOWN && getParent()!=null)
                    getParent().requestDisallowInterceptTouchEvent(true);
                return super.dispatchTouchEvent(ev);
            }
        };
        list.setDivider(null);
        list.setChoiceMode(ListView.CHOICE_MODE_SINGLE);
        list.setVerticalScrollBarEnabled(true);
        list.setAdapter(new BaseAdapter(){
            public int getCount(){return 5000;}
            public Object getItem(int i){return i;}
            public long getItemId(int i){return i;}
            public boolean hasStableIds(){return true;}
            public View getView(int i,View old,ViewGroup parent){
                TextView line=old instanceof TextView?(TextView)old:k.text("",15,k.text);
                line.setGravity(Gravity.CENTER_VERTICAL);line.setMinHeight(k.dp(45));
                line.setPadding(k.dp(10),0,k.dp(10),0);
                line.setText(t(k,"Sample ","样本 ")+String.format(Locale.ROOT,"%04d",i+1));
                if(list.getCheckedItemPosition()==i)line.setBackground(k.panel(9,k.field));else line.setBackground(null);
                return line;
            }
        });
        list.setOnItemClickListener((view,item,i,id)->{
            list.setItemChecked(i,true);((BaseAdapter)list.getAdapter()).notifyDataSetChanged();
            summary.setText(t(k,"Selected sample ","已选样本 ")+(i+1)+" / 5000");
        });
        host.addView(list,new LinearLayout.LayoutParams(-1,k.dp(240)));
    }
    private static void tree(Kit k,LinearLayout host){
        for(int i=0;i<3;i++){
            final int branch=i;
            LinearLayout children=k.column();children.setPadding(k.dp(17),0,0,0);
            TextView label=k.button("▸  "+t(k,"Collection ","集合 ")+(i+1),()->{});
            label.setOnClickListener(v->{
                boolean open=children.getVisibility()!=View.VISIBLE;
                children.setVisibility(open?View.VISIBLE:View.GONE);
                label.setText((open?"▾  ":"▸  ")+t(k,"Collection ","集合 ")+(branch+1));
            });
            k.add(host,label,6);
            for(int j=0;j<3;j++){
                final int n=j;
                k.add(children,k.button(t(k,"Sample ","样本 ")+(branch+1)+"."+(j+1),
                    ()->k.notice(t(k,"Selected ","已选 ")+(branch+1)+"."+(n+1))),4);
            }
            children.setVisibility(View.GONE);k.add(host,children,0);
        }
    }
    private static void calendar(Kit k,LinearLayout host){
        LinearLayout grid=k.column();
        YearMonth[] current={YearMonth.now()};
        LocalDate[] selected={LocalDate.now()};
        TextView bar=k.text("",16,k.text);
        TextView report=k.text("",14,k.accent);
        final Runnable[] repaint={null};
        repaint[0]=()->{
            YearMonth m=current[0];grid.removeAllViews();
            bar.setText(m.format(DateTimeFormatter.ofPattern(k.zh?"yyyy 年 M 月":"MMMM yyyy",k.zh?Locale.SIMPLIFIED_CHINESE:Locale.ENGLISH)));
            report.setText(t(k,"Selected: ","已选：")+selected[0]);
            String[] weekdays=k.zh?new String[]{"一","二","三","四","五","六","日"}:new String[]{"M","T","W","T","F","S","S"};
            LinearLayout weekdaysRow=k.row();
            for(String d:weekdays){
                TextView label=k.text(d,12,k.muted);label.setGravity(Gravity.CENTER);
                weekdaysRow.addView(label,new LinearLayout.LayoutParams(0,k.dp(27),1));
            }
            grid.addView(weekdaysRow);
            int offset=m.atDay(1).getDayOfWeek().getValue()-1;
            for(int i=0;i<offset+m.lengthOfMonth();i+=7){
                LinearLayout row=k.row();
                for(int j=0;j<7;j++){
                    int day=i+j-offset+1;
                    View v;
                    if(day<=0||day>m.lengthOfMonth()) v=new Space(k.a);
                    else{
                        LocalDate date=m.atDay(day);
                        TextView b=k.text(String.valueOf(day),13,date.equals(selected[0])?k.accent:k.text);
                        b.setGravity(Gravity.CENTER);b.setFocusable(true);b.setContentDescription(date.toString());
                        b.setBackground(k.interactive(10,date.equals(selected[0])?k.field:k.surface));
                        b.setOnClickListener(x->{selected[0]=date;repaint[0].run();});v=b;
                    }
                    row.addView(v,new LinearLayout.LayoutParams(0,k.dp(46),1));
                }
                grid.addView(row);
            }
        };
        partition(k,host,new String[]{t(k,"Previous","上月"),t(k,"Today","今天"),t(k,"Next","下月")},3,
            i->{current[0]=i==1?YearMonth.now():current[0].plusMonths(i==0?-1:1);if(i==1)selected[0]=LocalDate.now();repaint[0].run();});
        k.add(host,bar,8);k.add(host,grid,3);k.add(host,report,8);repaint[0].run();
    }
    private static void timeline(Kit k,LinearLayout host){
        String[] items={t(k,"Queued","已排队"),t(k,"Processing","处理中"),t(k,"Rendered","已渲染"),t(k,"Reviewed","已复核")};
        int[] step={0};
        TextView[] labels=new TextView[items.length];
        Runnable paint=()->{for(int i=0;i<labels.length;i++){labels[i].setText((i<=step[0]?"●  ":"○  ")+items[i]);labels[i].setTextColor(i<=step[0]?k.accent:k.muted);}};
        for(int i=0;i<labels.length;i++){labels[i]=k.text("",16,k.text);k.add(host,labels[i],9);}
        k.add(host,k.button(t(k,"Advance one step","推进一步"),()->{step[0]=(step[0]+1)%items.length;paint.run();}),12);
        paint.run();
    }
    private static void carousel(Kit k,LinearLayout host){
        final int[] index={0}; final int[] colors={0xff41406d,0xff175864,0xff8b4d53};
        TextView preview=k.text("",20,Color.WHITE);preview.setGravity(Gravity.CENTER);
        host.addView(preview,new LinearLayout.LayoutParams(-1,k.dp(128)));
        Runnable render=()->{
            preview.setBackground(k.panel(17,colors[index[0]]));
            preview.setText(t(k,"Scene ","场景 ")+(index[0]+1)+"  /  3");
        };
        partition(k,host,new String[]{t(k,"Previous","上一张"),t(k,"Next","下一张")},2,
            i->{index[0]=(index[0]+(i==0?2:1))%3;render.run();});render.run();
    }
    private static void logs(Kit k,LinearLayout host){
        TextView text=k.text("",13,k.text);text.setTypeface(Typeface.MONOSPACE);
        StringBuilder b=new StringBuilder();
        int[] line={0};
        Runnable add=()->{
            if(line[0]%12==0)b.setLength(0);
            b.append(String.format(Locale.ROOT,"%03d  ",++line[0])).append(t(k,"Rendered sample frame","已渲染示例帧")).append('\n');
            text.setText(b.toString().trim());
        };
        partition(k,host,new String[]{t(k,"Add entry","追加日志"),t(k,"Clear","清空")},2,i->{if(i==0)add.run();else{b.setLength(0);text.setText("");}});
        k.add(host,text,8); add.run();
    }
    private static void charts(Kit k,LinearLayout body){
        LinearLayout card=k.card(t(k,"Chart studio","图表实验室"));
        TextView readout=k.text("",15,k.text);
        Plot chart=new Plot(k,readout);
        partition(k,card,new String[]{t(k,"Area","面积"),t(k,"Scatter","散点"),t(k,"Radar","雷达"),
            t(k,"Gauge","仪表"),t(k,"Stacked","堆叠"),t(k,"Sparkline","迷你趋势")},3,chart::mode);
        card.addView(chart,new LinearLayout.LayoutParams(-1,k.dp(195)));
        k.add(card,readout,6);
        partition(k,card,new String[]{t(k,"Previous","上一点"),t(k,"Next","下一点")},2,i->chart.pick(chart.selected+(i==0?-1:1)));
        k.add(body,card,16);chart.pick(0);
    }
    private static final class Plot extends View {
        final Kit k;final TextView label;final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        final float[] y={.26f,.65f,.49f,.83f,.56f,.72f,.43f};
        int type,selected;float start;
        Plot(Kit k,TextView label){super(k.a);this.k=k;this.label=label;setFocusable(true);setClickable(true);}
        void mode(int i){type=i;pick(0);}
        void pick(int n){
            selected=Math.floorMod(n,y.length);
            String s=t(k,"Sample ","样本 ")+(selected+1)+" · "+Math.round(y[selected]*100)+"%";
            label.setText(s);setContentDescription(s);invalidate();
        }
        private int alpha(int color,int a){return(a<<24)|(color&0xffffff);}
        @Override protected void onDraw(Canvas c){
            float w=getWidth(),h=getHeight(),m=k.dp(19),l=m,r=w-m,t=m,b=h-m;
            if(r<=l||b<=t)return;
            p.setStrokeWidth(Math.max(1,k.dp(1)));p.setColor(k.border);p.setStyle(Paint.Style.FILL);
            if(type==2||type==3){
                float cx=w/2,cy=h/2,rad=Math.min(w,h)/2-m;
                if(type==3){
                    RectF arc=new RectF(cx-rad,cy-rad,cx+rad,cy+rad);
                    p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(k.dp(10));p.setStrokeCap(Paint.Cap.ROUND);
                    c.drawArc(arc,135,270,false,p);p.setColor(k.accent);
                    c.drawArc(arc,135,270*y[selected],false,p);
                    p.setStyle(Paint.Style.FILL);p.setColor(k.text);p.setTextAlign(Paint.Align.CENTER);p.setTextSize(k.dp(23));
                    c.drawText(Math.round(y[selected]*100)+"%",cx,cy+k.dp(7),p);return;
                }
                Path ring=new Path();
                for(int j=1;j<=4;j++){
                    ring.reset();
                    for(int i=0;i<y.length;i++){
                        double a=i*2*Math.PI/y.length-Math.PI/2;
                        float x=cx+(float)Math.cos(a)*rad*j/4,yy=cy+(float)Math.sin(a)*rad*j/4;
                        if(i==0)ring.moveTo(x,yy);else ring.lineTo(x,yy);
                    }
                    ring.close();p.setStyle(Paint.Style.STROKE);c.drawPath(ring,p);
                }
                ring.reset();float dotX=cx,dotY=cy;
                for(int i=0;i<y.length;i++){
                    double a=i*2*Math.PI/y.length-Math.PI/2;
                    float x=cx+(float)Math.cos(a)*rad*y[i],yy=cy+(float)Math.sin(a)*rad*y[i];
                    if(i==0)ring.moveTo(x,yy);else ring.lineTo(x,yy);
                    if(i==selected){dotX=x;dotY=yy;}
                }
                ring.close();p.setStyle(Paint.Style.FILL);p.setColor(alpha(k.accent,65));c.drawPath(ring,p);
                p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(k.dp(2));p.setColor(k.accent);c.drawPath(ring,p);
                p.setStyle(Paint.Style.FILL);p.setColor(k.text);c.drawCircle(dotX,dotY,k.dp(4),p);return;
            }
            if(type!=5)for(int j=0;j<5;j++){float yy=t+(b-t)*j/4;c.drawLine(l,yy,r,yy,p);}
            Path line=new Path();float dx=(r-l)/(y.length-1);
            for(int i=0;i<y.length;i++){
                float x=l+i*dx,yy=b-(b-t)*y[i];
                if(type==4){
                    p.setColor(alpha(k.accent,i==selected?245:160));c.drawRoundRect(x-dx*.20f,yy,x+dx*.20f,b,k.dp(3),k.dp(3),p);
                    p.setColor(alpha(k.accent,85));c.drawRoundRect(x-dx*.20f,yy-(yy-t)*.58f,x+dx*.20f,yy,k.dp(3),k.dp(3),p);
                } else if(type==1){
                    p.setColor(i==selected?k.text:k.accent);c.drawCircle(x,yy,k.dp(i==selected?6:4),p);
                } else if(i==0) line.moveTo(x,yy);else line.lineTo(x,yy);
            }
            if(type==0||type==5){
                if(type==0){
                    Path fill=new Path(line);fill.lineTo(r,b);fill.lineTo(l,b);fill.close();
                    p.setColor(alpha(k.accent,62));c.drawPath(fill,p);
                }
                p.setStrokeWidth(k.dp(2));p.setStyle(Paint.Style.STROKE);p.setColor(k.accent);c.drawPath(line,p);p.setStyle(Paint.Style.FILL);
                p.setColor(k.text);c.drawCircle(l+dx*selected,b-(b-t)*y[selected],k.dp(5),p);
            }
        }
        @Override public boolean performClick(){super.performClick();return true;}
        @Override public boolean onTouchEvent(MotionEvent e) {
            if(e.getActionMasked()==MotionEvent.ACTION_DOWN){start=e.getX();return true;}
            if(e.getActionMasked()==MotionEvent.ACTION_UP){
                if(type==2||type==3)pick(selected+(e.getX()<getWidth()/2f?-1:1));
                else pick(Math.max(0,Math.min(y.length-1,Math.round((e.getX()-k.dp(19))/Math.max(1,getWidth()-k.dp(38))*(y.length-1)))));
                return performClick();
            }
            return true;
        }
    }
    private static void performance(Kit k,LinearLayout body){
        LinearLayout card=k.card(t(k,"Render workload","绘制负载"));
        TextView output=k.text(t(k,"Tap a workload to measure Java-side drawing time.","点选负载，测量 Java 提交绘制的时间。"),14,k.muted);
        Workload view=new Workload(k,output);
        partition(k,card,new String[]{"64","256","1024"},3,i->view.start(new int[]{64,256,1024}[i]));
        card.addView(view,new LinearLayout.LayoutParams(-1,k.dp(105)));
        k.add(card,output,8);k.add(body,card,16);
    }
    private static final class Workload extends View {
        final Kit k;final TextView output;final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        final long[] times=new long[45];int count,frames;
        Workload(Kit k,TextView output){super(k.a);this.k=k;this.output=output;}
        void start(int n){count=n;frames=0;invalidate();}
        @Override protected void onDraw(Canvas c){
            if(count==0)return;
            int height=Math.max(1,getHeight()),width=Math.max(1,getWidth());
            long start=System.nanoTime();
            for(int i=0;i<count;i++){
                p.setColor((k.accent&0xffffff)|((40+(i%7)*25)<<24));
                int x=(i*191+frames*3)%width,y=(i*137)%height;
                c.drawCircle(x,y,k.dp(2+i%4),p);
            }
            if(frames<times.length)times[frames++]=System.nanoTime()-start;
            if(frames<times.length)postInvalidateOnAnimation();
            else if(frames==times.length){
                frames++;
                java.util.Arrays.sort(times);
                final int n=count;
                final long median=times[22],p95=times[42];
                output.post(()->output.setText(String.format(Locale.ROOT,"%d · %s %.2f ms · P95 %.2f ms",
                    n,t(k,"CPU draw median","CPU 绘制中位数"),median/1e6,p95/1e6)));
            }
        }
    }
}
