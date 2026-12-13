#pragma once
#include "dx11.hpp"
#ifdef _WIN32
namespace ice_glass::dx11 {
// An explicit, immutable backdrop checkpoint. Call after painting the layers
// that should be refracted and before painting the foreground. All subsequent
// lenses sample this same checkpoint until the next Capture.
class BackdropSnapshot {
    Microsoft::WRL::ComPtr<ID3D11Texture2D> copy_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view_;
    UINT width_=0, height_=0;
    DXGI_FORMAT format_=DXGI_FORMAT_UNKNOWN;
    bool valid_=false;
public:
    BackdropSnapshot()=default;
    BackdropSnapshot(const BackdropSnapshot&)=delete;
    BackdropSnapshot& operator=(const BackdropSnapshot&)=delete;
    void Reset() noexcept {
        view_.Reset(); copy_.Reset(); width_=height_=0;
        format_=DXGI_FORMAT_UNKNOWN; valid_=false;
    }
    // Optional region is copied to the same coordinates in the snapshot.
    // Pixels outside it are unspecified; include the caller's sampling margin.
    HRESULT Capture(ID3D11DeviceContext* ctx, ID3D11Texture2D* composed, const D3D11_BOX* region=nullptr) {
        valid_=false;
        if(!ctx || !composed || ctx->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)
            return E_INVALIDARG;
        D3D11_TEXTURE2D_DESC desc{};
        composed->GetDesc(&desc);
        if(region && (region->right>desc.Width || region->bottom>desc.Height ||
                      region->left>=region->right || region->top>=region->bottom ||
                      region->front!=0 || region->back!=1))return E_INVALIDARG;
        // This checkpoint exposes one screen-sized, filterable color texture.
        // Resolve MSAA explicitly before capture.
        if(desc.ArraySize!=1 || desc.MipLevels!=1 || desc.SampleDesc.Count!=1 ||
           (desc.Format!=DXGI_FORMAT_R8G8B8A8_UNORM && desc.Format!=DXGI_FORMAT_B8G8R8A8_UNORM))
            return E_INVALIDARG;
        Microsoft::WRL::ComPtr<ID3D11Device> device, source, previous;
        ctx->GetDevice(&device); composed->GetDevice(&source);
        if(source.Get()!=device.Get()) return E_INVALIDARG;
        if(copy_) copy_->GetDevice(&previous);
        if(!copy_ || device.Get()!=previous.Get() || width_!=desc.Width ||
           height_!=desc.Height || format_!=desc.Format) {
            Reset();
            desc.Usage=D3D11_USAGE_DEFAULT;
            desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            desc.CPUAccessFlags=desc.MiscFlags=0;
            HRESULT hr=device->CreateTexture2D(&desc,nullptr,&copy_);
            if(FAILED(hr)) return hr;
            hr=device->CreateShaderResourceView(copy_.Get(),nullptr,&view_);
            if(FAILED(hr)) { Reset(); return hr; }
            width_=desc.Width; height_=desc.Height; format_=desc.Format;
        }
        if(region)ctx->CopySubresourceRegion(copy_.Get(),0,region->left,region->top,0,composed,0,region);
        else ctx->CopyResource(copy_.Get(),composed);
        valid_=true;
        return S_OK;
    }
    ID3D11ShaderResourceView* View() const noexcept {return valid_?view_.Get():nullptr;}
    UINT Width() const noexcept {return valid_?width_:0;}
    UINT Height() const noexcept {return valid_?height_:0;}
};
}
#endif
