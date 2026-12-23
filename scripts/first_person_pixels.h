#pragma once
// Exercise the same geometry in a private color+depth attachment. No game,
// input events, visible window or capture of the desktop.
inline void check_round_pixels(){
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
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glFrustum(-14,14,-14,14,14,2250);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glDisable(GL_DEPTH_TEST);glEnable(GL_TEXTURE_2D);
    auto measure=[](ssc_freecam::Vec3 v,double depth){
        glClearDepth(depth);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        auto f=ssc_fp::flight({0,0,-90},{0,0,-90},v,.5,{});
        ssc_freecam::draw_round(f,1);
        std::vector<unsigned char> pixels(256*256*4);
        glReadPixels(0,0,256,256,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        int lit=0;for(size_t i=0;i<pixels.size();i+=4)lit+=pixels[i]>32;
        assert(glGetError()==GL_NO_ERROR&&glIsEnabled(GL_TEXTURE_2D)&&!glIsEnabled(GL_DEPTH_TEST));
        return lit;
    };
    int front=measure({0,0,-2000},1),side=measure({2000,0,0},1),hidden=measure({0,0,-2000},.1);
    std::cout<<"3D shot pixels front="<<front<<" side="<<side<<" occluded="<<hidden<<std::endl;
    assert(front>=4&&side>front&&hidden==0&&!IsWindowVisible(window));
    for(float bg:{0.f,1.f}){
        glClearColor(bg,bg,bg,1);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        auto round=ssc_fp::flight({0,0,-90},{0,0,-90},{0,0,-2000},.5,{});
        for(int i=0;i<8;++i)ssc_freecam::draw_round(round,1);
        unsigned char pixels[16*16*4]{};
        glReadPixels(120,120,16,16,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
        int core=0,rim=0,peak=0;
        for(size_t i=0;i<sizeof pixels;i+=4){
            int r=pixels[i],g=pixels[i+1],b=pixels[i+2];
            if(r==g&&g==b&&r==(bg?255:0))continue;
            peak=std::max(peak,r);
            core+=r>155&&g>80&&b<55;
            rim+=r<30&&g<30&&b<35;
        }
        std::cout<<"Burst bg="<<bg<<" core="<<core<<" rim="<<rim<<" peak red="<<peak<<std::endl;
        assert(core>=4&&rim>=4&&peak<=200&&glGetError()==GL_NO_ERROR);
    }
    glClearColor(0,0,0,0);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,256,256,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_TEXTURE_2D);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    auto ui=[](ssc_fp::Reload reload,bool empty,ssc_fp::Dashes dash){
        glClear(GL_COLOR_BUFFER_BIT);
        ssc_freecam::player_view::indicators(128,128,24,1,reload,empty,dash);
        std::vector<unsigned char> rgba(256*256*4);
        glReadPixels(0,0,256,256,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
        int lit=0;
        for(size_t i=0;i<rgba.size();i+=4)lit+=rgba[i]>180;
        assert(glGetError()==GL_NO_ERROR&&rgba[(128*256+128)*4]==0);
        return lit;
    };
    int quarter=ui({true,.25f},false,{}),full=ui({true,1},false,{});
    int one=ui({},false,{1,2,0}),two=ui({},false,{2,2,0});
    assert(quarter>0&&full>quarter*2&&two>one&&one>0&&ui({},true,{})>0&&ui({},false,{})==0);
    std::cout<<"Reload ring, empty mag and dash markers OK"<<std::endl;
    gl.framebuffer(0x8d40,0);glDeleteTextures(2,tex);if(gl.delete_framebuffers)gl.delete_framebuffers(1,&fb);
    gl={};wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);
}
