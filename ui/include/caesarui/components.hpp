#pragma once

// CaesarUI | Header-only, backend-independent controls. Requires Dear ImGui 1.91.9+.
// Pass UTF-8 labels and stable IDs ("Name##row42" or PushID). All dimensions
// denoted width are *screen pixels*. Fonts and the current style provide scale.
// State belongs to the caller; only animation/interaction details live in the
// current ImGui window's storage. No texture uploads or global widget registry.
#include <ice_glass/ice_glass.hpp>
#include <caesarui/surface.hpp>
#include <caesarui/glass.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

namespace caesarui {

enum class ButtonVariant { Normal, Primary, Secondary, Outline, Ghost, Text, Danger };
enum class Size { Small, Medium, Large };
enum class Severity { Neutral, Info, Success, Warning, Error };
enum class DialogResult { None, Accepted, Cancelled };

struct ButtonOptions {
    ButtonVariant variant = ButtonVariant::Normal;
    Size size = Size::Medium;
    bool loading = false;          // Ignore interaction; show busy glyph instead of icon.
    bool disabled = false;
    bool fullWidth = false;
    float width = 0;               // Zero: fit the visible label and icon.
    const char* icon = nullptr;    // Optional leading glyph from the active font.
    bool reducedMotion = false;
    bool pull = true;              // A small elastic follow while held. Never moves the hit target.
};

struct InputOptions {
    const char* hint = nullptr;
    const char* error = nullptr;   // Takes precedence over help; null/empty = valid.
    bool password = false;
    bool readOnly = false;         // Allows selection; unlike disabled.
    bool disabled = false;
    float width = 0;               // Zero respects SetNextItemWidth; negative fills.
    const char* help = nullptr;
    bool clearable = false;
    bool search = false;
    bool reducedMotion = false;
    bool navigateResults = false; // Reserve Up/Down for a caller-rendered results list.
};

namespace component_detail {
inline bool Any(const char* s) { return s && *s; }
inline const char* End(const char* s) {
    const char* id = std::strstr(s, "##");
    return id ? id : s + std::strlen(s);
}
inline float Scale() { return ImGui::GetFontSize() / 16.f; }
inline ImVec4 Color(ImGuiCol slot) { return ImGui::GetStyleColorVec4(slot); }
inline ImVec4 Fade(ImVec4 color, float opacity) {
    color.w *= std::clamp(opacity, 0.f, 1.f);
    return color;
}
inline ImVec4 Mix(ImVec4 from, ImVec4 to, float t) {
    t = std::clamp(t, 0.f, 1.f);
    return {from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t,
            from.z + (to.z - from.z) * t, from.w + (to.w - from.w) * t};
}
inline ImU32 Paint(ImVec4 color) { return ImGui::GetColorU32(color); }
inline float Luminance(ImVec4 color) {
    const auto linear = [](float c) {
        return c <= .04045f ? c / 12.92f : std::pow((c + .055f) / 1.055f, 2.4f);
    };
    return .2126f * linear(color.x) + .7152f * linear(color.y) + .0722f * linear(color.z);
}
inline ImVec4 Ink(ImVec4 fill) {
    return Luminance(fill) > .17913f ? ImVec4(0,0,0,1) : ImVec4(1,1,1,1);
}
inline ImVec4 Status(Severity severity) {
    const bool dark = Luminance(Color(ImGuiCol_WindowBg)) < .32f;
    switch (severity) {
    case Severity::Success: return dark ? ImVec4(.37f,.91f,.72f,1) : ImVec4(.015f,.40f,.28f,1);
    case Severity::Warning: return dark ? ImVec4(1,.79f,.38f,1) : ImVec4(.55f,.29f,.01f,1);
    case Severity::Error:   return dark ? ImVec4(1,.53f,.61f,1) : ImVec4(.75f,.07f,.2f,1);
    case Severity::Info:    return Color(ImGuiCol_CheckMark);
    default:                return Color(ImGuiCol_TextDisabled);
    }
}
// Keys are scoped by PushID(label); never retain storage pointers across insertions.
inline float Travel(const char* key, float target, bool reduced, float frequency, float damping) {
    auto* store = ImGui::GetStateStorage();
    ImGui::PushID(key);
    const auto x = ImGui::GetID("##position"), v = ImGui::GetID("##velocity");
    ImGui::PopID();
    ice_glass::Spring spring{store->GetFloat(x, FLT_MAX), store->GetFloat(v, 0.f)};
    if (spring.x == FLT_MAX) {
        store->SetFloat(x,target);
        return target;
    }
    if (spring.x == target && spring.v == 0) return target;
    spring.tick(target, ImGui::GetIO().DeltaTime, reduced, frequency, damping);
    if (std::abs(spring.x - target) < .0005f && std::abs(spring.v) < .005f) spring = {target, 0};
    store->SetFloat(x, spring.x);
    store->SetFloat(v, spring.v);
    return spring.x;
}
inline float Motion(const char* key, float target, bool reduced, float frequency = 28.f) {
    return std::clamp(Travel(key,target,reduced || ReducedMotion(),frequency,.81f),0.f,1.f);
}
// Keep ImGui's keyboard activation and tab order. Replace only its rectangular
// navigation outline so the visible focus ring follows the painted control.
inline bool Target(const char* label, ImVec2 size, bool hoverCursor = true) {
    ImGui::PushStyleColor(ImGuiCol_NavCursor,ImVec4(0,0,0,0));
    const bool hit = ImGui::InvisibleButton(label,size,ImGuiButtonFlags_EnableNav);
    ImGui::PopStyleColor();
    if (hoverCursor && ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    return hit;
}
inline void FocusRing(ImVec2 a, ImVec2 b, float radius) {
    if (!ImGui::GetIO().NavVisible || !ImGui::IsItemFocused()) return;
    const float s = Scale(), pad = 3*s;
    ImGui::GetWindowDrawList()->AddRect({a.x-pad,a.y-pad},{b.x+pad,b.y+pad},
        ImGui::GetColorU32(ImGuiCol_NavCursor),radius+pad,0,(HighContrast()?3:2)*s);
}
inline void TextAt(ImVec2 pos, ImU32 tint, const char* text, const char* end = nullptr) {
    ImGui::GetWindowDrawList()->AddText({std::round(pos.x), std::round(pos.y)}, tint, text, end);
}
inline void Spinner(ImVec2 center, float r, ImU32 tint, bool reduced) {
    auto* dl = ImGui::GetWindowDrawList();
    const float angle = reduced ? -.65f : float(std::fmod(ImGui::GetTime() * 5.3, 6.2831853));
    dl->PathArcTo(center, r, angle, angle + 4.55f, 22);
    dl->PathStroke(tint, ImDrawFlags_None, (std::max)(1.f, r * .29f));
}
} // namespace component_detail

// A bounded spring follows the hand while pressed. The hit target, layout and
// tab order stay fixed, including when the user drags off the button to cancel.
namespace component_detail {
inline bool ButtonImpl(const char* label,ButtonOptions o,const GlassSurfaces* frame,const SurfaceStyle* style) {
    using namespace component_detail;
    const float s = Scale();
    const float pad = s * (o.size == Size::Small ? 12.f : o.size == Size::Large ? 24.f : 16.f);
    const auto text = ImGui::CalcTextSize(label, nullptr, true);
    const float h = std::round((std::max)(text.y + 4*s,
        ImGui::GetFrameHeight() + s * (o.size == Size::Small ? -6.f : o.size == Size::Large ? 8.f : 0.f)));
    const float icon = o.loading ? 16*s : Any(o.icon) ? ImGui::CalcTextSize(o.icon).x : 0;
    const float content = text.x + icon + (icon > 0 && text.x > 0 ? 8*s : 0);
    const float w = (std::max)(1.f, std::round(o.fullWidth ? ImGui::GetContentRegionAvail().x :
        o.width > 0 ? o.width : (std::max)(content + pad * 2, h)));
    const bool inert = o.disabled || o.loading;
    const bool action=o.variant==ButtonVariant::Primary || o.variant==ButtonVariant::Danger;
    const auto* scoped=frame?nullptr:MaterialScope::Current(action?SurfacePart::Action:SurfacePart::Body);
    if(!frame && scoped){frame=&scoped->frame;style=&scoped->style;}
    ImGui::BeginDisabled(inert);
    const bool fired = Target(label, {w,h});
    if (ImGui::IsItemVisible()) {
        const bool hot = ImGui::IsItemHovered(), held = ImGui::IsItemActive();
        const bool reduced = o.reducedMotion || ReducedMotion() || (frame && frame->reduced);
        const bool flat = o.variant == ButtonVariant::Ghost || o.variant == ButtonVariant::Text;
        const bool solid = o.variant == ButtonVariant::Primary || o.variant == ButtonVariant::Danger;
        const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        ImGui::PushID(label);
        const float hover = Motion("##highlight", hot ? 1.f : 0.f, reduced);
        const float press = Motion("##press", held ? 1.f : 0.f, reduced, held ? 42.f : 28.f);
        float dx = 0, dy = 0;
        if (!flat && o.pull) {
            const ImVec2 delta = held ? ImGui::GetMouseDragDelta(ImGuiMouseButton_Left,0) : ImVec2();
            dx = Travel("##pullX",std::clamp(delta.x/(32*s),-1.f,1.f),reduced,31,.58f);
            dy = Travel("##pullY",std::clamp(delta.y/(32*s),-1.f,1.f),reduced,31,.58f);
        }
        ImGui::PopID();
        dx *= reduced ? 0.f : 2.25f*s;
        dy *= reduced ? 0.f : 1.8f*s;
        const float grow = reduced || flat ? 0 : s*(.42f*hover + .95f*press);
        const float ex = grow + std::abs(dx)*.45f;
        const float ey = grow + std::abs(dy)*.45f;
        const ImVec2 tl{a.x+dx-ex,a.y+dy-ey}, br{b.x+dx+ex,b.y+dy+ey};
        const float radius = (br.y-tl.y)*.5f;
        auto* dl = ImGui::GetWindowDrawList();
        const ImVec4 link = Color(ImGuiCol_CheckMark);
        ImVec4 fg = Color(ImGuiCol_Text), edge = Fade(Color(ImGuiCol_Border),.72f);
        ImVec4 bg = Mix(Mix(Color(ImGuiCol_Button), Color(ImGuiCol_ButtonHovered), hover),
                        Color(ImGuiCol_ButtonActive), press);
        if (solid) {
            const auto base = o.variant == ButtonVariant::Danger ? Status(Severity::Error) : AccentColor();
            fg = Ink(base);
            // Keep the same foreground throughout a press, even for midtones.
            const auto away = fg.x < .5f ? ImVec4(1,1,1,1) : ImVec4(0,0,0,1);
            bg = Mix(base,away,.06f*hover+.08f*press);
            edge = Fade(Mix(base,away,.35f),.82f);
        } else if (o.variant == ButtonVariant::Secondary || o.variant == ButtonVariant::Outline) {
            const bool outline = o.variant == ButtonVariant::Outline;
            bg = Fade(link, (outline ? 0.f : .11f) + hover*.08f + press*.08f);
            edge = Fade(link, (outline ? .55f : .21f) + hover*.2f);
            fg = link;
        } else if (flat) {
            edge.w = 0;
            if (o.variant == ButtonVariant::Text) fg = link;
            bg = Fade(fg, hover*.08f + press*.09f);
        }
        if (frame && style && (!flat || !scoped || press+hover>.001f)) {
            SurfaceState state{hover,press,false,inert,reduced,ImGuiCol_Button};
            if(solid){
                state.base=o.variant==ButtonVariant::Danger?Status(Severity::Error):AccentColor();
                state.part=SurfacePart::Action;
            }
            if(flat && scoped)state.coverage=(std::max)(hover,press);
            frame->Paint(tl,br,radius/material_detail::scale(frame->dpi),*style,state);
        } else if (flat) dl->AddRectFilled(tl,br,Paint(bg),radius);
        else {
            if (HighContrast()) edge = Color(ImGuiCol_Border);
            GlassSurface(dl,tl,br,radius,Paint(bg),Paint(edge),hover,press,
                         inert ? 0.f : solid ? 1.1f : o.variant == ButtonVariant::Normal ? .7f : 0.f);
        }
        FocusRing(a,b,h*.5f);
        const float start = a.x + dx + (std::max)(0.f,(w-content)*.5f);
        const float cy = (a.y+b.y)*.5f+dy;
        const ImU32 ink = Paint(fg);
        dl->PushClipRect(tl,br,true);
        if (o.loading) Spinner({start + icon*.5f, cy}, 6*s, ink, reduced);
        else if (Any(o.icon)) TextAt({start,cy - ImGui::GetFontSize()*.5f},ink,o.icon);
        TextAt({start + content - text.x,cy - text.y*.5f},ink,label,End(label));
        dl->PopClipRect();
    }
    ImGui::EndDisabled();
    return !inert && fired;
}

} // namespace component_detail
inline bool Button(const char* label,ButtonOptions o={}){
    return component_detail::ButtonImpl(label,o,nullptr,nullptr);
}
inline bool Button(const char* label,ButtonOptions o,const GlassSurfaces& frame,const SurfaceStyle& style){
    return component_detail::ButtonImpl(label,o,&frame,&style);
}

// Status text stays still, even when several badges appear in one row.
inline void Badge(const char* label, Severity severity = Severity::Neutral, bool dot = true) {
    using namespace component_detail;
    const float s = Scale(), lead = (dot ? 24.f : 10.f) * s;
    const ImVec2 text = ImGui::CalcTextSize(label,nullptr,true);
    ImGui::Dummy({std::round(lead+text.x+10*s),std::round(text.y+10*s)});
    if (!ImGui::IsItemVisible()) return;
    const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    const float cy = (a.y+b.y)*.5f, r = (b.y-a.y)*.5f;
    auto* dl = ImGui::GetWindowDrawList();
    const auto tint = Status(severity);
    const auto ink = Mix(tint,Color(ImGuiCol_Text),severity == Severity::Neutral ? .55f : .22f);
    GlassSurface(dl,a,b,r,Paint(MaterialScope::Current()?Mix(Color(ImGuiCol_FrameBg),tint,.12f):Fade(tint,.10f)),Paint(Fade(tint,HighContrast()?1.f:.22f)),0,0,0);
    if (dot) {
        const ImVec2 center{a.x+13*s,cy};
        if (!HighContrast()) dl->AddCircleFilled(center,5.4f*s,Paint(Fade(tint,.15f)));
        dl->AddCircleFilled(center,3.1f*s,Paint(tint));
    }
    TextAt({a.x+lead,cy-text.y*.5f},Paint(ink),label,End(label));
}

// One tab stop and one hit target for the label and the control. Drag the
// track to choose a side, tap anywhere on the item to flip. Release outside
// to cancel. Only commit on release, never on intermediate drag samples.
inline bool Switch(const char* label, bool& value, bool disabled = false, bool reducedMotion = false) {
    using namespace component_detail;
    const float s = Scale(), w = std::round(48*s), h = std::round(28*s);
    const auto text = ImGui::CalcTextSize(label,nullptr,true);
    const float line = (std::max)(std::round(32*s),text.y);
    ImGui::BeginDisabled(disabled);
    const bool fired = Target(label,{w+(text.x>0 ? 12*s+text.x : 0),line});
    const auto pos = ImGui::GetItemRectMin();
    const ImVec2 a{pos.x,pos.y+(line-h)*.5f}, b{a.x+w,a.y+h};
    const float cy = pos.y+line*.5f;
    const bool hot = ImGui::IsItemHovered(), held = ImGui::IsItemActive();
    ImGui::PushID(label);
    auto* store = ImGui::GetStateStorage();
    const auto track = ImGui::GetID("##track");
    const bool started = ImGui::IsItemActivated() && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    if (started) store->SetBool(track,ImGui::GetIO().MousePos.x <= b.x);
    const bool dragging = (held || fired) && store->GetBool(track);
    const auto delta = dragging ? ImGui::GetMouseDragDelta(ImGuiMouseButton_Left,3*s) : ImVec2();
    const bool moved = std::abs(delta.x) >= 3*s || std::abs(delta.y) >= 3*s;
    const float fraction = std::clamp((value ? 1.f : 0.f)+delta.x/(w-h),0.f,1.f);
    const bool next = moved ? (std::abs(delta.y) > std::abs(delta.x) ? value : fraction >= .5f) : !value;
    const bool changed = !disabled && fired && next != value;
    if (changed) value = next;
    if (!held && store->GetBool(track)) store->SetBool(track,false);
    if (ImGui::IsItemVisible()) {
        const bool reduced = reducedMotion || ReducedMotion();
        const float target = held && moved ? fraction : value ? 1.f : 0.f;
        const float t = Travel("##slide",target,reduced || (held && moved),28,.68f);
        const float over = Motion("##hot",hot ? 1.f : 0.f,reduced);
        const float press = Motion("##down",held ? 1.f : 0.f,reduced,38.f);
        const float u = std::clamp(t,0.f,1.f);
        const ImVec4 on = AccentColor(), ink = Color(ImGuiCol_Text);
        const auto off = Mix(Color(ImGuiCol_FrameBg),ink,.23f);
        const auto trackFill = Mix(Mix(off,on,u),ink,.05f*over);
        const auto edge = HighContrast() ? Color(ImGuiCol_Border) :
            Fade(Mix(Color(ImGuiCol_Border),on,u),.85f);
        auto* dl = ImGui::GetWindowDrawList();
        GlassSurface(dl,a,b,h*.5f,Paint(trackFill),Paint(edge),over,press,0,SurfacePart::Track);
        const float crossing = reduced ? 0.f : (std::max)(4*u*(1-u),press*.65f);
        const float rx = (h*.5f-3*s) * (1+.43f*crossing);
        const float ry = (h*.5f-3*s) * (1+.29f*crossing);
        const float x = a.x+h*.5f+(w-h)*std::clamp(t,-.06f,1.06f);
        const auto knob = HighContrast() ? Ink(trackFill) :
            Fade(Mix(ImVec4(1,1,1,1),trackFill,.38f*crossing),1-.28f*crossing);
        const auto rim = HighContrast() ? knob : Fade(ImVec4(1,1,1,1),.64f+.25f*crossing);
        GlassSurface(dl,{x-rx,cy-ry},{x+rx,cy+ry},ry,Paint(knob),Paint(rim),over,press,1.25f,SurfacePart::Thumb);
        FocusRing(a,b,h*.5f);
        if (text.x > 0) TextAt({b.x+12*s,cy-text.y*.5f},Paint(ink),label,End(label));
    }
    ImGui::PopID();
    ImGui::EndDisabled();
    return changed;
}

namespace component_detail {
inline bool Choice(const char* label, bool selected, bool radio, bool disabled, bool reduced) {
    const float s = Scale(), size = std::round(20*s);
    const auto text = ImGui::CalcTextSize(label,nullptr,true);
    const float line = (std::max)(std::round(28*s),text.y);
    ImGui::BeginDisabled(disabled);
    const bool fired = Target(label,{size+(text.x>0 ? 10*s+text.x : 0),line});
    const bool changed = !disabled && fired && !(radio && selected);
    if (changed) selected = !selected;
    if (ImGui::IsItemVisible()) {
        reduced = reduced || ReducedMotion();
        const bool hot = ImGui::IsItemHovered(), held = ImGui::IsItemActive();
        ImGui::PushID(label);
        const float t = Motion("##check",selected ? 1.f : 0.f,reduced,32.f);
        const float hover = Motion("##over",hot ? 1.f : 0.f,reduced);
        const float press = Motion("##down",held ? 1.f : 0.f,reduced,42.f);
        ImGui::PopID();
        const auto pos = ImGui::GetItemRectMin();
        const ImVec2 a{pos.x,pos.y+(line-size)*.5f}, b{a.x+size,a.y+size};
        const ImVec2 c{a.x+size*.5f,a.y+size*.5f};
        const float radius = radio ? size*.5f : size*.32f;
        const float d = reduced ? 0.f : s*(.4f*hover-.85f*press+2.f*t*(1-t));
        const auto accent = AccentColor();
        const auto face = Mix(Color(ImGuiCol_FrameBg),Color(ImGuiCol_FrameBgHovered),hover);
        const auto edge = HighContrast() ? Color(ImGuiCol_Border) :
            Mix(Mix(Color(ImGuiCol_Border),Color(ImGuiCol_Text),.2f),accent,(std::max)(hover*.5f,t));
        auto* dl = ImGui::GetWindowDrawList();
        GlassSurface(dl,{a.x-d,a.y-d},{b.x+d,b.y+d},radius+d,
                     Paint(Mix(face,accent,t)),Paint(edge),hover,press,.65f,SurfacePart::Selection);
        if (t > .01f) {
            const ImU32 mark = Paint(Fade(Ink(accent),t));
            if (radio) dl->AddCircleFilled(c,4.3f*s*t,mark);
            else {
                // One continuous, length-parameterised tick. No residual dot at rest.
                const ImVec2 p{c.x-5*s,c.y}, q{c.x-1.5f*s,c.y+3.6f*s}, r{c.x+5.5f*s,c.y-4*s};
                const auto lerp = [](ImVec2 x, ImVec2 y, float k) {
                    return ImVec2{x.x+(y.x-x.x)*k,x.y+(y.y-x.y)*k};
                };
                dl->PathLineTo(p);
                dl->PathLineTo(lerp(p,q,(std::min)(1.f,t*3)));
                if (t > 1.f/3) dl->PathLineTo(lerp(q,r,(3*t-1)*.5f));
                dl->PathStroke(mark,ImDrawFlags_None,2.4f*s);
            }
        }
        FocusRing(a,b,radius);
        if (text.x > 0) TextAt({b.x+10*s,c.y-text.y*.5f},Paint(Color(ImGuiCol_Text)),label,End(label));
    }
    ImGui::EndDisabled();
    return changed;
}
} // namespace component_detail

inline bool Checkbox(const char* label, bool& value, bool disabled = false, bool reducedMotion = false) {
    if (!component_detail::Choice(label,value,false,disabled,reducedMotion)) return false;
    value = !value;
    return true;
}

// Re-selecting the current option is a no-op. IDs must be unique per option.
inline bool RadioButton(const char* label, int& value, int option, bool disabled = false, bool reducedMotion = false) {
    if (!component_detail::Choice(label,value == option,true,disabled,reducedMotion)) return false;
    value = option;
    return true;
}


namespace component_detail {
// Same ownership model as Dear ImGui's std::string adapter. A resize may
// invalidate data(); always give ImGui the new pointer before returning.
inline int ResizeText(ImGuiInputTextCallbackData* data) {
    if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
        auto& value = *static_cast<std::string*>(data->UserData);
        value.resize(static_cast<std::size_t>(data->BufTextLen));
        data->Buf = value.data();
    }
    return 0;
}
inline void TrailingIcon(ImVec2 p, bool eye, bool visible, ImU32 color, float s) {
    auto* dl = ImGui::GetWindowDrawList();
    const float t = (std::max)(1.f,1.5f*s);
    if (eye) {
        for (float side : {-1.f,1.f})
            dl->AddBezierCubic({p.x-8*s,p.y},{p.x-4*s,p.y+side*7*s},
                               {p.x+4*s,p.y+side*7*s},{p.x+8*s,p.y},color,t,12);
        dl->AddCircleFilled(p,2.4f*s,color,16);
        if (!visible) dl->AddLine({p.x-6*s,p.y-6*s},{p.x+6*s,p.y+6*s},color,t);
    } else {
        dl->AddLine({p.x-4*s,p.y-4*s},{p.x+4*s,p.y+4*s},color,t);
        dl->AddLine({p.x+4*s,p.y-4*s},{p.x-4*s,p.y+4*s},color,t);
    }
}
} // namespace component_detail

// Returns true for changes, including clearing with the X. The native editor
// handles UTF-8, IME composition, selection, scrolling and platform shortcuts.
// Password masking is a display feature only; the caller owns plaintext.
inline bool InputText(const char* label, std::string& value, InputOptions o = {}) {
    using namespace component_detail;
    const float s = Scale(), h = ImGui::GetFrameHeight();
    const float w = (std::max)(1.f,std::floor(o.width > 0 ? o.width :
        o.width < 0 ? ImGui::GetContentRegionAvail().x : ImGui::CalcItemWidth()));
    const float leading = o.search && w >= 4*h ? std::round(24*s) : 0.f;
    const float radius = o.search ? h*.5f : (std::min)(h*.5f,ImGui::GetStyle().FrameRounding);
    const bool reduced = o.reducedMotion || ReducedMotion();
    const bool error = Any(o.error);
    auto* state = ImGui::GetStateStorage();
    ImGui::PushID(label);
    const auto revealKey = ImGui::GetID("##reveal"), focusKey = ImGui::GetID("##refocus");
    if (state->GetBool(revealKey) && (o.disabled || value.empty() || !o.password))
        state->SetBool(revealKey,false);
    bool reveal = state->GetBool(revealKey);
    bool refocus = state->GetBool(focusKey);
    if (refocus) state->SetBool(focusKey,false);
    const bool show = w >= 3*h && (o.password || (o.clearable && !o.readOnly && !value.empty()));
    const float drop = Motion("##droplet",show ? 1.f : 0.f,reduced,34);
    const float trailing = w >= 3*h && (show || drop > .02f) ? h : 0.f;
    ImGui::BeginGroup();
    ImGui::BeginDisabled(o.disabled);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,ImVec2(ImGui::GetStyle().ItemSpacing.x,6*s));
    if (const char* end = End(label); end != label) {
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX()+w);
        ImGui::TextUnformatted(label,end);
        ImGui::PopTextWrapPos();
    }
    const auto a = ImGui::GetCursorScreenPos();
    const ImVec2 b{a.x+w,a.y+h};
    auto* dl = ImGui::GetWindowDrawList();
    const bool visible = ImGui::IsRectVisible(a,b);
    if (visible) GlassSurface(dl,a,b,radius,Paint(Color(ImGuiCol_FrameBg)),
                              Paint(Fade(Color(ImGuiCol_Border),.35f)),0,0,.35f);
    bool hot = false;
    if (leading > 0) {
        if (ImGui::InvisibleButton("##find",{leading,h})) refocus = true;
        hot = ImGui::IsItemHovered();
        if (hot) ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
        const ImVec2 c{a.x+17*s,a.y+h*.5f-s};
        const ImU32 col = Paint(Mix(Color(ImGuiCol_TextDisabled),Color(ImGuiCol_Text),.24f));
        dl->AddCircle(c,5.5f*s,col,24,1.65f*s);
        dl->AddLine({c.x+4*s,c.y+4*s},{c.x+8*s,c.y+8*s},col,1.85f*s);
        ImGui::SameLine(0,0);
    }
    ImGuiInputTextFlags flags = ImGuiInputTextFlags_CallbackResize;
    if (o.readOnly) flags |= ImGuiInputTextFlags_ReadOnly;
    if (o.password && !reveal) flags |= ImGuiInputTextFlags_Password;
    if (o.search && !o.readOnly) flags |= ImGuiInputTextFlags_EscapeClearsAll;
    if (o.navigateResults) flags |= ImGuiInputTextFlags_CallbackHistory;
    if (refocus && !o.disabled) ImGui::SetKeyboardFocusHere();
    const float editorWidth = w-leading-trailing;
    auto padding = ImGui::GetStyle().FramePadding;
    padding.x = (std::min)(padding.x,(editorWidth-1)*.5f);
    ImGui::SetNextItemWidth(editorWidth);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,padding);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,0.f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_NavCursor,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled,Mix(Color(ImGuiCol_TextDisabled),Color(ImGuiCol_Text),.23f));
    bool changed = ImGui::InputTextWithHint("##value",o.hint ? o.hint : "",value.data(),
                                              value.capacity()+1,flags,ResizeText,&value);
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar(2);
    const bool editing = ImGui::IsItemActive() || (ImGui::GetIO().NavVisible && ImGui::IsItemFocused());
    hot |= ImGui::IsItemHovered();
    if (trailing > 0) {
        ImGui::SameLine(0,0);
        const bool actionable = show && (o.password || !value.empty());
        if (actionable) {
            if (Target(o.password ? "##show" : "##clear",{trailing,h})) {
                if (o.password) { reveal = !reveal; state->SetBool(revealKey,reveal); }
                else { value.clear(); changed = true; }
                state->SetBool(focusKey,true);
            }
        } else ImGui::Dummy({trailing,h});
        const bool over = actionable && ImGui::IsItemHovered();
        hot |= over;
        const float hover = Motion("##endHover",over ? 1.f : 0.f,reduced);
        const float pressed = Motion("##endPress",actionable && ImGui::IsItemActive() ? 1.f : 0.f,reduced,44.f);
        if (visible && drop > .01f) {
            const ImVec2 center{b.x-h*.5f-(1-drop)*5*s,a.y+h*.5f};
            const float r = (std::min)(h*.38f,12*s)*(.7f+.3f*drop+.06f*hover-.05f*pressed);
            const ImVec2 lo{center.x-r,center.y-r}, hi{center.x+r,center.y+r};
            const auto ink = Mix(Color(ImGuiCol_TextDisabled),Color(ImGuiCol_Text),.55f+.45f*hover);
            const auto face = Mix(Color(ImGuiCol_FrameBg),Color(ImGuiCol_Text),.08f+.08f*hover+.04f*pressed);
            GlassSurface(dl,lo,hi,r,Paint(Fade(face,drop)),Paint(Fade(ink,drop*.2f)),hover,pressed,.52f,SurfacePart::Thumb,drop);
            TrailingIcon(center,o.password,reveal,Paint(Fade(ink,drop)),s*(.7f+.3f*drop));
            if (actionable) FocusRing(lo,hi,r);
        }
    }

    const float active = Motion("##focus",editing ? 1.f : 0.f,reduced);
    const float hover = Motion("##hover",hot ? 1.f : 0.f,reduced);
    const float warning = Motion("##invalid",error ? 1.f : 0.f,reduced,32.f);
    const auto focus = Color(ImGuiCol_NavCursor);
    const auto normal = Fade(Color(ImGuiCol_Border),HighContrast() ? 1.f : .68f);
    const auto border = Mix(normal,focus,(std::max)(hover*.44f,active));
    const auto tint = Mix(border,Status(Severity::Error),warning);
    const float stroke = (std::max)(1.f,(HighContrast()?2.f:1.f+.58f*active)*s);
    if (visible) {
        if (active > .01f) {
            const auto glow = HighContrast() ? focus : Fade(tint,.16f*active);
            dl->AddRect({a.x-2.5f*s,a.y-2.5f*s},{b.x+2.5f*s,b.y+2.5f*s},Paint(glow),radius+2.5f*s,0,2.5f*s);
        }
        if(!MaterialScope::Current()||active>.01f||warning>.01f||hover>.01f)
            dl->AddRect(a,b,Paint(tint),radius,0,stroke);
    }
    if (error || Any(o.help)) {
        const auto help = Mix(Color(ImGuiCol_TextDisabled),Color(ImGuiCol_Text),.24f);
        ImGui::PushStyleColor(ImGuiCol_Text,error ? Status(Severity::Error) : help);
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX()+w);
        ImGui::TextUnformatted(error ? o.error : o.help);
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
    }
    ImGui::PopStyleVar();
    ImGui::EndDisabled();
    ImGui::EndGroup();
    ImGui::PopID();
    return changed;
}

inline bool SearchInput(const char* label, std::string& query, const char* hint = "Search", float width = 0) {
    return InputText(label,query,{.hint=hint,.width=width,.clearable=true,.search=true});
}

// Call OpenDialog once (e.g. on click), and ConfirmDialog on every frame in
// the SAME window / ID scope. Modal actions are explicit; Escape cancels.
// Use "Title###stableID" to change the displayed title without losing state.
inline void OpenDialog(const char* title) {
    ImGui::PushID(title);
    component_detail::Travel("##rise",0,true,26,.75f);
    ImGui::PopID();
    ImGui::OpenPopup(title);
}

inline DialogResult ConfirmDialog(const char* title, const char* message,
                                  const char* accept = "OK", const char* cancel = "Cancel",
                                  bool destructive = false, ImFont* titleFont = nullptr) {
    if (!ImGui::IsPopupOpen(title)) return DialogResult::None;
    using namespace component_detail;
    const float s = Scale();
    const auto* viewport = ImGui::GetMainViewport();
    const float width = std::clamp(viewport->WorkSize.x-24*s,1.f,400*s);
    const float maxHeight = (std::max)(1.f,viewport->WorkSize.y-24*s);
    const float inset = (std::min)(24*s,width*.12f);
    const float radius = (std::min)(22*s,inset);
    ImGui::PushID(title);
    const float rise = Travel("##rise",1,ReducedMotion(),26,.75f);
    ImGui::PopID();
    auto center = viewport->GetWorkCenter();
    center.y += 10*s*(1-rise);
    ImGui::SetNextWindowPos(center,ImGuiCond_Always,{.5f,.5f});
    ImGui::SetNextWindowSize({width,0.f});
    ImGui::SetNextWindowSizeConstraints({width,0.f},{width,maxHeight});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(inset,inset));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,radius);
    const bool styled=MaterialScope::Current(SurfacePart::Popup)!=nullptr;
    const bool open = ImGui::BeginPopupModal(title,nullptr,ImGuiWindowFlags_NoTitleBar |
        (styled?ImGuiWindowFlags_NoBackground:0) |
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);
    ImGui::PopStyleVar(2);
    if (!open) return DialogResult::None;

    // Preserve the native frame and scrollbar for long messages.
    if (styled || (ImGui::GetScrollMaxY() <= 0 && !HighContrast())) {
        auto* dl = ImGui::GetWindowDrawList();
        const auto p = ImGui::GetWindowPos(), size = ImGui::GetWindowSize();
        const auto lo = viewport->WorkPos, work = viewport->WorkSize;
        dl->PushClipRect(lo,{lo.x+work.x,lo.y+work.y},false);
        GlassSurface(dl,p,{p.x+size.x,p.y+size.y},radius,Paint(Color(ImGuiCol_PopupBg)),
                     Paint(Color(ImGuiCol_Border)),0,0,2,SurfacePart::Popup);
        dl->PopClipRect();
    }
    ImGui::PushTextWrapPos(0.f);
    if (titleFont) ImGui::PushFont(titleFont);
    ImGui::TextUnformatted(title,End(title));
    if (titleFont) ImGui::PopFont();
    ImGui::PushStyleColor(ImGuiCol_Text,Mix(Color(ImGuiCol_TextDisabled),Color(ImGuiCol_Text),.32f));
    ImGui::TextUnformatted(message);
    ImGui::PopStyleColor();
    ImGui::PopTextWrapPos();
    ImGui::Dummy({0,4*s});
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const float available = (std::max)(1.f,ImGui::GetContentRegionAvail().x);
    const auto fit = [s](const char* text) {
        return (std::max)(88*s,ImGui::CalcTextSize(text,nullptr,true).x+32*s);
    };
    float cancelWidth = fit(cancel), acceptWidth = fit(accept);
    const bool stack = cancelWidth+acceptWidth+gap > available;
    if (stack) cancelWidth = acceptWidth = available;
    else ImGui::SetCursorPosX(ImGui::GetCursorPosX()+available-cancelWidth-acceptWidth-gap);
    ImGui::PushID("##dismiss");
    const bool cancelled = Button(cancel,{.variant=ButtonVariant::Normal,.width=cancelWidth});
    if (destructive) ImGui::SetItemDefaultFocus();
    ImGui::PopID();
    if (!stack) ImGui::SameLine();
    ImGui::PushID("##approve");
    const bool accepted = Button(accept,{.variant=destructive ? ButtonVariant::Danger : ButtonVariant::Primary,
                                         .width=acceptWidth});
    if (!destructive) ImGui::SetItemDefaultFocus();
    ImGui::PopID();
    const bool focused = ImGui::IsWindowFocused();
    const bool escape = focused && ImGui::IsKeyPressed(ImGuiKey_Escape,false);
    // Mouse activation hides Dear ImGui's navigation cursor. In this state
    // the normal button behavior deliberately ignores Enter. Give this modal
    // a safe default without swallowing Tab/arrow navigation or opening keys.
    const bool enter = focused && !ImGui::IsWindowAppearing() && !ImGui::GetIO().NavVisible &&
        !ImGui::IsAnyItemActive() && !ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
        (ImGui::IsKeyPressed(ImGuiKey_Enter,false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter,false));
    const auto result = cancelled || escape || (enter && destructive) ? DialogResult::Cancelled :
                         accepted || enter ? DialogResult::Accepted : DialogResult::None;
    if (result != DialogResult::None) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
    return result;
}

} // namespace caesarui

