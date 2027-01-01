// Rehearse additive flare draws in an offscreen framebuffer. No game required.
#include "freecam_session_fixture.h"
#include <cassert>
#include <iostream>
static int calls;
static void sprite(uintptr_t batch,GLuint tex,float x,float y,float z,float left,float top,
    float width,float height,float u,float v,float du,float dv,float r,float g,float b,float a,float a2){
    assert(batch==100&&tex==37&&x>=110&&y==75&&z==115);
    assert(u==0&&v==.75f&&du==.46875f&&dv==.21875f);
    assert(a==a2&&left==-width*.5f&&top==-height*.5f);
    ++calls;
    glColor4f(r,g,b,a);
    glRectf(128+left,128+top,128+left+width,128+top+height);
}
static_assert(std::is_same_v<decltype(&sprite),ssc_freecam::SpriteSubmit>);
int main(){
    using namespace ssc_freecam;
    namespace fp=ssc_fp;
    FreecamSessionFixture scene(true,GetTickCount64());
    fp::world=state.world;fp::actor=state.actor;fp::live=true;fp::vehicle=false;
    player_view::anchor={110,75,115};
    base=reinterpret_cast<uintptr_t>(&sprite)-0x1c5aa0;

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
    auto burst=[](float distance){
        glClearColor(.25f,.25f,.25f,1);glClear(GL_COLOR_BUFFER_BIT);calls=0;
        for(int i=0;i<7;++i){
            float w=i<4?200.f:56.f,h=i<4?6.f:36.f;
            light_sprite(100,37,110+distance,75,115,-w*.5f,-h*.5f,w,h,
                0,.75f,.46875f,.21875f,1,.25f,.25f,.5f,.5f);
        }
        unsigned char pix[256*256*4]{};
        glReadPixels(0,0,256,256,GL_RGBA,GL_UNSIGNED_BYTE,pix);
        assert(glGetError()==GL_NO_ERROR&&calls==7);
        int hot=0;
        for(unsigned i=0;i<sizeof(pix);i+=4)hot+=pix[i]>65;
        return hot;
    };
    fp::settings.soften=false;int stock=burst(90);
    fp::settings.soften=true;int nearCount=burst(90),middle=burst(192),farCount=burst(260);
    std::cout<<"Changed pixels stock="<<stock<<" near="<<nearCount<<" fade="<<middle
             <<" distant="<<farCount<<std::endl;
    assert(stock>2000&&nearCount==0&&middle>0&&middle<stock&&farCount==stock);
    fp::vehicle=true;assert(burst(90)==stock);fp::vehicle=false;
    fp::actor=0;assert(burst(90)==stock);
    fp::live=false;assert(!IsWindowVisible(window));
    gl.framebuffer(0x8d40,0);glDeleteTextures(2,tex);if(gl.delete_framebuffers)gl.delete_framebuffers(1,&fb);
    gl={};wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);
}
