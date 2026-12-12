#include <caesarui/caesarui.hpp>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace {
void require(bool pass,const char* message) {
    if (!pass) {
        std::fprintf(stderr,"patterns: %s at frame %d\n",message,ImGui::GetFrameCount());
        std::exit(EXIT_FAILURE);
    }
}
ImVec2 center() {
    const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    return {(a.x+b.x)*.5f,(a.y+b.y)*.5f};
}
}

int main() {
    using namespace caesarui;
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigInputTrickleEventQueue = false;
    io.DisplaySize = {820,640};
    io.DeltaTime = 1.f/60;
    require(io.Fonts->Build(),"font atlas");

    ResponsiveGrid grid(442,140,5,10);
    require(grid.columns == 3 && grid.cellWidth == 140,"grid fit");
    require(grid.Height(0,80) == 0 && grid.Height(4,80) == 170,"partial final row");
    const auto p = grid.Position({8,16},4,80);
    require(p.x == 158 && p.y == 106,"row and column offsets");
    ResponsiveGrid collapsed(-10,0,0,-4);
    require(collapsed.columns == 1 && collapsed.cellWidth >= 1 && collapsed.gap == 0,"narrow grid bounds");

    Design design;
    design.Apply();
    ToastQueue notices;
    bool selected = false, locked = false, open = false, focus = false;
    int value = 4, low = 0, high = 9, step = 2;
    int chipEdits = 0, changes = 0, opened = 0;
    float height = 0, firstWidth = 0, scale = 0;
    ImVec2 chip, disabled, minus, plus, header, picker;
    ImVec2 menuButton, bookmarkItem, moreItem, nestedItem;
    bool bookmark=false, menuRequested=false, submenuOpen=false;
    int menuEdits=0, nestedEdits=0;
    std::string filter;
    int city=0,cityEdits=0;
    const char* cities[]={"London","New Delhi","New York","Tokyo","Paris","Seoul","Sydney"};
    const float nan = std::numeric_limits<float>::quiet_NaN();
    auto frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Patterns",nullptr,ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);
        scale = ImGui::GetFontSize()/16.f;
        if (Chip("Filter##enabled",selected)) ++chipEdits;
        chip = center();
        const float width = ImGui::GetItemRectSize().x;
        if (!firstWidth) firstWidth = width;
        require(width == firstWidth,"chip label shifts on toggle");
        ImGui::SameLine();
        require(!Chip("Filter##locked",locked,true),"disabled chip event");
        disabled = center();
        if (Stepper("##value",value,low,high,step,200)) ++changes;
        minus = {ImGui::GetItemRectMin().x+ImGui::GetFrameHeight()*.5f,center().y};
        plus = {ImGui::GetItemRectMax().x-ImGui::GetFrameHeight()*.5f,center().y};
        require(!Stepper("##backwards",value,5,4),"inverted stepper range accepted");
        require(!Stepper("##zero",value,0,9,0),"zero step accepted");
        if (focus) {
            ImGui::SetNavCursorVisible(true);
            ImGui::SetKeyboardFocusHere();
        }
        if (Accordion("Settings",open,"A long message wrapping onto multiple lines. "
                      "Clicking the body should not toggle the disclosure.",220)) ++opened;
        const auto a = ImGui::GetItemRectMin();
        height = ImGui::GetItemRectSize().y;
        header = {a.x+40,a.y+12};
        for (float f : {-.1f,0.f,.5f,1.f,2.f,nan}) {
            CircularProgress(f,28);
            ImGui::SameLine();
        }
        ImGui::NewLine();
        picker=ImGui::GetCursorScreenPos();
        picker.x+=35;picker.y+=10;
        if(SearchableSelect("searchable",city,filter,cities,IM_ARRAYSIZE(cities),{.width=250,.visibleRows=3}))
            ++cityEdits;
        if(Button("Menu test")) ImGui::OpenPopup("actions");
        menuButton=center();
        menuRequested=ImGui::IsPopupOpen("actions");
        submenuOpen=false;
        if(BeginMenuPopover("actions",2,215)) {
            require(ImGui::GetWindowHeight()<=2*ImGui::GetTextLineHeight()+33*scale,
                    "menu height should fit two rows");
            if(PopoverMenuItem("Bookmark",nullptr,&bookmark)) ++menuEdits;
            bookmarkItem=center();
            submenuOpen=BeginPopoverMenu("More");
            moreItem=center();
            if(submenuOpen) {
                require(ImGui::GetWindowHeight()<=ImGui::GetTextLineHeight()+24*scale,
                        "one-row submenu keeps natural height");
                if(PopoverMenuItem("Copy title")) ++nestedEdits;
                nestedItem=center();
                ImGui::EndMenu();
            }
            EndPopover();
        }
        ImGui::End();
        notices.Draw("events");
        ImGui::Render();
        for (auto* list : ImGui::GetDrawData()->CmdLists)
            for (const auto& v : list->VtxBuffer)
                require(std::isfinite(v.pos.x) && std::isfinite(v.pos.y),"non-finite geometry");
    };
    auto run = [&](int frames) { for (int i=0;i<frames;++i) frame(); };
    auto click = [&](ImVec2 at) {
        io.AddMousePosEvent(at.x,at.y); frame();
        io.AddMouseButtonEvent(0,true); frame();
        io.AddMouseButtonEvent(0,false); frame();
    };
    auto key = [&](ImGuiKey k) {
        io.AddKeyEvent(k,true); frame();
        io.AddKeyEvent(k,false); frame();
        frame();
    };

    run(2);
    click(chip); click(disabled);
    require(selected && !locked && chipEdits == 1,"chip isolation");
    click(chip);
    require(!selected && chipEdits == 2,"chip deselection");
    click(minus); click(minus); click(minus);
    require(value == 0 && changes == 2,"lower stepper bound");
    for (int n=0;n<6;++n) click(plus);
    require(value == 9 && changes == 7,"non-divisible upper bound");
    low = INT_MIN; high = INT_MAX; step = INT_MAX;
    click(plus);
    require(value == INT_MAX,"integer overflow at upper bound");
    value = -20; click(minus);
    require(value == INT_MIN,"integer overflow at lower bound");

    const float closed = height;
    click(header); run(2);
    const float partial = height;
    require(open && height > closed,"opening spring");
    click(header); run(50);
    require(!open && height == closed && opened == 2,"mid-flight reversal");
    focus = true; frame(); focus = false; frame(); key(ImGuiKey_Space); run(50);
    require(open && height > partial && opened == 3,"keyboard disclosure and wrapped layout");
    click({header.x,header.y+closed+8});
    require(open && opened == 3,"details should not toggle the header");
    design.reducedMotion = true;
    design.Apply();
    click(header);
    require(!open && height == closed,"reduced motion must snap immediately");
    click(picker);run(3);
    io.AddInputCharactersUTF8("nEw");run(2);
    require(filter=="nEw" && city==0,"search field autofocus");
    key(ImGuiKey_DownArrow);
    key(ImGuiKey_Enter);
    require(city==2 && cityEdits==1,"filtered selection must use the original index");
    click(picker);run(3);
    require(filter.empty(),"reopening resets the filter");
    io.AddInputCharactersUTF8("xyz");run(2);
    key(ImGuiKey_Enter);
    require(city==2 && cityEdits==1,"empty results must not emit changes");
    click({600,450});run(2);

    click(menuButton); run(3);
    require(menuRequested && moreItem.y>bookmarkItem.y+ImGui::GetFontSize(),"menu rows separated");
    click(bookmarkItem); run(2);
    require(bookmark && menuEdits==1 && !menuRequested,"native menu click toggles and closes");
    click(menuButton); run(3);
    click(moreItem);run(8);
    require(submenuOpen,"nested menu opens");
    click(nestedItem);run(2);
    require(nestedEdits==1 && !menuRequested,"nested item triggers and closes the menu chain");

    notices.Push(nullptr);
    notices.Push("");
    notices.Push("Invalid",Severity::Warning,nan);
    notices.Push("Expired",Severity::Warning,0);
    require(notices.Count() == 0,"invalid notices");
    notices.Push("Oldest",Severity::Info,12);
    notices.Push("Middle",Severity::Warning,10);
    notices.Push("Newest",Severity::Success,8);
    run(3);
    const ImVec2 toast{io.DisplaySize.x-130*scale,io.DisplaySize.y-50*scale};
    click(toast);
    require(notices.Count() == 2,"dismiss only clicked notice");
    notices.Push("Replacement",Severity::Info,6);
    require(notices.Count() == 3,"new notice evicted a live item despite a free slot");
    notices.Push("Another",Severity::Error,6);
    require(notices.Count() == 3,"bounded toast capacity");
    notices.Clear(); frame();
    require(notices.Count() == 0,"clear queue");
    notices.Push("Hover to pause",Severity::Success,.2f);
    run(25);
    require(notices.Count() == 1,"hover should pause expiry");
    io.AddMousePosEvent(10,10); run(20);
    require(notices.Count() == 0,"expiry after leaving");
    notices.Push("Narrow window",Severity::Info,.1f);
    io.DisplaySize.x = 60;
    run(10);
    require(notices.Count() == 0,"undisplayable notices should still expire");
    ImGui::DestroyContext();
    std::puts("CaesarUI patterns, controls and notification queue OK");
}
