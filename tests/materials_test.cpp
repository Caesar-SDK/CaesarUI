#include <caesarui/card.hpp>
#include <caesarui/components.hpp>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace caesarui;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
struct Recorder {
    GlassRequest last{};
    int count=0;
    static bool submit(void* user,ImDrawList*,const GlassRequest& r){
        auto& self=*static_cast<Recorder*>(user);
        self.last=r;
        ++self.count;
        return true;
    }
};

int main(){
    MaterialTable app, other;
    GlassPatch right;
    const auto values=[&]{return Resolve(SurfaceStyle::Frosted(right),&app);};
    CHECK(values().frost==.62f);
    app.frosted.frost=.46f;
    right.refraction=8.f;
    CHECK(values().frost==.46f&&values().refraction==8);
    CHECK(Resolve(SurfaceStyle::Frosted(),&other).frost==.62f);
    CHECK(Resolve(SurfaceStyle::Liquid(),&app).frost==.06f);
    right.frost=0.f;
    app.frosted.frost=.8f;
    CHECK(Resolve(SurfaceStyle::Frosted(),&app).frost==.8f&&values().frost==0);
    right.frost.reset();
    CHECK(values().frost==.8f&&values().refraction==8);
    app.frosted={};
    CHECK(values().frost==.62f&&values().refraction==8);
    app.frosted.refraction=-12.f;
    right.refraction=std::numeric_limits<float>::quiet_NaN();
    right.gloss=15.f;
    CHECK(values().refraction==-12&&values().gloss==2.5f);
    app.solid.fill=SurfaceColor::Fixed(0);
    CHECK(Resolve(SurfaceStyle::Solid(),&app).fill.role==SurfaceColor::Role::Fixed);
    app={};
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    io.DisplaySize={640,480};
    CHECK(io.Fonts->Build());
    Recorder calls;
    GlassSurfaces frame{&Recorder::submit,&calls,2.f};
    frame.materials=&app;
    auto begin=[]{
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize({540,400});
        ImGui::Begin("test",nullptr,ImGuiWindowFlags_NoDecoration);
    };
    auto end=[]{ImGui::End(); ImGui::Render();};
    begin();end();
    io.AddMousePosEvent(140,61);
    begin();
    const ImVec2 a{40,60},b{340,230};
    const auto paint=[&](const SurfaceStyle& s){return frame.Paint(a,b,18,s);};
    CHECK(paint(SurfaceStyle::Liquid()));
    CHECK(calls.last.pointerBend>0&&calls.last.pointerRadius==110&&calls.last.surface.radius==36);
    right={};
    right.pointerRadius=0.f;
    CHECK(paint(SurfaceStyle::Frosted(right))&&calls.last.pointerBend==0);
    right={};
    right.frost=right.veil=right.refraction=right.gloss=right.pointerBend=0.f;
    CHECK(paint(SurfaceStyle::Frosted(right,GlassBackdrop::Wallpaper)));
    CHECK(calls.last.surface.bend==0&&calls.last.surface.gloss==0&&calls.last.surface.frost==0);
    CHECK(calls.last.pointerBend==0&&calls.last.coating.w==0&&calls.last.backdrop==GlassBackdrop::Wallpaper);
    const auto desktop=SurfaceStyle::Acrylic({},GlassBackdrop::Desktop);
    int count=calls.count;
    CHECK(!paint(desktop)&&!paint(SurfaceStyle::Solid()));
    right.paint.opacity=0.f;
    CHECK(!paint(SurfaceStyle::Liquid(right))&&count==calls.count);
    frame.desktopAvailable=true;
    CHECK(paint(desktop)&&calls.last.backdrop==GlassBackdrop::Desktop);
    frame.highContrast=true;
    CHECK(!paint(desktop)&&!paint(SurfaceStyle::Frosted())&&count+1==calls.count);
    frame.highContrast=false;
    end();
    io.AddMousePosEvent(160,145);
    begin();
    CHECK(paint(SurfaceStyle::Liquid())&&calls.last.pointerBend==0);
    end();

    // Keep identical item IDs across material switches during a press,
    // including a completely invisible surface, and navigate with Space.
    frame.dpi=1;
    SurfaceStyle styles[]={SurfaceStyle::Liquid(),SurfaceStyle::Frosted(),SurfaceStyle::Acrylic(),
                           SurfaceStyle::Solid(),SurfaceStyle::Liquid(right)};
    for(bool card:{false,true}){
        ImGuiID id=0;
        ImVec2 size{};
        auto draw=[&](int n,bool focus=false){
            begin();
            ImGui::SetCursorScreenPos({60,60});
            if(focus){ImGui::SetKeyboardFocusHere();ImGui::SetNavCursorVisible(true);}
            bool pressed=card?interactive_card(frame,"card",{144,80},styles[n]):
                              Button("Play",{.width=144},frame,styles[n]);
            if(!id){id=ImGui::GetItemID();size=ImGui::GetItemRectSize();}
            auto current=ImGui::GetItemRectSize();
            CHECK(id==ImGui::GetItemID()&&current.x==size.x&&current.y==size.y);
            if(focus==false && ImGui::IsKeyPressed(ImGuiKey_Space))CHECK(ImGui::IsItemFocused());
            end();
            return pressed;
        };
        io.AddMousePosEvent(100,75);draw(0);
        for(int i=0;i<5;++i){
            draw(i);
            io.AddMouseButtonEvent(0,true);CHECK(!draw(i));
            io.AddMouseButtonEvent(0,false);CHECK(draw((i+1)%5));
            draw(i,true);draw((i+1)%5);
            io.AddKeyEvent(ImGuiKey_Space,true);CHECK(draw(i));
            io.AddKeyEvent(ImGuiKey_Space,false);draw(i);
        }
    }
    ImGui::DestroyContext();
}
