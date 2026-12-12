#pragma once
// Showcase extension of Slider. Uses the same native hit rectangle and portable
// refraction as the compact control, plus a calibrated ruler and rolling value.
#include <caesarui/instruments.hpp>
#include <cstdio>

namespace ice_showcase {
inline void DrawShowcaseSlider(ice_glass::Theme& theme, float x, float y,
                               float width, float dpi, bool reduced, bool chinese=true) {
    using namespace caesarui::instrument_detail;
    if (!(dpi > 0) || width < 160*dpi) return;
    const auto& p = theme.palette();
    const bool hc = theme.high_contrast() || caesarui::HighContrast();
    const bool still = Still(reduced) || hc;
    const float s = (std::min)(dpi,width/320.f);
    const float left = x+60*s, right = x+width-60*s, span = right-left;
    const float cy = std::round(y+99*dpi), grab = 70*s, hit = 74*dpi;
    ImGui::PushID("##refractive-ruler");
    auto* state = ImGui::GetStateStorage();
    const ImGuiID valueKey = ImGui::GetID("value");
    float value = state->GetFloat(valueKey,64.f);
    ImGui::SetCursorScreenPos({left-grab*.5f-2,cy-hit*.5f});
    SliderHit(value,0.f,100.f,span+grab+4,hit,grab);
    state->SetFloat(valueKey,value);
    const bool active = ImGui::IsItemActive(), hot = ImGui::IsItemHovered();
    if (hot || active) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    const auto pos = Track("slide",value*.01f,still,54,.92f);
    const float speed = Clamp01(std::abs(pos.v)*.64f);
    const float open = Track("open",active?1.f:0.f,still,24,.64f).x;
    const float hover = Motion("hover",hot?1.f:0.f,still);
    const float rx = (35+3*hover+17*open+4*speed)*s;
    const float ry = (19+2*hover+10*open-2*speed)*s;
    const float cx = left+span*Clamp01(pos.x);
    const Lens lens{cx,cy,rx,ry,hc?0.f:Clamp01(pos.x)*(.68f+.47f*Clamp01(open))};
    auto* dl = ImGui::GetWindowDrawList();
    const auto text = [&](float px, float py, const char* str, ImU32 color, float anchor) {
        const auto size = ImGui::CalcTextSize(str);
        dl->AddText({std::round(px-size.x*anchor),std::round(py-size.y*.5f)},
                    ImGui::GetColorU32(color),str);
    };
    const auto accent = caesarui::AccentColor();
    text(x,y+19*dpi,chinese?"折射强度":"Refraction",p.text,0);
    // Keep glyphs at their rasterised size. Only the two adjacent numbers
    // are clipped into the slot, with no arbitrary text scaling or blur.
    const float line = ImGui::GetTextLineHeight()+4*dpi, center = y+19*dpi;
    const float number = std::clamp(Track("readout",std::round(value),still,36,.87f).x,0.f,100.f);
    dl->PushClipRect({x+width*.55f,center-line*.5f},{x+width,center+line*.5f},true);
    for (int n=int(number);n<=int(std::ceil(number));++n) {
        char buffer[12];
        std::snprintf(buffer,sizeof(buffer),"%d%%",n);
        text(x+width,center+(n-number)*line,buffer,p.ice,1);
    }
    dl->PopClipRect();
    constexpr const char* labels[] = {"0","25","50","75","100"};
    for (int i=0;i<=4;++i) {
        if (width<260*dpi && (i&1)) continue;
        text(left+span*.25f*i,cy+55*dpi,labels[i],p.muted,.5f);
    }
    const int ticks = span < 240*dpi ? 20 : 40;
    for (int i=0;i<=ticks;++i) {
        const bool major = i%(ticks/4)==0;
        const float px = left+span*i/ticks;
        const float extent = (major?20.f:11.f)*s;
        const float weight = (std::max)(1.f,(major?1.6f:1.f)*s);
        const auto color = ImGui::GetColorU32(p.muted,hc?1.f:major?.9f:.52f);
        if (std::abs(px-cx) < rx) {
            ImVec2 points[15];
            for (int j=0;j<15;++j) points[j]=lens.warp(px,cy+extent*(j/7.f-1.f));
            dl->AddPolyline(points,15,color,0,weight);
        } else {
            dl->AddLine({px,cy-extent},{px,cy+extent},color,weight);
        }
    }
    lens.rail(dl,left,right,4*s,Paint(accent),ImGui::GetColorU32(p.border));
    const ImVec2 a{cx-rx,cy-ry}, b{cx+rx,cy+ry};
    const auto frost = hc ? Color(ImGuiCol_FrameBg) :
        Fade(Mix(ImVec4(1,1,1,1),accent,.16f),.53f-.36f*Clamp01(open));
    caesarui::GlassSurface(dl,a,b,ry,Paint(frost),ImGui::GetColorU32(p.border),hover,0,1.35f);
    dl->AddRectFilled({cx-1.5f*s,cy-11*s},{cx+1.5f*s,cy+11*s},
                      Paint(hc ? Color(ImGuiCol_Text) : Ink(accent)),1.5f*s);
    FocusRing(a,b,ry);
    ImGui::PopID();
}
} // namespace ice_showcase
