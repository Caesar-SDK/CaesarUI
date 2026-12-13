#include <caesarui/date_reel.hpp>
#include <caesarui/design.hpp>
#include <cstdio>
#include <cstdlib>

namespace {
void MarkLens(const ImDrawList*,const ImDrawCmd*) {}
void require(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr,"date reel: %s (frame %d)\n",message,ImGui::GetFrameCount());
        std::exit(EXIT_FAILURE);
    }
}
}

int main() {
    using namespace caesarui;
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.DisplaySize = {760,480};
    io.IniFilename = nullptr;
    io.DeltaTime = 1.f/60.f;
    io.ConfigInputTrickleEventQueue = false;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    require(io.Fonts->Build(),"font atlas");
    Design design;
    design.Apply();
    DateTime value{2000,2,29,23,55};
    DateReelOptions options{.width=450,.chinese=true,.minuteStep=5};
    bool disabled = false;
    ImVec2 a{},b{};
    float scroll = 0;
    int edits = 0;
    GlassRequest lens{};
    bool captured=false;
    int beforeLens=0, afterLens=0;
    GlassSurfaces optical{[](void* context,ImDrawList* dl,const GlassRequest& r){
        if(r.part==SurfacePart::Selection){
            *static_cast<GlassRequest*>(context)=r;
            dl->AddCallback(&MarkLens,nullptr);
        }
        return true;
    },&lens};
    auto frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Calendar",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize);
        scroll = ImGui::GetScrollY();
        ImGui::BeginDisabled(disabled);
        lens={};
        {MaterialScope material(optical,SurfaceStyle::Liquid());
         if(DateReel("schedule",value,options))++edits;}
        captured=lens.part==SurfacePart::Selection;
        ImGui::EndDisabled();
        a = ImGui::GetItemRectMin();
        b = ImGui::GetItemRectMax();
        ImGui::Dummy({20,1200}); // the parent must not scroll over a wheel
        ImGui::End();
        ImGui::Render();
        const auto* data = ImGui::GetDrawData();
        require(data->TotalVtxCount>0,"draw list");
        beforeLens=afterLens=0;
        bool passedLens=false;
        for(const auto* draw:data->CmdLists) for(const auto& cmd:draw->CmdBuffer){
            if(cmd.UserCallback==&MarkLens)passedLens=true;
            else (passedLens?afterLens:beforeLens)+=int(cmd.ElemCount);
        }
        for (const auto* dl : data->CmdLists) for (const auto& v : dl->VtxBuffer)
            require(std::isfinite(v.pos.x) && std::isfinite(v.pos.y),"non-finite geometry");
    };
    auto wait = [&](int n) { while (n-->0) frame(); };
    auto move = [&](float fraction, float offset) {
        io.AddMousePosEvent(a.x+(b.x-a.x)*fraction, (a.y+b.y)*.5f + offset);
        frame();
    };
    auto click = [&](float fraction, float offset) {
        move(fraction,offset);
        io.AddMouseButtonEvent(0,true); frame();
        io.AddMouseButtonEvent(0,false); wait(3);
    };
    auto key = [&](ImGuiKey code) {
        io.AddKeyEvent(code,true); frame();
        io.AddKeyEvent(code,false); wait(2);
    };
    wait(4);
    require(edits==0 && value.day==29,"Gregorian leap century");
    require(captured && lens.coating.w==0.f && lens.surface.frost==0.f,"default zero tint and clear center");
    const auto resting=lens.surface;
    const int restingIndices=beforeLens, restingForeground=afterLens;
    require(afterLens>0,"resting lens stays behind the digits");
    move(.37f,0);
    require(lens.surface.press==0.f && lens.surface.hover==0.f && lens.pointerBend==0.f,
            "hovering must not change the optics");
    io.AddMouseButtonEvent(0,true);wait(10);
    require(lens.surface.max.x-lens.surface.min.x>resting.max.x-resting.min.x &&
            lens.surface.max.y-lens.surface.min.y>(resting.max.y-resting.min.y)*1.40f,
            "press expands the entire selection lens");
    require(beforeLens>restingIndices && afterLens<restingForeground &&
            lens.backdrop==GlassBackdrop::Content && lens.edgeOnly,
            "pressed rim samples the painted digits without repainting the centre");
    const auto effective=[](const ice_glass::Surface& s){
        return std::min(std::abs(s.bend),.4f*(s.max.y-s.min.y))*(1.f-.20f*s.press);
    };
    require(effective(lens.surface)>effective(resting)*1.18f && lens.coating.w==0.f && lens.surface.frost==0.f,
            "press strengthens only bezel effects");
    io.AddMouseButtonEvent(0,false);wait(12);
    require(edits==0,"center tap does not change date");
    click(.12f,30);
    require(edits==1 && value.year==2001 && value.day==28,"click year clamps leap day");
    key(ImGuiKey_Home);
    require(value.year==1900,"bounded year home");
    key(ImGuiKey_UpArrow);
    require(value.year==1900,"year cannot wrap");
    key(ImGuiKey_End);
    require(value.year==2100,"bounded year end");
    value.day = 29; frame();
    require(value.day==28,"Gregorian non-leap century");
    move(.37f,0); wait(3);
    io.AddMouseWheelEvent(0,-1.f); wait(4);
    require(value.month==3 && scroll==0,"isolated wheel scrolling");
    click(.91f,30);
    require(value.minute==0 && value.hour==23,"minute step and wrap");
    key(ImGuiKey_UpArrow);
    require(value.minute==55,"minute keyboard");
    options.mode = DateReelMode::Date;
    options.chinese = false;
    value = {2024,1,31,13,17}; frame();
    click(.17f,30);
    require(value==DateTime{2024,2,29,13,17},"date-only fields and English order");
    disabled = true;
    click(.17f,-30);
    require(value.month==2,"disabled date mutated");
    disabled = false;
    options.mode = DateReelMode::Time;
    options.minuteStep = 15;
    frame();
    require(value==DateTime{2024,2,29,13,15},"time-only quantisation");
    move(.25f,0);
    const int start = edits;
    const float row=(b.y-a.y)*36.f/178.f;
    io.AddMouseButtonEvent(0,true); frame();
    move(.25f,-.46f*row); move(.25f,-.93f*row); move(.25f,-1.39f*row);
    require(edits==start,"drag committed early");
    io.AddMouseButtonEvent(0,false); frame();
    require(value.hour==14 && edits==start+1,"flick commits exactly the displayed notch on release");
    wait(40);
    require(value.hour==14 && edits==start+1,"no coasting or second commit");
    value.hour=13;frame();
    const int baseEdits=edits;
    move(.25f,0);
    io.AddMouseButtonEvent(0,true); frame();
    move(.25f,-.64f*row); move(.25f,-.50f*row);    // Cross into +1 and then hover at the midpoint.
    io.AddMouseButtonEvent(0,false);frame();
    require(value.hour==14 && edits==baseEdits+1,"detent hysteresis keeps the selected notch");
    value.hour=13;frame();move(.25f,0);
    io.AddMouseButtonEvent(0,true);frame();move(.25f,-1.3f*row);
    io.AddMousePosEvent(-FLT_MAX,-FLT_MAX);io.AddMouseButtonEvent(0,false);frame();wait(6);
    require(value.hour==13 && edits==baseEdits+1,"cancelled touch does not select the previewed row");
    move(.25f,0);io.AddMouseButtonEvent(0,true);frame();
    move(.78f,3.2f*row); // under the reel and horizontally outside the pressed column
    require(value.hour==13 && edits==baseEdits+1,"outside reel drag only previews");
    require(lens.surface.press>0.f,"outside reel retains capture");
    io.AddMouseButtonEvent(0,false);frame();
    require(value.hour==10 && value.minute==15 && edits==baseEdits+2,
            "outside reel release commits only the original column");
    options.selectionTint=.005f;frame();
    require(lens.coating.w==.005f,"explicit tint below 1% remains available");
    options.selectionTint=.3f;frame();
    require(lens.coating.w==.3f,"explicit component tint is configurable");
    options.reducedMotion = true;
    value.hour = 13; frame();
    move(.25f,0);
    io.AddMouseButtonEvent(0,true); frame();
    move(.25f,-.46f*row); move(.25f,-.93f*row); move(.25f,-1.39f*row);
    io.AddMouseButtonEvent(0,false); wait(4);
    require(value.hour==14,"reduced motion keeps the same detent and skips animation");
    ImGui::DestroyContext();
    std::puts("CaesarUI date reel OK");
}
