
#include <jni.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <caesarui/caesarui.hpp>
#include "imgui_impl_opengl3.h"
#include "gallery.hpp"
#include "gallery_shaders.inc"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>

namespace {
using caesarui::GlassRequest;
using caesarui::GlassBackdrop;
using FixturePass=caesar_gallery::glass_regression::Pass;
using Clock=std::chrono::steady_clock;
constexpr char tag[]="CaesarUINative";

constexpr char vs[]=R"glsl(#version 300 es
void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
gl_Position=vec4(p*2.0-1.0,0,1);}
)glsl";
constexpr char head[]=R"glsl(#version 300 es
precision highp float;
precision highp int;
uniform vec3 canvas;
uniform vec4 rect,material,interaction,optics,pointerOptics,coating;
uniform uint accentRGBA;
uniform sampler2D scene;
uniform vec4 sourceMap;
uniform vec2 deviceTilt;
out vec4 outputColor;
vec2 pos(){return vec2(gl_FragCoord.x,canvas.y-gl_FragCoord.y);}
float saturate(float x){return clamp(x,0.,1.);}
vec3 saturate(vec3 x){return clamp(x,0.,1.);}
vec4 sampleScene(vec2 uv){
    vec2 q=vec2(uv.x,1.-uv.y)*canvas.xy-sourceMap.xy;
    return texture(scene,clamp(q,vec2(.5),sourceMap.zw-.5)/canvas.xy);
}
)glsl";

GLuint shader(GLenum type,const char* text){
    GLuint s=glCreateShader(type);
    glShaderSource(s,1,&text,nullptr);glCompileShader(s);
    GLint yes=0;glGetShaderiv(s,GL_COMPILE_STATUS,&yes);
    if(yes)return s;
    char error[4096]{};glGetShaderInfoLog(s,sizeof(error),nullptr,error);
    __android_log_print(ANDROID_LOG_ERROR,tag,"shader compile: %s",error);
    glDeleteShader(s);return 0;
}
GLuint program(const std::string& fragment){
    GLuint a=shader(GL_VERTEX_SHADER,vs),b=shader(GL_FRAGMENT_SHADER,fragment.c_str()),p=0;
    if(a&&b){
        p=glCreateProgram();glAttachShader(p,a);glAttachShader(p,b);glLinkProgram(p);
        GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);
        if(!ok){glDeleteProgram(p);p=0;}
    }
    if(a)glDeleteShader(a);if(b)glDeleteShader(b);
    return p;
}
struct Program{
    GLuint id=0;
    GLint canvas=-1,rect=-1,material=-1,interaction=-1,optics=-1,pointer=-1,
          coating=-1,accent=-1,source=-1,sampler=-1,tilt=-1;
    bool init(const std::string& frag){
        id=program(frag);if(!id)return false;
        const auto u=[&](const char* n){return glGetUniformLocation(id,n);};
        canvas=u("canvas");rect=u("rect");material=u("material");interaction=u("interaction");
        optics=u("optics");pointer=u("pointerOptics");coating=u("coating");accent=u("accentRGBA");
        source=u("sourceMap");sampler=u("scene");tilt=u("deviceTilt");return true;
    }
};
struct Crop{int x=0,y=0,w=0,h=0;};
struct Engine;
thread_local Engine* drawing=nullptr;
struct Engine{
    ImGuiContext* ctx=nullptr;
    caesar_gallery::Gallery ui;
    Program wall,lens;
    GLuint back=0,scratch=0,fbo=0,vao=0;
    int width=0,height=0;
    bool ready=false,glBackend=false,dirtyWall=true, fontDirty=false, firstFrame=true;
    unsigned frameCount=0, opticalDraws=0, submitted=0;
    float baseDpi=1.f;
    ImVec2 tiltTarget{},tilt{};
    Clock::time_point previous{};
    decltype(ui.scene) oldScene{};
    float oldTheme=-2.f;
    ImU32 oldAccent=0;
    std::string clipboard;
    bool copied=false;

    static constexpr int maxSurfaces=64;
    Engine(float dpi,bool zh,bool light):baseDpi(dpi){
        ctx=ImGui::CreateContext();ImGui::SetCurrentContext(ctx);
        auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;
        io.ConfigInputTrickleEventQueue=true;io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
        caesar_gallery::systemChinese=zh;caesar_gallery::language=caesar_gallery::Language::System;
        ui.systemDark=!light;ui.themeIndex=2;
        auto& platform=ImGui::GetPlatformIO();
        platform.Platform_ClipboardUserData=this;
        platform.Platform_SetClipboardTextFn=[](ImGuiContext* context,const char* s){
            ImGui::SetCurrentContext(context);
            auto* e=static_cast<Engine*>(ImGui::GetPlatformIO().Platform_ClipboardUserData);
            e->clipboard=s?s:"";e->copied=true;
        };
        platform.Platform_GetClipboardTextFn=[](ImGuiContext* context)->const char*{
            ImGui::SetCurrentContext(context);
            return static_cast<Engine*>(ImGui::GetPlatformIO().Platform_ClipboardUserData)->clipboard.c_str();
        };
    }
    void freeGL(){
        ImGui::SetCurrentContext(ctx);
        if(glBackend)ImGui_ImplOpenGL3_Shutdown();
        glBackend=false;
        if(wall.id)glDeleteProgram(wall.id);if(lens.id)glDeleteProgram(lens.id);
        GLuint textures[]{back,scratch};glDeleteTextures(2,textures);
        if(fbo)glDeleteFramebuffers(1,&fbo);
        if(vao)glDeleteVertexArrays(1,&vao);
        wall={};lens={};back=scratch=fbo=vao=0;ready=false;width=height=0;
    }
    ~Engine(){freeGL();ImGui::DestroyContext(ctx);}
    bool init(){
        ImGui::SetCurrentContext(ctx);
        freeGL();dirtyWall=true;fontDirty=true;previous={};
        glBackend=ImGui_ImplOpenGL3_Init("#version 300 es");
        if(!glBackend)return false;
        const std::string base=std::string(head)+caesar_backend_helpers;
        const bool background=wall.init(base+caesar_backend_landscape+R"glsl(
void main(){
    vec2 q=pos();
    if(rect.z>=1.&&rect.w>=1.&&all(greaterThanEqual(q,rect.xy))&&all(lessThan(q,rect.xy+rect.zw)))
        outputColor=landscape();
    else outputColor=backdrop();
})glsl");
        const bool glass=lens.init(base+caesar_backend_glass+"\nvoid main(){outputColor=glass();}\n");
        glGenVertexArrays(1,&vao);
        glGenFramebuffers(1,&fbo);glGenTextures(1,&back);glGenTextures(1,&scratch);
        ready=background&&glass&&vao&&fbo&&back&&scratch;
        __android_log_print(ready?ANDROID_LOG_INFO:ANDROID_LOG_ERROR,tag,"Shared gallery renderer: %s",
            ready?"GLES3 optical shaders ready":"portable material fallback");
        return true;
    }
    void resize(int w,int h){
        if(w<1||h<1)return;
        ImGui::SetCurrentContext(ctx);
        width=w;height=h;dirtyWall=true;
        // Keep comfortable 44dp-class hit targets, but leave enough width for
        // the shared gallery's search and language controls on narrow phones.
        const float scale=std::max(.70f,std::min(baseDpi,float(w)/470.f));
        if(fontDirty||std::abs(ui.dpi-scale)>.01f||!ui.body){
            ImGui_ImplOpenGL3_DestroyFontsTexture();
            ui.font_at_dpi(scale);
            ImGui_ImplOpenGL3_CreateFontsTexture();
            fontDirty=false;
        }
        if(!ready)return;
        for(GLuint id:{back,scratch}){
            glBindTexture(GL_TEXTURE_2D,id);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,back,0);
        ready=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        if(!ready)__android_log_print(ANDROID_LOG_ERROR,tag,"optical framebuffer unavailable");
    }
    static void reset(ImDrawList* dl){dl->AddCallback(ImDrawCallback_ResetRenderState,nullptr);}
    static bool submit(void* ptr,ImDrawList* dl,const GlassRequest& r){
        auto& e=*static_cast<Engine*>(ptr);
        if(!e.ready||r.backdrop==GlassBackdrop::Desktop||e.submitted>=maxSurfaces)return false;
        ++e.submitted;auto payload=r;dl->AddCallback(&one,&payload,sizeof(payload));reset(dl);return true;
    }
    static void one(const ImDrawList*,const ImDrawCmd* c){
        if(!drawing||!c->UserCallbackData)return;
        const auto& r=*static_cast<const GlassRequest*>(c->UserCallbackData);
        drawing->paint(r,nullptr);
    }
    static void batch(const ImDrawList*,const ImDrawCmd* c){
        if(!drawing||!c->UserCallbackData||!drawing->ready)return;
        const auto& group=*static_cast<const FixturePass*>(c->UserCallbackData);
        const Crop full{0,0,drawing->width,drawing->height};
        drawing->copy(full);
        for(size_t i=0;i<group.count;++i)drawing->paint(group.requests[i],&full);
        // The following ImGui draws use the same vertex attribute layout; the
        // fixture schedules reset through the platform callback below.
    }
    void copy(Crop c){
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,scratch);
        glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,c.x,c.y,c.w,c.h);
    }
    void paint(const GlassRequest& r,const Crop* fixed){
        const auto& s=r.surface;
        const float fringe=r.edgeOnly?2.f:1.f;
        const int x0=int(std::floor(std::clamp(std::max(s.min.x-fringe,s.clipMin.x),0.f,float(width))));
        const int y0=int(std::floor(std::clamp(std::max(s.min.y-fringe,s.clipMin.y),0.f,float(height))));
        const int x1=int(std::ceil(std::clamp(std::min(s.max.x+fringe,s.clipMax.x),0.f,float(width))));
        const int y1=int(std::ceil(std::clamp(std::min(s.max.y+fringe,s.clipMax.y),0.f,float(height))));
        if(x0>=x1||y0>=y1)return;
        const float w=s.max.x-s.min.x,h=s.max.y-s.min.y;
        const int pad=std::max(3,int(std::ceil(std::min(std::abs(s.bend),.4f*std::min(w,h))+
            1.8f*std::abs(r.pointerBend)+8.f*s.frost*s.scale+3.f)));
        const int l=std::max(0,x0-pad),t=std::max(0,y0-pad);
        Crop c{l,height-std::min(height,y1+pad),std::min(width,x1+pad)-l,
               std::min(height,y1+pad)-t};
        glActiveTexture(GL_TEXTURE0);
        if(r.backdrop==GlassBackdrop::Wallpaper){glBindTexture(GL_TEXTURE_2D,back);c={0,0,width,height};}
        else if(fixed){c=*fixed;glBindTexture(GL_TEXTURE_2D,scratch);}
        else copy(c);
        glUseProgram(lens.id);glBindVertexArray(vao);
        glUniform3f(lens.canvas,float(width),float(height),ui.backdrop_mode());
        glUniform4f(lens.rect,s.min.x,s.min.y,w,h);
        glUniform4f(lens.material,s.radius,s.bend,s.frost,s.hover);
        glUniform4f(lens.interaction,s.pointer.x,s.pointer.y,s.press,r.edgeOnly?-1.f-r.lowerOverhang:(s.tone==ice_glass::Tone::Accent?1.f:0.f));
        glUniform4f(lens.optics,s.scale,s.opacity,s.gloss,s.light);
        glUniform4f(lens.pointer,r.pointerBend,r.pointerRadius,0.f,0.f);
        const auto v=r.coating;glUniform4f(lens.coating,v.x,v.y,v.z,v.w);
        glUniform4f(lens.source,float(c.x),float(c.y),float(c.w),float(c.h));
        glUniform2f(lens.tilt,tilt.x,tilt.y);
        glUniform1ui(lens.accent,ui.renderedAccent);glUniform1i(lens.sampler,0);
        glEnable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);
        glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_SCISSOR_TEST);glScissor(x0,height-y1,x1-x0,y1-y0);
        glDrawArrays(GL_TRIANGLES,0,3);++opticalDraws;
    }
    void background(){
        glViewport(0,0,width,height);
        glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
        if(!ready){
            auto b=ImGui::ColorConvertU32ToFloat4(ui.design.colors.background);
            glClearColor(b.x,b.y,b.z,1);glClear(GL_COLOR_BUFFER_BIT);return;
        }
        const auto& a=ui.scene;const auto& b=oldScene;const float theme=ui.backdrop_mode();
        if(dirtyWall||a.x!=b.x||a.y!=b.y||a.w!=b.w||a.h!=b.h||theme!=oldTheme||ui.renderedAccent!=oldAccent){
            glBindFramebuffer(GL_FRAMEBUFFER,fbo);
            glUseProgram(wall.id);glBindVertexArray(vao);
            glUniform3f(wall.canvas,float(width),float(height),theme);
            glUniform4f(wall.rect,a.x,a.y,a.w,a.h);
            glUniform1ui(wall.accent,ui.renderedAccent);
            glDrawArrays(GL_TRIANGLES,0,3);
            oldScene=a;oldTheme=theme;oldAccent=ui.renderedAccent;dirtyWall=false;
        }
        glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
        glBlitFramebuffer(0,0,width,height,0,0,width,height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    int render(){
        if(width<1||height<1||!glBackend)return 0;
        ImGui::SetCurrentContext(ctx);
        const auto now=Clock::now();
        auto& io=ImGui::GetIO();
        io.DeltaTime=previous.time_since_epoch().count()?std::clamp(std::chrono::duration<float>(now-previous).count(),.001f,.05f):1.f/60;
        const float smooth=1.f-std::exp(-11.f*io.DeltaTime);
        const auto target=ui.reduced?ImVec2{}:tiltTarget;
        tilt.x=std::lerp(tilt.x,target.x,smooth);tilt.y=std::lerp(tilt.y,target.y,smooth);
        previous=now;io.DisplaySize={float(width),float(height)};io.DisplayFramebufferScale={1,1};
        submitted=opticalDraws=0;
        ui.componentGlass.context=this;ui.componentGlass.submit=ready&&ui.optics?&submit:nullptr;
        ui.glassFixture.callback=ready?&batch:nullptr;
        auto start=Clock::now();
        ImGui_ImplOpenGL3_NewFrame();ImGui::NewFrame();
        ui.frame();ImGui::Render();
        background();drawing=this;ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());drawing=nullptr;
        auto* draw=ImGui::GetDrawData();
        ui.vertices=draw->TotalVtxCount;ui.drawCalls=draw->CmdListsCount;
        ui.cpuMs=std::chrono::duration<float,std::milli>(Clock::now()-start).count();
        if(firstFrame){
            __android_log_print(ANDROID_LOG_INFO,tag,"C++ Gallery rendered: %d x %d, %d vertices, %u optical surfaces",
                width,height,ui.vertices,opticalDraws);firstFrame=false;
        }
        ++frameCount;
        int status=(io.WantTextInput?1:0)|(ImGui::IsAnyItemActive()?2:0)|(std::exchange(ui.pickFile,false)?4:0)|(copied?8:0)|(io.MouseDown[0]?16:0);
        return status;
    }
};
Engine* get(jlong h){auto* e=reinterpret_cast<Engine*>(h);if(e)ImGui::SetCurrentContext(e->ctx);return e;}
std::string utf8(JNIEnv* env,jstring s){
    if(!s)return {};
    const auto* p=env->GetStringUTFChars(s,nullptr);
    std::string out=p?p:"";if(p)env->ReleaseStringUTFChars(s,p);return out;
}
}
#define J(name) Java_dev_caesarui_gallery_NdkGalleryView_##name
extern "C" JNIEXPORT jlong JNICALL J(create)(JNIEnv*,jclass,jfloat dpi,jboolean zh,jboolean light){
    return reinterpret_cast<jlong>(new Engine(dpi,zh,light));
}
extern "C" JNIEXPORT jboolean JNICALL J(init)(JNIEnv*,jclass,jlong h){return get(h)&&get(h)->init();}
extern "C" JNIEXPORT void JNICALL J(destroy)(JNIEnv*,jclass,jlong h){delete get(h);}
extern "C" JNIEXPORT void JNICALL J(resize)(JNIEnv*,jclass,jlong h,jint w,jint height){if(auto* e=get(h))e->resize(w,height);}
extern "C" JNIEXPORT jint JNICALL J(render)(JNIEnv*,jclass,jlong h){auto* e=get(h);return e?e->render():0;}
extern "C" JNIEXPORT void JNICALL J(touch)(JNIEnv*,jclass,jlong h,jint action,jfloat x,jfloat y){
    if(!get(h))return;
    auto& io=ImGui::GetIO();
    io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
    io.AddMousePosEvent(action==3?-FLT_MAX:x,action==3?-FLT_MAX:y);
    if(action==0)io.AddMouseButtonEvent(0,true);
    else if(action==1||action==3)io.AddMouseButtonEvent(0,false);
}
extern "C" JNIEXPORT void JNICALL J(scroll)(JNIEnv*,jclass,jlong h,jfloat x,jfloat y,jfloat dy){
    if(!get(h))return;
    auto& io=ImGui::GetIO();io.AddMousePosEvent(x,y);io.AddMouseWheelEvent(0,dy);
}
extern "C" JNIEXPORT void JNICALL J(text)(JNIEnv* env,jclass,jlong h,jstring s){
    if(!get(h)||!s)return;
    const jchar* chars=env->GetStringChars(s,nullptr);if(!chars)return;
    const jsize n=env->GetStringLength(s);
    for(jsize i=0;i<n;++i)ImGui::GetIO().AddInputCharacterUTF16(chars[i]);
    env->ReleaseStringChars(s,chars);
}
extern "C" JNIEXPORT void JNICALL J(key)(JNIEnv*,jclass,jlong h,jint kind,jboolean down){
    if(!get(h))return;
    constexpr ImGuiKey map[]={ImGuiKey_Backspace,ImGuiKey_Enter,ImGuiKey_Escape,ImGuiKey_Tab,
        ImGuiKey_LeftArrow,ImGuiKey_RightArrow,ImGuiKey_UpArrow,ImGuiKey_DownArrow,ImGuiKey_Delete};
    if(kind>=0&&kind<9)ImGui::GetIO().AddKeyEvent(map[kind],down);
}
extern "C" JNIEXPORT void JNICALL J(tilt)(JNIEnv*,jclass,jlong h,jfloat x,jfloat y){
    if(auto* e=get(h))e->tiltTarget={std::isfinite(x)?std::clamp(x,-1.f,1.f):0.f,
                                    std::isfinite(y)?std::clamp(y,-1.f,1.f):0.f};
}
extern "C" JNIEXPORT void JNICALL J(policy)(JNIEnv*,jclass,jlong h,jboolean light,jboolean reduced){
    if(auto* e=get(h)){e->ui.systemDark=!light;e->ui.reduced=reduced;}
}
extern "C" JNIEXPORT void JNICALL J(fileName)(JNIEnv* env,jclass,jlong h,jstring s){if(auto* e=get(h))e->ui.pickedName=utf8(env,s);}
extern "C" JNIEXPORT jstring JNICALL J(copyText)(JNIEnv* env,jclass,jlong h){
    auto* e=get(h);if(!e)return nullptr;e->copied=false;return env->NewStringUTF(e->clipboard.c_str());
}
extern "C" JNIEXPORT void JNICALL J(validationPage)(JNIEnv*,jclass,jlong h,jint page,jint material,jint theme){
    if(auto* e=get(h)){
        e->ui.select_preview_page(page);e->ui.query.clear();
        e->ui.lab.setView(page==caesar_gallery::Material?4:0);
        e->ui.lab.material=std::clamp(material,0,3);
        e->ui.themeIndex=std::clamp(theme,0,1);
        caesar_gallery::language=caesar_gallery::Language::Chinese;
    }
}
extern "C" JNIEXPORT jfloatArray JNICALL J(validationRect)(JNIEnv* env,jclass,jlong h,jint target){
    if(auto* e=get(h)){
        const auto r=target==3?e->ui.platformSegmentRect:target==2?e->ui.reelPreviewRect:target==1?e->ui.platformLensRect:e->ui.platformSliderRect;
        jfloat a[]={r.x,r.y,r.z,r.w};
        auto out=env->NewFloatArray(4);if(out)env->SetFloatArrayRegion(out,0,4,a);return out;
    }
    return nullptr;
}
// Local instrumentation reads actual component state, not a Java duplicate.
extern "C" JNIEXPORT jintArray JNICALL J(probe)(JNIEnv* env,jclass,jlong h){
    auto* e=get(h);if(!e)return nullptr;
    int fonts=(e->ui.hero&&e->ui.hero->FindGlyphNoFallback(0x6db2)&&
               e->ui.strong&&e->ui.strong->FindGlyphNoFallback(0x603b))?1:0;
    jint data[]={int(e->frameCount),e->ui.page,e->ui.lab.material,int(e->ui.demoSlider*1000),
        int(e->opticalDraws),e->ready?1:0,e->ui.demoSwitch?1:0,int(e->ui.themeIndex),
        int(e->tilt.x*1000),int(e->tilt.y*1000),fonts,e->ui.appointment.day,e->ui.demoTab};
    auto out=env->NewIntArray(13);if(out)env->SetIntArrayRegion(out,0,13,data);return out;
}
