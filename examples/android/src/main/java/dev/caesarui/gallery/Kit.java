
package dev.caesarui.gallery;

import android.app.Activity;
import android.content.res.ColorStateList;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.ClipDrawable;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.LayerDrawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.RippleDrawable;
import android.graphics.drawable.StateListDrawable;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.accessibility.AccessibilityNodeInfo;
import android.view.inputmethod.EditorInfo;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.SeekBar;
import android.widget.TextView;
import android.widget.Toast;

import java.util.function.IntConsumer;

/**
 * Native building blocks for the gallery. All dimensions are density-independent;
 * text uses native sp; interactions use standard Android focus and accessibility.
 * Gallery cards share an optical backdrop; control state and text remain native views.
 */
public final class Kit {
    public final Activity a;
    public final boolean zh, reduced;
    public final int mode, accent;
    public final int bg, surface, field, text, muted, border;
    public final int accentInk, onAccent;
    final GlassScene scene;
    private final int primaryFill, primaryInk, selectionFill, selectionInk, controlFill, inputFill, segmentFill, quietEdge;
    private final Typeface medium = android.os.Build.VERSION.SDK_INT >= 28
            ? Typeface.create(Typeface.DEFAULT, 600, false)
            : Typeface.create("sans-serif-medium", Typeface.NORMAL);
    private static final int MIN_TOUCH = 48, GAP = 10, SECTION_SIDE = 16;

    public Kit(Activity a, boolean zh, int mode, int accent, boolean reduced) {
        this.a = a;
        this.zh = zh;
        this.mode = Math.max(0, Math.min(mode, 2));
        this.reduced = reduced || this.mode == 2;
        boolean dark = this.mode != 1;
        boolean high = this.mode == 2;
        bg = high ? rgb(0x000000) : dark ? rgb(0x0F1219) : rgb(0xF4F6FA);
        surface = high ? rgb(0x111111) : dark ? rgb(0x1A1E28) : rgb(0xFFFFFF);
        field = high ? rgb(0x202020) : dark ? rgb(0x2B313F) : rgb(0xEBEFF6);
        text = high ? Color.WHITE : dark ? rgb(0xF5F7FC) : rgb(0x181F2F);
        muted = high ? rgb(0xE8E8E8) : dark ? rgb(0xABB7CC) : rgb(0x546178);
        border = high ? rgb(0xE0E0E0) : dark ? rgb(0x485063) : rgb(0xCED5E1);
        this.accent = high ? rgb(0x5DF8FF) : accent == 0 ?
                (dark ? rgb(0x86C0FF) : rgb(0x2061D7)) : (0xFF000000 | accent);
        accentInk = legible(this.accent, field, text, 4.5);
        onAccent = luminance(this.accent) > .17913 ? Color.BLACK : Color.WHITE;
        // Accent-derived pastel never substitutes a hard-coded hue: blue,
        // copper, violet and custom accents all keep their own character.
        int wash = dark ? rgb(0xCAD5E8) : rgb(0xE4ECFA);
        primaryFill = high ? this.accent : mix(this.accent, wash, dark ? .39 : .29);
        primaryInk = luminance(primaryFill) > .17913 ? Color.BLACK : Color.WHITE;
        selectionFill = high ? this.accent : mix(primaryFill, wash, .12);
        selectionInk = luminance(selectionFill) > .17913 ? Color.BLACK : Color.WHITE;
        controlFill = high ? field : mix(field, surface, dark ? .15 : .32);
        inputFill = high ? field : mix(field, bg, dark ? .48 : .28);
        segmentFill = high ? field : mix(field, surface, dark ? .32 : .42);
        quietEdge = high ? border : mix(border, surface, dark ? .24 : .28);
        scene=new GlassScene(this);
    }

    public int dp(float logical) {
        return Math.round(logical * a.getResources().getDisplayMetrics().density);
    }
    public String tr(String en, String zh) { return this.zh ? zh : en; }

    public TextView text(String content, float sp, int color) {
        TextView v = new TextView(a);
        v.setText(content);
        v.setTextSize(sp);
        v.setTextColor(color);
        v.setGravity(Gravity.START | Gravity.CENTER_VERTICAL);
        v.setLineSpacing(dp(1), 1f);
        // Keep system font scaling; tracking is optical and small enough to
        // preserve Chinese labels and translated strings at large font sizes.
        if (sp >= 20) v.setLetterSpacing(zh ? 0f : -.015f);
        return v;
    }

    public LinearLayout column() {
        LinearLayout v = new LinearLayout(a);
        v.setOrientation(LinearLayout.VERTICAL);
        return v;
    }

    public LinearLayout row() {
        LinearLayout v = new LinearLayout(a);
        v.setOrientation(LinearLayout.HORIZONTAL);
        v.setGravity(Gravity.CENTER_VERTICAL);
        return v;
    }

    public LinearLayout card(String title) {
        LinearLayout v = new GlassLight.PanelLayout(this);
        v.setOrientation(LinearLayout.VERTICAL);
        v.setBackground(scene.panel(v,22,false));
        v.setPaddingRelative(dp(SECTION_SIDE), dp(16), dp(SECTION_SIDE), dp(16));
        if (title != null && !title.isEmpty()) {
            TextView heading = text(title, 17, text);
            heading.setTypeface(medium);
            if (android.os.Build.VERSION.SDK_INT >= 28) heading.setAccessibilityHeading(true);
            v.addView(heading, new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        }
        return v;
    }

    public void add(LinearLayout parent, View child) { add(parent, child, GAP); }

    public void add(LinearLayout parent, View child, int gapDp) {
        ViewGroup.LayoutParams current = child.getLayoutParams();
        boolean vertical = parent.getOrientation() == LinearLayout.VERTICAL;
        LinearLayout.LayoutParams p = current instanceof LinearLayout.LayoutParams
                ? (LinearLayout.LayoutParams) current
                : current == null
                ? new LinearLayout.LayoutParams(vertical ? ViewGroup.LayoutParams.MATCH_PARENT
                : ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT)
                : new LinearLayout.LayoutParams(current);
        if (parent.getChildCount() > 0) {
            if (vertical) p.topMargin += dp(gapDp);
            else p.setMarginStart(p.getMarginStart() + dp(gapDp));
        }
        parent.addView(child, p);
    }

    public TextView button(String label, Runnable action) { return button(label, action, false); }

    public TextView button(String label, Runnable action, boolean primary) {
        Button button = new Button(a);
        button.setAllCaps(false);
        button.setText(label);
        button.setTextSize(15);
        button.setTypeface(medium);
        button.setLetterSpacing(zh ? 0f : .008f);
        final int ink = primary ? primaryInk : text;
        final int fill = primary ? primaryFill : controlFill;
        final int rim = primary ? mix(fill, ink, mode == 2 ? 0 : .12) : quietEdge;
        button.setTextColor(new ColorStateList(
                new int[][]{new int[]{-android.R.attr.state_enabled}, new int[0]},
                new int[]{muted, ink}));
        button.setMinHeight(dp(MIN_TOUCH));
        button.setMinimumHeight(dp(MIN_TOUCH));
        button.setMinimumWidth(dp(MIN_TOUCH));
        button.setPaddingRelative(dp(15), dp(7), dp(15), dp(7));
        button.setGravity(Gravity.CENTER);
        button.setStateListAnimator(null);
        button.setBackground(control(15, fill, rim, ink));
        button.setEnabled(action != null);
        if (action != null) button.setOnClickListener(v -> action.run());
        if (!reduced && action != null) {
            // Deliberately leave the native ripple/focus semantics intact.
            // The motion is opt-in and does not change the actual hit rectangle.
            button.setOnTouchListener((v, ev) -> {
                switch (ev.getActionMasked()) {
                    case android.view.MotionEvent.ACTION_DOWN:
                        v.animate().scaleX(.981f).scaleY(.981f).setDuration(80).start();
                        break;
                    case android.view.MotionEvent.ACTION_UP:
                    case android.view.MotionEvent.ACTION_CANCEL:
                        v.animate().scaleX(1f).scaleY(1f).setDuration(150).start();
                        break;
                    default: break;
                }
                return false;
            });
        }
        return button;
    }

    public EditText input(String hint, boolean password) {
        EditText edit = new EditText(a);
        edit.setHint(hint);
        edit.setTextSize(16);
        edit.setTextColor(text);
        edit.setHintTextColor(muted);
        edit.setSingleLine(true);
        edit.setSelectAllOnFocus(false);
        edit.setMinHeight(dp(52));
        edit.setGravity(Gravity.START | Gravity.CENTER_VERTICAL);
        edit.setPaddingRelative(dp(16), dp(10), dp(16), dp(10));
        edit.setInputType(InputType.TYPE_CLASS_TEXT | (password
                ? InputType.TYPE_TEXT_VARIATION_PASSWORD : InputType.TYPE_TEXT_FLAG_CAP_SENTENCES));
        edit.setImeOptions(EditorInfo.IME_ACTION_DONE);
        StateListDrawable readiness = new StateListDrawable();
        readiness.addState(new int[]{android.R.attr.state_focused},
                glass(15, mode == 2 ? inputFill : mix(inputFill, surface, .36), accentInk, 2));
        readiness.addState(new int[0], glass(15, inputFill, quietEdge, mode == 2 ? 2 : 1));
        edit.setBackground(readiness);
        return edit;
    }

    public SeekBar slider(String label, int max, int value, IntConsumer onChange) {
        SeekBar v = new SeekBar(a);
        v.setContentDescription(label);
        v.setMinimumHeight(dp(48));
        v.setPadding(dp(14), 0, dp(14), 0);
        v.setMax(Math.max(1, max));
        v.setProgress(Math.max(0, Math.min(value, v.getMax())));
        v.setProgressDrawable(sliderTrack());
        v.setSplitTrack(false);
        sliderMaterial(v, SliderMaterial.LIQUID);
        v.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar bar, int progress, boolean fromUser) {
                if (onChange != null) onChange.accept(progress);
            }
            @Override public void onStartTrackingTouch(SeekBar bar) {}
            @Override public void onStopTrackingTouch(SeekBar bar) {}
        });
        return v;
    }

    public LinearLayout segmented(String[] labels, int selected, IntConsumer onChange) {
        LinearLayout row = row();
        row.setPadding(dp(4), dp(3), dp(4), dp(3));
        row.setBackground(glass(18, segmentFill, quietEdge, mode == 2 ? 2 : 1));
        for (int i = 0; i < labels.length; i++) {
            int index = i;
            TextView v = button(labels[i], () -> {
                for (int n = 0; n < row.getChildCount(); n++) row.getChildAt(n).setSelected(n == index);
                if (onChange != null) onChange.accept(index);
            });
            v.setPaddingRelative(dp(5), dp(5), dp(5), dp(5));
            v.setTextColor(new ColorStateList(
                    new int[][]{ new int[]{android.R.attr.state_selected}, new int[0] },
                    new int[]{selectionInk, text}));
            StateListDrawable faces = new StateListDrawable();
            faces.addState(new int[]{android.R.attr.state_selected},
                    control(14, selectionFill, mix(selectionFill, selectionInk, .11), selectionInk));
            faces.addState(new int[0], control(14, Color.TRANSPARENT, Color.TRANSPARENT, text));
            v.setBackground(faces);
            v.setAccessibilityDelegate(new View.AccessibilityDelegate() {
                @Override public void onInitializeAccessibilityNodeInfo(View host, AccessibilityNodeInfo info) {
                    super.onInitializeAccessibilityNodeInfo(host, info);
                    info.setCollectionItemInfo(AccessibilityNodeInfo.CollectionItemInfo.obtain(
                            0, 1, index, 1, false, host.isSelected()));
                }
            });
            v.setSelected(i == selected);
            LinearLayout.LayoutParams weights = new LinearLayout.LayoutParams(0, -2, 1);
            if (i > 0) weights.setMarginStart(dp(3));
            row.addView(v, weights);
        }
        row.setAccessibilityDelegate(new View.AccessibilityDelegate() {
            @Override public void onInitializeAccessibilityNodeInfo(View host, AccessibilityNodeInfo info) {
                super.onInitializeAccessibilityNodeInfo(host, info);
                info.setCollectionInfo(AccessibilityNodeInfo.CollectionInfo.obtain(1, labels.length,
                        false, AccessibilityNodeInfo.CollectionInfo.SELECTION_MODE_SINGLE));
            }
        });
        return row;
    }

    public Drawable panel(int radiusDp, int color) {
        return glass(radiusDp, color, border, mode == 2 ? 2 : 1);
    }

    public Drawable interactive(int radiusDp, int color) {
        return control(radiusDp, color, quietEdge, color == accent ? onAccent : text);
    }

    private Drawable control(int radiusDp, int color, int rim, int ink) {
        StateListDrawable states = new StateListDrawable();
        final boolean transparent = Color.alpha(color) == 0;
        final int focusEdge = transparent ? accentInk : legible(accentInk, color, ink, 3);
        states.addState(new int[]{-android.R.attr.state_enabled},
                glass(radiusDp, transparent ? color : mix(color, bg, .45),
                        transparent ? rim : mix(rim, bg, .45), 1));
        if (reduced) states.addState(new int[]{android.R.attr.state_pressed},
                glass(radiusDp, transparent ? alpha(ink, 32) : mix(color, ink, .14), focusEdge, 2));
        states.addState(new int[]{android.R.attr.state_focused}, glass(radiusDp, color, focusEdge, 2));
        states.addState(new int[0], glass(radiusDp, color, rim, mode == 2 ? 2 : 1));
        // A transparent idle segment still needs an explicit clipped mask,
        // otherwise Android treats the ripple as an unbounded effect.
        return reduced ? states : new RippleDrawable(ColorStateList.valueOf(alpha(ink, 32)),
                states, glass(radiusDp, Color.WHITE, Color.TRANSPARENT, 0));
    }

    public void notice(String content) {
        Toast.makeText(a, content, Toast.LENGTH_SHORT).show();
    }

    private LayerDrawable sliderTrack() {
        final boolean high = mode == 2;
        final int track = high ? border : mix(field, muted, mode == 1 ? .24 : .34);
        final int tint = high ? accent : mix(accent, primaryFill, .52);
        final GradientDrawable base = glass(3, track, Color.TRANSPARENT, 0);
        final GradientDrawable mid = glass(3, mix(track, tint, .42), Color.TRANSPARENT, 0);
        final GradientDrawable head = glass(3, tint, Color.TRANSPARENT, 0);
        final LayerDrawable layers = new LayerDrawable(new Drawable[]{base,
                new ClipDrawable(mid, Gravity.START, ClipDrawable.HORIZONTAL),
                new ClipDrawable(head, Gravity.START, ClipDrawable.HORIZONTAL)});
        layers.setId(0, android.R.id.background);
        layers.setId(1, android.R.id.secondaryProgress);
        layers.setId(2, android.R.id.progress);
        for (int i = 0; i < layers.getNumberOfLayers(); i++) {
            layers.setLayerGravity(i, Gravity.CENTER_VERTICAL | Gravity.FILL_HORIZONTAL);
            layers.setLayerHeight(i, dp(high ? 5 : 4));
        }
        return layers;
    }

    enum SliderMaterial { LIQUID, FROSTED, ACRYLIC, SOLID }

    void sliderMaterial(SeekBar bar, SliderMaterial material) {
        StateListDrawable states = new StateListDrawable();
        states.addState(new int[]{android.R.attr.state_pressed}, thumb(material, true, false));
        states.addState(new int[]{android.R.attr.state_focused}, thumb(material, false, true));
        states.addState(new int[0], thumb(material, false, false));
        bar.setThumb(states);
        bar.setThumbOffset(dp(17));
    }

    private GradientDrawable thumb(SliderMaterial material, boolean pressed, boolean focused) {
        if(mode != 2 && material == SliderMaterial.SOLID){
            GradientDrawable d=new GradientDrawable();
            d.setColor(mode==1?Color.WHITE:mix(surface,Color.WHITE,pressed?.92:.83));
            d.setCornerRadius(dp(13));
            d.setStroke(dp(focused?2:1),focused?accentInk:mix(border,text,mode==1?.34:.16));
            d.setSize(dp(34),dp(23));
            return d;
        }
        final int lens = mode == 2 ? bg : mix(surface, Color.WHITE, mode == 1 ? .30 : .21);
        final int density=material==SliderMaterial.FROSTED?209:material==SliderMaterial.ACRYLIC?237:184;
        final int face=material==SliderMaterial.ACRYLIC?mix(lens,accent,.12):lens;
        final int fill=mode==2?lens:alpha(face,pressed?density-74:density);
        final int rim = focused ? accentInk : mix(border, Color.WHITE, mode == 2 ? 1 : mode == 1 ? .12 : .53);
        GradientDrawable d = glass(13, fill, rim, focused || mode == 2 ? 2 : 1);
        d.setSize(dp(34), dp(23));
        return d;
    }

    private GradientDrawable glass(int radiusDp, int fill, int rim, int strokeDp) {
        int top = mode == 2 ? fill : alpha(mix(fill, Color.WHITE, mode == 1 ? .035 : .065), Color.alpha(fill));
        int bottom = mode == 2 ? fill : alpha(mix(fill, Color.BLACK, mode == 1 ? .018 : .08), Color.alpha(fill));
        GradientDrawable d = new GradientDrawable(GradientDrawable.Orientation.TL_BR, new int[]{top, bottom});
        d.setCornerRadius(dp(radiusDp));
        if (strokeDp > 0 && Color.alpha(rim) > 0) d.setStroke(Math.max(1, dp(strokeDp)), rim);
        return d;
    }

    private static int rgb(int value) { return 0xFF000000 | value; }
    private static int alpha(int color, int alpha) { return (alpha << 24) | (color & 0x00FFFFFF); }

    static int mix(int from, int to, double t) {
        return Color.argb(
                (int) Math.round(Color.alpha(from) + (Color.alpha(to) - Color.alpha(from)) * t),
                (int) Math.round(Color.red(from) + (Color.red(to) - Color.red(from)) * t),
                (int) Math.round(Color.green(from) + (Color.green(to) - Color.green(from)) * t),
                (int) Math.round(Color.blue(from) + (Color.blue(to) - Color.blue(from)) * t));
    }

    private static double channel(int v) {
        double normalized = v / 255.0;
        return normalized <= .04045 ? normalized / 12.92 : Math.pow((normalized + .055) / 1.055, 2.4);
    }

    private static double luminance(int c) {
        return .2126 * channel(Color.red(c)) + .7152 * channel(Color.green(c)) + .0722 * channel(Color.blue(c));
    }

    private static double contrast(int a, int b) {
        double x = luminance(a), y = luminance(b);
        return (Math.max(x, y) + .05) / (Math.min(x, y) + .05);
    }

    private static int legible(int color, int on, int ink, double minimum) {
        for (int i = 0; i <= 20; i++) {
            int candidate = mix(color, ink, i / 20.0);
            if (contrast(candidate, on) >= minimum) return candidate;
        }
        return ink;
    }
}
