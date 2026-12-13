#pragma once

// Header-only controls. Width is in screen pixels (0 fills the available
// region). Animation state is scoped to the ImGui window and ID stack.
#include <caesarui/components.hpp>
#include <caesarui/preferences.hpp>
#include <caesarui/surface.hpp>
#include <algorithm>
#include <cmath>
#include <imgui_internal.h> // Check disabled state during a captured release.

namespace caesarui {
namespace instrument_detail {
using namespace component_detail;

inline float Clamp01(float x) { return std::clamp(x, 0.f, 1.f); }
inline float Width(float w) {
    return (std::max)(1.f, w > 0 && std::isfinite(w) ? w : ImGui::GetContentRegionAvail().x);
}
inline bool Still(bool reduced) { return reduced || ReducedMotion() || HighContrast(); }

// Unlike Motion (normalised values), position and speed may span many cells.
inline ice_glass::Spring Track(const char* key, float target, bool snap,
                               float frequency, float damping) {
    ImGui::PushID(key);
    auto* state = ImGui::GetStateStorage();
    const auto x = ImGui::GetID("x"), v = ImGui::GetID("v");
    ice_glass::Spring motion{state->GetFloat(x, target), state->GetFloat(v)};
    motion.tick(target, ImGui::GetIO().DeltaTime, snap, frequency, damping);
    if (std::abs(motion.x - target) < .0001f && std::abs(motion.v) < .001f)
        motion = {target, 0.f};
    state->SetFloat(x, motion.x);
    state->SetFloat(v, motion.v);
    ImGui::PopID();
    return motion;
}

inline bool Focused() {
    return ImGui::IsItemFocused() && ImGui::IsWindowFocused() && !ImGui::GetIO().WantTextInput;
}

// Shortcut() also respects BeginDisabled and reserves these keys against
// normal spatial navigation. Only register them for the focused item.
inline bool Key(ImGuiKey key) { return ImGui::Shortcut(key, ImGuiInputFlags_Repeat); }

inline void Label(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 color, const char* text,
                  float align = .5f) {
    if (!text || b.x <= a.x || b.y <= a.y) return;
    const auto size = ImGui::CalcTextSize(text, nullptr, true);
    const float spare = (std::max)(0.f, b.x - a.x - size.x);
    dl->PushClipRect(a, b, true);
    dl->AddText({std::round(a.x + spare * align), std::round((a.y + b.y - size.y) * .5f)},
                color, text, End(text));
    dl->PopClipRect();
}

inline void Tick(ImDrawList* dl, ImVec2 c, float s, ImU32 ink) {
    const ImVec2 line[] = {{c.x-6*s,c.y}, {c.x-2*s,c.y+4*s}, {c.x+6*s,c.y-5*s}};
    dl->AddPolyline(line, 3, ink, 0, 2*s);
}

// Native SliderFloat owns the stable grab rectangle, activation and gamepad
// behaviour. Normalisation avoids format rounding and extreme-value overflows.
inline bool SliderHit(float& value, float low, float high, float w, float h, float grab) {
    const bool enabled = std::isfinite(low) && std::isfinite(high) && high > low;
    const double range = double(high) - double(low);
    float t = enabled && std::isfinite(value) ? Clamp01(float((double(value)-low)/range)) : 0;
    ImGui::BeginDisabled(!enabled);
    ImGui::SetNextItemWidth(w);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {0, (h - ImGui::GetFontSize())*.5f});
    ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, grab);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.f);
    bool edited = ImGui::SliderFloat("##track", &t, 0, 1, "%.3f",
                                    ImGuiSliderFlags_NoRoundToFormat | ImGuiSliderFlags_NoInput);
    ImGui::PopStyleVar(3);
    if (Focused() && !ImGui::IsMouseDown(0)) {
        const float old = t;
        if (!ImGui::IsItemActive()) {
            if (Key(ImGuiKey_LeftArrow)) t -= .01f;
            if (Key(ImGuiKey_RightArrow)) t += .01f;
        }
        if (Key(ImGuiKey_PageDown)) t -= .1f;
        if (Key(ImGuiKey_PageUp)) t += .1f;
        if (Key(ImGuiKey_Home)) t = 0;
        if (Key(ImGuiKey_End)) t = 1;
        t = Clamp01(t);
        edited |= t != old;
    }
    ImGui::EndDisabled();
    if (!edited || !enabled) return false;
    const float next = t <= 0 ? low : t >= 1 ? high : float(low + range*t);
    if (next == value) return false;
    value = next;
    return true;
}

// Bend only the rail and ruler ticks. The cap has zero displacement and zero
// slope at its boundary. The same mapping works without a framebuffer copy.
struct Lens {
    float x, y, rx, ry, strength;
    ImVec2 warp(float px, float py) const {
        const float dx = px - x, dy = py - y;
        const float u = dx / rx, v = dy / ry;
        const float t = (std::max)(0.f, 1 - u*u - v*v);
        const float scale = 1 + strength*t*t;
        return {x + dx*scale, y + dy*scale};
    }
    void rail(ImDrawList* dl, float left, float right, float radius, ImU32 fill, ImU32 rest) const {
        if (!(radius>0.f && right>=left)) return;
        if(PaintPart(dl,{left-radius,y-radius},{right+radius,y+radius},radius,rest,SurfacePart::Track)){
            // The accent is the value indicator, independent of track finish.
            if(x>left)dl->AddRectFilled({left-radius,y-radius},{(std::min)(right+radius,x+radius),y+radius},fill,radius);
            return;
        }
        // One continuous antialiased contour instead of separate strips.
        // Color is split by scissor, so the join has no AA seam or overlap.
        ImVec2 contour[64];
        int n=0;
        const auto point=[&](float px,float py){contour[n++]=warp(px,py);};
        const float lo=std::clamp(x-rx,left,right);
        const float hi=std::clamp(x+rx,left,right);
        constexpr float pi=3.14159265358979323846f;
        constexpr int steps=18, cap=12;
        const auto capPoints=[&](float center,float angle){
            for(int k=0;k<=cap;++k) {
                const float a=angle+pi*k/cap;
                point(center+radius*std::cos(a),y+radius*std::sin(a));
            }
        };
        for(int k=0;k<=steps;++k) {
            const float p=std::lerp(lo,hi,float(k)/steps);
            if(hi>lo && p>left && p<right) point(p,y-radius);
        }
        capPoints(right,-pi*.5f);
        for(int k=steps;k>=0;--k) {
            const float p=std::lerp(lo,hi,float(k)/steps);
            if(hi>lo && p>left && p<right) point(p,y+radius);
        }
        capPoints(left,pi*.5f);
        const auto a=dl->GetClipRectMin(),b=dl->GetClipRectMax();
        const auto half=[&](float l,float r,ImU32 ink){
            if(r<=l) return;
            dl->PushClipRect({l,a.y},{r,b.y},true);
            if(strength>.001f) dl->AddConcavePolyFilled(contour,n,ink);
            else dl->AddRectFilled({left-radius,y-radius},{right+radius,y+radius},ink,radius);
            dl->PopClipRect();
        };
        const float split=std::clamp(std::round(x),a.x,b.x);
        const float edge=radius*(1.f+strength)+2.f;
        // At the ends, give the corresponding round cap to its rail.
        if(x<=left+.25f) half(a.x,b.x,rest);
        else if(x>=right-.25f) half(a.x,b.x,fill);
        else {
            half((std::max)(a.x,left-edge),split,fill);
            half(split,(std::min)(b.x,right+edge),rest);
        }
    }
};

inline void LensThumb(ImDrawList* dl,ImVec2 a,ImVec2 b,float radius,float hover,float hold) {
    if(HighContrast()) {
        GlassSurface(dl,a,b,radius,Paint(Color(ImGuiCol_WindowBg)),Paint(Color(ImGuiCol_NavCursor)),0,0,1,SurfacePart::Thumb);
        return;
    }
    const auto white=ImVec4(1,1,1,1);
    const auto* scope=MaterialScope::Current(SurfacePart::Thumb);
    // Solid is a surface finish, not the inverse of the foreground color.
    // Use white as the light-theme component color; explicit fills still win.
    const auto tint=scope
        ? (scope->frame.light && scope->style.Material()==CardMaterial::Solid
            ? white : Mix(Color(ImGuiCol_ChildBg),Color(ImGuiCol_Text),.78f+.10f*hold))
        : Mix(Color(ImGuiCol_ChildBg),white,.20f+.10f*hold);
    const auto edge=Mix(Color(ImGuiCol_Border),white,.35f+.21f*hold);
    GlassSurface(dl,a,b,radius,Paint(Fade(tint,std::lerp(.56f,.35f,hold))),
                 Paint(Fade(edge,.86f)),hover,hold,.70f,SurfacePart::Thumb);
}
inline bool OpaqueSelectionLens() {
    const auto* scope=MaterialScope::Current(SurfacePart::Selection);
    return HighContrast() || (scope && (scope->frame.highContrast ||
                                      scope->style.Material()==CardMaterial::Solid));
}
inline void ClearSelectionLens(ImDrawList* dl,ImVec2 a,ImVec2 b,float radius,float press,
                               ImVec4 base,float idleRadius,std::optional<float> tintOverride={},
                               float opticsGain=1.f,float lowerOverhang=0.f) {
    const auto* scope=MaterialScope::Current(SurfacePart::Selection);
    const auto border=Color(ImGuiCol_Border);
    if(OpaqueSelectionLens()){
        FillPart(dl,a,b,Paint(base),radius,SurfacePart::Selection);
        if(HighContrast())dl->AddRect(a,b,Paint(border),radius,0,2*Scale());
        return;
    }
    const float requested=tintOverride.value_or(0.f);
    const float tint=std::isfinite(requested)?std::clamp(requested,0.f,1.f):0.f;
    if(!scope){
        if(tint>0.f)dl->AddRectFilled(a,b,Paint(Fade(base,tint)),radius);
        dl->AddRect(a,b,Paint(Fade(border,.72f+.24f*press)),radius,0,Scale());
        return;
    }
    const auto spec=Resolve(scope->style,scope->frame.materials);
    const float scale=material_detail::scale(scope->frame.dpi);
    GlassPatch p=scope->style.Overrides();
    p.veil=tint;p.frost=0.f;p.paint.fill=SurfaceColor::Component();
    const float limit=.58f*idleRadius/scale;
    p.refraction=std::clamp(spec.refraction,-limit,limit)*(1.f+1.75f*press)*opticsGain;
    // No pointer glow/distortion while merely hovering this selection.
    p.pointerBend=spec.pointerBend*press*opticsGain*opticsGain*opticsGain;
    p.gloss=std::clamp(spec.gloss+.28f*press*opticsGain,0.f,2.5f);
    p.paint.borderWidth=(std::max)(.7f,spec.borderWidth);
    // While pressed the rim must sample the glyphs just drawn beneath it,
    // even if the resting lens was set to sample only the wallpaper.
    const auto source=press>.001f?GlassBackdrop::Content:scope->style.Backdrop();
    const auto k=scope->style.Material();
    const auto style=k==CardMaterial::Frosted?SurfaceStyle::Frosted(p,source):
                     k==CardMaterial::Acrylic?SurfaceStyle::Acrylic(p,source):
                     SurfaceStyle::Liquid(p,source);
    scope->frame.PaintOn(dl,a,b,radius/scale,style,
        {.press=press,.base=base,.part=SurfacePart::Selection,.clearCenter=true,
         .lowerOverhang=lowerOverhang});
}
} // namespace instrument_detail

// Continuous horizontal slider. Supply the caption and formatted value
// separately so the control also fits rows, toolbars and compact panels.
inline bool Slider(const char* id, float& value, float low, float high,
                   float width = 0, bool reducedMotion = false) {
    using namespace instrument_detail;
    const float w = Width(width), h = ImGui::GetFrameHeight(), s = Scale();
    if (w < 12*s) { ImGui::Dummy({w,h}); return false; }
    ImGui::PushID(id);
    const float grab = (std::min)(w*.32f, 40*s);
    const bool changed = SliderHit(value,low,high,w,h,grab);
    if (ImGui::IsItemVisible()) {
        const bool still = Still(reducedMotion);
        const bool active = ImGui::IsItemActive(), hover = ImGui::IsItemHovered();
        const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        const float t = std::isfinite(value) && high > low && std::isfinite(high) && std::isfinite(low)
                      ? Clamp01(float((double(value)-low)/(double(high)-low))) : 0;
        const auto glide = Track("slide",t,still,56,.92f);
        const float hold = Clamp01(Track("hold",active ? 1.f : 0.f,still,29,.85f).x);
        const float hot = Motion("hover",hover ? 1.f : 0.f,still);
        const float travel = (std::max)(1.f,b.x-a.x-grab-4);
        const float speed = Clamp01(std::abs(glide.v)*travel/(1800*s));
        const float rx = (std::min)(w*.48f, grab*.47f*(1+.04f*hot+.14f*hold+.05f*speed));
        const float ry = (std::min)(h*.48f, (11+.5f*hot+2*hold-.6f*speed)*s);
        const float cx = a.x + grab*.5f + 2 + travel*Clamp01(glide.x);
        const float cy = (a.y+b.y)*.5f;
        auto* dl = ImGui::GetWindowDrawList();
        const float radius = (std::min)(4.5f*s, w*.18f);
        const Lens lens{cx,cy,rx,ry,HighContrast()||MaterialScope::Current(SurfacePart::Thumb)?0.f:.09f+.16f*hold};
        const auto track = HighContrast() ? Color(ImGuiCol_Border) :
            Mix(Color(ImGuiCol_FrameBg),Color(ImGuiCol_Text),.14f);
        lens.rail(dl,a.x+radius,b.x-radius,radius,Paint(AccentColor()),Paint(track));
        const ImVec2 tl{cx-rx,cy-ry}, br{cx+rx,cy+ry};
        LensThumb(dl,tl,br,ry,hot,hold);
        if (Focused() && ImGui::GetIO().NavVisible)
            dl->AddRect({tl.x-3*s,tl.y-3*s},{br.x+3*s,br.y+3*s},
                        ImGui::GetColorU32(ImGuiCol_NavCursor),ry+3*s,0,2*s);
        if (hover || active) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    }
    ImGui::PopID();
    return changed;
}

// One tab stop. Drag the lens to preview a choice, then release to commit.
// Once captured, the drag follows X even below the bar. Left/Right and Home/End commit directly.
inline bool Segmented(const char* id, int& selected, const char* const* labels, int count,
                      float width = 0, bool reducedMotion = false) {
    using namespace instrument_detail;
    if (!labels || count <= 0) return false;
    const float s = Scale(), w = Width(width), h = ImGui::GetFrameHeight();
    const float cell = w / count;
    if (cell < 6*s) { ImGui::Dummy({w,h}); return false; }
    ImGui::PushID(id);
    const bool fired = Target("##segments",{w,h},false);
    const bool held = ImGui::IsItemActive() && ImGui::IsMouseDown(0);
    const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    const auto& io = ImGui::GetIO();
    const int previous = selected;
    const float mouse = ImGui::IsMousePosValid() ? (io.MousePos.x-a.x)/cell : -1;
    const int target = int(std::clamp(mouse,0.f,float(count-1)));
    auto* state = ImGui::GetStateStorage();
    const auto captureKey = ImGui::GetID("segment-capture");
    const auto dragKey = ImGui::GetID("segment-drag");
    const bool validPointer = ImGui::IsMousePosValid();
    const bool passedSlop = validPointer && std::abs(io.MousePos.x-io.MouseClickedPos[0].x)>4*s;
    const bool captured = state->GetInt(captureKey,-2)==ImGui::GetFrameCount()-1;
    const bool dragging = (captured && state->GetBool(dragKey)) || passedSlop;
    // Button activation still governs taps. A captured horizontal drag
    // commits on release even when the pointer no longer hovers the bar.
    const bool release = ImGui::IsMouseReleased(0) && validPointer;
    const bool dragRelease = captured && dragging && ImGui::IsItemDeactivated() && !(ImGui::GetItemFlags() & ImGuiItemFlags_Disabled);
    if (release && (fired || dragRelease)) selected = target;
    if (held) {
        state->SetInt(captureKey,ImGui::GetFrameCount());
        state->SetBool(dragKey,dragging);
    }
    if (Focused() && !held) {
        if (Key(ImGuiKey_LeftArrow)) selected = selected <= 0 ? count-1 : (std::min)(count-1,selected-1);
        if (Key(ImGuiKey_RightArrow)) selected = selected >= count-1 || selected < 0 ? 0 : selected+1;
        if (Key(ImGuiKey_Home)) selected = 0;
        if (Key(ImGuiKey_End)) selected = count-1;
    }
    if (ImGui::IsItemVisible()) {
        const bool still = Still(reducedMotion);
        const float press = Motion("press",held ? 1.f : 0.f,still);
        const float freePosition = std::clamp(mouse-.5f,0.f,float(count-1));
        // Pull gently toward the current notch without taking the lens away
        // from the pointer. The pull falls to zero at cell boundaries.
        const float gap = freePosition-float(target);
        const float snapped = freePosition-gap*.58f*(1.f-2.f*std::abs(gap));
        const float destination = held && dragging && validPointer ? snapped
                                : float(held && validPointer ? target : std::clamp(selected,0,count-1));
        const auto travel = Track("lens",destination,still,held ? 46.f : 29.f,.75f);
        const float speed = Clamp01(std::abs(travel.v)*.055f);
        const float pad = (std::min)(cell*.2f,3*s);
        const float spread = speed*(std::min)(cell*.13f,10*s);
        const float x = a.x + cell*travel.x;
        const float growX=(std::min)(cell*.075f,7.5f*s)*press;
        const float growTop=std::clamp((h-2*pad)*.165f,2.5f*s,8*s)*press;
        // Slightly overhang the rail underneath without changing the hitbox.
        const float growBottom=(pad+(std::min)(2.2f*s,h*.065f))*press;
        const ImVec2 tl{x+pad-spread-growX, a.y+pad-growTop};
        const ImVec2 br{x+cell-pad+spread+growX, b.y-pad+growBottom};
        auto* dl = ImGui::GetWindowDrawList();
        const auto accent = AccentColor();
        const auto ink = Color(ImGuiCol_Text);
        const auto panel = Color(ImGuiCol_FrameBg);
        const auto edge = Color(ImGuiCol_Border);
        GlassSurface(dl,a,b,h*.5f,Paint(panel),Paint(Fade(edge,HighContrast()?1.f:.47f)),0,0,0,SurfacePart::Track);
        const bool valid = (selected >= 0 && selected < count) || held;
        const bool facesText=press>.001f && !OpaqueSelectionLens();
        const bool opaque=OpaqueSelectionLens();
        const auto lens = HighContrast() ? accent : Mix(accent,ink,.055f);
        const auto paintLens=[&] {
            ClearSelectionLens(dl,tl,br,(br.y-tl.y)*.5f,press,lens,(h-2*pad)*.5f,
                               {},.54f,(std::max)(0.f,br.y-b.y));
        };
        if (valid && !facesText) paintLens();
        for (int i=0;i<count;++i) {
            const ImVec2 start{a.x+cell*i+pad,a.y}, end{a.x+cell*(i+1)-pad,b.y};
            const auto normal = Paint(Mix(ink,panel,.21f));
            if (valid && end.x > tl.x && start.x < br.x) {
                // Clip the two inks into disjoint spans to avoid a double
                // rasterisation halo around glyphs on the selected pill.
                const auto part = [&](float left, float right, ImU32 color) {
                    if (right <= left) return;
                    dl->PushClipRect({left,a.y},{right,b.y},true);
                    Label(dl,start,end,color,labels[i]);
                    dl->PopClipRect();
                };
                part(start.x,tl.x,normal);
                part(tl.x,br.x,Paint(opaque ? Ink(lens) : ink));
                part(br.x,end.x,normal);
            } else Label(dl,start,end,normal,labels[i]);
        }
        if (valid && facesText) paintLens();
        FocusRing(a,b,h*.5f);
    }
    ImGui::PopID();
    return selected != previous;
}

namespace instrument_detail {
inline void OptionLabel(ImDrawList* dl, ImVec2 a, ImVec2 b, const char* text,
                        ImU32 ink, const ImU32* swatches, int index, float alpha = 1) {
    const float s = Scale();
    if (swatches && index >= 0 && b.x-a.x > 36*s) {
        const ImVec2 center{a.x+8*s,(a.y+b.y)*.5f};
        dl->AddCircleFilled(center,7*s,ImGui::GetColorU32(swatches[index],alpha));
        dl->AddCircle(center,7*s,Paint(Fade(Color(ImGuiCol_Text),.24f*alpha)),0,s);
        a.x += 25*s;
    }
    Label(dl,a,b,ink,text,0);
}

// Popup layout stays at final dimensions while its material and rows unfold.
// Native popup ownership handles Escape, click-away, scrolling and focus return.
inline bool SelectImpl(const char* id, int& selected, const char* const* labels,
                       int count, float width, bool reducedMotion, const ImU32* swatches) {
    if (!labels || count <= 0) return false;
    const int previous = selected;
    const bool still = Still(reducedMotion);
    const float s = Scale(), w = Width(width), h = ImGui::GetFrameHeight();
    const float pad = 8*s, gap = 8*s, rowGap = std::round(4*s);
    ImGui::PushID(id);
    const bool pressed = Target("##open",{w,h});
    const bool hover = ImGui::IsItemHovered();
    const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    if (pressed || (Focused() && Key(ImGuiKey_DownArrow))) ImGui::OpenPopup("##options");
    const bool open = ImGui::IsPopupOpen("##options");
    const float hot = Motion("hover",hover?1.f:0.f,still);
    const float press = Motion("press",ImGui::IsItemActive()?1.f:0.f,still);
    const float reveal = Track("reveal",open ? 1.f : 0.f,still,open?25.f:34.f,.76f).x;
    const float t = Clamp01(reveal);
    const auto text = Color(ImGuiCol_Text);
    const auto accent = Color(ImGuiCol_CheckMark);
    const auto border = Color(ImGuiCol_Border);
    if (ImGui::IsItemVisible()) {
        auto* dl = ImGui::GetWindowDrawList();
        const float d = still ? 0.f : (.9f*press-.4f*hot)*s;
        GlassSurface(dl,{a.x+d,a.y+d},{b.x-d,b.y-d},h*.5f,
            Paint(Mix(Color(ImGuiCol_FrameBg),Color(ImGuiCol_FrameBgHovered),hot)),
            Paint(Mix(border,accent,.62f*t)),hot,press,.55f);
        const bool valid = selected >= 0 && selected < count;
        OptionLabel(dl,{a.x+15*s,a.y},{b.x-37*s,b.y},valid ? labels[selected] : "...",
                    Paint(text),swatches,valid ? selected : -1);
        if (w > 20*s) {
            const float angle = reveal*3.14159265f;
            const float sn = std::sin(angle), cs = std::cos(angle);
            const auto p = [&](float x, float y) {
                return ImVec2{b.x+(x*cs-y*sn-19)*s, a.y+h*.5f+(x*sn+y*cs)*s};
            };
            const ImVec2 chevron[] = {p(-5,-2),p(0,3),p(5,-2)};
            dl->AddPolyline(chevron,3,Paint(Mix(text,accent,t)),0,1.8f*s);
        }
        FocusRing(a,b,h*.5f);
    }
    if (open) {
        const auto* viewport = ImGui::GetMainViewport();
        const ImVec2 start{viewport->WorkPos.x+gap,viewport->WorkPos.y+gap};
        const ImVec2 end{start.x+viewport->WorkSize.x-2*gap,start.y+viewport->WorkSize.y-2*gap};
        const int visible = (std::min)(count,8);
        const float desired = 2*pad + h*visible + rowGap*(visible-1);
        const float above = a.y-start.y-gap, below = end.y-b.y-gap;
        const bool up = below < desired && above > below;
        const float ph = (std::min)(desired,(std::max)(2*pad+h,(std::max)(above,below)));
        const float pw = (std::min)((std::max)(w,112*s),(std::max)(1.f,end.x-start.x));
        const float x = std::clamp(a.x,start.x,(std::max)(start.x,end.x-pw));
        const float y = std::clamp(up ? a.y-gap-ph : b.y+gap,start.y,(std::max)(start.y,end.y-ph));
        ImGui::SetNextWindowPos({x,y});
        ImGui::SetNextWindowSize({pw,ph});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{pad,pad});
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,rowGap});
        ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize,0.f);
        const auto flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground;
        if (ImGui::BeginPopup("##options",flags)) {
            auto* dl = ImGui::GetWindowDrawList();
            const auto origin = ImGui::GetWindowPos();
            const auto size = ImGui::GetWindowSize();
            const float cut = size.y*.83f*(1-t);
            const float inset = size.x*.11f*(1-t)*(1-t);
            const ImVec2 tl{origin.x+inset,origin.y+(up?cut:0)};
            const ImVec2 br{origin.x+size.x-inset,origin.y+size.y-(up?0:cut)};
            dl->PushClipRect(viewport->Pos,{viewport->Pos.x+viewport->Size.x,
                                           viewport->Pos.y+viewport->Size.y},false);
            const float opacity = Clamp01(t*3);
            GlassSurface(dl,tl,br,ImGui::GetStyle().PopupRounding,
                         Paint(Fade(Color(ImGuiCol_PopupBg),opacity)),Paint(Fade(border,opacity)),
                         0,0,1.8f,SurfacePart::Popup,opacity);
            dl->PopClipRect();
            dl->PushClipRect(tl,br,true);
            const float rowWidth = (std::max)(1.f,ImGui::GetContentRegionAvail().x);
            // Keep items stationary so keyboard navigation and click targets
            // do not move with the animation. Rows fade in from the attachment.
            for (int i=0; i<count; ++i) {
                ImGui::PushID(i);
                const bool clicked = Target("##option",{rowWidth,h});
                if (i == (selected>=0 && selected<count ? selected : 0)) ImGui::SetItemDefaultFocus();
                const bool focused = ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
                const bool hotRow = ImGui::IsItemHovered() || focused;
                const auto l = ImGui::GetItemRectMin(), r = ImGui::GetItemRectMax();
                const float distance = up ? origin.y+size.y-r.y : l.y-origin.y;
                const float alpha = Clamp01((size.y*t-distance)/(h*.65f));
                if (ImGui::IsItemVisible() && alpha > 0) {
                    if (hotRow || selected == i) {
                        const auto mark = hotRow ? Color(ImGuiCol_HeaderHovered) : Color(ImGuiCol_Header);
                        FillPart(dl,l,r,Paint(Fade(mark,alpha)),ImGui::GetStyle().FrameRounding,SurfacePart::Selection,alpha);
                    }
                    OptionLabel(dl,{l.x+10*s,l.y},{r.x-31*s,r.y},labels[i],
                                Paint(Fade(text,alpha)),swatches,i,alpha);
                    if (selected == i) Tick(dl,{r.x-16*s,l.y+h*.5f},s,Paint(Fade(accent,alpha)));
                    if (focused) dl->AddRect({l.x+s,l.y+s},{r.x-s,r.y-s},Paint(Fade(accent,alpha)),9*s,0,1.5f*s);
                }
                if (clicked && (alpha > .7f || focused)) {
                    selected = i;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::PopID();
            }
            dl->PopClipRect();
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar(3);
    }
    ImGui::PopID();
    return previous != selected;
}
} // namespace instrument_detail

// A short list picker. An index outside the supplied range is unselected.
inline bool Select(const char* id, int& selected, const char* const* labels, int count,
                   float width = 0, bool reducedMotion = false) {
    return instrument_detail::SelectImpl(id,selected,labels,count,width,reducedMotion,nullptr);
}

// Return true once per deliberate gesture. The caller supplies the resulting
// state and caption (e.g. "Send###message" -> "Sent###message"), and chooses
// when to unlock the action. A single click on the rail never confirms.
inline bool SlideToConfirm(const char* label, bool confirmed, float width = 0,
                           bool reducedMotion = false) {
    using namespace instrument_detail;
    const bool still = Still(reducedMotion);
    const float s = Scale(), w = Width(width), h = ImGui::GetFrameHeight() + 14*s;
    if (w < 2*h) { ImGui::Dummy({w,h}); return false; }
    ImGui::PushID(label);
    auto* storage = ImGui::GetStateStorage();
    const auto key = ImGui::GetID("gesture"), origin = ImGui::GetID("origin");
    const auto progress = ImGui::GetID("progress"), last = ImGui::GetID("last");
    const auto& io = ImGui::GetIO();
    const float span = w-h;
    Target("##confirm",{w,h});
    const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    const bool hover = ImGui::IsItemHovered(), held = ImGui::IsItemActive();
    const float cy = (a.y+b.y)*.5f;
    const float start = a.x+h*.5f;
    enum { Idle, Pointer, Keyboard, Latched };
    int mode = storage->GetInt(last,-1) == ImGui::GetFrameCount()-1 ? storage->GetInt(key,Idle) : Idle;
    float fraction = storage->GetFloat(progress,0);
    if (confirmed || !ImGui::IsItemVisible() || ImGui::IsKeyPressed(ImGuiKey_Escape,false)) {
        mode = Idle;
    } else if (ImGui::IsItemActivated()) {
        mode = Idle;
        fraction = 0;
        if (ImGui::IsMouseClicked(0)) {
            const float dx = io.MousePos.x-start, dy = io.MousePos.y-cy;
            if (dx*dx + dy*dy <= h*h*.25f) {
                mode = Pointer;
                storage->SetFloat(origin,io.MousePos.x);
            }
        } else if (Focused()) {
            mode = Keyboard;
        }
    }
    bool fire = false;
    if (mode == Pointer) {
        const bool release = ImGui::IsMouseReleased(0) && ImGui::IsItemDeactivated();
        if ((held || release) && ImGui::IsMousePosValid() && std::abs(io.MousePos.y-cy) <= h) {
            fraction = Clamp01((io.MousePos.x-storage->GetFloat(origin))/span);
            // ImGui rounds incoming pointer coordinates to physical pixels.
            fire = fraction*span >= span-1.f || (release && fraction >= .90f);
        } else mode = Idle;
    } else if (mode == Keyboard && held && Focused()) {
        // The dwell is deliberate even with animations turned off. A long
        // stall or a lost focus event must not complete a short key press.
        fraction += (std::min)(io.DeltaTime,.08f)/.65f;
        fire = fraction >= 1;
    }
    if (fire) mode = Latched;
    else if (!held) mode = Idle;
    const bool done = confirmed || mode == Latched;
    const bool dragging = mode == Pointer || mode == Keyboard;
    fraction = done ? 1.f : dragging ? fraction : 0.f;
    storage->SetInt(key,mode);
    storage->SetFloat(progress,fraction);
    storage->SetInt(last,ImGui::GetFrameCount());
    if (ImGui::IsItemVisible()) {
        const auto position = Track("position",fraction,still || dragging,24,.68f);
        const float p = Clamp01(position.x);
        const float fill = Clamp01(Track("tail",fraction,still,32,.86f).x);
        const float press = Motion("hold",dragging ? 1.f : 0.f,still);
        const float hot = Motion("hot",hover && !done ? 1.f : 0.f,still);
        const float cx = start + p*span;
        auto* dl = ImGui::GetWindowDrawList();
        const auto accent = AccentColor(), text = Color(ImGuiCol_Text);
        const auto ink = Ink(accent);
        const auto edge = Color(ImGuiCol_Border);
        GlassSurface(dl,a,b,h*.5f,Paint(Color(ImGuiCol_FrameBg)),Paint(edge),hot,press,.40f,SurfacePart::Track);
        const float tail = std::clamp(fill,(std::max)(0.f,p-.06f),(std::min)(1.f,p+.06f));
        if (tail > .001f)
            dl->AddRectFilled({a.x+2*s,a.y+2*s},{a.x+h-2*s+span*tail,b.y-2*s},Paint(accent),h*.5f);
        const float radius = h*.5f-(4-hot-press)*s;
        const ImVec4 white(1,1,1,1);
        const auto cap = HighContrast() ? white : Fade(white,1-.44f*press);
        GlassSurface(dl,{cx-radius,cy-radius},{cx+radius,cy+radius},radius,
                     Paint(cap),Paint(Fade(white,.82f)),hot,press,1.05f,SurfacePart::Thumb);
        // Paint the thumb before the label so a Content snapshot never includes its text.
        dl->PushClipRect(done?a:ImVec2{cx+radius,a.y},done?ImVec2{cx-radius,b.y}:b,true);
        const ImVec2 l{a.x+(done?16*s:h+4*s),a.y}, r{b.x-(done?h+4*s:16*s),b.y};
        if (done) {
            Label(dl,l,r,Paint(ink),label);
        } else {
            const float alpha = Clamp01(1-2.5f*p);
            Label(dl,l,r,Paint(Fade(text,alpha)),label);
            if (hot > .05f && !still && !dragging) {
                const float phase = float(std::fmod(ImGui::GetTime(),2.0)*.5);
                const float shine = l.x+(r.x-l.x+42*s)*phase-21*s;
                dl->PushClipRect({shine-18*s,a.y},{shine+18*s,b.y},true);
                Label(dl,l,r,Paint(Fade(AccentColor(),hot*alpha*.8f)),label);
                dl->PopClipRect();
            }
        }
        dl->PopClipRect();
        const auto mark = Paint(Ink(white));
        if (done) Tick(dl,{cx,cy},s*1.2f,mark);
        else {
            const ImVec2 path[] = {{cx-2*s,cy-6*s},{cx+4*s,cy},{cx-2*s,cy+6*s}};
            dl->AddPolyline(path,3,mark,0,2.2f*s);
        }
        FocusRing(a,b,h*.5f);
        if ((hover || dragging) && !done) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    ImGui::PopID();
    return fire;
}

} // namespace caesarui
