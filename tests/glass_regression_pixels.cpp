#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
struct Rect{int x,y,r,b;};
struct Image {
    int w=0,h=0;
    std::vector<std::uint8_t> px;
    bool Read(const std::filesystem::path& p){
        std::ifstream f(p,std::ios::binary);
        std::array<unsigned char,54> a{};
        if(!f.read(reinterpret_cast<char*>(a.data()),a.size()))return false;
        const auto u=[&](int i) {
            return std::uint32_t(a[i])|(std::uint32_t(a[i+1])<<8)|
                   (std::uint32_t(a[i+2])<<16)|(std::uint32_t(a[i+3])<<24);
        };
        w=int(u(18));h=-int(u(22));
        if(a[0]!='B'||a[1]!='M'||w<1||w>4096||h<1||h>4096||a[28]!=32||
           u(30)!=0||u(10)<54) return false;
        px.resize(std::size_t(w)*h*4);
        f.seekg(u(10));
        return bool(f.read(reinterpret_cast<char*>(px.data()),px.size()));
    }
    const std::uint8_t* Color(int x,int y)const{return px.data()+4*(std::size_t(y)*w+x);}
    bool Fits(Rect r)const{return r.x>=0&&r.y>=0&&r.r<=w&&r.b<=h&&r.x<r.r&&r.y<r.b;}
};
Rect Inset(Rect p,int side,int dy){return {p.x+side,p.y+dy,p.r-side,p.b-dy};}
int Contrast(const std::uint8_t* a,const std::uint8_t* b){
    return std::max({std::abs(int(a[0])-b[0]),std::abs(int(a[1])-b[1]),std::abs(int(a[2])-b[2])});
}
int Changed(const Image& a,const Image& b,Rect r,int threshold){
    if(!a.Fits(r)||!b.Fits(r))return -1;
    int changed=0;
    for(int y=r.y;y<r.b;++y)for(int x=r.x;x<r.r;++x)
        if(Contrast(a.Color(x,y),b.Color(x,y))>threshold)++changed;
    return changed;
}
int SolidInk(const Image& a,const Image& b,Rect r){
    if(!a.Fits(r)||!b.Fits(r))return -1;
    int count=0;
    for(int y=r.y;y<r.b;++y)for(int x=r.x;x<r.r;++x){
        const auto* c=a.Color(x,y);
        if(c[0]==252 && c[1]==246 && c[2]==243 && !Contrast(c,b.Color(x,y)))++count;
    }
    return count;
}
#define REQUIRE(check) do {if(!(check)){std::fprintf(stderr,"Line %d: %s\n",__LINE__,#check);return 1;}}while(false)
int main(int argc,char** argv){
    if(argc==3 && std::string(argv[2])=="compound"){
        const auto folder=std::filesystem::path(argv[1]);
        const char* names[]={"liquid.bmp","frosted.bmp","acrylic.bmp","solid.bmp","thumb.bmp"};
        std::array<Image,5> images;
        for(int i=0;i<5;++i)REQUIRE(images[i].Read(folder/names[i]));
        // Fixed 100% Chinese layout. Exclude the selector itself from every comparison.
        const Rect reel{785,394,1208,542},toggle{268,441,314,468};
        for(int i=0;i<4;++i)for(int j=0;j<i;++j){
            REQUIRE(Changed(images[i],images[j],reel,3)>2000);
            REQUIRE(Changed(images[i],images[j],toggle,3)>100);
        }
        const auto& frosted=images[1];
        const auto& thumb=images[4];
        REQUIRE(Changed(thumb,frosted,reel,0)==0);
        REQUIRE(Changed(thumb,frosted,{278,330,700,363},0)==0);
        REQUIRE(Changed(thumb,frosted,{532,388,575,415},4)>100);
        return 0;
    }
    REQUIRE(argc==2);
    const auto folder=std::filesystem::path(argv[1]);
    std::array<Image,5> images{};
    const std::array<const char*,5> names={"base.bmp","content.bmp","wall.bmp","bypass.bmp","pointer.bmp"};
    for(std::size_t i=0;i<names.size();++i){
        REQUIRE(images[i].Read(folder/names[i]));
        REQUIRE(images[i].w==images[0].w&&images[i].h==images[0].h);
    }
    std::ifstream sidecar(folder/"regions.txt");
    std::array<Rect,5> p{};
    for(auto& r:p){REQUIRE(bool(sidecar>>r.x>>r.y>>r.r>>r.b));REQUIRE(images[0].Fits(r));}
    const int dpi=(p[0].b-p[0].y)>60?2:1;
    const auto& [base,content,wall,bypass,pointer]=images;
    const int area=dpi*dpi;
    for(std::size_t i:{0u,1u,2u,4u}) {
        const int d=Changed(base,content,Inset(p[i],5*dpi,2*dpi),12);
        std::printf("%s content pixels: %d\n",i==0?"footer":i==1?"selected":i==2?"queue":"next lyric",d);
        REQUIRE(d>=15*area);
    }
    for(const auto& r:p) REQUIRE(Changed(base,wall,Inset(r,6*dpi,5*dpi),10)>=80*area);
    const Rect lyricCenter=Inset(p[3],9*dpi,9*dpi);
    REQUIRE(Changed(base,content,lyricCenter,3)==0); // Incoming lyric cannot alter the current plate.
    const int ink=SolidInk(base,wall,lyricCenter);
    std::printf("unchanged foreground lyric ink: %d pixels\n",ink);
    REQUIRE(ink>=6*area);
    REQUIRE(Changed(base,bypass,Inset(p[0],5*dpi,2*dpi),12)>=100*area);
    const Rect rim{p[0].x+4*dpi,p[0].y,p[0].r-4*dpi,p[0].y+11*dpi};
    const Rect center{p[0].x+12*dpi,p[0].y+18*dpi,p[0].r-12*dpi,p[0].y+24*dpi};
    const int edge=Changed(base,pointer,rim,3);
    std::printf("pointer changes %d rim pixels\n",edge);
    REQUIRE(edge>=3*area);
    REQUIRE(Changed(base,pointer,center,0)==0);
    REQUIRE(Changed(base,pointer,p[1],0)==0);
    return 0;
}
