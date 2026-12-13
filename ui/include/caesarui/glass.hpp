#pragma once
#include "materials.hpp"
#include <ice_glass/ice_glass.hpp>

namespace caesarui {
// Wallpaper and Content use application coordinates. Wallpaper is the renderer's
// original scene, not the Windows desktop. Content includes the draws already
// emitted below this surface, not its foreground or later draws.
// Desktop is system composition behind a premultiplied window, never a texture.
struct GlassOptions {
    CardMaterial material=CardMaterial::Liquid;
    GlassBackdrop backdrop=GlassBackdrop::Content;
    float radius=12.f;          // Logical pixels, independent of DPI.
    float opacity=1.f;          // Applies to substrate only.
    ice_glass::Tone tone=ice_glass::Tone::Neutral;
    bool trackPointer=true;
};
struct GlassRequest {
    ice_glass::Surface surface;
    GlassBackdrop backdrop;
    float pointerBend=0.f, pointerRadius=0.f; // screen pixels
    ImVec4 coating{0,0,0,-1}; // RGB tint, W = veil; negative retains legacy optics
    SurfacePart part=SurfacePart::Body;
    bool edgeOnly=false; // Leave the existing framebuffer untouched through the center.
    float lowerOverhang=0.f;
};
using GlassSubmit=bool(*)(void*,ImDrawList*,const GlassRequest&);

// Header-only portable call site. Bind an optical backend once per viewport;
// with none bound this still renders a themed, input-transparent surface.
struct GlassSurfaces {
    GlassSubmit submit=nullptr;
    void* context=nullptr;
    float dpi=1.f;
    bool reduced=false, light=false, highContrast=false;

    const MaterialTable* materials=nullptr;
    bool desktopAvailable=false;
    // Paint returns true only for accepted compositor requests. All other
    // visible surfaces have already been painted here. Never register items.
    bool Paint(ImVec2 a,ImVec2 b,float radiusDp,const SurfaceStyle& style,
               SurfaceState state={}) const {
        return PaintOn(ImGui::GetWindowDrawList(),a,b,radiusDp,style,state);
    }
    // Menus may have switched windows by the time a parent row is painted.
    bool PaintOn(ImDrawList* draw,ImVec2 a,ImVec2 b,float radiusDp,const SurfaceStyle& style,
                 SurfaceState state={}) const {
        if(!draw || !(state.coverage>0))return false;
        const float w=b.x-a.x,h=b.y-a.y;
        if(!(w>0&&h>0) || !std::isfinite(w+h+a.x+a.y) || !std::isfinite(radiusDp))return false;
        const auto lo=draw->GetClipRectMin(),hi=draw->GetClipRectMax();
        if(a.x>=hi.x || a.y>=hi.y || b.x<=lo.x || b.y<=lo.y)return false;
        const auto r=Resolve(style,materials);
        const bool contrast=highContrast||HighContrast();
        const float s=material_detail::scale(dpi);
        const float extent=.5f*(std::min)(w,h);
        const float radius=std::clamp(radiusDp*s,0.f,extent);
        const float opacity=std::clamp(r.opacity*ImGui::GetStyle().Alpha*(std::min)(1.f,state.coverage),0.f,1.f);
        if(opacity<=0)return false;
        auto base=state.base.value_or(ImGui::GetStyleColorVec4(state.role));
        if(base.w<=.001f)base=ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
        base.w=1.f;
        auto fill=r.fill.Get(base);
        auto border=r.border.Get(base);
        const bool solid=style.Material()==CardMaterial::Solid;
        const bool desktop=style.Backdrop()==GlassBackdrop::Desktop;
        const bool tracking=!solid && !desktop && !contrast && submit && !state.disabled && !state.reduced && !reduced && !ReducedMotion() &&
            r.pointerBend!=0 && r.pointerRadius>0 && ImGui::IsMousePosValid() &&
            ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
            (ImGui::GetIO().MouseSource!=ImGuiMouseSource_TouchScreen || ImGui::IsMouseDown(0));
        const auto pos=ImGui::GetIO().MousePos;
        float activity=0;
        if(tracking && pos.x>=lo.x && pos.y>=lo.y && pos.x<hi.x && pos.y<hi.y){
            const float dx=std::abs(pos.x-a.x-w*.5f)-w*.5f+radius;
            const float dy=std::abs(pos.y-a.y-h*.5f)-h*.5f+radius;
            const float dist=std::hypot((std::max)(0.f,dx),(std::max)(0.f,dy))+
                (std::min)(0.f,(std::max)(dx,dy))-radius;
            const float band=(std::min)(25.f*s,.68f*extent);
            const float k=std::clamp((dist+band)/(std::max)(.01f,band*.55f),0.f,1.f)*
                std::clamp((4.f*s-dist)/(6.f*s),0.f,1.f);
            activity=k*k*(3.f-2.f*k);
        }
        const float hot=state.disabled?0.f:std::clamp(state.hover,0.f,1.f);
        const float press=state.disabled?0.f:std::clamp(state.press,0.f,1.f);
        bool accepted=false;
        if(!contrast && !solid && submit && (!desktop || desktopAvailable)){
            GlassRequest request{
                {a,b,activity>0?pos:a,radius,r.refraction*s,r.frost,activity,press,
                 ice_glass::Tone::Neutral,s,opacity,r.gloss,light?1.f:0.f,lo,hi},
                style.Backdrop(),activity*r.pointerBend*s,r.pointerRadius*s,
                {fill.x,fill.y,fill.z,r.veil*fill.w},state.part,state.clearCenter&&r.veil==0.f,
                state.lowerOverhang
            };
            accepted=submit(context,draw,request);
        }
        const auto color=[](ImVec4 v,float alpha){
            v.w*=alpha; return ImGui::ColorConvertFloat4ToU32(v);
        };
        if(!accepted) {
            if(contrast || !solid){
                // Do not expose unrelated content if a specific source is missing.
                fill=base;
                if(!contrast){
                    const auto tint=r.fill.Get(base);
                    const float k=tint.w*r.veil;
                    fill.x+=(tint.x-fill.x)*k;fill.y+=(tint.y-fill.y)*k;fill.z+=(tint.z-fill.z)*k;
                }
            }
            const float alpha=state.clearCenter&&!contrast&&!solid?opacity*r.veil:opacity;
            draw->AddRectFilled(a,b,color(fill,contrast?1.f:alpha),radius);
        }
        // Preserve the semantic contrast of checkmarks, actions, moving
        // handles and overlays without changing the optical preset. Keep
        // these cues inside the rim, before the actual foreground glyphs.
        if(accepted && !state.clearCenter && r.fill.role==SurfaceColor::Role::Component){
            const float weight=state.part==SurfacePart::Action?.76f:
                               state.part==SurfacePart::Popup?.84f:
                               state.part==SurfacePart::Thumb?.48f:
                               state.part==SurfacePart::Selection?.73f:
                               state.part==SurfacePart::Track?.38f:0.f;
            const float inset=(std::min)(s,extent*.18f);
            if(weight>0)draw->AddRectFilled({a.x+inset,a.y+inset},{b.x-inset,b.y-inset},
                color(base,opacity*weight*(std::min)(1.f,10.f*r.veil)),(std::max)(0.f,radius-inset));
        }
        const float feedback=state.selected?.16f:0.f;
        if(hot+press+feedback>0 && !contrast && !state.clearCenter)
            draw->AddRectFilled(a,b,color(ImGui::GetStyleColorVec4(ImGuiCol_Text),
                opacity*(.055f*hot+.09f*press+feedback)),radius);
        const float stroke=(std::min)(extent,contrast?2*s:r.borderWidth*s);
        // When the shader rendered the optical rim, a second tessellated
        // border would add a visibly stepped double contour.
        if(stroke>0 && !(accepted&&state.clearCenter&&r.veil==0.f&&!desktop)) {
            if(contrast)border=ImGui::GetStyleColorVec4(ImGuiCol_Border);
            const float inset=stroke*.5f;
            draw->AddRect({a.x+inset,a.y+inset},{b.x-inset,b.y-inset},
                color(border,contrast?1.f:opacity),(std::max)(0.f,radius-inset),0,stroke);
        }
        return accepted;
    }

    // Source-compatible adapter. The old opacity is a multiplier, independent
    // from the sparse overrides; legacy card-only finishes stay available.
    bool Paint(ImVec2 a,ImVec2 b,const GlassOptions& o={}) const {
        if(!(o.opacity>0)||!std::isfinite(o.opacity))return false;
        GlassPatch p;
        SurfaceState state{};
        state.reduced=!o.trackPointer;
        if(o.tone==ice_glass::Tone::Accent)p.paint.fill=SurfaceColor::Accent();
        if(o.tone==ice_glass::Tone::Danger)state.role=ImGuiCol_HeaderActive;
        if(o.material==CardMaterial::Elevated)state.role=ImGuiCol_PopupBg;
        auto style=o.material==CardMaterial::Liquid?SurfaceStyle::Liquid(p,o.backdrop):
                   o.material==CardMaterial::Frosted?SurfaceStyle::Frosted(p,o.backdrop):
                   o.material==CardMaterial::Acrylic?SurfaceStyle::Acrylic(p,o.backdrop):
                   SurfaceStyle::Solid(p.paint);
        const float multiplier=std::clamp(o.opacity,0.f,1.f)*(o.material==CardMaterial::Translucent?.64f:1.f);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*multiplier);
        const bool sent=Paint(a,b,o.radius,style,state);
        ImGui::PopStyleVar();
        return sent;
    }
};

// Like ImGui's style stack, this is scoped to the calling thread and current
// ImGui context. No material table is stored globally. The frame and style
// are copied by value, and callbacks never refer to this stack object.
class [[nodiscard]] MaterialScope {
    inline static thread_local const MaterialScope* top_=nullptr;
    const MaterialScope* previous_=top_;
    ImGuiContext* context_=ImGui::GetCurrentContext();
    SurfacePart part_;
    static bool legacy(SurfacePart part,ImVec2 a,ImVec2 b,float radius,ImU32 color,
                       float hover,float press,bool reduced,bool contrast){
        const auto* scope=Current(part);
        if(!scope)return false;
        auto f=scope->frame;
        f.highContrast|=contrast;
        f.Paint(a,b,radius/material_detail::scale(f.dpi),scope->style,
                {.hover=hover,.press=press,.reduced=reduced,.base=ImGui::ColorConvertU32ToFloat4(color),.part=part});
        return true;
    }
public:
    const GlassSurfaces frame;
    const SurfaceStyle style;
    MaterialScope(const GlassSurfaces& f,const SurfaceStyle& s,SurfacePart p=SurfacePart::All)
        :part_(p),frame(f),style(s){
        top_=this;
        ice_glass::detail::paintPart=&legacy;
    }
    MaterialScope(const MaterialScope&)=delete;
    MaterialScope& operator=(const MaterialScope&)=delete;
    ~MaterialScope(){
        IM_ASSERT(top_==this);
        top_=previous_;
        if(!top_)ice_glass::detail::paintPart=nullptr;
    }
    static const MaterialScope* Current(SurfacePart p=SurfacePart::Body){
        for(auto* node=top_;node;node=node->previous_){
            if(node->context_==ImGui::GetCurrentContext() &&
               (node->part_==SurfacePart::All || node->part_==p))return node;
        }
        return nullptr;
    }
};
}
