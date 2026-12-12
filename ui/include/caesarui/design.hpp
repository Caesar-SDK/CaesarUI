#pragma once

// CaesarUI / design system. No platform, renderer or ImGui internals required.
// One Design per UI context. Rebuild() is context-free. Apply() styles stock
// ImGui controls as well as rebuilding the tokens used by custom components.
#include <imgui.h>
#include "preferences.hpp"
#include <algorithm>
#include <cmath>

namespace caesarui {

enum class ThemeMode { Light, Dark, System, HighContrast, Custom };
enum class Density   { Compact, Standard, Comfortable };
enum class TextRole  {
    Display, LargeTitle, Title1, Title2, Title3, Headline, Body, Callout,
    Subheadline, Footnote, Caption, Monospace, Title = Title2
};

struct SemanticColors {
    ImU32 background{}, surface{}, elevated{}, overlay{}, field{};
    ImU32 border{}, divider{}, text{}, secondary{}, disabled{};
    ImU32 accent{}, onAccent{}, focus{}, success{}, warning{}, danger{}, info{};
    ImU32 selection{}, hover{}, pressed{}, link{}, shadow{}, highlight{};
};

struct DesignMetrics {
    float hairline{}, focusWidth{}, radius{}, cardRadius{}, popupRadius{};
    float controlHeight{}, iconSize{}, gap{}, inset{}, cardPadding{};
    float space2{}, space4{}, space8{}, space12{}, space16{}, space24{}, space32{};
};

// Nominal per-role size, line height and suggested font face weight.
// On 1.91.x load the faces you actually need at these sizes into the atlas.
// Font scaling after rasterization is deliberately not part of this API.
struct TypeMetrics {
    float size, lineHeight;
    int weight;
};

struct MotionMetrics {
    float quick{}, normal{}, slow{}; // seconds; all zero in reduced-motion mode
};

namespace design_detail {
constexpr ImU32 Color8(int r, int g, int b) { return IM_COL32(r,g,b,255); }
constexpr ImU32 Alpha(ImU32 c, unsigned a) {
    return (c & ~IM_COL32_A_MASK) | (ImU32(a & 255) << IM_COL32_A_SHIFT);
}
inline ImU32 Mix(ImU32 a, ImU32 b, float t) {
    const auto channel = [&](int bit) {
        const float v = float((a >> bit) & 255);
        return int(v + (float((b >> bit) & 255) - v) * t + .5f);
    };
    return Color8(channel(IM_COL32_R_SHIFT), channel(IM_COL32_G_SHIFT), channel(IM_COL32_B_SHIFT));
}
inline float Luminance(ImU32 c) {
    const auto linear = [=](int bit) {
        const float v = float((c >> bit) & 255) / 255.f;
        return v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f);
    };
    return .2126f * linear(IM_COL32_R_SHIFT) + .7152f * linear(IM_COL32_G_SHIFT)
         + .0722f * linear(IM_COL32_B_SHIFT);
}
inline float Ratio(float a, float b) {
    return ((std::max)(a,b) + .05f) / ((std::min)(a,b) + .05f);
}
// Preserve the chosen fill color. Derive a separately legible text/icon color
// when an accent is close to the surrounding light or dark surface.
inline ImU32 Ink(ImU32 accent, ImU32 surface, ImU32 text, float minimum) {
    const float back = Luminance(surface);
    if (Ratio(Luminance(accent), back) >= minimum) return accent;
    float lo = 0, hi = 1;
    for (int i = 0; i < 8; ++i) {
        const float t = (lo+hi)*.5f;
        if (Ratio(Luminance(Mix(accent,text,t)),back) >= minimum) hi=t;
        else lo=t;
    }
    return Mix(accent,text,hi);
}
} // namespace design_detail

struct Design {
    ThemeMode mode = ThemeMode::Dark;
    Density density = Density::Standard;
    bool systemDark = true;      // supplied by host for System and Custom
    bool reducedMotion = false;
    float scale = 1.f;           // physical pixels / logical pixel; 1.5 = 144 DPI
    ImU32 accent = 0;            // 0 = theme default; use opaque IM_COL32 for custom
    SemanticColors colors{};
    DesignMetrics metrics{};
    MotionMetrics motion{};

    Design() { Rebuild(); }

    bool IsDark() const {
        if (mode == ThemeMode::System || mode == ThemeMode::Custom) return systemDark;
        return mode != ThemeMode::Light;
    }
    float Scale() const {
        return std::isfinite(scale) ? std::clamp(scale, .75f, 4.f) : 1.f;
    }
    float Px(float logical) const { return std::round(logical * Scale()); }

    TypeMetrics Type(TextRole role) const {
        const auto type = [this](float size, float line, int weight) {
            return TypeMetrics{Px(size), Px(line), weight};
        };
        switch (role) {
        case TextRole::Display:     return type(42, 50, 600);
        case TextRole::LargeTitle:  return type(34, 42, 600);
        case TextRole::Title1:      return type(28, 36, 600);
        case TextRole::Title2:      return type(22, 28, 600);
        case TextRole::Title3:      return type(20, 26, 600);
        case TextRole::Headline:    return type(17, 24, 600);
        case TextRole::Callout:     return type(15, 22, 500);
        case TextRole::Subheadline: return type(14, 20, 500);
        case TextRole::Footnote:    return type(13, 18, 400);
        case TextRole::Caption:     return type(12, 16, 500);
        case TextRole::Monospace:   return type(14, 21, 400);
        case TextRole::Body:        return type(16, 24, 400);
        }
        return type(16, 24, 400);
    }
    float FontPx(TextRole role) const { return Type(role).size; }

    void Rebuild() {
        using namespace design_detail;
        const bool hc = mode == ThemeMode::HighContrast;
        const bool dark = IsDark();
        const float step = density == Density::Compact ? -1.f : density == Density::Comfortable ? 1.f : 0.f;
        metrics = {
            hc ? Px(2) : 1.f, Px(hc ? 3.f : 2.f), Px(12.f + step*2), Px(22.f + step*2), Px(16.f + step*2),
            Px(38.f + step*6), Px(18.f + step*2), Px(8.f + step*2), Px(12.f + step*2), Px(20.f + step*4),
            Px(2), Px(4), Px(8), Px(12), Px(16), Px(24), Px(32)
        };
        motion = reducedMotion || hc ? MotionMetrics{} : MotionMetrics{.105f,.185f,.295f};

        auto& p = colors;
        const ImU32 black = Color8(0,0,0), white = Color8(255,255,255);
        const auto choose = [=](ImU32 light, ImU32 night, ImU32 contrast) {
            return hc ? contrast : dark ? night : light;
        };
        p.background = choose(Color8(244,246,250), Color8(15,18,25), black);
        p.surface    = choose(white, Color8(26,30,40), Color8(8,8,8));
        p.elevated   = choose(white, Color8(36,41,54), Color8(14,14,14));
        p.overlay    = choose(Alpha(Color8(20,20,32),78), Alpha(black,133), Alpha(black,210));
        p.field      = choose(Color8(235,239,246), Color8(43,49,63), Color8(18,18,18));
        p.border     = choose(Color8(200,208,222), Color8(72,80,99), white);
        p.divider    = choose(Color8(223,228,237), Color8(47,54,69), Color8(192,192,192));
        p.text       = choose(Color8(24,31,47), Color8(245,247,252), white);
        p.secondary  = choose(Color8(84,97,120), Color8(171,183,204), Color8(232,232,232));
        p.disabled   = choose(Color8(120,124,137), Color8(147,150,162), Color8(190,190,190));
        p.success    = choose(Color8(13,111,76), Color8(101,220,176), Color8(110,255,156));
        p.warning    = choose(Color8(144,81,8), Color8(255,193,99), Color8(255,221,80));
        p.danger     = choose(Color8(185,43,65), Color8(255,137,152), Color8(255,155,155));
        p.info       = choose(Color8(35,95,167), Color8(134,195,252), Color8(126,225,255));
        p.accent     = choose(Color8(32,97,215), Color8(134,192,255), Color8(93,248,255));
        if (!hc && accent) p.accent = Alpha(accent,255);
        p.onAccent   = Luminance(p.accent) > .17913f ? black : white;
        p.link       = Ink(p.accent,p.field,p.text,4.5f);
        p.focus      = hc ? Color8(255,230,72) : Ink(p.accent,p.field,p.text,3.2f);
        p.selection  = Mix(p.surface, p.link, hc ? .26f : dark ? .25f : .15f);
        p.hover      = Mix(p.field, p.text, hc ? .18f : .065f);
        p.pressed    = Mix(p.field, p.link, hc ? .3f : .2f);
        p.shadow     = Alpha(black, hc ? 0 : dark ? 88 : 30);
        p.highlight  = Alpha(white, hc ? 255 : dark ? 74 : 212);
    }

    // Call outside Begin()/End() and outside style push/pop scopes. All modified
    // sizes are absolute so switching monitor DPI never compounds the old scale.
    void Apply(ImGuiStyle& s) {
        Rebuild();
        ApplyResolved(s);
    }

    // Apply caller-interpolated semantic colors without resetting the palette.
    void ApplyResolved(ImGuiStyle& s) const {
        const auto& m = metrics;
        const auto& p = colors;
        const bool hc = mode == ThemeMode::HighContrast;
        if (auto* context = ImGui::GetCurrentContext(); context && &s == &ImGui::GetStyle())
            preference_detail::active = {context, ImGui::ColorConvertU32ToFloat4(p.accent), reducedMotion || hc, hc};
        s.DisabledAlpha = hc ? .76f : .56f;
        s.WindowPadding = ImVec2(m.cardPadding,m.cardPadding);
        s.ItemSpacing = ImVec2(m.gap,m.gap);
        s.ItemInnerSpacing = ImVec2(m.space8,m.space4);
        s.IndentSpacing = m.space24;
        s.CellPadding = ImVec2(m.inset,Px(7));
        s.FramePadding = ImVec2(m.inset,(m.controlHeight-FontPx(TextRole::Body))*.5f);
        s.ScrollbarSize = Px(hc ? 16.f : 12.f);
        s.GrabMinSize = Px(hc ? 16.f : 12.f);
        s.WindowRounding = s.ChildRounding = m.cardRadius;
        s.PopupRounding = m.popupRadius;
        s.FrameRounding = s.TabRounding = m.radius;
        s.ScrollbarRounding = s.GrabRounding = m.space8;
        s.WindowBorderSize = s.ChildBorderSize = s.PopupBorderSize = m.hairline;
        s.FrameBorderSize = hc ? m.hairline : 0.f;
        s.TabBorderSize = hc ? m.hairline : 0.f;
        s.TabBarBorderSize = m.hairline;
        s.TabBarOverlineSize = m.focusWidth;
        s.SeparatorTextBorderSize = m.hairline;
        s.SeparatorTextPadding = ImVec2(m.inset,m.space4);
        s.AntiAliasedLines = s.AntiAliasedFill = true;
        const auto set = [&](ImGuiCol key, ImU32 value) {
            s.Colors[key] = ImGui::ColorConvertU32ToFloat4(value);
        };
        using design_detail::Alpha;
        set(ImGuiCol_Text,p.text);
        set(ImGuiCol_TextDisabled,p.disabled);
        set(ImGuiCol_WindowBg,p.background);
        set(ImGuiCol_ChildBg,p.surface);
        set(ImGuiCol_PopupBg,p.elevated);
        set(ImGuiCol_Border,p.border);
        set(ImGuiCol_BorderShadow,0);
        set(ImGuiCol_FrameBg,p.field);
        set(ImGuiCol_FrameBgHovered,p.hover);
        set(ImGuiCol_FrameBgActive,p.pressed);
        set(ImGuiCol_TitleBg,p.surface);
        set(ImGuiCol_TitleBgActive,p.elevated);
        set(ImGuiCol_TitleBgCollapsed,p.surface);
        set(ImGuiCol_MenuBarBg,p.surface);
        set(ImGuiCol_ScrollbarBg,0);
        set(ImGuiCol_ScrollbarGrab,hc ? p.border : p.disabled);
        set(ImGuiCol_ScrollbarGrabHovered,p.secondary);
        set(ImGuiCol_ScrollbarGrabActive,p.focus);
        set(ImGuiCol_CheckMark,p.link);
        set(ImGuiCol_SliderGrab,p.link);
        set(ImGuiCol_SliderGrabActive,p.focus);
        set(ImGuiCol_Button,p.field);
        set(ImGuiCol_ButtonHovered,p.hover);
        set(ImGuiCol_ButtonActive,p.pressed);
        set(ImGuiCol_Header,p.selection);
        set(ImGuiCol_HeaderHovered,p.hover);
        set(ImGuiCol_HeaderActive,p.pressed);
        set(ImGuiCol_Separator,p.divider);
        set(ImGuiCol_SeparatorHovered,p.link);
        set(ImGuiCol_SeparatorActive,p.focus);
        set(ImGuiCol_ResizeGrip,Alpha(p.focus,hc ? 215 : 35));
        set(ImGuiCol_ResizeGripHovered,Alpha(p.focus,hc ? 255 : 140));
        set(ImGuiCol_ResizeGripActive,p.focus);
        set(ImGuiCol_TabHovered,p.hover);
        set(ImGuiCol_Tab,p.surface);
        set(ImGuiCol_TabSelected,p.selection);
        set(ImGuiCol_TabSelectedOverline,p.focus);
        set(ImGuiCol_TabDimmed,p.surface);
        set(ImGuiCol_TabDimmedSelected,p.field);
        set(ImGuiCol_TabDimmedSelectedOverline,p.disabled);
        set(ImGuiCol_PlotLines,p.link);
        set(ImGuiCol_PlotLinesHovered,p.warning);
        set(ImGuiCol_PlotHistogram,p.success);
        set(ImGuiCol_PlotHistogramHovered,p.warning);
        set(ImGuiCol_TableHeaderBg,p.field);
        set(ImGuiCol_TableBorderStrong,p.border);
        set(ImGuiCol_TableBorderLight,p.divider);
        set(ImGuiCol_TableRowBg,0);
        set(ImGuiCol_TableRowBgAlt,Alpha(p.text,hc ? 25 : 9));
        set(ImGuiCol_TextLink,p.link);
        set(ImGuiCol_TextSelectedBg,p.selection);
        set(ImGuiCol_DragDropTarget,p.focus);
        set(ImGuiCol_NavCursor,p.focus);
        set(ImGuiCol_NavWindowingHighlight,p.focus);
        set(ImGuiCol_NavWindowingDimBg,p.overlay);
        set(ImGuiCol_ModalWindowDimBg,p.overlay);
    }
    void Apply() { Apply(ImGui::GetStyle()); }
};

} // namespace caesarui

