#pragma once
#include <imgui.h>
#include <commdlg.h>
#include "locale.hpp"
#include <ice_glass/dx11_imgui.hpp>
#include <caesarui/design.hpp>
#include <caesarui/card.hpp>
#include <caesarui/components.hpp>
#include <caesarui/icons.hpp>
#include <caesarui/instruments.hpp>
#include <caesarui/actions.hpp>
#include <caesarui/patterns.hpp>
#include <caesarui/popover.hpp>
#include <caesarui/date_reel.hpp>
#include <caesarui/showcase_slider.hpp>
#include <caesarui/showcase_menu.hpp>
#if __has_include("data_pages.hpp")
#include "data_pages.hpp"
#define CAESARUI_DATA_PAGES 1
#endif
#if __has_include("template_pages.hpp")
#include "template_pages.hpp"
#define CAESARUI_TEMPLATE_PAGES 1
#endif
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>

namespace caesar_gallery {
enum Page { Overview, Foundations, Basic, Inputs, Navigation, Layout, Feedback, Data, Motion, Material,
            Charts, ThemeEditor, Templates, Performance, Accessibility, DpiLab, Desktop, Playground, PageCount };
struct PageInfo { const char* name; const char* subtitle; const char* tags; };
inline constexpr PageInfo pages[]={
 {"Overview","UI Component Gallery","start home design overview"},
 {"Foundations","The small things that make a system.","color palette typography spacing density icon"},
 {"Basic","Buttons, groups, filters and asynchronous actions.","button badge link divider size disabled loading icon group chip action 标签 发布 筛选"},
 {"Inputs","Edit a form, adjust a value or spin the date and time wheels.","input text password checkbox switch searchable select slider numeric stepper date reel time calendar 日期 时间 滚轮 单选 复选 滑块 步进器 密码 城市 地区 搜索 选择器"},
 {"Navigation","A consistent way to move through a workspace.","tabs segment menu tooltip tree popover 弹出层 菜单 偏好设置"},
 {"Layout","Glass cards, spring-loaded disclosures and resizable columns.","card glass grid panel split layout collapse accordion 手风琴 折叠"},
 {"Feedback","Notifications, progress and deliberate confirmation.","dialog progress notification tooltip toast slide confirm 滑动确认 进度 提示"},
 {"Data Display","Readable layouts for growing data.","table list sort filter virtualization 表格 树形 列表 筛选 排序 日历 时间线 日志 轮播"},
 {"Motion Lab","Move, interrupt and reverse without losing state.","animation physics spring slider"},
 {"Material Lab","Drag the lens over the skyline or move it with the arrow keys.","glass refraction acrylic frosted material card"},
 {"Charts","Small, readable data views.","charts line bar sparkline"},
 {"Theme Editor","Try another color and density without rebuilding.","theme light dark accent density"},
 {"Templates","Working layouts built from the shared primitives.","settings dashboard remote desktop devices sample"},
 {"Performance","Measure with realistic input sizes.","performance stress list table frames CPU"},
 {"Accessibility","Motion, contrast and focus.","accessibility keyboard contrast reduced motion"},
 {"DPI Lab","Look at type, strokes and pixels separately.","dpi 4k scale fonts resolution"},
 {"Desktop","Use native controls when the platform does it better.","desktop window file picker shortcut about diagnostics"},
 {"Playground","Compose a small component without new drawing code.","playground compose variable live add switch input action"},
};
static_assert(std::size(pages)==PageCount);
inline constexpr const char* namesZh[]={"总览","设计基础","基础控件","表单输入","导航","布局","提示与反馈","数据展示","动效实验室","材质实验室","图表","主题编辑","页面模板","性能测试","无障碍","高清显示","桌面工具","自由组合"};
inline constexpr const char* captionsZh[]={"先看看常用控件和玻璃效果。","查看配色、字体和界面间距。","对比按钮样式，试用异步操作、组合按钮和筛选标签。","编辑表单、切换开关，滚动选择日期与时间。","在标签页、菜单和树形列表中切换。","试用卡片、手风琴和可拖动分栏。","查看轻提示、确认框和进度反馈。","排序、筛选和编辑数据。","试试回弹、中途反向和不同速度。","拖动镜片或按方向键移动，观察山脊和水面的折射。","查看常用图表和实时曲线。","切换明暗主题，调整强调色和界面密度。","在模拟工作区里试用设备、文件和通知管理。","用大量控件和数据检查运行开销。","检查键盘操作、高对比度和减少动效。","检查字体、细线和实际像素。","试用原生文件选择框和快捷键。","用现有控件拼一张自己的设置卡片。"};
inline const char* page_name(int k) { return tr(pages[k].name,namesZh[k]); }
inline const char* page_caption(int k) { return tr(pages[k].subtitle,captionsZh[k]); }

inline ImU32 alpha(ImU32 color,unsigned a) { return (color&0xffffffu)|((a&255u)<<24); }
inline std::string lower(std::string_view s) {
    std::string r(s);
    for(char& ch:r) ch=static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return r;
}
enum class WindowAction : int { None=-1, Minimize=0, Maximize=1, Close=2 };
// Shared between gallery layout and Win32 hit testing (physical pixels).
struct WindowChrome {
    static constexpr float reserve=130.f;
    static bool Compact(float w,float s) {return w<760*s;}
    static ImVec4 Caption(float w,float s,int index) {
        const float x=std::round(w-(reserve-6.f-index*38.f)*s);
        const float y=std::round((Compact(w,s)?9.f:20.f)*s);
        return {x,y,x+std::round(36*s),y+std::round(38*s)};
    }
    bool enabled=false,maximized=false,modal=false;
    float dragHeight=0;
    int hover=-1,pressed=-1,count=0;
    std::array<ImVec4,6> controls{};
    WindowAction action=WindowAction::None;
    void keep_client(ImVec2 a,ImVec2 b) {
        if(count<int(controls.size())) controls[count++]={a.x,a.y,b.x,b.y};
    }
    bool is_client(float x,float y) const {
        for(int i=0;i<count;++i) {
            const auto& r=controls[i];
            if(x>=r.x && x<r.z && y>=r.y && y<r.w) return true;
        }
        return false;
    }
};
struct Gallery {
    WindowChrome chrome;
    float dpi=1,cardRadius=24,cardOpacity=1.f,motionSpeed=1.f,progress=.45f,blend=.65f;
    float bend=23.f, gloss=1.f;
    ice_glass::dx11::BackdropRegion scene{};
    float cpuMs=-1,gpuMs=-1;
    int drawCalls=0,vertices=0;
    bool reduced=false, inspector=false, side=true, optics=true;
    bool splitOpen=true,treeOpen=false;
    bool demoSwitch=true, demoOff=false, confirmed=false, delivered=false;
    bool chip[3]={true,false,true}, expanded[3]={true,false,false};
    int rate=2;
    caesarui::DateTime appointment{2026,12,12,9,30};
    caesarui::ActionState action=caesarui::ActionState::Idle;
    double actionEnd=0;
    bool simulateError=false;
    int demoTab=1, demoSelect=0, radio=0;
    float demoSlider=.64f;
    double resetConfirm=0;
    ImVec2 orb{.60f,.47f};
    bool checks=true,en=true,sticky=false,showPermission=true;
    bool systemDark=true, showMetrics=false;
    int resultIndex=0,location=1;
    std::string locationQuery;
    int page=Overview,itemTab=0,select=0,step=2,materialIndex=3;
    int themeIndex=1,densityIndex=1;
    std::array<bool,PageCount> favorites{};
    std::string query,name,password,host,playName;
    std::wstring selectedFile;
    bool playInput=true,playSwitch=true,playButton=true,localSwitch=false;
    std::array<float,3> rgb{.52f,.49f,.80f};
    bool useAccent=false;

    static constexpr ImU32 presets[]={IM_COL32(69,174,235,255),IM_COL32(11,165,157,255),
                                        IM_COL32(255,117,106,255),IM_COL32(168,115,245,255)};
    ImU32 accent() const {
        return useAccent?IM_COL32(int(rgb[0]*255+.5f),int(rgb[1]*255+.5f),int(rgb[2]*255+.5f),255):0;
    }
    void set_accent(ImU32 c) {
        useAccent=c!=0;
        if(c) rgb={float(c&255)/255.f,float((c>>8)&255)/255.f,float((c>>16)&255)/255.f};
    }
    void pick_palette(int picked) {
        if(picked<0 || picked>=4) return;
        set_accent(presets[picked]);
        set_notice(tr("Palette applied across the gallery","配色已应用到整个展厅"));
    }
    ImFont *caption=nullptr,*body=nullptr,*heading=nullptr,*hero=nullptr,*mono=nullptr,*strong=nullptr;
    ImVector<ImWchar> common, display, large;
    caesarui::Design design;
    ice_glass::Theme effects;
    ice_glass::dx11::Batch surfaces;
    ice_glass::Spring motion;
    ImVec2 drag{.53f,.56f};
    bool motionOn=false;
    caesarui::ToastQueue notices;
    float backdropLight=-1.f, sideReveal=-1.f, pageEnter=1.f;
    bool contrastFrame=false;
    ImU32 renderedAccent=0;
    int shownPage=-1;
    static float approach(float value,float target,float dt,float speed) {
        if(value<0.f || std::abs(value-target)<.002f) return target;
        return target+(value-target)*std::exp(-speed*std::clamp(dt,0.f,.05f));
    }
    float backdrop_mode() const { return contrastFrame?2.f:backdropLight; }
    bool is_light() const { return themeIndex==0 || ((themeIndex==2||themeIndex==4)&&!systemDark); }
    void select_preview_page(int n) { page=std::clamp(n,0,int(PageCount)-1); }
    void set_light() { themeIndex=0; }
    float s(float n) const { return n*dpi; }
    ImVec2 xy(float x,float y) const { return {std::round(s(x)),std::round(s(y))}; }
    void font_at_dpi(float dpiScale) {
        dpi=dpiScale;
        auto& io=ImGui::GetIO();
        io.FontDefault=nullptr;
        io.Fonts->Clear();
        ImFontGlyphRangesBuilder a,b,c;
        constexpr const char* glossary =
#include "gallery_glyphs.inc"
        ;
        a.AddRanges(io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
        a.AddText(glossary);
        b.AddRanges(io.Fonts->GetGlyphRangesDefault());
        b.AddText(glossary);
        c.AddRanges(io.Fonts->GetGlyphRangesDefault());
        c.AddText("液态玻璃清晰文字组件展厅");
        common.clear(); display.clear(); large.clear();
        a.BuildRanges(&common); b.BuildRanges(&display); c.BuildRanges(&large);
        char windows[MAX_PATH]{};
        GetWindowsDirectoryA(windows,MAX_PATH);
        const std::string dir=std::string(windows)+"/Fonts/";
        const auto font=[&](const char* file,float units,const ImVector<ImWchar>& set,bool bold=false) {
            ImFontConfig cfg;
            cfg.SizePixels=std::round(s(units));
            cfg.OversampleH=dpi>=1.75f?1:2;
            cfg.OversampleV=1;
            cfg.PixelSnapH=false;
            cfg.RasterizerMultiply=1.09f;
            ImFont* face=nullptr;
            if(GetFileAttributesA((dir+file).c_str())!=INVALID_FILE_ATTRIBUTES)
                face=io.Fonts->AddFontFromFileTTF((dir+file).c_str(),cfg.SizePixels,&cfg);
            const auto cjk=dir+(bold?"msyhbd.ttc":"msyh.ttc");
            if(GetFileAttributesA(cjk.c_str())!=INVALID_FILE_ATTRIBUTES) {
                cfg.MergeMode=face!=nullptr;
                cfg.OversampleH=dpi<=1.25f?2:1;
                cfg.RasterizerMultiply=1.08f;
                if(face && units<20) {
                    cfg.SizePixels+=std::round(dpi);
                    cfg.GlyphOffset.y=-std::round(dpi*.5f);
                }
                auto* merged=io.Fonts->AddFontFromFileTTF(cjk.c_str(),cfg.SizePixels,&cfg,set.Data);
                if(!face) face=merged;
            }
            if(face) return face;
            cfg.MergeMode=false;
            return io.Fonts->AddFontDefault(&cfg);
        };
        caption=font("segoeui.ttf",15,display);
        body=font("segoeui.ttf",16,common);
        strong=font("seguisb.ttf",17,display,true);
        heading=font("seguisb.ttf",24,display,true);
        hero=font("segoeuib.ttf",52,large,true);
        mono=font("consola.ttf",14,large);
        io.FontDefault=body;
    }
    void set_notice(const char* value) { notices.Push(value,caesarui::Severity::Success); }
    void set_pos(float x,float y) { ImGui::SetCursorScreenPos({x,y}); }
    void draw_text(ImFont* font,ImVec2 at,ImU32 color,const char* text) {
        ImGui::GetWindowDrawList()->AddText(font,font->FontSize,{std::round(at.x),std::round(at.y)},color,text);
    }
    void p_text(const char* str) { ImGui::PushStyleColor(ImGuiCol_Text,design.colors.secondary); ImGui::TextWrapped("%s",str); ImGui::PopStyleColor(); }
    void title(const char* str) { ImGui::PushFont(heading); ImGui::TextUnformatted(str); ImGui::PopFont(); }
    void note(const char* str) { ImGui::PushFont(caption); p_text(str); ImGui::PopFont(); }
    void gap(float n=8) { ImGui::Dummy({0,s(n)}); }
    caesarui::CardOptions options(caesarui::CardMaterial m) const {
        return {.material=m,.dpi=dpi,.radius=cardRadius,.light=is_light(),.reduced=caesarui::ReducedMotion(),
                .opacity=cardOpacity,.gloss=gloss,.refraction=m==caesarui::CardMaterial::Liquid?bend:-1.f};
    }
    ImVec2 feature(float width,float h,caesarui::CardMaterial mat) {
        const auto a=ImGui::GetCursorScreenPos(), b=ImVec2{a.x+width,a.y+s(h)};
        ImGui::Dummy({width,s(h)});
        caesarui::draw_card(effects,a,b,options(mat));
        return a;
    }
    static caesarui::Icon page_icon(int index) {
        using enum caesarui::Icon;
        static constexpr caesarui::Icon icons[]={Grid,Layers,Pointer,Toggle,Compass,caesarui::Icon::Layout,
            Bell,Table,Activity,Droplet,Chart,Palette,Panels,Gauge,caesarui::Icon::Accessibility,Monitor,Terminal,Blocks};
        static_assert(std::size(icons)==PageCount);
        return icons[index];
    }
    void navigation(float width) {
        using namespace caesarui;
        const auto& c=design.colors;
        auto* dl=ImGui::GetWindowDrawList();
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,s(2)});
        const auto row=[&](int k) {
            const float h=s(32);
            const auto a=ImGui::GetCursorScreenPos();
            ImGui::PushID(k);
            const bool active=page==k && query.empty();
            if(component_detail::Target("page",{width,h})) {page=k;query.clear();}
            const bool hot=ImGui::IsItemHovered();
            if(hot) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            const float t=component_detail::Motion("light",hot?1.f:0.f,ReducedMotion());
            const float mark=component_detail::Motion("selection",active?1.f:0.f,ReducedMotion(),24.f);
            if(t>0) dl->AddRectFilled(a,{a.x+width,a.y+h},alpha(c.hover,unsigned(t*140)),s(10));
            if(mark>0) dl->AddRectFilled(a,{a.x+width,a.y+h},alpha(c.selection,unsigned(mark*255.f)),s(10));
            if(ImGui::IsItemFocused() && ImGui::GetIO().NavVisible)
                dl->AddRect({a.x+dpi,a.y+dpi},{a.x+width-dpi,a.y+h-dpi},c.focus,s(10),0,s(1.5f));
            if(active && HighContrast()) dl->AddRect(a,{a.x+width,a.y+h},c.focus,s(10),0,s(2));
            DrawIcon(dl,page_icon(k),{a.x+s(21),a.y+h*.5f},s(17),active?c.link:hot?c.text:c.secondary);
            draw_text(active?strong:body,{a.x+s(41),a.y+(h-(active?strong:body)->FontSize)*.5f},
                      active?c.link:c.text,page_name(k));
            if(favorites[k]) DrawIcon(dl,Icon::Star,{a.x+width-s(16),a.y+h*.5f},s(13),c.link);
            ImGui::PopID();
        };
        const auto group=[&](const char* label) {
            auto at=ImGui::GetCursorScreenPos();
            draw_text(caption,{at.x+s(12),at.y+s(10)},c.secondary,label);
            ImGui::Dummy({width,s(29)});
        };
        if(std::any_of(favorites.begin(),favorites.end(),[](bool b){return b;})) {
            group(tr("Favorites","收藏"));
            ImGui::PushID("starred");
            for(int i=0;i<PageCount;i++) if(favorites[i]) row(i);
            ImGui::PopID();
        }
        row(Overview);row(Foundations);
        group(tr("Components","组件"));
        for(int i=Basic;i<=Data;i++) row(i);
        row(Charts);row(Templates);
        group(tr("Studio","实验室"));
        row(Material);row(Motion);row(ThemeEditor);row(Playground);
        group(tr("Tools","工具"));
        row(Performance);row(Accessibility);row(DpiLab);row(Desktop);
        ImGui::PopStyleVar();
    }
    // Reserve a rectangular slice of the scene texture. The GPU pass can bend
    // this artwork without sampling any labels, icons or ImGui render targets.
    ImVec2 scenery(float w,float h) {
        auto a=ImGui::GetCursorScreenPos();
        scene={a.x,a.y,w,s(h)};
        ImGui::Dummy({w,s(h)});
        if(caesarui::HighContrast())
            ImGui::GetWindowDrawList()->AddRect(a,{a.x+w,a.y+s(h)},design.colors.border,s(22),0,s(2));
        return a;
    }
    void move_lens(ImVec2& pos,ImVec2 span) {
        const auto& io=ImGui::GetIO();
        if(ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        ImVec2 delta{};
        if(ImGui::IsItemActive()&&ImGui::IsMouseDragging(0)) delta=io.MouseDelta;
        if(ImGui::IsItemFocused() && !io.WantTextInput && !ImGui::IsMouseDown(0)) {
            auto key=[](ImGuiKey k){return int(ImGui::Shortcut(k,ImGuiInputFlags_Repeat));};
            delta={s(5)*float(key(ImGuiKey_RightArrow)-key(ImGuiKey_LeftArrow)),
                   s(5)*float(key(ImGuiKey_DownArrow)-key(ImGuiKey_UpArrow))};
        }
        pos.x=std::clamp(pos.x+delta.x/std::max(1.f,span.x),0.f,1.f);
        pos.y=std::clamp(pos.y+delta.y/std::max(1.f,span.y),0.f,1.f);
    }
    void panorama(float w) {
        using namespace caesarui;
        const float h=260;
        const auto a=scenery(w,h), after=ImGui::GetCursorScreenPos();
        const bool wide=w>=s(530);
        const float pad=s(wide?36.f:24.f);
        const auto white=IM_COL32_WHITE;
        if(wide) {
            const float size=std::min(w*.245f,s(168));
            const float left=std::max(s(305),w*.40f);
            const ImVec2 span{w-left-size-s(18),s(h-36)-size};
            const ImVec2 o{a.x+left+orb.x*span.x,a.y+s(18)+orb.y*span.y};
            set_pos(o.x,o.y);
            auto glass=options(static_cast<CardMaterial>(materialIndex));
            glass.radius=size/(2*dpi);
            glass.frost=materialIndex==3?.025f:-1.f;
            glass.elevation=18;
            glass.light=false;
            ImGui::PushStyleColor(ImGuiCol_ChildBg,IM_COL32(25,33,56,255));
            interactive_card(effects,"##crystal",{size,size},glass);
            move_lens(orb,span);
            if(!ImGui::IsItemActive() && ImGui::IsItemHovered(ImGuiHoveredFlags_Stationary|ImGuiHoveredFlags_DelayNormal)) {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,xy(12,8));
                ImGui::SetTooltip("%s",tr("Drag or use the arrow keys to move the lens","拖动镜片，或按方向键移动"));
                ImGui::PopStyleVar();
            }
            ImGui::PopStyleColor();
        }
        const float origin=a.x+pad;
        draw_text(mono,{origin+s(2),a.y+s(36)},IM_COL32(206,225,255,255),"CAESARUI  /  0.2");
        draw_text(hero,{origin,a.y+s(61)},white,tr("Liquid Glass","液态玻璃"));
        draw_text(body,{origin+s(2),a.y+s(125)},IM_COL32(234,240,255,255),
                  tr("An interactive collection for Dear ImGui","为 Dear ImGui 打造的交互组件库"));
        set_pos(origin,a.y+s(175));
        const float bh=s(44),bw=s(162);
        const auto p=ImGui::GetCursorScreenPos();
        auto glass=options(CardMaterial::Liquid);
        glass.light=false; glass.radius=22;glass.opacity=1;
        glass.tint=IM_COL32(204,223,255,37);
        ImGui::PushStyleColor(ImGuiCol_ChildBg,IM_COL32(25,33,56,255));
        if(interactive_card(effects,"##explore",{bw,bh},glass)) page=Material;
        ImGui::PopStyleColor();
        const bool over=ImGui::IsItemHovered();
        const float t=component_detail::Motion("go",over?1.f:0.f,ReducedMotion());
        const auto label=tr("Material Lab","探索材质");
        const auto size=strong->CalcTextSizeA(strong->FontSize,FLT_MAX,0,label);
        const float x=p.x+(bw-size.x-s(28))*.5f;
        draw_text(strong,{x,p.y+(bh-size.y)*.5f},white,label);
        DrawIcon(ImGui::GetWindowDrawList(),Icon::ArrowRight,
            {x+size.x+s(19+2*t),p.y+bh*.5f},s(18),white);
        ImGui::SameLine(0,s(10));
        const auto mp=ImGui::GetCursorScreenPos();
        if(!wide) ImGui::GetWindowDrawList()->AddRectFilled(mp,{mp.x+s(126),mp.y+bh},IM_COL32(10,21,45,154),bh*.5f);
        if(ImGui::InvisibleButton("##motion",{s(126),bh},ImGuiButtonFlags_EnableNav)) page=Motion;
        if(ImGui::IsItemHovered()) ImGui::GetWindowDrawList()->AddRectFilled(mp,{mp.x+s(126),mp.y+bh},alpha(white,29),bh*.5f);
        DrawIcon(ImGui::GetWindowDrawList(),Icon::Activity,{mp.x+s(19),mp.y+bh*.5f},s(18),white);
        draw_text(body,{mp.x+s(38),mp.y+(bh-body->FontSize)*.5f},white,tr("Motion Lab","动效实验室"));
        set_pos(after.x,after.y);
    }
    void overview(float w) {
        using namespace caesarui;
        panorama(w);
        const auto& c=design.colors;
        auto* dl=ImGui::GetWindowDrawList();
        const auto top=ImGui::GetCursorScreenPos();
        draw_text(heading,{top.x+s(2),top.y+s(18)},c.text,tr("Interactive components","交互组件"));
        const char* hint=tr("Try the controls or open a collection","可直接操作，也可点击标题查看更多");
        const float tw=caption->CalcTextSizeA(caption->FontSize,FLT_MAX,0,hint).x;
        if(w>tw+s(300)) draw_text(caption,{top.x+w-tw-s(3),top.y+s(26)},c.secondary,hint);
        const auto start=ImVec2{top.x,top.y+s(61)};
        const ResponsiveGrid grid(w,s(262),3,s(14));
        const float cell=grid.cellWidth,height=s(160);
        const char* names[]={tr("Button","按钮"),tr("Segmented control","分段选择"),tr("Switch","开关"),
                             tr("Slider","滑块"),tr("Select","下拉选择"),tr("Slide to confirm","滑动确认")};
        constexpr int targets[]={Basic,Navigation,Inputs,Motion,Inputs,Feedback};
        for(int k=0;k<6;k++) {
            ImGui::PushID(k);
            const ImVec2 a=grid.Position(start,k,height);
            const ImVec2 b{a.x+cell,a.y+height};
            const float mid=a.x+cell*.5f,cy=a.y+s(63),cw=std::min(cell-s(46),s(254));
            auto card=options(CardMaterial::Solid);
            card.opacity=1;card.radius=design.metrics.cardRadius/dpi;card.elevation=is_light()?10.f:0.f;
            draw_card(effects,a,b,card);
            const auto center=[&](float width,float ht){set_pos(mid-width*.5f,cy-ht*.5f);};
            const float ch=ImGui::GetFrameHeight();
            center(cw,ch);
            switch(k) {
            case 0: {
                center(s(123)+ch,ch);
                if(Button(tr("Get started","立即体验"),{.variant=ButtonVariant::Primary,.width=s(113)})) page=Basic;
                ImGui::SameLine(0,s(10));
                if(IconButton("like",Icon::Star,tr("Favorite buttons","收藏按钮"),favorites[Basic],ch,true))
                    favorites[Basic]=!favorites[Basic];
                break;
            }
            case 1: {
                const char* list[]={tr("Day","日"),tr("Week","周"),tr("Month","月")};
                Segmented("period",demoTab,list,3,cw);break;
            }
            case 2:
                center(s(120),s(32));
                Switch("##first",demoSwitch);
                ImGui::SameLine(0,s(24));Switch("##second",demoOff);break;
            case 3: {
                Slider("level",demoSlider,0,1,cw);
                char buf[12]{};std::snprintf(buf,sizeof(buf),"%.0f%%",demoSlider*100);
                draw_text(mono,{mid-s(13),cy-s(36)},c.secondary,buf);break;
            }
            case 4: {
                const char* list[]={tr("Northern lights","北极光"),tr("Golden hour","日落时分"),tr("Midnight","午夜")};
                Select("scene",demoSelect,list,3,cw);break;
            }
            case 5:
                if(confirmed && ImGui::GetTime()>=resetConfirm) confirmed=false;
                center(cw,ch+s(14));
                if(SlideToConfirm(confirmed?tr("Confirmed###send","已确认###send"):tr("Slide to confirm###send","滑动以确认###send"),confirmed,cw)){
                    confirmed=true;resetConfirm=ImGui::GetTime()+1.8;
                    set_notice(tr("Confirmed","已确认"));
                }
                break;
            }
            set_pos(a.x+s(10),b.y-s(49));
            if(ImGui::InvisibleButton("open",{cell-s(20),s(40)},ImGuiButtonFlags_EnableNav)) page=targets[k];
            const bool hot=ImGui::IsItemHovered();
            const float t=component_detail::Motion("link",hot?1.f:0.f,ReducedMotion());
            if(hot) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            draw_text(strong,{a.x+s(21),b.y-s(30)-strong->FontSize*.5f},hot?c.link:c.text,names[k]);
            dl->AddCircleFilled({b.x-s(31),b.y-s(30)},s(14),hot?c.selection:c.field);
            const float shift=ReducedMotion()?0:s(1.4f*t);
            DrawIcon(dl,Icon::ArrowUpRight,{b.x-s(31)+shift,b.y-s(30)-shift},s(15),hot?c.link:c.secondary);
            ImGui::PopID();
        }
        set_pos(start.x,start.y+grid.Height(6,height));
        ImGui::Dummy({w,s(4)});
    }
    void foundations(float w) {
        note(tr("SEMANTIC TOKENS","界面颜色"));
        const ImU32 t[]={design.colors.background,design.colors.surface,design.colors.elevated,design.colors.accent,
                        design.colors.success,design.colors.warning,design.colors.danger,design.colors.focus};
        const char* labels[]={tr("Background","背景"),tr("Surface","面板"),tr("Elevated","浮层"),tr("Accent","强调色"),tr("Success","成功"),tr("Warning","警告"),tr("Danger","危险"),tr("Focus","焦点")};
        const float sw=std::max(s(68),(w-s(24))*.25f);
        for(int i=0;i<8;i++) {
            if(i%4) ImGui::SameLine(0,s(8));
            ImGui::PushID(i);
            ImGui::BeginGroup();
            auto c=ImGui::ColorConvertU32ToFloat4(t[i]);
            ImGui::ColorButton("##swatch",c,ImGuiColorEditFlags_NoTooltip|ImGuiColorEditFlags_NoDragDrop,{sw,s(40)});
            note(labels[i]);
            ImGui::EndGroup();
            ImGui::PopID();
        }
        gap(20);title(tr("Typography","字体"));
        ImGui::PushFont(hero);ImGui::TextUnformatted(tr("Clear type","清晰文字"));ImGui::PopFont();
        ImGui::TextUnformatted(tr("Letters and numerals   0123456789","中英文数字   0123456789"));
        ImGui::PushFont(mono);ImGui::TextUnformatted("caesarui::Button(\"Connect\");");ImGui::PopFont();
        gap(12);
        density_select(std::min(w,s(390)));
    }
    template<class Content>
    void panel(const char* id,const char* label,Content content) {
        const auto& m=design.metrics;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{m.cardPadding,m.cardPadding});
        ImGui::PushStyleColor(ImGuiCol_Border,design.colors.divider);
        const bool visible=ImGui::BeginChild(id,{0,0},ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Borders|
            ImGuiChildFlags_AlwaysAutoResize,ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        if(visible) {
            ImGui::PushFont(strong);ImGui::TextUnformatted(label);ImGui::PopFont();
            ImGui::Dummy({0,s(1)});
            content(ImGui::GetContentRegionAvail().x);
        }
        ImGui::EndChild();
    }
    template<class Left,class Right>
    void pair(float w,Left left,Right right) {
        if(w<s(830)) {left();gap(1);right();return;}
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{s(7),0});
        if(ImGui::BeginTable("columns",2,ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoPadOuterX,{w,0})) {
            ImGui::TableNextColumn(); left();
            ImGui::TableNextColumn(); right();
            ImGui::EndTable();
        }
        ImGui::PopStyleVar();
    }
    void field_caption(const char* label,float value,float width,const char* suffix="") {
        char number[36]{};
        std::snprintf(number,sizeof(number),"%.0f%s",value,suffix);
        const auto at=ImGui::GetCursorScreenPos();
        draw_text(mono,{at.x+width-mono->CalcTextSizeA(mono->FontSize,FLT_MAX,0,number).x,
                       at.y+(body->FontSize-mono->FontSize)*.5f},design.colors.link,number);
        draw_text(body,at,design.colors.text,label);
        ImGui::Dummy({width,body->FontSize});
    }
    void basic(float w) {
        using namespace caesarui;
        pair(w,[&]{
            panel("variants",tr("Button styles","按钮样式"),[&](float space){
                const ButtonVariant v[]={ButtonVariant::Primary,ButtonVariant::Normal,ButtonVariant::Secondary,
                    ButtonVariant::Outline,ButtonVariant::Ghost,ButtonVariant::Text,ButtonVariant::Danger};
                const char* labels[]={tr("Primary","主按钮"),tr("Normal","普通"),tr("Secondary","次要按钮"),
                    tr("Outline","描边"),tr("Ghost","透明"),tr("Text","文字按钮"),tr("Danger","危险")};
                const int count=space>=s(344)?3:2;
                for(int k=0;k<7;k++) {
                    if(k%count) ImGui::SameLine();
                    if(Button(labels[k],{.variant=v[k],.width=std::floor((space-(count-1)*design.metrics.gap)/count)}))
                        notices.Push(labels[k],k==6?Severity::Error:Severity::Info);
                }
                gap(2);
                Button(tr("Loading","处理中"),{.loading=true,.width=s(130)}); ImGui::SameLine();
                Button(tr("Disabled","不可用"),{.disabled=true,.width=s(130)});
                gap(2);
                if(Button(tr("Small","小号"),{.size=Size::Small})) set_notice(tr("Small","小号"));
                ImGui::SameLine();
                if(Button(tr("Medium","中号"))) set_notice(tr("Medium","中号"));
                ImGui::SameLine();
                if(Button(tr("Large","大号"),{.size=Size::Large})) set_notice(tr("Large","大号"));
            });
            gap(1);
            panel("filters",tr("Filters and status","筛选与状态"),[&](float){
                const char* labels[]={tr("Photos","照片"),tr("Music","音乐"),tr("Files","文件")};
                for(int i=0;i<3;++i){if(i) ImGui::SameLine();Chip(labels[i],chip[i]);}
                gap(2);Badge(tr("Online","在线"),Severity::Success);ImGui::SameLine();
                Badge(tr("Waiting","等待中"),Severity::Warning);ImGui::SameLine();
                Badge(tr("Offline","离线"),Severity::Error);
            });
        },[&]{
            panel("actions",tr("Asynchronous action","异步操作"),[&](float){
                const auto now=ImGui::GetTime();
                if(action==ActionState::Busy && now>=actionEnd) {
                    action=simulateError?ActionState::Failed:ActionState::Success;
                    actionEnd=now+1.6;
                }
                if(action==ActionState::Success && now>=actionEnd) action=ActionState::Idle;
                if(ActionButton(tr("Publish###action","发布###action"),action,
                    {.busyLabel=tr("Publishing","发布中"),.successLabel=tr("Published","已发布"),
                     .failedLabel=tr("Retry","重试"),.width=s(192),.size=Size::Large})){
                    action=ActionState::Busy;actionEnd=now+1.2;
                }
                gap(3);
                Checkbox(ui_label("Simulate an error","模拟失败").c_str(),simulateError,action==ActionState::Busy);
                note(tr("Try publishing twice while the operation is in progress.","点发布后，处理中会锁定按钮，防止重复提交。"));
            });
            gap(1);
            panel("groups",tr("Button group","按钮组"),[&](float space){
                const char* labels[]={tr("Copy","复制"),tr("Duplicate","创建副本"),tr("Share","分享")};
                int command=ButtonGroup("documents",labels,3,{.width=std::min(space,s(342))});
                if(command>=0) notices.Push(labels[command]);
                gap(2);
                const Icon icons[]={Icon::Plus,Icon::Heart,Icon::Star,Icon::Copy,Icon::Refresh,Icon::Close};
                const char* tools[]={tr("Add","添加"),tr("Like","喜欢"),tr("Favorite","收藏"),tr("Copy","复制"),
                    tr("Refresh","刷新"),tr("Close","关闭")};
                for(int i=0;i<6;i++) {
                    if(i) ImGui::SameLine(0,s(7));ImGui::PushID(i);
                    if(IconButton("icon",icons[i],tools[i],false,s(36),true)) notices.Push(tools[i]);
                    ImGui::PopID();
                }
            });
        });
    }
    void inputs(float w) {
        using namespace caesarui;
        pair(w,[&]{
            panel("editor",tr("Connection details","连接信息"),[&](float width){
                InputText(ui_label("Name","名称").c_str(),name,{.hint=tr("Studio Mac","我的工作电脑"),.width=width,.clearable=true});
                InputText(ui_label("Password","密码").c_str(),password,{.hint=tr("Enter password","输入密码"),.password=true,.width=width});
                InputText(ui_label("Host","主机地址").c_str(),host,{.hint="host.example",
                    .error=host.find(' ')!=std::string::npos?tr("Host names cannot contain spaces.","主机名不能有空格。"):"",
                    .width=width,.clearable=true});
                RadioButton(ui_label("Local","本地").c_str(),radio,0);
                ImGui::SameLine(0,s(24));RadioButton(ui_label("Remote","远程").c_str(),radio,1);
                Checkbox(ui_label("Sync clipboard","同步剪贴板").c_str(),checks);
                Switch(ui_label("Show online devices","显示在线设备").c_str(),en);
                gap(4);
                ImGui::TextUnformatted(tr("Region","所在地区"));
                const char* locations[]={tr("Beijing","北京"),tr("Hong Kong","香港"),tr("Shanghai","上海"),
                    tr("Shenzhen","深圳"),tr("Singapore","新加坡"),tr("Tokyo","东京"),tr("Seoul","首尔"),
                    tr("Paris","巴黎"),tr("London","伦敦"),tr("New York","纽约"),tr("Sydney","悉尼")};
                SearchableSelect("location",location,locationQuery,locations,IM_ARRAYSIZE(locations),
                    {.hint=tr("Search cities","搜索城市"),.empty=tr("No cities found","没有匹配的城市")});
            });
        },[&]{
            panel("quality",tr("Streaming","画面设置"),[&](float width){
                const char* modes[]={tr("Balanced","均衡"),tr("Detail","细节优先"),tr("Performance","流畅优先")};
                Select("quality",select,modes,3);
                field_caption(tr("Intensity","强度"),blend*100,width,"%");
                Slider("intensity",blend,0,1);
                ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(tr("Retries","重试次数"));
                ImGui::SameLine(0,s(20));Stepper("retries",step,0,10);
            });
            gap(1);
            panel("date",tr("Local date and time","本地日期与时间"),[&](float width){
                DateReel("schedule",appointment,{.width=std::min(width,s(520)),.chinese=zh(),.minuteStep=5});
                note(tr("Use the wheel, drag a column or press the arrow keys.","滚动鼠标、拖动某一列或使用方向键。"));
            });
        });
    }
    void navigation_samples() {
        using namespace caesarui;
        panel("segments",tr("Segmented control","分段选择"),[&](float width){
            const char* choices[]={tr("Overview","总览"),tr("Devices","设备"),tr("Settings","设置")};
            Segmented("nav-samples",itemTab,choices,3,std::min(width,s(380)));
            const char* info[]={tr("All workspaces","全部工作区"),tr("Three devices online","三台设备在线"),
                tr("Sync preferences","同步偏好设置")};
            p_text(info[itemTab]);
        });
        gap(1);
        panel("tabs",tr("Tabs and menus","标签与菜单"),[&](float){
            if(ImGui::BeginTabBar("navigation-demos",ImGuiTabBarFlags_Reorderable)) {
                if(ImGui::BeginTabItem(tr("Device history","连接记录"))) {note(tr("Drag a tab to reorder it.","拖动标签可以重新排序。"));ImGui::EndTabItem();}
                if(ImGui::BeginTabItem(tr("Favorites","收藏"),&showPermission)) {note(tr("Close this tab with the cross.","点击右侧关闭按钮可以关闭标签。"));ImGui::EndTabItem();}
                ImGui::EndTabBar();
            }
            if(!showPermission && Button(ui_label("Restore tab","恢复标签").c_str())) showPermission=true;
            gap();
            if(Button(ui_label("Actions","更多操作").c_str())) ImGui::OpenPopup("navigation-actions");
            if(BeginMenuPopover("navigation-actions",2,s(222))) {
                if(PopoverMenuItem(tr("Add bookmark","添加收藏"),nullptr,&sticky)) set_notice(tr("Bookmark changed","收藏已更新"));
                if(BeginPopoverMenu(ui_label("More","更多").c_str())) {if(PopoverMenuItem(tr("Copy label","复制名称"))) ImGui::SetClipboardText("CaesarUI"); ImGui::EndMenu();}
                EndPopover();
            }
            ImGui::SameLine();
            if(Button(tr("Preferences","偏好设置"),{.variant=ButtonVariant::Secondary})) ImGui::OpenPopup("quick-settings");
            if(BeginPopover("quick-settings",xy(274,160))) {
                Switch(ui_label("Reduce motion","减少动效").c_str(),reduced,HighContrast());
                Switch(ui_label("Show diagnostics","显示性能信息").c_str(),showMetrics);
                if(Button(tr("Done","完成"),{.variant=ButtonVariant::Primary,.fullWidth=true})) ImGui::CloseCurrentPopup();
                EndPopover();
            }
            gap(1);
            Accordion(ui_label("Tree navigation","树形导航").c_str(),treeOpen,nullptr);
            if(treeOpen) {
                ImGui::Indent(s(22));
                Checkbox(ui_label("Devices","设备").c_str(),sticky);
                ImGui::Unindent(s(22));
            }
        });
    }
    void layout_page(float w) {
        const auto a=feature(w,112,caesarui::CardMaterial::Liquid);
        draw_text(strong,{a.x+s(22),a.y+s(23)},design.colors.text,tr("Interactive surface","交互表面"));
        draw_text(body,{a.x+s(22),a.y+s(59)},design.colors.secondary,tr("Move the pointer along the edge.","沿着卡片边缘移动鼠标，观察高光。"));
        gap(4);
        const char* questions[]={tr("How does refraction work?","哪些内容会被折射？"),tr("How is text kept sharp?","文字如何保持清晰？"),tr("What if motion is reduced?","减少动效后会怎样？")};
        const char* answers[]={tr("Each lens samples the original scene. Overlapping cards share the same backdrop.","每个镜片都采样原始背景，重叠的卡片共享同一张底图。"),
            tr("Text and icons are painted at screen resolution after the glass pass.","先渲染玻璃，再按屏幕实际像素绘制文字与图标。"),
            tr("The controls keep their final state without spring travel or pointer highlights.","控件直接显示最终状态，关闭回弹和随指针移动的反光。")};
        for(int i=0;i<3;i++) caesarui::Accordion(questions[i],expanded[i],answers[i],w);
        gap();
        caesarui::Accordion(ui_label("Resizable columns","可拖动分栏").c_str(),splitOpen,nullptr,w);
        if(splitOpen) {
            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,xy(16,12));
            if(ImGui::BeginTable("split",2,ImGuiTableFlags_Resizable|ImGuiTableFlags_BordersInnerV)){
                ImGui::TableNextRow(); ImGui::TableNextColumn();p_text(tr("Left column","左栏"));
                ImGui::TableNextColumn();p_text(tr("Drag the separator to resize both regions.","拖动分隔线调整两边的宽度。"));
                ImGui::EndTable();
            }
            ImGui::PopStyleVar();
        }
    }
    void feedback() {
        using namespace caesarui;
        panel("notifications",tr("Notifications and dialogs","通知与对话框"),[&](float width){
            const char* labels[]={tr("Saved","已保存"),tr("Low space","空间不足"),tr("Failed","保存失败")};
            const Severity kinds[]={Severity::Success,Severity::Warning,Severity::Error};
            int picked=ButtonGroup("severity",labels,3,{.width=std::min(width,s(360))});
            if(picked>=0) notices.Push(labels[picked],kinds[picked]);
            note(tr("Hover to pause a notice. Click to dismiss it.","悬停暂停计时，点击关闭通知。"));
            gap(2);
            auto dialog=ui_label("Confirm action","确认操作");
            const bool open=Button(ui_label("Open dialog","打开确认框").c_str(),{.variant=ButtonVariant::Primary});
            ImGui::SameLine(0,s(10));
            Button(ui_label("Hover for a tooltip","悬停查看提示").c_str(),{.variant=ButtonVariant::Ghost,.pull=false});
            GlassItemTooltip(tr("Glass affects only the backdrop.","玻璃只影响背景，文字仍然清楚。"));
            if(open) OpenDialog(dialog.c_str());
            const auto result=ConfirmDialog(dialog.c_str(),tr("Apply these changes?","要应用这些修改吗？"),tr("Apply","应用"),tr("Cancel","取消"),false,heading);
            if(result==DialogResult::Accepted) set_notice(tr("Changes applied","已应用修改"));
            if(result==DialogResult::Cancelled) notices.Push(tr("No changes applied","未修改"));

        });
        gap(1);
        panel("confirm",tr("Slide to confirm","滑动确认"),[&](float width){
            if(SlideToConfirm(delivered?tr("Sent###deliver","已发送###deliver"):tr("Slide to send###deliver","滑动发送###deliver"),delivered,std::min(width-s(54),s(350)))) {
                delivered=true;set_notice(tr("Sent","已发送"));
            }
            ImGui::SameLine();
            if(IconButton("reset",Icon::Refresh,tr("Reset","重置"))) delivered=false;
            note(tr("Release early to cancel. With keyboard focus, hold Space or Enter.","提前松开可取消。键盘聚焦后长按空格或回车也可确认。"));
        });
        gap(1);
        panel("progress",tr("Progress","进度"),[&](float width){
            const float span=std::min(width-s(65),s(390));
            field_caption(tr("Upload","上传"),progress*100,span,"%");
            Slider("progress",progress,0,1,span);
            ImGui::SameLine(0,s(20)); CircularProgress(progress);
            ImGui::ProgressBar(progress,{span,s(8)},"");
        });
    }
    void motion_page(float w) {
        using namespace caesarui;
        const auto a=ImGui::GetCursorScreenPos();
        const float ruler=std::min(w,s(600));
        ice_showcase::DrawShowcaseSlider(effects,a.x,a.y,ruler,dpi,ReducedMotion(),zh());
        set_pos(a.x,a.y+s(220));
        panel("springs",tr("Interrupt and reverse","中途反向"),[&](float width){
            const float speeds[]={.25f,.5f,1.f,2.f};
            const char* times[]={"0.25x","0.5x","1x","2x"};
            const float span=std::min(width,s(470));
            Segmented("speed",rate,times,4,span);
            motionSpeed=speeds[rate];
            if(Button(ui_label("Reverse","反向").c_str(),{.variant=ButtonVariant::Primary})) motionOn=!motionOn;
            ImGui::SameLine();Switch(ui_label("Reduce motion","减少动效").c_str(),reduced);
            motion.tick(motionOn?1.f:0.f,ImGui::GetIO().DeltaTime*motionSpeed,ReducedMotion(),16,.66f);
            const auto c=ImGui::GetCursorScreenPos();
            auto* d=ImGui::GetWindowDrawList();
            const float x=c.x+s(22), y=c.y+s(28), travel=span-s(44);
            d->AddLine({x,y},{x+travel,y},design.colors.divider,s(3));
            const float q=x+travel*std::clamp(motion.x,-.035f,1.035f);
            GlassSurface(d,{q-s(15),y-s(12)},{q+s(15),y+s(12)},s(12),design.colors.accent,design.colors.highlight);
            ImGui::Dummy({span,s(56)});
        });
    }
    const char* material_name(int index) const {
        const char* list[]={tr("Solid","实色"),tr("Translucent","半透明"),tr("Frosted","磨砂玻璃"),
                            tr("Liquid","液态玻璃"),tr("Acrylic","亚克力"),tr("Elevated","悬浮面板")};
        return list[index];
    }
    void reset_material() {
        cardRadius=24;cardOpacity=1;materialIndex=3;optics=true;bend=23;gloss=1;
        drag={.53f,.56f};orb={.60f,.47f};
    }
    void material_select(float width) {
        const char* list[6]{};
        for(int i=0;i<6;++i) list[i]=material_name(i);
        if(width>=s(590)) caesarui::Segmented("material",materialIndex,list,6,width);
        else caesarui::Select("material",materialIndex,list,6,width);
    }
    void material_fields(float width,bool split) {
        const bool table=split && ImGui::BeginTable("optics",2,ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoPadOuterX,{width,0});
        const char* labels[]={tr("Corner radius","圆角半径"),tr("Opacity","不透明度"),tr("Refraction","边缘折射"),tr("Gloss","光泽度")};
        float* values[]={&cardRadius,&cardOpacity,&bend,&gloss};
        const float lo[]={0,.10f,0,0},hi[]={54,1,42,2};
        for(int i=0;i<4;i++) {
            if(table) ImGui::TableNextColumn();
            const float cell=table?ImGui::GetContentRegionAvail().x:width;
            ImGui::PushID(i);
            ImGui::BeginGroup();
            const bool unavailable=(i==2 && (!optics || materialIndex!=3 || caesarui::ReducedMotion())) ||
                (i==3 && (materialIndex==0 || caesarui::HighContrast()));
            ImGui::BeginDisabled(unavailable);
            field_caption(labels[i],*values[i]*(i%2?100.f:1.f),cell,i%2?"%":" dp");
            caesarui::Slider("value",*values[i],lo[i],hi[i],cell);
            ImGui::EndDisabled();
            ImGui::EndGroup();
            ImGui::PopID();
        }
        if(table) ImGui::EndTable();
    }
    void material(float w) {
        using namespace caesarui;
        constexpr float h=264;
        const auto a=scenery(w,h),save=ImGui::GetCursorScreenPos();
        const float mx=std::min(s(244),w*.57f),my=s(128);
        const ImVec2 span{w-mx-s(32),s(h-32)-my};
        set_pos(a.x+s(16)+drag.x*span.x,a.y+s(16)+drag.y*span.y);
        auto opt=options(static_cast<CardMaterial>(materialIndex));
        interactive_card(effects,"##material-lens",{mx,my},opt);
        move_lens(drag,span);
        const auto c=ImGui::GetItemRectMin();
        const bool light=is_light() && !HighContrast();
        const auto ink=light?IM_COL32(15,22,40,255):IM_COL32_WHITE;
        auto* dl=ImGui::GetWindowDrawList();
        // Give lettering its own scrim so that opacity can be tested down to
        // ten percent over a bright sky without sacrificing legibility.
        if(!HighContrast()) dl->AddRectFilled(c,{c.x+mx,c.y+my},
            light?alpha(IM_COL32_WHITE,94):IM_COL32(12,17,34,90),s(cardRadius));
        DrawIcon(dl,Icon::Layers,{c.x+s(34),c.y+s(43)},s(23),ink);
        draw_text(heading,{c.x+s(57),c.y+s(30)},ink,material_name(materialIndex));
        draw_text(body,{c.x+s(23),c.y+s(76)},ink,tr("Drag to reposition","拖动镜片查看折射"));
        set_pos(save.x,save.y);
        gap(3);
        material_select(w);
        gap(4);
        material_fields(w,w>=s(540));
        gap(2);
        Switch(ui_label("Optical pass","背景折射").c_str(),optics,HighContrast());
        ImGui::SameLine(0,s(22));Switch(ui_label("Reduce motion","减少动效").c_str(),reduced,HighContrast());
        if(w>s(555)) ImGui::SameLine(0,s(24));
        if(Button(ui_label("Reset","重置").c_str(),{.variant=ButtonVariant::Secondary})) reset_material();
        gap(10);
        title(tr("Color studies","配色预览"));
        int picked=-1;
        const auto p=ImGui::GetCursorScreenPos();
        ice_showcase::DrawShowcaseMenu(effects,p.x,p.y,std::min(w,s(500)),dpi,ReducedMotion(),zh(),&picked);
        if(picked>=0) pick_palette(picked);
    }
    void palette_selector(const char* id,float width=0) {
        int index=useAccent?5:0;
        for(int k=0;k<4;++k) if(accent()==presets[k]) {index=k+1;break;}
        const char* choices[]={tr("Default palette","默认配色"),tr("Aurora","极光"),tr("Lagoon","深海"),
            tr("Sunset","日落"),tr("Violet","紫罗兰"),tr("Custom accent","自定义颜色")};
        const ImU32 swatches[]={design.colors.link,presets[0],presets[1],presets[2],presets[3],
            ImGui::ColorConvertFloat4ToU32({rgb[0],rgb[1],rgb[2],1})};
        if(caesarui::instrument_detail::SelectImpl(id,index,choices,6,width,false,swatches)) {
            if(!index) {useAccent=false;set_notice(tr("Default palette restored","已恢复默认配色"));}
            else if(index<=4) pick_palette(index-1);
            else {useAccent=true;page=ThemeEditor;query.clear();}
        }
    }
    void appearance_select(float width) {
        const char* list[]={tr("Light","浅色"),tr("Dark","深色"),tr("System","跟随系统"),
            tr("High contrast","高对比度"),tr("Custom","自定义")};
        caesarui::Select("appearance",themeIndex,list,5,width);
    }
    void density_select(float width) {
        const char* list[]={tr("Compact","紧凑"),tr("Standard","标准"),tr("Comfortable","宽松")};
        caesarui::Segmented("density",densityIndex,list,3,width);
    }
    void theme_page(float w) {
        using namespace caesarui;
        pair(w,[&]{
            panel("settings",tr("Appearance","外观"),[&](float width){
                appearance_select(width);
                palette_selector("palette",width);
                ImGui::BeginDisabled(themeIndex==3);
                if(ImGui::ColorEdit3(ui_label("Accent","强调色").c_str(),rgb.data(),ImGuiColorEditFlags_NoInputs)) {
                    useAccent=true;
                }
                ImGui::EndDisabled();
                if(themeIndex==3) note(tr("High contrast uses fixed colors.","高对比度使用固定配色。"));
                gap(4);ImGui::TextUnformatted(tr("Density","界面密度"));density_select(width);
                gap(1);Switch(ui_label("Reduce motion","减少动效").c_str(),reduced,themeIndex==3);
            });
        },[&]{
            panel("preview",tr("Preview","实时预览"),[&](float){
                Switch(tr("Background sync","后台同步"),demoSwitch);
                Slider("preview",demoSlider,0,1);
                Badge(tr("Ready","已就绪"),Severity::Success);
                ImGui::SameLine();Badge(tr("Pending","等待中"),Severity::Warning);
                gap(12);
                if(Button(ui_label("Copy C++ theme","复制 C++ 主题").c_str(),{.variant=ButtonVariant::Primary})) {
                    const char* modes[]={"Light","Dark","System","HighContrast","Custom"};
                    const char* density[]={"Compact","Standard","Comfortable"};
                    char buf[400]{};
                    std::snprintf(buf,sizeof(buf),"caesarui::Design d;\nd.mode = caesarui::ThemeMode::%s;\n"
                        "d.density = caesarui::Density::%s;\nd.systemDark = %s;\nd.reducedMotion = %s;\n"
                        "d.accent = 0x%08Xu;\nd.Apply();",
                        modes[themeIndex],density[densityIndex],systemDark?"true":"false",reduced?"true":"false",accent());
                    ImGui::SetClipboardText(buf);set_notice(tr("Theme code copied","已复制主题代码"));
                }
                ImGui::SameLine();
                if(Button(ui_label("Reset theme","恢复默认配色").c_str())) {
                    themeIndex=1;densityIndex=1;rgb={.52f,.49f,.80f};useAccent=false;
                }
            });
        });
    }
    void accessibility() {
        caesarui::Switch(ui_label("Reduce motion","减少动效").c_str(),reduced);
        bool contrast=themeIndex==3;
        if(caesarui::Switch(ui_label("High contrast","高对比度").c_str(),contrast)) themeIndex=contrast?3:1;
        gap();
        note(tr("Use Tab for focus, Space or Enter to activate, arrow keys for native sliders.","按 Tab 切换焦点，空格或回车确认，方向键微调滑块。"));
        caesarui::Button(ui_label("Focus target A","焦点示例 A").c_str()); ImGui::SameLine(); caesarui::Button(tr("Focus target B","焦点示例 B"));
        ImGui::SameLine(); caesarui::Button(ui_label("Disabled","不可用").c_str(),{.disabled=true});
    }
    void dpi_page() {
        const auto& io=ImGui::GetIO();
        ImGui::Text(tr("Native client: %d x %d px  /  %d%%","窗口实际像素：%d × %d  /  缩放 %d%%"),int(io.DisplaySize.x),int(io.DisplaySize.y),int(std::lround(100*dpi)));
        ImGui::Text(tr("Font heights: %.0f / %.0f / %.0f px","字号（像素）：%.0f / %.0f / %.0f"),body->FontSize,heading->FontSize,hero->FontSize);
        gap();
        note(tr("Glyphs are rasterized after a monitor DPI change, not stretched.","缩放比例变了就重建字库，不拉伸旧字形。"));
        ImGui::PushFont(hero);ImGui::TextUnformatted(tr("Clear type  /  4K","清晰文字  /  4K"));ImGui::PopFont();
        ImGui::TextUnformatted(tr("Aa Bb · 0123456789 · Type sample","Aa Bb · 0123456789 · 中文输入"));
        const auto a=ImGui::GetCursorScreenPos();
        for(int i=0;i<4;i++){
            const float y=std::floor(a.y+s(float(15+i*10)))+.5f;
            ImGui::GetWindowDrawList()->AddLine({a.x,y},{a.x+s(260),y},design.colors.text,float(i+1));
        }
        ImGui::Dummy({s(270),s(64)});
    }
    void desktop_page() {
        title(tr("Desktop utilities","桌面工具"));
        if(caesarui::Button(ui_label("Browse for a file","选择文件").c_str(),{.variant=caesarui::ButtonVariant::Primary})) {
            wchar_t path[1024]{};
            OPENFILENAMEW dlg{}; dlg.lStructSize=sizeof(dlg); dlg.hwndOwner=GetActiveWindow();
            dlg.lpstrFile=path;dlg.nMaxFile=1024;dlg.lpstrFilter=zh()?L"所有文件\0*.*\0\0":L"All files\0*.*\0\0";
            dlg.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
            if(GetOpenFileNameW(&dlg)) selectedFile=path+dlg.nFileOffset;
        }
        if(!selectedFile.empty()) {
            char selectedName[4096]{};
            WideCharToMultiByte(CP_UTF8,0,selectedFile.c_str(),-1,selectedName,sizeof(selectedName),nullptr,nullptr);
            ImGui::Text(tr("Selected: %s","已选择：%s"),selectedName);
        } else note(tr("The gallery displays the selected name only.","这里只显示文件名，不读取文件内容。"));
        gap(12);
        caesarui::Switch(ui_label("Show status diagnostics","显示底部性能信息").c_str(),showMetrics);
        caesarui::Badge("Ctrl + K",caesarui::Severity::Info);
        ImGui::SameLine();note(tr("Focus the global component search","打开组件搜索"));
        gap(10);
        if(caesarui::Button(tr("About CaesarUI###about-button","关于 CaesarUI###about-button"))) caesarui::OpenDialog(ui_label("About CaesarUI","关于 CaesarUI").c_str());
        (void)caesarui::ConfirmDialog(ui_label("About CaesarUI","关于 CaesarUI").c_str(),tr("Version 0.2.0  /  Dear ImGui 1.91.9  /  Direct3D 11","版本 0.2.0  /  Dear ImGui 1.91.9  /  Direct3D 11"),tr("Close","关闭"),tr("Back","返回"));
    }
    void playground(float w) {
        title(tr("Compose a settings card","拼一个设置卡片"));
        caesarui::Checkbox(ui_label("Input","输入框").c_str(),playInput);ImGui::SameLine();
        caesarui::Checkbox(ui_label("Switch","开关").c_str(),playSwitch);ImGui::SameLine();
        caesarui::Checkbox(ui_label("Action","操作按钮").c_str(),playButton);
        gap(12);
        const auto a=feature(w,257,static_cast<caesarui::CardMaterial>(materialIndex));
        const auto save=ImGui::GetCursorScreenPos();
        draw_text(body,{a.x+s(20),a.y+s(20)},design.colors.text,tr("Device preferences","设备设置"));
        set_pos(a.x+s(20),a.y+s(68));
        if(playInput) caesarui::InputText(ui_label("Name","名称").c_str(),playName,{.hint=tr("New device","新设备"),.width=std::min(w-s(45),s(330))});
        set_pos(a.x+s(20),a.y+s(149));
        if(playSwitch) caesarui::Switch(ui_label("Accept local connections","允许局域网连接").c_str(),localSwitch);
        set_pos(a.x+s(20),a.y+s(193));
        if(playButton && caesarui::Button(tr("Apply","应用"),{.variant=caesarui::ButtonVariant::Primary})) set_notice(tr("Playground settings applied","示例设置已应用"));
        set_pos(save.x,save.y);
    }
    void search_results(float w) {
        using namespace caesarui;
        const auto needle=lower(query);
        std::array<int,PageCount> hits{};
        int count=0;
        for(int i=0;i<PageCount;++i) {
            const auto keywords=lower(std::string(pages[i].name)+" "+pages[i].tags+" "+namesZh[i]+" "+captionsZh[i]);
            if(keywords.find(needle)!=std::string::npos) hits[count++]=i;
        }
        title(tr("Search results","搜索结果"));
        if(!count) {
            note(tr("No matches. Try 'card', 'button' or 'motion'.","没找到。试试「卡片」「按钮」或「动效」。"));
            return;
        }
        note(tr("Arrow keys to select, Enter to open, Esc to clear.","方向键选择，回车打开，Esc 清空。"));
        gap(4);
        const auto& c=design.colors;
        const bool typing=ImGui::GetIO().WantTextInput && !ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup);
        const int direction=typing ? int(ImGui::IsKeyPressed(ImGuiKey_DownArrow))-int(ImGui::IsKeyPressed(ImGuiKey_UpArrow)) : 0;
        resultIndex=(std::clamp(resultIndex,0,count-1)+direction+count)%count;
        const bool go=typing && (ImGui::IsKeyPressed(ImGuiKey_Enter,false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter,false));
        for(int n=0;n<count;n++) {
            const int i=hits[n];
            const ImVec2 a=ImGui::GetCursorScreenPos(), b{a.x+w,a.y+s(62)};
            ImGui::PushID(i);
            bool hit=ImGui::InvisibleButton("result",{w,s(62)},ImGuiButtonFlags_EnableNav);
            if(n==resultIndex && direction) ImGui::SetScrollHereY(.5f);
            const bool hot=ImGui::IsItemHovered() || (ImGui::IsItemFocused()&&ImGui::GetIO().NavVisible);
            ImGui::PopID();
            if(hit || (go && n==resultIndex)) {page=i; query.clear();resultIndex=0;return;}
            const bool selected=typing && n==resultIndex;
            auto* dl=ImGui::GetWindowDrawList();
            dl->AddRectFilled(a,b,selected?c.selection:hot?c.hover:c.surface,s(15));
            DrawIcon(dl,page_icon(i),{a.x+s(27),a.y+s(31)},s(22),c.link);
            dl->PushClipRect(a,{b.x-s(44),b.y},true);
            draw_text(strong,{a.x+s(53),a.y+s(10)},c.text,page_name(i));
            draw_text(caption,{a.x+s(53),a.y+s(33)},c.secondary,page_caption(i));
            dl->PopClipRect();
            DrawIcon(dl,Icon::ArrowRight,{b.x-s(24),a.y+s(31)},s(18),selected?c.link:c.secondary);
        }
    }
    void body_page(float w) {
        if(!query.empty()){search_results(w);return;}
        if(page!=Overview) {
            const auto at=ImGui::GetCursorScreenPos();
            title(page_name(page));
            set_pos(at.x+w-s(38),at.y);
            if(caesarui::IconButton("favorite",caesarui::Icon::Star,
                favorites[page]?tr("Unfavorite","取消收藏"):tr("Favorite","收藏"),favorites[page],s(32)))
                favorites[page]=!favorites[page];
            set_pos(at.x,at.y+s(36));
            p_text(page_caption(page));gap(10);
        }
        switch(page) {
        case Overview:overview(w);return;
        case Foundations:foundations(w);return;
        case Basic:basic(w);return;
        case Inputs:inputs(w);return;
        case Navigation:navigation_samples();return;
        case Layout:layout_page(w);return;
        case Feedback:feedback();return;
        case Motion:motion_page(w);return;
        case Material:material(w);return;
        case ThemeEditor:theme_page(w);return;
        case Accessibility:accessibility();return;
        case DpiLab:dpi_page();return;
        case Desktop:desktop_page();return;
        case Playground:playground(w);return;
#ifdef CAESARUI_DATA_PAGES
        case Data:data_page(dpi);return;
        case Charts:charts_page(dpi);return;
        case Performance:performance_page(dpi);return;
#endif
#ifdef CAESARUI_TEMPLATE_PAGES
        case Templates:templates_page(dpi,&effects,strong,caption);return;
#endif
        default:note(tr("This page is not part of this build.","此版本暂未包含这一页。"));return;
        }
    }
    void inspector_panel(float w) {
        using namespace caesarui;
        title(tr("Inspector","属性面板"));
        note(tr("Appearance","外观"));
        appearance_select(w);
        palette_selector("palette",w);
        gap(1);
        note(tr("Material","材质"));
        material_select(w);
        gap(1);
        material_fields(w,false);
        Switch(tr("Background optics","背景折射"),optics,HighContrast());
        Switch(ui_label("Reduce motion","减少动效").c_str(),reduced,HighContrast());
        if(Button(ui_label("Reset surface","恢复材质默认值").c_str(),{.variant=ButtonVariant::Ghost,.width=w})) reset_material();
        if(Button(ui_label("Copy sample C++","复制 C++ 示例").c_str(),{.variant=ButtonVariant::Outline,.width=w})) {
            const char* names[]={"Solid","Translucent","Frosted","Liquid","Acrylic","Elevated"};
            char source[512]{};
            std::snprintf(source,sizeof(source),
                "caesarui::CardOptions options{.material=caesarui::CardMaterial::%s, .radius=%.1ff, "
                ".light=%s, .reduced=%s, .opacity=%.2ff, .gloss=%.2ff, .refraction=%.1ff};\n"
                "caesarui::draw_card(theme, min, max, options);",names[materialIndex],cardRadius,
                is_light()?"true":"false",ReducedMotion()?"true":"false",cardOpacity,gloss,materialIndex==3?bend:-1.f);
            ImGui::SetClipboardText(source);
            set_notice(tr("Sample copied","已复制示例"));
        }
    }
    void draw_window_controls(float w) {
        using namespace caesarui;
        const auto& c=design.colors;
        auto* dl=ImGui::GetWindowDrawList();
        const char* labels[]={tr("Minimize","最小化"),
            chrome.maximized?tr("Restore","还原"):tr("Maximize","最大化"),tr("Close","关闭")};
        const char* keys[]={"caption-min","caption-max","caption-close"};
        for(int i=0;i<3;++i) {
            const auto r=WindowChrome::Caption(w,dpi,i);
            const ImVec2 a{r.x,r.y}, b{r.z,r.w};
            set_pos(a.x,a.y);
            const float mx=(a.x+b.x)*.5f,my=(a.y+b.y)*.5f;
            if(component_detail::Target(keys[i],{b.x-a.x,b.y-a.y}))
                chrome.action=static_cast<WindowAction>(i);
            ImGui::PushID(keys[i]);
            const float hot=component_detail::Motion("glow",(chrome.hover==i || ImGui::IsItemHovered())?1.f:0.f,ReducedMotion());
            const float down=component_detail::Motion("down",(chrome.pressed==i || ImGui::IsItemActive())?1.f:0.f,ReducedMotion());
            ImGui::PopID();
            if(hot>.001f || down>.001f) {
                const auto fill=i==2?design_detail::Mix(c.field,c.danger,.48f+.30f*down):design_detail::Mix(c.hover,c.pressed,down);
                GlassSurface(dl,a,b,s(11),alpha(fill,unsigned(std::max(hot,down)*245)),
                    alpha(i==2?c.danger:c.border,unsigned(std::max(hot,down)*170)),hot,down,.45f);
            }
            const ImU32 ink=c.text;
            const float thick=std::max(1.f,s(1.45f)), q=s(5);
            if(i==0) dl->AddLine({mx-q,my+s(3)},{mx+q,my+s(3)},ink,thick);
            else if(i==1) {
                if(chrome.maximized) {
                    const float k=s(2.6f);
                    const ImVec2 corner[]={{mx-q+k,my-q+k*.2f},{mx-q+k,my-q-k},{mx+q+k,my-q-k},
                                           {mx+q+k,my+q-k},{mx+q,my+q-k}};
                    dl->AddPolyline(corner,5,ink,0,thick);
                }
                dl->AddRect({mx-q,my-q},{mx+q,my+q},ink,s(1.4f),0,thick);
            } else {
                dl->AddLine({mx-q,my-q},{mx+q,my+q},ink,thick);
                dl->AddLine({mx-q,my+q},{mx+q,my-q},ink,thick);
            }
            component_detail::FocusRing(a,b,s(11));
            GlassItemTooltip(labels[i]);
        }
    }
    void frame() {
        const auto& io=ImGui::GetIO();
        // Assign named enums; their binary order is not part of the gallery API.
        const caesarui::ThemeMode modes[]={caesarui::ThemeMode::Light,caesarui::ThemeMode::Dark,caesarui::ThemeMode::System,
                                    caesarui::ThemeMode::HighContrast,caesarui::ThemeMode::Custom};
        design.mode=modes[themeIndex];design.reducedMotion=reduced;
        const caesarui::Density densities[]={caesarui::Density::Compact,caesarui::Density::Standard,caesarui::Density::Comfortable};
        design.density=densities[densityIndex]; design.scale=dpi; design.systemDark=systemDark;
        renderedAccent=design.accent=accent();
        const bool hc=themeIndex==3;
        const bool still=reduced || hc || contrastFrame;
        const float target=is_light()?1.f:0.f;
        backdropLight=still?target:approach(backdropLight,target,io.DeltaTime,20.f);
        contrastFrame=hc;
        design.Rebuild();
        if(!hc && backdropLight!=target) {
            using namespace caesarui::design_detail;
            auto dark=design, light=design;
            dark.mode=caesarui::ThemeMode::Dark; dark.Rebuild();
            light.mode=caesarui::ThemeMode::Light; light.Rebuild();
            auto& c=design.colors;
            const float b=backdropLight;
            for(auto key:{&caesarui::SemanticColors::background,&caesarui::SemanticColors::surface,
                          &caesarui::SemanticColors::elevated,&caesarui::SemanticColors::overlay,
                          &caesarui::SemanticColors::field,&caesarui::SemanticColors::border,
                          &caesarui::SemanticColors::divider,&caesarui::SemanticColors::accent,
                          &caesarui::SemanticColors::selection,&caesarui::SemanticColors::hover,
                          &caesarui::SemanticColors::pressed,&caesarui::SemanticColors::shadow,
                          &caesarui::SemanticColors::highlight}) c.*key=Mix(dark.colors.*key,light.colors.*key,b);
            // Interpolating white and black text through gray makes labels vanish.
            // Choose contrasting ink while the surfaces continue their blend.
            const float field=Luminance(c.field);
            const auto black=IM_COL32(0,0,0,255), white=IM_COL32_WHITE;
            const auto ink=field>.17913f?black:white;
            c.text=Ink(c.text,c.field,ink,4.5f);
            c.secondary=Ink(c.secondary,c.field,ink,4.5f);
            c.link=Ink(c.accent,c.field,ink,4.5f);
            c.focus=Ink(c.accent,c.field,ink,3.2f);
            c.onAccent=Luminance(c.accent)>.17913f?black:white;
        }
        design.ApplyResolved(ImGui::GetStyle());
        auto& style=ImGui::GetStyle();
        style.ScrollbarSize=s(6);
        style.Colors[ImGuiCol_ScrollbarBg]={0,0,0,0};
        style.Colors[ImGuiCol_ScrollbarGrab]=ImGui::ColorConvertU32ToFloat4(alpha(design.colors.secondary,96));
        style.Colors[ImGuiCol_ScrollbarGrabHovered]=ImGui::ColorConvertU32ToFloat4(alpha(design.colors.secondary,170));
        surfaces.reset();
        const bool low=themeIndex==3 || !optics;
        effects.begin_frame(dpi,reduced,themeIndex==3?ice_glass::Mode::HighContrast:ice_glass::Mode::Dark,
                            low?nullptr:ice_glass::dx11::Batch::submit,&surfaces,true);
        const auto& c=design.colors;
        effects.override_palette({c.background,c.surface,c.elevated,c.text,c.secondary,c.link,
                                   c.focus,c.border,c.hover,c.pressed,c.danger});
#ifdef CAESARUI_DATA_PAGES
        set_data_theme(&effects,caesarui::ReducedMotion(),strong,caption,mono);
#endif
        ImGui::SetNextWindowPos({0,0}); ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("##gallery",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoBackground|
            ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar|
            ImGuiWindowFlags_NoBringToFrontOnFocus|ImGuiWindowFlags_NoScrollWithMouse);
        using namespace caesarui;
        scene={};
        const float w=io.DisplaySize.x,h=io.DisplaySize.y,footer=showMetrics?s(34):s(12);
        const bool chromeCompact=chrome.enabled && WindowChrome::Compact(w,dpi);
        const float header=s(chromeCompact?111.f:80.f);
        const float toolbarY=s(chromeCompact?81.f:39.f);
        chrome.count=0;
        chrome.dragHeight=header;
        const auto chromeItem=[&]{if(chrome.enabled) chrome.keep_client(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());};
        const bool compact=w<s(925);
        const float pad=s(compact?16.f:28.f);
        const bool showInspector=inspector && w>=s(700);
        const bool navFits=w>=s(640) && (!showInspector || w>=s(1010));
        const bool showNav=side && navFits;
        const float navTarget=showNav?1.f:0.f;
        sideReveal=still||!navFits?navTarget:approach(sideReveal,navTarget,io.DeltaTime,20.f);
        const float navWidth=s(compact?180.f:215.f);
        const float nav=std::round(navWidth*sideReveal),inspect=showInspector?s(258):0;
        const float remaining=w-nav-inspect;
        const float contentW=std::min(remaining-pad*2,s(1300));
        const float contentX=nav+std::floor((remaining-contentW)*.5f);
        const float bodyH=std::max(s(120),h-header-footer);
        auto* draw=ImGui::GetWindowDrawList();
        draw->AddRectFilled({0,0},{w,header},c.background);
        if(chrome.enabled) {
            // Restrained tinted top edge; keep the caption and controls crisp.
            draw->AddRectFilledMultiColor({0,0},{w,header},
                alpha(c.accent,22),alpha(c.accent,12),alpha(c.accent,0),alpha(c.accent,0));
        }
        draw->AddRectFilled({0,h-footer},{w,h},c.background);
        if(nav>0) {
            draw->AddRectFilled({0,chrome.enabled?header:0.f},{nav,h},design_detail::Mix(c.surface,c.background,.37f));
            draw->AddLine({nav,chrome.enabled?header:0.f},{nav,h},c.divider,1);
        }
        const float brandX=s(showNav&&compact?26.f:36.f);
        const ImVec2 brand{brandX,s(chromeCompact?28.f:39.f)};
        const bool home=chrome.enabled || showNav || w>s(680);
        if(home) {
            set_pos(brandX-s(18),brand.y-s(24));
            if(ImGui::InvisibleButton("##home",xy(116,48),ImGuiButtonFlags_EnableNav)){page=Overview;query.clear();}
            chromeItem();
            for(int j=0;j<3;j++) {
                draw->PathArcTo(brand,s(15-4.5f*j),.42f+j*.48f,5.49f+j*.48f,42);
                draw->PathStroke(HighContrast()?c.link:design_detail::Mix(c.link,is_light()?IM_COL32(124,51,219,255):IM_COL32(199,151,255,255),.48f*j),0,s(3.1f));
            }
            draw_text(heading,{brandX+s(25),brand.y-heading->FontSize*.5f},c.text,"CaesarUI");
        }
        const float tools=w-s(16)-s(38)-(chrome.enabled&&!chromeCompact?s(WindowChrome::reserve):0.f);
        set_pos(tools,toolbarY-s(19));
        if(IconButton("inspector",Icon::Inspector,tr("Inspector","属性面板"),inspector,s(38))) {
            inspector=!inspector;
            if(w<s(700) && inspector) {page=ThemeEditor;inspector=false;query.clear();}
        }
        chromeItem();
        set_pos(tools-s(44),toolbarY-s(19));
        if(IconButton("theme",is_light()?Icon::Moon:Icon::Sun,tr("Switch theme","切换明暗主题"),false,s(38)))
            themeIndex=is_light()?1:0;
        chromeItem();
        const float languageX=tools-s(180);
        set_pos(languageX,toolbarY-ImGui::GetFrameHeight()*.5f);
        int lang=int(language);
        const char* locales[]={tr("System","跟随系统"),"简体中文","English"};
        const auto languagePos=ImGui::GetCursorScreenPos();
        if(Select("language",lang,locales,3,s(122))) language=static_cast<Language>(lang);
        if(chrome.enabled) chrome.keep_client(languagePos,{languagePos.x+s(122),languagePos.y+ImGui::GetFrameHeight()});
        const float closedToggle=s(home?158.f:14.f);
        set_pos(std::lerp(closedToggle,navWidth-s(50),sideReveal),(chromeCompact?brand.y:toolbarY)-s(19));
        if(IconButton("sidebar",Icon::Sidebar,tr("Toggle sidebar","切换侧栏"),false,s(38))) {
            if(!showNav && inspector && w<s(1010)) inspector=false;
            side=!showNav;
        }
        chromeItem();
        const float searchX=chromeCompact?s(16):std::max(contentX,std::lerp(s(home?206.f:62.f),navWidth+pad,sideReveal));
        const float searchW=std::max(chrome.enabled?s(72):s(120),std::min(s(354),languageX-searchX-s(14)));
        const auto searchY=toolbarY-ImGui::GetFrameHeight()*.5f;
        set_pos(searchX,searchY);
        if(ImGui::IsKeyChordPressed(ImGuiMod_Ctrl|ImGuiKey_K) && !ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup)) ImGui::SetKeyboardFocusHere();
        if(InputText("##find",query,{.hint=tr("Search components","搜索组件"),.width=searchW,
            .clearable=true,.search=true,.navigateResults=true})) resultIndex=0;
        if(chrome.enabled) chrome.keep_client({searchX,searchY},{searchX+searchW,searchY+ImGui::GetFrameHeight()});
        if(query.empty() && searchW>s(248) && !ImGui::IsItemActive()) {
            const float x=searchX+searchW-s(65);
            draw->AddRect({x,toolbarY-s(11)},{x+s(49),toolbarY+s(11)},c.border,s(6));
            draw_text(caption,{x+s(8),toolbarY-caption->FontSize*.5f},c.secondary,"Ctrl K");
        }
        if(chrome.enabled) {
            draw->AddLine({0,header-s(.5f)},{w,header-s(.5f)},alpha(c.border,115),1.f);
            draw_window_controls(w);
        }
        if(nav>0) {
            const float navTop=header+std::round(s(8));
            set_pos(s(12)+nav-navWidth,navTop);
            ImGui::BeginChild("##side",{navWidth-s(16),std::max(s(1),h-navTop-footer)},
                              ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground);
            navigation(navWidth-s(24));ImGui::EndChild();
        }
        if(shownPage!=page) {
            pageEnter=shownPage<0 || still ? 1.f : 0.f;
            shownPage=page;
        }
        pageEnter=still?1.f:approach(pageEnter,1.f,io.DeltaTime,21.f);
        set_pos(contentX-s(10),header+std::round(s(9)*(1.f-pageEnter)));
        // Separate scroll, focus and animation state per page, including search.
        ImGui::PushID(query.empty()?page:int(PageCount));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,xy(10,8));
        ImGui::BeginChild("##body",{contentW+s(27),bodyH},ImGuiChildFlags_AlwaysUseWindowPadding,ImGuiWindowFlags_NoBackground);
        ImGui::PopStyleVar();
        body_page(contentW);
        ImGui::EndChild();
        ImGui::PopID();
        if(showInspector) {
            const float x=w-inspect;
            draw->AddLine({x,header},{x,h-footer},c.divider,1);
            set_pos(x+s(16),header);
            ImGui::BeginChild("##inspection",{inspect-s(22),bodyH},ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground);
            inspector_panel(inspect-s(36));
            ImGui::EndChild();
        }
        if(showMetrics) note_footer(w,h,footer,compact?pad:nav+pad);
        notices.Draw();
        chrome.modal=ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup);
        ImGui::End();
    }
    void note_footer(float w,float h,float f,float pad) {
        if(!showMetrics) return;
        char msg[160]{};
        char gpu[32]{};
        if(gpuMs>=0) std::snprintf(gpu,sizeof(gpu),"%.2f ms",gpuMs); else std::snprintf(gpu,sizeof(gpu),tr("pending","待采样"));
        std::snprintf(msg,sizeof(msg),tr("%.0f FPS    /    CPU %.2f ms    /    GPU %s    /    UI DC %d    /    VTX %d","%.0f 帧/秒  /  CPU %.2f ms  /  GPU %s  /  绘制 %d  /  顶点 %d"),
                      ImGui::GetIO().Framerate,(std::max)(cpuMs,0.f),gpu,drawCalls,vertices);
        draw_text(caption,{pad,h-f+s(14)},design.colors.secondary,msg);
        std::snprintf(msg,sizeof(msg),tr("%d%% DPI    /    %s","缩放 %d%%  /  %s"),int(std::lround(dpi*100)),
                      themeIndex==3?tr("HIGH CONTRAST","高对比度"):is_light()?tr("LIGHT","浅色"):tr("DARK","深色"));
        draw_text(caption,{w-s(185),h-f+s(14)},design.colors.secondary,msg);
    }
};
} // namespace caesar_gallery

