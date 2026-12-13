#include <caesarui/caesarui.hpp>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace caesarui;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)

struct Capture {
    std::vector<GlassRequest> calls;
    static bool submit(void* ctx,ImDrawList* dl,const GlassRequest& r){
        CHECK(dl && r.surface.max.x>r.surface.min.x && r.surface.max.y>r.surface.min.y);
        static_cast<Capture*>(ctx)->calls.push_back(r);
        return true;
    }
    int count(SurfacePart part)const{
        int n=0;
        for(const auto& r:calls)n+=r.part==part;
        return n;
    }
};

int main(){
    auto* main=ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    io.DisplaySize={1000,1100};
    Design design;design.Apply();
    CHECK(io.Fonts->Build());
    Capture log;
    MaterialTable table;
    table.frosted.frost=.4f;
    GlassSurfaces frame{&Capture::submit,&log,1.f,true};
    frame.materials=&table;
    const auto begin=[&]{
        log.calls.clear();
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("compound",nullptr,ImGuiWindowFlags_NoDecoration);
    };
    const auto end=[]{ImGui::End();ImGui::Render();};
    bool enabled=true;
    int choice=0;
    float level=.6f;
    const char* names[]={"One","Two"};
    DateTime date{2024,2,29,18,30};
    const auto draw=[&]{
        Switch("play",enabled);
        Slider("level",level,0.f,1.f,236);
        Segmented("tabs",choice,names,2,236);
        DateReel("date",date,{.width=390});
        SlideToConfirm("confirm",false,260);
    };
    begin();
    {
        MaterialScope all(frame,SurfaceStyle::Frosted());
        CHECK(MaterialScope::Current()==&all);
        auto* second=ImGui::CreateContext();
        ImGui::SetCurrentContext(second);
        CHECK(!MaterialScope::Current());
        ImGui::DestroyContext(second);ImGui::SetCurrentContext(main);
        {
            MaterialScope thumb(frame,SurfaceStyle::Liquid({.refraction=0.f},GlassBackdrop::Wallpaper),SurfacePart::Thumb);
            draw();
            CHECK(log.count(SurfacePart::Track)==4 && log.count(SurfacePart::Thumb)==3);
            CHECK(log.count(SurfacePart::Panel)==1 && log.count(SurfacePart::Selection)==2);
            int clearLenses=0;
            for(const auto& r:log.calls){
                if(r.part==SurfacePart::Thumb)CHECK(r.surface.bend==0 && r.backdrop==GlassBackdrop::Wallpaper);
                else if(r.part==SurfacePart::Selection){
                    CHECK(r.edgeOnly && r.coating.w==0.f && r.surface.frost==0.f && r.backdrop==GlassBackdrop::Content);
                    ++clearLenses;
                }else CHECK(r.surface.frost==.4f && r.backdrop==GlassBackdrop::Content);
            }
            CHECK(clearLenses==2);
        }
        CHECK(MaterialScope::Current(SurfacePart::Thumb)==&all);
        log.calls.clear();
        {
            MaterialScope inner(frame,SurfaceStyle::Solid(),SurfacePart::Track);
            Switch("nested",enabled);
            CHECK(log.calls.size()==1 && log.calls[0].part==SurfacePart::Thumb);
            CHECK(log.calls[0].surface.frost==.4f);
        }
        log.calls.clear();
        Button("explicit",{},frame,SurfaceStyle::Solid());
        CHECK(log.calls.empty());
        Button("primary",{.variant=ButtonVariant::Primary});
        IconButton("icon",Icon::Plus,nullptr,false,30,true);
        ActionButton("Publish",ActionState::Idle,{.width=180});
        ButtonGroup("group",names,2);
        Chip("Tag",enabled);
        int value=2;
        Stepper("count",value,0,8);
        std::string query;
        InputText("field",query,{.width=245});
        SearchableSelect("find",choice,query,names,2,{.width=245});
        LinearProgress(.6f,{180,10});
        CircularProgress(.5f,32);
        CHECK(log.count(SurfacePart::Action)>=2 && log.count(SurfacePart::Body)>=3);
        CHECK(log.count(SurfacePart::Track)>=4 && log.count(SurfacePart::Selection)>=1);
    }
    CHECK(!MaterialScope::Current());
    end();
    for(int k=0;k<4;++k){
        begin();
        {
            auto f=frame;
            if(k==2)f.highContrast=true;
            if(k==3)f.submit=nullptr;
            GlassPatch invisible;invisible.paint.opacity=0.f;
            const auto style=k==0?SurfaceStyle::Solid():k==1?SurfaceStyle::Frosted(invisible):SurfaceStyle::Acrylic();
            MaterialScope scope(f,style);
            draw();
            CHECK(log.calls.empty()&&enabled&&choice==0&&level==.6f&&date.day==29);
        }
        end();
    }
    // Both ordinary sliders and the ruler use this thumb painter. Check the
    // actual drawn face on light solid, with and without a custom fill.
    begin();
    {
        Design light;light.mode=ThemeMode::Light;light.Rebuild();light.Apply();
        auto f=frame;f.light=true;
        auto* dl=ImGui::GetWindowDrawList();
        const auto p=ImGui::GetCursorScreenPos();
        const ImU32 custom=IM_COL32(25,98,160,255);
        const auto testFace=[&](SurfaceStyle style,ImU32 expect){
            auto offset=dl->VtxBuffer.Size;
            MaterialScope scope(f,style,SurfacePart::Thumb);
            instrument_detail::LensThumb(dl,{p.x+5,p.y+5},{p.x+37,p.y+23},9,0,0);
            int found=0;
            for(int i=offset;i<dl->VtxBuffer.Size;++i)found+=dl->VtxBuffer[i].col==expect;
            CHECK(found>=4);
        };
        log.calls.clear();
        testFace(SurfaceStyle::Solid(),IM_COL32_WHITE);
        testFace(SurfaceStyle::Solid({.fill=SurfaceColor::Fixed(custom)}),custom);
        CHECK(log.calls.empty());
        design.Apply();
    }
    end();
    ice_glass::Theme legacy;
    begin();
    legacy.begin_frame();
    {
        MaterialScope look(frame,SurfaceStyle::Acrylic());
        legacy.toggle("toggle",&enabled);
        legacy.segmented("seg",&choice,names,2);
        legacy.progress("progress",.42f);
        CHECK(log.count(SurfacePart::Thumb)==1&&log.count(SurfacePart::Track)==3);
        CHECK(log.count(SurfacePart::Selection)==1);
    }
    log.calls.clear();legacy.toggle("outside",&enabled);CHECK(log.calls.empty());
    end();
    TableState state;state.selected=0;
    DataColumn columns[]={{"Name"},{"Count"}};
    for(int i=0;i<3;++i){
        begin();
        {
            MaterialScope look(frame,SurfaceStyle::Acrylic());
            DataTable("table",columns,2,100000,state,[](int n){return n;},
                      [](TableCell cell){cell.Text("row");},{.height=300});
            CHECK(log.count(SurfacePart::Panel)==1 && log.calls.size()<=3);
            if(i==2)CHECK(log.count(SurfacePart::Selection)==1);
            Button("trigger");
            if(!i)ImGui::OpenPopup("popover");
            if(BeginMenuPopover("popover",2,220)){PopoverMenuItem("item");EndPopover();}
            if(i==2)CHECK(log.count(SurfacePart::Popup)==1);
        }
        end();
    }
    ImGui::DestroyContext();
}
