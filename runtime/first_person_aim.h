#pragma once
#include <cstdint>
#include <algorithm>
#include <cmath>
namespace ssc_fp {
// Indexed in the same order as the 25 installed SSC meshes. First five values
// are from data/weapons.ini on 27186583. Last three are visual tuning and mesh bounds.
// These are static presentation inputs, never applied to the simulated item.
struct Profile {float base,per,pivot,move,rpm,power,axis,top;};
inline constexpr Profile profiles[]={
    {0.000f,0.000f,0.000f,0.000f,90.000f,0.000f,-0.198f,1.781f}, // Knife01
    {0.000f,5.000f,0.000f,12.000f,60.000f,0.000f,-0.199f,1.569f}, // Grenade
    {0.000f,5.000f,0.000f,12.000f,60.000f,0.000f,-0.212f,1.545f}, // FlashBang
    {0.000f,5.000f,0.000f,12.000f,60.000f,1.500f,-0.200f,1.983f}, // Bazooka
    {3.000f,0.150f,5.000f,10.000f,360.000f,0.780f,-0.123f,1.701f}, // USP
    {0.500f,0.500f,4.000f,10.000f,200.000f,1.310f,-0.124f,1.691f}, // Deagle
    {0.500f,0.500f,0.000f,10.000f,180.000f,0.660f,-0.000f,1.602f}, // Tasers
    {2.500f,0.200f,8.000f,12.000f,600.000f,0.480f,-0.151f,1.628f}, // UZI
    {2.000f,0.150f,8.000f,12.000f,720.000f,0.550f,-0.151f,1.647f}, // MP5
    {3.000f,0.300f,9.000f,12.000f,900.000f,0.530f,-0.151f,1.686f}, // Nailgun
    {24.000f,0.000f,0.000f,12.000f,60.000f,1.500f,-0.151f,1.585f}, // M3
    {18.000f,0.500f,3.000f,12.000f,100.000f,1.260f,-0.151f,1.582f}, // SPAS
    {14.000f,0.250f,5.000f,12.000f,90.000f,1.340f,-0.207f,1.650f}, // BlastCannon
    {0.300f,0.150f,5.000f,15.000f,515.000f,0.950f,-0.151f,1.584f}, // AK47
    {0.100f,0.050f,8.000f,15.000f,720.000f,0.690f,-0.151f,1.587f}, // M4A1
    {3.000f,0.250f,6.000f,15.000f,400.000f,0.980f,-0.150f,1.697f}, // SeekRifle
    {10.000f,0.100f,12.000f,15.000f,515.000f,0.860f,-0.228f,1.532f}, // M249
    {8.000f,0.050f,10.000f,15.000f,600.000f,1.070f,-0.214f,1.539f}, // M60
    {6.000f,0.050f,10.000f,15.000f,720.000f,0.420f,-0.239f,1.251f}, // Minigun
    {0.000f,0.250f,0.000f,8.000f,80.000f,1.100f,-0.151f,1.776f}, // Ruger
    {0.000f,0.250f,0.000f,8.000f,50.000f,1.580f,-0.150f,1.786f}, // M98B
    {0.000f,0.250f,0.000f,8.000f,60.000f,1.200f,-0.150f,1.751f}, // PhotonBeam
    {0.000f,5.000f,0.000f,12.000f,60.000f,0.000f,-0.167f,1.606f}, // Molotov
    {0.500f,0.500f,0.000f,10.000f,90.000f,1.100f,-0.120f,1.675f}, // FlareGun
    {1.000f,0.000f,0.000f,12.000f,720.000f,0.350f,-0.232f,1.463f}, // Flamethrower
};
inline bool throwable(int id){return id==1||id==2||id==22;}
inline bool sighted(int id){return id>=3&&id<25&&!throwable(id);}
// The only three long-zoom entries in this build's 25-item catalog.
inline bool sniper(int id){return id==19||id==20||id==21;}
inline float ease(float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);}
struct Reload {
    bool active=false;
    float progress=0;
    float dip()const{return active?ease(progress/.23f)*ease((1-progress)/.27f):0;}
    float seat()const{return active?ease((progress-.48f)/.12f)*ease((.77f-progress)/.17f):0;}
};
// Match the local HUD's timer. A refill, a fire delay or tapping R on a full
// magazine is insufficient. Never change ammunition or the game's countdown.
inline Reload reloading(int id,unsigned char flag,float remaining,float duration){
    if(!sighted(id)||flag!=1||!std::isfinite(remaining)||!std::isfinite(duration)||
       duration<=0||duration>120||remaining<=0||remaining>duration+.05f)return {};
    return {true,std::clamp(1.f-remaining/duration,0.f,1.f)};
}
struct Aim {
    int item=-1;
    bool held=false;
    Reload reload{};
    float phase=0,extra=0,burst=0;
    uint64_t time=0,moved=0,shot=0;
    float lastX=0,lastY=0;
    float blend()const{return phase*phase*(3-2*phase);}
    float scope()const{return sniper(item)?ease((blend()-.40f)/.55f):0;}
    float magnification()const{return 1+blend()*(sniper(item)?2.f:.55f);}
    float speed()const{return 1/magnification();}
    float kick(uint64_t now)const{
        if(!sighted(item)||!shot||now<shot)return 0;
        const auto& p=profiles[item];
        float t=float(now-shot),duration=80+95*p.power;
        float remaining=std::max(0.f,1-t/duration);
        return p.power*remaining*remaining*std::min(1.f,t/14)*(1-.42f*blend());
    }
    // A smoothed visual estimate. Buffs and SSC's exact recovery curve are not available.
    void step(int id,uint64_t now,uint64_t event,float x,float y,Reload state={}){
        if(!sighted(id)||!std::isfinite(x)||!std::isfinite(y)){
            *this={};item=throwable(id)?id:-1;return;
        }
        if(id!=item||!time||now<time||now-time>500){
            *this={};item=id;lastX=x;lastY=y;time=now;shot=event;reload=state;return;
        }
        const auto& p=profiles[id];
        float dt=float(now-time);time=now;
        reload=state;
        float in=sniper(id)?245.f:190.f;
        phase=std::clamp(phase+(held&&!reload.active?dt/in:-dt/155.f),0.f,1.f);
        float dx=x-lastX,dy=y-lastY;lastX=x;lastY=y;
        if(dx*dx+dy*dy>.01f)moved=now;
        if(event&&event!=shot&&event<=now&&now-event<250){
            shot=event;burst=std::min(36.f,burst+1);
        }
        if(shot&&now>=shot&&float(now-shot)>std::clamp(76000.f/p.rpm,100.f,380.f))
            burst*=std::exp(-dt/125.f);
        float recoil=p.per*(burst-.5f*std::min(burst,p.pivot));
        float moving=(moved&&now-moved<=80)?.35f*p.move:0.f;
        float gap=std::min(44.f,1.1f*p.base+moving*2.f+recoil*3.f+kick(now)*6.f);
        extra+=(gap-extra)*(1-std::exp(-dt/(gap>extra?32.f:92.f)));
    }
};
inline Aim aim;
}
