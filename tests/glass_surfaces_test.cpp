#include <caesarui/glass.hpp>
#include <cstdio>
using namespace caesarui;
namespace {
struct Record {
    int calls=0;
    bool accept=true;
    GlassRequest request{};
    static bool Submit(void* context,ImDrawList* draw,const GlassRequest& request){
        if(!context||!draw)return false;
        auto& s=*static_cast<Record*>(context);
        ++s.calls;s.request=request;return s.accept;
    }
};
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"Line %d: %s\n",__LINE__,#x);return 1;}}while(false)
}
int main(){
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.DisplaySize={640,400};
    io.DeltaTime=1.f/60.f;
    CHECK(io.Fonts->Build());
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({10,10});
    ImGui::SetNextWindowSize({400,260});
    ImGui::Begin("test");
    const ImVec2 a{40,60},b{240,130};
    auto* draw=ImGui::GetWindowDrawList();
    draw->PushClipRect({50,55},{209,126},true);
    Record record;
    GlassSurfaces glass{&Record::Submit,&record,2.f,true,false,false};
    GlassOptions opts{.material=CardMaterial::Frosted,.backdrop=GlassBackdrop::Wallpaper,.radius=11.f};
    const auto cursor=ImGui::GetCursorScreenPos();
    const int vtx=draw->VtxBuffer.Size;
    CHECK(glass.Paint(a,b,opts));
    CHECK(draw->VtxBuffer.Size==vtx);
    CHECK(record.calls==1&&record.request.backdrop==GlassBackdrop::Wallpaper);
    CHECK(record.request.surface.radius==22.f&&record.request.surface.bend>0.f&&record.request.pointerBend==0.f);
    CHECK(record.request.surface.clipMin.x==50&&record.request.surface.clipMax.x==209);
    CHECK(ImGui::GetCursorScreenPos().x==cursor.x&&ImGui::GetCursorScreenPos().y==cursor.y);
    opts.backdrop=GlassBackdrop::Content;
    CHECK(glass.Paint(a,b,opts));
    CHECK(record.calls==2&&record.request.backdrop==GlassBackdrop::Content);
    CHECK(!glass.Paint({0,0},{1,1},opts)&&record.calls==2);
    record.accept=false;
    CHECK(!glass.Paint(a,b,opts)&&record.calls==3&&draw->VtxBuffer.Size>vtx);
    auto before=draw->VtxBuffer.Size;
    glass.highContrast=true;record.accept=true;
    CHECK(!glass.Paint(a,b,opts)&&record.calls==3&&draw->VtxBuffer.Size>before);
    before=draw->VtxBuffer.Size;
    glass.highContrast=false;glass.submit=nullptr;
    CHECK(!glass.Paint(a,b,opts)&&draw->VtxBuffer.Size>before);
    draw->PopClipRect();
    ImGui::End();
    ImGui::Render();
    ImGui::DestroyContext();
}
