#pragma once
#include <caesarui/glass.hpp>
#include <ice_glass/dx11_snapshot.hpp>
#ifdef _WIN32
#include <cstring>

namespace caesarui::dx11 {
inline ice_glass::dx11::Lens MakeLens(const GlassRequest& r,ImVec2 origin={},float k=1.f){
    const auto& s=r.surface;
    const auto x=[&](float v){return (v-origin.x)*k;};
    const auto y=[&](float v){return (v-origin.y)*k;};
    return ice_glass::dx11::Lens{
        x(s.min.x),y(s.min.y),(s.max.x-s.min.x)*k,(s.max.y-s.min.y)*k,
        s.radius*k,s.bend*k,s.frost,s.hover,x(s.pointer.x),y(s.pointer.y),r.edgeOnly?s.press:0.f,
        r.edgeOnly?-1.f-r.lowerOverhang*k:(s.tone==ice_glass::Tone::Accent?1.f:0.f),s.scale*k,s.opacity,s.gloss,s.light,
        x(s.clipMin.x),y(s.clipMin.y),x(s.clipMax.x),y(s.clipMax.y),r.pointerBend*k,r.pointerRadius*k};
}

inline ice_glass::dx11::Coating MakeCoating(const GlassRequest& r){
    const auto& p=r.coating;
    return {p.x,p.y,p.z,p.w};
}

// Optional single-viewport ImGui backend. The caller's objects must outlive
// rendering of the draw data. No GPU readback or extra wallpaper allocation.
class GlassCompositor {
    struct Command { GlassCompositor* owner; GlassRequest request; };
    ice_glass::dx11::Renderer* renderer_=nullptr;
    ID3D11DeviceContext* ctx_=nullptr;
    ID3D11Texture2D* target_=nullptr;
    ID3D11RenderTargetView* output_=nullptr;
    ID3D11ShaderResourceView* wallpaper_=nullptr;
    ice_glass::dx11::BackdropSnapshot copy_;
    ImVec2 origin_{}, scale_{1,1};
    UINT width_=0,height_=0;
    ImU32 accent_=0;
    std::size_t queued_=0;
    bool available_=false, failed_=false, usedContent_=false, hasWallpaper_=false;
    std::size_t paintedWallpaper_=0,paintedContent_=0,paintedDesktop_=0;
    static void Run(const ImDrawList*,const ImDrawCmd* cmd) {
        Command c{};
        std::memcpy(&c,cmd->UserCallbackData,sizeof(c));
        c.owner->Draw(c.request);
    }
    static bool Enqueue(void* user,ImDrawList* draw,const GlassRequest& request) {
        auto& self=*static_cast<GlassCompositor*>(user);
        if(!self.available_ || self.failed_ || self.queued_>=64 ||
           (request.backdrop==GlassBackdrop::Wallpaper&&!self.hasWallpaper_))return false;
        ++self.queued_;
        // If a sibling reallocates the ImDrawList buffers, the owned callback
        // payload remains valid and the native renderer fixes up its pointer.
        Command c{&self,request};
        draw->AddCallback(&Run,&c,sizeof(c));
        return true;
    }
    void Draw(const GlassRequest& r) {
        if(failed_)return;
        if(!renderer_ || !ctx_ || !target_ || !output_){failed_=true;return;}
        const auto k=scale_.x;
        const auto box=MakeLens(r,origin_,k);
        auto* source=wallpaper_;
        if(r.backdrop==GlassBackdrop::Wallpaper && !source){failed_=true;return;}
        if(r.backdrop==GlassBackdrop::Content){
            const float margin=std::abs(box.bend)+2.f*std::abs(box.pointerBend)+12.f*box.scale+2.f;
            const auto bound=[](float v,UINT cap){return UINT(std::clamp(v,0.f,float(cap)));};
            // Include the full optical footprint, including blur taps and
            // bilinear filtering, while copying only the affected subregion.
            const D3D11_BOX region{
                bound(std::floor((std::max)(box.x-1,box.clipLeft)-margin),width_),
                bound(std::floor((std::max)(box.y-1,box.clipTop)-margin),height_),0,
                bound(std::ceil((std::min)(box.x+box.w+1,box.clipRight)+margin),width_),
                bound(std::ceil((std::min)(box.y+box.h+1,box.clipBottom)+margin),height_),1};
            if(region.left>=region.right || region.top>=region.bottom)return;
            usedContent_=true;
            if(FAILED(copy_.Capture(ctx_,target_,&region))){failed_=true;return;}
            source=copy_.View();
        }
        // Renderer restores the immediate-context state so ImGui can continue
        // emitting the foreground with its own scissor and blend settings.
        const auto coat=MakeCoating(r);
        failed_=FAILED(renderer_->DrawSurfaces(ctx_,output_,source,width_,height_,&box,1,false,accent_,
                                              &coat,r.backdrop==GlassBackdrop::Desktop));
        if(!failed_) {
            if(r.backdrop==GlassBackdrop::Desktop)++paintedDesktop_;
            else if(r.backdrop==GlassBackdrop::Wallpaper)++paintedWallpaper_;
            else ++paintedContent_;
        }
    }
public:
    // Call before building the ImGui frame; bind its target below before rendering.
    GlassSurfaces BeginFrame(float dpi,bool reduced,bool light,bool contrast,
                             ImVec2 origin={0,0},ImVec2 scale={1,1},bool hasWallpaper=true) {
        queued_=paintedWallpaper_=paintedContent_=paintedDesktop_=0;
        usedContent_=false;
        origin_=origin;scale_=scale;hasWallpaper_=hasWallpaper;
        available_=scale.x==scale.y && std::isfinite(scale.x) && scale.x>0 && !failed_;
        return {&Enqueue,this,dpi,reduced,light,contrast};
    }
    void Bind(ice_glass::dx11::Renderer& renderer,ID3D11DeviceContext* ctx,
              ID3D11Texture2D* target,ID3D11RenderTargetView* output,ID3D11ShaderResourceView* wallpaper,
              UINT w,UINT h,ImU32 accent=0) {
        renderer_=&renderer;ctx_=ctx;target_=target;output_=output;wallpaper_=wallpaper;
        width_=w;height_=h;accent_=accent;
        failed_=failed_||!ctx||!target||!output||!w||!h;
    }
    // For custom layouts which author their own native-pixel lenses. Capture
    // once for the entire group; overlapping members never sample each other.
    HRESULT DrawContentGroup(const ice_glass::dx11::Lens* lenses,std::size_t count,
                             const ice_glass::dx11::Coating* coats=nullptr) {
        if(!count)return S_FALSE;
        if(failed_ || !renderer_ || !ctx_ || !target_ || !output_ || !lenses || count>64)
            return E_INVALIDARG;
        usedContent_=true;
        const HRESULT hr=copy_.Capture(ctx_,target_);
        if(FAILED(hr))return hr;
        return renderer_->DrawSurfaces(ctx_,output_,copy_.View(),width_,height_,lenses,count,false,accent_,coats,false);
    }
    void EndFrame() {
        if(!usedContent_)copy_.Reset();
        renderer_=nullptr; ctx_=nullptr; target_=nullptr; output_=nullptr; wallpaper_=nullptr;
    }
    void Reset() {copy_.Reset();failed_=false;}
    std::size_t Painted(GlassBackdrop b)const {
        return b==GlassBackdrop::Desktop?paintedDesktop_:b==GlassBackdrop::Wallpaper?paintedWallpaper_:paintedContent_;
    }
};
}
#endif
