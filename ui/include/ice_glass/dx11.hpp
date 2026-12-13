#pragma once

// Optional Direct3D 11 glass pass. C++17, Windows SDK, d3dcompiler.lib.
// No HWND, swap chain, ImGui context, or other Ice Glass header required.
//
//   ice_glass::dx11::Renderer glass;
//   // Once per D3D device, not once per frame. Check all HRESULTs.
//   glass.Initialize(device);
//   // Optional: cache the background; refresh on resize, mode or accent changes.
//   glass.DrawBackdrop(context, sceneRTV, width, height);
//   ice_glass::dx11::Lens lens{24, 20, 240, 96, 18, 10, .45f};
//   glass.Draw(context, targetRTV, sceneSRV, width, height, &lens, 1, true);
//   // Now render text, icons and other ImGui geometry using your own backend.
//
// Coordinates are pixels relative to the target's top left: for ImGui, subtract
// DisplayPos then multiply by FramebufferScale (scale lengths as well). The
// scene is any filterable float/UNORM Texture2D SRV, sampled over [0,1]^2.
// Resolve multisampled scenes first. Use separate resources for source and
// destination. All lenses sample the same scene, not the preceding lenses.
// The theme is tuned for SDR UNORM views. Opacity blends the entire refracted
// surface against the target. At the default opacity only the AA rim blends.
//
// Call on the render thread with the device's immediate context. Each batch
// records a private command list and restores the caller's context state.
// Views are only needed during the call; resize requires no renderer reset.
// No readback, copy, clear, Present, or implicit drawing of the whole scene.
// Reinitialize after device replacement. If unsupported, use flat ImGui fills.

#ifdef _WIN32
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>

namespace ice_glass::dx11 {

struct BackdropRegion {
    float x = 0, y = 0, w = 0, h = 0;
};

struct Lens {
    float x = 0, y = 0, w = 0, h = 0;
    float radius = 12, bend = 8;         // corner radius and refraction, pixels
    float tint = .40f, hover = 0;        // normalized frost density and glint
    float mouseX = 0, mouseY = 0;        // local light source, in target pixels
    float down = 0, style = 0;           // press, accent 0..1; edge-only lens encodes -(1 + lower overhang px)
    float scale = 1, opacity = 1, gloss = 1, light = -1; // DPI, composite, shine, -1 auto / 0 dark / 1 light
    float clipLeft = 0, clipTop = 0;
    float clipRight = D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    float clipBottom = D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    // Optional local refraction around mouseX/Y; zero preserves legacy lenses.
    float pointerBend = 0, pointerRadius = 80; // physical pixels
    float pairedBend = 0, pairedAngle = 0; // antipodal patch strength (px), local angle (radians)
};
static_assert(sizeof(Lens) == 96, "Lens must match six HLSL float4 registers");

// Negative veil selects the original lens response, including circular magnification.
struct Coating { float r=0,g=0,b=0,veil=-1; };
namespace detail {
inline constexpr char shader[]=R"hlsl(
cbuffer Glass : register(b0) {
    float4 rect;
    float4 material; // radius, bend (px), tint, hover
    float4 interaction; // light position, press, surface
    float4 optics; // physical px per logical px, opacity, gloss, light mode
    float4 scissor; // consumed on the CPU
    float4 pointerOptics; // pointer bend/radius (px), antipodal bend (px)/angle (radians)
    float3 canvas; // size, backdrop mode
    uint accentRGBA; // packed R in the least significant byte
    float4 coating;
};
Texture2D scene : register(t0);
SamplerState bilinear : register(s0);
struct V { float4 pos : SV_Position; };
V vertex(uint id : SV_VertexID) {
    V o; float2 p=float2((id<<1)&2,id&2);
    o.pos=float4(p*float2(2,-2)+float2(-1,1),0,1); return o;
}
float blob(float2 p,float2 center,float2 scale) {
    p=(p-center)*scale; return exp(-dot(p,p));
}
// A pastel system accent still has a recognizable hue through frosted glass.
// Retain part of the source lightness and let near-grays stay neutral instead
// of amplifying a one-byte RGB difference into a saturated hue.
float3 pigment() {
    if (accentRGBA==0u) return float3(.35,.24,.93);
    float3 a=float3(accentRGBA&255u,(accentRGBA>>8)&255u,(accentRGBA>>16)&255u)/255.;
    float low=min(a.r,min(a.g,a.b));
    float range=max(a.r,max(a.g,a.b))-low;
    float3 hue=(a-low)/max(range,.22);
    return lerp(a,hue,.76*smoothstep(.035,.27,range));
}
float4 backdrop(V i) : SV_Target {
    float2 p=i.pos.xy/canvas.xy;
    if (canvas.z>1.5) return float4(.028,.031,.040,1);
    float3 ink=pigment();
    float left=blob(p,float2(.18,.2),float2(3.3,2.9));
    float right=blob(p,float2(.83,.45),float2(2.65,2.15));
    float wave=p.y-(.30+.135*sin(4.1*p.x+.1));
    float arc=0;
    for(int j=0;j<5;j++){
        float ribbon=1-smoothstep(.00055,.0018,abs(wave-.013*j));
        float u=(p.x-.64)*2.45;
        arc+=ribbon*exp(-u*u)*.17;
    }
    float dotMask=(1-smoothstep(.65,1.32,length(fmod(i.pos.xy,26.)-13.)));
    float lightField=.90*left+right;
    float detail=arc+dotMask*.12;
    // Bound the amount of colored light, not the hue. A saturated yellow
    // and a deep blue therefore both leave headroom for foreground labels.
    float3 pale=.925+.05*ink-lightField*(.018+.092*(1-ink))-detail*(.075+.19*(1-ink));
    float3 c=.039+.037*ink;
    c+=lightField*(.038+.118*ink)+detail*(.135+.275*ink);
    return float4(lerp(c,pale,saturate(canvas.z)),1);
}
float sdRound(float2 p,float2 halfSize,float rad) {
    float2 q=abs(p)-(halfSize-rad);
    return length(max(q,0))+min(max(q.x,q.y),0)-rad;
}
float4 blit(V i) : SV_Target {
    return scene.Sample(bilinear, i.pos.xy/canvas.xy);
}
float3 frostSample(float2 uv, float radius) {
    float3 center=scene.SampleLevel(bilinear,uv,0).rgb;
    [branch] if (radius<.1) return center;
    // Balanced rings at different radii avoid the cross-shaped ghost of an
    // axial blur. Offset in physical pixels, even on non-square viewports.
    float2 px=radius/canvas.xy;
    float3 sum=.20*center;
    [unroll] for (int j=0; j<4; ++j) {
        float2 a=float2(j==0?1:j==2?-1:0,j==1?1:j==3?-1:0);
        float2 b=float2(-a.y,a.x);
        sum+=.10*scene.SampleLevel(bilinear,uv+.68*a*px,0).rgb;
        sum+=.065*scene.SampleLevel(bilinear,uv+(.77*a+.77*b)*px,0).rgb;
        sum+=.035*scene.SampleLevel(bilinear,uv+(1.53*a+.32*b)*px,0).rgb;
    }
    return sum;
}
// A premultiplied DirectComposition target can expose the system backdrop
// through an individual shape. The second alpha masks the OLD window pixels.
struct WindowPixel { float4 color : SV_Target0; float4 mask : SV_Target1; };
WindowPixel desktop(V i) {
    float2 halfSize=rect.zw*.5;
    float2 p=i.pos.xy-rect.xy-halfSize;
    float dist=sdRound(p,halfSize,material.x);
    float coverage=saturate(optics.y)*(1.-smoothstep(-.62,.62,dist));
    float t=saturate(coating.a);
    float rim=(1.-smoothstep(0.,max(1.,optics.x*1.8),abs(dist)))*optics.z*.32;
    float3 rgb=lerp(coating.rgb,float3(1,1,1),saturate(rim));
    WindowPixel result;
    result.color=float4(rgb*t,t)*coverage;
    result.mask=coverage.xxxx;
    return result;
}
float4 glass(V i) : SV_Target {
    float2 halfSize=rect.zw*.5;
    float2 p=i.pos.xy-rect.xy-halfSize;
    float extent=min(halfSize.x,halfSize.y);
    float rad=clamp(material.x,0,extent);
    float d=sdRound(p,halfSize,rad);
    bool edgeOnly=interaction.w<0.;
    // Antialias the signed distance in physical pixels before any discard
    // so curved edges get a complete derivative quad at every DPI.
    float aa=edgeOnly?clamp(.96*fwidth(d),.92,1.45):.62;
    if(d>aa)discard;
    float s=clamp(optics.x,.5,8.);
    float depth=max(-d,0.);
    // Keep the flat centre optically stable. The bevel smoothly transitions
    // from the side's normal to a radial pull on the corners.
    float2 q=abs(p)-halfSize+rad;
    float2 normal=max(q,0.);
    normal=dot(normal,normal)<1e-5 ? (q.x>q.y?float2(1,0):float2(0,1))
                                   : normal*rsqrt(max(1e-5,dot(normal,normal)));
    normal*=sign(p);
    float2 radial=p*rsqrt(max(dot(p,p),1e-5));
    float bevel=max(.01,min(.86*extent,clamp(rad*.96,8.*s,28.*s)));
    float pressure=saturate(interaction.z);
    if(edgeOnly)bevel=min(.86*extent,(12.+8.*pressure)*s);
    float t=saturate(1.-depth/bevel);
    float ridge=edgeOnly?pow(t,3.-1.60*pressure):t*t*t;
    float limit=(edgeOnly?.80+.45*pressure:.80)*extent;
    float bend=clamp(material.y,-limit,limit)*(edgeOnly?1.:1.-.20*pressure);
    float density=saturate(material.z);
    // A nearly circular, clear lens has a convex centre as well as a bezel.
    // Keep this out of rectangular text cards, pills and frosted controls.
    float dome=smoothstep(.82,1.,rad/max(1.,max(halfSize.x,halfSize.y)))*
               (1.-smoothstep(.10,.43,density));
    bool configured=coating.a>=0.;
    if(configured)dome=0.;
    float2 warp=lerp(normal,radial,.32)*bend*ridge;
    // Below the track, refract the scene outside the rail instead of
    // dragging the rail colour over the exposed lip. Fade across the seam.
    float overhang=max(0.,-interaction.w-1.);
    if(edgeOnly&&overhang>.01) {
        float beyond=p.y-halfSize.y+overhang;
        float exposed=smoothstep(-min(2.*s,overhang),max(.01,overhang*.65),beyond);
        warp.y=lerp(warp.y,-abs(warp.y)*.72,exposed);
    }
    warp+=p*clamp(.58*bend/max(extent,1.),-.27,.27)*dome*(1.-.80*ridge);
    if(abs(pointerOptics.x)>.01) {
        const float2 delta=i.pos.xy-interaction.xy;
        const float radius=max(4.,pointerOptics.y);
        const float2 unit=delta/radius;
        const float k=saturate(1.-dot(unit,unit));
        // A continuous convex patch, strongest between the center and rim.
        const float band=min(25.*s,.68*extent);
        const float rimMask=1.-smoothstep(band*.26,max(.01,band),depth);
        warp+=unit*(4.25*k*k*pointerOptics.x*rimMask);
    }
    // Opt-in antipodal pair for a clear circular cover: move the sampled image
    // rather than painting highlights. The patch gradient goes to zero at
    // its boundary and the field vanishes at the midpoint of the two points.
    if(abs(pointerOptics.z)>.01) {
        float sn, cs;
        sincos(pointerOptics.w,sn,cs);
        // The optical centers sit just outside the silhouette. The drawn
        // lens clips the patch, leaving only a narrow bend at its outer lip.
        const float2 offset=float2(cs,sn)*(1.085*extent);
        const float patch=max(4.,.38*extent);
        const float2 a=(p-offset)/patch, b=(p+offset)/patch;
        const float ka=saturate(1.-dot(a,a)), kb=saturate(1.-dot(b,b));
        const float lip=min(68.*s,.32*extent);
        const float edgeMask=1.-smoothstep(.38*lip,lip,depth);
        warp+=(a*ka*ka+b*kb*kb)*(4.25*edgeMask*clamp(pointerOptics.z,-.55*extent,.55*extent));
    }
    // On an overhanging segment, keep the vertical bend local to the
    // rail seam. Otherwise the top/bottom lips can pull in a second copy
    // of an entire label, even though the centre itself is untouched.
    if(edgeOnly&&overhang>.01)warp.y=clamp(warp.y,-8.*s,8.*s);
    float2 uv=(i.pos.xy-warp)/canvas.xy;
    float3 b=frostSample(uv,density*(4.8-2.3*ridge)*s);
    float luma=dot(b,float3(.2126,.7152,.0722));
    float isLight=optics.w<0.?smoothstep(.30,.74,luma):saturate(optics.w);
    if(!configured)b=saturate(lerp(luma.xxx,b,1.+.56*density));
    // Use the caller's text theme for cards. A bright object sliding under
    // dark glass must not turn the overlaid white lettering unreadable.
    float cue=saturate(interaction.w);
    float3 ink=pigment();
    float3 tint=lerp(lerp(.110+.056*ink,.105+.31*ink,cue),
                     lerp(.972+.028*ink,.66+.29*ink,cue),isLight);
    float veil=saturate(density*(1.+.37*isLight));
    // Increase the veil gently over direct highlights on a dark frosted card.
    veil=lerp(veil,1.,.30*(1.-isLight)*smoothstep(.46,.95,luma)*smoothstep(.38,.62,density));
    float3 c=configured?lerp(b,coating.rgb,saturate(coating.a)):lerp(b,tint,veil*(1.-.31*ridge));
    // The pressure cue and specular rim scale independently of the 1-pixel
    // antialiasing fringe. The opposite reflection is softer and narrower.
    float top=saturate(.5-p.y/rect.w-.16*p.x/rect.z);
    float2 local=(i.pos.xy-interaction.xy)/(88.*s);
    float glint=saturate(material.w)/(1.+dot(local,local));
    if(configured){
        float2 delta=(i.pos.xy-interaction.xy)/max(1.,pointerOptics.y);
        float k=saturate(1.-dot(delta,delta));
        glint=saturate(material.w)*k*k*ridge;
    }
    float key=saturate(dot(normal,float2(-.46,-.888)));
    float bounce=saturate(dot(normal,float2(.70,.714)));
    float gloss=clamp(optics.z,0.,configured?2.5:2.);
    float rim=1.-smoothstep(.12*s,.12*s+(edgeOnly?max(1.4,aa*1.30):1.),abs(depth-.57*s));
    float shine=.13+.34*key*key+.29*bounce*bounce*bounce+.36*glint;
    float bevelLight=.16*ridge*(key+.62*bounce)+(configured?0.:.042*top*top)+.065*glint;
    // Two curved reflections follow the sphere, in normalized coordinates
    // so the highlights don't shrink when dragging a window across displays.
    float arc=depth/max(1.,extent);
    float mainArc=exp(-920.*(arc-.082)*(arc-.082)-15.*(1.-key));
    float softArc=exp(-280.*(arc-.134)*(arc-.134)-8.*(1.-bounce));
    bevelLight+=dome*(.42*mainArc+.18*softArc+.085*top*key);
    c*=1.-.09*ridge*(1.-key)*gloss;
    c=lerp(c,float3(1.,1.,1.),saturate(gloss*(bevelLight+rim*shine*(1.-.48*isLight))));
    float coverage=edgeOnly?1.-smoothstep(bevel*.45,bevel,depth):1.;
    return float4(c,coverage*saturate(optics.y)*(1.-smoothstep(-aa,aa,d)));
}
)hlsl";

} // namespace detail

class Renderer {
    template<class T> using Ptr = Microsoft::WRL::ComPtr<T>;
    struct Params {
        Lens lens;
        float width, height, mode;
        std::uint32_t accent;
        Coating coating;
    };
    static_assert(sizeof(Params) == 128, "Glass cbuffer layout mismatch");

public:
    Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) noexcept = default;
    Renderer& operator=(Renderer&&) noexcept = default;

    // Optional compiler error text is returned as a caller-owned blob.
    // Failed reinitialization leaves the previous renderer usable.
    // Custom HLSL is appended to the built-in shader for the backdrop pass only.
    // Supply float4 landscape(V i) : SV_Target. rect = region.xywh (pixels),
    // canvas.xy = render size, canvas.z = mode. No file or include access.
    HRESULT Initialize(ID3D11Device* device, ID3DBlob** errors = nullptr,
                       const char* backdropSource = nullptr) {
        if (errors) *errors = nullptr;
        if (!device) return E_INVALIDARG;
        if (device->GetFeatureLevel() < D3D_FEATURE_LEVEL_11_0)
            return DXGI_ERROR_UNSUPPORTED;
        Renderer next;
        HRESULT hr = next.Create(device, errors, backdropSource);
        if (SUCCEEDED(hr)) *this = std::move(next);
        return hr;
    }

    // Optional procedural Ice artwork; substitute your own SRV in Draw().
    // Pass the same accent to Draw(). Format: 0xAABBGGRR; zero = default iris.
    // Mode: 0 dark, 1 light, values in between blend the two; 2 is high contrast.
    HRESULT DrawBackdrop(ID3D11DeviceContext* ctx, ID3D11RenderTargetView* target,
                         UINT width, UINT height, float mode = 0, std::uint32_t accent = 0,
                         BackdropRegion region = {}) {
        HRESULT hr = Check(ctx, target, width, height);
        if (FAILED(hr)) return hr;
        if (!std::isfinite(region.x) || !std::isfinite(region.y) ||
            !std::isfinite(region.w) || !std::isfinite(region.h)) return E_INVALIDARG;
        Begin(target, width, height);
        Parameters({region.x,region.y,region.w,region.h}, width, height, static_cast<float>(mode), accent);
        commands_->PSSetShader(backdrop_.Get(), nullptr, 0);
        commands_->Draw(3, 0);
        return Submit(ctx);
    }

    // The default draws only clipped lens rectangles over the current target.
    // Set drawBackground to additionally paint the full source first, e.g.
    // when target is an uninitialized swap-chain image.
    HRESULT Draw(ID3D11DeviceContext* ctx, ID3D11RenderTargetView* target,
                 ID3D11ShaderResourceView* scene, UINT width, UINT height,
                 const Lens* lenses, std::size_t count, bool drawBackground = false,
                 std::uint32_t accent = 0) {
        return DrawSurfaces(ctx,target,scene,width,height,lenses,count,drawBackground,accent,nullptr,false);
    }
    HRESULT DrawSurfaces(ID3D11DeviceContext* ctx,ID3D11RenderTargetView* target,
                 ID3D11ShaderResourceView* scene,UINT width,UINT height,const Lens* lenses,
                 std::size_t count,bool drawBackground,std::uint32_t accent,const Coating* coatings,bool desktop) {
        HRESULT hr = Check(ctx, target, width, height);
        if (FAILED(hr)) return hr;
        if (count && !lenses) return E_INVALIDARG;
        if (desktop) {
            if(drawBackground || !coatings)return E_INVALIDARG;
            scene=nullptr; // The OS backdrop is never bound as a texture.
        } else {
            if (!scene || !OnDevice(scene)) return E_INVALIDARG;
            D3D11_SHADER_RESOURCE_VIEW_DESC desc{};
            scene->GetDesc(&desc);
            if (desc.ViewDimension != D3D11_SRV_DIMENSION_TEXTURE2D) return E_INVALIDARG;
            Ptr<ID3D11Resource> src, dst;
            scene->GetResource(&src);
            target->GetResource(&dst);
            if (src.Get() == dst.Get()) return E_INVALIDARG;
        }
        if (!drawBackground && !count) return S_FALSE;

        Begin(target, width, height);
        commands_->PSSetShaderResources(0, 1, &scene);
        ID3D11SamplerState* sampler = sampler_.Get();
        commands_->PSSetSamplers(0, 1, &sampler);
        if (drawBackground) {
            Parameters({}, width, height);
            commands_->PSSetShader(blit_.Get(), nullptr, 0);
            commands_->Draw(3, 0);
        }
        commands_->OMSetBlendState(desktop?desktopBlend_.Get():blend_.Get(), nullptr, ~0u);
        commands_->PSSetShader(desktop?desktop_.Get():glass_.Get(), nullptr, 0);
        for (std::size_t i = 0; i < count; ++i) {
            const Lens& p = lenses[i];
            if (!(p.w > 0 && p.h > 0 && p.opacity > 0 && p.scale > 0) ||
                !std::isfinite(p.x+p.w) || !std::isfinite(p.y+p.h) ||
                !std::isfinite(p.radius) || !std::isfinite(p.bend) ||
                !std::isfinite(p.tint) || !std::isfinite(p.hover) ||
                !std::isfinite(p.mouseX) || !std::isfinite(p.mouseY) ||
                !std::isfinite(p.down) || !std::isfinite(p.style) ||
                !std::isfinite(p.scale) || !std::isfinite(p.opacity) ||
                !std::isfinite(p.gloss) || !std::isfinite(p.light) ||
                !std::isfinite(p.pointerBend) || !std::isfinite(p.pointerRadius) ||
                !std::isfinite(p.pairedBend) || !std::isfinite(p.pairedAngle) ||
                !(p.clipRight > p.clipLeft && p.clipBottom > p.clipTop)) continue;
            const float fringe=p.style<0.f?2.f:1.f;
            const D3D11_RECT clip{
                Bound((std::max)(std::floor(p.x-fringe), p.clipLeft), width),
                Bound((std::max)(std::floor(p.y-fringe), p.clipTop), height),
                Bound((std::min)(std::ceil(p.x+p.w+fringe), p.clipRight), width),
                Bound((std::min)(std::ceil(p.y+p.h+fringe), p.clipBottom), height)
            };
            if (clip.right <= clip.left || clip.bottom <= clip.top) continue;
            commands_->RSSetScissorRects(1, &clip);
            Parameters(p, width, height, 0.f, accent, coatings?coatings[i]:Coating{});
            commands_->Draw(3, 0);
        }
        return Submit(ctx);
    }

private:
    static LONG Bound(float x, UINT limit) {
        return x <= 0 ? 0L : x >= float(limit) ? LONG(limit) : LONG(x);
    }

    bool OnDevice(ID3D11DeviceChild* obj) const {
        Ptr<ID3D11Device> device;
        obj->GetDevice(&device);
        return device.Get() == device_.Get();
    }

    HRESULT Check(ID3D11DeviceContext* ctx, ID3D11RenderTargetView* target,
                  UINT width, UINT height) const {
        if (!commands_) return E_UNEXPECTED;
        if (!ctx || !target || !width || !height ||
            width > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
            height > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
            ctx->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE ||
            !OnDevice(ctx) || !OnDevice(target)) return E_INVALIDARG;
        return S_OK;
    }

    HRESULT Create(ID3D11Device* device, ID3DBlob** errors, const char* backdropSource) {
        device_ = device;
        HRESULT hr = device->CreateDeferredContext(0, &commands_);
        if (FAILED(hr)) return hr;
        const auto compile = [errors](const char* entry, const char* profile,
                                      Ptr<ID3DBlob>& code, const char* extra = nullptr) {
            Ptr<ID3DBlob> messages;
            std::string source;
            if (extra) source = std::string(detail::shader) + "\n" + extra;
            HRESULT result = D3DCompile(extra ? source.data() : detail::shader,
                extra ? source.size() : sizeof(detail::shader) - 1,
                "ice_glass/dx11.hpp", nullptr, nullptr, entry, profile,
                D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, code.ReleaseAndGetAddressOf(), &messages);
            if (FAILED(result) && errors) *errors = messages.Detach();
            return result;
        };
        Ptr<ID3DBlob> code;
        hr = compile("vertex", "vs_5_0", code);
        if (FAILED(hr)) return hr;
        hr = device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(),
                                        nullptr, &vertex_);
        if (FAILED(hr)) return hr;
        const auto pixel = [&](const char* entry, Ptr<ID3D11PixelShader>& ps, const char* extra = nullptr) {
            HRESULT result = compile(entry, "ps_5_0", code, extra);
            if (FAILED(result)) return result;
            return device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(),
                                             nullptr, &ps);
        };
        if (FAILED(hr = pixel(backdropSource ? "landscape" : "backdrop", backdrop_, backdropSource))) return hr;
        if (FAILED(hr = pixel("blit", blit_))) return hr;
        if (FAILED(hr = pixel("glass", glass_))) return hr;

        if (FAILED(hr = pixel("desktop", desktop_))) return hr;
        D3D11_BUFFER_DESC buffer{};
        buffer.ByteWidth = sizeof(Params);
        buffer.Usage = D3D11_USAGE_DEFAULT;
        buffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        hr = device->CreateBuffer(&buffer, nullptr, &params_);
        if (FAILED(hr)) return hr;
        D3D11_SAMPLER_DESC sm{};
        sm.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sm.AddressU = sm.AddressV = sm.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sm.ComparisonFunc = D3D11_COMPARISON_NEVER;
        sm.MaxLOD = D3D11_FLOAT32_MAX;
        hr = device->CreateSamplerState(&sm, &sampler_);
        if (FAILED(hr)) return hr;
        D3D11_RASTERIZER_DESC rs{};
        rs.FillMode = D3D11_FILL_SOLID;
        rs.CullMode = D3D11_CULL_NONE;
        rs.DepthClipEnable = TRUE;
        rs.ScissorEnable = TRUE;
        hr = device->CreateRasterizerState(&rs, &raster_);
        if (FAILED(hr)) return hr;
        D3D11_BLEND_DESC b{};
        auto& rt = b.RenderTarget[0];
        rt.BlendEnable = TRUE;
        rt.SrcBlend = D3D11_BLEND_SRC_ALPHA;
        rt.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        rt.BlendOp = D3D11_BLEND_OP_ADD;
        rt.SrcBlendAlpha = D3D11_BLEND_ONE;
        rt.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
        rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
        rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        if (FAILED(hr=device->CreateBlendState(&b,&blend_))) return hr;
        rt.SrcBlend=D3D11_BLEND_ONE;
        rt.DestBlend=rt.DestBlendAlpha=D3D11_BLEND_INV_SRC1_ALPHA;
        return device->CreateBlendState(&b,&desktopBlend_);
    }

    void Begin(ID3D11RenderTargetView* target, UINT width, UINT height) {
        const D3D11_VIEWPORT vp{0, 0, float(width), float(height), 0, 1};
        const D3D11_RECT full{0, 0, LONG(width), LONG(height)};
        commands_->OMSetRenderTargets(1, &target, nullptr);
        commands_->RSSetState(raster_.Get());
        commands_->RSSetViewports(1, &vp);
        commands_->RSSetScissorRects(1, &full);
        commands_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        commands_->VSSetShader(vertex_.Get(), nullptr, 0);
        ID3D11Buffer* cb = params_.Get();
        commands_->PSSetConstantBuffers(0, 1, &cb);
    }

    void Parameters(const Lens& lens, UINT width, UINT height,
                    float mode=0, std::uint32_t accent=0, Coating coating={}) {
        const Params p{lens, float(width), float(height), mode, accent,coating};
        commands_->UpdateSubresource(params_.Get(), 0, nullptr, &p, 0, 0);
    }

    HRESULT Submit(ID3D11DeviceContext* ctx) {
        Ptr<ID3D11CommandList> list;
        HRESULT hr = commands_->FinishCommandList(FALSE, &list);
        if (FAILED(hr)) return hr;
        ctx->ExecuteCommandList(list.Get(), TRUE);
        return S_OK;
    }

    Ptr<ID3D11Device> device_;
    Ptr<ID3D11DeviceContext> commands_;
    Ptr<ID3D11VertexShader> vertex_;
    Ptr<ID3D11PixelShader> backdrop_, blit_, glass_, desktop_;
    Ptr<ID3D11Buffer> params_;
    Ptr<ID3D11SamplerState> sampler_;
    Ptr<ID3D11RasterizerState> raster_;
    Ptr<ID3D11BlendState> blend_,desktopBlend_;
};

} // namespace ice_glass::dx11
#endif // _WIN32
