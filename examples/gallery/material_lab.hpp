#pragma once
#include <caesarui/glass.hpp>
#include "locale.hpp"
#include <charconv>
#include <cstdio>
#include <string>

namespace caesar_gallery {
struct MaterialLab {
    using Table=caesarui::MaterialTable;
    using Patch=caesarui::GlassPatch;
    using Paint=caesarui::PaintPatch;
    using Style=caesarui::SurfaceStyle;
    using Color=caesarui::SurfaceColor;
    using Source=caesarui::GlassBackdrop;
    Table app,local;
    int view=0, material=0, target=0, source=0, copyMode=2, previewState=0;
    bool follow=false, freezeColor=false;
    int part=0;
    static constexpr const char* partKeys[]={"All","Body","Panel","Track","Thumb","Selection","Action","Popup"};
    static constexpr caesarui::SurfacePart parts[]={caesarui::SurfacePart::All,caesarui::SurfacePart::Body,
        caesarui::SurfacePart::Panel,caesarui::SurfacePart::Track,caesarui::SurfacePart::Thumb,
        caesarui::SurfacePart::Selection,caesarui::SurfacePart::Action,caesarui::SurfacePart::Popup};
    float radius=18;
    static constexpr const char* keys[]={"Liquid","Frosted","Acrylic","Solid"};
    static const char* name(int i){
        const char* names[]={tr("Liquid glass","液态玻璃"),tr("Frosted glass","磨砂玻璃"),
                              tr("Acrylic","亚克力"),tr("Solid","实色")};
        return names[i];
    }
    static Patch& glass(Table& t,int k){return k==0?t.liquid:k==1?t.frosted:t.acrylic;}
    static Paint& paint(Table& t,int k){return k==3?t.solid:glass(t,k).paint;}
    static Style make(int k,Table& table,Source b) {
        switch(k) {
            case 0:return Style::Liquid(table.liquid,b);
            case 1:return Style::Frosted(table.frosted,b);
            case 2:return Style::Acrylic(table.acrylic,b);
            default:return Style::Solid(table.solid);
        }
    }
    Source backdrop() const {
        return view==3?Source::Desktop:source==1?Source::Wallpaper:Source::Content;
    }
    Style style(int k,bool custom=true){
        Table empty;
        return make(k,custom?local:empty,backdrop());
    }
    void setView(int v){
        view=v;
        if(view==1)material=1;
        if(view==3)material=2;
        target=0;
    }
    static std::string literal(float value) {
        char text[48];
        auto result=std::to_chars(text,text+sizeof(text),value);
        std::string s(text,result.ptr);
        if(s.find_first_of(".eE")==std::string::npos)s+=".0";
        return s+"f";
    }
    struct Field {
        const char *en,*zh,*key;
        float low,high;
        float caesarui::ResolvedMaterial::*resolved;
        std::optional<float> Paint::*base;
        std::optional<float> Patch::*optic;
        std::optional<float>& at(Table& t,int k)const{
            return base?paint(t,k).*base:glass(t,k).*optic;
        }
    };
    // This descriptor list also drives the clipboard output. Omitted fields
    // must never be materialized by merely inspecting a slider.
    static constexpr Field fields[]={
        {"Opacity","不透明度","opacity",0,1,&caesarui::ResolvedMaterial::opacity,&Paint::opacity,nullptr},
        {"Stroke","边框宽度","borderWidth",0,4,&caesarui::ResolvedMaterial::borderWidth,&Paint::borderWidth,nullptr},
        {"Frost","雾度","frost",0,1,&caesarui::ResolvedMaterial::frost,nullptr,&Patch::frost},
        {"Tint weight","底色占比","veil",0,1,&caesarui::ResolvedMaterial::veil,nullptr,&Patch::veil},
        {"Refraction","边缘折射","refraction",-96,96,&caesarui::ResolvedMaterial::refraction,nullptr,&Patch::refraction},
        {"Gloss","光泽","gloss",0,2.5f,&caesarui::ResolvedMaterial::gloss,nullptr,&Patch::gloss},
        {"Pointer bend","指针折射","pointerBend",-60,60,&caesarui::ResolvedMaterial::pointerBend,nullptr,&Patch::pointerBend},
        {"Pointer radius","影响半径","pointerRadius",0,280,&caesarui::ResolvedMaterial::pointerRadius,nullptr,&Patch::pointerRadius}
    };
    static std::string colorCode(Color color,bool freeze){
        if(!freeze){
            if(color.role==Color::Role::Component)return "SurfaceColor::Component()";
            if(color.role==Color::Role::Accent)return "SurfaceColor::Accent()";
            if(color.role==Color::Role::Border)return "SurfaceColor::Border()";
        }
        const auto rgba=freeze?ImGui::ColorConvertFloat4ToU32(color.Get(ImGui::GetStyleColorVec4(ImGuiCol_ChildBg))):color.value;
        char buf[60];std::snprintf(buf,sizeof buf,"SurfaceColor::Fixed(0x%08Xu)",unsigned(rgba));return buf;
    }
    std::string code(){return code(copyMode);}
    std::string code(int mode){
        const int k=material;
        const bool application=mode==0, snapshot=mode==2;
        auto& t=application?app:local;
        const auto resolved=caesarui::Resolve(style(k),&app);
        const char* members[]={"liquid","frosted","acrylic","solid"};
        std::string out="using namespace caesarui;\n";
        if(application)out+=std::string("auto& patch = materials.")+members[k]+";\npatch = {};\n";
        else out+=k==3?"PaintPatch patch{};\n":"GlassPatch patch{};\n";
        const std::string base=k==3?"patch.":"patch.paint.";
        const auto& p=paint(t,k);
        if(snapshot||p.fill)out+=base+"fill = "+colorCode(snapshot?resolved.fill:*p.fill,snapshot&&freezeColor)+";\n";
        if(snapshot||p.border)out+=base+"border = "+colorCode(snapshot?resolved.border:*p.border,snapshot&&freezeColor)+";\n";
        for(auto& f:fields){
            if(k==3 && !f.base)continue;
            if(!application && backdrop()==Source::Desktop && f.optic &&
               f.optic!=&Patch::veil && f.optic!=&Patch::gloss)continue;
            auto& v=f.at(t,k);
            if(snapshot||v)out+=(f.base?base:"patch.")+f.key+" = "+literal(snapshot?resolved.*f.resolved:*v)+";\n";
        }
        if(application)return out+"frame.materials = &materials;\n";
        out+=std::string("const auto style = SurfaceStyle::")+keys[k]+"(patch";
        if(k!=3)out+=backdrop()==Source::Desktop?", GlassBackdrop::Desktop":
            backdrop()==Source::Wallpaper?", GlassBackdrop::Wallpaper":", GlassBackdrop::Content";
        if(view==4){
            out+=");\n{\n";
            if(part)out+="    MaterialScope base(frame, SurfaceStyle::Frosted());\n";
            out+=std::string("    MaterialScope look(frame, style, SurfacePart::")+partKeys[part]+");\n";
            out+="    static bool enabled = true;\n    Switch(\"Playback\", enabled);\n";
            out+="    static float level = 0.6f;\n    Slider(\"level\", level, 0.f, 1.f);\n";
            out+="    static int mode = 0;\n    const char* modes[] = {\"Stereo\", \"Mono\"};\n";
            out+="    Segmented(\"mode\", mode, modes, 2);\n    Select(\"output\", mode, modes, 2);\n";
            out+="    static DateTime date{2026,12,13,9,30};\n    DateReel(\"time\", date);\n";
            return out+"    Button(\"Apply\", {.variant=ButtonVariant::Primary});\n}\n";
        }
        return out+");\ndraw_card(frame, a, b, style, "+literal(radius)+");\n";
    }
};
}
