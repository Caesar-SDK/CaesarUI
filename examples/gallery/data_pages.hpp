#pragma once
// Independent gallery scenes. Test data is deterministic; telemetry uses ImGui frame
// deltas and the CPU clock and deliberately does not report fabricated GPU timing.
#include <imgui.h>
#include "locale.hpp"
#include <caesarui/instruments.hpp>
#include <caesarui/data_table.hpp>
#include <caesarui/icons.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <cstring>
#include <numeric>
#include <string>
#include <vector>

namespace caesar_gallery {
namespace data_detail {
inline bool reduced = false;
inline ImFont *bold=nullptr, *captionFont=nullptr, *digits=nullptr;
inline int view=0, chartView=0, workload=0;
inline void space(float d) { ImGui::Dummy({0,4*d}); }
inline ImU32 ink(ImGuiCol c, float a = 1.f) { return ImGui::GetColorU32(c, a); }
inline float width() { return (std::max)(1.f, ImGui::GetContentRegionAvail().x); }
inline float body_height(float d) {
    return std::clamp(ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing()*1.5f, 200*d, 500*d);
}
inline void accent(const char* text) { ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark), "%s", text); }
inline bool mode_select(const char* id, int* selected, const char* options, float d) {
    std::array<const char*,16> names{};
    int count=0;
    for (const char* p=options; *p && count<int(names.size()); p+=std::strlen(p)+1)
        names[count++]=p;
    return caesarui::Select(id,*selected,names.data(),count,(std::min)(width(),246*d),reduced);
}

// Keep ImGuiTextFilter's familiar comma and minus syntax. A too-long UTF-8
// expression stays editable and never replaces the last valid filter.
inline bool filter_field(const char* id,const char* hint,std::string& query,
                         ImGuiTextFilter& filter,float w) {
    const auto limit=sizeof filter.InputBuf;
    const auto* error=query.size()>=limit ? tr("Use at most 255 bytes.","筛选条件不能超过 255 字节。") : nullptr;
    if (!caesarui::InputText(id,query,{.hint=hint,.error=error,.width=w,.clearable=true,.search=true,
                                       .reducedMotion=reduced}) || query.size()>=limit) return false;
    std::memcpy(filter.InputBuf,query.c_str(),query.size()+1);
    filter.Build();
    return true;
}
inline void surface(ImVec2 a, ImVec2 b, float d, bool glass = false) {
    caesarui::GlassSurface(ImGui::GetWindowDrawList(),a,b,(glass?15.f:16.f)*d,
                           ink(ImGuiCol_FrameBg,.54f),ink(ImGuiCol_Border,.58f),0,0,.34f,caesarui::SurfacePart::Panel);
}

struct Record {
    int id = 0;
    char name[48]{};
    bool edited = false;
    int state = 0;
    int count = 0;
};
inline const char* state_name(int v) {
    const char* names[] = {tr("Ready","已就绪"),tr("Queued","排队中"),tr("Review","待审核")};
    return names[v];
}
struct Records {
    std::array<Record,512> all{};
    std::vector<int> order;
    ImGuiTextFilter filter;
    std::string query;
    caesarui::TableState table;
    int status = 0, sort = 1;
    bool descending = false, dirty = true;
    bool chinese = zh();
    // Only translate built-in names. Never replace text the user has edited.
    void translate_names() {
        chinese=zh();
        const char* groups[] = {
            tr("Atlas","星图"),tr("Cobalt","钴蓝"),tr("Cirrus","卷云"),tr("Eclipse","日食"),
            tr("Halo","光晕"),tr("Lunar","月色"),tr("Nimbus","雨云"),tr("Sierra","山脊")
        };
        for (int i=0; i<int(all.size()); ++i) {
            auto& r=all[i];
            if (!r.edited) std::snprintf(r.name,sizeof r.name,"%s %03d",groups[i%8],i/8+1);
        }
        dirty=true;
    }
    Records() {
        translate_names();
        for (int i=0; i<int(all.size()); ++i) {
            auto& r = all[i];
            r.id = 1001+i; r.state = (i*17)%3; r.count = 10+(i*73+381)%970;
        }
        order.reserve(all.size());
    }
    void rebuild() {
        order.clear();
        for (int i=0; i<int(all.size()); ++i) {
            const auto& row = all[i];
            if ((status==0 || row.state==status-1) && filter.PassFilter(row.name)) order.push_back(i);
        }
        std::sort(order.begin(), order.end(), [this](int a, int b) {
            const auto& x=all[a]; const auto& y=all[b];
            int cmp = sort==0 ? std::strcmp(x.name,y.name) : sort==2 ? std::strcmp(state_name(x.state),state_name(y.state)) :
                      sort==3 ? x.count-y.count : x.id-y.id;
            if (!cmp) cmp=x.id-y.id;
            return descending ? cmp>0 : cmp<0;
        });
        if (!order.empty() && std::find(order.begin(),order.end(),table.selected)==order.end()) table.selected=order.front();
        dirty = false;
    }
};
inline void folder(const caesarui::TableCell& c,float d,float inset=0) {
    if (c.width<inset+24*d) return;
    auto* dl=ImGui::GetWindowDrawList();
    const float x=c.origin.x+inset, y=c.MidY();
    const auto bg=ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    const auto face=caesarui::component_detail::Mix(bg,ImVec4(1,1,1,1),.18f);
    dl->AddRectFilled({x,y-8.5f*d},{x+10*d,y},ink(ImGuiCol_CheckMark,.62f),2.6f*d);
    dl->AddRectFilled({x,y-6*d},{x+21*d,y+7*d},ink(ImGuiCol_CheckMark,.62f),3*d);
    dl->AddRectFilled({x,y-3.5f*d},{x+21*d,y+8*d},ImGui::GetColorU32(face),2.7f*d);
    dl->AddLine({x+2*d,y-3.5f*d},{x+19*d,y-3.5f*d},IM_COL32(255,255,255,150),d);
}
inline void numeric(const caesarui::TableCell& c,int n,const char* format="%d",bool secondary=false) {
    char value[32]; std::snprintf(value,sizeof value,format,n);
    if (digits) ImGui::PushFont(digits);
    c.Text(value,ink(ImGuiCol_Text,secondary&&!caesarui::HighContrast()?.70f:1.f));
    if (digits) ImGui::PopFont();
}
inline float fit_rows(float d,float row,int maxRows=16) {
    const float h=ImGui::GetContentRegionAvail().y-36*d;
    const float extra=std::round((std::max)(ImGui::GetFrameHeight(),36*d))+2*std::round(7*d);
    return extra+row*std::clamp(std::floor((h-extra)/row),3.f,float(maxRows));
}
inline void grid(float d) {
    static Records r;
    if (r.chinese!=zh()) r.translate_names();
    const float w=width(),gap=ImGui::GetStyle().ItemSpacing.x;
    const bool split=w>360*d;
    const char* quick=tr("Double-click a row or press F2 to rename","双击行或按 F2 重命名");
    const float hint=ImGui::CalcTextSize(quick).x;
    const bool showHint=w>hint+530*d;
    const float searchWidth=split?(showHint?(std::min)(w-188*d-hint,390*d):w-154*d-gap):w;
    bool filtering=filter_field("##Find",tr("Search collections","搜索集合"),r.query,r.filter,searchWidth);
    ImGui::SetItemTooltip("%s",tr("Separate terms with a comma. Prefix with - to exclude.","用英文逗号分隔多个名称，在名称前加 - 可排除该项。"));
    if (split) ImGui::SameLine();
    const char* states[]={tr("All states","全部状态"),state_name(0),state_name(1),state_name(2)};
    filtering |= caesarui::Select("##Status",r.status,states,4,split?154*d:w,reduced);
    if (showHint) {
        ImGui::SameLine(0,(std::max)(gap,w-searchWidth-gap-154*d-hint));
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(caesarui::component_detail::Fade(ImGui::GetStyleColorVec4(ImGuiCol_Text),.68f),"%s",quick);
    }
    r.dirty|=filtering;
    if (r.dirty) r.rebuild();
    space(d);
    const caesarui::DataColumn fields[]={
        {tr("Collection","集合名称"),4.3f},{tr("ID","编号"),1.45f},
        {tr("Status","状态"),2.1f},{tr("Items","条目数"),1.3f,true}
    };
    if (r.order.empty()) {
        r.table.editing=-1;
        ImGui::Dummy({0,35*d});
        const auto msg=tr("No matching collections","没有匹配的集合");
        const float x=ImGui::GetCursorPosX();
        ImGui::SetCursorPosX(x+(std::max)(0.f,(w-ImGui::CalcTextSize(msg).x)*.5f));
        ImGui::TextUnformatted(msg);
        ImGui::SetCursorPosX(x+(std::max)(0.f,(w-150*d)*.5f));
        if (caesarui::Button(tr("Clear filters###resetFilters","清除筛选###resetFilters"),{.width=150*d})) {
            r.filter.Clear(); r.query.clear(); r.status=0; r.dirty=true;
        }
        return;
    }
    const float row=std::round(ImGui::GetFrameHeight()+12*d);
    const auto result=caesarui::DataTable("##collections",fields,4,int(r.order.size()),r.table,
        [](int n){return r.order[n];},[&](const caesarui::TableCell& c) {
            auto& item=r.all[c.key];
            switch (c.column) {
                case 0:
                    if (c.width>70*d) folder(c,d);
                    if (c.EditableText(item.name,sizeof item.name,c.width>70*d?33*d:0)) item.edited=true;
                    break;
                case 1: numeric(c,item.id,"#%d",true); break;
                case 2: {
                    constexpr caesarui::Severity tones[]={caesarui::Severity::Success,caesarui::Severity::Info,caesarui::Severity::Warning};
                    c.Status(state_name(item.state),tones[item.state]); break;
                }
                case 3: numeric(c,item.count); break;
            }
        },{.height=fit_rows(d,row),.rowHeight=row,.minWidth=555*d,.defaultSort=1,.editColumn=0,.resetScroll=filtering});
    if (result.sortChanged) { r.sort=r.table.sortColumn; r.descending=r.table.descending; }
    r.dirty |= result.sortChanged || result.edited>=0;
    if (captionFont) ImGui::PushFont(captionFont);
    ImGui::Indent(10*d);
    ImGui::TextDisabled(tr("%d of %d collections","显示 %d 个集合，共 %d 个"),int(r.order.size()),int(r.all.size()));
    if (w>360*d && r.table.selected>=0) {
        char sel[84];
        std::snprintf(sel,sizeof sel,tr("Selected   #%d","已选中   #%d"),r.all[r.table.selected].id);
        ImGui::SameLine(0,(std::max)(gap,width()-ImGui::GetItemRectSize().x-ImGui::CalcTextSize(sel).x-12*d));
        ImGui::TextDisabled("%s",sel);
    }
    ImGui::Unindent(10*d);
    if (captionFont) ImGui::PopFont();
}
inline int list(int rows,float height) {
    static caesarui::TableState t;
    const float d=caesarui::component_detail::Scale();
    const caesarui::DataColumn cols[]={{tr("Sequence","序号"),1},{tr("Frame","帧编号"),2},{tr("Time at 60 fps","时间（60 帧/秒）"),1.6f,true}};
    return caesarui::DataTable("##virtual",cols,3,rows,t,[](int n){return n;},[&](const caesarui::TableCell& c) {
        const int frame=(c.row+1)*12;
        if (c.column==0) numeric(c,c.row+1,"%05d",true);
        if (c.column==1) {
            caesarui::DrawIcon(ImGui::GetWindowDrawList(),caesarui::Icon::Play,{c.origin.x+8*d,c.MidY()},17*d,ink(ImGuiCol_CheckMark));
            char buf[40];std::snprintf(buf,sizeof buf,tr("Frame %06d","第 %06d 帧"),frame); c.Text(buf,0,26*d);
        }
        if (c.column==2) {
            char buf[40];std::snprintf(buf,sizeof buf,"%02d:%02d.%d",frame/3600,frame/60%60,frame%60/6);
            if (digits) ImGui::PushFont(digits);
            c.Text(buf);
            if (digits) ImGui::PopFont();
        }
    },{.height=height,.minWidth=426*d,.sortable=false,.reorderable=false}).submitted;
}
inline void tree(float d) {
    static caesarui::TableState t;
    static bool open[]={true,false,false};
    const char* names[]={tr("Library","资料库"),tr("Snapshots","快照"),tr("Exports","导出文件")};
    const char* children[]={tr("Originals","原始文件"),tr("Previews","预览文件"),tr("Archive","归档文件")};
    int keys[12]{},n=0;
    for (int i=0;i<3;++i) {
        keys[n++]=i*4;
        if (open[i]) for (int j=1;j<=3;++j) keys[n++]=i*4+j;
    }
    const caesarui::DataColumn cols[]={{tr("Folder","文件夹"),3},{tr("Samples","样本数"),1,true}};
    const float rh=std::round(ImGui::GetFrameHeight()+10*d);
    int toggle=-1;
    caesarui::DataTable("##files",cols,2,n,t,[&](int row){return keys[row];},[&](const caesarui::TableCell& c) {
        const int i=c.key/4,j=c.key%4;
        if (c.column) { numeric(c,(j?j*10:60)*(i+1)); return; }
        auto* dl=ImGui::GetWindowDrawList();
        if (!j) {
            const float x=c.origin.x+7*d,y=c.MidY();
            if (c.hovered && ImGui::IsMouseHoveringRect({x-13*d,c.origin.y},{x+13*d,c.origin.y+c.height})) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                if (ImGui::IsMouseClicked(0) && !ImGui::IsMouseDoubleClicked(0)) toggle=i;
            } else if (c.activated) toggle=i;
            if (open[i]) caesarui::DrawIcon(dl,caesarui::Icon::ChevronDown,{x,y},17*d,ink(ImGuiCol_Text));
            else {
                dl->AddLine({x-2*d,y-4*d},{x+2*d,y},ink(ImGuiCol_Text),1.5f*d);
                dl->AddLine({x+2*d,y},{x-2*d,y+4*d},ink(ImGuiCol_Text),1.5f*d);
            }
            folder(c,d,24*d); c.Text(names[i],0,56*d);
        } else {
            dl->AddLine({c.origin.x+34*d,c.origin.y},{c.origin.x+34*d,j==3?c.MidY():c.origin.y+c.height},ink(ImGuiCol_Border),d);
            dl->AddLine({c.origin.x+34*d,c.MidY()},{c.origin.x+48*d,c.MidY()},ink(ImGuiCol_Border),d);
            caesarui::DrawIcon(dl,caesarui::Icon::Layers,{c.origin.x+66*d,c.MidY()},19*d,ink(ImGuiCol_Text,.73f));
            c.Text(children[j-1],0,86*d);
        }
    },{.height=fit_rows(d,rh,n),.rowHeight=rh,.minWidth=375*d,.sortable=false,.reorderable=false});
    if (toggle>=0) open[toggle]=!open[toggle];
    if (t.selected>=0 && t.selected%4) ImGui::TextDisabled("%s   /   %s",names[t.selected/4],children[t.selected%4-1]);
    else ImGui::TextDisabled("%s",tr("Double-click a folder or press Enter to expand it.","双击文件夹或按回车键展开与收起。"));
}
inline void calendar(float d) {
    using namespace std::chrono;
    static year_month_day date=[] {
        const auto now=std::time(nullptr);
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local,&now);
#else
        localtime_r(&now,&local);
#endif
        return year{1900+local.tm_year}/month{unsigned(local.tm_mon+1)}/day{unsigned(local.tm_mday)};
    }();
    const float w=width(),gap=16*d;
    const bool columns=w>=704*d;
    const float cw=columns?std::floor(w*.54f):w;
    const float cell=std::floor((cw-36*d)/7);
    const float rowH=(std::min)(46*d,(std::max)(34*d,cell));
    const float h=122*d+rowH*6;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{18*d,18*d});
    if (caesarui::BeginMaterialChild("month",{cw,h},ImGuiChildFlags_Borders)) {
        auto a=ImGui::GetCursorScreenPos();
        char title[64]; std::snprintf(title,sizeof title,tr("%04d   /   %02u","%04d 年  %u 月"),int(date.year()),unsigned(date.month()));
        auto* dl=ImGui::GetWindowDrawList();
        if (bold) ImGui::PushFont(bold);
        dl->AddText({a.x,a.y+9*d},ink(ImGuiCol_Text),title);
        if (bold) ImGui::PopFont();
        for (int dir:{-1,1}) {
            ImGui::SetCursorScreenPos({a.x+width()-(dir<0?74:34)*d,a.y});
            const char* id=dir<0?"##prev":"##next";
            ImGui::BeginDisabled((dir<0 && date.year()==year{1} && date.month()==January) ||
                                 (dir>0 && date.year()==year{9999} && date.month()==December));
            if (ImGui::InvisibleButton(id,{34*d,34*d},ImGuiButtonFlags_EnableNav))
                date=date.year()/date.month()/day{1}+months{dir};
            const auto p=ImGui::GetItemRectMin();
            const ImVec2 m{p.x+17*d,p.y+17*d};
            dl->AddCircleFilled(m,16*d,ink(ImGui::IsItemHovered()?ImGuiCol_Header:ImGuiCol_FrameBg));
            for (int v:{-1,1}) dl->AddLine({m.x+dir*2*d,m.y},{m.x-dir*2*d,m.y+5*v*d},ink(ImGuiCol_Text),1.6f*d);
            ImGui::SetItemTooltip("%s",dir<0?tr("Previous month","上个月"):tr("Next month","下个月"));
            ImGui::EndDisabled();
            ImGui::SetCursorScreenPos(a);
        }
        const auto first=date.year()/date.month()/day{1};
        const int offset=int(weekday{sys_days{first}}.iso_encoding())-1;
        const int count=int(unsigned((date.year()/date.month()/last).day()));
        const char* wd[]={tr("Mon","一"),tr("Tue","二"),tr("Wed","三"),tr("Thu","四"),tr("Fri","五"),tr("Sat","六"),tr("Sun","日")};
        for (int i=0;i<7;++i) caesarui::table_detail::Label(wd[i],
            {a.x+(i+.5f)*cell-ImGui::CalcTextSize(wd[i]).x*.5f,a.y+62*d},cell,ink(ImGuiCol_Text,.68f),false);
        for (int i=0;i<count;++i) {
            int k=i+offset;
            const float side=(std::min)(cell-2*d,rowH-4*d);
            const ImVec2 m{a.x+(k%7+.5f)*cell,a.y+82*d+(k/7+.5f)*rowH};
            ImGui::SetCursorScreenPos({m.x-.5f*side,m.y-.5f*side});
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("##day",{side,side},ImGuiButtonFlags_EnableNav))
                date=date.year()/date.month()/day{unsigned(i+1)};
            const bool sel=unsigned(date.day())==unsigned(i+1);
            if (sel || ImGui::IsItemHovered()) dl->AddCircleFilled(m,side*.49f,ink(sel?ImGuiCol_CheckMark:ImGuiCol_FrameBgHovered));
            char name[8];std::snprintf(name,sizeof name,"%d",i+1);
            const auto color=sel?ImGui::GetColorU32(caesarui::component_detail::Ink(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))):ink(ImGuiCol_Text);
            caesarui::table_detail::Label(name,{m.x-ImGui::CalcTextSize(name).x*.5f,m.y},cell,color,false);
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    if (columns) ImGui::SameLine(0,gap);
    if (caesarui::BeginMaterialChild("events",{0,columns?h:310*d},ImGuiChildFlags_Borders)) {
        if (bold) ImGui::PushFont(bold);
        ImGui::TextUnformatted(tr("Timeline","时间线"));
        if (bold) ImGui::PopFont();
        ImGui::TextDisabled(tr("%04d-%02u-%02u   /   Sample events","%04d-%02u-%02u   /   示例事件"),int(date.year()),unsigned(date.month()),unsigned(date.day()));
        const char* events[]={tr("Source connected","已连接数据源"),tr("Preview generated","已生成预览"),tr("Review completed","已完成审核")};
        const char* times[]={"08:45","09:20","11:15"};
        const auto a=ImGui::GetCursorScreenPos();
        auto* dl=ImGui::GetWindowDrawList();
        for (int i=0;i<3;++i) {
            const ImVec2 p{a.x+11*d,a.y+(39+68*i)*d};
            if (i<2) dl->AddLine({p.x,p.y+9*d},{p.x,p.y+59*d},ink(ImGuiCol_Border),1.5f*d);
            dl->AddCircleFilled(p,9*d,ink(ImGuiCol_CheckMark,.14f));
            dl->AddCircleFilled(p,4*d,ink(ImGuiCol_CheckMark));
            dl->AddText({p.x+23*d,p.y-8*d},ink(ImGuiCol_Text),events[i]);
            dl->AddText({p.x+23*d,p.y+15*d},ink(ImGuiCol_Text,.68f),times[i]);
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}
// Self-contained vector postcards. The texture toggle exercises ImGui::Image
// with the actual host atlas, including on renderers without the DX11 backdrop.
inline void postcard(int index, ImVec2 size) {
    const auto a=ImGui::GetCursorScreenPos();
    const ImVec2 b{a.x+size.x,a.y+size.y};
    ImGui::Dummy(size);
    if (!ImGui::IsItemVisible()) return;
    auto* dl=ImGui::GetWindowDrawList();
    const ImU32 sky[]={IM_COL32(60,104,170,255),IM_COL32(91,68,122,255),IM_COL32(19,33,84,255),IM_COL32(5,97,116,255)};
    const ImU32 haze[]={IM_COL32(255,223,188,255),IM_COL32(255,171,119,255),IM_COL32(149,142,239,255),IM_COL32(180,243,222,255)};
    const ImU32 ground[]={IM_COL32(21,48,84,255),IM_COL32(60,31,67,255),IM_COL32(10,17,49,255),IM_COL32(8,57,69,255)};
    const auto mix=[](ImU32 l,ImU32 r,float t) {
        return ImGui::ColorConvertFloat4ToU32(caesarui::component_detail::Mix(
            ImGui::ColorConvertU32ToFloat4(l),ImGui::ColorConvertU32ToFloat4(r),t));
    };
    const float w=size.x,h=size.y,rad=h*.06f;
    const int start=dl->VtxBuffer.Size;
    dl->AddRectFilled(a,b,IM_COL32_WHITE,rad);
    for (int j=start;j<dl->VtxBuffer.Size;++j) {
        auto& p=dl->VtxBuffer[j];
        p.col=(p.col&IM_COL32_A_MASK)|(mix(sky[index],haze[index],(p.pos.y-a.y)/h)&~IM_COL32_A_MASK);
    }
    const ImVec2 sun{a.x+w*(.72f-index*.13f),a.y+h*.37f};
    for (int j=12;j>0;--j) dl->AddCircleFilled(sun,h*(.10f+j*.016f),IM_COL32(255,241,206,6));
    dl->AddCircleFilled(sun,h*.102f,index==2?IM_COL32(226,227,255,255):IM_COL32(255,245,217,255));
    const auto flags=dl->Flags;
    // Neighbouring strips share an edge. Antialias only the outer ridge.
    dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    for (int k=0;k<5;++k) {
        const auto ridge=[&](float t) {
            float y=.51f+k*.095f+.07f*std::sin(10*t+index+k*1.8f)+.026f*std::sin(21*t+k)+.012f*std::sin(54*t+index+k*2);
            return ImVec2{a.x+t*w,a.y+h*(std::min)(.91f,y)};
        };
        const ImU32 fill=mix(haze[index],ground[index],.35f+.16f*k);
        for(int j=0;j<112;++j) {
            auto l=ridge(j/112.f),r=ridge((j+1)/112.f);
            dl->AddQuadFilled(l,r,{r.x,b.y-rad},{l.x,b.y-rad},fill);
            dl->AddLine(l,r,fill,1.f);
        }
    }
    dl->Flags=flags;
    dl->AddRectFilled({a.x,b.y-rad-1},b,mix(haze[index],ground[index],.99f),rad,ImDrawFlags_RoundCornersBottom);
}
inline void gallery(float d) {
    static int active=0; static bool texture=false;
    auto* atlas=ImGui::GetIO().Fonts;
    const bool hasAtlas=atlas->TexID && atlas->TexWidth && atlas->TexHeight;
    const char* scenes[]={tr("First light","晨曦"),tr("Sunset","日落"),tr("Moonrise","月升"),tr("Sea mist","海雾")};
    const float w=width();
    auto sample=[&](int i,ImVec2 s) {
        if (!texture || !hasAtlas) { postcard(i,s); return; }
        const float uv=(std::min)(.5f,float(atlas->TexHeight)/float(atlas->TexWidth)*.5f*s.x/s.y);
        float u=(i%2)*(1-uv),v=(i/2)*.5f;
        ImGui::Image(atlas->TexID,s,{u,v},{u+uv,v+uv*float(atlas->TexWidth)/float(atlas->TexHeight)*s.y/s.x});
    };
    if (hasAtlas) caesarui::Switch(tr("Font atlas###atlas","字体图集###atlas"),texture);
    if (w>440*d && hasAtlas) ImGui::SameLine();
    ImGui::TextDisabled("%s    /    %d   ·   4",texture?tr("Region","区域"):scenes[active],active+1);
    const ImVec2 canvas{w,(std::min)(w*.46f,288*d)};
    sample(active,canvas);
    if (ImGui::IsItemClicked()) ImGui::OpenPopup("Image preview");
    if (ImGui::BeginPopup("Image preview")) {
        float big=ImGui::GetIO().DisplaySize.x*.8f;
        sample(active,{big,(std::min)(big*.5f,ImGui::GetIO().DisplaySize.y*.68f)});
        if (caesarui::Button(tr("Close###closeImage","关闭###closeImage"))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    const float thumb=(std::max)(4.f,(w-3*ImGui::GetStyle().ItemSpacing.x)*.25f);
    for (int i=0;i<4;++i) {
        if (i) ImGui::SameLine();
        ImGui::PushID(i);
        const auto p=ImGui::GetCursorScreenPos();
        const ImVec2 sz{thumb,(std::min)(thumb*.52f,78*d)};
        sample(i,sz);
        ImGui::SetCursorScreenPos(p);
        if (ImGui::InvisibleButton("##select",sz,ImGuiButtonFlags_EnableNav)) active=i;
        if (active==i || ImGui::IsItemHovered())
            ImGui::GetWindowDrawList()->AddRect({p.x-2*d,p.y-2*d},{p.x+sz.x+2*d,p.y+sz.y+2*d},ink(ImGuiCol_CheckMark),sz.y*.06f+2*d,0,2*d);
        ImGui::PopID();
    }
    if (caesarui::Button(tr("Previous###prev","上一张###prev"),{.size=caesarui::Size::Small})) active=(active+3)%4;
    ImGui::SameLine();
    if (caesarui::Button(tr("Next###next","下一张###next"),{.size=caesarui::Size::Small})) active=(active+1)%4;
}
inline void logs(float d) {
    static std::vector<int> entries{-1,-2}; // Negative IDs are sample messages; other entries store frame numbers.
    static ImGuiTextFilter filter;
    if (caesarui::Button(tr("Add event###addEvent","添加事件###addEvent"),{.variant=caesarui::ButtonVariant::Primary})) {
        if (entries.size()==1000) entries.erase(entries.begin());
        entries.push_back(ImGui::GetFrameCount());
    }
    ImGui::SameLine(); if (caesarui::Button(tr("Clear###clearLog","清空###clearLog"))) entries.clear();
    static std::string query;
    filter_field("##logfilter",tr("Filter messages...","筛选日志…"),query,filter,width());
    std::vector<int> matches;
    auto message=[](int frame,char (&line)[128]) {
        if (frame<0) std::snprintf(line,sizeof line,"%s",frame==-1?tr("Sample log","示例日志"):tr("No collection selected","尚未选择集合"));
        else std::snprintf(line,sizeof line,tr("Action at frame %d","操作发生在第 %d 帧"),frame);
    };
    char entry[128];
    for (int frame:entries) {
        message(frame,entry);
        char full[160];
        std::snprintf(full,sizeof full,"%s %s",frame==-2?tr("[WARN]","[警告]"):tr("[INFO]","[信息]"),entry);
        if (filter.PassFilter(full)) matches.push_back(frame);
    }
    if (matches.empty()) ImGui::TextDisabled("%s",tr("No matching events","暂无匹配事件"));
    else {
        static caesarui::TableState t;
        const caesarui::DataColumn cols[]={{tr("Level","级别"),1},{tr("Message","消息"),3}};
        caesarui::DataTable("##log",cols,2,int(matches.size()),t,[](int n){return n;},[&](const caesarui::TableCell& c){
            const int frame=matches[c.row]; const bool warn=frame==-2;
            if (!c.column) c.Status(warn?tr("Warning","警告"):tr("Info","信息"),warn?caesarui::Severity::Warning:caesarui::Severity::Info);
            else { message(frame,entry); c.Text(entry); }
        },{.height=157*d,.rowHeight=44*d,.minWidth=430*d,.sortable=false,.reorderable=false});
    }
    space(d);
    if (bold) ImGui::PushFont(bold);
    ImGui::TextUnformatted(tr("Markdown preview","Markdown 预览"));
    if (bold) ImGui::PopFont();
    static char doc[512]{};
    static bool edited=false;
    if (!edited) {
        const char* sample=tr("# Collection\n- Filter by name\n- Select a row\n```\nImGui::Text(\"Ready\");\n```",
            "# 集合\n- 按名称筛选\n- 选择一行\n```\nImGui::Text(\"已就绪\");\n```");
        std::snprintf(doc,sizeof doc,"%s",sample);
    }
    const bool wide=width()>570*d;
    const auto editor=ImGui::GetCursorScreenPos();
    const float editorW=wide?width()*.5f:(std::max)(1.f,width()-1);
    const bool styled=caesarui::PaintPart(ImGui::GetWindowDrawList(),editor,{editor.x+editorW,editor.y+169*d},
        ImGui::GetStyle().FrameRounding,ink(ImGuiCol_FrameBg),caesarui::SurfacePart::Body);
    if(styled)ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0,0,0,0));
    if (ImGui::InputTextMultiline("##markdown",doc,sizeof doc,{wide?width()*.5f:-1,169*d})) edited=true;
    if(styled)ImGui::PopStyleColor();
    if (wide) ImGui::SameLine();
    if (caesarui::BeginMaterialChild("##rendered",{0,169*d},ImGuiChildFlags_Borders)) {
        bool code=false;
        const std::string md{doc};
        for (size_t pos=0;pos<md.size();) {
            const auto end=md.find('\n',pos);
            const std::string line=md.substr(pos,end-pos);
            if (line.starts_with("```")) code=!code;
            else if (code) { ImGui::Indent(12*d); accent(line.c_str()); ImGui::Unindent(12*d); }
            else if (line.starts_with("# ")) ImGui::SeparatorText(line.c_str()+2);
            else if (line.starts_with("- ")) ImGui::BulletText("%s",line.c_str()+2);
            else ImGui::TextWrapped("%s",line.c_str());
            if (end==std::string::npos) break;
            pos=end+1;
        }
    }
    ImGui::EndChild();
}
inline void skeleton(float d) {
    static bool loading=true;
    caesarui::Checkbox(tr("Loading###loading","加载中###loading"),loading,false,reduced);
    if (!loading) { ImGui::TextDisabled("%s",tr("No collections to display","暂无集合")); return; }
    const float w=width();
    for (int i=0;i<4;++i) {
        auto p=ImGui::GetCursorScreenPos();
        auto* dl=ImGui::GetWindowDrawList();
        const float k=reduced?.38f:.38f+.16f*std::sin(float(ImGui::GetTime())*3-i*.4f);
        dl->AddCircleFilled({p.x+20*d,p.y+20*d},19*d,ink(ImGuiCol_TextDisabled,k));
        for (int j=0;j<2;++j) if (w>60*d)
            dl->AddRectFilled({p.x+54*d,p.y+(5+18*j)*d},{p.x+54*d+(w-54*d)*(j?.43f:.68f),p.y+(15+18*j)*d},ink(ImGuiCol_TextDisabled,k),5*d);
        ImGui::Dummy({w,48*d});
    }
}
} // namespace data_detail
inline void set_data_theme(ice_glass::Theme*,bool reduced_motion=false,ImFont* strong=nullptr,ImFont* caption=nullptr,ImFont* mono=nullptr) {
    data_detail::bold=strong; data_detail::captionFont=caption; data_detail::digits=mono;
    data_detail::reduced=reduced_motion;
}
inline void data_page(float dpi) {
    using namespace data_detail;
    ImGui::PushID("data_page");
    int& scene=view;
    const char* tabs[]={tr("Table","表格"),tr("Virtual list","虚拟列表"),tr("Folders","树形表格"),tr("Calendar","日历与时间线"),tr("Carousel","图片轮播"),tr("Logs","日志与文档"),tr("Loading","加载与空状态")};
    if (width()>=(zh()?795.f:740.f)*dpi) caesarui::Segmented("##view",scene,tabs,7,width(),reduced);
    else caesarui::Select("##view",scene,tabs,7,width(),reduced);
    space(dpi);
    switch(scene) {
        case 0: grid(dpi); break;
        case 1: { const int rows=list(10000,fit_rows(dpi,std::round(ImGui::GetFrameHeight()+12*dpi))); ImGui::TextDisabled(tr("%d submitted / 10,000","本帧提交 %d 行，共 10,000 行"),rows); break; }
        case 2: tree(dpi); break;
        case 3: calendar(dpi); break;
        case 4: gallery(dpi); break;
        case 5: logs(dpi); break;
        default: skeleton(dpi); break;
    }
    ImGui::PopID();
}


namespace data_detail {
constexpr float tau = 6.28318530718f;
enum class Plot { Area, Line, Bars, Spark, Wave };
struct History {
    std::array<float,120> samples{};
    int length=0, last=-1;
    void tick() {
        const int frame=ImGui::GetFrameCount();
        if (frame==last) return;
        if (frame!=last+1) length=0; // don't connect samples across hidden pages
        last=frame;
        const float dt=ImGui::GetIO().DeltaTime;
        if (dt<=0 || !std::isfinite(dt)) return;
        if (length==int(samples.size())) {
            std::move(samples.begin()+1,samples.end(),samples.begin());
            --length;
        }
        samples[length++]=dt*1000.f;
    }
};
inline void plot(const char* id,const float* data,int count,float ceiling,float d,float height,Plot mode,const char* unit) {
    const float w=width();
    ImGui::InvisibleButton(id,{w,height});
    if (!ImGui::IsItemVisible() || w<32*d || height<32*d || count<1 || ceiling<=0) return;
    const auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
    const auto& io=ImGui::GetIO();
    auto* dl=ImGui::GetWindowDrawList();
    const bool compactPlot=mode==Plot::Spark;
    const bool axes=!compactPlot && w>255*d && height>123*d;
    const ImVec2 lo={a.x+(axes?73:14)*d,a.y+(axes?26:13)*d},hi={b.x-(axes?30:14)*d,b.y-(axes?42:13)*d};
    const float span=hi.x-lo.x, h=hi.y-lo.y;
    const bool bars=mode==Plot::Bars;
    const auto dx=span/float((std::max)(1,count-(bars?0:1)));
    surface(a,b,d);
    if (!compactPlot) for (int i=0;i<5;++i) {
        const float y=lo.y+h*i*.25f;
        if (axes) {
            if (captionFont) ImGui::PushFont(captionFont);
            char value[40]; std::snprintf(value,sizeof value,"%.0f%s",ceiling*(1-.25f*i),unit);
            caesarui::table_detail::Label(value,{a.x+8*d,y},51*d,ink(ImGuiCol_Text,.66f),true);
            const int sample=int(std::round(.25f*i*(count-1)));
            std::snprintf(value,sizeof value,"%d",sample+1);
            if (count>=5 || i==0) caesarui::table_detail::Label(value,
                {lo.x+dx*(sample+(bars?.5f:0.f))-.5f*ImGui::CalcTextSize(value).x,hi.y+21*d},48*d,ink(ImGuiCol_Text,.66f),false);
            if (captionFont) ImGui::PopFont();
        }
        dl->AddLine({lo.x,y},{hi.x,y},ink(ImGuiCol_Text,i==4?.22f:.11f),1.f);
    }
    const auto point=[&](int i) {
        return ImVec2{lo.x+dx*(float(i)+(bars?.5f:0.f)),hi.y-h*std::clamp(data[i]/ceiling,0.f,1.f)};
    };
    const bool hit=ImGui::IsItemHovered();
    const int focus=hit?std::clamp(int((io.MousePos.x-lo.x)/dx+(bars?0.f:.5f)),0,count-1):0;
    const ImU32 primary=ink(ImGuiCol_PlotLines);
    dl->PushClipRect(a,b,true);
    for (int i=0; i<count; ++i) {
        const auto p=point(i);
        if (bars) {
            const float half=dx*.35f;
            dl->AddRectFilled({p.x-half,p.y},{p.x+half,hi.y},ink(ImGuiCol_PlotHistogram,hit&&focus==i?1.f:.72f),
                              (std::min)(4*d,half),ImDrawFlags_RoundCornersTop);
        } else if (i>0) {
            const auto prev=point(i-1);
            if (mode==Plot::Area) {
                // Two triangles with matched per-vertex alpha avoid the seams
                // caused by individual anti-aliased trapezoids.
                const auto top=ink(ImGuiCol_PlotLines,.30f),base=ink(ImGuiCol_PlotLines,.015f);
                dl->PrimReserve(6,4);
                const auto uv=ImGui::GetFontTexUvWhitePixel();
                const auto idx=ImDrawIdx(dl->_VtxCurrentIdx);
                dl->PrimWriteIdx(idx); dl->PrimWriteIdx(ImDrawIdx(idx+1)); dl->PrimWriteIdx(ImDrawIdx(idx+2));
                dl->PrimWriteIdx(idx); dl->PrimWriteIdx(ImDrawIdx(idx+2)); dl->PrimWriteIdx(ImDrawIdx(idx+3));
                dl->PrimWriteVtx(prev,uv,top); dl->PrimWriteVtx(p,uv,top);
                dl->PrimWriteVtx({p.x,hi.y},uv,base); dl->PrimWriteVtx({prev.x,hi.y},uv,base);
            }
            dl->AddLine(prev,p,primary,(compactPlot?1.45f:2.f)*d);
        }
    }
    if (hit || !bars) {
        auto p=point(hit?focus:count-1);
        if (hit) dl->AddLine({p.x,lo.y},{p.x,hi.y},ink(ImGuiCol_Text,.28f),d);
        dl->AddCircleFilled(p,7*d,ink(ImGuiCol_PlotLines,.18f));
        dl->AddCircleFilled(p,3*d,primary);
        if (hit) ImGui::SetTooltip(tr("Sample %d   %.2f %s","采样点 %d   %.2f %s"),focus+1,data[focus],unit);
    }
    dl->PopClipRect();
}
inline void ring(const char* id,int mode,float value,float d) {
    const float w=width(),h=(std::min)(w,230*d);
    ImGui::InvisibleButton(id,{w,(std::max)(1.f,h)});
    if (!ImGui::IsItemVisible() || h<64*d) return;
    auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
    surface(a,b,d);
    const ImVec2 mid{(a.x+b.x)*.5f,(a.y+b.y)*.5f};
    auto* dl=ImGui::GetWindowDrawList();
    float radius=.39f*h, line=mode==1?radius*.29f:radius*.13f;
    float start=mode==2?.375f*tau:-.25f*tau;
    const float sweep=mode==2?.75f*tau:tau;
    auto draw=[&](float from,float to,ImU32 color) {
        if (to<=from) return;
        if (mode==0) {
            // Draw the fan in convex sectors even if the slice exceeds 180 degrees.
            auto last=ImVec2{mid.x+radius*std::cos(from),mid.y+radius*std::sin(from)};
            const int n=1+int((to-from)*radius*.5f);
            const auto flags=dl->Flags;
            dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
            for (int j=1;j<=n;++j) {
                const float t=from+(to-from)*float(j)/float(n);
                const ImVec2 p={mid.x+radius*std::cos(t),mid.y+radius*std::sin(t)};
                dl->AddTriangleFilled(mid,last,p,color); last=p;
            }
            dl->Flags=flags;
        } else {
            dl->PathArcTo(mid,radius-line*.5f,from,to);
            dl->PathStroke(color,0,line);
        }
    };
    draw(start,start+sweep,ink(ImGuiCol_TextDisabled,.20f));
    draw(start,start+sweep*value,ink(ImGuiCol_CheckMark));
    if (mode!=0) {
        char text[16]; std::snprintf(text,sizeof text,"%.0f%%",value*100);
        auto size=ImGui::CalcTextSize(text);
        dl->AddText({std::round(mid.x-size.x*.5f),std::round(mid.y-size.y*.5f)},ink(ImGuiCol_Text),text);
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Selected %.1f%%    Other %.1f%%","已选 %.1f%%    其他 %.1f%%"),value*100,(1-value)*100);
}
inline void heatmap(float d) {
    const float w=width(), pad=18*d, xOffset=60*d;
    const float size=(std::max)(3*d,(w-xOffset-pad)/24);
    const float step=(std::max)(size,23*d);
    const float h=step*7+57*d;
    ImGui::InvisibleButton("##heatmap",{w,h});
    if (!ImGui::IsItemVisible()) return;
    auto a=ImGui::GetItemRectMin(); auto* dl=ImGui::GetWindowDrawList();
    surface(a,ImGui::GetItemRectMax(),d);
    const char* days[]={tr("Mon","周一"),tr("Tue","周二"),tr("Wed","周三"),tr("Thu","周四"),tr("Fri","周五"),tr("Sat","周六"),tr("Sun","周日")};
    if (captionFont) ImGui::PushFont(captionFont);
    const int every=size<16*d?6:(size<29*d?4:2);
    for (int j=0;j<24;j+=every) {
        char hour[8];std::snprintf(hour,sizeof hour,"%02d",j);
        caesarui::table_detail::Label(hour,{a.x+xOffset+(j+.5f)*size-ImGui::CalcTextSize(hour).x*.5f,a.y+21*d},34*d,ink(ImGuiCol_Text,.74f),false);
    }
    for (int i=0;i<7;++i) {
        caesarui::table_detail::Label(days[i],{a.x+pad,a.y+40*d+(i+.5f)*step},39*d,ink(ImGuiCol_Text,.74f),false);
        for (int j=0;j<24;++j) {
            const ImVec2 p{a.x+xOffset+j*size,a.y+40*d+i*step},q{p.x+size-2*d,p.y+step-2*d};
            const float usage=.5f+.5f*std::sin(j*.33f+i*.51f)*std::cos(i*.24f+j*.17f);
            dl->AddRectFilled(p,q,ink(ImGuiCol_CheckMark,.07f+.92f*usage),3*d);
            if (ImGui::IsItemHovered() && ImGui::IsMouseHoveringRect(p,q)) {
                dl->AddRect(p,q,ink(ImGuiCol_Text),3*d,0,d);
                ImGui::SetTooltip("%s  %02d:00     %.1f%%",days[i],j,usage*100);
            }
        }
    }
    if (captionFont) ImGui::PopFont();
}
} // namespace data_detail
inline void charts_page(float dpi) {
    using namespace data_detail;
    ImGui::PushID("charts_page");
    int& scene=chartView; static bool animate=true; static float time=0;
    static History history; history.tick();
    mode_select("##plot",&scene,tr("Area\0Line\0Bars\0Pie\0Donut\0Gauge\0Heatmap\0Waveform\0Sparkline\0Frame monitor\0","面积图\0折线图\0柱状图\0饼图\0环形图\0仪表盘\0热力图\0波形图\0迷你趋势图\0帧耗时监控\0"),dpi);
    if (scene==9) {
        ImGui::Text("%.1f FPS   /   %.2f ms",ImGui::GetIO().Framerate,history.length?history.samples[history.length-1]:0.f);
        const float ceiling=history.length?(std::max)(20.f,*std::max_element(history.samples.begin(),history.samples.begin()+history.length)):20.f;
        plot("##perf",history.samples.data(),history.length,ceiling,dpi,200*dpi,Plot::Area,"ms");
        ImGui::TextDisabled(tr("Application frame time   /   %d frames","应用帧耗时   /   最近 %d 帧"),history.length);
    } else if (scene>=3 && scene<=5) {
        static float value=68;
        ImGui::TextDisabled("%s",tr("Allocation   /   sample data","占比   /   示例数据"));
        ring("##share",scene-3,value*.01f,dpi);
        caesarui::Slider("##allocation",value,0,100,(std::max)(1.f,width()-84*dpi),reduced);
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%.0f%%",value);
    } else if (scene==6) {
        ImGui::TextDisabled("%s",tr("Sample week   /   00:00 to 23:00","一周示例   /   00:00 至 23:00"));
        heatmap(dpi);
    } else {
        if (width()>400*dpi) ImGui::SameLine();
        ImGui::BeginDisabled(reduced);
        if (caesarui::Button(reduced?tr("Motion off###playPause","动效已关闭###playPause"):animate?tr("Pause###playPause","暂停###playPause"):tr("Resume###playPause","继续###playPause"))) animate=!animate;
        ImGui::EndDisabled();
        if (animate && !reduced) time=std::fmod(time+ImGui::GetIO().DeltaTime,20*tau);
        std::array<float,180> trace{};
        const int n=scene==2?24:scene==7?180:96;
        for (int i=0;i<n;++i) {
            float x=float(i)/float(n-1);
            trace[i]=scene==7?50+42*std::sin(42*x+time*3)*std::cos(x*6-time):
                48+18*std::sin(x*9-time)+13*std::cos(x*21+time*.6f)+8*std::sin(x*32+time*.8f)+10*x;
        }
        space(dpi);
        auto range=std::minmax_element(trace.begin(),trace.begin()+n);
        const float avg=std::accumulate(trace.begin(),trace.begin()+n,0.f)/n;
        const float values[]={trace[n-1],*range.first,avg,*range.second};
        const char* labels[]={tr("Current","当前值"),tr("Minimum","最低值"),tr("Average","平均值"),tr("Maximum","最高值")};
        const float step=width()*.25f;
        const auto at=ImGui::GetCursorScreenPos();
        auto* dl=ImGui::GetWindowDrawList();
        for (int i=0;i<4;++i) {
            const float x=at.x+step*i+8*dpi;
            dl->AddText({x,at.y+4*dpi},ink(ImGuiCol_Text,.71f),labels[i]);
            char value[30]; std::snprintf(value,sizeof value,"%.1f%%",values[i]);
            if (bold) ImGui::PushFont(bold);
            dl->AddText({x,at.y+29*dpi},ink(i?ImGuiCol_Text:ImGuiCol_CheckMark),value);
            if (bold) ImGui::PopFont();
            if (i) dl->AddLine({x-19*dpi,at.y+6*dpi},{x-19*dpi,at.y+45*dpi},ink(ImGuiCol_Border,.60f));
        }
        ImGui::Dummy({width(),61*dpi});
        const Plot type=scene==0?Plot::Area:scene==1?Plot::Line:scene==2?Plot::Bars:scene==7?Plot::Wave:Plot::Spark;
        plot("##chart",trace.data(),n,100,dpi,(type==Plot::Spark?110:291)*dpi,type,"%");
        ImGui::TextDisabled("%s",tr("Sample signal   /   Hover over a point for its value","示例信号   /   悬停查看各采样点的数值"));
    }
    ImGui::PopID();
}


namespace data_detail {
inline int table_stress(float height) {
    static caesarui::TableState state;
    const caesarui::DataColumn cols[]={{tr("Sample","样本"),2},{tr("Partition","分区"),1,true},{tr("Index","索引"),1,true}};
    return caesarui::DataTable("##stress_table",cols,3,100000,state,[](int n){return n;},
        [](const caesarui::TableCell& c){
            if (c.column==0) numeric(c,c.row+1,"%06d");
            if (c.column==1) numeric(c,c.row/1024,"%d",true);
            if (c.column==2) numeric(c,c.row%1024,"%03d");
        },{.height=height,.rowHeight=ImGui::GetFrameHeight(),.minWidth=320*caesarui::component_detail::Scale(),.sortable=false}).submitted;
}
inline int button_stress(float d,float height) {
    int submitted=0;
    static int chosen=-1;
    if (caesarui::BeginMaterialChild("##buttons",{0,height},ImGuiChildFlags_Borders)) {
        const float gap=ImGui::GetStyle().ItemSpacing.x, w=width();
        const int cols=(std::max)(1,int((w+gap)/(72*d+gap)));
        const float item=(std::max)(1.f,std::floor((w+gap)/float(cols)-gap));
        // Intentionally submit every widget, unlike the adjacent virtual list.
        for (int i=0;i<1000;++i) {
            if (i%cols) ImGui::SameLine();
            char id[16]; std::snprintf(id,sizeof id,"%04d",i+1);
            const bool on=i==chosen;
            if (caesarui::Button(id,{.variant=on?caesarui::ButtonVariant::Primary:caesarui::ButtonVariant::Normal,
                                     .width=item,.reducedMotion=reduced})) chosen=i;
            ++submitted;
        }
    }
    ImGui::EndChild();
    return submitted;
}
inline int motion_stress(float d,float height,bool layers) {
    const float w=width();
    ImGui::Dummy({w,height});
    if (!ImGui::IsItemVisible()) return 0;
    const auto a=ImGui::GetItemRectMin();
    auto* dl=ImGui::GetWindowDrawList();
    const float t=reduced?0.f:float(std::fmod(ImGui::GetTime(),double(tau)*10));
    if (layers) {
        constexpr int n=8;
        for (int i=0;i<n;++i) {
            const float k=float(i)/float(n-1);
            const ImVec2 p{a.x+w*(.04f+.46f*k+.032f*std::sin(t+k*6)),a.y+height*(.04f+.56f*k)};
            surface(p,{p.x+w*.42f,p.y+height*.36f},d,true);
        }
        return n;
    }
    for (int i=0;i<100;++i) {
        const float fraction=.5f+.5f*std::sin(t*3+i*.37f);
        const auto p=ImVec2{a.x+(float(i%10)+.5f)*w*.1f,a.y+(float(i/10)+.5f)*height*.1f};
        dl->AddCircleFilled(p,(std::min)(w,height)*(.012f+.023f*fraction),ink(ImGuiCol_CheckMark,.24f+.76f*fraction),24);
    }
    return 100;
}
inline void lifecycle_stress(float d,float height,int scene) {
    static bool run=false; static bool alt=false;
    static int last_frame=-1,last_scene=-1;
    static double next=0;
    const int frame=ImGui::GetFrameCount();
    if (frame!=last_frame+1 || scene!=last_scene || reduced) { run=false; alt=false; }
    last_frame=frame; last_scene=scene;
    ImGui::BeginDisabled(reduced);
    if (caesarui::Button(run?tr("Stop cycle###cycle","停止循环###cycle"):tr("Start cycle###cycle","开始循环###cycle"))) { run=!run; next=ImGui::GetTime(); }
    ImGui::EndDisabled();
    ImGui::SameLine(); if (caesarui::Button(tr("Step###step","单步切换###step"))) alt=!alt;
    if (run && ImGui::GetTime()>=next) { alt=!alt; next=ImGui::GetTime()+.22; }
    if (scene==5) {
        // Nonmodal; the same popup ID is reused rather than leaking window IDs.
        if (alt && !ImGui::IsPopupOpen("Cycle")) {
            auto p=ImGui::GetCursorScreenPos(); p.y+=20*d;
            ImGui::SetNextWindowPos(p);
            ImGui::OpenPopup("Cycle");
        }
        if (ImGui::BeginPopup("Cycle")) {
            ImGui::TextUnformatted(tr("Popup cycle","弹窗循环测试"));
            if (!alt || caesarui::Button(tr("Dismiss###dismiss","关闭###dismiss"))) { if (alt) run=false; alt=false; ImGui::CloseCurrentPopup(); }
            ImGui::EndPopup();
        }
    } else if (scene==6) {
        if (alt) list(10000,(std::max)(120*d,height-50*d));
        else table_stress((std::max)(120*d,height-50*d));
    } else {
        // Restrict style changes to this embedded sample, preserving the host theme.
        auto& s=ImGui::GetStyle();
        const ImGuiStyle original=s;
        ice_glass::apply(s,d,alt?ice_glass::Mode::HighContrast:ice_glass::Mode::Dark);
        if (caesarui::BeginMaterialChild("##theme_sample",{0,150*d},ImGuiChildFlags_Borders)) {
            static float value=.65f; static bool selected=true;
            ImGui::TextUnformatted(alt?tr("High contrast","高对比度"):tr("Dark","深色"));
            caesarui::Checkbox(tr("Selected###selected","已选中###selected"),selected,false,reduced);
            caesarui::Slider("##level",value,0,1,width(),reduced);
        }
        ImGui::EndChild();
        s=original;
    }
}
} // namespace data_detail
inline void performance_page(float dpi) {
    using namespace data_detail;
    using Clock=std::chrono::steady_clock;
    ImGui::PushID("perf_page");
    int& scene=workload; static History frames;
    frames.tick();
    mode_select("##workload",&scene,
        tr("Table  /  100,000\0List  /  10,000\0Buttons  /  1,000\0Animations  /  100\0Glass  /  8 layers\0Popup cycle\0Page cycle\0Theme cycle\0","表格  /  10 万行\0列表  /  1 万项\0按钮  /  1,000 个\0动画  /  100 组\0玻璃叠加  /  8 层\0弹窗循环\0页面切换\0主题切换\0"),dpi);
    const auto& io=ImGui::GetIO();
    if (width()>500*dpi) ImGui::SameLine();
    ImGui::Text("%.1f FPS    /    %.2f ms",io.Framerate,io.DeltaTime*1000);
    const float ceiling=frames.length?(std::max)(20.f,*std::max_element(frames.samples.begin(),frames.samples.begin()+frames.length)):20.f;
    plot("##history",frames.samples.data(),frames.length,ceiling,dpi,58*dpi,Plot::Spark,"ms");
    ImGui::TextDisabled(tr("%d vertices    /    %d indices","%d 个顶点    /    %d 个索引"),io.MetricsRenderVertices,io.MetricsRenderIndices);
    int submitted=0;
    const float h=scene==0?fit_rows(dpi,ImGui::GetFrameHeight()):scene==1?fit_rows(dpi,std::round(ImGui::GetFrameHeight()+12*dpi)):body_height(dpi);
    const auto begin=Clock::now();
    switch (scene) {
        case 0: submitted=table_stress(h); break;
        case 1: submitted=list(10000,h); break;
        case 2: submitted=button_stress(dpi,h); break;
        case 3: case 4: submitted=motion_stress(dpi,h,scene==4); break;
        default: lifecycle_stress(dpi,h,scene); break;
    }
    const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
    if (scene<5) ImGui::TextDisabled(tr("%d submitted    /    UI CPU %.3f ms","已提交 %d 项    /    CPU 耗时 %.3f ms"),submitted,ms);
    else ImGui::TextDisabled(tr("UI CPU: %.3f ms","CPU 耗时：%.3f ms"),ms);
    ImGui::SetItemTooltip("%s",tr("Workload submission only. Excludes GPU rendering and presentation.","只统计 CPU 提交示例界面的耗时，不含 GPU 渲染和画面显示。"));
    ImGui::PopID();
}
} // namespace caesar_gallery
