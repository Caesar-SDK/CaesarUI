#pragma once
// Optional Win32 host glue. Use a dedicated, top-level HWND, with no opaque
// window brush. The application supplies the D3D11 device and drives Present.
#ifdef _WIN32
#include <windows.h>
#include <d3d11.h>
#include <dcomp.h>
#include <utility>
#include <dwmapi.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

namespace caesarui::dx11 {
class DesktopAcrylic {
    Microsoft::WRL::ComPtr<IDCompositionDevice> device;
    Microsoft::WRL::ComPtr<IDCompositionTarget> target;
    Microsoft::WRL::ComPtr<IDCompositionVisual> visual;
public:
    // Call once on window creation. On failure the host can stay opaque.
    HRESULT Create(HWND window,ID3D11Device* gpu,UINT width,UINT height,IDXGISwapChain** out) {
        using Microsoft::WRL::ComPtr;
        if(!window || !gpu || !width || !height || !out)return E_INVALIDARG;
        ComPtr<IDXGIDevice> dxgi;
        ComPtr<IDXGIAdapter> adapter;
        ComPtr<IDXGIFactory2> factory;
        HRESULT hr=gpu->QueryInterface(IID_PPV_ARGS(&dxgi));
        if(FAILED(hr))return hr;
        if(FAILED(hr=dxgi->GetAdapter(&adapter)))return hr;
        if(FAILED(hr=adapter->GetParent(IID_PPV_ARGS(&factory))))return hr;
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width=width;desc.Height=height;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count=1;
        desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount=2;
        desc.Scaling=DXGI_SCALING_STRETCH;
        desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        desc.AlphaMode=DXGI_ALPHA_MODE_PREMULTIPLIED;
        ComPtr<IDXGISwapChain1> chain;
        if(FAILED(hr=factory->CreateSwapChainForComposition(gpu,&desc,nullptr,&chain)))return hr;
        DesktopAcrylic next;
        if(FAILED(hr=DCompositionCreateDevice(dxgi.Get(),IID_PPV_ARGS(&next.device))))return hr;
        if(FAILED(hr=next.device->CreateTargetForHwnd(window,TRUE,&next.target)))return hr;
        if(FAILED(hr=next.device->CreateVisual(&next.visual)))return hr;
        if(FAILED(hr=next.visual->SetContent(chain.Get())))return hr;
        if(FAILED(hr=next.target->SetRoot(next.visual.Get())))return hr;
        if(FAILED(hr=next.device->Commit()))return hr;
        // DWMWA_SYSTEMBACKDROP_TYPE / DWMSBT_TRANSIENTWINDOW (Windows 11 22621+).
        // Numeric IDs also allow building against older Windows SDKs.
        const DWORD acrylic=3;
        if(FAILED(hr=DwmSetWindowAttribute(window,38,&acrylic,sizeof(acrylic))))return hr;
        *this=std::move(next);
        *out=chain.Detach();
        return S_OK;
    }
};
}
#endif
