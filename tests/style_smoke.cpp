#include <ice_glass/ice_glass.hpp>
#include <caesarui/design.hpp>
#include <cstdio>
#include <cstdlib>

static void check(bool b) { if(!b) std::abort(); }
int main() {
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.DisplaySize={800,600};
    io.Fonts->Build();
    auto& style=ImGui::GetStyle();
    ice_glass::apply(style,2);
    const float first=style.FrameRounding;
    ice_glass::apply(style,2);
    check(style.FrameRounding==first);
    const auto dark=style.Colors[ImGuiCol_Text].x;
    ice_glass::apply(style,1,ice_glass::Mode::HighContrast);
    check(style.Colors[ImGuiCol_Text].x>dark);

    caesarui::Design theme;
    theme.scale=2.f;
    for(auto mode:{caesarui::ThemeMode::Light,caesarui::ThemeMode::Dark,caesarui::ThemeMode::System,
                   caesarui::ThemeMode::HighContrast,caesarui::ThemeMode::Custom}) {
        theme.mode=mode;theme.accent=IM_COL32(20,22,25,255);theme.Apply();
        check(theme.FontPx(caesarui::TextRole::Body)==32.f);
        check(caesarui::HighContrast()==(mode==caesarui::ThemeMode::HighContrast));
        check(caesarui::ReducedMotion()==caesarui::HighContrast());
        check(ImGui::ColorConvertFloat4ToU32(caesarui::AccentColor())==theme.colors.accent);
        check(theme.colors.text!=theme.colors.background &&
              theme.colors.onAccent!=theme.colors.accent && theme.colors.link!=theme.colors.background);
    }
    theme.density=caesarui::Density::Compact;theme.Apply();
    const float compact=theme.metrics.controlHeight;
    theme.density=caesarui::Density::Comfortable;theme.Apply();
    check(theme.metrics.controlHeight>compact);
    theme.reducedMotion=true;
    ImGuiStyle separate;
    theme.Apply(separate);
    check(!caesarui::ReducedMotion());
    theme.Apply();
    check(caesarui::ReducedMotion() && theme.motion.quick==0);
    theme.reducedMotion=false;
    for(auto mode:{caesarui::ThemeMode::Dark,caesarui::ThemeMode::Light}) {
        for(auto accent:{IM_COL32(255,250,235,255),IM_COL32(14,18,25,255),IM_COL32(126,126,126,255)}) {
            theme.mode=mode;theme.accent=accent;theme.Apply();
            const auto& c=theme.colors;
            using namespace caesarui::design_detail;
            check(Ratio(Luminance(c.onAccent),Luminance(c.accent))>=4.5f);
            check(Ratio(Luminance(c.link),Luminance(c.field))>=4.5f);
            check(Ratio(Luminance(c.focus),Luminance(c.field))>=3.f);
        }
    }

    ice_glass::Spring a,b;
    for(int i=0;i<12;i++) a.tick(100,1.f/60.f);
    for(int i=0;i<24;i++) b.tick(100,1.f/120.f);
    check(std::abs(a.x-b.x)<.002f && a.x>95 && a.x<106);
    b.tick(50,1.f/60.f,true); check(b.x==50 && b.v==0);
    for(float ratio:{1.f,1.25f,2.f}) {
        ice_glass::Spring spring;
        for(int i=0;i<240;i++) {
            const float previous=spring.x;
            spring.tick(1,1.f/120.f,false,23,ratio);
            check(std::isfinite(spring.v) && spring.x>=previous && spring.x<=1.00001f);
        }
        check(spring.x>.9999f);
    }

    ice_glass::Theme kit;
    bool enabled=true;
    int selected=0;
    const char* tabs[]={"One","Two","Three"};
    ImGui::NewFrame();
    ice_glass::apply(style);
    kit.begin_frame();
    ImGui::SetNextWindowSize({450,250},ImGuiCond_Always);
    ImGui::Begin("Portable");
    kit.button("Button"); kit.toggle("Switch",&enabled); kit.segmented("tabs",&selected,tabs,3);
    ImGui::Checkbox("Checkbox",&enabled);
    ImGui::End();
    ImGui::Render();
    check(ImGui::GetDrawData()->TotalVtxCount>0);
    ImGui::DestroyContext();
    std::puts("Ice Glass portable style smoke OK");
}

