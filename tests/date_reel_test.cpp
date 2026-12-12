#include <caesarui/date_reel.hpp>
#include <caesarui/design.hpp>
#include <cstdio>
#include <cstdlib>

namespace {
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
    auto frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Calendar",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize);
        scroll = ImGui::GetScrollY();
        ImGui::BeginDisabled(disabled);
        if (DateReel("schedule",value,options)) ++edits;
        ImGui::EndDisabled();
        a = ImGui::GetItemRectMin();
        b = ImGui::GetItemRectMax();
        ImGui::Dummy({20,1200}); // the parent must not scroll over a wheel
        ImGui::End();
        ImGui::Render();
        const auto* data = ImGui::GetDrawData();
        require(data->TotalVtxCount>0,"draw list");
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
    io.AddMouseButtonEvent(0,true); frame();
    move(.25f,-15); move(.25f,-33); move(.25f,-51);
    require(edits==start,"drag committed early");
    io.AddMouseButtonEvent(0,false); wait(40);
    require(value.hour>15 && edits==start+1,"flick coasts and commits once");
    options.reducedMotion = true;
    value.hour = 13; frame();
    move(.25f,0);
    io.AddMouseButtonEvent(0,true); frame();
    move(.25f,-15); move(.25f,-33); move(.25f,-51);
    io.AddMouseButtonEvent(0,false); wait(4);
    require(value.hour==15,"reduced motion skips coasting");
    ImGui::DestroyContext();
    std::puts("CaesarUI date reel OK");
}
