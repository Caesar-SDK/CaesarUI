#pragma once
#include "ice_glass.hpp"
#include "dx11.hpp"
#ifdef _WIN32
#include <vector>

namespace ice_glass::dx11 {
// Optional single-viewport bridge. Begin a fresh batch for each ImGui frame;
// pass its views and dimensions to Renderer, then render the ImGui draw data.
class Batch {
    ImVec2 origin_{0,0};
    float scale_=1;
    size_t max_=64;
public:
    std::vector<Lens> lenses;
    // Nonuniform framebuffers fall back rather than warping the corner radii.
    void reset(ImVec2 origin={0,0},ImVec2 scale={1,1},size_t limit=64) {
        origin_=origin; scale_=(scale.x==scale.y && scale.x>0 && std::isfinite(scale.x))?scale.x:0;
        max_=limit; lenses.clear();
    }
    static bool submit(void* user,const Surface& s) {
        if(!user || s.tone==Tone::Danger) return false;
        auto& b=*static_cast<Batch*>(user);
        const float k=b.scale_;
        if(!k || b.lenses.size()>=b.max_) return false;
        const float x=(s.min.x-b.origin_.x)*k,y=(s.min.y-b.origin_.y)*k;
        const float w=(s.max.x-s.min.x)*k,h=(s.max.y-s.min.y)*k;
        // The ImGui sentinel for a missing mouse can overflow at HiDPI.
        const bool present=s.pointer.x>-FLT_MAX && s.pointer.y>-FLT_MAX;
        const float mx=present?(s.pointer.x-b.origin_.x)*k:x,my=present?(s.pointer.y-b.origin_.y)*k:y;
        const bool valid=present && std::isfinite(mx) && std::isfinite(my);
        const float accent=s.tone==Tone::Accent?1.f:0.f;
        if (!(w>0 && h>0) || !std::isfinite(x+w) || !std::isfinite(y+h)) return false;
        Lens lens{x,y,w,h,s.radius*k,s.bend*k,s.frost,valid?s.hover:0.f,valid?mx:x,valid?my:y,s.press,accent,
                  s.scale*k,s.opacity,s.gloss,s.light};
        if (s.clipMax.x>s.clipMin.x && s.clipMax.y>s.clipMin.y) {
            lens.clipLeft=(s.clipMin.x-b.origin_.x)*k;
            lens.clipTop=(s.clipMin.y-b.origin_.y)*k;
            lens.clipRight=(s.clipMax.x-b.origin_.x)*k;
            lens.clipBottom=(s.clipMax.y-b.origin_.y)*k;
        }
        b.lenses.push_back(lens);
        return true;
    }
};
} // namespace ice_glass::dx11
#endif
