#pragma once
#include "first_person_core.h"
#include "cup_observer_combat_hud.h"

namespace ssc_fp {
// Read only the currently selected local item. Claws or an empty adjacent
// slot need not satisfy the spectator inventory's firearm checks.
struct Held {
    uintptr_t record=0;
    int id=-1,loaded=0,capacity=0;
    bool zombie=false;
};
template<class Read> Held held_item(uintptr_t who,Read read){
    namespace hud=ssc_cup_observer::combat_hud;
    float hp=0;
    int form=-1,active=-1,again=-1;
    uintptr_t start=0,end=0,check=0;
    if(!hud::player_hud_visible(who,read)||!read(who+0x13a4,hp)||!std::isfinite(hp)||hp<=0||
       !read(who+0x8a4,form)||form<0||form>16||
       !read(who+0x12a0,start)||!read(who+0x12a8,end)||!start||end<=start||
       (end-start)%hud::weapon_size||(end-start)/hud::weapon_size>hud::slot_limit||
       !read(who+0x2928,active)||active<0||size_t(active)>=(end-start)/hud::weapon_size)return {};
    Held item{start+size_t(active)*hud::weapon_size,-1,0,0,form>0};
    if(!read(item.record+0x21c,item.id)||item.id<0||item.id>1023||
       !read(item.record+0x288,item.loaded)||item.loaded<0||item.loaded>10000||
       !read(item.record+0x500,item.capacity)||item.capacity<1||item.capacity>10000||
       !read(who+0x12a0,check)||start!=check||!read(who+0x12a8,check)||end!=check||
       !read(who+0x2928,again)||again!=active)return {};
    return item;
}

struct Flight {
    Vec3 head{},axis{},side{},up{};
    float radius=0,length=0;
};
// Native renderer blends the two simulation samples with a double precision
// frame fraction. Use the tangent at this instant, including spread and bounces.
inline Flight flight(Vec3 prev,Vec3 next,Vec3 velocity,double weight,Vec3 eye){
    using namespace ssc_freecam;
    if(!(weight>=0&&weight<=1))return {};
    auto head=prev*float(weight)+next*float(1-weight);
    auto delta=head-eye;
    float dist2=dot(delta,delta),speed2=dot(velocity,velocity);
    if(!(dist2>20*20&&dist2<6000*6000&&speed2>1&&speed2<1.e10f))return {};
    auto axis=normalized(velocity);
    auto side=normalized(cross(axis,std::abs(axis.z)<.95f?Vec3{0,0,1}:Vec3{0,1,0}));
    return {head,axis,side,cross(axis,side),std::clamp(.0052f*std::sqrt(dist2),1.9f,7.5f),
            std::max(36.f,std::clamp(.034f*std::sqrt(speed2),24.f,90.f))};
}
// A nearby drop keeps its world anchor and depth. Soften the rise when
// looking straight down and cap its apparent size right under the player.
inline void face_drop(float* m,float pitch,float zoom,float extra){
    float depth=-m[14];
    if(!(depth>14&&depth<6000))return;
    float size=std::clamp(depth/(260.f*zoom),.52f,1.f);
    float lift=extra*size*std::cos(pitch);
    m[13]-=lift;
    for(int c=0;c<3;++c){
        float* a=m+4*c;
        float unit=std::hypot(a[0],a[1],a[2])*size;
        for(int r=0;r<3;++r)a[r]=r==c?unit:0.f;
    }
}

// Vertical motion is h + v*sin(pitch)*t - g*t*t/2. Solve for the descending
// intersection. SSC still chooses its arc and handles collisions and bounces.
inline float throw_distance(float pitch,float speed,float gravity,float height){
    if(!std::isfinite(pitch)||std::abs(pitch)>89.01f*rad||!(speed>0&&speed<=12000)||
       !(gravity>=1&&gravity<=50000)||!std::isfinite(height))return 0;
    float up=speed*std::sin(pitch);
    float disc=up*up+2.f*gravity*height;
    if(disc<0)return 0;
    float time=(up+std::sqrt(disc))/gravity;
    return std::max(0.f,time*speed*std::cos(pitch));
}
struct Landing {Vec3 point{};float peak=0;bool valid=false;float fraction=-1;};
template<class Ground> Landing landing(View v,Vec3 hand,float floor,float speed,float gravity,Ground ground){
    auto forward=v.forward();
    const float level=throw_distance(0,speed,gravity,hand.z-floor);
    if(!(level>0)||!std::isfinite(level)||!std::isfinite(v.yaw)||!std::isfinite(v.pitch))return {};
    // Keep the short ground pick when looking down. Ease the final few
    // degrees into a level toss to avoid a jump to maximum range at zero.
    float join=std::atan2(eye_height,level*.76f);
    const bool down=v.pitch<=-join;
    float range=throw_distance(std::max(0.f,v.pitch),speed,gravity,hand.z-floor);
    if(down)range=std::max(48.f,eye_height/-std::tan(v.pitch));
    else if(v.pitch<0)range=level*(1.f+.24f*v.pitch/join);
    if(!(range>0&&range<24000))return {};
    Vec3 p{};
    float z=floor;
    for(int pass=0;pass<3;++pass){
        p=hand+forward*std::max(range,48.f);
        auto surface=ground(p.x,p.y);
        if(!surface||!std::isfinite(surface->z)){z=floor;break;}
        z=surface->z;
        if(pass==2||v.pitch<0)break;
        float next=throw_distance(v.pitch,speed,gravity,hand.z-z);
        if(!(next>0&&next<24000)||std::abs(next-range)<1.f)break;
        range=next;
    }
    // Leave room for rounding and the native ground-to-target height offset
    // at the apex of the range curve. Do not feed SSC a negative discriminant.
    float k=speed*speed/gravity;
    float reach2=k*(k+2.f*(hand.z-z));
    if(!(reach2>0)||!std::isfinite(reach2))return {};
    float cap=.98f*std::sqrt(reach2);
    if(cap<48)return {};
    if(range>cap)p=hand+forward*cap;
    p.z=z;
    float vz=std::max(0.f,speed*std::sin(v.pitch));
    return {p,hand.z+.5f*vz*vz/gravity,true,std::clamp(std::max(48.f,range)/cap,0.f,1.f)};
}
struct Dashes {int ready=0,slots=0;float refill=0;};
// Mirror the ordinary cursor's capacity calculation. Some modes allow debt.
inline Dashes charges(int base,int minimum,int limit,float extra,float left,float refill){
    if(base<0||base>32||minimum<0||minimum>32||limit<1||limit>32||
       !(extra>=-32&&extra<=32)||!(left>=-32&&left<=32))return {};
    int slots=std::clamp(std::max(base,minimum)+int(extra),0,limit);
    if(slots==0)return {};
    return {std::clamp(int(std::ceil(left)),0,slots),slots,
        left>=0&&refill>0&&refill<=1?refill:0.f};
}
}
