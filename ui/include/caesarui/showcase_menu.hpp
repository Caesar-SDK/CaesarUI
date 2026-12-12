#pragma once

// Standalone gallery component. Coordinates are in screen pixels, not device-independent units.
// The selected palette is local to this window and ID stack (PushID to show multiple instances).
#include <caesarui/instruments.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ice_showcase {

inline int ShowcaseMenuSelection() {
    return std::clamp(ImGui::GetStateStorage()->GetInt(ImGui::GetID("##ice_showcase_palette"),0),0,3);
}

inline void DrawShowcaseMenu(ice_glass::Theme& theme, float x, float y, float width, float dpi, bool reduced, bool chinese=true, int* picked=nullptr) {
    if (!(dpi>0.f) || !(width>=100.f*dpi)) return;
    struct Swatch { const char* name; const char* english; ImU32 light,mid,deep; };
    static constexpr Swatch choices[] = {
        {"极光", "Aurora", IM_COL32(126,255,235,255), IM_COL32(57,196,255,255), IM_COL32(92,79,255,255)},
        {"深海", "Lagoon", IM_COL32(80,245,205,255),  IM_COL32(6,161,169,255),  IM_COL32(18,74,174,255)},
        {"日落", "Sunset", IM_COL32(255,219,137,255), IM_COL32(255,133,112,255),IM_COL32(228,53,141,255)},
        {"紫罗兰","Violet",IM_COL32(252,191,255,255), IM_COL32(198,133,255,255),IM_COL32(109,64,245,255)}
    };
    auto* store=ImGui::GetStateStorage();
    auto* draw=ImGui::GetWindowDrawList();
    const auto& p=theme.palette();
    const auto selectedId=ImGui::GetID("##ice_showcase_palette");
    int selected=ShowcaseMenuSelection();
    const char* names[4]{};
    ImU32 markers[4]{};
    for (int i=0;i<4;++i) {
        names[i]=chinese ? choices[i].name : choices[i].english;
        markers[i]=choices[i].mid;
    }
    // Real popup: the palette can be placed in a scrolling child or near
    // the bottom of a viewport and never steals layout space when expanded.
    ImGui::SetCursorScreenPos({x,y});
    if (caesarui::instrument_detail::SelectImpl("##ice_showcase_menu",selected,names,4,
                                                width,reduced || theme.high_contrast(),markers)) {
        store->SetInt(selectedId,selected);
        if (picked) *picked=selected;
    }
    const auto& chosen=choices[selected];
    ImGui::SetCursorScreenPos({x,y+60*dpi});
    ImGui::Dummy({width,174*dpi});
    if (!ImGui::IsItemVisible()) return;
    const auto at=[&](float u,float v){return ImVec2(x+u*dpi,y+v*dpi);};
    const float w=width/dpi;
    const auto sat=[](float a){return std::clamp(a,0.f,1.f);};
    const auto tint=[&](ImU32 c,float opacity) {
        const float a=float((c>>IM_COL32_A_SHIFT)&255)*sat(opacity*ImGui::GetStyle().Alpha);
        return (c&~IM_COL32_A_MASK)|(ImU32(a+.5f)<<IM_COL32_A_SHIFT);
    };
    const auto label=[&](float u,float v,const char* text,ImU32 color) {
        const auto pos=at(u,v);
        draw->AddText({std::round(pos.x),std::round(pos.y-ImGui::GetFontSize()*.5f)},color,text);
    };
    // Keep the palette preview visible behind the expanding popup.
    {
        constexpr float fade=1.f;
        const float pad=9.f, span=w-2*pad;
        const int first=draw->VtxBuffer.Size;
        const int strands=11, samples=64;
        for (int strand=0;strand<strands;++strand) {
            const float k=float(strand)/float(strands-1);
            ImVec2 line[samples+1];
            for (int j=0;j<=samples;++j) {
                const float u=float(j)/float(samples);
                const float t=u*6.2831853f;
                const float envelope=4.f*u*(1.f-u);
                const float y1=std::sin(1.12f*t+.65f)*35.f-8.f;
                const float y2=std::sin(1.32f*t-1.38f)*30.f+8.f;
                const float offset=(y1+(y2-y1)*k)*(.5f+.5f*envelope)
                    +std::sin(3.14159265f*k)*12.f*std::sin(t)*envelope;
                line[j]=at(pad+span*u,130+offset);
            }
            const bool edge=strand==0 || strand==strands-1;
            draw->AddPolyline(line,samples+1,tint(IM_COL32_WHITE,fade*(edge?.96f:.39f)),0,(edge?1.65f:1.f)*dpi);
        }
        const auto c0=ImGui::ColorConvertU32ToFloat4(chosen.light);
        const auto c1=ImGui::ColorConvertU32ToFloat4(chosen.mid);
        const auto c2=ImGui::ColorConvertU32ToFloat4(chosen.deep);
        for(int i=first;i<draw->VtxBuffer.Size;++i) {
            auto& vertex=draw->VtxBuffer[i];
            const float u=sat(((vertex.pos.x-x)/dpi-pad)/span);
            const auto& a=u<.5f?c0:c1; const auto& b=u<.5f?c1:c2;
            const float v=u<.5f?u*2.f:u*2.f-1.f;
            const float alpha=float((vertex.col>>IM_COL32_A_SHIFT)&255)/255.f;
            const float taper=sat(11.f*(std::min)(u,1.f-u));
            vertex.col=ImGui::ColorConvertFloat4ToU32({a.x+(b.x-a.x)*v,a.y+(b.y-a.y)*v,
                a.z+(b.z-a.z)*v,alpha*taper});
        }
        const ImU32 stops[]={chosen.light,chosen.mid,chosen.deep};
        for (int j=0;j<3;++j) {
            const ImU32 c=stops[j];
            char hex[8];
            std::snprintf(hex,sizeof(hex),"#%02X%02X%02X",unsigned(c>>IM_COL32_R_SHIFT)&255u,
                unsigned(c>>IM_COL32_G_SHIFT)&255u,unsigned(c>>IM_COL32_B_SHIFT)&255u);
            const float tw=ImGui::CalcTextSize(hex).x/dpi;
            const bool showHex=w/3.f>tw+28.f;
            const float u=(float(j)+.5f)*w/3.f-(showHex?(tw+10.f)*.5f:0.f);
            draw->AddCircleFilled(at(u,206),5.5f*dpi,tint(c,fade));
            draw->AddCircle(at(u,206),5.5f*dpi,tint(IM_COL32_WHITE,.53f*fade),18,.8f*dpi);
            if (showHex) label(u+14.f,206,hex,tint(p.muted,fade));
        }
    }

}
} // namespace ice_showcase

