#pragma once

// Portable surface for small controls. No capture, texture or render pass.
#include <caesarui/glass.hpp>
#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace caesarui {

namespace surface_detail {
// AddRect limits rounding to a pixel below half the shorter side. Use true
// semicircles for capsules so a resting 20px knob stays circular at 100% DPI.
inline void Shape(ImDrawList* dl, ImVec2 a, ImVec2 b, float r, ImU32 color, float stroke=0) {
    if (!(color & IM_COL32_A_MASK)) return;
    const float w = b.x-a.x, h = b.y-a.y;
    if (w < h-.01f || r < h*.5f-.01f || h <= stroke+2) {
        if (stroke > 0) dl->AddRect(a,b,color,r,0,stroke);
        else dl->AddRectFilled(a,b,color,r);
        return;
    }
    const float cy = (a.y+b.y)*.5f;
    if (w <= h+.01f) {
        const ImVec2 c{(a.x+b.x)*.5f,cy};
        if (stroke > 0) dl->AddCircle(c,h*.5f,color,0,stroke);
        else dl->AddCircleFilled(c,h*.5f,color);
        return;
    }
    const float radius = (h-stroke)*.5f;
    constexpr float halfPi = 1.57079633f;
    dl->PathArcTo({b.x-h*.5f,cy},radius,-halfPi,halfPi);
    dl->PathArcTo({a.x+h*.5f,cy},radius,halfPi,3*halfPi);
    if (stroke > 0) dl->PathStroke(color,ImDrawFlags_Closed,stroke);
    else dl->PathFillConvex(color);
}
} // namespace surface_detail

// True means the scope handled this part, including solid, clipped and
// fallback draws. PaintOn's return value refers only to compositor requests.
inline bool PaintPart(ImDrawList* dl,ImVec2 a,ImVec2 b,float radius,ImU32 face,
                      SurfacePart part,float hover=0,float press=0,float coverage=1){
    const auto* scope=MaterialScope::Current(part);
    if(!scope)return false;
    auto base=ImGui::ColorConvertU32ToFloat4(face);
    base.w=1.f; // GetColorU32 already included style alpha; PaintOn applies it once.
    SurfaceState state{.hover=hover,.press=press,.base=base,.part=part,.coverage=coverage};
    scope->frame.PaintOn(dl,a,b,radius/material_detail::scale(scope->frame.dpi),scope->style,state);
    return true;
}

// Plain text anchored by the native tooltip window. The caller decides
// when to open it, including hover delays or clipped table cell checks.
inline void MaterialTooltip(const char* text,const char* end=nullptr){
    const bool bound=MaterialScope::Current(SurfacePart::Popup)!=nullptr;
    if(bound){
        ImGui::SetNextWindowBgAlpha(0);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize,0);
    }
    if(ImGui::BeginTooltip()){
        if(bound){
            const auto a=ImGui::GetWindowPos(),size=ImGui::GetWindowSize();
            const auto* vp=ImGui::GetMainViewport();
            auto* dl=ImGui::GetWindowDrawList();
            dl->PushClipRect(vp->Pos,{vp->Pos.x+vp->Size.x,vp->Pos.y+vp->Size.y},false);
            PaintPart(dl,a,{a.x+size.x,a.y+size.y},ImGui::GetStyle().PopupRounding,
                      ImGui::GetColorU32(ImGuiCol_PopupBg),SurfacePart::Popup);
            dl->PopClipRect();
        }
        ImGui::TextUnformatted(text,end);
        ImGui::EndTooltip();
    }
    if(bound)ImGui::PopStyleVar();
}

// Rectangular state layers (active rows, selection bands, rails) keep
// their inexpensive flat fill when no material was requested.
inline void FillPart(ImDrawList* dl,ImVec2 a,ImVec2 b,ImU32 color,float radius,
                     SurfacePart part=SurfacePart::Selection,float coverage=1.f){
    if(!PaintPart(dl,a,b,radius,color,part,0,0,coverage))dl->AddRectFilled(a,b,color,radius);
}

// Pair with ImGui::EndChild, including when clipped. Preserve native child
// sizing, scrollbars and item navigation. Never draw over the scrollbar.
inline bool BeginMaterialChild(const char* id,ImVec2 size,ImGuiChildFlags childFlags=0,
                               ImGuiWindowFlags windowFlags=0){
    if(!MaterialScope::Current(SurfacePart::Panel) || (windowFlags&ImGuiWindowFlags_NoBackground))
        return ImGui::BeginChild(id,size,childFlags,windowFlags);
    auto* parent=ImGui::GetWindowDrawList();
    const auto lo=parent->GetClipRectMin(),hi=parent->GetClipRectMax();
    const bool visible=ImGui::BeginChild(id,size,childFlags,windowFlags|ImGuiWindowFlags_NoBackground);
    if(visible){
        const auto a=ImGui::GetWindowPos(),wh=ImGui::GetWindowSize();
        // Draw on the parent's channel before the child list is executed.
        parent->PushClipRect(lo,hi,true);
        PaintPart(parent,a,{a.x+wh.x,a.y+wh.y},ImGui::GetStyle().ChildRounding,
                  ImGui::GetColorU32(ImGuiCol_ChildBg),SurfacePart::Panel);
        parent->PopClipRect();
    }
    return visible;
}

// Pass screen coordinates, a radius in pixels and colours from GetColorU32()
// (style alpha already applied). depth=0 removes the cast shadow. This paints
// only the material. The caller owns layout, clipping, hit testing and text.
inline void GlassSurface(ImDrawList* dl, ImVec2 a, ImVec2 b, float radius,
                         ImU32 fill, ImU32 border, float hover = 0.f,
                         float press = 0.f, float depth = 1.f,
                         SurfacePart part=SurfacePart::Body,float coverage=1.f) {
    const float w = b.x-a.x, h = b.y-a.y;
    if (!dl || !(w > 0 && h > 0) || ((fill | border) & IM_COL32_A_MASK) == 0) return;
    if(PaintPart(dl,a,b,radius,fill,part,hover,press,coverage))return;
    const float radiusLimit = .5f * (std::min)(w, h);
    const float r = std::clamp(radius, 0.f, radiusLimit);
    const float s = ImGui::GetFontSize()/16.f;
    if (HighContrast()) {
        surface_detail::Shape(dl,a,b,r,fill);
        surface_detail::Shape(dl,a,b,r,border,(std::max)(1.f,2*s));
        return;
    }
    hover = std::clamp(hover,0.f,1.f);
    press = std::clamp(press,0.f,1.f);
    const ImVec4 base = ImGui::ColorConvertU32ToFloat4(fill);
    const float opacity = (std::max)(base.w, ImGui::ColorConvertU32ToFloat4(border).w);
    const float elevation = std::clamp(depth,0.f,2.f) * (1+.25f*hover-.42f*press);
    if (elevation > 0 && base.w > 0) {
        // Contact and penumbra. Attenuate both for low-opacity or disabled glass.
        for (int i = 3; i > 0; --i) {
            const float spread = (i-1)*.85f*s*elevation;
            const float offset = i*1.1f*s*elevation;
            const auto alpha = int((i == 1 ? 21 : i == 2 ? 11 : 5)*base.w*elevation+.5f);
            dl->AddRectFilled({a.x-spread,a.y+offset-spread},{b.x+spread,b.y+offset+spread},
                              IM_COL32(6,14,30,alpha),r+spread);
        }
    }

    // Shade the rounded fill's own vertices. Preserve the tessellator's AA
    // coverage, and never touch vertices belonging to an earlier draw call.
    const int first = dl->VtxBuffer.Size;
    surface_detail::Shape(dl,a,b,r,fill);
    const float top = .066f + .043f*hover - .035f*press;
    for (int i = first; i < dl->VtxBuffer.Size; ++i) {
        auto& v = dl->VtxBuffer[i];
        const float y = std::clamp((v.pos.y-a.y)/h,0.f,1.f);
        const float lift = (1-y)*top;
        const float gain = 1-lift-y*.055f;
        const auto rgb = ImGui::ColorConvertFloat4ToU32(
            {base.x*gain+lift,base.y*gain+lift,base.z*gain+lift,0});
        v.col = (v.col & IM_COL32_A_MASK) | rgb;
    }

    const float stroke = (std::max)(1.f,s);
    surface_detail::Shape(dl,a,b,r,border,stroke);
    if (radiusLimit < 3*s || !base.w) return;
    // A bright upper-left bevel and a weaker reflected light at bottom right.
    // The curved corners inherit their light from the local edge normal.
    const int rim = dl->VtxBuffer.Size;
    const float inset = .35f*s;
    surface_detail::Shape(dl,{a.x+inset,a.y+inset},{b.x-inset,b.y-inset},
                          (std::max)(0.f,r-inset),IM_COL32_WHITE,1.26f*stroke);
    const float strength = opacity*(.49f+.18f*hover+.10f*press);
    const float dx = w*.5f-r, dy = h*.5f-r;
    for (int i = rim; i < dl->VtxBuffer.Size; ++i) {
        auto& v = dl->VtxBuffer[i];
        const float x = v.pos.x-(a.x+b.x)*.5f, y = v.pos.y-(a.y+b.y)*.5f;
        const float nx = x-std::clamp(x,-dx,dx);
        const float ny = y-std::clamp(y,-dy,dy);
        const float n = (std::max)(r,1.f);
        const float light = std::clamp((-.55f*nx-.84f*ny)/n,-1.f,1.f);
        const float falloff = light*light*(light > 0 ? 1.f : .56f);
        const auto aaCoverage = (v.col & IM_COL32_A_MASK) >> IM_COL32_A_SHIFT;
        v.col = IM_COL32(255,255,255,int(aaCoverage*strength*falloff+.5f));
    }
    // A narrow glint tracks the pointer along the straight part of the rim.
    if (hover > .001f && w-2*r > 8*s && !ReducedMotion() && ImGui::IsMousePosValid()) {
        const float left = a.x+r, right = b.x-r;
        const float x = std::clamp(ImGui::GetIO().MousePos.x,left,right);
        const ImU32 bright = IM_COL32(255,255,255,int(opacity*hover*114));
        const ImU32 clear = IM_COL32(255,255,255,0);
        dl->AddRectFilledMultiColor({(std::max)(left,x-26*s),a.y},{x,a.y+stroke},
                                    clear,bright,bright,clear);
        dl->AddRectFilledMultiColor({x,a.y},{(std::min)(right,x+26*s),a.y+stroke},
                                    bright,clear,clear,bright);
    }
}

} // namespace caesarui
