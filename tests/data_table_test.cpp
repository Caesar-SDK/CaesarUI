#include <caesarui/data_table.hpp>
#include <caesarui/design.hpp>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <numeric>

namespace {
void require(bool ok,const char* message) {
    if (!ok) {
        std::fprintf(stderr,"table: %s (frame %d)\n",message,ImGui::GetFrameCount());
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
    io.DisplaySize = {880,560};
    io.DeltaTime = 1.f/60;
    ImFontConfig font;
    font.SizePixels = 16;
    auto* regular = io.Fonts->AddFontDefault(&font);
    font.SizePixels = 32;
    auto* large = io.Fonts->AddFontDefault(&font);
    require(io.Fonts->Build(),"font atlas");
    io.FontDefault = regular;
    Design design;
    design.Apply();

    const DataColumn columns[] = {{"Name",2},{"Size",1,true},{"Status",1,false,false}};
    constexpr int total = 10000, offset = 100;
    std::vector<std::array<char,64>> names(total);
    std::vector<int> order(total);
    std::iota(order.begin(),order.end(),offset);
    for (int i=0;i<total;++i)
        std::snprintf(names[i].data(),names[i].size(),"Record %05d",i);
    int rows = total;
    TableState state;
    TableOptions options{.height=340,.minWidth=480,.editColumn=0};
    TableResult result;
    bool disabled = false, panRight = false;
    int selections = 0, edits = 0, activations = 0, sortEvents = 0, lastEdited = -1;
    int firstRow = 0, lastRow = 0;
    float rowHeight = 0, tableWidth = 0;
    ImVec2 centers[5][3]{}, headers[3]{};
    auto frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Table",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize);
        const auto spacing = ImGui::GetStyle().ItemSpacing;
        const auto padding = ImGui::GetStyle().CellPadding;
        const float header = ImGui::GetFrameHeight();
        int keys = 0, changes = 0;
        firstRow = total; lastRow = -1;
        const auto keyAt = [&](int row) {
            require(row >= 0 && row < rows,"clipper returned an invalid row");
            firstRow = (std::min)(row,firstRow);
            lastRow = (std::max)(row,lastRow);
            ++keys;
            return order[row];
        };
        const auto paint = [&](const TableCell& cell) {
            if (panRight) ImGui::SetScrollX(ImGui::GetScrollMaxX());
            require(cell.key == order[cell.row],"source key mismatch");
            require(cell.width > 0 && cell.height > 0 && std::isfinite(cell.origin.x) &&
                    std::isfinite(cell.origin.y),"invalid cell bounds");
            require(cell.right == (cell.column == 1),"column alignment");
            rowHeight = cell.height;
            const float x = cell.origin.x + cell.width*.5f;
            if (cell.row < 5) centers[cell.row][cell.column] = {x,cell.MidY()};
            if (cell.row == 0) headers[cell.column] = {x,cell.origin.y-header*.5f};
            auto& name = names[cell.key-offset];
            if (cell.column == 0) {
                if (cell.EditableText(name.data(),name.size())) ++changes;
            } else if (cell.column == 1) cell.Text("1234567890 bytes");
            else cell.Status("Connected",Severity::Success);
        };
        ImGui::BeginDisabled(disabled);
        result = DataTable("##records",columns,3,rows,state,keyAt,paint,options);
        ImGui::EndDisabled();
        tableWidth = ImGui::GetItemRectSize().x;
        require(keys == result.submitted && result.submitted <= 24,"virtual row count");
        require(changes == int(result.edited >= 0),"editor and result disagree");
        require(ImGui::GetStyle().ItemSpacing.x == spacing.x && ImGui::GetStyle().CellPadding.x == padding.x,
                "table leaked style state");
        if (result.selectionChanged) ++selections;
        if (result.activated >= 0) ++activations;
        if (result.edited >= 0) { ++edits; lastEdited = result.edited; }
        if (result.sortChanged) {
            ++sortEvents;
            // Sort after submission. Selection and edits must follow source keys.
            std::sort(order.begin(),order.end(),[&](int a,int b) {
                return state.descending ? a>b : a<b;
            });
        }
        require(!DataTable("##empty",nullptr,0,rows,state,keyAt,paint).submitted,"empty column list");
        require(!DataTable("##invalid",columns,3,-1,state,keyAt,paint).submitted,"negative row count");
        ImGui::End();
        ImGui::Render();
        for (auto* list : ImGui::GetDrawData()->CmdLists)
            for (auto& v : list->VtxBuffer)
                require(std::isfinite(v.pos.x) && std::isfinite(v.pos.y),"non-finite draw position");
    };
    auto wait = [&](int frames) { while (frames-->0) frame(); };
    auto click = [&](ImVec2 p) {
        io.AddMousePosEvent(p.x,p.y); frame();
        io.AddMouseButtonEvent(0,true); frame();
        io.AddMouseButtonEvent(0,false); frame();
    };
    auto key = [&](ImGuiKey k) {
        io.AddKeyEvent(k,true); frame();
        io.AddKeyEvent(k,false); wait(2);
    };
    auto type = [&](const char* text) { io.AddInputCharactersUTF8(text); frame(); };
    auto name = [&](int i) { return std::string(names[i].data()); };

    wait(4);
    require(sortEvents == 1 && state.sortColumn == 0 && !state.descending,"initial sort");
    require(result.submitted > 1 && firstRow == 0,"initial clip range");
    const float normalHeight = rowHeight;
    click(centers[1][2]);
    require(state.selected == offset+1 && selections == 1 && activations == 0,"select row from last column");
    key(ImGuiKey_F2);
    require(state.editing == offset+1 && activations == 1,"F2 did not open editor");
    const char* renamed = "Renamed \xE4\xB8\xAD\xE6\x96\x87";
    type(renamed);
    require(name(1) == "Record 00001" && !edits,"draft committed before Enter");
    key(ImGuiKey_Enter);
    require(name(1) == renamed && edits == 1 && lastEdited == offset+1 && state.editing == -1,
            "commit once on Enter");

    click(centers[2][1]); click(centers[2][1]); wait(2);
    require(state.editing == offset+2 && activations == 2,"double click on another column");
    type("Discard"); key(ImGuiKey_Escape);
    require(state.editing == -1 && name(2) == "Record 00002" && edits == 1,"Escape cancellation");
    click(centers[0][0]); key(ImGuiKey_F2); type("Saved on blur");
    click(centers[3][1]); wait(2);
    require(name(0) == "Saved on blur" && lastEdited == offset && edits == 2,"commit on blur");
    require(state.selected == offset+3,"selection after blur");
    key(ImGuiKey_F2); key(ImGuiKey_Backspace); key(ImGuiKey_Enter);
    require(state.editing == -1 && name(3) == "Record 00003" && edits == 2,"reject empty name");

    click(headers[2]); wait(2);
    require(sortEvents == 1,"non-sortable header changed order");
    click(headers[1]); wait(2);
    require(sortEvents == 2 && state.sortColumn == 1,"change sort column");
    click(headers[1]); wait(2);
    require(sortEvents == 3 && state.descending && order.front() == offset+total-1,"descending sort");
    require(state.selected == offset+3,"sort lost selected source key");
    click(centers[0][2]); key(ImGuiKey_F2);
    require(state.editing == offset+total-1,"editor used row number instead of source key");
    type("Temporary");
    io.AddMousePosEvent(centers[1][0].x,centers[1][0].y);
    frame(); io.AddMouseWheelEvent(0,-7); wait(4);
    // The frozen header can cause the clipper to probe row zero even when
    // the visible range has moved. A gap in the submitted row numbers matters.
    require(lastRow >= result.submitted && lastRow < total,"scroll did not advance clip range");
    require(state.editing == -1 && edits == 2,"scrolled-away editor stayed active or committed");
    options.resetScroll = true; wait(3); options.resetScroll = false;
    require(firstRow == 0 && lastRow == result.submitted-1,"reset scroll");
    click(centers[2][1]); key(ImGuiKey_F2); type("Filtered");
    require(state.editing == order[2],"editor did not reopen");
    rows = 0; wait(2);
    require(result.submitted == 0 && state.editing == -1 && edits == 2,"filtered editor committed");
    rows = total; wait(3);

    click(centers[1][0]);
    key(ImGuiKey_DownArrow);
    require(state.selected == order[2],"keyboard row navigation");
    const int before = state.selected, activeBefore = activations;
    disabled = true; key(ImGuiKey_F2);
    click(centers[3][0]); click(centers[3][0]); wait(2);
    require(state.selected == before && state.editing == -1 && activations == activeBefore,
            "disabled table changed selection or activated editor");
    click(headers[0]); wait(2);
    require(sortEvents == 3,"disabled table changed sorting");
    disabled = false;
    io.DisplaySize.x = 170;
    options.resetScroll = true;
    wait(4);
    require(tableWidth <= io.DisplaySize.x && result.submitted > 0,"narrow table layout");
    click({90,centers[1][0].y});
    require(state.selected == order[1],"narrow table selection");
    panRight = true; wait(4); panRight = false;
    require(centers[3][2].x < io.DisplaySize.x,"horizontal scrolling");
    click(centers[3][2]);
    require(state.selected == order[3],"selection with first column outside viewport");
    io.DisplaySize = {1440,900};
    io.FontDefault = large;
    design.scale = 2;
    design.mode = ThemeMode::HighContrast;
    design.Apply();
    options.height = 680;
    options.resetScroll = true;
    wait(4);
    options.resetScroll = false;
    require(rowHeight == 2*normalHeight && result.submitted > 0,"DPI row scaling");
    click(centers[2][2]);
    require(state.selected == order[2],"high DPI selection from rightmost cell");
    ImGui::DestroyContext();
    std::puts("CaesarUI data table interaction and clipping OK");
}
