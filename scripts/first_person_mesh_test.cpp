#include "freecam_session_fixture.h"
#include <cassert>
#include <iostream>
#include <mutex>
// Only the weapon draw is exercised. The test has no live actor or blackout.
namespace ssc_names {using ssc_freecam::read;}
namespace ssc_dark_flash {inline HGLRC intensity_context=nullptr;inline float frame_intensity=0;}
namespace ssc_rpc {std::string native_string(uintptr_t);}
#include "first_person_visuals.h"
int main(int argc,char** argv){
    assert(argc==2);
    HWND window=CreateWindowExW(0,L"STATIC",L"SSC offscreen GL check",WS_POPUP,
        0,0,256,256,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(window&&!IsWindowVisible(window));
    HDC dc=GetDC(window);
    PIXELFORMATDESCRIPTOR p{};p.nSize=sizeof(p);p.nVersion=1;
    p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL;p.iPixelType=PFD_TYPE_RGBA;
    p.cColorBits=32;p.cDepthBits=24;
    int format=ChoosePixelFormat(dc,&p);
    assert(format&&SetPixelFormat(dc,format,&p));
    auto context=wglCreateContext(dc);assert(context&&wglMakeCurrent(dc,context));
    auto& gl=ssc_render::dispatch;
    gl.update(context,wglGetProcAddress,glGetIntegerv);
    assert(gl.use&&gl.active&&gl.framebuffer&&gl.texture&&gl.gen_framebuffers&&gl.check);
    GLuint tex[2]{},fb=0;glGenTextures(2,tex);gl.gen_framebuffers(1,&fb);assert(fb);
    gl.framebuffer(0x8d40,fb);
    for(int i=0;i<2;++i){
        glBindTexture(GL_TEXTURE_2D,tex[i]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D,0,i?0x81a6:GL_RGBA8,256,256,0,
            i?GL_DEPTH_COMPONENT:GL_RGBA,i?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,nullptr);
        gl.texture(0x8d40,i?0x8d00:0x8ce0,GL_TEXTURE_2D,tex[i],0);
    }
    assert(gl.check(0x8d40)==0x8cd5);
    glViewport(0,0,256,256);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,256,256,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    using namespace ssc_fp;
    using namespace ssc_fp::visuals;
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    destination=fb;
    const auto root=std::filesystem::path(argv[1]);
    cache.started=true;
    cache.job=std::async(std::launch::async,[root](){
        Assets assets;
        for(int i=0;i<models::count;i++){
            assets.meshes[i]=models::compose(root,i);
            if(i)assets.zombie_meshes[i]=models::compose(root,i,true);
        }
        assets.w=assets.h=1;assets.rgba={220,160,100,255};
        return assets;
    });
    cache.job.wait();
    ssc_perf::recording=true;
    auto image=[](int id,float kick=0.f){
        glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
        draw_model(256,256,id,kick,0);
        std::vector<unsigned char> pix(256*256*4);
        glReadPixels(0,0,256,256,GL_RGBA,GL_UNSIGNED_BYTE,pix.data());
        assert(glGetError()==GL_NO_ERROR);
        return pix;
    };
    auto& draws=ssc_perf::calls[ssc_perf::fp_mesh];
    int checked=0;
    for(int i=0;i<models::count;i++){
        for(bool undead:{false,true}){
            if(!i&&undead)continue;
            zombie_pose=undead;
            auto n=draws;
            auto first=image(i);
            assert(draws==n+1&&std::any_of(first.begin(),first.end(),[](auto c){return c!=0;}));
            assert(image(i)==first&&draws==n+1);
            ++checked;
        }
    }
    zombie_pose=false;
    auto still=image(4);
    auto n=draws;
    assert(image(4,.65f)!=still&&draws==n+1);
    aim.reload={true,.6f};assert(image(4)!=still&&draws==n+2);
    aim.reload={};aim.phase=.85f;assert(image(4)!=still&&draws==n+3);
    aim.phase=0;assert(image(4)==still&&draws==n+4);
    auto elapsed=[&](bool reuse){
        glFinish();auto start=ssc_perf::clock_ms();
        for(int i=0;i<200;++i){
            if(!reuse)cache.rendered={};
            draw_model(256,256,4,0,0);
        }
        glFinish();return (ssc_perf::clock_ms()-start)/200;
    };
    double redraw=elapsed(false),cached=elapsed(true);
    std::cout<<"Passed "<<checked<<" fresh vs cached model frames and animation invalidation. Offscreen ms/frame redraw="<<redraw<<" cached="<<cached<<std::endl;
    assert(glGetError()==GL_NO_ERROR&&!IsWindowVisible(window));
    gl.framebuffer(0x8d40,0);glDeleteTextures(2,tex);if(gl.delete_framebuffers)gl.delete_framebuffers(1,&fb);
    gl={};wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);
}
