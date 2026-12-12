// Drive the actual desktop layout through public ImGui events. No window,
// graphics device, saved preferences, real file dialogs or clipboard writes.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "gallery.hpp"
#include <cstdio>
#include <cstdlib>
#ifdef _MSC_VER
#include <crtdbg.h>
#endif

static void check(bool ok, const char* what) {
    if(!ok) {
        std::fprintf(stderr,"Frame %d failed: %s\n",ImGui::GetFrameCount(),what);
        std::exit(1);
    }
}

int main() {
#ifdef _MSC_VER
    _CrtSetReportMode(_CRT_ASSERT,_CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT,_CRTDBG_FILE_STDERR);
    _set_error_mode(_OUT_TO_STDERR);
#endif
    using namespace caesar_gallery;
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    io.BackendFlags|=ImGuiBackendFlags_RendererHasVtxOffset;
    io.ConfigInputTrickleEventQueue=false;
    io.DisplaySize={1280,790};
    io.DeltaTime=1.f/60;
    Gallery ui;
    language=Language::English;
    ui.font_at_dpi(1);
    check(io.Fonts->Build(),"atlas");
    const auto frame=[&] {
        ImGui::NewFrame();
        ui.frame();
        ImGui::Render();
        const auto* data=ImGui::GetDrawData();
        check(data->TotalVtxCount>0,"empty view");
        for(const auto* dl:data->CmdLists)
            for(const auto& v:dl->VtxBuffer)
                check(std::isfinite(v.pos.x) && std::isfinite(v.pos.y),"nonfinite geometry");
    };
    auto click=[&](float x,float y){
        io.AddMousePosEvent(x,y);frame();
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();frame();
    };
    frame();frame();
    check(ui.surfaces.lenses.size()>=2,"overview sends scene and button lenses");
    click(415,285);
    check(ui.page==Material,"material link");
    click(1245,39);
    check(ui.inspector && ui.scene.w<800,"inspector reflow");
    click(1245,39);
    click(1200,39);
    check(ui.is_light(),"appearance toggle");
    check(ui.backdrop_mode()>0.f && ui.backdrop_mode()<1.f,"theme starts in between dark and light");
    for(int n=0;n<30;++n) frame();
    check(ui.backdrop_mode()==1.f,"theme settles");
    click(182,39);
    check(!ui.side && ui.sideReveal>0.f && ui.sideReveal<1.f,"sidebar closes gradually");
    for(int n=0;n<30;++n) frame();
    check(ui.sideReveal==0.f,"sidebar fully closes");
    click(174,39);
    check(ui.side && ui.sideReveal>0.f && ui.sideReveal<1.f,"sidebar opens gradually");
    for(int n=0;n<30;++n) frame();
    check(ui.sideReveal==1.f,"sidebar fully opens");
    ui.reduced=true; ui.themeIndex=1; ui.side=false;
    frame();
    check(ui.backdrop_mode()==0.f && ui.sideReveal==0.f,"reduced motion snaps");
    ui.reduced=false; ui.side=true;
    for(int n=0;n<30;++n) frame();
    io.AddKeyEvent(ImGuiMod_Ctrl,true);io.AddKeyEvent(ImGuiKey_K,true);frame();
    io.AddKeyEvent(ImGuiKey_K,false);io.AddKeyEvent(ImGuiMod_Ctrl,false);frame();frame();
    io.AddInputCharactersUTF8("date reel");frame();
    check(ui.query=="date reel","Ctrl+K global search");
    io.AddKeyEvent(ImGuiKey_Enter,true);frame();
    io.AddKeyEvent(ImGuiKey_Enter,false);frame();
    check(ui.query.empty() && ui.page==Inputs,"search result activation");

    for(int k=0;k<3;++k){
        ui.themeIndex=k==0?1:k==1?0:3;
        ui.densityIndex=k;
        language=k==1?Language::English:Language::Chinese;
        io.DisplaySize=k==1?ImVec2{700,540}:ImVec2{1280,790};
        ui.inspector=k==2;
        for (int sub=0;sub<10;++sub) {
            if (sub<7) { data_detail::view=sub; ui.select_preview_page(Data); frame(); frame(); }
            data_detail::chartView=sub;
            ui.select_preview_page(Charts); frame(); frame();
        }
        data_detail::view=data_detail::chartView=0;
        for(int i=0;i<PageCount;++i) {
            ui.select_preview_page(i);
            frame();frame();frame();
            if(k==2) check(ui.surfaces.lenses.empty(),"contrast sent a lens");
        }
    }
    ui.inspector=false;
    ui.themeIndex=1;
    ui.optics=false;
    ui.page=Overview;
    frame();
    check(ui.surfaces.lenses.empty(),"portable fallback");
    ImGui::DestroyContext();
    std::puts("Gallery integration checks passed.");
}
