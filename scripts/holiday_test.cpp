#include "freecam_session_fixture.h"
#include "../runtime/holiday_lights.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(){
    namespace h=ssc_holiday;
    static_assert(h::event_year(2026,12,19)==0 && h::event_year(2026,12,20)==2026);
    static_assert(h::event_year(2026,12,30)==2026 && h::event_year(2026,12,31)==0);
    static_assert(h::event_year(2027,1,1)==0 && h::event_year(2027,12,25)==2027);
    assert(h::enabled&& !h::decorated());
    assert(!h::menu_scene(false,1,0)&&h::menu_scene(true,1,0)&&!h::menu_scene(true,2,0));
    assert(!h::menu_scene(true,1,1)&& !h::menu_scene(true,0,0)&&!h::menu_scene(true,1,std::numeric_limits<double>::quiet_NaN()));
    auto red=h::gradient(0),green=h::gradient(.5f);
    const auto rgb=[](std::array<float,3> c){
        unsigned v=0;
        for(auto channel:c)v=(v<<8)|unsigned(std::lround(channel*255));
        return v;
    };
    assert(rgb(red)==0xdc2537 && rgb(green)==0x069e4e);
    assert(rgb(h::gradient(1))==rgb(red) && rgb(h::gradient(-.5f))==rgb(green));
    assert(!h::all_text && !h::text_active());
    h::text_ready=true;
    assert(!h::text_active());
    h::all_text=true;
    assert(h::text_active()&&!h::menu&&!h::active());
    h::enabled=false;assert(h::text_active());
    h::text_ready=false;assert(!h::text_active());
    h::enabled=true;h::all_text=false;
    const wchar_t* words=L"PLAY  125/150  XP";
    size_t len=wcslen(words);
    h::WordWave word{words,len,0};
    for(size_t i=0;i<len;++i){
        if(words[i]==L' ')continue;
        size_t start=i<4?0:i<13?6:15,width=i<4?4:i<13?7:2;
        for(float edge:{0.f,.75f}){
            auto actual=word.native((float(i)+edge)/float(len)*255.f);
            assert(rgb(actual)==rgb(h::gradient((float(i-start)+edge)/float(width))));
        }
    }
    assert(rgb(word.native(0))==rgb(red));
    auto edge=h::nav_edge(2560,1440);
    assert(edge.left==677&&edge.right==2041&&edge.bottom==90);
    for(auto width:{1920,2560,3440}){
        auto nav=h::nav_edge(float(width),1080);
        assert(nav.left==width*.5f-452&&nav.right==width*.5f+571&&nav.bottom==68);
    }
    std::cout<<"PASS menu endpoints, independent opt-in, repeated spaces, numbers and both gradient edges.\n";
    // Check every palette position, including the dimmest transition.
    const auto luminance=[](std::array<float,3> c){
        for(float& v:c){
            assert(std::isfinite(v)&&v>=0&&v<=1);
            v=v<=.04045f?v/12.92f:std::pow((v+.055f)/1.055f,2.4f);
        }
        return .2126f*c[0]+.7152f*c[1]+.0722f*c[2];
    };
    const auto navy=luminance({8.f/255,34.f/255,70.f/255});
    for(int i=0;i<256;++i)assert((luminance(h::gradient(i/255.f))+.05f)/(navy+.05f)>=3.f);
    h::directory=std::filesystem::temp_directory_path()/L"holiday-test";
    assert(std::filesystem::create_directory(h::directory));
    size_t index=0;
    const auto roll=[&](size_t n,size_t& value){assert(n==2*h::hint_count);value=index++;return true;};
    assert(!h::boot_hint(true,roll));
    h::season=2026;
    h::enabled=false;
    assert(!h::boot_hint(true,roll));
    h::enabled=true;
    assert(!h::boot_hint(false,roll)&&std::filesystem::is_empty(h::directory));
    for(int i=0;i<3;++i)assert(h::boot_hint(true,roll)==h::greeting);
    assert(index==0);
    for(size_t i=0;i<2*h::hint_count;++i)assert(h::boot_hint(true,roll)==(i<h::hint_count?h::hints[i]:nullptr));
    h::season=2027;
    assert(h::boot_hint(true,roll)==h::greeting);
    assert(index==2*h::hint_count);
    std::cout<<"Dates, scene gates, gradient, opt-outs, annual greetings and 50% festive rolls passed.\n";
    HWND window=CreateWindowExW(0,L"STATIC",L"SSC offscreen GL check",WS_POPUP,
        0,0,640,640,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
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
        glTexImage2D(GL_TEXTURE_2D,0,i?0x81a6:GL_RGBA8,640,640,0,
            i?GL_DEPTH_COMPONENT:GL_RGBA,i?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,nullptr);
        gl.texture(0x8d40,i?0x8d00:0x8ce0,GL_TEXTURE_2D,tex[i],0);
    }
    assert(gl.check(0x8d40)==0x8cd5);
    glViewport(0,0,640,640);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,640,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_TEXTURE_2D);
    glColor4f(1,1,1,1);
    glDisable(GL_BLEND);
    glShadeModel(GL_FLAT);
    auto frame=[](){
        glClearColor(.45f,.45f,.45f,1);
        glClear(GL_COLOR_BUFFER_BIT);
        h::scene_lights(640,640);
        std::vector<unsigned char> pixels(640*640*4);
        glReadPixels(0,0,640,640,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        assert(glGetError()==GL_NO_ERROR);
        return pixels;
    };
    const auto stock=frame();
    h::menu=true;
    const auto festive=frame();
    assert(festive!=stock);
    GLint shade=0;glGetIntegerv(GL_SHADE_MODEL,&shade);
    assert(!glIsEnabled(GL_BLEND)&&shade==GL_FLAT);
    auto left=((639-122)*640+256)*4,right=((639-122)*640+381)*4;
    int red_tint=festive[left]-festive[left+1],green_tint=festive[right+1]-festive[right];
    assert(red_tint>9 && green_tint>9 && red_tint<42 && green_tint<42);
    std::cout<<"Tint contrast at panel centers "<<red_tint<<" / "<<green_tint<<" out of 255.\n";
    const auto bar=h::nav_edge(640,640);
    assert(bar.left==169&&bar.right==510&&bar.bottom==23);
    // The longer garland can reach the right edge of the tabs only in its own band.
    for(int y=0;y<640;++y)for(int x=0;x<640;++x){
        int pos=((639-y)*640+x)*4; // OpenGL reads the bottom row first.
        const bool garland=x>=bar.left&&x<bar.right&&y>=bar.bottom-1&&y<bar.bottom+14;
        const bool wash=x>=140&&x<500&&y>=40&&y<407;
        if(!garland&&!wash)assert(std::memcmp(&stock[pos],&festive[pos],4)==0);
        if(y==bar.bottom&&(x==bar.left||x==bar.right-1))assert(stock[pos]!=festive[pos]);
        assert(stock[pos+3]==festive[pos+3]);
    }
    h::enabled=false;assert(frame()==stock);
    h::enabled=true;h::menu=false;assert(frame()==stock);
    h::menu=true;h::season=0;assert(frame()==stock);
    std::cout<<"Offscreen red/green lighting, navigation margins, state restore and identical opt-out, match and off-season frames passed.\n";
    assert(!IsWindowVisible(window));
    gl.framebuffer(0x8d40,0);glDeleteTextures(2,tex);if(gl.delete_framebuffers)gl.delete_framebuffers(1,&fb);
    gl={};wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);
}
