#pragma once
#include <imgui.h>

namespace caesarui {

// Like the ImGui current context, this is the active binding on this thread.
// Reapply Design when switching contexts. No pointers to a Design object,
// host UserData, or per-widget global storage are required.
namespace preference_detail {
struct Binding {
    ImGuiContext* context = nullptr;
    ImVec4 accent{};
    bool reduced = false;
    bool contrast = false;
};
inline thread_local Binding active;
inline bool bound() {
    return active.context && active.context == ImGui::GetCurrentContext();
}
}

inline bool ReducedMotion() {
    return preference_detail::bound() && preference_detail::active.reduced;
}
inline bool HighContrast() {
    return preference_detail::bound() && preference_detail::active.contrast;
}
inline ImVec4 AccentColor() {
    return preference_detail::bound() ? preference_detail::active.accent
                                    : ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
}
} // namespace caesarui
