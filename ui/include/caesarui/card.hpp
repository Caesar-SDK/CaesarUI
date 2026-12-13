#pragma once
// A card only paints its substrate. Paint labels / icons afterwards at native
// pixel size. Only the sampled *backdrop* is refracted, never the foreground.
#include <ice_glass/ice_glass.hpp>
#include "glass.hpp"
#include <algorithm>
#include <cmath>

namespace caesarui {

// Legacy options retain their sentinel and multiplier semantics.

struct CardOptions {
    CardMaterial material = CardMaterial::Liquid;
    float dpi = 1.f;           // Same scale as Theme::begin_frame.
    float radius = 18.f;       // Logical pixels; the input rectangle is in screen pixels.
    bool light = false;
    bool reduced = false;      // No pointer tracking or spring displacement.
    bool hot = false;
    bool pressed = false;
    ImU32 tint = 0;            // Optional wash; the alpha channel sets strength.
    float opacity = 1.f;       // Substrate only, does not fade the caller's text.
    float frost = -1.f;        // 0..1 or negative to choose by material.
    float gloss = 1.f;         // Reflection multiplier, 0..2.
    float elevation = -1.f;    // Logical shadow spread; zero disables it.
    bool track_pointer = true;
    float refraction = -1.f;   // Logical px at the rim. Negative chooses by material.
};

namespace card_detail {
inline float unit(float x) { return std::clamp(x, 0.f, 1.f); }
inline float scale(float x) { return std::isfinite(x) ? std::clamp(x, .75f, 4.f) : 1.f; }

struct Finish {
    float frost, veil, sheen, spread, refraction;
    bool lens;
};
constexpr Finish legacyFinish(CardMaterial m) {
    // Optical-density and elevation presets; no per-component color palette.
    switch (m) {
        case CardMaterial::Solid:       return {1.f, 1.f, 0.f, 0.f, 0.f, false};
        case CardMaterial::Translucent: return {0.f, .29f, .34f, 7.f, 0.f, false};
        case CardMaterial::Frosted:     return {.62f, .66f, .69f, 19.f, 13.f, true};
        case CardMaterial::Acrylic:     return {.43f, .48f, .84f, 20.f, 18.f, true};
        case CardMaterial::Elevated:    return {1.f, 1.f, .25f, 23.f, 0.f, false};
        default:                        return {.22f, .31f, 1.f, 21.f, 23.f, true};
    }
}

// A linear wash on a rounded fill. Preserve ImGui's antialiasing coverage.
// No PushClipRect, extra draw command, vertex buffer copy, or texture needed.
inline void wash(ImDrawList& dl, ImVec2 a, ImVec2 b, float r, ImU32 color, float strength) {
    if (strength <= .001f) return;
    const int start = dl.VtxBuffer.Size;
    dl.AddRectFilled(a,b,color,r);
    const float ix = 1.f / (b.x-a.x), iy = 1.f / (b.y-a.y);
    for (int i = start; i < dl.VtxBuffer.Size; ++i) {
        auto& v = dl.VtxBuffer[i];
        const float light = unit(1.f - .32f*(v.pos.x-a.x)*ix - .84f*(v.pos.y-a.y)*iy);
        const float alpha = static_cast<float>(v.col >> IM_COL32_A_SHIFT) * strength * light;
        v.col = (v.col & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha+.5f) << IM_COL32_A_SHIFT);
    }
}

// One continuous strip, not a pile of full translucent rectangles: the
// shadow must stay OUTSIDE a lens already painted by a batched compositor.
// Along its perimeter each sample has a normal, so a reflection can travel
// across a straight edge as well as wrap around the corner.
inline void edge(ImDrawList& dl, ImVec2 a, ImVec2 b, float r, float s,
                 float spread, float gloss, float alpha, float hot, bool light,
                 bool tracking, ImU32 reflection) {
    const float w = b.x-a.x, h = b.y-a.y;
    const int arc = int(std::clamp(std::ceil(1.6f*std::sqrt(r)), 5.f, 20.f));
    const int nx = tracking ? int(std::clamp((w-2*r)/(28.f*s), 0.f, 18.f)) : 0;
    const int ny = tracking ? int(std::clamp((h-2*r)/(28.f*s), 0.f, 18.f)) : 0;
    const int points = 4*(arc+1) + 2*(nx+ny);
    const int layers = gloss > 0.f ? 8 : 5;
    const ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
    const ImVec2 p = ImGui::GetIO().MousePos;
    const float invFalloff = 1.f / (84.f*s);
    const float band = (std::min)(r*.30f, (std::max)(1.f, .9f*s));
    const float shade = alpha * (light ? .10f : .22f) * unit(spread / (9.f*s));
    const ImU32 shadeColor = light ? IM_COL32(20,32,56,255) : IM_COL32(2,6,17,255);
    const ImU32 clear = shadeColor & ~IM_COL32_A_MASK;

    dl.PrimReserve(points*(layers-1)*6, points*layers);
    const unsigned first = dl._VtxCurrentIdx; // PrimReserve may start a new VtxOffset.
    const auto sample = [&](float x, float y, float dx, float dy) {
        const auto vertex = [&](float d, ImU32 col, float push=0.f) {
            dl.PrimWriteVtx({x+dx*d,y+dy*d+push},uv,col);
        };
        const auto shadow = [&](float k) {
            return ImGui::GetColorU32(shadeColor, shade*(.75f+.25f*dy)*k);
        };
        // Contact falloff and a wider ambient penumbra. The DX11 pass
        // already drew its edge; stop at the contour in that case.
        vertex(spread+.5f, clear, spread*.51f);
        vertex(spread*.55f+.5f, shadow(.15f), spread*.33f);
        vertex(spread*.22f+.5f, shadow(.42f), spread*.14f);
        vertex(.5f, shadow(1.f));
        if (gloss<=0.f) { vertex(-.45f, clear); return; }
        const float upper = unit(-.89f*dy-.46f*dx);
        const float kick = unit(.70f*dx+.71f*dy);
        float shine = .16f + .39f*upper*upper + .34f*kick*kick*kick;
        if (tracking) {
            const float u=(x-p.x)*invFalloff, v=(y-p.y)*invFalloff;
            shine += .36f*hot / (1.f+u*u+v*v);
        }
        const float intensity = alpha * unit(shine*gloss);
        vertex(-band*.45f, ImGui::GetColorU32(IM_COL32_WHITE,intensity));
        vertex(-band*1.14f, ImGui::GetColorU32(IM_COL32_WHITE,intensity*.35f));
        vertex(-band*1.62f, ImGui::GetColorU32(reflection,intensity*.09f));
        vertex(-band*3.2f, reflection & ~IM_COL32_A_MASK);
    };
    constexpr float quarter = 1.5707963267948966192f;
    for (int corner = 0; corner < 4; ++corner) {
        const float cx = corner < 2 ? b.x-r : a.x+r;
        const float cy = corner == 1 || corner == 2 ? b.y-r : a.y+r;
        for (int i = 0; i <= arc; ++i) {
            const float angle = quarter * (float(corner-1)+float(i)/float(arc));
            const float dx = std::cos(angle), dy = std::sin(angle);
            sample(cx+r*dx,cy+r*dy,dx,dy);
        }
        const int count = (corner & 1) ? nx : ny;
        for (int i = 1; i <= count; ++i) {
            const float t = float(i)/float(count+1);
            switch (corner) {
                case 0: sample(b.x,cy+(h-2*r)*t,1.f,0.f); break;
                case 1: sample(cx-(w-2*r)*t,b.y,0.f,1.f); break;
                case 2: sample(a.x,cy-(h-2*r)*t,-1.f,0.f); break;
                default: sample(cx+(w-2*r)*t,a.y,0.f,-1.f); break;
            }
        }
    }
    for (int i = 0; i < points; ++i) {
        const unsigned base = first + i*layers;
        const unsigned next = (i+1 == points) ? first : base+layers;
        for (int j = 0; j < layers-1; ++j) {
            dl.PrimWriteIdx(ImDrawIdx(base+j));   dl.PrimWriteIdx(ImDrawIdx(next+j));
            dl.PrimWriteIdx(ImDrawIdx(base+j+1)); dl.PrimWriteIdx(ImDrawIdx(base+j+1));
            dl.PrimWriteIdx(ImDrawIdx(next+j));   dl.PrimWriteIdx(ImDrawIdx(next+j+1));
        }
    }
}

inline void paint(ice_glass::Theme& theme, ImVec2 a, ImVec2 b, const CardOptions& o,
                  float hover, float down) {
    if (!(a.x < b.x && a.y < b.y) || !std::isfinite(b.x-a.x) || !std::isfinite(b.y-a.y)
        || !ImGui::IsRectVisible(a,b) || !(o.opacity > 0.f)) return;
    ImDrawList& dl = *ImGui::GetWindowDrawList();
    const float s = scale(o.dpi), alpha = unit(o.opacity);
    const float radius = (std::max)(0.f, (std::min)(o.radius*s, .5f*(std::min)(b.x-a.x,b.y-a.y)));
    const auto baseRole = o.material == CardMaterial::Elevated ? ImGuiCol_PopupBg : ImGuiCol_ChildBg;
    if(const auto* scope=MaterialScope::Current(SurfacePart::Panel)){
        auto frame=scope->frame;
        frame.highContrast|=theme.high_contrast();
        frame.Paint(a,b,radius/material_detail::scale(frame.dpi),scope->style,
                    {.hover=hover,.press=down,.reduced=o.reduced||theme.reduced_motion()||!o.track_pointer,
                     .role=baseRole,.part=SurfacePart::Panel,.coverage=alpha});
        return;
    }
    const auto& palette = theme.palette();
    if (HighContrast() || theme.high_contrast()) {
        // Design::Apply and the standalone Ice theme can each request HC.
        const ImU32 paper = HighContrast() ? ImGui::GetColorU32(ImGuiCol_ChildBg) : ImGui::GetColorU32(palette.surface);
        const ImU32 line = HighContrast() ? ImGui::GetColorU32(ImGuiCol_Border) : ImGui::GetColorU32(palette.border);
        dl.AddRectFilled(a,b,paper,radius);
        dl.AddRect(a,b,line,radius,0,2*s);
        return;
    }

    const auto mat = legacyFinish(o.material);
    const float frost = o.frost >= 0.f ? unit(o.frost) : mat.frost;
    const auto bg = ImGui::GetStyleColorVec4(baseRole);
    const bool light = o.light || (bg.x+bg.y+bg.z > 1.8f);
    const bool reduced = o.reduced || theme.reduced_motion() || ReducedMotion();
    const bool tracking = !reduced && o.track_pointer && ImGui::IsMousePosValid() &&
                          ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
    const float hot = unit(hover);
    const float gloss = mat.sheen * (std::isfinite(o.gloss) ? std::clamp(o.gloss,0.f,2.f) : 1.f);
    const float bend = o.refraction >= 0 ? (std::min)(o.refraction,96.f) : mat.refraction*(1.f+.15f*hot);
    // The sink handles opacity for the entire refracted image. Fading the
    // tint alone leaves an unwelcome lens silhouette at near-zero opacity.
    const bool sampled = mat.lens && theme.try_surface(a,b,radius/s,ice_glass::Tone::Neutral,
                                      tracking ? hot : 0.f,down,frost,reduced?0.f:bend,alpha,gloss,light?1.f:0.f);
    const auto fill = bg.w > .01f ? ImGui::ColorConvertFloat4ToU32({bg.x,bg.y,bg.z,1.f})
                                   : palette.surface;
    if (!sampled) {
        const float veil = mat.lens ? unit((mat.veil+frost-mat.frost)*(light?1.30f:1.f)) : mat.veil;
        dl.AddRectFilled(a,b,ImGui::GetColorU32(fill,alpha*veil),radius);
    }
    if (o.tint) dl.AddRectFilled(a,b,ImGui::GetColorU32(o.tint,alpha),radius);
    else if (mat.lens && !sampled) {
        // Portable / clipped cards still borrow the current theme's ink.
        // The DX11 lens has already received its own spectral tint.
        const float amount = (light ? .025f : .047f) + frost*.024f;
        dl.AddRectFilled(a,b,ImGui::GetColorU32(ImGuiCol_CheckMark,alpha*amount),radius);
    }
    if (hot > 0.f || down > 0.f)
        dl.AddRectFilled(a,b,ImGui::GetColorU32(ImGuiCol_CheckMark,alpha*(.05f*hot+.08f*down)),radius);
    if (!sampled) wash(dl,a,b,radius,ImGui::GetColorU32(IM_COL32_WHITE,alpha),gloss*(light?.22f:.078f));
    const float lift = reduced ? 1.f : 1.f+.24f*hot-.42f*down;
    const float spread = std::clamp(o.elevation>=0.f ? o.elevation : mat.spread,0.f,48.f)*lift*s;
    if (radius >= 3.f && (spread > 0.f || (!sampled && gloss > 0.f))) {
        const auto reflection = ImGui::ColorConvertFloat4ToU32(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
        edge(dl,a,b,radius,s,spread,sampled?0.f:gloss,alpha,hot,light,!sampled&&tracking&&hot>0.f,reflection);
    }
    if (!sampled && (gloss < .48f || radius < 3.f))
        dl.AddRect(a,b,ImGui::GetColorU32(ImGuiCol_Border,alpha*(light?.43f:.54f)),radius,0,(std::max)(1.f,s*.65f));
}

inline float spring(const char* position, const char* velocity, bool active, bool reduced,
                    float speed, float damping) {
    auto* storage = ImGui::GetStateStorage();
    const ImGuiID x = ImGui::GetID(position), v = ImGui::GetID(velocity);
    ice_glass::Spring k{storage->GetFloat(x),storage->GetFloat(v)};
    k.tick(active ? 1.f : 0.f,ImGui::GetIO().DeltaTime,reduced,speed,damping);
    storage->SetFloat(x,k.x); storage->SetFloat(v,k.v);
    return k.x;
}
} // namespace card_detail

// Paint in the current draw list without registering an item, changing the
// cursor, or intercepting input. Use this form when a card contains widgets.
inline void draw_card(ice_glass::Theme& theme, ImVec2 min, ImVec2 max, const CardOptions& options = {}) {
    card_detail::paint(theme,min,max,options,options.hot?1.f:0.f,options.pressed?1.f:0.f);
}

// For a whole-card action: advances the cursor, uses native ImGui navigation
// and leaves GetItemRectMin/Max available for labels, artwork and tooltips.
// Do not put nested buttons in this hit target; use draw_card for containers.
namespace card_detail {
template<class Paint>
inline bool interact(const char* id, ImVec2 size,const CardOptions& options,
                     bool themeReduced,Paint draw) {
    if (!id || !*id || !(size.x>0.f && size.y>0.f)) return false;
    const bool activated = ImGui::InvisibleButton(id,size,ImGuiButtonFlags_EnableNav);
    if (!ImGui::IsItemVisible()) return activated;
    const bool focused = ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
    const bool hot = options.hot || ImGui::IsItemHovered() || focused;
    const bool held = options.pressed || ImGui::IsItemActive();
    const bool reduced = options.reduced || themeReduced || ReducedMotion();
    const float s = card_detail::scale(options.dpi);
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    ImGui::PushID(id);
    const float hover = card_detail::spring("##hot","##hotV",hot,reduced,25.f,.84f);
    const float press = card_detail::spring("##down","##downV",held,reduced,held?39.f:28.f,held?.91f:.67f);
    ImGui::PopID();
    // Only the substrate moves. The hit rectangle and label anchors stay still.
    const float d = reduced ? 0.f : s*(1.3f*press-.55f*hover);
    draw(ImVec2{a.x+d,a.y+d},ImVec2{b.x-d,b.y-d},hover,card_detail::unit(press));
    if (focused) {
        const float gap = s*2.5f;
        ImGui::GetWindowDrawList()->AddRect({a.x-gap,a.y-gap},{b.x+gap,b.y+gap},
            ImGui::GetColorU32(ImGuiCol_NavCursor),options.radius*s+gap,0,1.5f*s);
    }
    return activated;
}

} // namespace card_detail

inline bool interactive_card(ice_glass::Theme& theme,const char* id,ImVec2 size,const CardOptions& o={}) {
    return card_detail::interact(id,size,o,theme.reduced_motion(),[&](ImVec2 a,ImVec2 b,float h,float p){
        card_detail::paint(theme,a,b,o,h,p);
    });
}
inline void draw_card(const GlassSurfaces& frame,ImVec2 a,ImVec2 b,const SurfaceStyle& style,float radiusDp=18.f){
    frame.Paint(a,b,radiusDp,style,{.part=SurfacePart::Panel});
}
inline bool interactive_card(const GlassSurfaces& frame,const char* id,ImVec2 size,
                             const SurfaceStyle& style,float radiusDp=18.f){
    CardOptions o;
    o.dpi=frame.dpi;o.radius=radiusDp;
    return card_detail::interact(id,size,o,frame.reduced,[&](ImVec2 a,ImVec2 b,float h,float p){
        frame.Paint(a,b,radiusDp,style,{.hover=h,.press=p,.part=SurfacePart::Panel});
    });
}
} // namespace caesarui
