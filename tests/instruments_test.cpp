#include <caesarui/design.hpp>
#include <caesarui/instruments.hpp>
#include <cstdio>
#include <cstdlib>

namespace {
void require(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "instruments: %s (frame %d)\n",message,ImGui::GetFrameCount());
        std::exit(EXIT_FAILURE);
    }
}
struct Rect {
    ImVec2 a,b;
    ImVec2 at(float t) const { return {a.x+(b.x-a.x)*t,(a.y+b.y)*.5f}; }
    ImVec2 start() const { return {a.x+(b.y-a.y)*.5f,(a.y+b.y)*.5f}; }
    ImVec2 end() const { return {b.x-(b.y-a.y)*.5f,(a.y+b.y)*.5f}; }
};
Rect item() { return {ImGui::GetItemRectMin(),ImGui::GetItemRectMax()}; }
}

int main() {
    using namespace caesarui;
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800,660};
    io.DeltaTime = 1.f/60.f;
    io.ConfigInputTrickleEventQueue = false;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    require(io.Fonts->Build(),"font atlas");
    Design design;
    design.Apply();
    const char* labels[] = {"One", "Two", "Three"};
    int current = 0, choice = 0, submissions = 0, edits = 0;
    bool locked = false, disabled = false, focusConfirm = false;
    float value = 10, degenerate = 0;
    Rect segments{}, select{}, slider{}, confirm{};
    auto frame = [&]() {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Controls",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize);
        ImGui::BeginDisabled(disabled);
        if (Segmented("tabs",current,labels,3,300)) ++edits;
        segments = item();
        Slider("range",value,-20,40,300);
        slider = item();
        if (focusConfirm) { ImGui::SetKeyboardFocusHere(); ImGui::SetNavCursorVisible(true); }
        if (SlideToConfirm(locked ? "Sent###send" : "Slide###send",locked,300)) ++submissions;
        confirm = item();
        Select("choices",choice,labels,3,300);
        select = item();
        require(!Slider("fixed",degenerate,0,0,300),"invalid range edited");
        ImGui::EndDisabled();
        ImGui::End();
        ImGui::Render();
        auto* data = ImGui::GetDrawData();
        require(data->TotalVtxCount>0,"empty draw list");
        for (auto* dl : data->CmdLists) for (const auto& v : dl->VtxBuffer)
            require(std::isfinite(v.pos.x) && std::isfinite(v.pos.y),"non-finite geometry");
    };
    auto wait = [&](int n) { while (n-->0) frame(); };
    auto move = [&](ImVec2 p) { io.AddMousePosEvent(p.x,p.y); frame(); };
    auto down = [&](ImVec2 p) { move(p); io.AddMouseButtonEvent(0,true); frame(); };
    auto up = [&]() { io.AddMouseButtonEvent(0,false); frame(); };
    auto click = [&](ImVec2 p) { down(p); up(); };
    auto key = [&](ImGuiKey code, int frames=1) {
        io.AddKeyEvent(code,true); wait(frames);
        io.AddKeyEvent(code,false); wait(2);
    };
    wait(3);
    click(segments.at(.84f));
    require(current==2 && edits==1,"segment click");
    down(segments.at(.84f)); move(segments.at(.15f));
    require(current==2,"drag committed before release");
    up(); wait(2);
    require(current==0 && edits==2,"segment drag");
    key(ImGuiKey_RightArrow);
    require(current==1,"segment arrow navigation");
    key(ImGuiKey_End);
    require(current==2,"segment end key");
    const auto below=[&](float t) { return ImVec2{segments.at(t).x,segments.b.y+48}; };
    const int beforeOutside=edits;
    down(segments.at(.84f)); move(below(.84f)); move(below(.15f));
    require(current==2 && edits==beforeOutside,"off-bar drag only previews before release");
    up(); wait(3);
    require(current==0 && edits==beforeOutside+1,"release below commits to projected segment once");
    down(below(.15f)); move(segments.at(.84f)); up();
    require(current==0,"drag starting outside must not steal the pointer");
    down(segments.at(.15f)); move(below(.84f));
    io.AddMousePosEvent(-FLT_MAX,-FLT_MAX); up();
    require(current==0 && edits==beforeOutside+1,"cancelled drag must not commit");
    click(segments.at(.84f));
    click(slider.at(.8f)); wait(2);
    require(value>25 && value<34,"slider click");
    key(ImGuiKey_Home);
    require(value==-20,"slider home");
    key(ImGuiKey_PageUp);
    require(std::abs(value+14)<.001f,"slider page step");
    down(slider.at(.15f)); move(slider.at(1.4f)); up();
    require(value==40,"slider endpoint");
    click(confirm.end());
    down(confirm.start()); move(confirm.at(.6f)); up(); wait(20);
    require(submissions==0,"accidental confirmation");
    down(confirm.start()); move(confirm.end()); wait(6);
    require(submissions==1,"held at end must fire exactly once");
    up(); locked = true; wait(2);
    down(confirm.start()); move(confirm.end()); up();
    require(submissions==1,"locked confirmation fired");
    locked = false; wait(15);
    down(confirm.start()); move(confirm.at(.86f)); up();
    require(submissions==2,"late release threshold");
    focusConfirm = true; frame(); focusConfirm = false; wait(3);
    key(ImGuiKey_Space,8);
    require(submissions==2,"keyboard tap must cancel");
    key(ImGuiKey_Enter,60);
    require(submissions==3,"keyboard dwell");
    click(select.at(.5f)); wait(20);
    key(ImGuiKey_Escape);
    require(choice==0,"popup cancellation");
    click(select.at(.5f)); wait(20);
    click({select.at(.5f).x,select.b.y+14.f*io.Fonts->Fonts[0]->FontSize/16.f+2.5f*(select.b.y-select.a.y)});
    require(choice==2,"popup pointer selection");
    disabled = true;
    click(segments.at(.16f)); click(slider.at(.3f));
    down(confirm.start()); move(confirm.end()); up();
    require(current==2 && value==40 && submissions==3,"disabled controls mutated");
    disabled = false;
    design.mode = ThemeMode::HighContrast;
    design.Apply(); wait(2);
    click(segments.at(.5f));
    require(current==1,"high contrast interaction");
    ImGui::DestroyContext();
    std::puts("CaesarUI instrument interactions OK");
}
