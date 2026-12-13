#pragma once
// Ice Glass: backend-independent Dear ImGui style and optional animated materials.
// C++17, Dear ImGui 1.91.9+. Use a Theme per ImGuiContext, on its UI thread.
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <string_view>
#include <unordered_map>

namespace ice_glass {

enum class Mode { Dark, HighContrast };
struct Palette {
    ImU32 canvas, surface, field, text, muted, ice, focus, border, hover, active, danger;
};
inline Palette colors(Mode mode=Mode::Dark) {
    if (mode==Mode::HighContrast)
        return {0xff0d0804,0xff27190d,0xff352413,0xffffffff,0xffe2d7c8,0xffffed87,
                0xffaef7ff,0xffe6d8c9,0xffa3642e,0xffd87926,0xff9b96ff};
    return {IM_COL32(8,19,36,255),IM_COL32(19,37,60,255),IM_COL32(24,43,67,255),IM_COL32(243,249,255,255),
            IM_COL32(169,188,211,255),IM_COL32(114,233,255,255),IM_COL32(119,236,255,255),IM_COL32(104,147,181,118),
            IM_COL32(39,81,122,255),IM_COL32(30,113,199,255),IM_COL32(255,163,168,255)};
}

// Stock widgets retain all existing keyboard, navigation and editing behavior.
inline void apply(ImGuiStyle& s,float scale=1.f,Mode mode=Mode::Dark) {
    const Palette p=colors(mode);
    const auto rgba=[](ImU32 c,float alpha=-1) {
        ImVec4 v=ImGui::ColorConvertU32ToFloat4(c);
        if(alpha>=0) v.w=alpha;
        return v;
    };
    s=ImGuiStyle();
    ImGui::StyleColorsDark(&s); // default for colors introduced by newer ImGui releases.
    s.WindowPadding={16,16}; s.FramePadding={11,7}; s.ItemSpacing={9,8}; s.ItemInnerSpacing={7,6};
    s.CellPadding={10,7}; s.ScrollbarSize=12; s.GrabMinSize=11;
    s.WindowRounding=18; s.ChildRounding=16; s.PopupRounding=13; s.FrameRounding=10;
    s.TabRounding=10; s.ScrollbarRounding=8; s.GrabRounding=8;
    s.WindowBorderSize=1; s.ChildBorderSize=1; s.PopupBorderSize=1; s.FrameBorderSize=1;
    auto* c=s.Colors;
    const auto fill=rgba(p.surface), field=rgba(p.field), border=rgba(p.border), hot=rgba(p.hover), active=rgba(p.active);
    const auto ice=rgba(p.ice);
    c[ImGuiCol_Text]=rgba(p.text); c[ImGuiCol_TextDisabled]=rgba(p.muted);
    c[ImGuiCol_WindowBg]=rgba(p.canvas); c[ImGuiCol_ChildBg]=fill; c[ImGuiCol_PopupBg]=fill;
    c[ImGuiCol_Border]=border; c[ImGuiCol_BorderShadow]=ImVec4(0,0,0,0);
    c[ImGuiCol_FrameBg]=c[ImGuiCol_TitleBg]=c[ImGuiCol_TitleBgCollapsed]=c[ImGuiCol_MenuBarBg]=field;
    c[ImGuiCol_FrameBgHovered]=c[ImGuiCol_TitleBgActive]=hot; c[ImGuiCol_FrameBgActive]=active;
    c[ImGuiCol_ScrollbarBg]=rgba(p.canvas,.65f);
    c[ImGuiCol_ScrollbarGrab]=border; c[ImGuiCol_ScrollbarGrabHovered]=hot; c[ImGuiCol_ScrollbarGrabActive]=active;
    c[ImGuiCol_CheckMark]=ice; c[ImGuiCol_SliderGrab]=rgba(p.ice,.77f); c[ImGuiCol_SliderGrabActive]=ice;
    c[ImGuiCol_Button]=c[ImGuiCol_Header]=field;
    c[ImGuiCol_ButtonHovered]=c[ImGuiCol_HeaderHovered]=hot;
    c[ImGuiCol_ButtonActive]=c[ImGuiCol_HeaderActive]=active;
    c[ImGuiCol_Separator]=border; c[ImGuiCol_SeparatorHovered]=hot; c[ImGuiCol_SeparatorActive]=active;
    c[ImGuiCol_ResizeGrip]=rgba(p.ice,.14f); c[ImGuiCol_ResizeGripHovered]=rgba(p.ice,.52f); c[ImGuiCol_ResizeGripActive]=ice;
    c[ImGuiCol_Tab]=field; c[ImGuiCol_TabHovered]=hot; c[ImGuiCol_TabSelected]=active;
    c[ImGuiCol_TabSelectedOverline]=ice; c[ImGuiCol_TabDimmed]=fill; c[ImGuiCol_TabDimmedSelected]=hot;
    c[ImGuiCol_TabDimmedSelectedOverline]=rgba(p.ice,.52f);
    c[ImGuiCol_PlotLines]=c[ImGuiCol_PlotHistogram]=ice;
    c[ImGuiCol_PlotLinesHovered]=c[ImGuiCol_PlotHistogramHovered]=rgba(p.focus);
    c[ImGuiCol_TableHeaderBg]=field; c[ImGuiCol_TableBorderStrong]=border; c[ImGuiCol_TableBorderLight]=rgba(p.border,.22f);
    c[ImGuiCol_TableRowBg]=rgba(p.canvas,0); c[ImGuiCol_TableRowBgAlt]=rgba(p.ice,.055f);
    c[ImGuiCol_TextSelectedBg]=rgba(p.active,.66f); c[ImGuiCol_DragDropTarget]=ice; c[ImGuiCol_NavCursor]=rgba(p.focus);
    c[ImGuiCol_NavWindowingHighlight]=rgba(p.ice,.8f); c[ImGuiCol_NavWindowingDimBg]=rgba(p.canvas,.67f);
    c[ImGuiCol_ModalWindowDimBg]=rgba(p.canvas,.76f);
    s.ScaleAllSizes(std::isfinite(scale)?std::clamp(scale,.75f,4.f):1.f);
}

struct Spring {
    float x=0,v=0;
    void tick(float target,float dt,bool reduced=false,float omega=23.f,float ratio=.78f) {
        if (!std::isfinite(target)) return;
        if (reduced || !std::isfinite(dt) || dt>.15f || !(omega>0) || !std::isfinite(omega) ||
            !(ratio>=0) || !std::isfinite(ratio) || !std::isfinite(x) || !std::isfinite(v)) {
            x=target; v=0; return;
        }
        if (dt<=0) return;
        const float d=x-target;
        if (ratio==1.f) {
            const float step=(v+omega*d)*dt, decay=std::exp(-omega*dt);
            x=target+decay*(d+step); v=decay*(v-omega*step);
            return;
        }
        if (ratio>1.f) {
            // Two real roots. Compute the slow root via their product to
            // avoid cancellation at high damping; both exponentials decay.
            const double k=ratio+std::sqrt(double(ratio)*ratio-1.);
            const double slow=-omega/k, fast=-omega*k;
            const double b=(v-slow*d)/(fast-slow);
            const double u=(d-b)*std::exp(slow*dt), w=b*std::exp(fast*dt);
            x=target+float(u+w); v=float(slow*u+fast*w);
            return;
        }
        const float a=omega*ratio,w=omega*std::sqrt(1.f-ratio*ratio);
        const float c=std::cos(w*dt),s=std::sin(w*dt),e=std::exp(-a*dt),mix=(v+a*d)/w;
        const float t=d*c+mix*s;
        x=target+e*t; v=e*(-d*w*s+mix*w*c-a*t);
    }
};
enum class Tone { Neutral, Accent, Danger };
struct Surface {
    ImVec2 min,max,pointer;
    float radius=12, bend=9, frost=.48f, hover=0, press=0;
    Tone tone=Tone::Neutral;
    float scale=1, opacity=1, gloss=1, light=-1;
    ImVec2 clipMin{},clipMax{}; // equal corners mean unrestricted
};
// Sink submits one *background* surface. Draw lenses BEFORE ImGui foreground.
// Returning false uses the portable ImDrawList fallback. Never block in a sink.
using SurfaceSink=bool(*)(void*,const Surface&);

// Optional bridge for hosts that bind a shared painter around legacy
// controls. Keep this header usable by standalone C++17 applications.
enum class SurfacePart { All, Body, Panel, Track, Thumb, Selection, Action, Popup };
namespace detail {
using PartPaint=bool(*)(SurfacePart,ImVec2,ImVec2,float,ImU32,float,float,bool,bool);
inline thread_local PartPaint paintPart=nullptr;
}

class Theme {
    struct State { Spring hover, press, slide; bool placed=false; int frame=0; };
    std::unordered_map<ImGuiID,State> state_;
    int prune_=0;
    float scale_=1,dt_=0;
    bool reduce_=false;
    bool clipping_=false;
    Mode mode_=Mode::Dark;
    Palette p_=colors();
    SurfaceSink sink_=nullptr;
    void* data_=nullptr;

    State& state(ImGuiID id) { auto& s=state_[id]; s.frame=ImGui::GetFrameCount(); return s; }
    ImU32 alpha(ImU32 c,float opacity=1) const {
        const auto a=static_cast<int>(float((c>>24)&255)*ImGui::GetStyle().Alpha*opacity+.5f);
        return (c&0x00ffffffu)|(ImU32(std::clamp(a,0,255))<<24);
    }
    void focus(ImVec2 a,ImVec2 b,float r,bool active) const {
        if(active && ImGui::GetIO().NavVisible) ImGui::GetWindowDrawList()->AddRect({a.x-2*scale_,a.y-2*scale_},{b.x+2*scale_,b.y+2*scale_},
            alpha(p_.focus),r+2*scale_,0,1.5f*scale_);
    }
    void centered(ImVec2 a,ImVec2 b,const char* label,ImU32 col) const {
        const auto size=ImGui::CalcTextSize(label,nullptr,true);
        const auto* end=label+std::string_view(label).size();
        for(const char* q=label;q+1<end;q++) if(q[0]=='#'&&q[1]=='#') { end=q; break; }
        auto* draw=ImGui::GetWindowDrawList();
        draw->PushClipRect(a,b,true);
        draw->AddText({(a.x+b.x-size.x)*.5f,(a.y+b.y-size.y)*.5f},alpha(col),label,end);
        draw->PopClipRect();
    }
    void step(State& s,bool held,bool hot) {
        s.hover.tick(hot?1.f:0.f,dt_,reduce_,26);
        s.press.tick(held?1.f:0.f,dt_,reduce_,held?38.f:24.f,held?.9f:.69f);
    }
public:
    // Opt into partial surfaces only when the sink honors clipMin/clipMax.
    void begin_frame(float scale=1.f,bool reducedMotion=false,Mode mode=Mode::Dark,
                     SurfaceSink sink=nullptr,void* user=nullptr,bool supportsClipping=false) {
        const float next=std::isfinite(scale)?std::clamp(scale,.75f,4.f):1.f;
        if(next!=scale_ || mode!=mode_) state_.clear();
        scale_=next; dt_=ImGui::GetIO().DeltaTime; mode_=mode; p_=colors(mode);
        reduce_=reducedMotion || mode==Mode::HighContrast;
        sink_=sink; data_=user; clipping_=supportsClipping;
        const int now=ImGui::GetFrameCount();
        if(now>=prune_) {
            for(auto it=state_.begin();it!=state_.end();) {
                if(now-it->second.frame>180) it=state_.erase(it); else ++it;
            }
            prune_=now+60;
        }
    }
    const Palette& palette() const { return p_; }
    bool high_contrast() const { return mode_==Mode::HighContrast; }
    bool reduced_motion() const { return reduce_; }
    // Host semantic themes can retain the same geometry, motion and skin while changing colors.
    void override_palette(const Palette& palette) { p_=palette; }

    // Submit an optical background if supported; leave the caller to draw its own fallback.
    bool try_surface(ImVec2 a,ImVec2 b,float radius,Tone tone,float hover,float press,float frost,
                     float refraction=-1.f,float opacity=1.f,float gloss=1.f,float light=-1.f) const {
        if (!(a.x<b.x && a.y<b.y) || !std::isfinite(b.x-a.x) || !std::isfinite(b.y-a.y) ||
            !std::isfinite(radius) || !std::isfinite(frost) || !ImGui::IsRectVisible(a,b) ||
            mode_==Mode::HighContrast || !sink_ || ImGui::GetStyle().Alpha<.99f) return false;
        auto* draw=ImGui::GetWindowDrawList();
        const auto ca=draw->GetClipRectMin(),cb=draw->GetClipRectMax();
        if(!clipping_ && (a.x<ca.x || a.y<ca.y || b.x>cb.x || b.y>cb.y)) return false;
        const float bend=refraction>=0 ? refraction : 7+7*hover;
        const bool track=!reduce_ && ImGui::IsMousePosValid();
        return sink_(data_,{a,b,track?ImGui::GetIO().MousePos:a,radius*scale_,
            reduce_?0.f:bend*scale_,frost,track?hover:0.f,press,tone,
            scale_,opacity,gloss,light,ca,cb});
    }

    // Public primitive for an app-owned card, popover, status chip, or custom control.
    // Call before painting its content. On non-overlapping custom shapes the DX11 sink can use one backdrop texture.
    void surface(ImVec2 a,ImVec2 b,float radius=12,Tone tone=Tone::Neutral,
                 float hover=0,float press=0,float frost=.48f,SurfacePart part=SurfacePart::Body) const {
        if (!(a.x<b.x && a.y<b.y) || !std::isfinite(b.x-a.x) || !std::isfinite(b.y-a.y) ||
            !ImGui::IsRectVisible(a,b)) return;
        const float r=std::clamp(std::isfinite(radius)?radius*scale_:0.f,0.f,.5f*(std::min)(b.x-a.x,b.y-a.y));
        auto* draw=ImGui::GetWindowDrawList();
        const auto paper=ImGui::ColorConvertU32ToFloat4(p_.surface);
        const bool light=paper.x+paper.y+paper.z>1.5f;
        const auto base=tone==Tone::Accent?p_.active:tone==Tone::Danger?
            (light?IM_COL32(255,225,229,255):IM_COL32(107,44,66,255)):p_.field;
        if(detail::paintPart && detail::paintPart(part,a,b,r,base,hover,press,reduce_,high_contrast()))return;
        if (try_surface(a,b,r/scale_,tone,hover,press,frost,-1,1,1,light?1.f:0.f)) return;
        draw->AddRectFilled(a,b,alpha(base),r);
        const float h=std::clamp(hover,0.f,1.f), q=std::clamp(press,0.f,1.f);
        if (h>0 && tone==Tone::Neutral) draw->AddRectFilled(a,b,alpha(p_.hover,h),r);
        if (q>0) draw->AddRectFilled(a,b,alpha(p_.active,q),r);
        if (high_contrast()) {
            draw->AddRect(a,b,alpha(p_.border),r,0,1.5f*scale_);
            return;
        }
        // A tapered highlight follows the rounded perimeter, including the
        // ends of a pill. Preserve the draw list's antialiasing coverage.
        draw->AddRect(a,b,alpha(p_.border,light?.54f:.43f),r);
        const int start=draw->VtxBuffer.Size;
        draw->AddRect(a,b,alpha(IM_COL32_WHITE),r,0,(std::max)(1.f,scale_));
        for (int i=start; i<draw->VtxBuffer.Size; ++i) {
            auto& v=draw->VtxBuffer[i];
            const float u=(v.pos.x-a.x)/(b.x-a.x), t=(v.pos.y-a.y)/(b.y-a.y);
            const float amount=std::clamp(1.f-.38f*u-.80f*t,0.f,1.f);
            const float coverage=float(v.col>>IM_COL32_A_SHIFT);
            v.col=IM_COL32(255,255,255,int(coverage*amount*(.22f+.21f*h-.10f*q)));
        }
    }
    bool button(const char* label,ImVec2 size={0,0},Tone tone=Tone::Neutral) {
        const auto text=ImGui::CalcTextSize(label,nullptr,true);
        if(size.x<=0) size.x=text.x+26*scale_;
        if(size.y<=0) size.y=text.y+16*scale_;
        const bool fire=ImGui::InvisibleButton(label,size,ImGuiButtonFlags_EnableNav);
        const auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
        auto& s=state(ImGui::GetItemID());
        step(s,ImGui::IsItemActive(),ImGui::IsItemHovered()||ImGui::IsItemFocused());
        const float h=std::clamp(s.hover.x,0.f,1.f), q=reduce_?0.f:std::clamp(s.press.x,-.18f,1.12f);
        const float d=reduce_?0.f:(q*1.2f-h*.65f)*scale_;
        surface({a.x+d,a.y+d},{b.x-d,b.y-d},11,tone,h,q,tone==Tone::Accent?.67f:.46f,tone==Tone::Neutral?SurfacePart::Body:SurfacePart::Action);
        centered(a,b,label,p_.text); focus(a,b,11*scale_,ImGui::IsItemFocused());
        return fire;
    }
    bool toggle(const char* label,bool* value) {
        if(!value) return false;
        const float w=48*scale_, h=27*scale_;
        const auto text=ImGui::CalcTextSize(label,nullptr,true);
        const bool fire=ImGui::InvisibleButton(label,{w+(text.x>0?text.x+8*scale_:0.f),h},ImGuiButtonFlags_EnableNav);
        if(fire) *value=!*value;
        auto& s=state(ImGui::GetItemID());
        step(s,ImGui::IsItemActive(),ImGui::IsItemHovered());
        const float target=*value?1.f:0.f;
        if(!s.placed) {s.slide.x=target;s.placed=true;}
        s.slide.tick(target,dt_,reduce_,29,.73f);
        const ImVec2 a=ImGui::GetItemRectMin(),b{a.x+w,a.y+h};
        surface(a,b,14,*value?Tone::Accent:Tone::Neutral,std::clamp(s.hover.x,0.f,1.f),0,.48f,SurfacePart::Track);
        const float t=std::clamp(s.slide.x,-.05f,1.05f),center=a.x+(13.5f+21*t)*scale_;
        auto* draw=ImGui::GetWindowDrawList();
        const float travel=reduce_?0.f:std::clamp(std::abs(s.slide.v)*.08f+.42f*s.press.x,0.f,1.f);
        const float rx=(10.f+2.f*travel)*scale_, ry=(10.f+.5f*travel)*scale_;
        const ImVec2 knobA{center-rx,a.y+h*.5f-ry}, knobB{center+rx,a.y+h*.5f+ry};
        const auto knob=*value?p_.ice:p_.text;
        if(!detail::paintPart || !detail::paintPart(SurfacePart::Thumb,knobA,knobB,ry,knob,s.hover.x,s.press.x,reduce_,high_contrast())){
            if(!high_contrast())draw->AddRectFilled({knobA.x,knobA.y+scale_},{knobB.x,knobB.y+scale_},
                                                    alpha(IM_COL32_BLACK,.17f),ry);
            draw->AddRectFilled(knobA,knobB,alpha(knob),ry);
        }
        if(text.x>0) centered({b.x+8*scale_,a.y},{b.x+8*scale_+text.x,b.y},label,p_.text);
        focus(a,ImGui::GetItemRectMax(),14*scale_,ImGui::IsItemFocused());
        return fire;
    }
    bool checkbox(const char* label,bool* value) {
        if(!value) return false;
        const float box=22*scale_;
        const auto text=ImGui::CalcTextSize(label,nullptr,true);
        const bool fire=ImGui::InvisibleButton(label,{box+(text.x>0?text.x+8*scale_:0.f),box},ImGuiButtonFlags_EnableNav);
        if(fire) *value=!*value;
        auto& s=state(ImGui::GetItemID());
        step(s,ImGui::IsItemActive(),ImGui::IsItemHovered());
        const auto a=ImGui::GetItemRectMin(); const ImVec2 b{a.x+box,a.y+box};
        const float target=*value?1.f:0.f;
        if(!s.placed) {s.slide.x=target;s.placed=true;}
        s.slide.tick(target,dt_,reduce_,31,.78f);
        const float k=std::clamp(s.slide.x,0.f,1.f);
        surface(a,b,6,*value?Tone::Accent:Tone::Neutral,std::clamp(s.hover.x,0.f,1.f),0,.48f,SurfacePart::Selection);
        auto* draw=ImGui::GetWindowDrawList();
        const ImVec2 pa{a.x+5*scale_,a.y+11*scale_}, mid{a.x+9*scale_,a.y+15*scale_}, end{a.x+17*scale_,a.y+7*scale_};
        const auto lerp=[](ImVec2 a,ImVec2 b,float f){return ImVec2{a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f};};
        if(k>0) draw->AddLine(pa,lerp(pa,mid,(std::min)(k*2,1.f)),alpha(p_.ice),2*scale_);
        if(k>.5f) draw->AddLine(mid,lerp(mid,end,(k-.5f)*2),alpha(p_.ice),2*scale_);
        if(text.x>0) centered({b.x+8*scale_,a.y},{b.x+8*scale_+text.x,b.y},label,p_.text);
        focus(a,ImGui::GetItemRectMax(),7*scale_,ImGui::IsItemFocused());
        return fire;
    }
    void badge(const char* label,Tone tone=Tone::Neutral) const {
        const auto a=ImGui::GetCursorScreenPos(), text=ImGui::CalcTextSize(label,nullptr,true);
        const ImVec2 b{a.x+text.x+18*scale_,a.y+text.y+8*scale_};
        ImGui::Dummy({b.x-a.x,b.y-a.y});
        surface(a,b,11,tone,0,0,.38f); centered(a,b,label,tone==Tone::Danger?p_.danger:p_.text);
    }
    void progress(const char* id,float fraction,ImVec2 size={-1,19},const char* overlay=nullptr) {
        auto& s=state(ImGui::GetID(id));
        fraction=std::isfinite(fraction)?std::clamp(fraction,0.f,1.f):0;
        if(!s.placed) {s.slide.x=fraction;s.placed=true;}
        s.slide.tick(fraction,dt_,reduce_,22,.87f);
        // Preserve the accessibility/hover behavior of the stock progress widget.
        const auto a=ImGui::GetCursorScreenPos(),avail=ImGui::GetContentRegionAvail();
        const ImVec2 b{a.x+(size.x<0?(std::max)(4.f,avail.x+size.x):size.x==0?ImGui::CalcItemWidth():size.x),
                       a.y+(size.y<0?(std::max)(4.f,avail.y+size.y):size.y==0?ImGui::GetFrameHeight():size.y)};
        const bool painted=detail::paintPart && detail::paintPart(SurfacePart::Track,a,b,
            ImGui::GetStyle().FrameRounding,p_.field,0,0,reduce_,high_contrast());
        if(painted)ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0,0,0,0));
        ImGui::ProgressBar(std::clamp(s.slide.x,0.f,1.f),size,overlay);
        if(painted)ImGui::PopStyleColor();
    }
    // Equal-width segments. Caller owns the selected index; keyboard/tab targets remain fixed.
    bool segmented(const char* id,int* selected,const char* const* labels,int count,float cell=88,float height=36) {
        if(!selected||!labels||count<1||count>24||cell<=0||height<=0) return false;
        ImGui::PushID(id);
        const ImVec2 a=ImGui::GetCursorScreenPos();
        cell*=scale_; height*=scale_;
        surface(a,{a.x+cell*count,a.y+height},height/(2*scale_),Tone::Neutral,0,0,.35f,SurfacePart::Track);
        bool changed=false;
        bool focused[24]{};
        for(int i=0;i<count;i++) {
            if(i) ImGui::SameLine(0,0);
            ImGui::PushID(i);
            if(ImGui::InvisibleButton("##segment",{cell,height},ImGuiButtonFlags_EnableNav)&&*selected!=i)
                {*selected=i;changed=true;}
            focused[i]=ImGui::IsItemFocused();
            ImGui::PopID();
        }
        auto& s=state(ImGui::GetID("##selection"));
        const float target=float(std::clamp(*selected,0,count-1));
        if(!s.placed) {s.slide.x=target;s.placed=true;}
        s.slide.tick(target,dt_,reduce_,21,.77f);
        const float x=a.x+std::clamp(s.slide.x,0.f,float(count-1))*cell;
        const float pad=3*scale_,stretch=reduce_?0.f:(std::min)(pad*.75f,std::abs(s.slide.v)*scale_*.16f);
        surface({(std::max)(a.x,x+pad-stretch),a.y+pad},
                {(std::min)(a.x+cell*count,x+cell-pad+stretch),a.y+height-pad},
                (height-2*pad)/(2*scale_),Tone::Accent,.33f,0,.48f,SurfacePart::Selection);
        for(int i=0;i<count;i++) {
            const ImVec2 c{a.x+i*cell,a.y},d{c.x+cell,c.y+height};
            centered(c,d,labels[i],*selected==i?p_.text:p_.muted);
            focus({c.x+3*scale_,c.y+3*scale_},{d.x-3*scale_,d.y-3*scale_},height*.5f,focused[i]);
        }
        ImGui::PopID();
        return changed;
    }
};

} // namespace ice_glass
