#pragma once

#include <caesarui/components.hpp>
#include <imgui_internal.h> // ImGui 1.91: table-wide background channel
#include <vector>
#include <cstdio>

namespace caesarui {

// All dimensions are in screen pixels. Columns use relative weights and a stable
// source index, independent of their visual order. Keys must be unique and >= 0.
struct DataColumn {
    const char* title;
    float weight = 1;
    bool right = false;
    bool sortable = true;
};
struct TableOptions {
    float height = 0, rowHeight = 0, minWidth = 0;
    bool sortable = true, resizable = true, reorderable = true;
    int defaultSort = 0, editColumn = -1;
    bool resetScroll = false;
};
struct TableState {
    int selected = -1, sortColumn = -1;
    bool descending = false;
    int editing = -1;
    std::vector<char> draft;
};
struct TableResult {
    bool sortChanged = false, selectionChanged = false;
    int activated = -1, edited = -1, submitted = 0;
};

namespace table_detail {
inline void Label(const char* text, ImVec2 p, float w, ImU32 ink, bool right, const char* stop=nullptr) {
    if (!text || !*text || w<=0) return;
    const auto size = ImGui::CalcTextSize(text,stop);
    p.y = std::round(p.y-size.y*.5f);
    auto* dl = ImGui::GetWindowDrawList();
    if (size.x<=w) {
        p.x = std::round(p.x+(right?w-size.x:0));
        dl->AddText(p,ink,text,stop);
        return;
    }
    const float dots = ImGui::CalcTextSize("...").x;
    const char* end = nullptr;
    const auto used = ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(),(std::max)(0.f,w-dots),0,text,stop,&end);
    dl->PushClipRect(p,{p.x+w,p.y+size.y},true);
    if (end && end>text) dl->AddText(p,ink,text,end);
    dl->AddText({p.x+used.x,p.y},ink,"...");
    dl->PopClipRect();
}
}

struct TableCell {
    int row, column, key;
    ImVec2 origin;
    float width, height;
    bool right, hovered, activated;
    TableState& state;
    TableResult& result;
    int editColumn;
    float MidY() const { return origin.y+height*.5f; }
    void Text(const char* value, ImU32 ink=0, float inset=0) const {
        table_detail::Label(value,{origin.x+inset,MidY()},width-inset,ink?ink:ImGui::GetColorU32(ImGuiCol_Text),right);
        if (hovered && value && ImGui::CalcTextSize(value).x>width-inset &&
            ImGui::IsMouseHoveringRect(origin,{origin.x+width,origin.y+height}))
            MaterialTooltip(value);
    }
    void Status(const char* label, Severity tone) const {
        const float s=component_detail::Scale();
        const auto tint=component_detail::Status(tone);
        auto* dl=ImGui::GetWindowDrawList();
        const ImVec2 p{origin.x+6*s,MidY()};
        if (width>12*s) {
            dl->AddCircleFilled(p,6*s,component_detail::Paint(component_detail::Fade(tint,.13f)));
            dl->AddCircleFilled(p,3.2f*s,component_detail::Paint(tint));
        }
        Text(label,component_detail::Paint(tint),17*s);
    }

    // Invoke only for the designated editColumn. A draft stays private until
    // Enter or blur. Escape, an empty name or a clipped editor cancels the edit.
    bool EditableText(char* value, size_t capacity, float inset=0) const {
        if (column!=editColumn || !value || !capacity) { Text(value,0,inset); return false; }
        if (activated) {
            state.editing=key;
            state.draft.resize(capacity);
            std::snprintf(state.draft.data(),capacity,"%s",value);
        }
        if (state.editing!=key || state.draft.size()!=capacity || width-inset<12) {
            if (state.editing==key) state.editing=-1;
            Text(value,0,inset);
            return false;
        }
        const float s=component_detail::Scale();
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{6*s,(std::min)(6*s,(height-ImGui::GetFontSize())*.5f)});
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,7*s);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,(std::max)(1.f,s));
        ImGui::PushStyleColor(ImGuiCol_Border,ImGui::GetStyleColorVec4(ImGuiCol_NavCursor));
        ImGui::SetCursorScreenPos({origin.x+inset,MidY()-ImGui::GetFrameHeight()*.5f});
        const auto p=ImGui::GetCursorScreenPos();
        const bool styled=PaintPart(ImGui::GetWindowDrawList(),p,{p.x+width-inset,p.y+ImGui::GetFrameHeight()},
                                    7*s,ImGui::GetColorU32(ImGuiCol_FrameBg),SurfacePart::Body);
        if(styled)ImGui::PushStyleColor(ImGuiCol_FrameBg,ImVec4(0,0,0,0));
        ImGui::SetNextItemWidth(width-inset);
        if (activated) ImGui::SetKeyboardFocusHere();
        const bool enter=ImGui::InputText("##editor",state.draft.data(),capacity,
            ImGuiInputTextFlags_AutoSelectAll|ImGuiInputTextFlags_EnterReturnsTrue);
        if(styled)ImGui::PopStyleColor();
        const bool blur=ImGui::IsItemDeactivated();
        const bool cancel=ImGui::IsKeyPressed(ImGuiKey_Escape,false);
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(3);
        if (enter || blur || cancel) {
            state.editing=-1;
            if (!cancel && state.draft[0] && std::strcmp(value,state.draft.data())!=0) {
                std::snprintf(value,capacity,"%s",state.draft.data());
                result.edited=key;
                return true;
            }
        }
        return false;
    }
};

// keyAt(view index) -> stable integer, paint(TableCell) -> void. Apply the sort
// to your index vector AFTER this call, never while the clipper is iterating.
template<class KeyAt, class Paint>
TableResult DataTable(const char* id, const DataColumn* columns, int count, int rows,
                      TableState& state, KeyAt keyAt, Paint paint, TableOptions o={}) {
    TableResult out;
    if (!id || !columns || count<=0 || count>64 || rows<0) return out;
    const auto original=ImGui::GetCursorScreenPos();
    const auto avail=ImGui::GetContentRegionAvail();
    const float s=component_detail::Scale();
    const bool hc=HighContrast();
    const float w=(std::max)(1.f,avail.x);
    const float header=std::round((std::max)(ImGui::GetFrameHeight(),36*s));
    const float rowH=std::round((std::max)(ImGui::GetFontSize()+6*s,o.rowHeight>0?o.rowHeight:ImGui::GetFrameHeight()+12*s));
    const float h=(std::max)(header+rowH+18*s,o.height>0?o.height:avail.y);
    const float inset=(std::min)(std::floor(w*.15f),std::round(7*s));
    const float inner=(std::max)(1.f,w-2*inset);
    const auto child=ImGui::GetStyleColorVec4(ImGuiCol_ChildBg);
    const auto base=child.w>.01f?child:ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
    const auto border=ImGui::GetStyleColorVec4(ImGuiCol_Border);
    const auto accent=ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    const auto text=ImGui::GetStyleColorVec4(ImGuiCol_Text);
    auto* dl=ImGui::GetWindowDrawList();
    const ImVec2 end{original.x+w,original.y+h};
    const bool styled=PaintPart(dl,original,end,17*s,ImGui::GetColorU32(base),SurfacePart::Panel);
    if(!styled){
        dl->AddRectFilled(original,end,ImGui::GetColorU32(base),17*s);
        dl->AddRect(original,end,ImGui::GetColorU32(ImGuiCol_Border,hc?1.f:.55f),17*s,0,hc?2*s:1.f);
    }
    // Header and rows share the shell instead of meeting at two boxed edges.
    const ImVec2 headA{original.x+inset,original.y+inset};
    const ImVec2 headB{end.x-inset,headA.y+header};
    if(headB.x>headA.x) {
        if(styled){
            dl->AddRectFilled(headA,headB,ImGui::GetColorU32(ImGuiCol_Text,hc?.15f:.055f),11*s,ImDrawFlags_RoundCornersTop);
        }else{
            const int first=dl->VtxBuffer.Size;
            dl->AddRectFilled(headA,headB,IM_COL32_WHITE,11*s,ImDrawFlags_RoundCornersTop);
            ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl,first,dl->VtxBuffer.Size,headA,
                {headA.x,headB.y},ImGui::GetColorU32(component_detail::Mix(base,text,hc?.15f:.065f)),
                ImGui::GetColorU32(base));
        }
        if(!hc && headB.x-headA.x>24*s)
            dl->AddLine({headA.x+10*s,headB.y-.5f*s},{headB.x-10*s,headB.y-.5f*s},
                ImGui::GetColorU32(component_detail::Mix(base,border,.29f)),(std::max)(1.f,s*.55f));
    }
    ImGui::BeginGroup();
    ImGui::SetCursorScreenPos({original.x+inset,original.y+inset});
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{std::round(14*s),0});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,0});
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize,(hc?14.f:8.f)*s);
    ImGui::PushStyleColor(ImGuiCol_ChildBg,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_TableHeaderBg,ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_TableBorderLight,component_detail::Mix(base,border,hc?.72f:.42f));
    ImGui::PushStyleColor(ImGuiCol_TableBorderStrong,component_detail::Mix(base,border,hc?.86f:.52f));
    ImGui::PushStyleColor(ImGuiCol_Header,component_detail::Mix(base,accent,hc?.28f:.145f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,component_detail::Mix(base,text,hc?.19f:.065f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab,component_detail::Fade(text,hc?.80f:.22f));
    const bool scrollX=inner<o.minWidth;
    ImGuiTableFlags flags=ImGuiTableFlags_ScrollY|ImGuiTableFlags_PadOuterX|
        ImGuiTableFlags_NoBordersInBodyUntilResize|ImGuiTableFlags_SizingStretchProp;
    if (hc) flags|=ImGuiTableFlags_BordersInnerH;
    if (o.sortable) flags|=ImGuiTableFlags_Sortable;
    if (o.resizable) flags|=ImGuiTableFlags_Resizable;
    if (o.reorderable) flags|=ImGuiTableFlags_Reorderable;
    if (scrollX) flags|=ImGuiTableFlags_ScrollX;
    if (ImGui::BeginTable(id,count,flags,{inner,h-2*inset},scrollX?o.minWidth:0)) {
        if (o.resetScroll) ImGui::SetScrollY(0.f);
        ImGui::TableSetupScrollFreeze(0,1);
        for (int c=0;c<count;++c) {
            auto cf=ImGuiTableColumnFlags_WidthStretch|
                (!columns[c].sortable?ImGuiTableColumnFlags_NoSort:
                (o.sortable && c==o.defaultSort?ImGuiTableColumnFlags_DefaultSort:0));
            ImGui::TableSetupColumn(columns[c].title,cf,(std::max)(.01f,columns[c].weight));
        }
        ImGui::TableNextRow(ImGuiTableRowFlags_Headers,header);
        if (o.sortable) {
            if (auto* specs=ImGui::TableGetSortSpecs(); specs && specs->SpecsCount) {
                const auto& first=specs->Specs[0];
                const bool desc=first.SortDirection==ImGuiSortDirection_Descending;
                out.sortChanged=state.sortColumn!=first.ColumnIndex || state.descending!=desc;
                state.sortColumn=first.ColumnIndex; state.descending=desc;
                specs->SpecsDirty=false;
            }
        }
        for (int c=0;c<count;++c) {
            if (!ImGui::TableSetColumnIndex(c)) continue;
            const auto p=ImGui::GetCursorScreenPos();
            const float cell=ImGui::GetContentRegionAvail().x;
            const auto& col=columns[c];
            const char* title=col.title?col.title:"";
            const char* titleEnd=component_detail::End(title);
            const bool sorted=o.sortable && state.sortColumn==c;
            ImGui::PushID(c);
            // Retain the native header hitbox, focus, resizing and drag handles.
            const auto clear=ImVec4(0,0,0,0);
            ImGui::PushStyleColor(ImGuiCol_Text,clear);
            ImGui::PushStyleColor(ImGuiCol_Header,clear);
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered,clear);
            ImGui::PushStyleColor(ImGuiCol_HeaderActive,clear);
            ImGui::PushStyleColor(ImGuiCol_NavCursor,clear);
            ImGui::TableHeader(title);
            ImGui::PopStyleColor(5);
            const bool held=ImGui::IsItemActive();
            const bool hot=ImGui::IsItemHovered();
            const bool keyFocus=ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
            if ((held || hot || keyFocus) && ImGui::IsItemVisible()) {
                const auto l=ImGui::GetItemRectMin(), r=ImGui::GetItemRectMax();
                const ImVec2 a{l.x+3*s,l.y+3*s}, b{r.x-3*s,r.y-3*s};
                if (b.x>a.x && b.y>a.y) {
                    auto* head=ImGui::GetWindowDrawList();
                    const auto tint=component_detail::Mix(base,held?accent:text,held?.22f:hc?.24f:.11f);
                    FillPart(head,a,b,ImGui::GetColorU32(tint),8*s);
                    if (keyFocus) head->AddRect(a,b,ImGui::GetColorU32(ImGuiCol_NavCursor),8*s,0,1.5f*s);
                }
            }
            ImGui::PopID();
            const float y=p.y+header*.5f;
            const float arrow=sorted?17*s:0;
            const ImU32 ink=ImGui::GetColorU32(sorted?ImGuiCol_CheckMark:ImGuiCol_Text,sorted||hc?1.f:.74f);
            const float full=ImGui::CalcTextSize(title,titleEnd).x;
            table_detail::Label(title,{p.x+(col.right?arrow:0),y},cell-arrow,ink,col.right,titleEnd);
            if (full>cell-arrow && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
                MaterialTooltip(title,titleEnd);
            if (sorted && cell>=arrow) {
                const float used=(std::min)(cell-arrow,full);
                const float x=col.right?p.x+cell-used-11*s:p.x+used+11*s;
                const float dir=state.descending?1.f:-1.f;
                auto* head=ImGui::GetWindowDrawList();
                head->AddLine({x,y-5*s},{x,y+5*s},ink,1.5f*s);
                for (int i:{-1,1}) head->AddLine({x+i*4*s,y+dir*s},{x,y+dir*5*s},ink,1.5f*s);
            }
        }
        const int previous=state.selected;
        bool editorVisible=false;
        ImGuiListClipper clip;
        clip.Begin(rows,rowH);
        while (clip.Step()) for (int n=clip.DisplayStart;n<clip.DisplayEnd;++n) {
            const int key=keyAt(n);
            ImGui::PushID(key);
            ImGui::TableNextRow(ImGuiTableRowFlags_None,rowH);
            ImGui::TableSetColumnIndex(0);
            bool hover=false, activate=false;
            const auto origin=ImGui::GetCursorScreenPos();
            if (state.editing!=key) {
                const bool selected=state.selected==key;
                ImGui::PushStyleColor(ImGuiCol_Header,ImVec4(0,0,0,0));
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered,ImVec4(0,0,0,0));
                ImGui::PushStyleColor(ImGuiCol_HeaderActive,ImVec4(0,0,0,0));
                ImGui::PushStyleColor(ImGuiCol_NavCursor,ImVec4(0,0,0,0));
                const bool hit=ImGui::Selectable("##row",selected,
                    ImGuiSelectableFlags_SpanAllColumns|ImGuiSelectableFlags_AllowDoubleClick,{0,rowH});
                ImGui::PopStyleColor(4);
                hover=ImGui::IsItemHovered();
                const bool focus=ImGui::IsItemFocused();
                if (hit || (focus && ImGui::GetIO().NavVisible && !ImGui::GetIO().WantTextInput))
                    state.selected=key;
                activate=(hover && ImGui::IsMouseDoubleClicked(0)) ||
                    (focus && (ImGui::Shortcut(ImGuiKey_F2) || ImGui::Shortcut(ImGuiKey_Enter)));
                if (activate) { state.selected=key; out.activated=key; }
            }
            const bool focused=state.editing!=key && ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
            if (state.selected==key || state.editing==key || hover || focused) {
                auto* table=ImGui::GetCurrentTable();
                const ImVec2 a{table->WorkRect.Min.x+3*s,origin.y+3*s};
                const ImVec2 b{table->WorkRect.Max.x-3*s,origin.y+rowH-3*s};
                if (b.x>a.x && b.y>a.y) {
                    ImGui::TablePushBackgroundChannel();
                    const float radius=7*s;
                    FillPart(dl,a,b,ImGui::GetColorU32(hover?ImGuiCol_HeaderHovered:ImGuiCol_Header),radius);
                    if (focused || (hc && state.selected==key))
                        dl->AddRect(a,b,ImGui::GetColorU32(ImGuiCol_NavCursor),radius,0,1.5f*s);
                    ImGui::TablePopBackgroundChannel();
                }
            }
            for (int c=0;c<count;++c) {
                if (c && !ImGui::TableSetColumnIndex(c)) continue;
                const auto p=c?ImGui::GetCursorScreenPos():origin;
                const float cell=ImGui::GetContentRegionAvail().x;
                if (state.selected==key && p.x<=original.x+inset+15*s && p.x>=original.x+inset) {
                    ImGui::GetWindowDrawList()->AddRectFilled({p.x-11*s,p.y+rowH*.22f},{p.x-8*s,p.y+rowH*.78f},
                        ImGui::GetColorU32(accent),1.5f*s);
                }
                if (c==o.editColumn && (state.editing==key || activate)) {
                    if (!ImGui::IsRectVisible(p,{p.x+cell,p.y+rowH}) || cell<=0) continue;
                    editorVisible=true;
                }
                if (cell>0) paint(TableCell{n,c,key,p,cell,rowH,columns[c].right,hover,activate,state,out,o.editColumn});
            }
            ImGui::PopID();
            ++out.submitted;
        }
        if (!editorVisible) state.editing=-1;
        out.selectionChanged=state.selected!=previous;
        ImGui::EndTable();
    }
    ImGui::PopStyleColor(7);
    ImGui::PopStyleVar(4);
    ImGui::SetCursorScreenPos({original.x,original.y+h-1});
    ImGui::Dummy({w,1});
    ImGui::EndGroup();
    return out;
}
} // namespace caesarui
