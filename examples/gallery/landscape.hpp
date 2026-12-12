#pragma once

// Original, resolution-independent illustration for the gallery. This is
// rendered into the scene texture on geometry/theme changes, before any lens.
// No asset loading and no time input: the texture is stable when dragging.
namespace caesar_gallery {
inline constexpr char landscapeSource[] = R"hlsl(
float grain(float2 p) {
    float3 f=frac(p.xyx*float3(.1031,.1030,.0973));
    f+=dot(f,f.yzx+33.33);
    return frac((f.x+f.y)*f.z);
}
float haze(float2 p) {
    float2 k=floor(p),u=frac(p);
    u=u*u*(3.-2.*u);
    return lerp(lerp(grain(k),grain(k+float2(1,0)),u.x),
                lerp(grain(k+float2(0,1)),grain(k+1.),u.x),u.y);
}
float slope(float x,float seed) {
    // Ridged silhouettes with successively finer fractures.
    float a=.105,h=0.;
    [unroll] for(int j=0;j<7;j++){
        float t=floor(x);
        h+=a*(lerp(grain(float2(t,seed)),grain(float2(t+1.,seed)),frac(x))-.5);
        a*=.53; x=x*2.13+5.8;
    }
    return h;
}
float4 landscape(V i) : SV_Target {
    if (canvas.z>1.5) return float4(0,0,0,1);
    float3 base=lerp(float3(15,18,25),float3(244,246,250),saturate(canvas.z))/255.;
    if (rect.z<1 || rect.w<1) return float4(base,1);
    float2 p=(i.pos.xy-rect.xy)/rect.zw;
    float d=sdRound((p-.5)*rect.zw,rect.zw*.5,rect.w*.092);
    [branch] if(d>1.) return float4(base,1);
    float ratio=rect.z/rect.w;
    const float shoreline=.685;
    float2 sky=p;
    float z=saturate((p.y-shoreline)/(1.-shoreline));
    float2 lake=float2(p.x*ratio,p.y);
    float chop=haze(lake*float2(31.,350.)+5.*haze(lake*float2(8.,40.)));
    float ruffle=haze(lake*float2(12.,80.));
    sky.y-=z*.60+(chop+ruffle-1.)*.044*smoothstep(0.,.2,z);
    sky.x+=(chop-.5)*z*.021;
    float x=sky.x;
    float2 sun=float2((x-.714)*ratio,sky.y-.374);
    float beam=exp(-abs(sun.x)*1.8);
    float flare=exp(-length(sun)*3.4);
    float3 ink=accentRGBA==0u ? float3(.21,.52,1.) : pigment();
    float3 zenith=lerp(float3(.161,.187,.423),ink,.30);
    float3 blue=lerp(float3(.48,.485,.795),ink,.13);
    float3 cloud=lerp(float3(.97,.565,.60),float3(1.,.73,.49),beam);
    float3 c=lerp(zenith,blue,smoothstep(-.15,.38,sky.y));
    c=lerp(c,cloud,smoothstep(.04,.59,sky.y+.105*beam));
    float2 q=float2(x*ratio,sky.y+x*.071);
    float mist=.60*haze(q*float2(3,15))+.25*haze(q*float2(7.,54.))+.15*haze(q*float2(18.,105.));
    c+=float3(.21,.11,.05)*smoothstep(.48,.71,mist);
    c+=float3(.54,.32,.05)*flare;
    c+=float3(.37,.17,.06)*exp(-length(sun)*11.);
    c=lerp(c,float3(1.,.973,.834),1.-smoothstep(.066,.069,length(sun)));
    // Discrete stars, including a few points with a soft diffraction cross.
    float2 stars=q*23.;
    float seed=grain(floor(stars));
    float2 m=frac(stars)-.18-.64*float2(frac(seed*432.),frac(seed*178.));
    float st=exp(-dot(m,m)*250.)+.32*exp(-dot(m,m)*22.-abs(m.x*m.y)*870.);
    c+=smoothstep(.73,.97,seed)*(1.-smoothstep(.05,.46,sky.y))*st;

    [unroll] for(int l=0;l<5;l++) {
        float side=abs(x-.714);
        float k=float(l)/4.;
        float hill=.485+.166*k+(.034+.013*k)*cos(x*17.+l*2.3)-side*(.47-.20*k);
        float ridge=hill+slope(x*(12.+3.*l)+l*15.,l+2.);
        float3 rock=lerp(float3(.39,.36,.66),float3(.045,.104,.232),k);
        float glow=(.72-.58*k)*beam;
        rock=lerp(rock,float3(.992,.54,.522),glow);
        rock+=float3(.16,.105,.133)*(1.-.3*k)*smoothstep(.022,.16,sky.y-ridge);
        float cover=smoothstep(-.002,.002,sky.y-ridge);
        c=lerp(c,rock,cover);
    }
    // Fine evergreens break up the shoreline on both sides of the inlet.
    float coast=shoreline-.42*saturate(abs(x-.71)-.155)+slope(x*17.,71.)*.33;
    float row=x*ratio*175.;
    float needles=grain(float2(floor(row),79.))*saturate(1.-abs(frac(row)-.5)*2.);
    coast-=needles*.033;
    c=lerp(c,float3(.043,.085,.163),smoothstep(-.002,.002,sky.y-coast));
    if (z>0.) {
        float glimmer=(.25+.75*smoothstep(.25,.72,chop))*exp(-abs(sun.x)*7.);
        c=lerp(c,float3(.13,.24,.48),.34+.22*z);
        c+=(chop-.5)*.13+(ruffle-.5)*.067;
        c+=float3(1.05,.542,.238)*glimmer;
        c+=float3(.68,.51,.26)*smoothstep(.68,.84,chop)*beam;
    }
    // Quiet text side, luminous glass side. Accent changes tint the scene.
    c=lerp(c,c*(.55+.75*ink),accentRGBA==0u ? 0. : .39);
    c=lerp(c,float3(.036,.061,.151),.77*(1.-smoothstep(.04,.63,p.x)));
    c+=.021*(grain(i.pos.xy)-.5);
    return float4(lerp(base,saturate(c),1.-smoothstep(-.65,.65,d)),1);
}
)hlsl";
} // namespace caesar_gallery
