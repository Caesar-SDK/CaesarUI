#pragma once
#include <caesarui/instruments.hpp>
#include <caesarui/glass.hpp>
#include <string_view>
#include <vector>

namespace caesarui {
namespace popover_detail {
inline float MenuGap(float s) { return std::round(12*s); }
inline ImVec2 MenuPadding(float s) { return {12*s,9*s}; }
inline void PaintPanel(const GlassSurfaces* glass=nullptr,const GlassOptions& options={},const SurfaceStyle* style=nullptr) {
    using namespace instrument_detail;
    auto* dl=ImGui::GetWindowDrawList();
    auto* vp=ImGui::GetMainViewport();
    const auto a=ImGui::GetWindowPos(), size=ImGui::GetWindowSize();
    dl->PushClipRect(vp->Pos,{vp->Pos.x+vp->Size.x,vp->Pos.y+vp->Size.y},false);
    const ImVec2 b{a.x+size.x,a.y+size.y};
    if(glass && style)glass->Paint(a,b,ImGui::GetStyle().PopupRounding/material_detail::scale(glass->dpi),*style,
        {.role=ImGuiCol_PopupBg,.part=SurfacePart::Popup});
    else if(glass)glass->Paint(a,b,options);
    else GlassSurface(dl,a,b,ImGui::GetStyle().PopupRounding,
                      Paint(Color(ImGuiCol_PopupBg)),Paint(Color(ImGuiCol_Border)),0,0,1.7f,SurfacePart::Popup);
    dl->PopClipRect();
}
} // namespace popover_detail

// Place immediately after the trigger. Call ImGui::OpenPopup(id) when the
// trigger fires, then BeginPopover every frame. End only on a true return.
// The host supplies the desired outer dimensions in screen pixels.
inline bool BeginPopoverImpl(const char* id, ImVec2 desired, ImVec2 padding,
                         const GlassSurfaces* glass,const GlassOptions& options,const SurfaceStyle* style) {
    using namespace instrument_detail;
    const auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
    const bool open=ImGui::IsPopupOpen(id);
    ImGui::PushID(id);
    const float t=Track("##open",open?1.f:0.f,!open||ReducedMotion(),26,.78f).x;
    ImGui::PopID();
    if(!open) return false;
    const float s=Scale(),gap=8*s;
    const auto* vp=ImGui::GetMainViewport();
    const ImVec2 lo{vp->WorkPos.x+gap,vp->WorkPos.y+gap};
    const ImVec2 hi{lo.x+vp->WorkSize.x-gap*2,lo.y+vp->WorkSize.y-gap*2};
    const float w=(std::min)(desired.x>0?desired.x:264*s,(std::max)(1.f,hi.x-lo.x));
    const float h=desired.y>0?desired.y:224*s;
    const float availableUp=a.y-gap-lo.y,availableDown=hi.y-b.y-gap;
    const bool up=availableDown<h && availableUp>availableDown;
    const float height=(std::min)(h,(std::max)(1.f,up?availableUp:availableDown));
    const float x=std::clamp(a.x,lo.x,(std::max)(lo.x,hi.x-w));
    const float lift=(1-t)*6*s;
    const float y=std::clamp(up?a.y-gap-height+lift:b.y+gap-lift,lo.y,(std::max)(lo.y,hi.y-height));
    ImGui::SetNextWindowPos({x,y});
    ImGui::SetNextWindowSize({w,height});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                        {padding.x>=0?padding.x:12*s,padding.y>=0?padding.y:12*s});
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize,0);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*(.45f+.55f*Clamp01(t)));
    const bool visible=ImGui::BeginPopup(id,ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoMove);
    if(!visible) {ImGui::PopStyleVar(3);return false;}
    popover_detail::PaintPanel(glass,options,style);
    return true;
}
inline bool BeginPopover(const char* id,ImVec2 size={},ImVec2 padding={-1,-1},
                         const GlassSurfaces* glass=nullptr,const GlassOptions& options={}) {
    return BeginPopoverImpl(id,size,padding,glass,options,nullptr);
}
inline bool BeginPopover(const char* id,ImVec2 size,ImVec2 padding,const GlassSurfaces& frame,const SurfaceStyle& style) {
    return BeginPopoverImpl(id,size,padding,&frame,{},&style);
}
inline void EndPopover() {
    ImGui::EndPopup();
    ImGui::PopStyleVar(3);
}

// Menu height uses the same line, gap and padding as the native menu rows.
inline bool BeginMenuPopover(const char* id, int rows, float width=0,
                             const GlassSurfaces* glass=nullptr,const GlassOptions& options={}) {
    const float s=instrument_detail::Scale();
    const auto pad=popover_detail::MenuPadding(s);
    rows=(std::max)(1,rows);
    const float height=std::ceil(rows*ImGui::GetTextLineHeight()+(rows-1)*popover_detail::MenuGap(s)+2*pad.y);
    return BeginPopover(id,{width,height},pad,glass,options);
}

inline bool BeginMenuPopover(const char* id,int rows,float width,const GlassSurfaces& frame,const SurfaceStyle& style) {
    const float s=instrument_detail::Scale();
    const auto pad=popover_detail::MenuPadding(s);
    rows=(std::max)(1,rows);
    const float height=std::ceil(rows*ImGui::GetTextLineHeight()+(rows-1)*popover_detail::MenuGap(s)+2*pad.y);
    return BeginPopover(id,{width,height},pad,frame,style);
}

// Paint behind the native menu row, keeping its keyboard navigation, submenu
// hover, close-on-select and checkmarks. Intended for popup lists, not menubars.
namespace popover_detail {
template<class DrawItem>
inline bool MenuRow(DrawItem draw, bool enabled, bool selected) {
    const float s=instrument_detail::Scale();
    auto* list=ImGui::GetWindowDrawList();
    ImDrawListSplitter layers;
    layers.Split(list,2);
    layers.SetCurrentChannel(list,1);
    const auto at=ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos({at.x+7*s,at.y});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,MenuGap(s)});
    const ImVec4 clear{0,0,0,0};
    ImGui::PushStyleColor(ImGuiCol_Header,clear);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,clear);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,clear);
    ImGui::PushStyleColor(ImGuiCol_NavCursor,clear);
    const bool result=draw();
    ImGui::PopStyleColor(4);
    ImGui::PopStyleVar();
    const bool childOpen=list!=ImGui::GetWindowDrawList();
    const bool keys=ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
    const bool hot=ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup);
    const auto l=ImGui::GetItemRectMin(), r=ImGui::GetItemRectMax();
    const ImVec2 a{l.x-10*s,l.y+2*s}, b{r.x+4*s,r.y-2*s};
    layers.SetCurrentChannel(list,0);
    if (enabled && (hot || keys || childOpen || selected) && b.x>a.x && b.y>a.y) {
        FillPart(list,a,b,ImGui::GetColorU32(hot?ImGuiCol_HeaderHovered:ImGuiCol_Header),9*s);
        if(keys) list->AddRect(a,b,ImGui::GetColorU32(ImGuiCol_NavCursor),9*s,0,1.5f*s);
    }
    layers.Merge(list);
    return result;
}
} // namespace popover_detail

inline bool PopoverMenuItem(const char* label, const char* shortcut=nullptr, bool* checked=nullptr, bool enabled=true) {
    // The native menu normally indicates a check only with a glyph.
    return popover_detail::MenuRow([&]{
        return checked?ImGui::MenuItem(label,shortcut,checked,enabled):
                       ImGui::MenuItem(label,shortcut,false,enabled);
    },enabled,false);
}
inline bool BeginPopoverMenu(const char* label, bool enabled=true) {
    using namespace instrument_detail;
    const float s=Scale();
    // Keep native submenu placement, mouse travel and keyboard navigation.
    // Suppress only the stock popup box so both levels share one material.
    ImGui::SetNextWindowSizeConstraints({144*s,0},{FLT_MAX,FLT_MAX});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,popover_detail::MenuPadding(s));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize,0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize,0.f);
    ImGui::PushStyleColor(ImGuiCol_PopupBg,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ChildBg,ImVec4(0,0,0,0));
    const bool open=popover_detail::MenuRow([&]{return ImGui::BeginMenu(label,enabled);},enabled,false);
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
    if(open) popover_detail::PaintPanel();
    return open;
}

// Attach after an item. Keep the panel anchored to that item's left edge,
// rather than wandering with the mouse; the text remains fully opaque.
inline void GlassItemTooltip(const char* text) {
    using namespace instrument_detail;
    const bool focused=ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
    if(!text || !*text || (!focused && !ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))) return;
    const float s=Scale(), gap=6*s, px=11*s, py=7*s;
    const auto a=ImGui::GetItemRectMin(), b=ImGui::GetItemRectMax();
    const auto* vp=ImGui::GetMainViewport();
    const ImVec2 lo{vp->WorkPos.x+gap,vp->WorkPos.y+gap};
    const ImVec2 hi{vp->WorkPos.x+vp->WorkSize.x-gap,vp->WorkPos.y+vp->WorkSize.y-gap};
    const float width=(std::min)(300*s,hi.x-lo.x-2*px);
    if(width<=0) return;
    const ImVec2 extent=ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(),FLT_MAX,width,text);
    const ImVec2 size{std::ceil(extent.x+2*px),std::ceil(extent.y+2*py)};
    const float x=std::clamp(a.x,lo.x,(std::max)(lo.x,hi.x-size.x));
    const float y=std::clamp(b.y+gap+size.y<=hi.y ? b.y+gap : a.y-gap-size.y,
                            lo.y,(std::max)(lo.y,hi.y-size.y));
    ImGui::SetNextWindowPos({std::round(x),std::round(y)});
    ImGui::SetNextWindowSize(size);
    ImGui::SetNextWindowBgAlpha(0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{px,py});
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize,0.f);
    if(ImGui::BeginTooltip()) {
        const auto pos=ImGui::GetWindowPos(), wh=ImGui::GetWindowSize();
        auto* dl=ImGui::GetWindowDrawList();
        dl->PushClipRect(vp->Pos,{vp->Pos.x+vp->Size.x,vp->Pos.y+vp->Size.y},false);
        GlassSurface(dl,pos,{pos.x+wh.x,pos.y+wh.y},10*s,
            Paint(Fade(Color(ImGuiCol_PopupBg),HighContrast()?1.f:.55f)),
            Paint(Fade(Color(ImGuiCol_Border),HighContrast()?1.f:.54f)),0.f,0.f,.7f,SurfacePart::Popup);
        dl->PopClipRect();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX()+width);
        ImGui::TextUnformatted(text);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
    ImGui::PopStyleVar(2);
}

struct SearchOptions {
    float width=0;
    const char* placeholder="Select";
    const char* hint="Filter options";
    const char* empty="No matches";
    int visibleRows=5;
};

// The query and selection both belong to the caller. Keys and callbacks use
// the source index even if captions are duplicated or translated mid-search.
inline bool SearchableSelect(const char* id, int& selected, std::string& query,
                             const char* const* items, int count, SearchOptions o={}) {
    using namespace instrument_detail;
    if(!items || count<1) return false;
    ImGui::PushID(id);
    const auto width=Width(o.width),h=ImGui::GetFrameHeight(),s=Scale();
    const int previous=selected;
    auto* store=ImGui::GetStateStorage();
    const auto key=ImGui::GetID("cursor");
    const char* caption=selected>=0 && selected<count && items[selected]?items[selected]:o.placeholder;
    const bool hit=Target("##filter",{width,h});
    const auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
    if(hit || (Focused() && Key(ImGuiKey_DownArrow))) {
        query.clear();
        store->SetInt(key,0);
        ImGui::OpenPopup("options");
    }
    if(ImGui::IsItemVisible()) {
        auto* dl=ImGui::GetWindowDrawList();
        const bool hot=ImGui::IsItemHovered();
        const float hovered=Motion("hover",hot?1.f:0.f,ReducedMotion());
        GlassSurface(dl,a,b,h*.5f,Paint(Mix(Color(ImGuiCol_FrameBg),Color(ImGuiCol_FrameBgHovered),hovered)),
                     Paint(Color(ImGuiCol_Border)),hovered,0,.5f);
        const ImU32 ink=ImGui::GetColorU32(ImGuiCol_Text);
        Label(dl,{a.x+15*s,a.y},{b.x-38*s,b.y},ink,caption,0);
        if(width>=44*s) {
            const ImVec2 center{b.x-21*s,a.y+h*.5f-s};
            dl->AddCircle(center,5.5f*s,ink,20,1.65f*s);
            dl->AddLine({center.x+4*s,center.y+4*s},{center.x+8*s,center.y+8*s},ink,1.8f*s);
        }
        FocusRing(a,b,h*.5f);
    }
    const float rowGap=std::round(4*s), pitch=h+rowGap;
    const int visible=std::clamp(o.visibleRows,1,10);
    const float height=24*s+h+visible*pitch-rowGap+ImGui::GetStyle().ItemSpacing.y;
    if(BeginPopover("options",{(std::max)(width,218*s),height})) {
        const bool appearing=ImGui::IsWindowAppearing();
        if(appearing) ImGui::SetKeyboardFocusHere();
        const bool changed=InputText("##find",query,{.hint=o.hint,.width=-1,
            .clearable=true,.search=true,.navigateResults=true});
        // Case fold ASCII only; other UTF-8 byte sequences match verbatim.
        const auto fold=[](char c){return c>='A'&&c<='Z'?char(c+32):c;};
        std::vector<int> indices;
        indices.reserve(count);
        for(int i=0;i<count;i++) {
            if(!items[i]) continue;
            const auto text=std::string_view(items[i],size_t(End(items[i])-items[i]));
            if(query.empty() || std::search(text.begin(),text.end(),query.begin(),query.end(),
                [&](char x,char y){return fold(x)==fold(y);})!=text.end()) indices.push_back(i);
        }
        const int matches=int(indices.size());
        int cursor=changed?0:std::clamp(store->GetInt(key),0,(std::max)(0,matches-1));
        const bool editor=ImGui::IsItemActive() && !appearing;
        const int direction=editor?int(ImGui::IsKeyPressed(ImGuiKey_DownArrow))-int(ImGui::IsKeyPressed(ImGuiKey_UpArrow)):0;
        const bool submit=!appearing && ImGui::GetIO().WantTextInput &&
            (ImGui::IsKeyPressed(ImGuiKey_Enter,false)||ImGui::IsKeyPressed(ImGuiKey_KeypadEnter,false));
        if(matches) cursor=(cursor+direction+matches)%matches;
        store->SetInt(key,cursor);
        if(ImGui::BeginChild("##matches",{0,0},0,ImGuiWindowFlags_NoBackground)) {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,rowGap});
            const float rowWidth=(std::max)(1.f,ImGui::GetContentRegionAvail().x);
            if(!matches && o.empty) ImGui::TextDisabled("%s",o.empty);
            if(changed || direction || appearing) {
                const float first=cursor*pitch, last=first+h;
                const float view=ImGui::GetWindowHeight(),start=ImGui::GetScrollY();
                if(first<start || changed || appearing) ImGui::SetScrollY(first);
                else if(last>start+view) ImGui::SetScrollY(last-view);
            }
            int picked=submit && matches?indices[cursor]:-1;
            ImGuiListClipper clip;
            clip.Begin(matches,pitch);
            while(clip.Step()) for(int row=clip.DisplayStart;row<clip.DisplayEnd;row++) {
                const int i=indices[row];
                ImGui::PushID(i);
                if(Target("##result",{rowWidth,h})) picked=i;
                if(ImGui::IsItemVisible()) {
                    auto* dl=ImGui::GetWindowDrawList();
                    const auto l=ImGui::GetItemRectMin(), r=ImGui::GetItemRectMax();
                    const bool hot=ImGui::IsItemHovered();
                    const float radius=std::round(10*s);
                    if(hot || row==cursor || i==selected)
                        FillPart(dl,l,r,ImGui::GetColorU32(hot?ImGuiCol_HeaderHovered:ImGuiCol_Header),radius);
                    Label(dl,{l.x+12*s,l.y},{r.x-31*s,r.y},ImGui::GetColorU32(ImGuiCol_Text),items[i],0.f);
                    if(i==selected && rowWidth>46*s)
                        Tick(dl,{r.x-16*s,(l.y+r.y)*.5f},s,ImGui::GetColorU32(ImGuiCol_CheckMark));
                    if(ImGui::IsItemFocused() && ImGui::GetIO().NavVisible)
                        dl->AddRect({l.x+s,l.y+s},{r.x-s,r.y-s},ImGui::GetColorU32(ImGuiCol_NavCursor),radius,0,1.5f*s);
                }
                ImGui::PopID();
            }
            ImGui::PopStyleVar();
            if(picked>=0) {selected=picked; ImGui::CloseCurrentPopup();}
        }
        ImGui::EndChild();
        EndPopover();
    }
    ImGui::PopID();
    return selected!=previous;
}
} // namespace caesarui
