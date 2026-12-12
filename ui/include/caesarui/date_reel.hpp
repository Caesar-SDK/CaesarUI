#pragma once

// Local civil time. Deliberately no timezone conversion or dependency on the
// host clock. Hidden date/time fields are left untouched.
#include <caesarui/instruments.hpp>
#include <cstdio>

namespace caesarui {
struct DateTime {
    int year = 2000, month = 1, day = 1, hour = 0, minute = 0;
    bool operator==(const DateTime&) const = default;
};
enum class DateReelMode { DateTime, Date, Time };
struct DateReelOptions {
    float width = 0;
    DateReelMode mode = DateReelMode::DateTime;
    bool chinese = false;
    int minuteStep = 1; // 1, 5, 10, 15, 30
    int minYear = 1900, maxYear = 2100;
    bool reducedMotion = false;
};

namespace reel_detail {
enum class Unit { Year, Month, Day, Hour, Minute };
inline int Days(int year, int month) {
    constexpr int lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    const bool leap = year%4 == 0 && (year%100 != 0 || year%400 == 0);
    return lengths[month-1] + (month == 2 && leap ? 1 : 0);
}
inline int Wrap(int i, int count) { return (i%count+count)%count; }
inline float Resist(float distance) { return distance/(2.f+.5f*std::abs(distance)); }

// Input, inertia and visual motion all use rows as their unit. The spring
// displacement is relative to the committed row, so a cyclic reel can roll
// across midnight without animating backwards through the entire day.
inline float Interact(int& index, int count, bool cyclic, float row, bool still,
                      float center, bool activated, bool hover) {
    using namespace instrument_detail;
    auto* storage = ImGui::GetStateStorage();
    const auto pos = ImGui::GetID("pos"), velocity = ImGui::GetID("velocity");
    const auto at = ImGui::GetID("at"), drag = ImGui::GetID("drag");
    const auto wheel = ImGui::GetID("wheel"), last = ImGui::GetID("last");
    const auto& io = ImGui::GetIO();
    const float dt = io.DeltaTime;
    const int frame = ImGui::GetFrameCount();
    const bool continuous = storage->GetInt(last,-1) == frame-1;
    ice_glass::Spring motion{storage->GetFloat(pos),storage->GetFloat(velocity)};
    const auto previous = ImGui::GetID("index");
    if (!continuous || storage->GetInt(previous,index) != index) motion = {};
    bool moving = continuous && storage->GetBool(drag);
    int delta = 0;
    bool wheelMoved = false;
    if (hover || ImGui::IsItemActive()) ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);
    if (ImGui::IsItemActivated() && ImGui::IsMouseClicked(0)) {
        storage->SetFloat(at,io.MousePos.y+motion.x*row);
        moving = false;
        motion.v = 0;
    }
    const bool pointer = ImGui::IsItemActive() && ImGui::IsMouseDown(0);
    if (pointer && ImGui::IsMousePosValid()) {
        if (ImGui::IsMouseDragging(0,4*Scale())) moving = true;
        if (moving) {
            float next = std::clamp((storage->GetFloat(at)-io.MousePos.y)/row,-500.f,500.f);
            if (!cyclic) {
                const float bound = std::clamp(next,-float(index),float(count-1-index));
                next = bound + Resist(next-bound);
            }
            const float rate = (next-motion.x)/(std::max)(.001f,dt);
            const float gain = 1-std::exp(-dt*36.f);
            motion.v += (std::clamp(rate,-32.f,32.f)-motion.v)*gain;
            motion.x = next;
        }
    } else {
        if (moving && ImGui::IsItemDeactivated() && ImGui::IsMouseReleased(0)) {
            // Estimate a short coast, round to an actual entry and preserve
            // release velocity for the final spring. Commit exactly once.
            delta = int(std::round(motion.x + (still ? 0.f : motion.v*.16f)));
        } else if (activated && ImGui::IsMouseReleased(0)) {
            delta = int(std::round((io.MousePos.y-center)/row));
        }
        moving = false;
        if (hover && io.MouseWheel != 0 && !io.KeyCtrl) {
            const float sum = std::clamp(storage->GetFloat(wheel)-io.MouseWheel,-100.f,100.f);
            delta = int(sum);
            storage->SetFloat(wheel,sum-delta);
            wheelMoved = true;
        }
        if (Focused()) {
            if (Key(ImGuiKey_UpArrow)) --delta;
            if (Key(ImGuiKey_DownArrow)) ++delta;
            if (Key(ImGuiKey_PageUp)) delta -= 5;
            if (Key(ImGuiKey_PageDown)) delta += 5;
            if (Key(ImGuiKey_Home)) delta = -index;
            if (Key(ImGuiKey_End)) delta = count-1-index;
        }
        if (!cyclic) delta = std::clamp(delta,-index,count-1-index);
        index = Wrap(index+delta,count);
        // A very large jump (e.g. End on the year column) should not spin
        // hundreds of entries under the pointer.
        motion.x = std::clamp(motion.x-delta,-5.f,5.f);
        motion.tick(0,dt,still,wheelMoved?42.f:21.f,.91f);
        if (std::abs(motion.x) < .001f && std::abs(motion.v) < .02f) motion = {};
    }
    storage->SetInt(last,frame);
    storage->SetInt(previous,index);
    storage->SetFloat(pos,motion.x);
    storage->SetFloat(velocity,motion.v);
    storage->SetBool(drag,moving);
    return motion.x;
}

inline void Format(char (&buf)[32], Unit unit, int n, bool chinese, bool compact) {
    constexpr const char* months[] = {"Jan","Feb","Mar","Apr","May","Jun",
                                      "Jul","Aug","Sep","Oct","Nov","Dec"};
    if (!compact && !chinese && unit == Unit::Month)
        std::snprintf(buf,sizeof(buf),"%s",months[n-1]);
    else if (unit == Unit::Year)
        std::snprintf(buf,sizeof(buf),"%04d%s",n,chinese && !compact ? "年" : "");
    else if (!compact && chinese && (unit == Unit::Month || unit == Unit::Day))
        std::snprintf(buf,sizeof(buf),"%d%s",n,unit == Unit::Month ? "月" : "日");
    else
        std::snprintf(buf,sizeof(buf),"%02d",n);
}

inline void DrawColumn(Unit unit, int& value, int first, int count, int step, bool chinese,
                       bool still, float width, float height, float row) {
    using namespace instrument_detail;
    ImGui::PushID(int(unit));
    const bool activated = Target("##reel",{width,height});
    const bool hover = ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride);
    const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    const float cy = (a.y+b.y)*.5f;
    const bool cyclic = unit != Unit::Year;
    int index = (value-first)/step;
    const float offset = Interact(index,count,cyclic,row,still,cy,activated,hover);
    value = first+index*step;
    if (ImGui::IsItemVisible()) {
        const float s = Scale();
        const bool compact = width < (unit == Unit::Year ? 70.f : 48.f)*s;
        if (hover || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
        auto* dl = ImGui::GetWindowDrawList();
        const ImVec2 tl{a.x+3*s,cy-row*.5f}, br{b.x-3*s,cy+row*.5f};
        const float highlight = Motion("hover",hover?1.f:0.f,still);
        if (highlight > .001f)
            dl->AddRectFilled(tl,br,Paint(Fade(AccentColor(),.13f*highlight)),row*.42f);
        FocusRing(tl,br,row*.42f);
        dl->PushClipRect(a,b,true);
        const int nearest = int(std::round(offset));
        for (int i=nearest-3;i<=nearest+3;++i) {
            if (!cyclic && (index+i<0 || index+i>=count)) continue;
            const float angle = (i-offset)*.35f;
            const float z = std::cos(angle);
            const float perspective = 4.f/(5.f-z);
            const float y = cy + row*3.36f*std::sin(angle)*perspective;
            const float fade = Clamp01(1-std::abs(y-cy)/(height*.52f));
            const float opacity = HighContrast() ? 1.f : fade*z;
            if (opacity <= .008f) continue;
            char text[32];
            Format(text,unit,first+Wrap(index+i,count)*step,chinese,compact);
            const float half = ImGui::GetTextLineHeight()*.5f;
            const int begin = dl->VtxBuffer.Size;
            const auto ink = Paint(Fade(Color(ImGuiCol_Text),opacity));
            Label(dl,{a.x,y-half},{b.x,y+half},ink,text);
            // Project onto the drum after tessellation. At the selected row
            // the scale is exactly one and text stays on the pixel grid.
            if (!HighContrast() && z < .999f) {
                for (int k=begin;k<dl->VtxBuffer.Size;++k) {
                    auto& p = dl->VtxBuffer[k].pos;
                    p.y = y+(p.y-y)*z*perspective;
                }
            }
        }
        dl->PopClipRect();
    }
    ImGui::PopID();
}
} // namespace reel_detail

// Click, drag, wheel or Tab between units. Up/Down step one, Page Up/Down
// step five and Home/End jump to the bounds. This function normalises invalid
// visible fields and returns true for both normalisation and committed edits.
inline bool DateReel(const char* id, DateTime& value, DateReelOptions o = {}) {
    using namespace instrument_detail;
    using namespace reel_detail;
    const DateTime before = value;
    const bool date = o.mode != DateReelMode::Time, time = o.mode != DateReelMode::Date;
    const int low = std::clamp(o.minYear,1,9999), high = std::clamp(o.maxYear,low,9999);
    const int step = o.minuteStep==5 || o.minuteStep==10 || o.minuteStep==15 || o.minuteStep==30
                   ? o.minuteStep : 1;
    if (date) {
        value.year = std::clamp(value.year,low,high);
        value.month = std::clamp(value.month,1,12);
        value.day = std::clamp(value.day,1,Days(value.year,value.month));
    }
    if (time) {
        value.hour = std::clamp(value.hour,0,23);
        value.minute = std::clamp(value.minute,0,59)/step*step;
    }
    const bool still = Still(o.reducedMotion);
    const float s = Scale(), h = std::round(178*s), w = Width(o.width), row = std::round(36*s);
    const float pad = (std::min)(8*s,w*.04f);
    const float gap = date && time ? 2*pad : 0.f;
    const float unit = (w-2*pad-gap)/((date?3.55f:0.f)+(time?2.f:0.f));
    ImGui::PushID(id);
    ImGui::BeginGroup();
    const auto a = ImGui::GetCursorScreenPos();
    const auto b = ImVec2{a.x+w,a.y+h};
    const float cy = a.y+h*.5f;
    auto* dl = ImGui::GetWindowDrawList();
    if (ImGui::IsRectVisible(a,b)) {
        const auto base = Color(ImGuiCol_FrameBg);
        const auto border = Color(ImGuiCol_Border);
        const auto band = Mix(base,AccentColor(),HighContrast()?.24f:.12f);
        dl->AddRectFilled(a,b,Paint(Fade(base,HighContrast()?1.f:.50f)),ImGui::GetStyle().ChildRounding);
        dl->AddRectFilled({a.x+pad,cy-row*.5f},{b.x-pad,cy+row*.5f},Paint(band),row*.5f);
        if (HighContrast())
            dl->AddRect({a.x+pad,cy-row*.5f},{b.x-pad,cy+row*.5f},Paint(border),row*.5f,0,2*s);
        if (time) {
            const float x = b.x-pad-unit;
            Label(dl,{x-6*s,cy-row*.5f},{x+6*s,cy+row*.5f},Paint(Color(ImGuiCol_Text)),":");
        }
        if (date && time) {
            const float x = b.x-pad-2*unit-gap*.5f;
            dl->AddLine({x,cy-row*.25f},{x,cy+row*.25f},Paint(border),s);
        }
    }
    const auto column = [&](Unit kind, int& v, int first, int count, int stride, float width) {
        DrawColumn(kind,v,first,count,stride,o.chinese,still,width,h,row);
    };
    ImGui::SetCursorScreenPos({a.x+pad,a.y});
    if (date) {
        const auto year = [&]() { column(Unit::Year,value.year,low,high-low+1,1,unit*1.45f); };
        if (o.chinese) { year(); ImGui::SameLine(0,0); }
        column(Unit::Month,value.month,1,12,1,unit*1.10f);
        ImGui::SameLine(0,0);
        const int days = Days(value.year,value.month);
        value.day = (std::min)(value.day,days);
        column(Unit::Day,value.day,1,days,1,unit);
        if (!o.chinese) { ImGui::SameLine(0,0); year(); }
        value.day = (std::min)(value.day,Days(value.year,value.month));
    }
    if (time) {
        if (date) ImGui::SameLine(0,gap);
        column(Unit::Hour,value.hour,0,24,1,unit);
        ImGui::SameLine(0,0);
        column(Unit::Minute,value.minute,0,60/step,step,unit);
    }
    ImGui::SameLine(0,0);
    ImGui::Dummy({pad,h});
    ImGui::EndGroup();
    ImGui::PopID();
    return value != before;
}
} // namespace caesarui
