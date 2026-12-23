#include "freecam_session_fixture.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(int argc,char** argv){
    HWND window=CreateWindowExW(0,L"STATIC",L"SSC offscreen GL check",WS_POPUP,
        0,0,640,640,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(window&&!IsWindowVisible(window));
    HDC dc=GetDC(window);
    PIXELFORMATDESCRIPTOR formatDescriptor{};formatDescriptor.nSize=sizeof(formatDescriptor);formatDescriptor.nVersion=1;
    formatDescriptor.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL;formatDescriptor.iPixelType=PFD_TYPE_RGBA;
    formatDescriptor.cColorBits=32;formatDescriptor.cDepthBits=24;
    int format=ChoosePixelFormat(dc,&formatDescriptor);
    assert(format&&SetPixelFormat(dc,format,&formatDescriptor));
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
    using namespace ssc_freecam;
    namespace h=horizon;
    h::Budget cadence;
    for(int i=0;i<50;++i)cadence.tick(1000+i*16);
    assert(cadence.coarse);
    cadence.tick(2300);assert(cadence.coarse);
    for(int i=0;i<270;++i)cadence.tick(2308+i*8);
    assert(!cadence.coarse);
    FreecamSessionFixture f(true,GetTickCount64());
    f.image.resize(0xfc0000);base=reinterpret_cast<uintptr_t>(f.image.data());
    std::vector<unsigned char> map(0x82620),cells(512*512*0xb0);
    f.set(f.image,0xdf65d8,reinterpret_cast<uintptr_t>(map.data()));
    f.set(map,0x98,512);f.set(map,0x9c,512);
    f.set(map,0x825b8,reinterpret_cast<uintptr_t>(cells.data()));
    h::Grid grid;
    ground_supported=true;assert(!grid.load());
    f.set(map,0x8261c,512*512);assert(grid.load());
    ground_supported=false;assert(!grid.load());ground_supported=true;
    for(int y=130;y<154;y++)for(int x=234;x<278;x++)
        f.set(cells,(512*y+x)*0xb0+0x8a,int16_t(480));
    assert(grid.height(256,140,4)==480&&grid.height(256,160,8)==0);
    assert(grid.height(511,511,8)==0);
    glDisable(GL_DITHER);glDisable(GL_TEXTURE_2D);
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);glScissor(288,288,64,64);
    glClearDepth(.5);glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);glClearDepth(1);
    Camera eye;ssc_fp::View v;ssc_fp::Settings s;
    float p[16]={1,0,0,0,0,-1,0,0,0,0,-1.0002f,-1,0,0,-2,0};
    assert(v.pose({8192,8192,115},eye,p,s,370));
    assert(std::abs(p[14]/(p[10]+1)-2620)<1);
    glMatrixMode(GL_PROJECTION);glLoadMatrixf(p);
    glMatrixMode(GL_MODELVIEW);glLoadMatrixf(eye.matrix().data());
    glEnable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
    gl.active(0x84c1);glEnable(GL_TEXTURE_2D);
    auto pixels=[](){
        std::vector<unsigned char> rgb(640*640*3);
        glReadPixels(0,0,640,640,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());return rgb;
    };
    auto before=pixels();
    ssc_fp::settings.horizon=false;h::draw(eye,p);assert(pixels()==before);
    ssc_fp::settings.horizon=true;
    h::draw(eye,p);
    auto after=pixels();assert(after!=before);
    int lit=0;
    for(int y=0;y<640;y++)for(int x=0;x<640;x++){
        int i=(y*640+x)*3;
        if(x>=288&&x<352&&y>=288&&y<352)assert(after[i]==255&&!after[i+1]&&!after[i+2]);
        else if(after[i+2]>after[i])++lit;
    }
    assert(lit>10000&&after[(335*640+275)*3+2]>30);
    assert(after[(600*640+275)*3+2]==0);
    float depth=0;
    glReadPixels(275,335,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(depth==1);
    glReadPixels(320,320,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&depth);assert(std::abs(depth-.5f)<.001f);
    GLint unit=0,func=0;glGetIntegerv(0x84e0,&unit);glGetIntegerv(GL_DEPTH_FUNC,&func);
    assert(unit==0x84c1&&glIsEnabled(GL_TEXTURE_2D)&&glIsEnabled(GL_BLEND)&&!glIsEnabled(GL_DEPTH_TEST)&&func==GL_LESS);
    float proj[16];glGetFloatv(GL_PROJECTION_MATRIX,proj);
    assert(std::equal(p,p+16,proj)&&glGetError()==GL_NO_ERROR);
    // Check the installed sheet through the same decoder as the runtime.
    if(argc>=2){
        auto city=h::load_palette(argv[1]);
        auto brick=city.get(15,21),road=city.get(3,15);
        assert(city.ready&&brick.r==152&&brick.g==133&&brick.b==122&&road.r==127&&road.g==128&&road.b==125);
        assert(!city.get(32,0).valid()&&!city.get(0,255).valid());
        std::cout<<"PASS city brick "<<int(brick.r)<<","<<int(brick.g)<<","<<int(brick.b)<<" and asphalt "<<int(road.r)<<","<<int(road.g)<<","<<int(road.b)<<"\n";
    }
    if(argc==3){
        double start=ssc_perf::clock_ms();
        auto light=h::CityLight::load(argv[2]);
        assert(light.samples.size()==832*512&&!light.matches(grid));
        auto purple=light.samples[349*832+394],amber=light.samples[252*832+390];
        assert(purple.r==109&&purple.g==77&&purple.b==149);
        assert(amber.r==86&&amber.g==79&&amber.b==77);
        auto lit=h::modulate({127,128,125},purple);
        assert(lit.b>lit.r&&lit.r>lit.g);
        assert(h::CityLight::load(argv[1]).samples.empty());
        uint8_t truncated[]={17,0,0},badOffset[]={0x40,0xff,0};
        std::vector<uint8_t> output(65536);
        assert(!h::CityLight::expand(truncated,3,output.data())&&!h::CityLight::expand(badOffset,3,output.data()));
        std::cout<<"PASS baked colors, map mismatch, invalid and truncated lighting. CPU decode ms "<<ssc_perf::clock_ms()-start<<std::endl;
    }
    // Distinct roof and wall materials. Painted sides must be read from the
    // high side of the discontinuity, even when the patch overlaps the road.
    h::palette.colors[1][1]={24,32,200};
    h::palette.colors[1][2]={238,38,23};
    h::palette.colors[1][3]={20,235,39};
    h::palette.colors[1][4]={242,189,28};
    h::palette.ready=true;
    alignas(4) unsigned char walls[3][4]={{4,1,1,1},{2,1,1,1},{3,1,1,1}};
    auto apply=[&](int x,int y,int face,int n,int count){
        size_t slot=(y*512+x)*0xb0+16+face*24;
        auto addr=reinterpret_cast<uintptr_t>(&walls[n]);
        f.set(cells,slot,addr);f.set(cells,slot+8,addr+4*count);f.set(cells,slot+16,addr+4*count);
    };
    for(int y=130;y<154;y++)for(int x=234;x<278;x++){
        f.set(cells,(512*y+x)*0xb0+8,uint16_t(0x0101));
        apply(x,y,1,x<256?0:2,x<256?3:1);
        apply(x,y,0,0,1);
    }
    h::tiles.begin(grid);
    h::WallReader reader;
    for(int step:{4,8}){
        auto& patch=h::tiles.lookup(248,152,step);
        assert(patch.z==480&&patch.top.b==200);
        reader={};reader.queries=0;
        assert(patch.wall(grid,step,1,reader).b==200&&!(patch.sampled&2));
        reader={};assert(patch.wall(grid,step,1,reader).r==238);
        assert(h::tiles.lookup(264,152,step).wall(grid,step,1,reader).g==235);
        assert(h::tiles.lookup(248,128,step).wall(grid,step,0,reader).g==189);
    }
    h::Color bad{};unsigned char invalid[176]{};
    uintptr_t noAccess=4,limit=8;
    std::memcpy(invalid+16,&noAccess,8);std::memcpy(invalid+24,&limit,8);std::memcpy(invalid+32,&limit,8);
    assert(reader.sample(invalid,0,bad)&&!bad.valid());
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glColorMask(GL_FALSE,GL_TRUE,GL_TRUE,GL_FALSE);
    h::paint(eye,p,grid,2900);
    GLboolean mask[4]{};glGetBooleanv(GL_COLOR_WRITEMASK,mask);
    assert(!mask[0]&&mask[1]&&mask[2]&&!mask[3]);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    auto painted=pixels();int red=0,green=0;
    for(size_t i=0;i<painted.size();i+=3){
        if(painted[i]>2*painted[i+1]&&painted[i]>70)++red;
        if(painted[i+1]>2*painted[i]&&painted[i+1]>70)++green;
    }
    std::cout<<"Painted red and green pixels "<<red<<" "<<green<<std::endl;
    assert(red>1000&&green>1000);
    for(int i=0;i<5;++i)h::paint(eye,p,grid,3000+i*10);
    glFinish();
    double start=ssc_perf::clock_ms();
    for(int i=0;i<120;++i)h::paint(eye,p,grid,3050+i*10);
    glFinish();
    std::cout<<"PASS 640x640 synthetic horizon: "<<lit<<" background pixels, intact foreground, depth and GL state, toggle, invalid map, LOD and chase range. Warm ms/pass: "<<(ssc_perf::clock_ms()-start)/120<<"\n";
    assert(glGetError()==GL_NO_ERROR);
    // Exercise the same primary transform as a match, including the guard,
    // culling bounds and projection restore, with the player's screen aspect.
    gl.active(0x84c0);
    for(int i=0;i<2;++i){
        glBindTexture(GL_TEXTURE_2D,tex[i]);
        glTexImage2D(GL_TEXTURE_2D,0,i?0x81a6:GL_RGBA8,2560,1440,0,
                    i?GL_DEPTH_COMPONENT:GL_RGBA,i?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,nullptr);
    }
    assert(gl.check(0x8d40)==0x8cd5);
    glViewport(0,0,2560,1440);
    f.world.resize(0xa670);f.actor.resize(0x34c0);
    const uintptr_t w=reinterpret_cast<uintptr_t>(f.world.data()),a=reinterpret_cast<uintptr_t>(f.actor.data());
    f.set(f.image,0xdf65d0,w);f.set(f.world,0xa660,a);f.set(f.world,0xa668,a+0x34c0);
    f.set(f.world,0x6b98,0);f.set(f.world,0x6a38,uint8_t(0));f.set(f.world,0x160,12);
    f.set(f.actor,0x78,0);f.set(f.actor,0x2c,Vec3{8192,8192,0});
    player_view::supported=true;ssc_fp::live=true;
    auto frame=[&](bool primary,float yaw){
        state.observe(a,w,8192,8192,16384,16384,GetTickCount64());
        glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        float native[16]={1,0,0,0,0,-1.77777778f,0,0,0,0,-1.0002f,-1,0,0,-2,0};
        glMatrixMode(GL_PROJECTION);glLoadMatrixf(native);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();ssc_fp::view.yaw=yaw;
        if(primary)world_view(0,0,0);else view(0,0,0);
        assert(ssc_fp::live&&bounds_saved);
        glGetFloatv(GL_PROJECTION_MATRIX,native);
        assert(std::abs(native[14]/(native[10]+1)-2250)<1);
        restore_bounds();
    };
    auto count=[](){
        std::vector<unsigned char> rgb(2560*1440*3);
        glReadPixels(0,0,2560,1440,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
        return std::count_if(rgb.begin(),rgb.end(),[](unsigned char c){return c>0;})/3;
    };
    frame(false,0);assert(count()==0);
    frame(true,0);int visible=count();assert(visible>100000);
    ssc_fp::settings.horizon=false;frame(true,0);assert(count()==0);
    ssc_fp::settings.horizon=true;
    for(bool enabled:{false,true}){
        ssc_fp::settings.horizon=enabled;
        glFinish();start=ssc_perf::clock_ms();
        for(int i=0;i<180;++i)frame(true,i*.035f);
        glFinish();
        std::cout<<"2560x1440 synthetic pan, horizon "<<enabled<<" ms/frame "<<(ssc_perf::clock_ms()-start)/180<<"\n";
    }
    std::cout<<"PASS primary transform, auxiliary skip, "<<visible<<" lit pixels, detail bounds and native far plane.\n";
    assert(glGetError()==GL_NO_ERROR);
    ssc_fp::live=false;
    assert(!IsWindowVisible(window));
    gl.framebuffer(0x8d40,0);glDeleteTextures(2,tex);if(gl.delete_framebuffers)gl.delete_framebuffers(1,&fb);
    gl={};wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);
}
