#pragma once
#include <caesarui/icons.hpp>
#include <caesarui/instruments.hpp>
#include <array>
#include <cstdio>
#include <utility>

namespace caesarui {

// Pixel geometry for equal-width samples, cards and galleries. Never emit a
// zero-column row, even inside a collapsed splitter or a very narrow viewport.
struct ResponsiveGrid {
    int columns;
    float cellWidth, gap;
    ResponsiveGrid(float width, float minimum, int limit, float spacing) {
        width = (std::max)(1.f,width);
        gap = (std::max)(0.f,spacing);
        columns = int(std::clamp((width+gap)/((std::max)(1.f,minimum)+gap),
                                 1.f,float(std::clamp(limit,1,65535))));
        cellWidth = std::floor((width-(columns-1)*gap)/columns);
    }
    ImVec2 Position(ImVec2 origin, int index, float height) const {
        return {origin.x+(index%columns)*(cellWidth+gap),origin.y+(index/columns)*(height+gap)};
    }
    float Height(int count, float height) const {
        return count>0 ? (1+(count-1)/columns)*(height+gap)-gap : 0;
    }
};

// Click or activate to change a filter. Unlike a transient action the check
// persists and is also visible without colour. Its column is reserved at rest.
inline bool Chip(const char* label, bool& selected, bool disabled=false) {
    using namespace component_detail;
    const float s=Scale(),h=(std::max)(26*s,ImGui::GetFrameHeight()-6*s);
    const float w=ImGui::CalcTextSize(label,nullptr,true).x+46*s;
    ImGui::BeginDisabled(disabled);
    const bool hit=Target(label,{w,h});
    if(hit) selected=!selected;
    if(ImGui::IsItemVisible()) {
        const auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
        ImGui::PushID(label);
        const float on=Motion("selected",selected?1.f:0.f,ReducedMotion());
        const float t=Motion("hot",ImGui::IsItemHovered()?1.f:0.f,ReducedMotion());
        ImGui::PopID();
        auto* dl=ImGui::GetWindowDrawList();
        auto ink=Mix(Color(ImGuiCol_Text),Color(ImGuiCol_CheckMark),on);
        auto fill=Mix(Color(ImGuiCol_FrameBg),Color(ImGuiCol_Header),on);
        GlassSurface(dl,a,b,h*.5f,Paint(fill),Paint(Mix(Color(ImGuiCol_Border),ink,on*.64f)),t,0,.18f,SurfacePart::Selection);
        DrawIcon(dl,selected?Icon::Check:Icon::Plus,{a.x+16*s,a.y+h*.5f},15*s,Paint(ink));
        TextAt({a.x+29*s,a.y+(h-ImGui::GetFontSize())*.5f},Paint(ink),label,End(label));
        FocusRing(a,b,h*.5f);
    }
    ImGui::EndDisabled();
    return hit;
}

inline bool Stepper(const char* id,int& value,int low,int high,int step=1,float width=0) {
    using namespace component_detail;
    if(low>high || step<=0) return false;
    const float h=ImGui::GetFrameHeight(),s=Scale();
    const float w=(std::max)(2*h+40*s,width>0?width:144*s);
    char buf[24]{};
    const ImVec2 a=ImGui::GetCursorScreenPos(),b{a.x+w,a.y+h};
    auto* dl=ImGui::GetWindowDrawList();
    GlassSurface(dl,a,b,h*.5f,Paint(Color(ImGuiCol_FrameBg)),Paint(Color(ImGuiCol_Border)),0,0,.45f,SurfacePart::Track);
    ImGui::PushID(id);
    ImGui::BeginGroup();
    const int before=value;
    for(int i=0;i<2;i++) {
        if(i) ImGui::SameLine(0,w-2*h);
        ImGui::BeginDisabled(i?value>=high:value<=low);
        if(IconButton(i?"increment":"decrement",i?Icon::Plus:Icon::Minus)) {
            const long long next=static_cast<long long>(value)+(i?step:-step);
            value=int(std::clamp<long long>(next,low,high));
        }
        ImGui::EndDisabled();
    }
    ImGui::EndGroup();
    ImGui::PopID();
    std::snprintf(buf,sizeof(buf),"%d",value);
    instrument_detail::Label(dl,{a.x+h,a.y},{b.x-h,b.y},Paint(Color(ImGuiCol_Text)),buf);
    return before!=value;
}

// A disclosure row for plain text. Wrapped height follows the current font
// and available width. The header keeps the same hit area during a reversal.
inline bool Accordion(const char* label, bool& open, const char* details, float width=0) {
    using namespace component_detail;
    const float s=Scale(), w=instrument_detail::Width(width), h=ImGui::GetFrameHeight()+10*s;
    const float inset=(std::min)(16*s,w*.15f),wrap=(std::max)(1.f,w-2*inset);
    const ImVec2 a=ImGui::GetCursorScreenPos();
    ImGui::BeginGroup();
    const bool hit=Target(label,{w,h});
    if(hit) open=!open;
    ImGui::PushID(label);
    const float k=std::clamp(instrument_detail::Track("reveal",open?1.f:0.f,ReducedMotion(),23,.75f).x,0.f,1.05f);
    const float t=Motion("hover",ImGui::IsItemHovered()?1.f:0.f,ReducedMotion());
    ImGui::PopID();
    const float alpha=(std::min)(1.f,k);
    const float extra=Any(details)?std::round((ImGui::CalcTextSize(details,nullptr,false,wrap).y+16*s)*k):0;
    const ImVec2 b{a.x+w,a.y+h+extra};
    const float r=(12+7*alpha)*s;
    auto* dl=ImGui::GetWindowDrawList();
    GlassSurface(dl,a,b,r,Paint(Mix(Color(ImGuiCol_ChildBg),Color(ImGuiCol_FrameBg),t*.45f)),
                 Paint(Fade(Color(ImGuiCol_Border),HighContrast()?1.f:.54f)),t,0,.30f,SurfacePart::Panel);
    instrument_detail::Label(dl,{a.x+inset,a.y},{b.x-40*s,a.y+h},Paint(Color(ImGuiCol_Text)),label,0);
    if(w>44*s) {
        const float ang=k*3.14159265f,co=std::cos(ang),sn=std::sin(ang);
        auto pt=[&](float x,float y){return ImVec2(b.x-23*s+(x*co-y*sn)*s,a.y+h*.5f+(x*sn+y*co)*s);};
        const ImVec2 mark[]={pt(-5,-2),pt(0,3),pt(5,-2)};
        dl->AddPolyline(mark,3,Paint(Color(ImGuiCol_CheckMark)),0,1.8f*s);
    }
    FocusRing(a,{b.x,a.y+h},r);
    if(extra>0) {
        dl->PushClipRect({a.x,a.y+h},b,true);
        const auto col=Mix(Color(ImGuiCol_TextDisabled),Color(ImGuiCol_Text),.45f);
        dl->AddText(ImGui::GetFont(),ImGui::GetFontSize(),{a.x+inset,a.y+h+5*s*(1-alpha)},
                    Paint(Fade(col,alpha)),details,nullptr,wrap);
        dl->PopClipRect();
        ImGui::SetCursorScreenPos({a.x,a.y+h});
        ImGui::Dummy({w,extra});
    }
    ImGui::EndGroup();
    return hit;
}

inline void LinearProgress(float fraction,ImVec2 size={0,0}){
    using namespace component_detail;
    if(!(size.x>0))size.x=(std::max)(1.f,ImGui::GetContentRegionAvail().x);
    if(!(size.y>0))size.y=std::round(8*Scale());
    ImGui::Dummy(size);
    if(!ImGui::IsItemVisible())return;
    const auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
    const float radius=size.y*.5f;
    auto* dl=ImGui::GetWindowDrawList();
    FillPart(dl,a,b,Paint(Color(ImGuiCol_FrameBg)),radius,SurfacePart::Track);
    if(fraction>0)dl->AddRectFilled(a,{a.x+size.x*(std::min)(1.f,fraction),b.y},Paint(AccentColor()),radius);
}

inline void CircularProgress(float fraction,float diameter=0) {
    using namespace component_detail;
    if(!(diameter>0)) diameter=ImGui::GetFrameHeight();
    ImGui::Dummy({diameter,diameter});
    if(!ImGui::IsItemVisible()) return;
    const auto a=ImGui::GetItemRectMin();
    const float r=diameter*.425f,thickness=diameter*.103f;
    const ImVec2 center{a.x+diameter*.5f,a.y+diameter*.5f};
    auto* dl=ImGui::GetWindowDrawList();
    PaintPart(dl,a,ImGui::GetItemRectMax(),diameter*.5f,Paint(Color(ImGuiCol_FrameBg)),SurfacePart::Track);
    dl->AddCircle(center,r,Paint(Color(ImGuiCol_Border)),48,thickness);
    if(fraction>0) {
        const float stop=-1.57079633f+6.28318531f*(std::min)(1.f,fraction);
        dl->PathArcTo(center,r,-1.57079633f,stop,48);
        dl->PathStroke(Paint(Color(ImGuiCol_CheckMark)),0,thickness);
    }
}

// A host-owned queue. Submit Draw once per frame, after the main windows.
// The top three notices stack, pause while hovered and dismiss on click.
class ToastQueue {
    struct Notice {
        std::string text;
        Severity kind=Severity::Info;
        float remaining=0;
        ice_glass::Spring rise;
        unsigned key=0;
    };
    std::array<Notice,3> entries{};
public:
    ToastQueue() {
        for(unsigned i=0;i<entries.size();i++) entries[i].key=i;
    }
    void Push(const char* message,Severity severity=Severity::Info,float seconds=2.8f) {
        if(!component_detail::Any(message) || !(seconds>0) || !std::isfinite(seconds)) return;
        int last=0;
        while(last<2 && entries[last].remaining>0) ++last;
        const unsigned slot=entries[last].key;
        for(int i=last;i>0;i--) entries[i]=std::move(entries[i-1]);
        entries[0]={message,severity,seconds,{},slot};
    }
    int Count() const {
        int n=0;
        for(auto& e:entries) if(e.remaining>0) ++n;
        return n;
    }
    void Clear(){for(auto& e:entries) e.remaining=0;}
    void Draw(const char* id="notifications") {
        using namespace component_detail;
        if(!Count()) return;
        const ImGuiViewport* vp=ImGui::GetMainViewport();
        const float dt=ImGui::GetIO().DeltaTime,s=Scale();
        const float w=(std::min)(356*s,vp->WorkSize.x-32*s);
        if(w<80*s) {
            for(auto& e:entries) if(e.remaining>0) e.remaining-=dt;
            return;
        }
        float bottom=vp->WorkPos.y+vp->WorkSize.y-24*s;
        for(auto& e:entries) {
            if(e.remaining<=0) continue;
            const float wrap=w-72*s;
            const float h=(std::max)(52*s,24*s+ImGui::CalcTextSize(e.text.c_str(),nullptr,false,wrap).y);
            const bool still=ReducedMotion();
            e.rise.tick(1,dt,still,20,.68f);
            const float opacity=still?1.f:std::clamp((std::min)(e.rise.x*2,e.remaining/.15f),0.f,1.f);
            const ImVec2 a{vp->WorkPos.x+vp->WorkSize.x-20*s-w,bottom-h+(1-e.rise.x)*20*s};
            bottom-=h+10*s;
            ImGui::SetNextWindowPos(a);
            ImGui::SetNextWindowSize({w,h});
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0);
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*opacity);
            char key[48]{};
            std::snprintf(key,sizeof(key),"##toast_%08X_%u",ImGui::GetID(id),e.key);
            bool pause=false;
            if(ImGui::Begin(key,nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings|
                   ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoFocusOnAppearing)) {
                if(ImGui::InvisibleButton("dismiss",{w,h},ImGuiButtonFlags_EnableNav)) e.remaining=0;
                pause=ImGui::IsItemHovered() || (ImGui::GetIO().NavVisible && ImGui::IsItemFocused());
                auto* dl=ImGui::GetWindowDrawList();
                GlassSurface(dl,a,{a.x+w,a.y+h},17*s,Paint(Color(ImGuiCol_PopupBg)),
                             Paint(Color(ImGuiCol_Border)),pause?1.f:0.f,0,0,SurfacePart::Popup);
                const ImVec2 mark{a.x+21*s,a.y+h*.5f};
                const ImU32 ink=Paint(Status(e.kind));
                if(e.kind==Severity::Success) DrawIcon(dl,Icon::Check,mark,18*s,ink);
                else if(e.kind==Severity::Error) DrawIcon(dl,Icon::Close,mark,18*s,ink);
                else DrawIcon(dl,Icon::Bell,mark,18*s,ink);
                dl->AddText(ImGui::GetFont(),ImGui::GetFontSize(),{a.x+39*s,a.y+(h-ImGui::CalcTextSize(e.text.c_str(),nullptr,false,wrap).y)*.5f},
                            Paint(Color(ImGuiCol_Text)),e.text.c_str(),nullptr,wrap);
                DrawIcon(dl,Icon::Close,{a.x+w-19*s,mark.y},14*s,Paint(Color(ImGuiCol_TextDisabled)));
            }
            ImGui::End();
            ImGui::PopStyleVar(3);
            if(!pause) e.remaining-=dt;
        }
    }
};
} // namespace caesarui
