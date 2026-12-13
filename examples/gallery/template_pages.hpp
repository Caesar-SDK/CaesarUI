#pragma once
// Gallery examples, deliberately detached from OS preferences and real devices.
// Only the local model below is mutated. Host applications can own separate models.
#include "locale.hpp"
#include <caesarui/instruments.hpp>
#include <caesarui/actions.hpp>
#include <caesarui/patterns.hpp>
#include <caesarui/popover.hpp>
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace caesar_gallery::templates {

struct Device {
    const char* title;
    const char* os;
    const char* site;
    int latency;
    bool online;
    bool checked = false;
    bool favorite = false;
};

struct Preferences {
    std::string workspace = "Studio North";
    bool compact = false, showSystem = true, alerts = true;
    int startup = 0, threshold = 60;
    ImGuiKey openDevices = ImGuiKey_D;
    ImGuiKeyChord mods = ImGuiMod_Ctrl | ImGuiMod_Shift;
};

struct FileEntry {
    const char* name;
    int parent;
    int kb; // -1 = directory, otherwise a file in the demo catalog
    bool pinned = false;
};

struct Message {
    bool today;
    const char* time;
    const char* en;
    const char* cn;
    int device;
    bool read = false;
};

struct Desktop {
    std::string filter;
    bool grid = true, unreadOnly = false, foldersOpen = true;
    int sort = 0, folder = 0, selected = -1;
    std::array<FileEntry, 12> files{{
        {"Studio", -1, -1}, {"Assets", 0, -1}, {"Exports", 0, -1}, {"Notes", 0, -1},
        {"Brief.pdf", 0, 600}, {"Logo.svg", 1, 5}, {"Cover.png", 1, 1200},
        {"Night.png", 1, 962}, {"Print.pdf", 2, 2800}, {"Spec.txt", 3, 20},
        {"Palette.txt", 3, 6}, {"Motion.mp4", 2, 6320}
    }};
    std::array<Message, 5> messages{{
        {true, "10:18", "Atlas finished syncing", "Atlas 同步完成", 0},
        {true, "09:32", "Birch has an unstable connection", "Birch 连接不稳定", 3},
        {true, "08:45", "Nova finished updating", "Nova 更新完成", 4, true},
        {false, "18:26", "Orion finished syncing", "Orion 同步完成", 1},
        {false, "16:12", "Cedar went offline", "Cedar 已离线", 2, true}
    }};

    void navigate(int index) {
        if (files[index].kb >= 0) { selected = index; return; }
        folder = index;
        selected = -1;
        filter.clear();
    }
    std::string path(int i) const {
        std::string value = files[i].name;
        for (int j = files[i].parent; j >= 0; j = files[j].parent)
            value = std::string(files[j].name) + "/" + value;
        return value;
    }
};

struct Model {
    Desktop desktop;
    Preferences prefs;
    int page = 0, category = 0, stateFilter = 0, current = 0;
    bool recording = false;
    std::string search;
    std::array<Device, 6> devices{{
        {"Atlas", "Windows 11", "A-01", 8, true, false, true},
        {"Orion", "Ubuntu 24.04", "A-02", 12, true},
        {"Cedar", "macOS", "A-03", 34, false},
        {"Birch", "Android", "B-01", 82, true},
        {"Nova", "Windows 11", "B-02", 44, true},
        {"Slate", "Android", "B-03", 61, false}
    }};
    // Keep actions instead of translated strings so live notices follow the language.
    enum class Notice { None, Added, Removed, Online, Offline };
    Notice notice = Notice::None;
    int noticeCount = 0;
    const char* noticeDevice = nullptr;
};

inline bool quiet_action(const char* label) {
    return caesarui::Button(label,{.variant=caesarui::ButtonVariant::Text,.size=caesarui::Size::Small});
}

inline bool contains(std::string_view value, std::string_view needle) {
    return needle.empty() || std::search(value.begin(), value.end(), needle.begin(), needle.end(),
        [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }) != value.end();
}

inline std::string chord(const Preferences& p) {
    std::string text;
    if (p.mods & ImGuiMod_Ctrl) text += "Ctrl + ";
    if (p.mods & ImGuiMod_Shift) text += "Shift + ";
    if (p.mods & ImGuiMod_Alt) text += "Alt + ";
    if (p.mods & ImGuiMod_Super) text += "Win + ";
    return text + ImGui::GetKeyName(p.openDevices);
}

// Faces are borrowed for a single frame. They can change on a DPI transition.
struct Type { ImFont* strong=nullptr; ImFont* caption=nullptr; };

inline ImU32 ink(ImGuiCol role=ImGuiCol_Text,float alpha=1.f) {
    return ImGui::GetColorU32(role,alpha);
}
inline ImU32 muted() {
    using namespace caesarui::component_detail;
    return Paint(Mix(Color(ImGuiCol_TextDisabled),Color(ImGuiCol_Text),.24f));
}
inline void label(const char* text,float x,float y,float width,ImU32 color,
                  ImFont* font=nullptr,float align=0.f) {
    if (width<=0) return;
    if (!font) font=ImGui::GetFont();
    const auto size=font->CalcTextSizeA(font->FontSize,FLT_MAX,0,text);
    const ImVec4 clip{x,y-size.y,x+width,y+size.y};
    const float dx=(std::max)(0.f,width-size.x)*align;
    ImGui::GetWindowDrawList()->AddText(font,font->FontSize,
        {std::round(x+dx),std::round(y-.5f*size.y)},color,text,nullptr,0,&clip);
}
inline void rule() {
    const auto p=ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddLine(p,{p.x+ImGui::GetContentRegionAvail().x,p.y},
        ink(ImGuiCol_Separator,caesarui::HighContrast()?1.f:.68f));
    ImGui::Dummy({0,1});
}
inline void heading(const char* text,caesarui::Icon icon,float s,Type type) {
    const auto p=ImGui::GetCursorScreenPos();
    caesarui::DrawIcon(ImGui::GetWindowDrawList(),icon,{p.x+10*s,p.y+12*s},19*s,ink(ImGuiCol_CheckMark));
    label(text,p.x+30*s,p.y+12*s,ImGui::GetContentRegionAvail().x-30*s,ink(),type.strong);
    ImGui::Dummy({0,24*s});
}
template<class Content>
inline void panel(const char* id,float width,float pad,Content draw) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{pad,pad});
    ImGui::PushStyleColor(ImGuiCol_Border,ImGui::GetStyleColorVec4(ImGuiCol_Separator));
    const bool visible=caesarui::BeginMaterialChild(id,{width,0},ImGuiChildFlags_AutoResizeY|
        ImGuiChildFlags_AlwaysAutoResize|ImGuiChildFlags_Borders,
        ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    if (visible) draw(ImGui::GetContentRegionAvail().x);
    ImGui::EndChild();
}

// The hit target can exclude a leading checkbox, but the selection spans
// the whole row. Native navigation and right-click menus use the same item.
inline bool row(const char* id,ImVec2 size,float s,bool selected=false,float reserved=0.f,bool tile=false) {
    using namespace caesarui;
    const auto a=ImGui::GetCursorScreenPos();
    const ImVec2 b{a.x+size.x,a.y+size.y};
    ImGui::SetCursorScreenPos({a.x+reserved,a.y});
    const bool hit=component_detail::Target(id,{(std::max)(1.f,size.x-reserved),size.y});
    if (ImGui::IsItemVisible()) {
        ImGui::PushID(id);
        const float t=component_detail::Motion("hover",ImGui::IsItemHovered()?1.f:0.f,ReducedMotion());
        const float k=component_detail::Motion("down",ImGui::IsItemActive()?1.f:0.f,ReducedMotion());
        ImGui::PopID();
        auto* dl=ImGui::GetWindowDrawList();
        const float r=(tile?16:10)*s;
        if (tile || selected) FillPart(dl,a,b,ink(selected?ImGuiCol_Header:ImGuiCol_FrameBg),r,
                selected?SurfacePart::Selection:SurfacePart::Panel);
        if (t+k>0) dl->AddRectFilled(a,b,ink(ImGuiCol_Text,.05f*t+.055f*k),r);
        if (selected || (tile && HighContrast()))
            dl->AddRect(a,b,ink(ImGuiCol_CheckMark,HighContrast()?1.f:.29f),r,0,HighContrast()?2*s:1.f);
        component_detail::FocusRing(a,b,r);
    }
    return hit;
}
inline bool nav(const char* id,const char* text,caesarui::Icon icon,float s,bool selected=false) {
    const auto p=ImGui::GetCursorScreenPos();
    const float w=ImGui::GetContentRegionAvail().x;
    const bool hit=row(id,{w,36*s},s,selected);
    const ImU32 color=ink(selected?ImGuiCol_CheckMark:ImGuiCol_Text);
    caesarui::DrawIcon(ImGui::GetWindowDrawList(),icon,{p.x+19*s,p.y+18*s},17*s,selected?color:muted());
    label(text,p.x+37*s,p.y+18*s,w-42*s,color);
    return hit;
}
inline void property(const char* name,const char* value,float s) {
    const auto p=ImGui::GetCursorScreenPos();
    const float w=ImGui::GetContentRegionAvail().x;
    label(name,p.x,p.y+11*s,w*.4f,muted());
    label(value,p.x+w*.40f,p.y+11*s,w*.60f,ink(),nullptr,1);
    ImGui::Dummy({0,22*s});
}
inline void toggle(const char* id,const char* name,bool& value,float s) {
    const auto p=ImGui::GetCursorScreenPos();
    const float track=std::round(48*caesarui::component_detail::Scale());
    const float w=ImGui::GetContentRegionAvail().x;
    const float h=std::round(32*caesarui::component_detail::Scale());
    ImGui::PushID(id);
    if (ImGui::InvisibleButton("label",{(std::max)(1.f,w-track-6*s),h})) value=!value;
    if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    label(name,p.x,p.y+h*.5f,w-track-6*s,ink());
    ImGui::SameLine(0,6*s);
    caesarui::Switch("##value",value);
    ImGui::PopID();
}

// Translated options keep their IDs; the preview never includes a hidden suffix.
inline bool choice(const char* id, int* selected, const char* const* labels, int count) {
    if (count <= 0) return false;
    *selected = std::clamp(*selected, 0, count - 1);
    return caesarui::Select(id,*selected,labels,count,ImGui::CalcItemWidth());
}

inline bool choice(const char* id, int* selected, const char* nulList) {
    // Both localized blobs end in a double NUL, just like ImGui::Combo().
    std::array<const char*, 8> options{};
    int count = 0;
    for (auto p = nulList; *p && count < int(options.size()); p += std::char_traits<char>::length(p) + 1)
        options[count++] = p;
    return choice(id, selected, options.data(), count);
}

inline void settings(Model& m, ice_glass::Theme&, float dpi, Type type={}) {
    using namespace caesarui;
    auto& p=m.prefs;
    const char* categories[]={tr("General","常规"),tr("Notifications","通知"),tr("Shortcuts","快捷键"),tr("About","关于")};
    const Icon symbols[]={Icon::Toggle,Icon::Bell,Icon::Terminal,Icon::Layers};
    const bool wide=ImGui::GetContentRegionAvail().x>=595*dpi;
    if (wide) {
        panel("sections",176*dpi,12*dpi,[&](float) {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,4*dpi});
            for (int i=0;i<4;i++) {
                ImGui::PushID(i);
                if (nav("category",categories[i],symbols[i],dpi,m.category==i)) {
                    m.category=i;
                    m.recording=false;
                }
                ImGui::PopID();
            }
            ImGui::PopStyleVar();
        });
        ImGui::SameLine(0,16*dpi);
    } else {
        ImGui::SetNextItemWidth(-1);
        if (choice("##section",&m.category,categories,4)) m.recording=false;
    }
    panel("form",0,20*dpi,[&](float w) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{12*dpi,14*dpi});
        const auto field=[&](const char* text) {
            if (w<345*dpi) { ImGui::TextUnformatted(text); return; }
            const float h=ImGui::GetFrameHeight();
            const float span=(std::max)(115*dpi,w-(std::min)(.63f*w,385*dpi));
            const auto a=ImGui::GetCursorScreenPos();
            label(text,a.x,a.y+h*.5f,span-10*dpi,ink());
            ImGui::Dummy({span,h});
            ImGui::SameLine(0,0);
        };
        switch (m.category) {
        case 0:
            heading(tr("Workspace","工作区"),Icon::Layers,dpi,type);
            field(tr("Name","名称"));
            InputText("##workspace",p.workspace,{.hint=tr("Untitled workspace","未命名工作区"),.width=-1,.clearable=true});
            field(tr("Start on","打开工作区时"));
            ImGui::SetNextItemWidth(-1);
            choice("##startup",&p.startup,tr("Settings\0Devices\0","设置中心\0设备列表\0"));
            rule();
            heading(tr("Device list","设备列表"),Icon::Monitor,dpi,type);
            toggle("compact",tr("Compact rows","紧凑行距"),p.compact,dpi);
            toggle("os",tr("Show operating system","显示操作系统"),p.showSystem,dpi);
            rule();
            if (Button(tr("Preview###preview","预览启动页###preview"),{.variant=ButtonVariant::Primary})) m.page=p.startup;
            if (w>=270*dpi) ImGui::SameLine();
            if (Button(tr("Reset to defaults###defaults","恢复默认###defaults"),{.variant=ButtonVariant::Ghost})) p=Preferences{};
            break;
        case 1: {
            heading(tr("Device alerts","设备提醒"),Icon::Bell,dpi,type);
            toggle("alerts",tr("Flag high latency","标记高延迟设备"),p.alerts,dpi);
            rule();
            ImGui::BeginDisabled(!p.alerts);
            const auto threshold=std::to_string(p.threshold)+" ms";
            property(tr("Threshold","延迟阈值"),threshold.c_str(),dpi);
            float latency=float(p.threshold);
            if (Slider("##threshold",latency,10,120)) p.threshold=int(std::round(latency));
            ImGui::EndDisabled();
            if (p.alerts) {
                const auto count=std::count_if(m.devices.begin(),m.devices.end(),[&](const Device& d) {
                    return d.online && d.latency>=p.threshold;
                });
                ImGui::TextWrapped(tr("%d devices at or above this threshold","当前有 %d 台设备达到阈值"),int(count));
            }
            if (Button(tr("View devices###view","查看设备###view"),{.variant=ButtonVariant::Primary})) m.page=1;
            break;
        }
        case 2: {
            heading(tr("Keyboard shortcuts","快捷键"),Icon::Terminal,dpi,type);
            field(tr("Open device list","打开设备列表"));
            const auto key=chord(p)+"###capture";
            if (Button(m.recording?tr("Cancel###capture","取消录制###capture"):key.c_str(),
                       {.variant=ButtonVariant::Secondary,.fullWidth=true})) m.recording=!m.recording;
            if (m.recording) {
                ImGui::TextWrapped("%s",tr("Press a letter, number or function key, with or without modifiers. Press Esc to cancel.",
                                            "按字母、数字或功能键，可搭配修饰键。Esc 取消。"));
                if (ImGui::IsKeyPressed(ImGuiKey_Escape,false)) m.recording=false;
                for (int k=ImGuiKey_0;m.recording && k<=ImGuiKey_F24;++k) {
                    if (!ImGui::IsKeyPressed(static_cast<ImGuiKey>(k),false)) continue;
                    p.openDevices=static_cast<ImGuiKey>(k);
                    p.mods=ImGui::GetIO().KeyMods;
                    m.recording=false;
                }
            } else if (quiet_action(tr("Reset shortcut###reset-shortcut","恢复快捷键###reset-shortcut"))) {
                p.openDevices=Preferences{}.openDevices;
                p.mods=Preferences{}.mods;
            }
            break;
        }
        default:
            heading("CaesarUI",Icon::Layers,dpi,type);
            property("Dear ImGui",ImGui::GetVersion(),dpi);
            rule();
            ImGui::TextWrapped("%s",tr("Changes to the sample devices only affect this demo.",
                                        "本示例使用模拟设备。设置只作用于本次演示。"));
            if (Button(tr("Copy version info###copy-version","复制版本信息###copy-version")))
                ImGui::SetClipboardText((std::string("CaesarUI / Dear ImGui ")+ImGui::GetVersion()).c_str());
            break;
        }
        ImGui::PopStyleVar();
    });
}

inline void device_rows(Model& m,const std::vector<int>& visible,float w,float s,Type type) {
    using namespace caesarui;
    const auto& prefs=m.prefs;
    const float fontScale=component_detail::Scale();
    const char* states[]={tr("Offline","离线"),tr("Online","在线"),tr("High latency","高延迟")};
    const Severity kinds[]={Severity::Neutral,Severity::Success,Severity::Warning};
    const float statusWidth=ImGui::CalcTextSize(states[2]).x+34*fontScale+10*s;
    const bool icons=w-statusWidth>=249*s;
    const bool os=prefs.showSystem && w-statusWidth>=353*s;
    const bool latency=w-statusWidth>=(os?457:302)*s;
    const float statusX=w-statusWidth, latencyX=statusX-(latency?88*s:0);
    const float nameX=(icons?80.f:44.f)*s;
    const float osX=os?nameX+(latencyX-nameX)*.50f:latencyX;
    const float h=(prefs.compact?38.f:54.f)*s;
    auto* dl=ImGui::GetWindowDrawList();
    const auto top=ImGui::GetCursorScreenPos();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,2*s});
    label(tr("Device","设备"),top.x+nameX,top.y+15*s,osX-nameX,muted(),type.caption);
    if (os) label(tr("System","操作系统"),top.x+osX,top.y+15*s,latencyX-osX,muted(),type.caption);
    if (latency) label(tr("Latency","延迟"),top.x+latencyX,top.y+15*s,68*s,muted(),type.caption,1);
    label(tr("Status","状态"),top.x+statusX+8*s,top.y+15*s,statusWidth-8*s,muted(),type.caption);
    ImGui::Dummy({w,30*s});
    rule();
    int previous=-1;
    for (int i:visible) {
        auto& d=m.devices[i];
        const auto a=ImGui::GetCursorScreenPos();
        const float cy=a.y+h*.5f;
        const bool selected=m.current==i;
        ImGui::PushID(i);
        if (previous>=0 && !selected && previous!=m.current)
            dl->AddLine({a.x+10*s,a.y-s},{a.x+w-10*s,a.y-s},ink(ImGuiCol_Separator,HighContrast()?1.f:.46f));
        previous=i;
        if (row("device",{w,h},s,selected,39*s)) m.current=i;
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("%s  /  %s  /  %s",d.title,d.site,d.os);
        const auto color=selected?ink(ImGuiCol_CheckMark):ink();
        if (icons) {
            const ImVec2 center{a.x+58*s,cy};
            dl->AddCircleFilled(center,15*s,ink(ImGuiCol_CheckMark,HighContrast()?.26f:.10f));
            DrawIcon(dl,Icon::Monitor,center,16*s,ink(ImGuiCol_CheckMark));
        }
        const float nameY=cy-(prefs.compact?0.f:9*s);
        const float nameWidth=osX-nameX-6*s;
        label(d.title,a.x+nameX,nameY,nameWidth,color,type.strong);
        auto* face=type.strong?type.strong:ImGui::GetFont();
        const float titleWidth=face->CalcTextSizeA(face->FontSize,FLT_MAX,0,d.title).x;
        if (d.favorite && titleWidth+24*s<nameWidth)
            DrawIcon(dl,Icon::Star,{a.x+nameX+titleWidth+14*s,nameY},14*s,ink(ImGuiCol_CheckMark));
        if (!prefs.compact) {
            const char* secondary=prefs.showSystem&&!os ? d.os : d.site;
            label(secondary,a.x+nameX,cy+10*s,nameWidth,muted(),type.caption);
        }
        if (os) label(d.os,a.x+osX,cy,latencyX-osX-6*s,muted());
        if (latency) {
            const std::string value=d.online?std::to_string(d.latency)+" ms":"—";
            label(value.c_str(),a.x+latencyX,cy,68*s,d.online?ink():muted(),nullptr,1);
        }
        const int status=!d.online?0:prefs.alerts && d.latency>=prefs.threshold?2:1;
        ImGui::SetCursorScreenPos({a.x+statusX,cy-13*fontScale});
        Badge(states[status],kinds[status]);
        ImGui::SetCursorScreenPos({a.x+10*s,cy-14*fontScale});
        Checkbox("##pick",d.checked);
        ImGui::SetCursorScreenPos(a);
        ImGui::Dummy({w,h});
        ImGui::PopID();
    }
    ImGui::PopStyleVar();
}

inline void devices(Model& m,ice_glass::Theme&,float dpi,Type type={}) {
    using namespace caesarui;
    const float width=ImGui::GetContentRegionAvail().x;
    const auto& prefs=m.prefs;
    const int online=int(std::count_if(m.devices.begin(),m.devices.end(),[](const Device& d){return d.online;}));
    const auto origin=ImGui::GetCursorScreenPos();
    const char* workspace=prefs.workspace.empty()?tr("Untitled workspace","未命名工作区"):prefs.workspace.c_str();
    char totals[88]{};
    std::snprintf(totals,sizeof(totals),tr("%d online    /    %d offline","在线 %d 台    /    离线 %d 台"),
                  online,int(m.devices.size())-online);
    const float statWidth=ImGui::CalcTextSize(totals).x;
    const float nameWidth=(std::max)(0.f,width-statWidth-16*dpi);
    // Editable names can contain glyphs outside the display face's subset.
    label(workspace,origin.x,origin.y+13*dpi,nameWidth,ink());
    label(totals,origin.x+nameWidth,origin.y+13*dpi,width-nameWidth,muted(),type.caption,1);
    ImGui::Dummy({width,26*dpi});
    if (ImGui::IsItemHovered() && ImGui::CalcTextSize(workspace).x>nameWidth)
        ImGui::SetItemTooltip("%s",workspace);

    const char* filters[]={tr("All","全部"),tr("Online","在线"),tr("Offline","离线"),tr("Favorites","收藏")};
    const float group=(zh()?300.f:372.f)*dpi;
    const float searchWidth=width-group-ImGui::GetStyle().ItemSpacing.x;
    const bool singleRow=searchWidth>=245*dpi;
    SearchInput("##query",m.search,tr("Search by name, OS or ID","搜索设备、系统或编号"),singleRow?searchWidth:width);
    if (singleRow) ImGui::SameLine();
    if (width>=group) Segmented("filter",m.stateFilter,filters,4,singleRow?group:width);
    else Select("##filter",m.stateFilter,filters,4,width);

    std::vector<int> visible;
    for (int i=0;i<int(m.devices.size());++i) {
        const auto& d=m.devices[i];
        if ((m.stateFilter==1 && !d.online) || (m.stateFilter==2 && d.online) ||
            (m.stateFilter==3 && !d.favorite)) continue;
        if (contains(d.title,m.search) || contains(d.site,m.search) || contains(d.os,m.search))
            visible.push_back(i);
    }
    if (visible.empty()) {
        panel("empty",0,22*dpi,[&](float) {
            heading(tr("No matching devices","没有符合条件的设备"),Icon::Monitor,dpi,type);
            if (Button(tr("Clear filters###clear","清除筛选###clear"))) {m.search.clear();m.stateFilter=0;}
        });
        return;
    }
    if (std::find(visible.begin(),visible.end(),m.current)==visible.end()) m.current=visible.front();
    const bool wide=width>=758*dpi;
    panel("devices",wide?width-247*dpi:0.f,14*dpi,[&](float w) {
        const int checked=int(std::count_if(visible.begin(),visible.end(),[&](int i){return m.devices[i].checked;}));
        bool all=checked==int(visible.size());
        const float actions=(zh()?155.f:206.f)*dpi;
        char text[80]{};
        std::snprintf(text,sizeof(text),tr("Select all  (%d/%d)###all","全选  (%d/%d)###all"),checked,int(visible.size()));
        if (Checkbox(text,all)) for (int i:visible) m.devices[i].checked=all;
        const float remaining=w-ImGui::GetItemRectSize().x;
        if (remaining>=actions+8*dpi) ImGui::SameLine(0,remaining-actions);
        const char* commands[]={tr("Favorite","收藏"),tr("Unfavorite","取消收藏")};
        ImGui::BeginDisabled(checked==0);
        const int command=ButtonGroup("favorites",commands,2,{.width=(std::min)(w,actions),.size=Size::Small});
        ImGui::EndDisabled();
        if (command>=0) {
            for (int i:visible) if (m.devices[i].checked) {
                m.devices[i].favorite=command==0;
                m.devices[i].checked=false;
            }
            m.notice=command==0?Model::Notice::Added:Model::Notice::Removed;
            m.noticeCount=checked;
        }
        device_rows(m,visible,w,dpi,type);
        if (m.notice==Model::Notice::Added || m.notice==Model::Notice::Removed) {
            const bool added=m.notice==Model::Notice::Added;
            const char* format=added
                ?tr(m.noticeCount==1?"%d device added to favorites":"%d devices added to favorites","%d 台设备已收藏")
                :tr(m.noticeCount==1?"%d device removed from favorites":"%d devices removed from favorites","%d 台设备已取消收藏");
            ImGui::TextWrapped(format,m.noticeCount);
        } else if (m.noticeDevice && (m.notice==Model::Notice::Online || m.notice==Model::Notice::Offline)) {
            ImGui::TextWrapped(m.notice==Model::Notice::Online?tr("%s is online","%s 已上线"):tr("%s is offline","%s 已离线"),
                               m.noticeDevice);
        }
    });
    if (wide) ImGui::SameLine(0,15*dpi);
    panel("details",0,18*dpi,[&](float) {
        auto& d=m.devices[m.current];
        ImGui::PushID(m.current);
        heading(d.title,Icon::Monitor,dpi,type);
        rule();
        property(tr("ID","编号"),d.site,dpi);
        property(tr("System","系统"),d.os,dpi);
        const std::string value=d.online?std::to_string(d.latency)+" ms":tr("Disconnected","未连接");
        property(tr("Latency","延迟"),value.c_str(),dpi);
        rule();
        const bool previous=d.favorite;
        toggle("favorite",tr("Favorite","收藏"),d.favorite,dpi);
        if (previous!=d.favorite) m.notice=Model::Notice::None;
        const auto action=d.online?tr("Go offline###simulate","模拟离线###simulate"):tr("Go online###simulate","模拟上线###simulate");
        if (Button(action,{.variant=ButtonVariant::Secondary,.fullWidth=true})) {
            d.online=!d.online;
            m.notice=d.online?Model::Notice::Online:Model::Notice::Offline;
            m.noticeDevice=d.title;
        }
        ImGui::PopID();
    });
}

inline void file_mark(const FileEntry& file,ImVec2 at,float size) {
    using namespace caesarui;
    auto* dl=ImGui::GetWindowDrawList();
    if (file.kb<0) {
        const float u=size/24.f;
        dl->AddRectFilled({at.x-11*u,at.y-9*u},{at.x-u,at.y},ink(ImGuiCol_CheckMark),2.4f*u);
        dl->AddRectFilled({at.x-11*u,at.y-6*u},{at.x+11*u,at.y+9*u},ink(ImGuiCol_CheckMark),2.7f*u);
        dl->AddLine({at.x-9*u,at.y-3*u},{at.x+9*u,at.y-3*u},ink(ImGuiCol_ChildBg,.56f),u);
        return;
    }
    const std::string_view name=file.name;
    const auto glyph=name.ends_with(".mp4")?Icon::Play:
        name.ends_with(".png") || name.ends_with(".svg")?Icon::Palette:
        name.ends_with(".txt")?Icon::Terminal:Icon::Table;
    DrawIcon(dl,glyph,at,size,ink());
}

inline void file_manager(Desktop& desk,ice_glass::Theme&,float dpi,Type type={}) {
    using namespace caesarui;
    const float width=ImGui::GetContentRegionAvail().x;
    const bool wide=width>=625*dpi;
    const float sortWidth=(zh()?140:165)*dpi;
    const float controls=2*ImGui::GetFrameHeight()+2*ImGui::GetStyle().ItemSpacing.x;
    const bool single=width>=sortWidth+controls+ImGui::GetStyle().ItemSpacing.x+205*dpi;
    SearchInput("##filter",desk.filter,tr("Search this folder","搜索当前目录"),
                single?width-sortWidth-controls-ImGui::GetStyle().ItemSpacing.x:width);
    if (single) ImGui::SameLine();
    ImGui::SetNextItemWidth(single?sortWidth:(std::max)(1.f,width-controls));
    choice("##sort",&desk.sort,tr("Name (A-Z)\0Name (Z-A)\0Largest first\0","名称升序\0名称降序\0大小降序\0"));
    ImGui::SameLine();
    if (IconButton("grid",Icon::Grid,tr("Grid view","网格视图"),desk.grid)) desk.grid=true;
    ImGui::SameLine();
    if (IconButton("list",Icon::Table,tr("List view","列表视图"),!desk.grid)) desk.grid=false;

    if (wide) {
        panel("folders",178*dpi,12*dpi,[&](float w) {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,4*dpi});
            if (IconButton("expand",desk.foldersOpen?Icon::ChevronDown:Icon::Plus,
                           tr("Show or hide folders","展开或收起目录"),false,34*dpi))
                desk.foldersOpen=!desk.foldersOpen;
            ImGui::SameLine();
            if (nav("root",desk.files[0].name,Icon::Layers,dpi,desk.folder==0)) desk.navigate(0);
            if (desk.foldersOpen) {
                for (int i=1;i<int(desk.files.size());++i) {
                    const auto& file=desk.files[i];
                    if (file.kb>=0) continue;
                    ImGui::PushID(i);
                    const auto p=ImGui::GetCursorScreenPos();
                    if (row("folder",{w,36*dpi},dpi,desk.folder==i)) desk.navigate(i);
                    file_mark(file,{p.x+36*dpi,p.y+18*dpi},18*dpi);
                    label(file.name,p.x+54*dpi,p.y+18*dpi,w-58*dpi,ink());
                    ImGui::PopID();
                }
            }
            ImGui::PopStyleVar();
        });
        ImGui::SameLine(0,15*dpi);
    } else {
        std::array<const char*,12> names{};
        std::array<int,12> indices{};
        int current=0,count=0;
        for (int i=0;i<int(desk.files.size());++i) if (desk.files[i].kb<0) {
            if (desk.folder==i) current=count;
            names[count]=desk.files[i].name;
            indices[count++]=i;
        }
        if (Select("##folder",current,names.data(),count,width)) desk.navigate(indices[current]);
    }
    panel("catalog",0,16*dpi,[&](float w) {
        if (quiet_action("Studio")) desk.navigate(0);
        if (desk.folder!=0) {
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("/");
            ImGui::SameLine();
            ImGui::TextUnformatted(desk.files[desk.folder].name);
        }
        std::vector<int> list;
        for (int i=0;i<int(desk.files.size());++i)
            if (desk.files[i].parent==desk.folder && contains(desk.files[i].name,desk.filter)) list.push_back(i);
        std::sort(list.begin(),list.end(),[&](int a,int b) {
            const auto& x=desk.files[a];
            const auto& y=desk.files[b];
            if (x.pinned!=y.pinned) return x.pinned;
            if ((x.kb<0)!=(y.kb<0)) return x.kb<0;
            if (desk.sort==2 && x.kb!=y.kb) return x.kb>y.kb;
            const int order=std::string_view(x.name).compare(y.name);
            return desk.sort==1?order>0:order<0;
        });
        if (std::find(list.begin(),list.end(),desk.selected)==list.end()) desk.selected=-1;
        if (list.empty()) {
            ImGui::TextDisabled("%s",tr("No matching files","没有匹配的文件"));
            if (quiet_action(tr("Clear search###clear","清除搜索###clear"))) desk.filter.clear();
            return;
        }
        if (!desk.grid) {
            const auto p=ImGui::GetCursorScreenPos();
            label(tr("Name","名称"),p.x+46*dpi,p.y+10*dpi,w-140*dpi,muted(),type.caption);
            label(tr("Type or size","类型或大小"),p.x+w-100*dpi,p.y+10*dpi,88*dpi,muted(),type.caption,1);
            ImGui::Dummy({0,20*dpi});
            rule();
        }
        const ResponsiveGrid grid(w,145*dpi,desk.grid?4:1,(desk.grid?12.f:4.f)*dpi);
        const auto start=ImGui::GetCursorScreenPos();
        const float h=(desk.grid?115.f:47.f)*dpi;
        int open=-1;
        for (int index=0;index<int(list.size());++index) {
            const int i=list[index];
            auto& entry=desk.files[i];
            const auto p=grid.Position(start,index,h);
            const float cell=grid.cellWidth;
            const auto info=entry.kb<0?std::string(tr("Folder","目录")):std::to_string(entry.kb)+" KB";
            ImGui::PushID(i);
            ImGui::SetCursorScreenPos(p);
            if (row("file",{cell,h},dpi,i==desk.selected,0,desk.grid)) open=i;
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("%s",desk.path(i).c_str());
            if (desk.grid) {
                file_mark(entry,{p.x+cell*.5f,p.y+33*dpi},34*dpi);
                label(entry.name,p.x+8*dpi,p.y+69*dpi,cell-16*dpi,ink(),type.strong,.5f);
                label(info.c_str(),p.x+8*dpi,p.y+91*dpi,cell-16*dpi,muted(),type.caption,.5f);
            } else {
                file_mark(entry,{p.x+23*dpi,p.y+h*.5f},23*dpi);
                label(entry.name,p.x+46*dpi,p.y+h*.5f,cell-146*dpi,ink(),type.strong);
                label(info.c_str(),p.x+cell-90*dpi,p.y+h*.5f,78*dpi,muted(),nullptr,1);
            }
            if (entry.pinned) {
                const ImVec2 star=desk.grid?ImVec2{p.x+cell-17*dpi,p.y+17*dpi}:ImVec2{p.x+cell-94*dpi,p.y+h*.5f};
                DrawIcon(ImGui::GetWindowDrawList(),Icon::Star,star,16*dpi,ink(ImGuiCol_CheckMark));
            }
            const bool context=ImGui::IsItemFocused() && ImGui::Shortcut(ImGuiMod_Shift|ImGuiKey_F10);
            if (context || (ImGui::IsItemHovered() && ImGui::IsMouseReleased(1))) ImGui::OpenPopup("file.actions");
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,3*dpi});
            if (BeginPopover("file.actions",{212*dpi,141*dpi})) {
                if (nav("open",entry.kb<0?tr("Open folder","进入目录"):tr("Properties","显示属性"),Icon::ArrowUpRight,dpi)) {
                    open=i;
                    ImGui::CloseCurrentPopup();
                }
                if (nav("pin",entry.pinned?tr("Unpin","取消置顶"):tr("Pin","置顶"),Icon::Star,dpi)) {
                    entry.pinned=!entry.pinned;
                    ImGui::CloseCurrentPopup();
                }
                if (nav("copy",tr("Copy sample path","复制示例路径"),Icon::Copy,dpi)) {
                    ImGui::SetClipboardText(desk.path(i).c_str());
                    ImGui::CloseCurrentPopup();
                }
                EndPopover();
            }
            ImGui::PopStyleVar();
            ImGui::PopID();
        }
        ImGui::SetCursorScreenPos(start);
        ImGui::Dummy({w,grid.Height(int(list.size()),h)});
        if (open>=0) desk.navigate(open);
        if (desk.selected>=0) {
            auto& file=desk.files[desk.selected];
            rule();
            ImGui::TextWrapped("%s  /  %d KB",desk.path(desk.selected).c_str(),file.kb);
            if (quiet_action(file.pinned?tr("Unpin###pin","取消置顶###pin"):tr("Pin###pin","置顶###pin"))) file.pinned=!file.pinned;
            if (w>=210*dpi) ImGui::SameLine();
            if (quiet_action(tr("Copy path###copy-file","复制路径###copy-file"))) ImGui::SetClipboardText(desk.path(desk.selected).c_str());
        }
        rule();
        ImGui::PushStyleColor(ImGuiCol_Text,muted());
        ImGui::TextWrapped("%s",tr("Sample files in memory. Right-click or press Shift + F10 for actions.",
                                    "示例文件仅保存在内存中。右键或按 Shift + F10 查看操作。"));
        ImGui::PopStyleColor();
    });
}

inline void notifications(Model& model,ice_glass::Theme&,float dpi,Type type={}) {
    using namespace caesarui;
    auto& desk=model.desktop;
    const int unread=int(std::count_if(desk.messages.begin(),desk.messages.end(),[](const Message& m){return !m.read;}));
    const float width=ImGui::GetContentRegionAvail().x;
    char filter[80]{};
    std::snprintf(filter,sizeof(filter),tr("Unread only  (%d)###unread","只看未读  (%d)###unread"),unread);
    Switch(filter,desk.unreadOnly);
    const float remaining=width-ImGui::GetItemRectSize().x;
    const float markWidth=(zh()?136.f:160.f)*dpi;
    if (remaining>=markWidth+12*dpi) ImGui::SameLine(0,remaining-markWidth);
    if (Button(tr("Mark all as read###read-all","全部标为已读###read-all"),
               {.variant=ButtonVariant::Secondary,.size=Size::Small,.disabled=!unread,.width=markWidth}))
        for (auto& note:desk.messages) note.read=true;
    if (desk.unreadOnly && !unread) {
        panel("done",0,20*dpi,[&](float){heading(tr("You're all caught up.","已读完所有通知"),Icon::Check,dpi,type);});
        return;
    }

    for (bool today:{true,false}) {
        const auto show=[&](const Message& note){return note.today==today && !(note.read && desk.unreadOnly);};
        if (std::none_of(desk.messages.begin(),desk.messages.end(),show)) continue;
        panel(today?"today":"yesterday",0,16*dpi,[&](float w) {
            heading(today?tr("Today","今天"):tr("Yesterday","昨天"),Icon::Bell,dpi,type);
            const float actions=(zh()?190.f:232.f)*dpi;
            for (auto& note:desk.messages) {
                if (!show(note)) continue;
                rule();
                ImGui::PushID(&note);
                const auto p=ImGui::GetCursorScreenPos();
                const char* text=tr(note.en,note.cn);
                auto* font=!note.read && type.strong ? type.strong : ImGui::GetFont();
                const bool wide=w>=actions+172*dpi;
                const float textWidth=(std::max)(1.f,w-22*dpi-(wide?actions+12*dpi:0.f));
                const float lines=font->CalcTextSizeA(font->FontSize,FLT_MAX,textWidth,text).y;
                auto* dl=ImGui::GetWindowDrawList();
                const ImVec2 mark{p.x+6*dpi,p.y+12*dpi};
                if (note.read) DrawIcon(dl,Icon::Check,mark,14*dpi,muted());
                else dl->AddCircleFilled(mark,4*dpi,ink(ImGuiCol_CheckMark));
                dl->AddText(font,font->FontSize,{p.x+22*dpi,p.y+3*dpi},note.read?muted():ink(),text,nullptr,textWidth);
                label(note.time,p.x+22*dpi,p.y+lines+17*dpi,textWidth,muted(),type.caption);
                const float h=lines+30*dpi;
                const float buttonH=action_detail::Height(Size::Small);
                const float span=(std::min)(w,actions);
                const float y=wide?p.y+(h-buttonH)*.5f:p.y+h;
                ImGui::SetCursorScreenPos({p.x+w-span,y});
                const float buttonW=(span-8*dpi)*.5f;
                if (Button(note.read?tr("Mark unread###read","标为未读###read"):tr("Mark read###read","标为已读###read"),
                           {.variant=ButtonVariant::Ghost,.size=Size::Small,.width=buttonW})) note.read=!note.read;
                ImGui::SameLine(0,8*dpi);
                if (Button(tr("View device###view","查看设备###view"),{.variant=ButtonVariant::Text,.size=Size::Small,.width=buttonW})) {
                    note.read=true;
                    model.stateFilter=0;
                    model.search.clear();
                    model.current=note.device;
                    model.page=1;
                }
                ImGui::SetCursorScreenPos(p);
                ImGui::Dummy({w,h+(wide?0.f:buttonH)});
                ImGui::PopID();
            }
        });
    }
}

inline void draw(Model& state, float dpi, ice_glass::Theme& theme, Type type={}) {
    const char* pages[] = {tr("Settings", "设置中心"), tr("Devices", "设备管理"), tr("Files", "文件管理"), tr("Notifications", "通知中心")};
    if (!state.recording && !ImGui::GetIO().WantTextInput &&
        ImGui::Shortcut(state.prefs.mods | state.prefs.openDevices))
        state.page = 1;
    const float width = ImGui::GetContentRegionAvail().x;
    if (width >= (zh() ? 360.f : 456.f) * dpi)
        caesarui::Segmented("pages",state.page,pages,IM_ARRAYSIZE(pages),(std::min)(512.f*dpi,width));
    else {
        ImGui::SetNextItemWidth(-1);
        choice("##pages", &state.page, pages, IM_ARRAYSIZE(pages));
    }
    if (state.page != 0) state.recording = false;
    ImGui::Spacing();
    if (state.page == 0) settings(state, theme, dpi, type);
    else if (state.page == 1) devices(state, theme, dpi, type);
    else if (state.page == 2) file_manager(state.desktop, theme, dpi, type);
    else notifications(state, theme, dpi, type);
}

} // namespace caesar_gallery::templates

namespace caesar_gallery {
inline void templates_page(float dpi, ice_glass::Theme* theme = nullptr, ImFont* strong=nullptr, ImFont* caption=nullptr) {
    static templates::Model state;
    static ice_glass::Theme fallback;
    if (!theme) {
        fallback.begin_frame(dpi);
        theme = &fallback;
    }
    ImGui::PushID("caesar.templates");
    templates::draw(state, dpi, *theme, {strong,caption});
    ImGui::PopID();
}
} // namespace caesar_gallery
