#pragma once
#include "freecam_camera.h"
#include "first_person_feedback.h"
#include "first_person_aim.h"
#include <cstdint>

namespace ssc_fp {
using ssc_freecam::Vec3;
using ssc_freecam::Camera;
constexpr float rad=0.01745329252f;
inline constexpr unsigned char reticle_colors[][3]={{255,255,255},{70,255,133},{100,220,255},{255,188,40}};
struct Settings {
    int range=75,fov=90, sensitivity=100, vertical=100, size=7, gap=3, color=0, key=0x74;
    int ads=1;bool dynamic=true;
    bool smooth_walk=true,horizon=true;
    bool hide_shadows=false,separate=false,show_item=true,show_hits=true,animate=true,soften=true;
    void sanitize(){
        ads=std::clamp(ads,0,2);
        range=std::clamp(range,55,120);
        fov=std::clamp(fov,60,120);
        sensitivity=std::clamp(sensitivity,5,300);
        vertical=std::clamp(vertical,5,300);
        size=std::clamp(size,1,18);
        gap=std::clamp(gap,0,12);
        color=std::clamp(color,0,3);
        if(key<0x70||key>0x7b||key==0x73||key==0x79||key==0x7b)key=0x74;
    }
};
using Buttons=std::array<unsigned char,4>;
// SSC latches directions over several input polls per simulation step.
// Only restore our own unconsumed output, so native short taps survive and
// the next poll never treats a rotated direction as a second physical key.
struct WalkLatch {
    uintptr_t owner=0,session=0;
    Buttons input{},output{};
    bool matches(uintptr_t who,uintptr_t worldId,const Buttons& pending)const{
        return owner&&owner==who&&session==worldId&&output==pending;
    }
    void store(uintptr_t who,uintptr_t worldId,Buttons raw,Buttons sent){
        if(raw==sent||sent==Buttons{}){*this={};return;}
        owner=who;session=worldId;input=raw;output=sent;
    }
};
inline WalkLatch walk_latch;
struct View {
    float yaw=0,pitch=0;
    void look(float dx,float dy,const Settings& s){
        if(!std::isfinite(dx)||!std::isfinite(dy)||std::abs(dx)>32768||std::abs(dy)>32768)return;
        yaw=std::remainder(yaw+dx*.000015f*s.sensitivity,360*rad);
        pitch=std::clamp(pitch-dy*.000015f*(s.separate?s.vertical:s.sensitivity),-89*rad,89*rad);
    }
    Vec3 forward()const{return {std::sin(yaw),-std::cos(yaw),0};}
    Vec3 right()const{return {std::cos(yaw),std::sin(yaw),0};}
    Buttons walk(Buttons keys)const{
        // SSC resolves forward/back then left/right. Preserve its speed, jump and collision rules.
        auto v=forward()*float(keys[0]-keys[1])+right()*float(keys[3]-keys[2]);
        float threshold=.38268343f*std::sqrt(ssc_freecam::dot(v,v));
        return {v.y < -threshold,v.y > threshold,v.x < -threshold,v.x > threshold};
    }
    bool pose(Vec3 anchor,Camera& result,float* p,const Settings& s,float chaseDistance=0)const{
        if(!std::isfinite(anchor.x)||!std::isfinite(anchor.y)||!std::isfinite(anchor.z)||
           p[11]!=-1||p[15]!=0||p[0]==0||p[5]==0||p[10]>=-1||p[14]>=0)return false;
        for(int i=0;i<16;i++)if(!std::isfinite(p[i]))return false;
        const float aspect=std::abs(p[5]/p[0]);
        if(aspect<.2f||aspect>10)return false;
        // World Y grows down the map. Keep the projection handedness of SSC's world pass.
        const float sign=p[0]<0?-1.f:1.f;
        if(p[5]*sign>=0)return false;
        const float focal=aim.magnification()/std::tan(s.fov*.5f*rad);
        const float farClip=p[14]/(p[10]+1);
        constexpr float nearClip=14.f;
        // Avoid drawing huge slabs of the city behind the scene. Leave more
        // room for the spawn descent, tall buildings and narrower lenses.
        const float budget=std::max(30.f*s.range*std::sqrt(aim.magnification())+chaseDistance,
                                    1250.f+std::max(0.f,anchor.z));
        const float end=std::min(farClip,budget);
        if(!std::isfinite(farClip)||farClip<32)return false;
        result.eye=anchor;
        result.right=right()*sign;
        result.back=forward()*(-std::cos(pitch))+Vec3{0,0,-std::sin(pitch)};
        result.up=ssc_freecam::cross(result.back,result.right);
        result.seeded=true;
        p[0]=sign*focal;p[5]=-sign*focal*aspect;p[8]=p[9]=0;
        p[10]=-(end+nearClip)/(end-nearClip);
        p[14]=-2*nearClip*end/(end-nearClip);
        return true;
    }
};
// Fixed height relative to the simulation root. The standing meshes are
// nearly 2 units tall and the eye band is around 1.8, at 64 units per mesh unit.
constexpr float eye_height=115.f;
inline Vec3 standing_eye(Vec3 root){return root+Vec3{0,0,eye_height};}
// Only ease a height discontinuity when the new floor supports the feet.
// Keep airborne motion, teleportation and mouse rotation immediate.
struct FootCamera {
    Vec3 position{};
    double last=0;
    bool ready=false;
    float previous_z=0;
    static constexpr float max_offset=4.f,step_limit=36.f;
    Vec3 eye(Vec3 root)const{
        auto lag=position-root;
        if(!ready||std::abs(lag.z)>step_limit+.001f||
           lag.x*lag.x+lag.y*lag.y>max_offset*max_offset+.001f)return standing_eye(root);
        return standing_eye({position.x,position.y,root.z==previous_z?position.z:root.z});
    }
    void step(Vec3 root,double now,bool supported_step=false){
        const auto delta=root-position;
        const double dt=now-last;
        if(!ready||!std::isfinite(dt)||dt<0||dt>80||ssc_freecam::dot(delta,delta)>64.f*64.f){
            position=root;
        }else{
            const float blend=-std::expm1(-float(dt)/16.f);
            position.x+=delta.x*blend;position.y+=delta.y*blend;
            const float rise=std::abs(root.z-previous_z);
            if((rise>0&&(!supported_step||rise>step_limit))||std::abs(delta.z)<.025f)position.z=root.z;
            else position.z=root.z-std::clamp(delta.z*std::exp(-float(dt)/68.f),-step_limit,step_limit);
            const float dx=position.x-root.x,dy=position.y-root.y;
            const float lag2=dx*dx+dy*dy;
            if(lag2>max_offset*max_offset){
                const float k=max_offset/std::sqrt(lag2);
                position.x=root.x+dx*k;position.y=root.y+dy*k;
            }else if(lag2<.000001f){position.x=root.x;position.y=root.y;}
        }
        last=now;previous_z=root.z;ready=std::isfinite(now);
    }
};
inline FootCamera foot;
// The driver keeps the normal controls. Orbit around the car, ease through
// steering changes, and return behind it after a manual look.
struct Chase {
    float yaw=0;
    double last=0,looked=0;
    Vec3 follow{};
    // The sight ray crosses above the roof, then reaches driver height ahead.
    static constexpr float tilt=-6.f*rad;
    static float wrap(float angle){return std::remainder(angle,360.f*rad);}
    static void limit(View& v){v.pitch=std::clamp(v.pitch,-40.f*rad,24.f*rad);}
    void step(View& v,float heading,bool entering,double now,Vec3 root={},bool firing=false){
        float goal=wrap(heading+90.f*rad);
        const auto delta=root-follow;
        if(entering||now<last||now-last>500){
            yaw=goal;looked=0;v={yaw,tilt};follow=root;
        }else{
            float dt=float(now-last);
            // The simulation can repeat the same position across several
            // display frames. Filter only that position, never raw mouse input.
            float distance2=ssc_freecam::dot(delta,delta);
            if(distance2>240.f*240.f)follow=root;
            else {
                follow=follow+delta*(1.f-std::exp(-dt/24.f));
                auto lag=root-follow;
                float lag2=ssc_freecam::dot(lag,lag);
                if(lag2>24.f*24.f)follow=root-lag*(24.f/std::sqrt(lag2));
            }
            float d=wrap(goal-yaw)*(1.f-std::exp(-dt/85.f));
            yaw=wrap(yaw+d);
            // Track the car heading separately so steering cannot drag a
            // manually aimed shot sideways. Resume following on release.
            if(firing)looked=now;
            if(!looked||now-looked>1100){
                float easeBack=1.f-std::exp(-dt/195.f);
                v.yaw=wrap(v.yaw+d);
                v.yaw=wrap(v.yaw+wrap(yaw-v.yaw)*easeBack);
                v.pitch+=(tilt-v.pitch)*easeBack;
            }
            limit(v);
        }
        last=now;
    }
    // Retract immediately at a wall. Ease back only after the path is clear.
    float reach=1;
    double collision_at=0;
    template<class Solid> Vec3 clipped(Vec3 ideal,double now,Solid solid){
        auto start=pivot(),offset=ideal-start;
        float length=std::sqrt(ssc_freecam::dot(offset,offset));
        if(!(length>1&&length<600))return ideal;
        float limit=1;
        for(float d=16;d<length+16;d+=16){
            float t=std::min(d/length,1.f);
            if(solid(start+offset*t)){limit=std::max(0.f,t-36.f/length);break;}
        }
        double elapsed=now-collision_at;
        if(!collision_at||elapsed<0||elapsed>150||limit<reach)reach=limit;
        else reach+=(limit-reach)*(-std::expm1(-float(elapsed)/125.f));
        collision_at=now;
        if(limit==1&&reach>.999f)reach=1;
        return start+offset*reach;
    }
    Vec3 pivot()const{return follow+Vec3{0,0,168.f};}
    Vec3 eye(const View& v,int fov)const{
        float arm=370.f*std::clamp(1.f/std::tan(.5f*rad*fov),.9f,1.32f);
        return pivot()-v.forward()*(arm*std::cos(v.pitch))-Vec3{0,0,arm*std::sin(v.pitch)};
    }
};
inline Chase chase;
inline uintptr_t local_car=0;
inline bool own_vehicle_label(uintptr_t car,bool active,bool riding){
    return active&&riding&&car&&car==local_car;
}
// Cache only the isolated color attachment. Screen placement, scope opacity,
// markers and native HUD still update on every frame.
struct ModelFrame {
    int id=-1,width=0,height=0;
    bool zombie=false;
    float blend=0,lift=0,kick=0,dip=0,seat=0;
    bool same(const ModelFrame& other)const{
        return id==other.id&&width==other.width&&height==other.height&&zombie==other.zombie&&
            blend==other.blend&&lift==other.lift&&kick==other.kick&&dip==other.dip&&seat==other.seat;
    }
};
inline float lower_item(float pitch,float ads){
    return .25f*ease((-pitch/rad-12.f)/40.f)*(1.f-ads);
}
// Native world labels have a fixed world size. Limit their apparent size at
// close distances without magnifying distant labels or moving their anchors.
inline float label_scale(float view_z,float fov){
    if(!std::isfinite(view_z)||!std::isfinite(fov)||fov<60||fov>120||view_z>=0)return 1;
    return std::min(1.f,(-view_z)*std::tan(fov*.5f*rad)/384.f);
}
// SSC world Y grows down. In OpenAL, cross(forward, up) must equal screen right.
inline std::array<float,6> orientation(const View& v){
    auto f=v.forward()*std::cos(v.pitch)+Vec3{0,0,std::sin(v.pitch)};
    auto u=ssc_freecam::cross(v.right(),f);
    return {f.x,f.y,f.z,u.x,u.y,u.z};
}
// Flat compass bearing. Forward is up, right is right, and behind is down.
// Pitch and lens zoom must not change the reported heading of a ground objective.
inline bool bearing(const View& v,float dx,float dy,float& x,float& y){
    const float distance=std::hypot(dx,dy);
    if(!std::isfinite(distance)||distance<.125f||!std::isfinite(v.yaw))return false;
    Vec3 dir{dx/distance,dy/distance,0};
    x=ssc_freecam::dot(dir,v.right());y=-ssc_freecam::dot(dir,v.forward());
    return true;
}
// Rebase a local floating notice on a plane just behind the near clip.
// Preserve native horizontal and vertical scale and animation. In the world's
// inverted-Y projection a negative view Y is above the center of the screen.
inline bool status_plane(float* m,const float* projection,int index,bool reward){
    if(projection[11]!=-1||projection[15]!=0||!std::isfinite(projection[5])||
       std::abs(projection[5])<.1f||std::abs(projection[5])>100)return false;
    float scale[2]{};
    for(int i=0;i<2;i++){
        scale[i]=std::hypot(m[i*4],m[i*4+1],m[i*4+2]);
        if(!std::isfinite(scale[i])||scale[i]<=0||scale[i]>20)return false;
    }
    constexpr float depth=30.f;
    float unit=depth/std::abs(projection[5]);
    std::fill(m,m+16,0.f);
    m[0]=unit*scale[0]/455.f;m[5]=unit*scale[1]/455.f;
    m[10]=unit/455.f;m[15]=1.f;
    float lane=(reward?.43f:.19f)+.073f*std::clamp(index,0,2);
    m[13]=depth*lane/projection[5];m[14]=-depth;
    return true;
}
// Mouse picking is computed before rendering, from SSC's overhead camera.
// Feed the native pick pass an eye ray. SSC still resolves intersections,
// ground height and the item-specific action. No pose or network writes.
inline Vec3 pick_end(const View& v,Vec3 eye,float plane){
    float distance=960.f;
    if(v.pitch<-.001f&&eye.z>plane)
        distance=std::clamp((eye.z-plane)/-std::tan(v.pitch),48.f,distance);
    auto target=eye+v.forward()*distance;
    target.z=eye.z+std::min(0.f,std::tan(v.pitch))*distance;
    target.z=std::max(plane,target.z);
    return target;
}
// Convert the center ray to the same world-point input SSC's local shot
// routine accepts. Use the cursor only for distance, never its XY bearing or
// elevation (both may belong to an older overhead input sample).
inline Vec3 center_target(const View& v,Vec3 eye,Vec3 cursor){
    const auto dir=v.forward()*std::cos(v.pitch)+Vec3{0,0,std::sin(v.pitch)};
    const auto to=cursor-eye;
    float depth=ssc_freecam::dot(to,dir);
    if(!std::isfinite(depth)||depth<=0||std::abs(ssc_freecam::dot(to,v.right()))>std::max(24.f,.1f*depth))
        depth=960.f;
    return eye+dir*std::clamp(depth,96.f,960.f);
}
// Project SSC's local cursor point. This is a point on the world, never a
// prediction of damage or a search for a target.
inline bool cursor_offset(const View& v,Vec3 delta,float width,float height,float fov,float zoom,float& x,float& y){
    auto forward=v.forward();float flat=ssc_freecam::dot(delta,forward);
    float side=ssc_freecam::dot(delta,v.right());
    float depth=flat*std::cos(v.pitch)+delta.z*std::sin(v.pitch);
    float up=delta.z*std::cos(v.pitch)-flat*std::sin(v.pitch);
    if(!(depth>14&&width>0&&height>0&&fov>=60&&fov<=120&&zoom>=1&&zoom<=3))return false;
    float k=width*.5f*zoom/(depth*std::tan(.5f*fov*rad));
    x=k*side;y=-k*up;
    return std::isfinite(x)&&std::isfinite(y)&&std::abs(x)<width*.49f&&std::abs(y)<height*.49f;
}
struct HpLoss {
    int last=0,amount=0,form=-1;
    float maximum=0;
    uint64_t time=0,hit=0;
    void observe(float hp,float cap,int mode,uint64_t now){
        if(!std::isfinite(hp)||!std::isfinite(cap)||hp<=0||cap<=0||hp>100000||cap>100000){*this={};return;}
        int value=int(std::ceil(hp));
        if(!time||now<time||now-time>500||form!=mode||cap!=maximum){amount=0;hit=0;}
        else if(value<last){
            if(!hit||now-hit>300)amount=0;
            amount+=last-value;hit=now;
        }
        form=mode;maximum=cap;time=now;last=value;
    }
    float opacity(uint64_t now)const{
        if(!amount||now<hit||now-hit>=950)return 0;
        return std::min(1.f,(950.f-float(now-hit))/300.f);
    }
};
inline HpLoss loss;
inline Settings settings;
inline View view;
inline uintptr_t actor=0,world=0;
inline bool enabled=false,live=false,vehicle=false,selecting=false;
inline bool local_label(uintptr_t who){return live&&actor&&who==actor;}
inline void clear(){foot={};chase={};local_car=0;walk_latch={};loss={};aim={};feedback.bind(0);enabled=live=vehicle=selecting=false;actor=world=0;view={};}
}
