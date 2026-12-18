package dev.caesarui.gallery;

import android.graphics.RuntimeShader;
import android.graphics.Shader;
import android.util.Log;

/** API 33+: refract one immutable scene texture, never the text or other lenses. */
final class OpticalGlass {
    private static boolean unavailable;
    private static final String AGSL=
        "uniform shader scene;" +
        "uniform float3 lens;" +
        "uniform float3 shape;" +
        "uniform float4 params;" +
        "uniform float4 lights;" +
        "uniform float impact;" + "uniform float4 coating;" +
        "half4 main(float2 p) {" +
        "  float2 local=p-lens.xy; float2 q=local/max(lens.z,1.0);" +
        "  float2 box=abs(local)-shape.xy+shape.z;" +
        "  float distance=length(max(box,0.0))+min(max(box.x,box.y),0.0)-shape.z;" +
        "  float r=clamp(1.0+distance/max(1.0,shape.y),0.0,1.0); float bevel=smoothstep(0.30,1.0,r);" +
        "  float bend=(0.10+0.26*bevel)*params.x; float2 sample=p-local*bend;" +
        "  float blur=params.y*(params.w==2.0 || params.w==4.0 ? 13.0 : 4.0);" +
        "  half3 c=scene.eval(sample).rgb*0.44;" +
        "  c+=(scene.eval(sample+float2(blur,0)).rgb+scene.eval(sample-float2(blur,0)).rgb" +
        "     +scene.eval(sample+float2(0,blur)).rgb+scene.eval(sample-float2(0,blur)).rgb)*0.14;" +
        "  float2 n=max(box,0.0); n=dot(n,n)<0.001 ? (box.x>box.y?float2(1,0):float2(0,1)):normalize(n);" +
        "  n*=sign(local); float2 aim=lights.xy-lens.xy;" +
        "  float key=max(dot(n,aim/max(length(aim),0.01)),0.0);" +
        "  float2 dt=(p-lights.zw)/max(1.0,lens.z*1.22); float glint=impact/(1.0+dot(dt,dt)*3.8);" +
        "  float rim=smoothstep(0.84,1.0,r)*params.z;" +
        "  c=mix(c,half3(0.86,0.90,1.0),half(0.035+params.y*0.15+rim*(key*key*0.41+0.27*glint)+glint*0.055));" +
        "  return half4(mix(c,half3(coating.xyz),half(coating.w)),1.0);" +
        "}";
    static Shader create(Shader source) {
        if(unavailable)return null;
        try{
            RuntimeShader shader=new RuntimeShader(AGSL);
            shader.setInputShader("scene",source);
            Log.i("CaesarUI","AGSL lens initialized");
            return shader;
        } catch(IllegalArgumentException | IllegalStateException e) {
            unavailable=true; Log.w("CaesarUI","Glass shader unavailable; using lens fallback",e);
            return null;
        }
    }
    static void update(Shader shader,float x,float y,float radius,float halfW,float halfH,float corners,
                       float power,float frost,float highlight,int material,
                       float lx,float ly,float px,float py,float amount,float cover,int tint) {
        RuntimeShader s=(RuntimeShader)shader;
        s.setFloatUniform("lens",x,y,radius);
        s.setFloatUniform("shape",halfW,halfH,corners);
        float bend=material==3?power:material==4?power*.28f:material==2?power*.33f:0f;
        s.setFloatUniform("params",bend,frost,highlight,(float)material);
        s.setFloatUniform("lights",lx,ly,px,py);
        s.setFloatUniform("impact",amount);
        s.setFloatUniform("coating",((tint>>16)&255)/255f,((tint>>8)&255)/255f,
            (tint&255)/255f,Math.min(1f,Math.max(0f,cover)));
    }
}
