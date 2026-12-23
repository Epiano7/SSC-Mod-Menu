#pragma once
#include "first_person_models.h"
#include "render_dispatch.h"
#include "flash_image.h"
#include "cup_observer_combat_hud.h"
#include <future>
#include <chrono>
namespace ssc_fp::visuals {
struct Assets {
    std::array<models::Mesh,models::count> meshes,zombie_meshes;
    std::vector<unsigned char> rgba;
    UINT w=0,h=0;
};
static_assert(models::count==int(std::size(profiles)));
inline Assets load_local(){
    Assets out;wchar_t path[32768];
    auto n=GetModuleFileNameW(nullptr,path,32768);if(!n||n>=32768)return out;
    auto root=std::filesystem::path(path).parent_path()/L"data";
    for(int i=0;i<models::count;++i){
        out.meshes[i]=models::compose(root/L"models",i);
        if(i>0)out.zombie_meshes[i]=models::compose(root/L"models",i,true);
    }
    using ssc_flash_image::Com;
    auto init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if(FAILED(init))return out;
    struct Cleanup{~Cleanup(){CoUninitialize();}} cleanup;
    Com<IWICImagingFactory> f;Com<IWICBitmapDecoder> d;Com<IWICBitmapFrameDecode> b;Com<IWICFormatConverter> c;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(f.out())))||
       FAILED(f->CreateDecoderFromFilename((root/L"textures"/L"modelTextures.png").c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,d.out()))||
       FAILED(d->GetFrame(0,b.out()))||FAILED(b->GetSize(&out.w,&out.h))||!out.w||!out.h||out.w>4096||out.h>4096||
       FAILED(f->CreateFormatConverter(c.out()))||FAILED(c->Initialize(b.p,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))return out;
    out.rgba.resize(size_t(out.w)*out.h*4);
    if(FAILED(c->CopyPixels(nullptr,out.w*4,UINT(out.rgba.size()),out.rgba.data())))out.rgba.clear();
    return out;
}
inline GLuint destination=0;
struct Cache {
    ModelFrame rendered{};
    std::future<Assets> job;Assets assets;bool started=false,ready=false,failed=false;
    GLuint atlas=0,color=0,depth=0,target=0;int w=0,h=0;
    bool prepare(int width,int height){
        const auto& gl=ssc_render::dispatch;
        if(failed||!gl.framebuffer||!gl.texture||!gl.gen_framebuffers||!gl.check)return false;
        if(!started){started=true;job=std::async(std::launch::async,load_local);return false;}
        if(!ready){
            if(job.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return false;
            assets=job.get();if(assets.rgba.empty()){failed=true;return false;}
            glGenTextures(1,&atlas);glGenTextures(1,&depth);glGenTextures(1,&color);gl.gen_framebuffers(1,&target);
            if(!atlas||!depth||!color||!target){failed=true;return false;}
            glBindTexture(GL_TEXTURE_2D,atlas);
            glPixelStorei(GL_UNPACK_ALIGNMENT,4);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
            glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,assets.w,assets.h,0,GL_RGBA,GL_UNSIGNED_BYTE,assets.rgba.data());
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            std::vector<unsigned char>().swap(assets.rgba);ready=true;
        }
        if(w==width&&h==height)return true;
        rendered={};w=width;h=height;
        for(GLuint texture:{depth,color}){
            glBindTexture(GL_TEXTURE_2D,texture);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,texture==depth?GL_NEAREST:GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,texture==depth?GL_NEAREST:GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
            if(texture==depth)glTexImage2D(GL_TEXTURE_2D,0,0x81a6,w,h,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
            else glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        }
        gl.framebuffer(0x8ca9,target);
        gl.texture(0x8ca9,0x8ce0,GL_TEXTURE_2D,color,0);
        gl.texture(0x8ca9,0x8d00,GL_TEXTURE_2D,depth,0);
        failed=gl.check(0x8ca9)!=0x8cd5;
        gl.framebuffer(0x8ca9,destination);
        return !failed;
    }
};
inline Cache cache;
inline bool zombie_pose=false;
inline int equipped(uint64_t sampled_at=0,Reload* reload=nullptr){
    if(reload)*reload={};
    using ssc_names::read;
    zombie_pose=false;
    if(!actor||vehicle)return -1;
    const auto item=held_item(actor,[](uintptr_t p,auto& value){return ssc_names::read(p,value);});
    const auto record=item.record;
    if(!record)return -1;
    int check=item.id;
    zombie_pose=item.zombie;
    static uintptr_t previous=0;static int id=-1,which=-1;
    if(previous!=record||id!=check){
        which=models::index(ssc_rpc::native_string(record+0x48));id=check;previous=record;
    }
    if(sampled_at&&which>=0){
        if(reload&&sighted(which)){
            unsigned char flag=0;float left=0,total=0;
            if(read(record+0x2e8,flag)&&flag==1&&read(record+0x2c4,left)&&read(record+0x464,total))
                *reload=reloading(which,flag,left,total);
        }
    
        if(magazine.observe(actor,record,check,item.loaded,item.capacity,sampled_at)){
            int kind=-1;
            if(read(record+0x228,kind)&&!Feedback::tail(sampled_at,feedback.shot.load(),40))
                feedback.fire(actor,1,kind,sampled_at);
        }
    }
    return zombie_pose&&which==0?-1:which;
}
// Project the original item, gloves and sleeves into an independent color/depth pair.
// The game's depth buffer, camera, hit calculation and cursor are untouched.
inline void draw_model(int width,int height,int id,float kick,float rise){
    if(id<0||id>=models::count)return;
    ssc_perf::Scope weapon_time(ssc_perf::fp_weapon);
    const int w=std::min(1440,std::max(32,int(width))),h=std::min(720,std::max(32,int(height*.50f)));
    if(!cache.prepare(w,h))return;
    const auto& mesh=zombie_pose&&!cache.assets.zombie_meshes[id].empty()?cache.assets.zombie_meshes[id]:cache.assets.meshes[id];
    if(mesh.empty())return;
    const auto& gl=ssc_render::dispatch;
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_TEXTURE_BIT|GL_VIEWPORT_BIT|GL_CURRENT_BIT|GL_LIGHTING_BIT);
    const float mix=aim.blend();
    const float offset=id==6?0.f:(id==0?.145f:.102f);
    const float lift=models::items[id].height*(1-mix)+(profiles[id].top+.055f)*mix+rise*.23f+lower_item(view.pitch,mix);
    const float side=offset+(profiles[id].axis-offset)*mix;
    float dip=settings.animate?aim.reload.dip():0.f,seat=settings.animate?aim.reload.seat():0.f;
    const ModelFrame current{id,width,height,zombie_pose,mix,lift,kick,dip,seat};
    if(!cache.rendered.same(current)){
        ssc_perf::Scope mesh_time(ssc_perf::fp_mesh);
        gl.framebuffer(0x8ca9,cache.target);glViewport(0,0,w,h);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);glDepthMask(GL_TRUE);glDepthRange(0,1);glClearDepth(1);glClearColor(0,0,0,0);
        glClear(GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
        const float zNear=.045f,f=.64f,extent=zNear*.50f*width/(height*f);
        glFrustum(-extent,extent,-zNear*.5f/f,0,zNear,4.);
        glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
        glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,cache.atlas);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
        // Pivot the entire composed mesh, including both hands. One motion
        // follows the native clock even on dual items and short reloads.
        float roll=(id==6?.12f:.36f)*dip-.05f*seat;
        float cr=std::cos(roll),sr=std::sin(roll);
        const float r=kick*.058f-.21f*dip+.09f*seat,co=std::cos(r),si=std::sin(r);
        glBegin(GL_TRIANGLES);
        for(const auto& v:mesh){
            const auto& p=v.pos;
            float light=v.light+.075f*kick;
            glColor4f(light,light,light,1);
            glTexCoord2f(v.uv.u,1-v.uv.v);
            float x=p.x-.36f,z=p.z-1.43f;
            float horizontal=side-p.y,vertical=z*co+x*si;
            glVertex3f(horizontal*cr-vertical*sr-.085f*dip,
                       1.43f+vertical*cr+horizontal*sr-lift-.072f*dip+.036f*seat,
                       -(.50f+x*co-z*si-.035f*kick+.035f*dip));
        }
        glEnd();
        glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_TEXTURE);
        gl.framebuffer(0x8ca9,destination);glViewport(0,0,width,height);
        cache.rendered=current;
    }
    glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBindTexture(GL_TEXTURE_2D,cache.color);
    glColor4f(1,1,1,1-aim.scope());glBegin(GL_QUADS);
    glTexCoord2f(0,0);glVertex2f(0,float(height));
    glTexCoord2f(1,0);glVertex2f(float(width),float(height));
    glTexCoord2f(1,1);glVertex2f(float(width),.5f*height);
    glTexCoord2f(0,1);glVertex2f(0,.5f*height);
    glEnd();glPopAttrib();
}
// Darken only the world. SSC draws the native HUD after this pass.
inline void draw_scope(int width,int height,float alpha){
    if(alpha<=0)return;
    const float x=float(width/2),y=float(height/2);
    const float radius=std::min(width,height)*(.46f+.034f*(1-alpha));
    const float px=std::max(1.f,radius/460.f);
    glDisable(GL_TEXTURE_2D);
    glPushAttrib(GL_LIGHTING_BIT|GL_CURRENT_BIT);glShadeModel(GL_SMOOTH);
    auto ring=[&](float inside,float outside,float a,float b,float color=0.f){
        glBegin(GL_TRIANGLE_STRIP);
        for(int i=0;i<=160;++i){
            float angle=i*(360.f/160)*rad,dx=std::cos(angle),dy=std::sin(angle);
            glColor4f(color,color,color,alpha*a);glVertex2f(x+dx*inside,y+dy*inside);
            glColor4f(color,color,color,alpha*b);glVertex2f(x+dx*outside,y+dy*outside);
        }
        glEnd();
    };
    ring(radius*.76f,radius,0,.56f);
    ring(radius, radius+2*px,.56f,1);
    ring(radius+2*px,std::hypot(x,y)+12,1,1);
    ring(radius+5*px,radius+7*px,.55f,.16f,.38f);
    // A fine open center, short divisions and heavier peripheral posts.
    for(int axis=0;axis<2;++axis)for(int sign:{-1,1}){
        auto bar=[&](float lo,float hi,float half){
            float a=sign*lo,b=sign*hi;
            if(axis)glRectf(x-half,y+a,x+half,y+b);
            else glRectf(x+a,y-half,x+b,y+half);
        };
        glColor4f(.75f,.84f,.92f,.23f*alpha);
        bar(5*px,radius,1.35f*px);
        glColor4f(.006f,.008f,.014f,alpha);
        bar(5*px,radius,.69f*px);bar(.56f*radius,radius,3.25f*px);
        for(int i=1;i<=5;++i){
            float d=i*.09f*radius;bar(d-.7f*px,d+.7f*px,(i%2?4.f:7.f)*px);
        }
    }
    const auto color=settings.color;
    glColor4f(0,0,0,.84f*alpha);glRectf(x-2.4f*px,y-2.4f*px,x+2.4f*px,y+2.4f*px);
    glColor4ub(reticle_colors[color][0],reticle_colors[color][1],reticle_colors[color][2],GLubyte(255*alpha));
    glRectf(x-1.25f*px,y-1.25f*px,x+1.25f*px,y+1.25f*px);
    glPopAttrib();
}
inline void glare_cap(int width,int height){
    auto equation=ssc_render::dispatch.equation;
    if(!equation)return;
    // GL_MIN leaves every darker channel alone. Feather back to unchanged at the edges.
    glPushAttrib(GL_LIGHTING_BIT|GL_CURRENT_BIT);
    glShadeModel(GL_SMOOTH);equation(0x8007);
    glBegin(GL_TRIANGLE_FAN);glColor4f(.81f,.81f,.81f,1);glVertex2f(.5f*width,.5f*height);
    glColor4f(1,1,1,1);
    for(int i=0;i<=48;++i){float a=i*360*rad/48;
        glVertex2f(width*(.5f+.39f*std::cos(a)),height*(.5f+.385f*std::sin(a)));
    }
    glEnd();equation(0x8006);glPopAttrib();
}
inline void marker(int width,int height,float opacity){
    if(opacity<=0)return;
    float base=float(settings.size+settings.gap),scale=std::clamp(height/960.f,1.f,2.f);
    float inner=std::max(base*.74f,5.f*scale)+1.f+2.f*(1-opacity),outer=inner+4.5f*scale;
    glBegin(GL_QUADS);
    for(int shadow:{1,0}){
        if(shadow)glColor4f(.02f,.05f,.09f,.55f*opacity);else glColor4f(1,.97f,.87f,.97f*opacity);
        float p=.74f*scale+shadow*.72f;
        for(int dx:{-1,1})for(int dy:{-1,1}){
            auto point=[&](float x,float y){glVertex2f(width/2+dx*x,height/2+dy*y);};
            float a=inner-shadow*.7f,b=outer+shadow*.7f;
            point(a-p,a+p);point(a+p,a-p);point(b+p,b-p);point(b-p,b+p);
        }
    }
    glEnd();
}
inline void draw(int width,int height,uint64_t now){
    static int last=-1;static uint64_t switched=0;
    if(!live||vehicle){last=-1;return;}
    glDisable(GL_TEXTURE_2D);
    if(settings.soften)glare_cap(width,height);
    {
        try{
            Reload reload;int id=equipped(now,&reload);
            if(id<0)magazine={};
            auto eye=ssc_freecam::player_view::anchor;
            aim.step(id,now,feedback.shot.load(),eye.x,eye.y,reload);
            if(last!=id){last=id;switched=now;}
            const float t=settings.animate?Feedback::tail(now,switched,180):0;
            if(settings.show_item&&!cache.failed&&aim.scope()<1)draw_model(width,height,id,settings.animate?aim.kick(now):0,t*t);
            draw_scope(width,height,aim.scope());
        }catch(...){cache.failed=true;last=-1;magazine={};aim={};}
    }
    glDisable(GL_TEXTURE_2D);
}
// Called immediately before the game's normal HUD. Keep health, ammo, draft and
// the user's custom HUD layout in front of the 3D layer, even at unusual aspect ratios.
inline void before_hud(){
    auto& gl=ssc_render::dispatch;
    auto context=wglGetCurrentContext();
    if(!live||vehicle||!context||context!=gl.context||!gl.use||!gl.active||!gl.framebuffer||
       (ssc_dark_flash::intensity_context==context&&ssc_dark_flash::frame_intensity>0))return;
    GLint viewport[4]{},mode=0,program=0,active=0,unpack=0,frame=0;
    glGetIntegerv(GL_VIEWPORT,viewport);
    int width=viewport[2],height=viewport[3];
    if(viewport[0]||viewport[1]||width<100||height<100)return;
    glGetIntegerv(GL_MATRIX_MODE,&mode);glGetIntegerv(0x8b8d,&program);
    glGetIntegerv(0x84e0,&active);glGetIntegerv(0x8ca6,&frame);
    destination=GLuint(frame);
    glPushAttrib(GL_ALL_ATTRIB_BITS);glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    gl.use(0);
    if(gl.buffer){glGetIntegerv(0x88ef,&unpack);gl.buffer(0x88ec,0);}
    for(int i=0;i<gl.texture_units;i++){
        gl.active(0x84c0+i);glDisable(GL_TEXTURE_2D);glDisable(GL_TEXTURE_1D);
    }
    gl.active(0x84c0);glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);
    glDisable(GL_SCISSOR_TEST);glDisable(GL_COLOR_LOGIC_OP);glDisable(GL_LIGHTING);
    glDisable(GL_FOG);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_GEN_S);glDisable(GL_TEXTURE_GEN_T);
    for(int i=0;i<6;++i)glDisable(GL_CLIP_PLANE0+i);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    if(gl.equation)gl.equation(0x8006);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,width,height,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glMatrixMode(GL_TEXTURE);glPushMatrix();glLoadIdentity();
    draw(width,height,GetTickCount64());
    glMatrixMode(GL_TEXTURE);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopMatrix();
    glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(mode);
    gl.framebuffer(0x8ca9,destination);if(gl.buffer)gl.buffer(0x88ec,unpack);
    glPopClientAttrib();glPopAttrib();gl.use(program);gl.active(active);
}
}
