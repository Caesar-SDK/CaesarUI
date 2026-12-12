package dev.caesarui.gallery;

import android.app.AlertDialog;
import android.app.DatePickerDialog;
import android.app.TimePickerDialog;
import android.content.res.ColorStateList;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.os.Handler;
import android.os.Looper;
import android.text.Editable;
import android.text.TextWatcher;
import android.text.method.HideReturnsTransformationMethod;
import android.text.method.PasswordTransformationMethod;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.PopupMenu;
import android.widget.ProgressBar;
import android.widget.Switch;
import android.widget.TextView;

import java.text.DateFormat;
import java.util.Calendar;
import java.util.Date;
import java.util.Locale;
import java.util.function.Consumer;

/** The native touch and keyboard examples corresponding to six desktop gallery pages. */
public final class ControlPages {
    private ControlPages() {}

    public static boolean render(String id, Kit k, LinearLayout body) {
        switch (id) {
            case "basic": basic(k, body); return true;
            case "inputs": inputs(k, body); return true;
            case "navigation": navigation(k, body); return true;
            case "layout": layout(k, body); return true;
            case "feedback": feedback(k, body); return true;
            case "accessibility": accessibility(k, body); return true;
            default: return false;
        }
    }

    private static String t(Kit k, String en, String zh) { return k.tr(en, zh); }

    private static void note(Kit k, LinearLayout card, String en, String zh) {
        k.add(card, k.text(t(k, en, zh), 14, k.muted));
    }

    private static TextView status(Kit k, String text) {
        TextView v = k.text(text, 14, k.muted);
        v.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
        return v;
    }

    private static void labelField(Kit k, LinearLayout card, String label, View control) {
        TextView title = k.text(label, 13, k.text);
        title.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        if (control.getId() == View.NO_ID) control.setId(View.generateViewId());
        title.setLabelFor(control.getId());
        k.add(card, title, 10);
        k.add(card, control, 5);
    }

    // Width is measured from the gallery content, not the whole screen:
    // a tablet's navigation rail may leave the panel as narrow as a phone.
    private static final class AdaptiveRow extends LinearLayout {
        private final Kit kit;
        private final int threshold, gap;
        private boolean columns;

        AdaptiveRow(Kit k, int thresholdDp, int gapDp, View first, View second) {
            super(k.a);
            kit = k;
            threshold = thresholdDp;
            gap = gapDp;
            setOrientation(VERTICAL);
            addView(first, new LayoutParams(LayoutParams.MATCH_PARENT, LayoutParams.WRAP_CONTENT));
            LayoutParams trailing = new LayoutParams(LayoutParams.MATCH_PARENT, LayoutParams.WRAP_CONTENT);
            trailing.topMargin = kit.dp(gap);
            addView(second, trailing);
        }

        @Override protected void onMeasure(int widthSpec, int heightSpec) {
            int usable = MeasureSpec.getSize(widthSpec) - getPaddingLeft() - getPaddingRight();
            boolean next = MeasureSpec.getMode(widthSpec) != MeasureSpec.UNSPECIFIED
                    && usable >= kit.dp(threshold) * Math.max(1f, getResources().getConfiguration().fontScale);
            if (columns != next) {
                columns = next;
                setOrientation(columns ? HORIZONTAL : VERTICAL);
                for (int i = 0; i < getChildCount(); i++) {
                    LayoutParams params = (LayoutParams) getChildAt(i).getLayoutParams();
                    params.width = columns ? 0 : LayoutParams.MATCH_PARENT;
                    params.weight = columns ? 1f : 0f;
                    int end = columns && i == 0 ? kit.dp(gap) : 0;
                    int top = !columns && i == 1 ? kit.dp(gap) : 0;
                    // The absolute value is the measure-pass fallback;
                    // the relative value keeps an END gutter under RTL.
                    params.setMargins(0, top, end, 0);
                    params.setMarginEnd(end);
                    getChildAt(i).setLayoutParams(params);
                }
            }
            super.onMeasure(widthSpec, heightSpec);
        }
    }

    private static void pair(Kit k, LinearLayout box, View left, View right) {
        k.add(box, new AdaptiveRow(k, 228, 8, left, right));
    }

    private static void pairedCards(Kit k, LinearLayout box, View left, View right) {
        k.add(box, new AdaptiveRow(k, 580, 12, left, right), 12);
    }

    private static void sectionLine(Kit k, LinearLayout parent) {
        View line = new View(k.a);
        line.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        line.setBackgroundColor(k.border);
        line.setAlpha(k.mode == 2 ? 1f : .55f);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, Math.max(1, k.dp(1)));
        lp.topMargin = k.dp(13);
        lp.bottomMargin = k.dp(3);
        parent.addView(line, lp);
    }

    private static ColorStateList checkedColors(Kit k) {
        return new ColorStateList(new int[][]{
            new int[]{android.R.attr.state_checked},
            new int[]{}
        }, new int[]{k.accent, k.muted});
    }

    private static CheckBox check(Kit k, String name, boolean checked) {
        CheckBox b = new CheckBox(k.a);
        b.setText(name);
        b.setTextColor(k.text);
        b.setButtonTintList(checkedColors(k));
        b.setMinHeight(k.dp(48));
        b.setChecked(checked);
        return b;
    }

    private static Switch toggle(Kit k, String name, boolean checked) {
        Switch b = new Switch(k.a);
        b.setText(name);
        b.setTextColor(k.text);
        b.setThumbTintList(checkedColors(k));
        b.setTrackTintList(ColorStateList.valueOf(k.border));
        b.setMinHeight(k.dp(48));
        b.setChecked(checked);
        return b;
    }

    private static TextView tag(Kit k, String text) {
        TextView v = k.text(text, 13, k.text);
        v.setPadding(k.dp(12), k.dp(5), k.dp(12), k.dp(5));
        v.setBackground(k.panel(12, k.field));
        return v;
    }

    private static void basic(Kit k, LinearLayout body) {
        LinearLayout buttons = k.card(t(k, "Buttons and actions", "按钮与操作"));
        TextView outcome = status(k, t(k, "Nothing selected yet.", "还没有执行操作。"));
        pair(k, buttons,
                k.button(t(k, "Primary", "主要操作"),
                        () -> outcome.setText(t(k, "Primary action selected.", "已执行主要操作。")), true),
                k.button(t(k, "Secondary", "次要操作"),
                        () -> outcome.setText(t(k, "Secondary action selected.", "已执行次要操作。"))));
        TextView disabled = k.button(t(k, "Unavailable", "暂不可用"), () -> {});
        disabled.setEnabled(false);
        disabled.setAlpha(.55f);
        k.add(buttons, disabled);
        k.add(buttons, outcome, 7);

        LinearLayout async = k.card(t(k, "Asynchronous action", "异步操作"));
        CheckBox simulate = check(k, t(k, "Simulate a failure", "模拟失败"), false);
        TextView result = status(k, t(k, "Ready to publish.", "可以发布。"));
        ProgressBar working = new ProgressBar(k.a, null, android.R.attr.progressBarStyleHorizontal);
        working.setIndeterminate(true);
        working.setIndeterminateTintList(ColorStateList.valueOf(k.accent));
        working.setVisibility(View.GONE);
        Handler h = new Handler(Looper.getMainLooper());
        TextView publish = k.button(t(k, "Publish", "发布"), () -> {}, true);
        publish.setOnClickListener(v -> {
            final boolean fail = simulate.isChecked();
            publish.setEnabled(false);
            simulate.setEnabled(false);
            publish.setText(t(k, "Publishing…", "正在发布…"));
            working.setVisibility(View.VISIBLE);
            result.setText(t(k, "Waiting for the result…", "正在等待结果…"));
            h.postDelayed(() -> {
                if (!publish.isAttachedToWindow()) return;
                working.setVisibility(View.GONE);
                publish.setEnabled(true);
                simulate.setEnabled(true);
                publish.setText(t(k, "Publish", "发布"));
                result.setText(fail ? t(k, "Couldn't publish. You can retry.", "发布失败，可以重试。")
                        : t(k, "Published.", "已发布。"));
            }, 750);
        });
        k.add(async, simulate);
        k.add(async, publish);
        k.add(async, working, 2);
        k.add(async, result);
        pairedCards(k, body, buttons, async);

        LinearLayout tags = k.card(t(k, "Filters and status", "筛选与状态"));
        CheckBox photos = check(k, t(k, "Photos", "照片"), true);
        CheckBox files = check(k, t(k, "Files", "文件"), false);
        TextView filter = status(k, "");
        Runnable update = () -> filter.setText(t(k, "Filters on: ", "已开启筛选：")
                + ((photos.isChecked() ? 1 : 0) + (files.isChecked() ? 1 : 0)));
        photos.setOnCheckedChangeListener((v, value) -> update.run());
        files.setOnCheckedChangeListener((v, value) -> update.run());
        pair(k, tags, photos, files);
        k.add(tags, filter);
        pair(k, tags, tag(k, t(k, "Online", "在线")), tag(k, t(k, "Needs review", "待复核")));
        update.run();
        k.add(body, tags);
    }

    private static void inputs(Kit k, LinearLayout body) {
        LinearLayout form = k.card(t(k, "Profile", "个人资料"));
        note(k, form, "Try the system keyboard and see how validation works.",
                "试试系统键盘，也可以检查填写是否完整。");
        EditText name = k.input(t(k, "Enter a name", "填写名称"), false);
        EditText pass = k.input(t(k, "Enter a password", "填写密码"), true);
        labelField(k, form, t(k, "Name", "名称"), name);
        labelField(k, form, t(k, "Password", "密码"), pass);
        CheckBox show = check(k, t(k, "Show password", "显示密码"), false);
        show.setOnCheckedChangeListener((v, visible) -> {
            int at = pass.getSelectionStart();
            pass.setTransformationMethod(visible ? HideReturnsTransformationMethod.getInstance()
                                                  : PasswordTransformationMethod.getInstance());
            pass.setSelection(Math.min(Math.max(0, at), pass.length()));
        });
        k.add(form, show, 3);
        sectionLine(k, form);
        TextView summary = status(k, t(k, "Demo only. Nothing is sent.", "仅用于演示，不上传资料。"));
        k.add(form, k.button(t(k, "Check input", "检查填写"), () -> {
            if (name.getText().toString().trim().isEmpty()) {
                name.setError(t(k, "Enter a name first.", "请先填写名称。"));
                name.requestFocus();
            } else if (pass.length() < 6) {
                pass.setError(t(k, "Use at least 6 characters.", "至少填写 6 个字符。"));
                pass.requestFocus();
            } else {
                summary.setText(t(k, "Looks good.", "填写通过。"));
            }
        }, true));
        k.add(form, summary, 6);

        LinearLayout values = k.card(t(k, "Slide and step", "滑动与步进"));
        LinearLayout labelRow = k.row();
        TextView intensity = k.text(t(k, "Intensity", "强度"), 14, k.text);
        TextView percentage = status(k, "66%");
        percentage.setTextColor(k.accentInk);
        percentage.setTypeface(Typeface.MONOSPACE);
        labelRow.addView(intensity, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        labelRow.addView(percentage);
        k.add(values, labelRow, 11);
        k.add(values, k.slider(t(k, "Intensity", "强度"), 100, 66, n -> percentage.setText(n + "%")), 1);
        sectionLine(k, values);
        int[] value = {4};
        TextView quantity = status(k, "");
        quantity.setGravity(Gravity.CENTER);
        quantity.setMinHeight(k.dp(38));
        quantity.setBackground(k.panel(12, k.field));
        Runnable update = () -> quantity.setText(t(k, "Quantity: ", "数量：") + value[0]);
        pair(k, values,
                k.button(t(k, "Decrease", "减少"), () -> { value[0] = Math.max(0, value[0] - 1); update.run(); }),
                k.button(t(k, "Increase", "增加"), () -> { value[0] = Math.min(20, value[0] + 1); update.run(); }));
        k.add(values, quantity, 8);
        update.run();

        LinearLayout pickers = k.card(t(k, "Pick a date, time or city", "选择日期、时间和城市"));
        Calendar date = Calendar.getInstance();
        TextView dateValue = status(k, "");
        DateFormat dateFormat = DateFormat.getDateTimeInstance(DateFormat.MEDIUM, DateFormat.SHORT,
                k.zh ? Locale.SIMPLIFIED_CHINESE : Locale.ENGLISH);
        Runnable updateDate = () -> dateValue.setText(dateFormat.format(new Date(date.getTimeInMillis())));
        updateDate.run();
        pair(k, pickers, k.button(t(k, "Choose date", "选择日期"), () -> {
            DatePickerDialog dialog = new DatePickerDialog(k.a, (p, y, m, d) -> {
                date.set(Calendar.YEAR, y);
                date.set(Calendar.MONTH, m);
                date.set(Calendar.DAY_OF_MONTH, d);
                updateDate.run();
            }, date.get(Calendar.YEAR), date.get(Calendar.MONTH), date.get(Calendar.DAY_OF_MONTH));
            dialog.show();
        }), k.button(t(k, "Choose time", "选择时间"), () -> {
            TimePickerDialog dialog = new TimePickerDialog(k.a, (p, h, m) -> {
                date.set(Calendar.HOUR_OF_DAY, h);
                date.set(Calendar.MINUTE, m);
                updateDate.run();
            }, date.get(Calendar.HOUR_OF_DAY), date.get(Calendar.MINUTE),
                    android.text.format.DateFormat.is24HourFormat(k.a));
            dialog.show();
        }));
        dateValue.setGravity(Gravity.CENTER_VERTICAL);
        dateValue.setMinHeight(k.dp(38));
        dateValue.setPaddingRelative(k.dp(12), k.dp(7), k.dp(12), k.dp(7));
        dateValue.setTextColor(k.text);
        dateValue.setBackground(k.panel(12, k.field));
        k.add(pickers, dateValue, 7);
        TextView city = status(k, t(k, "City: not selected", "城市：未选择"));
        k.add(pickers, k.button(t(k, "Search cities", "搜索城市"), () -> chooseCity(k, s ->
                city.setText(t(k, "City: ", "城市：") + s))), 9);
        k.add(pickers, city, 5);

        // Stack both short cards in the second column instead of starting a
        // new full-width row below the longest form card. On phones these
        // three cards retain the same natural reading order.
        LinearLayout tools = k.column();
        k.add(tools, values, 0);
        k.add(tools, pickers, 12);
        pairedCards(k, body, form, tools);
    }

    private static void chooseCity(Kit k, Consumer<String> picked) {
        String[] cities = {t(k, "Beijing", "北京"), t(k, "Hong Kong", "香港"), t(k, "Shanghai", "上海"),
                t(k, "Shenzhen", "深圳"), t(k, "Singapore", "新加坡"), t(k, "Tokyo", "东京"),
                t(k, "Seoul", "首尔"), t(k, "Paris", "巴黎")};
        LinearLayout shell = k.card(t(k, "Choose a city", "选择城市"));
        EditText filter = k.input(t(k, "Filter results", "输入城市名称"), false);
        LinearLayout results = k.column();
        android.widget.ScrollView scroll = new android.widget.ScrollView(k.a);
        scroll.setFillViewport(false);
        scroll.addView(results);
        k.add(shell, filter);
        LinearLayout.LayoutParams scrollLp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, k.dp(224));
        scrollLp.topMargin = k.dp(6);
        shell.addView(scroll, scrollLp);
        AlertDialog dlg = glassDialog(k, shell);
        Runnable refresh = () -> {
            String needle = filter.getText().toString().trim().toLowerCase(Locale.ROOT);
            results.removeAllViews();
            for (String city : cities) {
                if (!city.toLowerCase(Locale.ROOT).contains(needle)) continue;
                k.add(results, k.button(city, () -> { picked.accept(city); dlg.dismiss(); }), 4);
            }
            if (results.getChildCount() == 0) note(k, results, "No matching cities.", "没有匹配的城市。");
            scroll.smoothScrollTo(0, 0);
        };
        filter.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int st, int c, int a) {}
            @Override public void onTextChanged(CharSequence s, int st, int before, int c) { refresh.run(); }
            @Override public void afterTextChanged(Editable e) {}
        });
        refresh.run();
    }

    private static void navigation(Kit k, LinearLayout body) {
        LinearLayout tabs = k.card(t(k, "Segmented navigation", "分段导航"));
        String[] labels = {t(k, "Overview", "总览"), t(k, "Devices", "设备"), t(k, "Settings", "设置")};
        TextView selection = status(k, labels[0]);
        k.add(tabs, k.segmented(labels, 0, n -> selection.setText(labels[n])));
        k.add(tabs, selection, 7);

        LinearLayout menus = k.card(t(k, "Menus and shortcuts", "菜单与快捷操作"));
        boolean[] favorite = {false};
        TextView outcome = status(k, t(k, "Not bookmarked.", "未收藏。"));
        TextView more = k.button(t(k, "More actions", "更多操作"), () -> {});
        more.setOnClickListener(anchor -> {
            PopupMenu popup = new PopupMenu(k.a, anchor);
            popup.getMenu().add(0, 1, 0, favorite[0] ? t(k, "Remove bookmark", "取消收藏") : t(k, "Add bookmark", "添加收藏"));
            popup.getMenu().addSubMenu(t(k, "More", "更多")).add(0, 2, 0, t(k, "Copy name", "复制名称"));
            popup.setOnMenuItemClickListener(item -> {
                if (item.getItemId() == 1) {
                    favorite[0] = !favorite[0];
                    outcome.setText(favorite[0] ? t(k, "Bookmarked.", "已收藏。") : t(k, "Not bookmarked.", "未收藏。"));
                    return true;
                }
                if (item.getItemId() == 2) {
                    android.content.ClipboardManager cb = (android.content.ClipboardManager)
                            k.a.getSystemService(android.content.Context.CLIPBOARD_SERVICE);
                    if (cb != null) cb.setPrimaryClip(android.content.ClipData.newPlainText("CaesarUI", "CaesarUI"));
                    outcome.setText(t(k, "Name copied.", "已复制名称。"));
                    return true;
                }
                return false;
            });
            popup.show();
        });
        k.add(menus, more);
        k.add(menus, outcome);
        k.add(menus, disclosure(k, t(k, "Device tree", "设备树"),
                t(k, "This device\nLocal network\nRecent connections", "本机\n局域网\n最近连接")));
        pairedCards(k, body, tabs, menus);
    }

    private static LinearLayout disclosure(Kit k, String label, String description) {
        LinearLayout column = k.column();
        TextView detail = k.text(description, 15, k.muted);
        detail.setVisibility(View.GONE);
        TextView toggle = k.button("", () -> {});
        Runnable update = () -> {
            boolean expanded = detail.getVisibility() == View.VISIBLE;
            toggle.setText(label + (expanded ? "  −" : "  +"));
            toggle.setSelected(expanded);
            toggle.setContentDescription(label + ", " + (expanded ? t(k, "expanded", "已展开") : t(k, "collapsed", "已收起")));
        };
        toggle.setOnClickListener(v -> {
            boolean show = detail.getVisibility() != View.VISIBLE;
            detail.setVisibility(show ? View.VISIBLE : View.GONE);
            if (show && !k.reduced) {
                detail.setAlpha(0f);
                detail.animate().alpha(1f).setDuration(150).start();
            }
            update.run();
        });
        k.add(column, toggle);
        k.add(column, detail, 6);
        update.run();
        return column;
    }

    private static void layout(Kit k, LinearLayout body) {
        LinearLayout accordions = k.card(t(k, "Collapsible sections", "可折叠区域"));
        k.add(accordions, disclosure(k, t(k, "Spacing", "间距"),
                t(k, "Each card uses a consistent inner margin. Details can open independently.",
                     "卡片使用统一的内边距。每个区域可以单独展开。")));
        k.add(accordions, disclosure(k, t(k, "Glass", "玻璃材质"),
                t(k, "The surface has a soft tint. Text stays sharp because it is drawn above it.",
                     "玻璃底带一点柔和的颜色，文字画在上层，不会一起变糊。")));
        LinearLayout resizable = k.card(t(k, "Adjustable columns", "可调宽度的分栏"));
        TextView left = k.text(t(k, "Left", "左侧"), 15, k.text);
        TextView right = k.text(t(k, "Right", "右侧"), 15, k.text);
        for (TextView tile : new TextView[]{left, right}) {
            tile.setGravity(Gravity.CENTER);
            tile.setMinHeight(k.dp(62));
            tile.setBackground(k.panel(14, k.field));
        }
        LinearLayout row = k.row();
        LinearLayout.LayoutParams a = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 50f);
        a.setMarginEnd(k.dp(8));
        LinearLayout.LayoutParams b = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 50f);
        row.addView(left, a);
        row.addView(right, b);
        k.add(resizable, row);
        k.add(resizable, k.slider(t(k, "Column width", "分栏宽度"), 60, 30, n -> {
            a.weight = 20f + n;
            b.weight = 80f - n;
            row.requestLayout();
        }));
        pairedCards(k, body, accordions, resizable);
    }

    private static AlertDialog glassDialog(Kit k, LinearLayout panel) {
        AlertDialog dialog = new AlertDialog.Builder(k.a).setView(panel).create();
        dialog.show();
        if (dialog.getWindow() != null) dialog.getWindow().setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
        return dialog;
    }

    private static void feedback(Kit k, LinearLayout body) {
        LinearLayout feedback = k.card(t(k, "Notifications and confirmation", "提示与确认"));
        TextView outcome = status(k, t(k, "No changes made.", "尚未修改。"));
        k.add(feedback, k.button(t(k, "Show notice", "显示提示"),
                () -> k.notice(t(k, "Demo saved.", "演示已保存。"))));
        k.add(feedback, k.button(t(k, "Open confirmation", "打开确认框"), () -> {
            LinearLayout panel = k.card(t(k, "Apply changes?", "应用修改？"));
            note(k, panel, "This only changes the demo state.", "只会修改演示状态。");
            AlertDialog dialog = glassDialog(k, panel);
            pair(k, panel,
                    k.button(t(k, "Cancel", "取消"), () -> {
                        outcome.setText(t(k, "No changes made.", "尚未修改。"));
                        dialog.dismiss();
                    }),
                    k.button(t(k, "Apply", "应用"), () -> {
                        outcome.setText(t(k, "Changes applied.", "已应用修改。"));
                        dialog.dismiss();
                    }, true));
        }, true));
        k.add(feedback, outcome);
        k.add(body, feedback);

        LinearLayout slide=k.card(t(k,"Slide to confirm","滑动确认"));
        TextView slideText=status(k,t(k,"Drag from the start and release at the far end.","从起点拖到另一端，再松手确认。"));
        SlideConfirm drag=new SlideConfirm(k,t(k,"Slide to confirm","滑动确认"),()->
            slideText.setText(t(k,"Confirmed by dragging.","已通过拖动确认。")));
        k.add(slide,drag.view());
        k.add(slide,slideText,4);
        k.add(slide,k.button(t(k,"Reset confirmation","重置确认"),()->{
            drag.reset();slideText.setText(t(k,"Drag from the start and release at the far end.","从起点拖到另一端，再松手确认。"));
        }),8);
        k.add(body,slide);

        LinearLayout progress = k.card(t(k, "Progress", "进度"));
        ProgressBar bar = new ProgressBar(k.a, null, android.R.attr.progressBarStyleHorizontal);
        bar.setMax(100);
        bar.setProgress(45);
        bar.setProgressTintList(ColorStateList.valueOf(k.accent));
        bar.setContentDescription(t(k, "Progress", "进度"));
        TextView readout = status(k, "45%");
        k.add(progress, k.slider(t(k, "Adjust progress", "调整进度"), 100, 45, n -> {
            bar.setProgress(n, !k.reduced);
            readout.setText(n + "%");
        }));
        k.add(progress, bar);
        k.add(progress, readout, 2);
        k.add(body, progress);
    }

    private static void accessibility(Kit k, LinearLayout body) {
        LinearLayout card = k.card(t(k, "Try platform accessibility", "试用系统无障碍"));
        note(k, card, "Use TalkBack or Tab to move through these labeled controls.",
                "用 TalkBack 或 Tab 在这些有明确名称的控件间移动。");
        Switch captions = toggle(k, t(k, "Show captions", "显示字幕"), true);
        TextView caption = status(k, t(k, "Captions are on.", "字幕已打开。"));
        captions.setOnCheckedChangeListener((v, checked) -> caption.setText(checked
                ? t(k, "Captions are on.", "字幕已打开。") : t(k, "Captions are off.", "字幕已关闭。")));
        k.add(card, captions);
        k.add(card, caption);
        EditText field = k.input(t(k, "Try the system keyboard", "试用系统键盘"), false);
        labelField(k, card, t(k, "Accessible text field", "可朗读的输入框"), field);
        TextView disabled = k.button(t(k, "Unavailable example", "不可用示例"), () -> {});
        disabled.setAlpha(.55f);
        disabled.setEnabled(false);
        k.add(card, disabled);
        k.add(body, card);

        LinearLayout sample = k.card(t(k, "Contrast and motion", "对比度与动效"));
        note(k, sample, "Change high contrast and reduced motion in Appearance, then return here.",
                "可以在「外观」开启高对比度或减少动效，再回到这里看效果。");
        k.add(sample, status(k, k.mode == 2 ? t(k, "High contrast is on.", "高对比度已开启。")
                : t(k, "High contrast is off.", "高对比度未开启。")));
        k.add(sample, status(k, k.reduced ? t(k, "Motion is reduced.", "已减少动效。")
                : t(k, "Standard motion is on.", "正在使用标准动效。")));
        k.add(sample, disclosure(k, t(k, "Expand a sample", "展开示例"),
                t(k, "This panel respects reduced motion.", "此处会遵循减少动效设置。")));
        k.add(body, sample);
    }
}