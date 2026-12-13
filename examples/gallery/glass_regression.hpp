#pragma once
#ifdef _WIN32
#include <ice_glass/dx11_imgui.hpp>
#include <caesarui/dx11_glass.hpp>
#endif
#include <caesarui/glass.hpp>
#include <array>
#include <algorithm>
#include "locale.hpp"

namespace caesar_gallery::glass_regression {
#ifdef _WIN32
using Lens=ice_glass::dx11::Lens;
#endif
struct Panel {
    ImVec2 a,b;
    float Width() const{return b.x-a.x;}
    float Height() const{return b.y-a.y;}
};
struct Pass {
    void* context=nullptr;
#ifdef _WIN32
    std::array<Lens,5> lenses{};
    std::array<ice_glass::dx11::Coating,5> coats{};
#else
    std::array<caesarui::GlassRequest,5> requests{};
#endif
    std::size_t count=0;
    static bool collect(void* user,ImDrawList*,const caesarui::GlassRequest& r){
        auto& group=*static_cast<Pass*>(user);
#ifdef _WIN32
        if(group.count>=group.lenses.size())return false;
        group.lenses[group.count]=caesarui::dx11::MakeLens(r);
        group.coats[group.count++]=caesarui::dx11::MakeCoating(r);
#else
        if(group.count>=group.requests.size())return false;
        group.requests[group.count++]=r;
#endif
        return true;
    }
};
struct Fixture {
    bool alternateWall=false, alternateContent=false, bypass=false;
    bool pointerFixture=false; // Fixed input for pixel tests only.
    // Reference defaults: identical for every surface. Layout changes radius.
    static constexpr float frost=.14f, gloss=.76f, bend=12.f, opacity=.95f;
    Pass frame;
    ImDrawCallback callback=nullptr;

    void render(ImVec2 start,float width,float dpi,ImFont* title,ImFont* captionFont,ImU32 ink,ImU32 secondary,
                ImU32 frameColor,ImU32 fallback,bool optics,bool contrast,
                const caesarui::GlassSurfaces* live=nullptr,
                const caesarui::SurfaceStyle& style=caesarui::SurfaceStyle::Liquid()) {
        auto* draw=ImGui::GetWindowDrawList();
        const auto s=[=](float n){return n*dpi;};
        const bool two=width>=s(600);
        const float gap=s(16), height=s(184), cell=two?(width-gap)*.5f:width;
        // Keep the locked reference pixels stable. The live fixture pairs
        // foreground and underlay palettes for the current window theme.
        const bool day=live&&live->light&&!contrast;
        const ImU32 pale=day?ink:IM_COL32(243,246,252,255), mist=day?IM_COL32(52,66,96,255):IM_COL32(204,217,237,255);
        const ImU32 wallA=day?(alternateWall?IM_COL32(201,227,240,255):IM_COL32(223,222,247,255)):
                              (alternateWall?IM_COL32(45,75,99,255):IM_COL32(44,46,83,255));
        const ImU32 wallB=day?(alternateWall?IM_COL32(190,226,216,255):IM_COL32(246,214,223,255)):
                              (alternateWall?IM_COL32(50,92,97,255):IM_COL32(115,66,94,255));
        const ImU32 mediaA=alternateContent?IM_COL32(132,204,222,255):IM_COL32(242,157,107,255);
        const ImU32 mediaB=day?(alternateContent?IM_COL32(118,160,230,255):IM_COL32(197,128,186,255)):
                               (alternateContent?IM_COL32(60,89,181,255):IM_COL32(151,70,139,255));
        const auto point=[](Panel p,float a,float b){return ImVec2{p.a.x+a,p.a.y+b};};
        const auto panel=[](ImVec2 a,float w,float h){return Panel{a,{a.x+w,a.y+h}};};
        const auto text=[&](ImFont* font,ImVec2 at,ImU32 color,const char* str) {
            draw->AddText(font,font->FontSize,{std::round(at.x),std::round(at.y)},color,str);
        };
        const char* labels[]={tr("Playback bar","播放底栏"),tr("Selected row","列表选中态"),
                              tr("Queue overlay","播放队列"),tr("Active lyric","歌词高亮")};
        const char* sources[]={tr("SOURCE / COVER ART","取样 · 封面"),
            tr("SOURCE / LIST BACKDROP","取样 · 列表背景"),tr("SOURCE / UNDERLYING ROWS","取样 · 底层列表"),
            tr("SOURCE / NEXT LYRIC","取样 · 下一句歌词")};
        std::array<Panel,4> cards{};
        std::array<Panel,5> panes{};
        frame.count=0;
#ifdef _WIN32
        frame.coats={};
#endif
        for(int n=0;n<4;++n) {
            ImVec2 p{start.x+(two?(n%2)*(cell+gap):0),start.y+(two?n/2:n)*(height+gap)};
            text(title,p,ink,labels[n]);
            text(captionFont,{p.x,p.y+s(28)},secondary,sources[n]);
            auto b=cards[n]=panel({p.x,p.y+s(53)},cell,height-s(53));
            draw->PushClipRect(b.a,b.b,true);
            draw->AddRectFilledMultiColor(b.a,b.b,wallA,wallB,wallB,wallA);
            draw->AddCircle(b.b,s(85),IM_COL32(231,227,248,38),56,s(1));
            draw->AddCircle(b.b,s(118),IM_COL32(231,227,248,28),64,s(1));
            const float cw=b.Width(), dh=b.Height();
            switch(n){
            case 0: {
                const float tile=(cw-s(60))/3;
                for(int k=0;k<3;++k) {
                    const auto a=point(b,s(18)+k*(tile+s(12)),s(16));
                    draw->AddRectFilledMultiColor(a,{a.x+tile,a.y+s(99)},mediaA,mediaB,mediaB,mediaA);
                    draw->AddCircle({a.x+tile*.56f,a.y+s(49)},std::min(tile*.31f,s(27)),pale,30,s(1));
                    draw->AddLine({a.x+tile*.32f,a.y+s(71)},{a.x+tile*.82f,a.y+s(28)},mist,s(1));
                }
                panes[0]=panel(point(b,s(8),dh-s(49)),cw-s(16),s(40));
                break;
            }
            case 1: {
                for(int k=0;k<3;++k) {
                    const auto a=point(b,s(22),s(15.f+37.f*k));
                    draw->AddRectFilled(a,{a.x+s(20),a.y+s(20)},k==1?mediaA:mediaB,s(5));
                    if(k!=1)text(captionFont,{a.x+s(30),a.y},mist,k==0?tr("Night garden","夜色花园"):tr("Soft focus","柔焦"));
                }
                const auto a=point(b,cw-s(89),s(58));
                draw->AddRectFilled(a,{a.x+s(55),a.y+s(5)},mediaA,s(2));
                panes[1]=panel(point(b,s(10),s(44)),cw-s(20),s(39));
                break;
            }
            case 2: {
                for(int k=0;k<3;++k) {
                    const auto a=point(b,s(14),s(16.f+35.f*k));
                    draw->AddRectFilled(a,{b.b.x-s(19),a.y+s(9)},k==1?mediaA:mediaB,s(4));
                }
                text(captionFont,point(b,s(16),s(101)),mist,tr("Library underneath","底层曲库"));
                panes[2]=panel(point(b,cw*.47f,s(8)),cw*.53f-s(9),dh-s(16));
                break;
            }
            default: {
                text(captionFont,point(b,s(20),s(11)),mist,tr("Where the shadows end","在影子尽头"));
                const char* next=alternateContent?tr("We follow the northern lights","我们追着北极光"):
                                                     tr("We follow the morning light","我们追着晨光");
                text(title,point(b,s(20),s(92)),day?mist:mediaA,next);
                panes[3]=panel(point(b,s(9),s(41)),cw-s(18),s(38));
                panes[4]=panel(point(b,s(9),s(88)),cw-s(18),s(34));
                break;
            }
            }
            draw->PopClipRect();
        }
        // Paint all four underlays before capturing. Every pane below reads the
        // same immutable snapshot. Their foreground labels aren't in it.
        const auto clipA=draw->GetClipRectMin(),clipB=draw->GetClipRectMax();
        const ImVec2 mouse=ImGui::GetIO().MousePos;
        const bool enabled=optics&&!contrast&&!bypass&&callback;
        if(live && !bypass) {
            // Defer the borders until after a single shared capture of all underlays.
            auto group=*live;
            group.context=&frame;
            group.submit=enabled?&Pass::collect:nullptr;
            ImDrawListSplitter layers;
            layers.Split(draw,2);
            layers.SetCurrentChannel(draw,1);
            for(const auto& p:panes)group.Paint(p.a,p.b,11,style);
            layers.SetCurrentChannel(draw,0);
            if(frame.count){
                draw->AddCallback(callback,&frame,sizeof(frame));
#ifndef _WIN32
                draw->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
#endif
            }
            layers.Merge(draw);
        }
#ifndef _WIN32
        // Same five surfaces and reference parameters as the D3D fixture.
        if(!live&&enabled)for(const auto& p:panes){
            if(p.b.x<=clipA.x || p.b.y<=clipA.y || p.a.x>=clipB.x || p.a.y>=clipB.y)continue;
            const bool touch=mouse.x>=p.a.x&&mouse.x<p.b.x&&mouse.y>=p.a.y&&mouse.y<p.b.y;
            caesarui::GlassRequest req{
                {p.a,p.b,touch?mouse:p.a,s(11),s(bend),frost,touch?1.f:0.f,0.f,
                 ice_glass::Tone::Neutral,dpi,opacity,gloss,0.f,clipA,clipB},
                caesarui::GlassBackdrop::Content,touch?s(6.f):0.f,s(55)
            };
            Pass::collect(&frame,draw,req);
        }
#else
        if(!live) for(const auto& p:panes) {
            if(p.b.x<=clipA.x || p.b.y<=clipA.y || p.a.x>=clipB.x || p.a.y>=clipB.y)continue;
            auto& lens=frame.lenses[frame.count++];
            lens={p.a.x,p.a.y,p.Width(),p.Height(),s(11),s(bend),frost,0.f,0.f,0.f,0.f,0.f,
                  dpi,opacity,gloss,0.f};
            lens.clipLeft=clipA.x; lens.clipTop=clipA.y;
            lens.clipRight=clipB.x; lens.clipBottom=clipB.y;
            if(ImGui::IsWindowHovered() && mouse.x>=std::max(p.a.x,clipA.x) &&
               mouse.y>=std::max(p.a.y,clipA.y) && mouse.x<std::min(p.b.x,clipB.x) &&
               mouse.y<std::min(p.b.y,clipB.y) && !pointerFixture) {
                lens.mouseX=mouse.x; lens.mouseY=mouse.y;
                lens.pointerBend=s(6.f); lens.pointerRadius=s(55);
            }
            if(pointerFixture && frame.count==1){
                lens.mouseX=p.a.x+p.Width()*.32f; lens.mouseY=p.a.y+s(2.f);
                lens.pointerBend=s(6.f); lens.pointerRadius=s(55);
            }
        }
#endif
        if(!live && enabled && frame.count){
            draw->AddCallback(callback,&frame,sizeof(frame));
#ifndef _WIN32
            draw->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
#endif
        }
        else if(!live && !bypass) for(const auto& p:panes){
            const auto col=contrast?fallback:ImU32((fallback&0xffffffu)|0x53000000u);
            draw->AddRectFilled(p.a,p.b,col,s(11));
            draw->AddRect(p.a,p.b,frameColor,s(11),0,s(1));
        }
        if(!bypass) {
        const bool opaque=contrast || !enabled || (live && style.Material()==caesarui::CardMaterial::Solid);
        if(opaque){
            text(title,point(panes[4],s(12),s(4)),ink,
                 alternateContent?tr("We follow the northern lights","我们追着北极光"):tr("We follow the morning light","我们追着晨光"));
        }
        for(int n=0;n<4;++n) {
            auto p=panes[n];
            draw->PushClipRect(p.a,p.b,true);
            const auto front=contrast||live||!enabled?ink:pale;
            if(n==0) {
                const auto a=point(p,p.Width()*.5f,s(20));
                draw->AddTriangleFilled({a.x-s(4),a.y-s(6)},{a.x-s(4),a.y+s(6)},{a.x+s(6),a.y},front);
                draw->AddLine(point(p,s(18),s(21)),point(p,p.Width()*.5f-s(28),s(21)),front,s(1));
                draw->AddLine(point(p,p.Width()*.5f+s(28),s(21)),point(p,p.Width()-s(18),s(21)),front,s(1));
            } else if(n==1) text(title,point(p,s(42),s(8)),front,tr("After the rain","雨过之后"));
            else if(n==2) {
                text(title,point(p,s(12),s(12)),front,tr("Up next","接下来播放"));
                text(captionFont,point(p,s(12),s(77)),front,tr("04 tracks","04 首歌曲"));
            } else text(title,point(p,s(12),s(7)),front,tr("Hold this moment","留住这一刻"));
            draw->PopClipRect();
        }
        }
        for(const auto& b:cards) draw->AddRect(b.a,b.b,frameColor,0.f,0,s(1));
        ImGui::Dummy({width,(two?2.f:4.f)*(height+gap)-gap});

    }
};
}
