#pragma once
#include <caesarui/instruments.hpp>
#include <string_view>
#include <vector>

namespace caesarui {

// Place immediately after the trigger. Call ImGui::OpenPopup(id) when the
// trigger fires, then BeginPopover every frame. End only on a true return.
// The host supplies the desired outer dimensions in screen pixels.
inline bool BeginPopover(const char* id, ImVec2 desired={}) {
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
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{12*s,12*s});
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize,0);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*(.45f+.55f*Clamp01(t)));
    const bool visible=ImGui::BeginPopup(id,ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoMove);
    if(!visible) {ImGui::PopStyleVar(3);return false;}
    auto* dl=ImGui::GetWindowDrawList();
    const auto pos=ImGui::GetWindowPos(),size=ImGui::GetWindowSize();
    dl->PushClipRect(vp->Pos,{vp->Pos.x+vp->Size.x,vp->Pos.y+vp->Size.y},false);
    GlassSurface(dl,pos,{pos.x+size.x,pos.y+size.y},ImGui::GetStyle().PopupRounding,
                 Paint(Color(ImGuiCol_PopupBg)),Paint(Color(ImGuiCol_Border)),0,0,1.7f);
    dl->PopClipRect();
    return true;
}
inline void EndPopover() {
    ImGui::EndPopup();
    ImGui::PopStyleVar(3);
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
    const float height=24*s+h*(1+std::clamp(o.visibleRows,1,10))+ImGui::GetStyle().ItemSpacing.y;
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
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,0});
            ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign,{.05f,.5f});
            if(!matches && o.empty) ImGui::TextDisabled("%s",o.empty);
            if(changed || direction || appearing) {
                const float first=cursor*h, last=first+h;
                const float view=ImGui::GetWindowHeight(),start=ImGui::GetScrollY();
                if(first<start || changed || appearing) ImGui::SetScrollY(first);
                else if(last>start+view) ImGui::SetScrollY(last-view);
            }
            int picked=submit && matches?indices[cursor]:-1;
            ImGuiListClipper clip;
            clip.Begin(matches,h);
            while(clip.Step()) for(int row=clip.DisplayStart;row<clip.DisplayEnd;row++) {
                const int i=indices[row];
                ImGui::PushID(i);
                if(ImGui::Selectable(items[i],row==cursor,ImGuiSelectableFlags_NoAutoClosePopups,{0,h})) picked=i;
                ImGui::PopID();
            }
            ImGui::PopStyleVar(2);
            if(picked>=0) {selected=picked; ImGui::CloseCurrentPopup();}
        }
        ImGui::EndChild();
        EndPopover();
    }
    ImGui::PopID();
    return selected!=previous;
}
} // namespace caesarui
