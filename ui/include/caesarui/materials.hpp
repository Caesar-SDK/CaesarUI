#pragma once
#include "preferences.hpp"
#include <ice_glass/ice_glass.hpp>
#include <algorithm>
#include <cmath>
#include <optional>

namespace caesarui {
// Original values remain stable for applications that store the enum.
enum class CardMaterial { Solid, Translucent, Frosted, Liquid, Acrylic, Elevated };
enum class GlassBackdrop { Wallpaper, Content, Desktop };

struct SurfaceColor {
    enum class Role { Component, Accent, Border, Fixed };
    Role role=Role::Component;
    ImU32 value=0;
    static constexpr SurfaceColor Component(){return {};}
    static constexpr SurfaceColor Accent(){return {Role::Accent};}
    static constexpr SurfaceColor Border(){return {Role::Border};}
    static constexpr SurfaceColor Fixed(ImU32 c){return {Role::Fixed,c};}
    ImVec4 Get(ImVec4 base) const {
        switch(role) {
        case Role::Accent: return AccentColor();
        case Role::Border: return ImGui::GetStyleColorVec4(ImGuiCol_Border);
        case Role::Fixed: return ImGui::ColorConvertU32ToFloat4(value);
        default: return base;
        }
    }
};
struct PaintPatch {
    std::optional<SurfaceColor> fill, border;
    std::optional<float> borderWidth, opacity;
};
struct GlassPatch {
    PaintPatch paint;
    std::optional<float> frost, veil, refraction, gloss, pointerBend, pointerRadius;
};
struct MaterialTable {
    GlassPatch liquid, frosted, acrylic;
    PaintPatch solid;
};
// Roles describe geometry, not materials. A nested scope can replace just
// one role while the rest of a compound control keeps its outer style.
using ice_glass::SurfacePart;
struct SurfaceState {
    float hover=0, press=0;
    bool selected=false, disabled=false, reduced=false;
    ImGuiCol role=ImGuiCol_ChildBg;
    std::optional<ImVec4> base;
    SurfacePart part=SurfacePart::Body;
    float coverage=1.f; // component animation, independent of material opacity
    bool clearCenter=false; // Keep semantic/press overlays off a lens center.
    float lowerOverhang=0.f; // Screen pixels of clear lens below its track.
};
class SurfaceStyle {
    CardMaterial kind_;
    GlassBackdrop source_;
    GlassPatch patch_;
    SurfaceStyle(CardMaterial k,GlassBackdrop s,const GlassPatch& p):kind_(k),source_(s),patch_(p){}
public:
    static SurfaceStyle Liquid(GlassPatch p={},GlassBackdrop s=GlassBackdrop::Content){return {CardMaterial::Liquid,s,p};}
    static SurfaceStyle Frosted(GlassPatch p={},GlassBackdrop s=GlassBackdrop::Content){return {CardMaterial::Frosted,s,p};}
    static SurfaceStyle Acrylic(GlassPatch p={},GlassBackdrop s=GlassBackdrop::Content){return {CardMaterial::Acrylic,s,p};}
    static SurfaceStyle Solid(PaintPatch p={}){return {CardMaterial::Solid,GlassBackdrop::Content,{p}};}
    CardMaterial Material() const {return kind_;}
    GlassBackdrop Backdrop() const {return source_;}
    const GlassPatch& Overrides() const {return patch_;}
};
struct ResolvedMaterial {
    SurfaceColor fill{},border=SurfaceColor::Border();
    float borderWidth=0,opacity=1;
    float frost=0,veil=1,refraction=0,gloss=0,pointerBend=0,pointerRadius=0;
};
namespace material_detail {
inline float scale(float dpi) {return std::isfinite(dpi)?std::clamp(dpi,.75f,4.f):1.f;}
inline ResolvedMaterial defaults(CardMaterial kind) {
    using enum CardMaterial;
    const auto line=SurfaceColor::Border();
    switch(kind){
    case Liquid:  return {{},line,0,1,.06f,.10f,16,1,5,55};
    case Frosted: return {{},line,0,1,.62f,.24f,13,.84f,4,48};
    case Acrylic: return {{},line,1,1,.12f,.62f,1,.28f,0,48};
    default:      return {{},line,1,1};
    }
}
inline void assign(float& dst,std::optional<float> src,float low,float high){
    if(src && std::isfinite(*src)) dst=std::clamp(*src,low,high);
}
inline void apply(ResolvedMaterial& r,const PaintPatch& p){
    if(p.fill) r.fill=*p.fill;
    if(p.border) r.border=*p.border;
    assign(r.opacity,p.opacity,0,1);
    assign(r.borderWidth,p.borderWidth,0,4);
}
inline void apply(ResolvedMaterial& r,const GlassPatch& p){
    apply(r,p.paint);
    assign(r.frost,p.frost,0,1);
    assign(r.veil,p.veil,0,1);
    assign(r.refraction,p.refraction,-96,96);
    assign(r.gloss,p.gloss,0,2.5f);
    assign(r.pointerBend,p.pointerBend,-60,60);
    assign(r.pointerRadius,p.pointerRadius,0,280);
}
}
// No ImGui context needed. A resolved value never becomes an implicit override.
inline ResolvedMaterial Resolve(const SurfaceStyle& style,const MaterialTable* table=nullptr){
    using namespace material_detail;
    const auto k=style.Material();
    auto r=defaults(k);
    if(k==CardMaterial::Solid) {
        if(table) apply(r,table->solid);
        apply(r,style.Overrides().paint);
    } else {
        if(table) apply(r,k==CardMaterial::Liquid?table->liquid:
                         k==CardMaterial::Frosted?table->frosted:table->acrylic);
        apply(r,style.Overrides());
    }
    return r;
}
} // namespace caesarui
