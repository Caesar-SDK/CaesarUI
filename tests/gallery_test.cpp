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
    struct Capture {int content=0,wall=0;};
    Capture capture;
    const auto submit=[](void* ctx,ImDrawList*,const caesarui::GlassRequest& r){
        auto& c=*static_cast<Capture*>(ctx);
        if(r.backdrop==caesarui::GlassBackdrop::Content)++c.content;else ++c.wall;
        return true;
    };
    ui.componentGlass={submit,&capture};
    frame();capture={};frame();
    check(capture.wall>=2&&capture.content>=10,"overview uses shared material for panorama, cards and controls");
    ui.componentGlass={};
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

    ui.reduced=true;
    ui.select_preview_page(Material);
    // No compositor is bound in this headless test, so the lab also
    // displays the one-line fallback notice above the samples.
    ui.lab.setView(1);frame();frame();
    check(!ui.lab.app.frosted.frost && !ui.lab.local.frosted.frost,"inspection leaves both tables sparse");
    click(930,592);
    check(ui.lab.app.frosted.frost.has_value(),"app frost slider");
    click(1190,185);
    check(ui.lab.target==1,"switch to component overrides");
    click(784,592);
    check(ui.lab.local.frosted.frost.has_value(),"right component slider");
    const auto localValue=ui.lab.local.frosted.frost;
    click(1055,185);click(863,592);
    check(ui.lab.app.frosted.frost!=localValue&&
          caesarui::Resolve(ui.lab.style(1),&ui.lab.app).frost==*localValue,"local value survives global edit");
    click(1190,185);click(982,561);
    check(!ui.lab.local.frosted.frost&&caesarui::Resolve(ui.lab.style(1),&ui.lab.app).frost==*ui.lab.app.frosted.frost,
          "reset field restores live inheritance");
    ui.lab={};
    ui.select_preview_page(GlassRegression);
    ui.glassFixture.callback=[](const ImDrawList*,const ImDrawCmd*){};
    frame();frame();
    check(ui.glassFixture.frame.count==5,"four glass examples, including the incoming lyric strip");
    for(const auto& lens:ui.glassFixture.frame.lenses){
        check(lens.tint==glass_regression::Fixture::frost&&lens.gloss==glass_regression::Fixture::gloss&&
              lens.opacity==glass_regression::Fixture::opacity,"all examples use the same material values");
    }
    const auto queued=[&]{
        for(const auto* dl:ImGui::GetDrawData()->CmdLists)
            for(const auto& cmd:dl->CmdBuffer) if(cmd.UserCallback==ui.glassFixture.callback)return true;
        return false;
    };
    check(queued(),"layered backdrop runs after the fixture backgrounds");
    ui.glassFixture.bypass=true;
    frame(); check(!queued(),"source comparison bypasses refraction");
    ui.glassFixture.bypass=false;
    ui.lab.follow=true;
    ui.lab.material=1;
    ui.lab.app.frosted.frost=.39f;
    ui.lab.local.frosted.refraction=0.f;
    frame();
    check(queued()&&ui.glassFixture.frame.count==5,"live material uses one content group");
    check(ui.glassFixture.frame.lenses[2].tint==.39f && ui.glassFixture.frame.lenses[2].bend==0.f &&
          ui.glassFixture.frame.coats[2].veil==.24f,"live reference inherits overridden frost and zero bend");
    ui.lab.material=3;
    frame();check(!queued(),"solid skips group snapshot");
    ui.lab.material=1;
    ui.themeIndex=3;
    frame(); check(!queued(),"high contrast uses a solid fallback");
    ui.reduced=false;
    ui.lab.copyMode=0;
    check(ui.lab.code().find("patch.frost = 0.39f")!=std::string::npos,"copy application settings");
    ui.lab.copyMode=1;
    check(ui.lab.code().find("patch.refraction = 0.0f")!=std::string::npos&&
          ui.lab.code().find("patch.frost")==std::string::npos,"copy explicit zero without promoting inherited fields");
    ui.lab.copyMode=2;
    check(ui.lab.code().find("patch.frost = 0.39f")!=std::string::npos,"copy resolved settings");
    ui.lab.material=3;
    check(ui.lab.code().find("frost")==std::string::npos&&ui.lab.code().find("Backdrop")==std::string::npos,
          "solid export is paint-only");
    ui.lab={};
    for(int k=0;k<3;++k){
        ui.themeIndex=k==0?1:k==1?0:3;
        ui.densityIndex=k;
        language=k==1?Language::English:Language::Chinese;
        io.DisplaySize=k==1?ImVec2{700,540}:ImVec2{1280,790};
        ui.inspector=k==2;
        ui.page=Material;
        for(int v=0;v<5;++v){
            ui.lab.setView(v);
            if(v==4)ui.lab.part=4;
            frame();frame();
            if(v==4)check(ui.lab.code().find("SurfacePart::Thumb")!=std::string::npos,"copy scoped thumb");
            if(v==3)check(ui.lab.code().find("GlassBackdrop::Desktop")!=std::string::npos,"desktop sample");
        }
        ui.lab={};
        for (int sub=0;sub<10;++sub) {
            if (sub<7) { data_detail::view=sub; ui.select_preview_page(Data); frame(); frame(); }
            data_detail::chartView=sub;
            ui.select_preview_page(Charts); frame(); frame();
        }
        data_detail::view=data_detail::chartView=0;
        capture={};ui.componentGlass={submit,&capture};
        for(int i=0;i<PageCount;++i) {
            ui.select_preview_page(i);
            frame();frame();frame();
            if(k==2) check(!capture.content&&!capture.wall,"contrast sent a lens");
        }
    }
    ui.inspector=false;
    ui.themeIndex=1;
    ui.optics=false;
    ui.page=Overview;
    ui.componentGlass={};capture={};frame();
    check(!capture.content&&!capture.wall,"portable fallback");
    ImGui::DestroyContext();
    std::puts("Gallery integration checks passed.");
}
