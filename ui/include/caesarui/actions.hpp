#pragma once

// External state, no futures or background work on the UI thread.
#include <caesarui/icons.hpp>
#include <algorithm>
#include <cmath>

namespace caesarui {

enum class ActionState { Idle, Busy, Success, Failed };

struct ActionOptions {
    const char* busyLabel = nullptr;
    const char* successLabel = nullptr;
    const char* failedLabel = nullptr;
    float width = 0;                 // Auto reserves the longest caption.
    Size size = Size::Medium;
    bool disabled = false;
    bool reducedMotion = false;
};

struct ButtonGroupOptions {
    float width = 0;                 // Total width, in screen pixels. Zero for auto.
    Size size = Size::Medium;
    bool vertical = false;
    const bool* disabled = nullptr;  // Optional array of count flags.
    bool reducedMotion = false;
};

namespace action_detail {
using namespace component_detail;

inline float Height(Size size) {
    const float s = Scale();
    const float step = size == Size::Small ? -6.f : size == Size::Large ? 8.f : 0.f;
    return std::round((std::max)(20*s,ImGui::GetFrameHeight()+step*s));
}

// The ends are the same material as a button. During contact, connect their
// centres with a short strip whose waist grows from a point to a full capsule.
// No framebuffer sampling or overlapping interior outlines.
inline void Droplet(ImDrawList* dl, ImVec2 a, ImVec2 b, ImVec4 face, ImU32 edge,
                    float merge, float hover, float down) {
    const float s = Scale(), r = (b.y-a.y)*.5f, cy = a.y+r;
    const auto fill = Paint(face);
    if (merge >= .998f || b.x-a.x < 4*r+6*s) {
        GlassSurface(dl,a,b,r,fill,edge,hover,down,1,SurfacePart::Action);
        return;
    }
    const float x1 = std::round(b.x-r), x0 = std::round(x1-2*r);
    if (merge <= .2f) {
        const float gap = 6*s*(1-merge*5);
        GlassSurface(dl,a,{x0+r-gap,b.y},r,fill,edge,hover,down,1,SurfacePart::Action);
        GlassSurface(dl,{x1-r,a.y},b,r,fill,edge,hover,down,1,SurfacePart::Action);
        return;
    }

    dl->PushClipRect({a.x-10*s,a.y-10*s},{x0,b.y+12*s},true);
    GlassSurface(dl,a,{x0+r,b.y},r,fill,edge,hover,down,1,SurfacePart::Action);
    dl->PopClipRect();
    dl->PushClipRect({x1,a.y-10*s},{b.x+10*s,b.y+12*s},true);
    GlassSurface(dl,{x1-r,a.y},b,r,fill,edge,hover,down,1,SurfacePart::Action);
    dl->PopClipRect();

    // The connecting strip belongs to the same action. Clip a growing
    // waist between the two caps, so no overlapping area is sampled twice.
    if(MaterialScope::Current(SurfacePart::Action)){
        const float t=(merge-.2f)/.8f;
        const float half=r*(.12f+.88f*std::sqrt(t*(2.f-t)));
        PaintPart(dl,{x0,cy-half},{x1,cy+half},0,fill,SurfacePart::Action,hover,down);
        return;
    }
    constexpr int steps = 24;
    ImVec2 top[steps+1], bottom[steps+1];
    const float t = (merge-.2f)/.8f;
    for (int i=0;i<=steps;++i) {
        const float u = float(i)/steps;
        const float dist = 1-std::abs(2*u-1);
        const float e = r*std::sqrt((std::max)(0.f,1-(1-t*t)*dist*dist));
        const float x = x0+(x1-x0)*u;
        top[i] = {x,cy-e};
        bottom[i] = {x,cy+e};
    }
    const auto light = Paint(Mix(face,ImVec4(1,1,1,face.w),.066f+.043f*hover-.035f*down));
    const auto shade = Paint(Mix(face,ImVec4(0,0,0,face.w),.055f));
    const auto uv = ImGui::GetFontTexUvWhitePixel();
    dl->PrimReserve(6*steps,4*steps);
    const int first = dl->VtxBuffer.Size-4*steps;
    for (int i=0;i<steps;++i) {
        dl->PrimQuadUV(top[i],top[i+1],bottom[i+1],bottom[i],uv,uv,uv,uv,light);
        dl->VtxBuffer[first+4*i+2].col = dl->VtxBuffer[first+4*i+3].col = shade;
    }
    dl->AddPolyline(top,steps+1,edge,0,s);
    dl->AddPolyline(bottom,steps+1,edge,0,s);
}

inline void Caption(ImDrawList* dl, const char* text, ImVec2 lo, ImVec2 hi, ImU32 color, float lift=0) {
    if (!text || hi.x <= lo.x || hi.y <= lo.y) return;
    const auto size = ImGui::CalcTextSize(text,nullptr,true);
    dl->PushClipRect(lo,hi,true);
    TextAt({lo.x+(std::max)(0.f,(hi.x-lo.x-size.x)*.5f),(lo.y+hi.y-size.y)*.5f+lift},
           color,text,End(text));
    dl->PopClipRect();
}
} // namespace action_detail

// Return true once to start or retry. Set Busy in the event handler, then
// Success or Failed on completion. Set Idle to reset. Use a stable label ID.
inline bool ActionButton(const char* label, ActionState state, ActionOptions o={}) {
    using namespace action_detail;
    const float s = Scale(), h = Height(o.size);
    const char* captions[] = {label,o.busyLabel,o.successLabel,o.failedLabel};
    const char* current = captions[static_cast<int>(state)];
    if (!Any(current)) current = label;
    float longest = 0;
    for (auto text : captions)
        if (text) longest = (std::max)(longest,ImGui::CalcTextSize(text,nullptr,true).x);
    const float w = o.width > 0 && std::isfinite(o.width) ? o.width : std::round(longest+2*h+6*s);
    const bool busy = state == ActionState::Busy, success = state == ActionState::Success;
    const bool failed = state == ActionState::Failed;
    ImGui::BeginDisabled(o.disabled);
    ImGui::BeginDisabled(busy || success);
    const bool hit = Target(label,{w,h});
    const bool hot = ImGui::IsItemHovered(), active = ImGui::IsItemActive();
    ImGui::EndDisabled();
    if (ImGui::IsItemVisible()) {
        const bool reduced = ReducedMotion() || o.reducedMotion;
        ImGui::PushID(label);
        const float hover = Motion("##hover",hot ? 1.f : 0.f,reduced);
        const float down = Motion("##press",active ? 1.f : 0.f,reduced,36.f);
        const float merge = Motion("##merge",busy || success ? 1.f : active ? .56f : 0.f,reduced,26.f);
        auto* store = ImGui::GetStateStorage();
        const auto key = ImGui::GetID("##last");
        const int last = store->GetInt(key,-1);
        if (last != static_cast<int>(state)) {
            if (last >= 0) Motion("##entrance",0,true);
            store->SetInt(key,static_cast<int>(state));
        }
        const float enter = Motion("##entrance",1,reduced,success ? 14.f : 24.f);
        ImGui::PopID();
        auto* dl = ImGui::GetWindowDrawList();
        const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        const float pulse = success ? 4*enter*(1-enter) : 0.f;
        const float grow = reduced ? 0.f : s*(.4f*hover+.8f*down+1.6f*pulse);
        const auto base = failed ? Status(Severity::Error) :
                          success ? Status(Severity::Success) : AccentColor();
        const auto ink = Ink(base);
        const auto face = Mix(base,Color(ImGuiCol_Text),.055f*hover);
        const auto edge = HighContrast() ? Color(ImGuiCol_Border) : Mix(base,ImVec4(1,1,1,1),.21f);
        Droplet(dl,{a.x-grow,a.y-grow},{b.x+grow,b.y+grow},face,Paint(edge),merge,hover,down);
        FocusRing(a,b,h*.5f);
        const float shift = reduced ? 0.f : (1-enter)*3*s;
        const float slot = (std::min)(w,h);
        const ImVec2 icon{b.x-slot*.5f-merge*(std::min)(2*s,w*.04f),a.y+h*.5f+shift};
        const float trailing = slot+(1-merge)*6*s;
        Caption(dl,current,{a.x+4*s,a.y},{b.x-trailing-4*s,b.y},Paint(Fade(ink,.25f+.75f*enter)),shift);
        const auto color = Paint(ink);
        if (busy) Spinner(icon,slot*.16f,color,reduced);
        else if (success) {
            // Reveal the check in writing order, then keep it visible.
            const float size = slot*.5f;
            dl->PushClipRect({icon.x-size*.5f,icon.y-size},{icon.x+size*(enter-.5f),icon.y+size},true);
            DrawIcon(dl,Icon::Check,icon,size,color);
            dl->PopClipRect();
        } else DrawIcon(dl,failed ? Icon::Refresh : Icon::ArrowRight,icon,slot*.46f,color);
    }
    ImGui::EndDisabled();
    return hit && !busy && !success && !o.disabled;
}

// A toolbar of momentary actions, not a selection. One tab stop. Arrow keys,
// Home and End move the internal cursor. Enter or Space runs the focused item.
// Releasing over a different cell cancels. Returns -1 when nothing ran.
inline int ButtonGroup(const char* id, const char* const* labels, int count, ButtonGroupOptions o={}) {
    using namespace action_detail;
    if (!labels || count <= 0) return -1;
    const auto enabled = [&](int i) {
        return i >= 0 && i < count && labels[i] && (!o.disabled || !o.disabled[i]);
    };
    const auto next = [&](int index, int dir) {
        for (int n=0;n<count;++n) {
            index += dir;
            if (index < 0) index = count-1;
            if (index >= count) index = 0;
            if (enabled(index)) return index;
        }
        return -1;
    };
    const float s = Scale(), h = Height(o.size);
    float longest = 0;
    for (int i=0;i<count;++i)
        if (labels[i]) longest = (std::max)(longest,ImGui::CalcTextSize(labels[i],nullptr,true).x);
    const float natural = (std::max)(h,longest+28*s)*(o.vertical ? 1 : count);
    const float w = o.width > 0 && std::isfinite(o.width) ? o.width : std::round(natural);
    const float cell = o.vertical ? h : w/count;
    const float height = o.vertical ? h*count : h;
    if (cell < 4*s || w < 4*s) { ImGui::Dummy({w,height}); return -1; }
    ImGui::PushID(id);
    auto* store = ImGui::GetStateStorage();
    const auto cursorKey = ImGui::GetID("##cursor"), originKey = ImGui::GetID("##origin");
    int cursor = store->GetInt(cursorKey,-1);
    if (!enabled(cursor)) cursor = next(-1,1);
    ImGui::BeginDisabled(cursor < 0);
    const bool hit = Target("##toolbar",{w,height});
    const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    const bool active = ImGui::IsItemActive();
    const bool over = ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride);
    const auto mouse = ImGui::GetIO().MousePos;
    const int index = over ? std::clamp(int((o.vertical ? mouse.y-a.y : mouse.x-a.x)/cell),0,count-1) : -1;
    if (over && !enabled(index)) ImGui::SetMouseCursor(ImGuiMouseCursor_Arrow);
    if (ImGui::IsItemActivated() && ImGui::IsMouseClicked(0)) {
        store->SetInt(originKey,index);
        if (enabled(index)) cursor = index;
    }
    const bool focused = ImGui::IsItemFocused() && ImGui::IsWindowFocused() && !ImGui::GetIO().WantTextInput;
    if (focused && !ImGui::IsMouseDown(0)) {
        const auto key = [](ImGuiKey k) { return ImGui::Shortcut(k,ImGuiInputFlags_Repeat); };
        const int before = cursor;
        if (key(o.vertical ? ImGuiKey_UpArrow : ImGuiKey_LeftArrow)) cursor = next(cursor,-1);
        if (key(o.vertical ? ImGuiKey_DownArrow : ImGuiKey_RightArrow)) cursor = next(cursor,1);
        if (key(ImGuiKey_Home)) cursor = next(-1,1);
        if (key(ImGuiKey_End)) cursor = next(count,-1);
        if (cursor != before) ImGui::SetNavCursorVisible(true);
    }
    store->SetInt(cursorKey,cursor);
    const int origin = store->GetInt(originKey,-1);
    const bool released = ImGui::IsMouseReleased(0);
    const int result = !hit ? -1 : released ? (origin == index ? index : -1) : cursor;
    if (!active) store->SetInt(originKey,-1);
    if (ImGui::IsItemVisible()) {
        const bool reduced = o.reducedMotion || ReducedMotion();
        const bool nav = focused && ImGui::GetIO().NavVisible;
        const int target = nav ? cursor : enabled(index) ? index : -1;
        const float hover = Motion("##over",target >= 0 ? 1.f : 0.f,reduced);
        const float press = Motion("##press",active && target == cursor ? 1.f : 0.f,reduced,38);
        const float d = reduced ? 0.f : s*(.5f*hover+.85f*press);
        const float pad = (std::min)({4*s,cell*.18f,w*.18f});
        auto* dl = ImGui::GetWindowDrawList();
        const auto edge = Color(ImGuiCol_Border), ink = Color(ImGuiCol_Text);
        GlassSurface(dl,{a.x-d,a.y-d},{b.x+d,b.y+d},h*.5f+d,Paint(Color(ImGuiCol_Button)),
                     Paint(Fade(edge,HighContrast()?1.f:.75f)),hover,press,.76f,SurfacePart::Track);
        for (int i=0;i<count;++i) {
            const ImVec2 lo = o.vertical ? ImVec2(a.x,a.y+i*cell) : ImVec2(a.x+i*cell,a.y);
            const ImVec2 hi = o.vertical ? ImVec2(b.x,lo.y+cell) : ImVec2(lo.x+cell,b.y);
            if (i > 0) {
                const ImVec2 p = o.vertical ? ImVec2(lo.x+w*.16f,lo.y) : ImVec2(lo.x,lo.y+h*.28f);
                const ImVec2 q = o.vertical ? ImVec2(hi.x-w*.16f,lo.y) : ImVec2(lo.x,hi.y-h*.28f);
                dl->AddLine(p,q,Paint(edge),(std::max)(1.f,s));
            }
            const bool hot = i == target;
            const ImVec2 l{lo.x+pad,lo.y+pad}, r{hi.x-pad,hi.y-pad};
            if (hot) {
                const auto tint = Mix(Color(ImGuiCol_ButtonHovered),Color(ImGuiCol_ButtonActive),press);
                FillPart(dl,l,r,Paint(tint),h*.5f-pad);
                if (nav) dl->AddRect(l,r,Paint(Color(ImGuiCol_NavCursor)),h*.5f-pad,0,2*s);
            }
            const auto fg = enabled(i) ? ink : Color(ImGuiCol_TextDisabled);
            Caption(dl,labels[i],l,r,Paint(fg));
        }
    }
    ImGui::EndDisabled();
    ImGui::PopID();
    return enabled(result) ? result : -1;
}

} // namespace caesarui
