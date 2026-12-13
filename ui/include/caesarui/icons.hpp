#pragma once
// Original 24-unit line icons. No font, texture, platform or extra glyph ranges.
#include <caesarui/components.hpp>
#include <caesarui/surface.hpp>
#include <initializer_list>

namespace caesarui {
enum class Icon {
    Grid, Layers, Pointer, Toggle, Compass, Layout, Bell, Table, Activity,
    Droplet, Chart, Palette, Panels, Gauge, Accessibility, Monitor, Terminal,
    Blocks, Sidebar, Inspector, Sun, Moon, ArrowRight, ArrowUpRight, Plus,
    Minus, Check, Close, Star, Refresh, Copy, ChevronDown, Globe, Heart, Play,
    Settings, Playback, Typography, Image, Album, Artist, Pause, Link
};

inline void DrawIcon(ImDrawList* d, Icon glyph, ImVec2 center, float size, ImU32 color) {
    if (!d || !(size > 0)) return;
    const float u=size/24.f, lw=(std::max)(1.f,u*1.85f);
    auto p=[&](float x,float y){return ImVec2(center.x+(x-12)*u,center.y+(y-12)*u);};
    auto stroke=[&](std::initializer_list<ImVec2> path,bool close=false) {
        for (auto v:path) d->PathLineTo(p(v.x,v.y));
        d->PathStroke(color,close?ImDrawFlags_Closed:0,lw);
    };
    auto line=[&](float x,float y,float X,float Y){d->AddLine(p(x,y),p(X,Y),color,lw);};
    auto rect=[&](float x,float y,float X,float Y,float r=2.f){d->AddRect(p(x,y),p(X,Y),color,r*u,0,lw);};
    auto circle=[&](float x,float y,float r){d->AddCircle(p(x,y),r*u,color,0,lw);};
    auto dot=[&](float x,float y,float r){d->AddCircleFilled(p(x,y),r*u,color);};
    switch(glyph) {
    case Icon::Grid: case Icon::Blocks:
        rect(2,2,10,10);rect(2,14,10,22);rect(14,14,22,22);
        if(glyph==Icon::Grid) rect(14,2,22,10); else {line(14,6,22,6);line(18,2,18,10);} break;
    case Icon::Layers:
        stroke({{2,7},{12,2},{22,7},{12,12}},true);
        for(float y:{12.f,17.f}) stroke({{2,y},{12,y+5},{22,y}});break;
    case Icon::Pointer:
        stroke({{4,3},{21,10},{14,12},{20,19},{17,22},{11,15},{9,21}},true);break;
    case Icon::Toggle: rect(1,5,23,19,7);dot(15.5f,12,3.6f);break;
    case Icon::Compass: circle(12,12,10);stroke({{17,7},{14,14},{7,17},{10,10}},true);break;
    case Icon::Layout: case Icon::Sidebar: case Icon::Inspector: case Icon::Table:
        rect(2,3,22,21,3);
        line(glyph==Icon::Inspector?15.f:9.f,glyph==Icon::Layout?10.f:3.f,glyph==Icon::Inspector?15.f:9.f,21);
        if(glyph==Icon::Table || glyph==Icon::Layout) line(2,10,22,10);
        if(glyph==Icon::Table) line(2,15.5f,22,15.5f);break;
    case Icon::Bell:
        d->PathArcTo(p(12,10),7*u,3.14f,6.28f);
        for (auto v:{p(19,13),p(21,17),p(3,17),p(5,13)}) d->PathLineTo(v);
        d->PathStroke(color,ImDrawFlags_Closed,lw);
        d->PathArcTo(p(12,19),2.4f*u,.28f,2.86f);d->PathStroke(color,0,lw);break;
    case Icon::Activity: stroke({{1,13},{6,13},{10,3},{14,21},{18,11},{23,11}});break;
    case Icon::Droplet:
        d->PathLineTo(p(12,1.8f));d->PathArcTo(p(12,14),7.7f*u,-.58f,3.72f);
        d->PathStroke(color,ImDrawFlags_Closed,lw);
        d->PathArcTo(p(12,14),4.4f*u,.4f,1.48f);d->PathStroke(color,0,lw);break;
    case Icon::Chart: rect(3,12,7,21);rect(10,4,14,21);rect(17,8,21,21);break;
    case Icon::Palette:
        d->PathArcTo(center,10*u,1.8f,6.27f);
        d->PathBezierCubicCurveTo(p(22,17),p(12,11),p(13,17));
        d->PathBezierCubicCurveTo(p(14,20),p(13,22),p(9.7f,21.7f));d->PathStroke(color,0,lw);
        dot(6.5f,12,1.5f);dot(10,7,1.5f);dot(16,8,1.5f);break;
    case Icon::Panels: rect(2,3,12,21);rect(15,3,22,11);rect(15,14,22,21);break;
    case Icon::Gauge:
        d->PathArcTo(p(12,14),10*u,2.59f,6.84f);d->PathStroke(color,0,lw);
        line(12,14,17,8);dot(12,14,1.7f);break;
    case Icon::Accessibility:
        circle(12,4,2.4f);stroke({{2,8},{12,10},{22,8}});line(12,10,12,15);
        stroke({{6,22},{12,15},{18,22}});break;
    case Icon::Monitor: rect(2,3,22,17);line(12,17,12,21);line(7,21,17,21);break;
    case Icon::Terminal: rect(2,3,22,21);stroke({{6,8},{10,12},{6,16}});line(12,16,18,16);break;
    case Icon::Sun:
        circle(12,12,4.5f);
        for(int j=0;j<8;j++) {
            float x=std::cos(.785398f*j),y=std::sin(.785398f*j);
            line(12+7.6f*x,12+7.6f*y,12+11*x,12+11*y);
        } break;
    case Icon::Moon:
        d->PathArcTo(center,9.5f*u,.27f,4.44f);
        d->PathBezierCubicCurveTo(p(7,10),p(14,17),p(21,14.5f));d->PathStroke(color,0,lw);break;
    case Icon::ArrowRight: line(3,12,21,12);stroke({{14,5},{21,12},{14,19}});break;
    case Icon::ArrowUpRight: line(5,19,19,5);stroke({{6,5},{19,5},{19,18}});break;
    case Icon::Plus: line(12,3,12,21);line(3,12,21,12);break;
    case Icon::Minus: line(3,12,21,12);break;
    case Icon::Close: line(5,5,19,19);line(5,19,19,5);break;
    case Icon::Check: stroke({{3,12},{9,18},{21,6}});break;
    case Icon::Star:
        for(int j=0;j<10;j++){
            float r=j%2?5.6f:10.7f;
            d->PathLineTo(p(12+r*std::sin(j*.62831853f),12-r*std::cos(j*.62831853f)));
        }
        d->PathStroke(color,ImDrawFlags_Closed,lw);break;
    case Icon::Refresh:
        d->PathArcTo(center,9*u,-.7f,4.69f);d->PathStroke(color,0,lw);
        stroke({{13,5},{20,6},{20,0}});break;
    case Icon::Copy: rect(8,8,22,22);stroke({{16,5},{16,2},{2,2},{2,16},{5,16}});break;
    case Icon::ChevronDown: stroke({{5,9},{12,16},{19,9}});break;
    case Icon::Globe:
        circle(12,12,10);line(2,12,22,12);d->AddEllipse(center,{4.5f*u,10*u},color,0,24,lw);break;
    case Icon::Heart:
        d->PathLineTo(p(12,21));d->PathBezierCubicCurveTo(p(-10,6),p(10,-1),p(12,8));
        d->PathBezierCubicCurveTo(p(14,-1),p(34,6),p(12,21));d->PathStroke(color,0,lw);break;
    case Icon::Play: stroke({{7,3},{21,12},{7,21}},true);break;
    case Icon::Settings: {
        // Six broad teeth read as a gear, even in a compact 19-unit sidebar.
        constexpr float tau=6.28318530718f;
        for(int tooth=0;tooth<6;++tooth){
            const float a=float(tooth)*tau/6.f-1.57079632679f;
            const auto vertex=[&](float angle,float radius){
                d->PathLineTo(p(12+radius*std::cos(a+angle),12+radius*std::sin(a+angle)));
            };
            vertex(-.49f,7.9f);vertex(-.29f,7.9f);vertex(-.21f,10.25f);
            vertex(.21f,10.25f);vertex(.29f,7.9f);vertex(.49f,7.9f);
        }
        d->PathStroke(color,ImDrawFlags_Closed,lw);
        circle(12,12,3.15f);break;
    }
    case Icon::Playback:
        circle(12,12,9.45f);
        d->AddTriangleFilled(p(9.8f,7.7f),p(16.35f,12),p(9.8f,16.3f),color);break;
    case Icon::Typography:
        stroke({{2.5f,19.5f},{8.9f,4},{15.35f,19.5f}});
        line(5,14.15f,12.9f,14.15f);
        line(15.1f,10.35f,21.7f,10.35f);line(18.4f,10.35f,18.4f,19.5f);
        break;
    case Icon::Image:
        rect(2.4f,4,21.6f,20,2.8f);dot(15.75f,8.85f,1.75f);
        stroke({{4.8f,16.8f},{8.55f,12.7f},{12.6f,16.8f},{15.1f,14.25f},{18.9f,16.8f}});break;
    case Icon::Album:
        circle(12,12,9.55f);circle(12,12,2.85f);
        d->PathArcTo(center,6.45f*u,3.52f,4.41f);d->PathStroke(color,0,lw);
        d->PathArcTo(center,6.45f*u,.38f,1.27f);d->PathStroke(color,0,lw);break;
    case Icon::Artist:
        circle(8.25f,7.15f,3.35f);
        d->PathLineTo(p(2.8f,19.5f));
        d->PathBezierCubicCurveTo(p(2.8f,12.45f),p(11.15f,11.95f),p(13.35f,17.35f));
        d->PathStroke(color,0,lw);
        line(17.25f,16,17.25f,6.2f);stroke({{17.25f,6.2f},{21.2f,7.1f},{21.2f,10.05f}});
        d->AddEllipseFilled(p(15.4f,16.4f),{2.65f*u,1.9f*u},color,-.34f,20);break;
    case Icon::Pause:
        d->AddRectFilled(p(6.1f,4.6f),p(10.15f,19.4f),color,1.12f*u);
        d->AddRectFilled(p(13.85f,4.6f),p(17.9f,19.4f),color,1.12f*u);break;
    case Icon::Link:
        d->PathLineTo(p(9.9f,8.2f));
        d->PathLineTo(p(13.9f,4.2f));
        d->PathBezierCubicCurveTo(p(18,0.1f),p(23.9f,6),p(19.8f,10.1f));
        d->PathLineTo(p(15.8f,14.1f));d->PathStroke(color,0,lw);
        d->PathLineTo(p(14.1f,15.8f));d->PathLineTo(p(10.1f,19.8f));
        d->PathBezierCubicCurveTo(p(6,23.9f),p(.1f,18),p(4.2f,13.9f));
        d->PathLineTo(p(8.2f,9.9f));d->PathStroke(color,0,lw);
        line(9.4f,14.6f,14.6f,9.4f);break;
    }
}

inline bool IconButton(const char* id, Icon glyph, const char* tooltip=nullptr, bool selected=false,
                       float side=0, bool filled=false) {
    using namespace component_detail;
    const float h=side>0 ? side : ImGui::GetFrameHeight();
    const bool hit=ImGui::InvisibleButton(id,{h,h},ImGuiButtonFlags_EnableNav);
    if (!ImGui::IsItemVisible()) return hit;
    const bool hot=ImGui::IsItemHovered(), down=ImGui::IsItemActive();
    const auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
    ImGui::PushID(id);
    float t=Motion("hover",hot?1.f:0.f,ReducedMotion()),k=Motion("down",down?1.f:0.f,ReducedMotion());
    ImGui::PopID();
    auto* dl=ImGui::GetWindowDrawList();
    if (filled || selected || HighContrast() || (t+k>0 && MaterialScope::Current()))
        GlassSurface(dl,a,b,h*.5f,ImGui::GetColorU32(selected?ImGuiCol_Header:ImGuiCol_FrameBg),
                     ImGui::GetColorU32(ImGuiCol_Border,HighContrast()?1.f:.50f),t,k,.52f,
                     selected?SurfacePart::Selection:SurfacePart::Body,filled||selected||HighContrast()?1.f:(std::max)(t,k));
    else if(t+k>0)
        dl->AddCircleFilled({a.x+h*.5f,a.y+h*.5f},h*.5f,ImGui::GetColorU32(ImGuiCol_ButtonHovered,t*.8f+k*.2f));
    DrawIcon(dl,glyph,{a.x+h*.5f,a.y+h*.5f},h*(ReducedMotion()?.5f:.5f-.04f*k),
             ImGui::GetColorU32(selected?ImGuiCol_CheckMark:ImGuiCol_Text));
    if (Any(tooltip) && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) MaterialTooltip(tooltip);
    return hit;
}
} // namespace caesarui
