#include <caesarui/components.hpp>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {
void require(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "components: %s (frame %d)\n", message, ImGui::GetFrameCount());
        std::exit(EXIT_FAILURE);
    }
}
ImVec2 last_center() {
    auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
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
    io.DisplaySize = {840,720};
    io.DeltaTime = 1.f/60.f;
    require(io.Fonts->Build(), "font atlas");
    ice_glass::apply(ImGui::GetStyle());

    bool enabled = false, other = false, destructive = false, focusSearch = false;
    bool checked = false, lockedCheck = false, focusCheck = false;
    int selected = 1, checks = 0, selections = 0;
    int actions = 0, invalidActions = 0, edits = 0, cancelCount = 0, acceptCount = 0;
    std::string query, locked = "fixed", password, plain;
    ImVec2 normal, busy, disabled, toggle, toggle2, clear, field, masked, readOnly, dialog;
    ImVec2 left, right, check, blocked, firstRadio, secondRadio;
    auto frame = [&]() {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Components", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);
        if (Button("Run", {.variant=ButtonVariant::Primary})) ++actions;
        normal = last_center();
        if (Button("Run##busy", {.loading=true})) ++invalidActions;
        busy = last_center();
        if (Button("Run##disabled", {.disabled=true})) ++invalidActions;
        disabled = last_center();
        Switch("Enable##first", enabled); toggle = last_center();
        left = {ImGui::GetItemRectMin().x + ImGui::GetFontSize()*.875f, toggle.y};
        right = {left.x + ImGui::GetFontSize()*1.25f, toggle.y};
        Switch("Enable##other", other); toggle2 = last_center();
        if (focusCheck) {
            ImGui::SetNavCursorVisible(true);
            ImGui::SetKeyboardFocusHere();
        }
        if (Checkbox("Remember##first",checked)) ++checks;
        check = last_center();
        ImGui::SameLine();
        if (Checkbox("Remember##disabled",lockedCheck,true)) ++invalidActions;
        blocked = last_center();
        if (RadioButton("Local",selected,1)) ++selections;
        firstRadio = last_center();
        ImGui::SameLine();
        if (RadioButton("Remote",selected,2)) ++selections;
        secondRadio = last_center();
        if (focusSearch) ImGui::SetKeyboardFocusHere();
        if (SearchInput("##search", query, "Find", 300)) ++edits;
        clear = {ImGui::GetItemRectMax().x-ImGui::GetFrameHeight()*.5f, last_center().y};
        InputText("##plain", plain, {.hint="Text", .width=300}); field = last_center();
        InputText("##password", password, {.password=true, .width=300}); masked = last_center();
        InputText("##locked", locked, {.readOnly=true, .width=300}); readOnly = last_center();
        InputText("##error", plain, {.error="Invalid input", .disabled=true, .width=300});
        Badge("Online", Severity::Success); ImGui::SameLine(); Badge("Pending", Severity::Warning);
        if (Button("Confirm")) OpenDialog("Confirm change");
        dialog = last_center();
        const auto result = ConfirmDialog("Confirm change", "Change the value?", "Apply", "Cancel", destructive);
        if (result == DialogResult::Cancelled) ++cancelCount;
        if (result == DialogResult::Accepted) ++acceptCount;
        ImGui::End();
        ImGui::Render();
        require(ImGui::GetDrawData()->TotalVtxCount > 0, "empty draw list");
    };
    auto click = [&](ImVec2 p) {
        io.AddMousePosEvent(p.x,p.y); frame();
        io.AddMouseButtonEvent(0,true); frame();
        io.AddMouseButtonEvent(0,false); frame();
    };
    auto key = [&](ImGuiKey k) {
        io.AddKeyEvent(k,true); frame();
        io.AddKeyEvent(k,false); frame();
        frame();
    };
    auto drag = [&](ImVec2 a, ImVec2 b) {
        io.AddMousePosEvent(a.x,a.y); frame();
        io.AddMouseButtonEvent(0,true); frame();
        io.AddMousePosEvent(b.x,b.y); frame();
        io.AddMouseButtonEvent(0,false); frame();
    };

    frame(); frame();
    click(normal); click(busy); click(disabled);
    require(actions == 1 && invalidActions == 0, "disabled or busy action fired");
    click(toggle);
    require(enabled && !other, "switch ID collision");
    click(toggle2); click(toggle);
    require(!enabled && other, "switch did not toggle independently");
    drag(left,right); require(enabled, "switch did not drag on");
    drag(left,right); require(enabled, "dragging towards current side toggled switch");
    drag(right,left); require(!enabled, "switch did not drag off");
    drag(left,{left.x+200,left.y}); require(!enabled, "release outside did not cancel");
    click(check); click(blocked);
    require(checked && checks == 1 && !lockedCheck && !invalidActions, "checkbox activation or disabled");
    click(firstRadio); click(secondRadio); click(secondRadio);
    require(selected == 2 && selections == 1, "radio re-selection must be a no-op");
    focusCheck = true; frame(); focusCheck = false; frame();
    key(ImGuiKey_Space);
    require(!checked && checks == 2, "Space did not toggle the focused checkbox");

    // The gallery uses Ctrl+K followed by SetKeyboardFocusHere() for search.
    focusSearch = true; frame(); focusSearch = false; frame();
    const std::string longInput = std::string(512,'x') + "\xE4\xBD\xA0\xE5\xA5\xBD";
    io.AddInputCharactersUTF8(longInput.c_str()); frame();
    require(query == longInput && edits == 1, "focus or UTF-8 resize callback");
    click(clear);
    require(query.empty() && edits == 2, "search clear button");
    frame(); frame();
    io.AddInputCharactersUTF8("again"); frame();
    require(query == "again", "clear did not restore focus");
    key(ImGuiKey_Escape);
    require(query.empty(), "Escape did not clear search");
    click(field); io.AddInputCharactersUTF8("abc"); frame();
    key(ImGuiKey_Backspace); require(plain == "ab", "native editing");
    click(masked); io.AddInputCharactersUTF8("123"); frame();
    require(password == "123" && plain == "ab", "password editing or ID isolation");
    click(readOnly); io.AddInputCharactersUTF8("abc"); frame();
    require(locked == "fixed", "read-only field mutated");

    click(dialog); frame(); frame(); key(ImGuiKey_Escape);
    require(cancelCount == 1 && !acceptCount, "Escape must cancel exactly once");
    click(dialog); frame(); frame(); key(ImGuiKey_Enter);
    require(acceptCount == 1 && cancelCount == 1, "normal dialog default action");
    destructive = true;
    click(dialog); frame(); frame(); key(ImGuiKey_Enter);
    require(acceptCount == 1 && cancelCount == 2, "destructive dialog must default to cancel");
    ImGui::DestroyContext();
    std::puts("CaesarUI headless component interactions OK");
}

