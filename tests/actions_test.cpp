#include <caesarui/actions.hpp>
#include <caesarui/design.hpp>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
void require(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr,"actions: %s (frame %d)\n",message,ImGui::GetFrameCount());
        std::exit(EXIT_FAILURE);
    }
}
}

int main() {
    using namespace caesarui;
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigInputTrickleEventQueue = false;
    io.DisplaySize = {720,540};
    io.DeltaTime = 1.f/60;
    require(io.Fonts->Build(),"font atlas");

    Design design;
    design.Apply();
    ActionState state = ActionState::Idle;
    int runs = 0, actions = 0, last = -1;
    bool blocked = false;
    const char* names[] = {"Copy","Cut","Paste","Share"};
    bool disabled[] = {false,true,false,false};
    ImVec2 start, arrow, items[4], vertical[4];
    float initialWidth = 0;
    auto frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Actions",nullptr,ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);
        if (ActionButton("Send###async",state,{.busyLabel="Sending",.successLabel="Sent",
                                               .failedLabel="Try again",.disabled=blocked})) ++runs;
        const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        start = {a.x+20,(a.y+b.y)*.5f};
        arrow = {b.x-16,start.y};
        if (initialWidth == 0) initialWidth = b.x-a.x;
        require(b.x-a.x == initialWidth,"action changed layout width");
        for (bool stacked : {false,true}) {
            int result = ButtonGroup(stacked ? "##column" : "##row",names,4,
                                     {.width=stacked?120.f:360.f,.vertical=stacked,.disabled=disabled});
            if (result != -1) { ++actions; last = result; }
            const auto lo = ImGui::GetItemRectMin(), hi = ImGui::GetItemRectMax();
            for (int i=0;i<4;++i) {
                const float t = (i+.5f)/4;
                if (stacked) vertical[i] = {(lo.x+hi.x)*.5f,lo.y+(hi.y-lo.y)*t};
                else items[i] = {lo.x+(hi.x-lo.x)*t,(lo.y+hi.y)*.5f};
            }
        }
        require(ButtonGroup("##null",nullptr,0) == -1,"invalid group activated");
        ImGui::End();
        ImGui::Render();
        const auto* data = ImGui::GetDrawData();
        require(data->TotalVtxCount > 0,"no geometry");
        for (auto* list : data->CmdLists) {
            for (const auto& v : list->VtxBuffer)
                require(std::isfinite(v.pos.x) && std::isfinite(v.pos.y),"non-finite draw coordinates");
            for (auto i : list->IdxBuffer) require(i < list->VtxBuffer.Size,"invalid mesh index");
        }
    };
    auto press = [&](ImVec2 a, ImVec2 b) {
        io.AddMousePosEvent(a.x,a.y); frame();
        io.AddMouseButtonEvent(0,true); frame();
        io.AddMousePosEvent(b.x,b.y); frame();
        io.AddMouseButtonEvent(0,false); frame();
    };
    auto click = [&](ImVec2 p) { press(p,p); };
    auto key = [&](ImGuiKey k) {
        io.AddKeyEvent(k,true); frame();
        io.AddKeyEvent(k,false); frame(); frame();
    };
    frame(); frame();
    click(arrow);
    require(runs == 1,"separate arrow activation");
    state = ActionState::Busy;
    for (int i=0;i<24;++i) frame();
    click(start);
    state = ActionState::Success;
    for (int i=0;i<30;++i) frame();
    click(arrow);
    require(runs == 1,"busy or completed action ran again");
    state = ActionState::Failed;
    click(start);
    require(runs == 2,"failed action cannot retry");
    blocked = true; click(arrow);
    require(runs == 2,"disabled action fired");

    click(items[1]);
    press(items[0],items[2]);
    require(actions == 0,"disabled item or cross-cell release fired");
    click(items[0]);
    require(actions == 1 && last == 0,"first toolbar item");
    key(ImGuiKey_RightArrow); key(ImGuiKey_Space);
    require(actions == 2 && last == 2,"right arrow must skip disabled item");
    key(ImGuiKey_End); key(ImGuiKey_Enter);
    require(actions == 3 && last == 3,"End activation");
    key(ImGuiKey_RightArrow); key(ImGuiKey_Enter);
    require(actions == 4 && last == 0,"wrap to first item");
    click(vertical[3]); key(ImGuiKey_UpArrow); key(ImGuiKey_Space);
    require(actions == 6 && last == 2,"vertical navigation");
    key(ImGuiKey_Home); key(ImGuiKey_Enter);
    require(actions == 7 && last == 0,"Home activation");

    for (auto& flag : disabled) flag = true;
    design.mode = ThemeMode::HighContrast;
    design.Apply();
    state = ActionState::Idle;
    frame(); click(items[0]); click(vertical[2]); key(ImGuiKey_Space);
    require(actions == 7,"all-disabled group fired");
    ImGui::DestroyContext();
    std::puts("CaesarUI action state and toolbar interactions OK");
}
