// Headless test: Windows SDK, C++17, d3d11.lib and d3dcompiler.lib.
// No window, display adapter or application files required. The CMake
// target also exercises the optional ImGui bridge without an active context.
#include <ice_glass/dx11.hpp>
#if __has_include(<imgui.h>)
#include <ice_glass/dx11_imgui.hpp>
#endif
#include <cstdio>
#include <cstdint>
#include <initializer_list>
#include <limits>

using Microsoft::WRL::ComPtr;
using namespace ice_glass::dx11;

#define CHECK_HR(call) do { \
    const HRESULT result_ = (call); \
    if (FAILED(result_)) { \
        std::fprintf(stderr, "Line %d: %s failed (0x%08x)\n", __LINE__, #call, unsigned(result_)); \
        return 1; \
    } \
} while (0)

#define REQUIRE(condition) do { \
    if (!(condition)) { \
        std::fprintf(stderr, "Line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

int main() {
#if __has_include(<imgui.h>)
    Batch batch;
    batch.reset({10,20},{2,2},1);
    ice_glass::Surface surface{{30,60},{80,110},{-FLT_MAX,-FLT_MAX}};
    surface.scale = 1.5f;
    surface.clipMin = {35,75};
    surface.clipMax = {100,200};
    REQUIRE(Batch::submit(&batch,surface));
    REQUIRE(!Batch::submit(&batch,surface)); // capacity limit
    const auto& item=batch.lenses[0];
    REQUIRE(item.x==40 && item.y==80 && item.w==100 && item.h==100);
    REQUIRE(item.clipLeft==50 && item.clipTop==110 && item.clipRight==180 && item.clipBottom==360);
    REQUIRE(item.scale==3 && item.radius==24 && item.bend==18);
    REQUIRE(std::isfinite(item.mouseX) && std::isfinite(item.mouseY));
    batch.reset({0,0},{1,2});
    REQUIRE(!Batch::submit(&batch,surface) && batch.lenses.empty());
#endif
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    CHECK_HR(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0,
                               D3D11_SDK_VERSION, &device, nullptr, &ctx));
    Renderer renderer;
    ComPtr<ID3DBlob> errors;
    const HRESULT init = renderer.Initialize(device.Get(), &errors);
    if (errors) std::fwrite(errors->GetBufferPointer(), 1, errors->GetBufferSize(), stderr);
    CHECK_HR(init);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    // Resizing must not require reinitializing the renderer.
    for (UINT w : {321u, 641u}) {
        const UINT h = w / 2;
        D3D11_TEXTURE2D_DESC tx{};
        tx.Width = w;
        tx.Height = h;
        tx.MipLevels = tx.ArraySize = 1;
        tx.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        tx.SampleDesc.Count = 1;
        tx.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        ComPtr<ID3D11Texture2D> scene, output, stage;
        CHECK_HR(device->CreateTexture2D(&tx, nullptr, &scene));
        CHECK_HR(device->CreateTexture2D(&tx, nullptr, &output));
        tx.BindFlags = 0;
        tx.Usage = D3D11_USAGE_STAGING;
        tx.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        CHECK_HR(device->CreateTexture2D(&tx, nullptr, &stage));
        ComPtr<ID3D11RenderTargetView> bg, rt;
        ComPtr<ID3D11ShaderResourceView> srv;
        CHECK_HR(device->CreateRenderTargetView(scene.Get(), nullptr, &bg));
        CHECK_HR(device->CreateRenderTargetView(output.Get(), nullptr, &rt));
        CHECK_HR(device->CreateShaderResourceView(scene.Get(), nullptr, &srv));
        CHECK_HR(renderer.DrawBackdrop(ctx.Get(), bg.Get(), w, h));

        const Lens lenses[] = {
            {20, 15, 100, 70, 20, 8, .6f, .7f, 50, 47, .1f, 1.f},
            {-500, -500, 100, 15}, // clipped
            {150, 10, 61, 60}
        };
        REQUIRE(renderer.Draw(ctx.Get(), bg.Get(), srv.Get(), w, h, lenses, 3) == E_INVALIDARG);
        REQUIRE(renderer.Draw(ctx.Get(), rt.Get(), srv.Get(), w, 0, lenses, 3) == E_INVALIDARG);
        REQUIRE(renderer.Draw(ctx.Get(), rt.Get(), srv.Get(), w, h, nullptr, 1) == E_INVALIDARG);
        REQUIRE(renderer.Draw(ctx.Get(), rt.Get(), srv.Get(), w, h, nullptr, 0) == S_FALSE);

        const float red[4] = {1, 0, 0, 1};
        auto* rtv = rt.Get();
        ctx->OMSetRenderTargets(1, &rtv, nullptr);
        for (bool fill : {false, true}) {
            ctx->ClearRenderTargetView(rt.Get(), red);
            CHECK_HR(renderer.Draw(ctx.Get(), rt.Get(), srv.Get(), w, h, lenses, 3, fill));
            D3D11_PRIMITIVE_TOPOLOGY topology{};
            ctx->IAGetPrimitiveTopology(&topology);
            REQUIRE(topology == D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
            ComPtr<ID3D11RenderTargetView> active;
            ctx->OMGetRenderTargets(1, &active, nullptr);
            REQUIRE(active.Get() == rtv);

            // Only the test reads pixels back. Check two material colors,
            // a point outside all lenses, and the transparent rounded corner.
            ctx->CopyResource(stage.Get(), output.Get());
            D3D11_MAPPED_SUBRESOURCE map{};
            CHECK_HR(ctx->Map(stage.Get(), 0, D3D11_MAP_READ, 0, &map));
            const auto pixel = [&](UINT x, UINT y) {
                auto* row = static_cast<const unsigned char*>(map.pData) + y * map.RowPitch;
                return reinterpret_cast<const std::uint32_t*>(row)[x];
            };
            const auto outside = pixel(0, 0), a = pixel(50, 47), b = pixel(170, 34);
            const auto corner = pixel(20, 15);
            ctx->Unmap(stage.Get(), 0);
            constexpr std::uint32_t redRGBA = 0xff0000ffu;
            REQUIRE((outside == redRGBA) == !fill);
            REQUIRE((corner == redRGBA) == !fill);
            REQUIRE(a != redRGBA && b != redRGBA && a != b);
            REQUIRE(a != outside && b != outside);
            std::printf("WARP %ux%u fill=%d: %08x %08x %08x\n", w, h, int(fill), outside, a, b);
        }
        ctx->OMSetRenderTargets(0, nullptr, nullptr);

        // A known two-axis ramp makes the edge displacement measurable.
        // Check the custom shader entry point, region, and mode in one pass.
        Renderer ramp;
        CHECK_HR(ramp.Initialize(device.Get(), nullptr, R"hlsl(
            float4 landscape(V i) : SV_Target {
                return float4(saturate((i.pos.xy-rect.xy)/rect.zw), canvas.z, 1);
            })hlsl"));
        ComPtr<ID3DBlob> diagnostics;
        REQUIRE(FAILED(ramp.Initialize(device.Get(), &diagnostics, "broken!")));
        REQUIRE(diagnostics.Get() != nullptr); // Failed reload keeps the ramp.
        CHECK_HR(ramp.DrawBackdrop(ctx.Get(), bg.Get(), w, h, 1, 0, {20,15,100,70}));
        const auto read = [&](UINT x, UINT y, std::uint32_t& sample) -> HRESULT {
            ctx->CopyResource(stage.Get(), output.Get());
            D3D11_MAPPED_SUBRESOURCE map{};
            const HRESULT hr = ctx->Map(stage.Get(), 0, D3D11_MAP_READ, 0, &map);
            if (FAILED(hr)) return hr;
            const auto* row = static_cast<const unsigned char*>(map.pData) + y * map.RowPitch;
            sample = reinterpret_cast<const std::uint32_t*>(row)[x];
            ctx->Unmap(stage.Get(), 0);
            return S_OK;
        };
        constexpr std::uint32_t redRGBA = 0xff0000ffu;
        std::uint32_t center, edge, clipped;
        Lens test{20,15,100,70,20,20,0};
        test.gloss = 0;
        test.clipRight = 88;
        ctx->ClearRenderTargetView(rt.Get(), red);
        CHECK_HR(ramp.Draw(ctx.Get(), rt.Get(), srv.Get(), w, h, &test, 1));
        CHECK_HR(read(70,50,center));
        CHECK_HR(read(22,50,edge));
        CHECK_HR(read(88,50,clipped));
        REQUIRE((center & 255) >= 127 && (center & 255) <= 130);
        REQUIRE(((center >> 8) & 255) >= 127 && ((center >> 8) & 255) <= 131);
        REQUIRE((center >> 16) == 0xffff);
        REQUIRE((edge & 255) > 25); // About six red levels without refraction.
        REQUIRE(clipped == redRGBA);
        test.bend = 0;
        CHECK_HR(ramp.Draw(ctx.Get(), rt.Get(), srv.Get(), w, h, &test, 1));
        CHECK_HR(read(22,50,edge));
        REQUIRE((edge & 255) <= 7);
        // Away from the rim, a circular lens magnifies a feature while
        // a rectangular card lets it stay fixed.
        Lens sphere{35,15,70,70,35,20,0};
        sphere.gloss = 0;
        CHECK_HR(ramp.Draw(ctx.Get(), rt.Get(), srv.Get(), w, h, &sphere, 1));
        CHECK_HR(read(54,50,center));
        REQUIRE((center & 255) >= 95 && (center & 255) < 127);
        // A configured lens has no implicit dome. The zero-strength
        // controls leave the ramp untouched, including the optical centre.
        Coating clear{0,0,0,0};
        CHECK_HR(ramp.DrawSurfaces(ctx.Get(),rt.Get(),srv.Get(),w,h,&sphere,1,false,0,&clear,false));
        CHECK_HR(read(54,50,center));
        REQUIRE((center&255)>=86 && (center&255)<=90);
        Lens local=test;
        local.clipRight=120;
        local.pointerBend=9;
        local.pointerRadius=30;
        local.mouseX=22;
        local.mouseY=39;
        CHECK_HR(ramp.DrawSurfaces(ctx.Get(),rt.Get(),srv.Get(),w,h,&local,1,false,0,&clear,false));
        CHECK_HR(read(22,50,edge));
        CHECK_HR(read(70,50,center));
        CHECK_HR(read(117,50,clipped));
        REQUIRE(((edge>>8)&255)<110);
        REQUIRE((center&255)>=127 && (center&255)<=130);
        REQUIRE((clipped&255)>=247);
        // A clear selection lens must preserve the actual target at its
        // centre even if its sample source is a different image.
        Lens rim=test;
        rim.style=-1.f;
        rim.bend=20.f;
        ctx->ClearRenderTargetView(rt.Get(), red);
        CHECK_HR(ramp.DrawSurfaces(ctx.Get(),rt.Get(),srv.Get(),w,h,&rim,1,false,0,&clear,false));
        CHECK_HR(read(70,50,center));
        CHECK_HR(read(22,50,edge));
        CHECK_HR(read(35,50,clipped));
        REQUIRE(center==redRGBA && clipped==redRGBA);
        REQUIRE(edge!=redRGBA && (edge&255)>20);
        std::uint32_t fringe, justInside, outside;
        CHECK_HR(read(70,14,fringe));
        CHECK_HR(read(70,15,justInside));
        CHECK_HR(read(70,13,outside));
        REQUIRE(outside==redRGBA && (fringe&255u)<245u && (fringe&255u)>(justInside&255u));
        // Vertical ramp: the exposed lower rim samples below the track,
        // not farther up into it. Centre still preserves the actual target.
        CHECK_HR(read(70,82,edge));
        REQUIRE(edge!=redRGBA);
        const auto inwardGreen=(edge>>8)&255u;
        rim.style=-8.f; // edge-only, with a 7 px lower overhang
        ctx->ClearRenderTargetView(rt.Get(), red);
        CHECK_HR(ramp.DrawSurfaces(ctx.Get(),rt.Get(),srv.Get(),w,h,&rim,1,false,0,&clear,false));
        CHECK_HR(read(70,82,edge));
        CHECK_HR(read(70,50,center));
        REQUIRE(((edge>>8)&255u)>inwardGreen+15u && center==redRGBA);
        // A desktop surface removes the existing opaque red only inside
        // the rounded contour. The output must be premultiplied, even
        // with no wallpaper SRV. This runs on WARP without a desktop.
        Coating halfGreen{0,1,0,.5f};
        ctx->ClearRenderTargetView(rt.Get(),red);
        CHECK_HR(ramp.DrawSurfaces(ctx.Get(),rt.Get(),nullptr,w,h,&test,1,false,0,&halfGreen,true));
        CHECK_HR(read(70,50,center));
        CHECK_HR(read(20,15,edge));
        CHECK_HR(read(88,50,clipped));
        REQUIRE(center==0x80008000u && edge==redRGBA && clipped==redRGBA);
        test.opacity = .5f;
        ctx->ClearRenderTargetView(rt.Get(), red);
        CHECK_HR(ramp.Draw(ctx.Get(), rt.Get(), srv.Get(), w, h, &test, 1));
        CHECK_HR(read(70,50,center));
        REQUIRE((center & 255) >= 189 && (center & 255) <= 194);
        REQUIRE(((center >> 16) & 255) >= 126 && ((center >> 16) & 255) <= 129);
        Lens invalid[] = {test,test};
        invalid[0].opacity = 0;
        invalid[1].bend = std::numeric_limits<float>::quiet_NaN();
        ctx->ClearRenderTargetView(rt.Get(), red);
        CHECK_HR(ramp.Draw(ctx.Get(), rt.Get(), srv.Get(), w, h, invalid, 2));
        CHECK_HR(read(70,50,center));
        REQUIRE(center == redRGBA);
    }
    return 0;
}
