#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>
#include <ice_glass/ice_glass.hpp>
#include <ice_glass/dx11_imgui.hpp>
#include <ice_glass/dx11_snapshot.hpp>
#include <caesarui/dx11_glass.hpp>
#include <caesarui/win32_acrylic.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>
#include <filesystem>
#include <fstream>
#include <cwchar>
#include <cstdio>
#include <chrono>
#include "gallery.hpp"
#include "landscape.hpp"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
using Microsoft::WRL::ComPtr;
namespace {
constexpr int W=1280,H=790;
bool dpiDirty=false,settingsDirty=false,smokeMode=false;
struct GPU {
    ComPtr<ID3D11Device> d;
    ComPtr<ID3D11DeviceContext> c;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11Texture2D> back, scene;
    ComPtr<ID3D11RenderTargetView> output, backdrop;
    ComPtr<ID3D11ShaderResourceView> srv;
    ice_glass::dx11::Renderer fx;
    caesarui::dx11::GlassCompositor componentGlass;
    caesarui::dx11::DesktopAcrylic desktop;
    bool composed=false;
    HRESULT layerResult=S_FALSE;
    static void renderLayers(const ImDrawList*,const ImDrawCmd* cmd) {
        caesar_gallery::glass_regression::Pass pass{};
        std::memcpy(&pass,cmd->UserCallbackData,sizeof(pass));
        auto& self=*static_cast<GPU*>(pass.context);
        self.layerResult=self.componentGlass.DrawContentGroup(pass.lenses.data(),pass.count,pass.coats.data());
    }
    int width=0,height=0;
    float backdropMode=-1;
    ImU32 backdropAccent=0;
    ice_glass::dx11::BackdropRegion region{};
    bool init(HWND window,bool warp,int newW,int newH,bool tryDesktop=false) {
        DXGI_SWAP_CHAIN_DESC s{};
        s.BufferDesc.Width=static_cast<UINT>(newW); s.BufferDesc.Height=static_cast<UINT>(newH); s.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        s.SampleDesc.Count=1; s.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        s.BufferCount=2; s.OutputWindow=window; s.Windowed=TRUE; s.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
        const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0};
        if(tryDesktop && SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,
                D3D11_CREATE_DEVICE_BGRA_SUPPORT,levels,1,D3D11_SDK_VERSION,&d,nullptr,&c))){
            composed=SUCCEEDED(desktop.Create(window,d.Get(),newW,newH,&swap));
            if(!composed){c.Reset();d.Reset();}
        }
        if(tryDesktop && !composed) {
            const auto flags=GetWindowLongPtrW(window,GWL_EXSTYLE);
            SetWindowLongPtrW(window,GWL_EXSTYLE,flags&~LONG_PTR(WS_EX_NOREDIRECTIONBITMAP));
            SetWindowPos(window,nullptr,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
        }
        if (!composed && FAILED(D3D11CreateDeviceAndSwapChain(nullptr,warp?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE,
            nullptr,0,levels,1,D3D11_SDK_VERSION,&s,&swap,&d,nullptr,&c))) return false;
        ComPtr<ID3DBlob> errors;
        if(FAILED(fx.Initialize(d.Get(),&errors,caesar_gallery::landscapeSource))) {
            if(errors) {
                const auto* text=static_cast<const char*>(errors->GetBufferPointer());
                OutputDebugStringA(text);
                std::fputs(text,stderr);
            }
            return false;
        }
        return acquire(newW,newH);
    }
    bool acquire(int newW,int newH) {
        width=newW; height=newH;
        if (FAILED(swap->GetBuffer(0,IID_PPV_ARGS(&back))) || FAILED(d->CreateRenderTargetView(back.Get(),nullptr,&output))) return false;
        D3D11_TEXTURE2D_DESC tx{}; back->GetDesc(&tx);
        tx.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
        if (FAILED(d->CreateTexture2D(&tx,nullptr,&scene)) || FAILED(d->CreateRenderTargetView(scene.Get(),nullptr,&backdrop)) ||
            FAILED(d->CreateShaderResourceView(scene.Get(),nullptr,&srv))) return false;
        backdropMode=-1;
        return true;
    }
    bool resize(int w,int h) {
        if (w==width && h==height) return true;
        if(w<1||h<1) return false;
        c->OMSetRenderTargets(0,nullptr,nullptr); c->ClearState();
        componentGlass.Reset(); output.Reset(); back.Reset(); srv.Reset(); backdrop.Reset(); scene.Reset();
        c->Flush();
        return SUCCEEDED(swap->ResizeBuffers(0,static_cast<UINT>(w),static_cast<UINT>(h),DXGI_FORMAT_UNKNOWN,0)) &&
            acquire(w,h);
    }
    bool draw(float themeMode,ImU32 accent,ice_glass::dx11::BackdropRegion next) {
        if(themeMode==2) accent=0;
        if(themeMode!=backdropMode || accent!=backdropAccent || next.x!=region.x ||
           next.y!=region.y || next.w!=region.w || next.h!=region.h) {
            if(FAILED(fx.DrawBackdrop(c.Get(),backdrop.Get(),width,height,themeMode,accent,next))) return false;
            region=next;
            backdropMode=themeMode;backdropAccent=accent;
        }
        if (FAILED(fx.Draw(c.Get(),output.Get(),srv.Get(),width,height,nullptr,0,true,accent)))
            return false;
        auto* view=output.Get();
        c->OMSetRenderTargets(1,&view,nullptr);
        layerResult=S_FALSE;
        componentGlass.Bind(fx,c.Get(),back.Get(),output.Get(),srv.Get(),UINT(width),UINT(height),accent);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        componentGlass.EndFrame();
        return true;
    }
    bool bmp(const wchar_t* path,bool checkAlpha=false) {
        int translucent=0,opaque=0;
        D3D11_TEXTURE2D_DESC tx{}; back->GetDesc(&tx);
        tx.Usage=D3D11_USAGE_STAGING; tx.BindFlags=tx.MiscFlags=0; tx.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> copy;
        if (FAILED(d->CreateTexture2D(&tx,nullptr,&copy))) return false;
        c->OMSetRenderTargets(0,nullptr,nullptr); c->CopyResource(copy.Get(),back.Get());
        D3D11_MAPPED_SUBRESOURCE m{};
        if (FAILED(c->Map(copy.Get(),0,D3D11_MAP_READ,0,&m))) return false;
        BITMAPFILEHEADER file{}; BITMAPINFOHEADER info{};
        file.bfType=0x4D42; file.bfOffBits=sizeof(file)+sizeof(info); file.bfSize=file.bfOffBits+static_cast<DWORD>(width*height*4);
        info.biSize=sizeof(info); info.biWidth=width; info.biHeight=-height; info.biPlanes=1; info.biBitCount=32;
        std::ofstream out(std::filesystem::path(path),std::ios::binary);
        out.write(reinterpret_cast<const char*>(&file),sizeof(file)); out.write(reinterpret_cast<const char*>(&info),sizeof(info));
        std::vector<char> row(static_cast<size_t>(width)*4);
        for (int y=0;y<height;++y) {
            const auto* from=static_cast<const char*>(m.pData)+size_t(y)*m.RowPitch;
            for (int x=0;x<width;x++) { const int k=x*4; if(checkAlpha){
                    auto a=static_cast<unsigned char>(from[k+3]);
                    translucent+=(a>16 && a<245);
                    opaque+=a==255;
                }
                row[k]=from[k+2]; row[k+1]=from[k+1]; row[k+2]=from[k]; row[k+3]=static_cast<char>(0xFFu); }
            out.write(row.data(),row.size());
        }
        c->Unmap(copy.Get(),0);
        if(checkAlpha && (translucent<width*height/100 || opaque<width*height/2))return false;
        return out.good();
    }
};
// Query in a small ring; never wait on the GPU during the interactive frame.
struct Timings {
    struct Slot {
        ComPtr<ID3D11Query> interval, begin, end;
        bool pending=false;
    };
    std::array<Slot,6> slots{};
    Slot* active=nullptr;
    float read=-1;
    int completed=0;
    Timings(ID3D11Device* d) {
        for(auto& s:slots) {
            D3D11_QUERY_DESC x{D3D11_QUERY_TIMESTAMP_DISJOINT,0}, t{D3D11_QUERY_TIMESTAMP,0};
            d->CreateQuery(&x,&s.interval);d->CreateQuery(&t,&s.begin);d->CreateQuery(&t,&s.end);
        }
    }
    void start(ID3D11DeviceContext* c) {
        for(auto& s:slots) {
            if(!s.pending) continue;
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT t{};UINT64 a=0,b=0;
            if(c->GetData(s.interval.Get(),&t,sizeof(t),D3D11_ASYNC_GETDATA_DONOTFLUSH)!=S_OK ||
               c->GetData(s.begin.Get(),&a,sizeof(a),D3D11_ASYNC_GETDATA_DONOTFLUSH)!=S_OK ||
               c->GetData(s.end.Get(),&b,sizeof(b),D3D11_ASYNC_GETDATA_DONOTFLUSH)!=S_OK) continue;
            s.pending=false;
            if(!t.Disjoint && t.Frequency && b>=a) {read=static_cast<float>(double(b-a)*1000.0/t.Frequency);++completed;}
        }
        active=nullptr;
        for(auto& s:slots) if(!s.pending && s.interval && s.begin && s.end) {
            active=&s;c->Begin(s.interval.Get());c->End(s.begin.Get());break;
        }
    }
    void finish(ID3D11DeviceContext* c) {
        if(active) {c->End(active->end.Get());c->End(active->interval.Get());active->pending=true;active=nullptr;}
    }
};
bool write_bench(const wchar_t* filename,const GPU& gpu,int page,std::vector<float> cpu,std::vector<float> times) {
    if(cpu.empty()||times.empty()) return false;
    const auto pct=[](std::vector<float>& x,float p){std::sort(x.begin(),x.end());return x[static_cast<size_t>(p*(x.size()-1))];};
    std::ofstream out(std::filesystem::path(filename),std::ios::binary);
    ComPtr<IDXGIDevice> dx;
    ComPtr<IDXGIAdapter> a;
    if(SUCCEEDED(gpu.d.As(&dx)) && SUCCEEDED(dx->GetAdapter(&a))) {
        DXGI_ADAPTER_DESC ad{};
        if(SUCCEEDED(a->GetDesc(&ad))) {
            char name[256]{};
            WideCharToMultiByte(CP_UTF8,0,ad.Description,-1,name,256,nullptr,nullptr);
            out<<"adapter="<<name<<"\n";
        }
    }
    out<<"mode=hidden DX11 without Present; GUI CPU submission and GPU render scopes\n"
       <<"page_index="<<page<<"\nsize="<<gpu.width<<"x"<<gpu.height
       <<"\ncpu_samples="<<cpu.size()<<"\ncpu_p50_ms="<<pct(cpu,.5f)<<"\ncpu_p95_ms="<<pct(cpu,.95f)
       <<"\ngpu_samples="<<times.size()<<"\ngpu_p50_ms="<<pct(times,.5f)<<"\ngpu_p95_ms="<<pct(times,.95f)<<"\n";
    return out.good();
}
using Preview=caesar_gallery::Gallery;
using caesar_gallery::WindowChrome;
using caesar_gallery::WindowAction;
Preview* activeUi=nullptr;
int captionDown=-1;
constexpr int captionHits[]={HTMINBUTTON,HTMAXBUTTON,HTCLOSE};
int caption_at(HWND hwnd,POINT pt) {
    RECT r{}; GetClientRect(hwnd,&r);
    const float s=activeUi?activeUi->dpi:float(GetDpiForWindow(hwnd))/96.f;
    for(int i=0;i<3;++i) {
        const auto c=WindowChrome::Caption(float(r.right),s,i);
        if(pt.x>=c.x && pt.x<c.z && pt.y>=c.y && pt.y<c.w) return i;
    }
    return -1;
}
void caption_action(HWND hwnd,WindowAction action) {
    const UINT cmd=action==WindowAction::Minimize?SC_MINIMIZE:
                   action==WindowAction::Maximize?(IsZoomed(hwnd)?SC_RESTORE:SC_MAXIMIZE):SC_CLOSE;
    PostMessageW(hwnd,WM_SYSCOMMAND,cmd,0);
}
constexpr DWORD galleryFlags=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_THICKFRAME|WS_MAXIMIZEBOX;
float prepare_window(HWND hwnd,int forcedScale) {
    const UINT dpi=GetDpiForWindow(hwnd);
    float scale=forcedScale>0?float(forcedScale)/100.f:std::clamp(float(dpi)/96.f,1.f,3.f);
    MONITORINFO mi{sizeof(mi)};
    const auto monitor=MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST);
    RECT outer{}; GetWindowRect(hwnd,&outer);
    const BOOL bounds=GetMonitorInfoW(monitor,&mi);
    if (!forcedScale && bounds) {
        const auto maxW=mi.rcWork.right-mi.rcWork.left-36;
        const auto maxH=mi.rcWork.bottom-mi.rcWork.top-54;
        scale=std::clamp(std::min({scale,float(maxW)/W,float(maxH)/H}),.75f,3.f);
    }
    const int ww=int(std::lround(W*scale)),hh=int(std::lround(H*scale));
    const int x=bounds&&!forcedScale?std::clamp(int(outer.left),int(mi.rcWork.left),std::max(int(mi.rcWork.left),int(mi.rcWork.right)-ww)):outer.left;
    const int y=bounds&&!forcedScale?std::clamp(int(outer.top),int(mi.rcWork.top),std::max(int(mi.rcWork.top),int(mi.rcWork.bottom)-hh)):outer.top;
    SetWindowPos(hwnd,nullptr,x,y,ww,hh,SWP_NOACTIVATE|SWP_NOZORDER|SWP_FRAMECHANGED);
    return scale;
}
LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_NCCALCSIZE || msg==WM_NCPAINT) return 0;
    if(msg==WM_NCACTIVATE) return DefWindowProcW(hwnd,msg,wp,-1);
    if(msg==WM_NCHITTEST) {
        POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        ScreenToClient(hwnd,&pt);
        RECT r{}; GetClientRect(hwnd,&r);
        if(pt.x<0 || pt.y<0 || pt.x>=r.right || pt.y>=r.bottom) return HTNOWHERE;
        const UINT dpi=std::max(96u,GetDpiForWindow(hwnd));
        if(!IsZoomed(hwnd)) {
            const int pad=GetSystemMetricsForDpi(SM_CXPADDEDBORDER,dpi);
            const int bx=GetSystemMetricsForDpi(SM_CXSIZEFRAME,dpi)+pad;
            const int by=GetSystemMetricsForDpi(SM_CYSIZEFRAME,dpi)+pad;
            const bool left=pt.x<bx, right=pt.x>=r.right-bx, top=pt.y<by,bottom=pt.y>=r.bottom-by;
            if(top) return left?HTTOPLEFT:right?HTTOPRIGHT:HTTOP;
            if(bottom) return left?HTBOTTOMLEFT:right?HTBOTTOMRIGHT:HTBOTTOM;
            if(left||right) return left?HTLEFT:HTRIGHT;
        }
        const int caption=caption_at(hwnd,pt);
        if(caption>=0) return captionHits[caption];
        if(activeUi && pt.y<activeUi->chrome.dragHeight && !activeUi->chrome.modal &&
           !activeUi->chrome.is_client(float(pt.x),float(pt.y))) return HTCAPTION;
        return HTCLIENT;
    }
    if(msg==WM_NCLBUTTONDOWN || msg==WM_NCLBUTTONDBLCLK) {
        for(int i=0;i<3;++i) if(wp==UINT(captionHits[i])) {
            captionDown=i; SetCapture(hwnd); return 0;
        }
    }
    if((msg==WM_LBUTTONUP || msg==WM_NCLBUTTONUP) && captionDown>=0) {
        POINT pt{}; GetCursorPos(&pt); ScreenToClient(hwnd,&pt);
        const int action=captionDown;
        captionDown=-1;
        if(GetCapture()==hwnd) ReleaseCapture();
        if(caption_at(hwnd,pt)==action) caption_action(hwnd,static_cast<WindowAction>(action));
        return 0;
    }
    if(msg==WM_CAPTURECHANGED || msg==WM_CANCELMODE) {
        captionDown=-1;
        if(msg==WM_CANCELMODE && GetCapture()==hwnd) ReleaseCapture();
    }
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(hwnd,msg,wp,lp)) return 1;
    if (msg==WM_SETTINGCHANGE) settingsDirty=true;
    if (msg==WM_DPICHANGED) {
        const auto* r=reinterpret_cast<const RECT*>(lp);
        if (r) SetWindowPos(hwnd,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        dpiDirty=true;
        return 0;
    }
    if (msg==WM_GETMINMAXINFO && !smokeMode) {
        const float s=float(std::max(96u,GetDpiForWindow(hwnd)))/96.f;
        auto* limits=reinterpret_cast<MINMAXINFO*>(lp);
        DefWindowProcW(hwnd,msg,wp,lp);
        MONITORINFO mi{sizeof(mi)};
        if(GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&mi)) {
            limits->ptMaxPosition={mi.rcWork.left-mi.rcMonitor.left,mi.rcWork.top-mi.rcMonitor.top};
            limits->ptMaxSize={mi.rcWork.right-mi.rcWork.left,mi.rcWork.bottom-mi.rcWork.top};
        }
        limits->ptMinTrackSize={LONG(530*s),LONG(400*s)};
        return 0;
    }
    if (msg==WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
} // namespace

int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    int argc=0; LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    const bool mode=argv && (argc>=4 && argc<=7);
    const bool bench=mode && wcscmp(argv[1],L"--bench")==0;
    const bool sweep=mode && (wcscmp(argv[1],L"--sweep")==0||wcscmp(argv[1],L"--zh-sweep")==0);
    const bool switchSmoke=mode && wcscmp(argv[1],L"--switch-language-smoke")==0;
    const bool zhSmoke=mode && wcscmp(argv[1],L"--zh-smoke")==0;
    const bool sunsetSmoke=mode && wcscmp(argv[1],L"--sunset-smoke")==0;
    const bool zhSweep=mode && wcscmp(argv[1],L"--zh-sweep")==0;
    const bool lightSmoke=mode && wcscmp(argv[1],L"--light-smoke")==0;
    const bool desktopSmoke=mode && wcscmp(argv[1],L"--desktop-acrylic-smoke")==0;
    const bool layerSmoke=mode && wcscmp(argv[1],L"--glass-layer-smoke")==0;
    const bool materialSmoke=mode && wcscmp(argv[1],L"--material-component-smoke")==0;
    const bool componentSmoke=mode && wcscmp(argv[1],L"--glass-component-smoke")==0;
    const int componentFlags=componentSmoke&&argc>=6?std::clamp(_wtoi(argv[5]),0,15):0;
    const int layerFlags=layerSmoke&&argc>=6?std::clamp(_wtoi(argv[5]),0,31):0;
    const std::wstring layerRegions=layerSmoke && argc==7?argv[6]:L"";
    const bool warp=layerSmoke || componentSmoke || materialSmoke || (mode && wcscmp(argv[1],L"--smoke")==0);
    const bool sliderSmoke=mode && wcscmp(argv[1],L"--slider-smoke")==0;
    const bool narrow=mode && (wcscmp(argv[1],L"--narrow-smoke")==0||wcscmp(argv[1],L"--chrome-narrow-smoke")==0);
    const bool inspector=mode && wcscmp(argv[1],L"--inspector-smoke")==0;
    const bool contrast=mode && wcscmp(argv[1],L"--contrast-smoke")==0;
    const bool menuSmoke=mode && wcscmp(argv[1],L"--language-menu-smoke")==0;
    const bool themeSmoke=mode && wcscmp(argv[1],L"--theme-motion-smoke")==0;
    const bool chromeSmoke=mode && (wcscmp(argv[1],L"--chrome-smoke")==0||wcscmp(argv[1],L"--chrome-light-smoke")==0||
                                    wcscmp(argv[1],L"--chrome-narrow-smoke")==0);
    const bool hoverSmoke=mode && (wcscmp(argv[1],L"--light-hover-smoke")==0||wcscmp(argv[1],L"--dark-hover-smoke")==0);
    const bool clickSmoke=mode && (wcscmp(argv[1],L"--light-click-smoke")==0||wcscmp(argv[1],L"--dark-click-smoke")==0);
    const bool holdSmoke=mode && (wcscmp(argv[1],L"--light-hold-smoke")==0||wcscmp(argv[1],L"--dark-hold-smoke")==0);
    const bool controlSmoke=hoverSmoke || clickSmoke || holdSmoke;
    const bool lightControlSmoke=controlSmoke && wcsncmp(argv[1],L"--light-",8)==0;
    float x1=0.f,y1=0.f,x2=0.f,y2=0.f;
    if(controlSmoke) {
        if(argc!=7) return 10;
        const int n=swscanf_s(argv[6],L"%f,%f,%f,%f",&x1,&y1,&x2,&y2);
        if(n!=2 && n!=4) return 10;
        if(n==2) {x2=x1;y2=y1;}
    }
    const bool smoke=materialSmoke || desktopSmoke || warp || sliderSmoke || lightSmoke || bench || sweep || zhSmoke || sunsetSmoke || switchSmoke ||
        narrow || inspector || contrast || menuSmoke || themeSmoke || chromeSmoke || controlSmoke || (mode && wcscmp(argv[1],L"--gpu-smoke")==0);
    smokeMode=smoke;
    const int forcedScale=smoke?(argc>=5?std::clamp(_wtoi(argv[4]),75,250):100):0;
    const auto paths=smoke?std::array<std::wstring,2>{argv[2],argv[3]}:std::array<std::wstring,2>{};
    const int benchPage=smoke&&argc>=6?std::clamp(_wtoi(argv[5]),0,int(caesar_gallery::PageCount)-1):0;
#ifdef CAESARUI_DATA_PAGES
    if (smoke && !controlSmoke && !materialSmoke && argc==7) {
        const int scene=_wtoi(argv[6]);
        if (benchPage==caesar_gallery::Data) caesar_gallery::data_detail::view=std::clamp(scene,0,6);
        if (benchPage==caesar_gallery::Charts) caesar_gallery::data_detail::chartView=std::clamp(scene,0,9);
        if (benchPage==caesar_gallery::Performance) caesar_gallery::data_detail::workload=std::clamp(scene,0,7);
    }
#endif
    const bool lightChrome=chromeSmoke && wcscmp(argv[1],L"--chrome-light-smoke")==0;
    const int materialScene=smoke&&!controlSmoke&&argc==7?_wtoi(argv[6]):0;
    if (argv) LocalFree(argv);
    const auto fail=[&](const wchar_t* msg){if(!smoke) MessageBoxW(nullptr,msg,L"CaesarUI Component Gallery",MB_ICONERROR); return 1;};
    HICON icon=nullptr;
#ifdef ICE_GLASS_DEMO_ICON_RESOURCE
    icon=LoadIconW(inst,MAKEINTRESOURCEW(ICE_GLASS_DEMO_ICON_RESOURCE));
#endif
    if(!icon) icon=LoadIconW(nullptr,MAKEINTRESOURCEW(32512));
    WNDCLASSEXW wc{sizeof(wc),CS_CLASSDC,proc,0,0,inst,
        icon,nullptr,nullptr,nullptr,L"CaesarUIGallery",nullptr};
    if (!RegisterClassExW(&wc)) return fail(L"Cannot register preview window.");
    POINT cursor{}; GetCursorPos(&cursor);
    MONITORINFO mon{sizeof(mon)};
    GetMonitorInfoW(MonitorFromPoint(cursor,MONITOR_DEFAULTTONEAREST),&mon);
    const bool requestDesktop=desktopSmoke||!smoke;
    HWND hwnd=CreateWindowExW(requestDesktop?WS_EX_NOREDIRECTIONBITMAP:0,wc.lpszClassName,L"CaesarUI  ·  Component Gallery",galleryFlags,mon.rcWork.left+60,mon.rcWork.top+45,
        W,H,nullptr,nullptr,inst,nullptr);
    if (!hwnd) return fail(L"Cannot create preview window.");
    const DWM_WINDOW_CORNER_PREFERENCE corners=DWMWCP_ROUND;
    DwmSetWindowAttribute(hwnd,DWMWA_WINDOW_CORNER_PREFERENCE,&corners,sizeof(corners));
    const COLORREF noBorder=DWMWA_COLOR_NONE;
    DwmSetWindowAttribute(hwnd,DWMWA_BORDER_COLOR,&noBorder,sizeof(noBorder));
    if (smoke && GetAwarenessFromDpiAwarenessContext(GetWindowDpiAwarenessContext(hwnd))!=DPI_AWARENESS_PER_MONITOR_AWARE)
        return 7;
    const float scale=prepare_window(hwnd,forcedScale);
    if(narrow) {
        RECT r{0,0,LONG(700*scale),LONG(640*scale)};
        SetWindowPos(hwnd,nullptr,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER);
    }
    RECT client{}; GetClientRect(hwnd,&client);
    GPU gpu;
    if (!gpu.init(hwnd,warp,client.right,client.bottom,requestDesktop)) return fail(L"Cannot start the D3D11 glass renderer.");
    ImGui::CreateContext();
    auto& io=ImGui::GetIO(); io.IniFilename=nullptr; io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    Preview ui;
    ui.glassFixture.callback=&GPU::renderLayers;
    ui.glassFixture.frame.context=&gpu;
    ui.chrome.enabled=true;
    activeUi=&ui;
    using caesar_gallery::language;
    using caesar_gallery::Language;
    constexpr wchar_t prefsPath[]=L"Software\\CaesarUI\\Gallery";
    const auto readPref=[&](const wchar_t* key,DWORD fallback) {
        DWORD result=0,size=sizeof(result);
        return RegGetValueW(HKEY_CURRENT_USER,prefsPath,key,RRF_RT_REG_DWORD,nullptr,&result,&size)==ERROR_SUCCESS?result:fallback;
    };
    const auto savePref=[&](const wchar_t* key,DWORD v) {
        HKEY handle=nullptr;
        if(RegCreateKeyExW(HKEY_CURRENT_USER,prefsPath,0,nullptr,0,KEY_SET_VALUE,nullptr,&handle,nullptr)!=ERROR_SUCCESS)
            return;
        RegSetValueExW(handle,key,0,REG_DWORD,reinterpret_cast<const BYTE*>(&v),sizeof(v));
        RegCloseKey(handle);
    };
    if(smoke) language=(zhSmoke||zhSweep||menuSmoke||controlSmoke)?Language::Chinese:Language::English;
    else {
        language=static_cast<Language>(std::min<DWORD>(2,readPref(L"Language",0)));
        ui.themeIndex=int(std::min<DWORD>(4,readPref(L"Theme",1)));
        ui.set_accent(readPref(L"Accent",0));
    }
    auto savedLang=language;
    auto savedTheme=ui.themeIndex;
    auto savedAccent=ui.accent();
    bool transparency=true;
    const auto updateSystemTheme=[&] {
        HIGHCONTRASTW contrastSetting{sizeof(HIGHCONTRASTW)};
        ui.systemContrast=!smoke && SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrastSetting),&contrastSetting,0)
                         && (contrastSetting.dwFlags&HCF_HIGHCONTRASTON);
        DWORD effects=1,bytes=sizeof(effects);
        transparency=smoke || RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                        L"EnableTransparency",RRF_RT_REG_DWORD,nullptr,&effects,&bytes)!=ERROR_SUCCESS || effects!=0;
        caesar_gallery::systemChinese=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_CHINESE;
        DWORD setting=1,size=sizeof(setting);
        if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                        L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&setting,&size)==ERROR_SUCCESS) ui.systemDark=setting==0;
    };
    updateSystemTheme();
    const auto localizedTitle=[&] {
        SetWindowTextW(hwnd,caesar_gallery::zh()?L"CaesarUI  ·  组件展厅":L"CaesarUI  ·  Component Gallery");
    };
    localizedTitle();
    ui.font_at_dpi(scale);
    if (!ImGui_ImplWin32_Init(hwnd) || !ImGui_ImplDX11_Init(gpu.d.Get(),gpu.c.Get()))
        return fail(L"Cannot initialize Dear ImGui.");
    if(!smoke) { ShowWindow(hwnd,SW_SHOWDEFAULT); UpdateWindow(hwnd); }
    BOOL windows_motion=TRUE;
    if(!smoke && SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&windows_motion,0)) ui.reduced=!windows_motion;
    if(smoke) ui.select_preview_page(layerSmoke?caesar_gallery::GlassRegression:
        componentSmoke?(componentFlags&1?caesar_gallery::Navigation:caesar_gallery::Layout):sliderSmoke?8:benchPage);
    if(materialSmoke){
        language=Language::Chinese;
        if(benchPage==caesar_gallery::Material){
            ui.lab.setView(4);
            ui.lab.part=(materialScene>>5)&7;
        }
        ui.lab.material=materialScene&3;
        if(materialScene&4)ui.set_light();
        if(materialScene&8)ui.themeIndex=3;
    }
    if(smoke && !materialSmoke && benchPage==caesar_gallery::Material && materialScene>=0 && materialScene<=3)
        ui.lab.setView(materialScene);
    if(narrow && benchPage==caesar_gallery::Material && materialScene==7)ui.lab.setView(4);
    if(smoke && !materialSmoke && benchPage==caesar_gallery::Material && materialScene==4){
        ui.lab.setView(1);
        ui.lab.target=1;
        ui.lab.app.frosted.frost=.80f;
        ui.lab.local.frosted.frost=0.f;
        ui.lab.local.frosted.refraction=8.f;
    }
    if(smoke && !materialSmoke && benchPage==caesar_gallery::Material && materialScene==5){
        ui.lab.setView(0);
        ui.lab.source=1;
    }
    if(smoke && !materialSmoke && benchPage==caesar_gallery::Material && materialScene==6){
        ui.lab.setView(0);
        ui.optics=false;
    }
    if(smoke && benchPage==caesar_gallery::GlassRegression && !layerSmoke && materialScene){
        ui.lab.follow=true;
        ui.lab.material=std::clamp(materialScene-1,0,3);
    }
    if(desktopSmoke){ui.select_preview_page(caesar_gallery::Material);ui.lab.setView(3);language=Language::Chinese;}
    if(componentSmoke){
        if(componentFlags&2)ui.set_light();
        if(componentFlags&4)ui.themeIndex=3;
        ui.lab.material=(componentFlags&8)?0:1;
        language=Language::Chinese;
        localizedTitle();
    }
    if(layerSmoke){
        ui.glassFixture.alternateContent=(layerFlags&1)!=0;
        ui.glassFixture.alternateWall=(layerFlags&2)!=0;
        ui.glassFixture.bypass=(layerFlags&4)!=0;
        if(layerFlags&8) ui.set_light();
        ui.glassFixture.pointerFixture=(layerFlags&16)!=0;
        language=Language::Chinese;
        localizedTitle();
    }
    Timings timings(gpu.d.Get());
    using Clock=std::chrono::steady_clock;
    std::vector<float> cpu,gpuTimes; cpu.reserve(150);gpuTimes.reserve(150);
    int previousSamples=0;
    if(lightSmoke || (controlSmoke && lightControlSmoke) || (chromeSmoke && !narrow && lightChrome)) ui.set_light();
    if(contrast) ui.themeIndex=3;
    if(inspector) ui.inspector=true;
    int rc=0;
    for (int frame=0;;++frame) {
        MSG msg{};
        bool done=false;
        while (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            if (msg.message==WM_QUIT) { done=true; break; }
            TranslateMessage(&msg); DispatchMessageW(&msg);
        }
        if (done) break;
        if (settingsDirty) { settingsDirty=false;updateSystemTheme();localizedTitle(); }
        if (!smoke && IsIconic(hwnd)) { WaitMessage(); continue; }
        if(dpiDirty) {
            dpiDirty=false;
            const float next=forcedScale?float(forcedScale)/100.f:
                std::clamp(float(GetDpiForWindow(hwnd))/96.f,1.f,3.f);
            GetClientRect(hwnd,&client);
            if(!gpu.resize(client.right,client.bottom)) { rc=6; break; }
            if(next!=ui.dpi) {
                ImGui_ImplDX11_InvalidateDeviceObjects();
                ui.font_at_dpi(next);
            }
        }
        GetClientRect(hwnd,&client);
        if (client.right<=0 || client.bottom<=0) continue;
        if (!gpu.resize(client.right,client.bottom)) { rc=6; break; }
        const auto cpuStart=Clock::now();
        ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame();
        if(sweep) ui.select_preview_page((frame/6)%int(caesar_gallery::PageCount));
        if (smoke && !bench && !sweep) {
            io.DeltaTime=1.f/60.f;
            if (frame==0) io.AddFocusEvent(true);
            const float mx=frame<2?15.f:(sliderSmoke?std::min(530.f,400.f+std::max(0,frame-4)*11.f):466.f);
            const float my=frame<2?18.f:(sliderSmoke?273.f:596.f);
            const bool openRepeat=materialSmoke && benchPage==caesar_gallery::Material && (materialScene&16);
            const bool reelCapture=materialSmoke && benchPage==caesar_gallery::Material && (materialScene&256);
            const bool segmentCapture=materialSmoke && (materialScene&512);
            if(segmentCapture && frame>=3){
                const auto r=ui.segmentPreviewRect;
                io.AddMousePosEvent(std::lerp(r.x,r.z,frame>=12?.57f:.5f),
                                    frame>=12?r.w+12*ui.dpi:(r.y+r.w)*.5f);
                if(frame==4)io.AddMouseButtonEvent(0,true);
            }else if(reelCapture && frame>=3){
                const auto r=ui.reelPreviewRect;
                const float y=(r.y+r.w)*.5f, step=(r.w-r.y)*(36.f/178.f);
                io.AddMousePosEvent(std::lerp(r.x,r.z,.55f),y-(frame>=12?.64f*step:0.f));
                if(frame==4)io.AddMouseButtonEvent(0,true);
            }else if(openRepeat)io.AddMousePosEvent(950*ui.dpi,348*ui.dpi);
            else if(materialSmoke)io.AddMousePosEvent(-100,-100);
            else if(componentSmoke){
                const auto p=ui.preferencesTrigger;
                io.AddMousePosEvent((componentFlags&1)&&frame>=2?p.x:0.f,
                                    (componentFlags&1)&&frame>=2?p.y:0.f);
            } else if(controlSmoke) io.AddMousePosEvent((frame<9?x1:x2)*ui.dpi,(frame<9?y1:y2)*ui.dpi);
            else io.AddMousePosEvent(menuSmoke?io.DisplaySize.x-300*ui.dpi:themeSmoke?io.DisplaySize.x-210*ui.dpi:mx*ui.dpi,
                                     (menuSmoke||themeSmoke?39.f:my)*ui.dpi);
            if (frame==3 && (!materialSmoke||openRepeat) && !hoverSmoke && (!componentSmoke||(componentFlags&1))) io.AddMouseButtonEvent(0,true);
            if (frame==5 && (!materialSmoke||openRepeat) && !sliderSmoke && !hoverSmoke && !holdSmoke && (!componentSmoke||(componentFlags&1)))
                io.AddMouseButtonEvent(0,false);
            if(componentSmoke&&frame==9)io.AddMousePosEvent(0,0);
        }
        if(frame==9 && sunsetSmoke) ui.pick_palette(2);
        if(frame==9 && switchSmoke) {language=Language::Chinese;localizedTitle();}
        ui.chrome.maximized=IsZoomed(hwnd)!=FALSE;
        ui.chrome.pressed=captionDown;
        if(!smoke) {
            POINT p{}; GetCursorPos(&p);
            const bool over=WindowFromPoint(p)==hwnd;
            ScreenToClient(hwnd,&p);
            ui.chrome.hover=over?caption_at(hwnd,p):-1;
        } else if(chromeSmoke && frame>7) ui.chrome.hover=1;
        const auto* vp=ImGui::GetMainViewport();
        ui.componentGlass=gpu.componentGlass.BeginFrame(ui.dpi,ui.reduced,ui.is_light(),ui.themeIndex==3,
                                                        vp->Pos,io.DisplayFramebufferScale);
        ui.componentGlass.desktopAvailable=gpu.composed&&transparency&&!ui.systemContrast;
        if(!ui.optics)ui.componentGlass.submit=nullptr;
        ImGui::NewFrame(); ui.frame(); ImGui::Render();
        if(ui.chrome.action!=WindowAction::None) {
            if(!smoke) caption_action(hwnd,ui.chrome.action);
            ui.chrome.action=WindowAction::None;
        }
        if(chromeSmoke && frame==3) {
            const auto hit=[&](float x,float y) {
                POINT point{LONG(x),LONG(y)};
                ClientToScreen(hwnd,&point);
                return SendMessageW(hwnd,WM_NCHITTEST,0,MAKELPARAM(point.x,point.y));
            };
            for(int i=0;i<3;++i) {
                const auto r=WindowChrome::Caption(io.DisplaySize.x,ui.dpi,i);
                if(hit((r.x+r.z)*.5f,(r.y+r.w)*.5f)!=captionHits[i]) {rc=11;break;}
            }
            bool drag=false;
            for(int x=int(220*ui.dpi);x<int(io.DisplaySize.x-140*ui.dpi);x+=int(5*ui.dpi))
                if(hit(float(x),14*ui.dpi)==HTCAPTION) {drag=true;break;}
            if(rc || !drag || hit(1,1)!=HTTOPLEFT || ui.chrome.count!=6) {rc=11;break;}
            for(int i=0;i<ui.chrome.count;++i) {
                const auto r=ui.chrome.controls[i];
                if(hit((r.x+r.z)*.5f,(r.y+r.w)*.5f)!=HTCLIENT) {rc=12;break;}
            }
            if(rc) break;
        }
        if(!smoke) {
            if(language!=savedLang) { savedLang=language;savePref(L"Language",DWORD(language));localizedTitle(); }
            if(ui.themeIndex!=savedTheme) {savedTheme=ui.themeIndex;savePref(L"Theme",DWORD(savedTheme));}
            if(!ImGui::IsAnyItemActive() && ui.accent()!=savedAccent) {savedAccent=ui.accent();savePref(L"Accent",savedAccent);}
        }
        auto* dd=ImGui::GetDrawData();
        ui.drawCalls=0;
        ui.vertices=dd->TotalVtxCount;
        for(int n=0;n<dd->CmdListsCount;n++)
            for(const auto& c:dd->CmdLists[n]->CmdBuffer) if(c.ElemCount) ++ui.drawCalls;
        timings.start(gpu.c.Get());
        if (!gpu.draw(ui.backdrop_mode(),ui.renderedAccent,ui.scene)) { rc=5; break; }
        if(layerSmoke&&frame>=2&& !ui.glassFixture.bypass && gpu.layerResult!=S_OK) {rc=13;break;}
        // Optional optical failure must not take down an interactive gallery.
        if(!smoke && FAILED(gpu.layerResult)) ui.glassFixture.callback=nullptr;
        timings.finish(gpu.c.Get());
        ui.cpuMs=std::chrono::duration<float,std::milli>(Clock::now()-cpuStart).count();
        ui.gpuMs=timings.read;
        if(bench) {
            if(frame%4==0) gpu.c->Flush();
            if(frame>=30) {
                cpu.push_back(ui.cpuMs);
                if(previousSamples!=timings.completed && ui.gpuMs>=0) gpuTimes.push_back(ui.gpuMs);
            }
            previousSamples=timings.completed;
            if(frame==150) {
                if(!write_bench(paths[1].c_str(),gpu,benchPage,cpu,gpuTimes) || !gpu.bmp(paths[0].c_str())) rc=8;
                break;
            }
            Sleep(1); // Hidden benchmark only: allow the GPU queue to drain during sampling.
        } else if (sweep) {
            if(frame==int(caesar_gallery::PageCount)*6-1) {
                if(!gpu.bmp(paths[0].c_str())) rc=9;
                break;
            }
        } else if (smoke) {
            if (frame==(themeSmoke?8:2) && !gpu.bmp(paths[0].c_str())) { rc=2; break; }
            if (frame==(layerSmoke?4:componentSmoke?19:sliderSmoke?14:29)) {
                if(desktopSmoke && (!gpu.composed || !gpu.componentGlass.Painted(caesarui::GlassBackdrop::Desktop))) {rc=18;break;}
                if(materialSmoke) {
                    using caesarui::GlassBackdrop;
                    const auto n=gpu.componentGlass.Painted(GlassBackdrop::Content)+
                                 gpu.componentGlass.Painted(GlassBackdrop::Wallpaper);
                    if((ui.themeIndex==3||(ui.lab.material==3&&!ui.lab.part))?n!=0:n<2){rc=19;break;}
                    if((materialScene&16)&&!ui.chrome.modal){rc=20;break;}
                }
                if(componentSmoke) {
                    using caesarui::GlassBackdrop;
                    const auto c=gpu.componentGlass.Painted(GlassBackdrop::Content);
                    const auto w=gpu.componentGlass.Painted(GlassBackdrop::Wallpaper);
                    const bool valid=(componentFlags&4)?c==0&&w==0:
                        (componentFlags&1)?c>=2:c>=1&&w>=1;
                    if(!valid || ((componentFlags&1)&&!ui.preferencesVisible)){rc=15;break;}
                }
                if (!gpu.bmp(paths[1].c_str(),desktopSmoke)) rc=3;
                if(desktopSmoke && FAILED(gpu.swap->Present(1,0)))rc=4;
                if(!rc && !layerRegions.empty()){
                    std::ofstream out{std::filesystem::path(layerRegions)};
                    const auto& pass=ui.glassFixture.frame;
                    for(size_t i=0;i<pass.count;++i){
                        const auto& l=pass.lenses[i];
                        out << int(std::ceil(l.x)) << ' ' << int(std::ceil(l.y)) << ' '
                            << int(std::floor(l.x+l.w)) << ' ' << int(std::floor(l.y+l.h)) << '\n';
                    }
                    if(!out) rc=14;
                }
                break;
            }
        } else if (FAILED(gpu.swap->Present(1,0))) { rc=4; break; }
    }
    activeUi=nullptr;
    ImGui_ImplDX11_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext();
    if (IsWindow(hwnd)) DestroyWindow(hwnd);
    return rc;
}
