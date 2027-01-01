#include "freecam_session_fixture.h"
#include <cassert>
#include <iostream>
#include "first_person_pixels.h"
int main(){
    check_round_pixels();
    using namespace ssc_freecam;
    namespace fp=ssc_fp;
    const auto now=GetTickCount64();
    FreecamSessionFixture f(true,now);
    f.world.resize(0xa6a0); f.actor.resize(0x34e8);
    uintptr_t w=reinterpret_cast<uintptr_t>(f.world.data()), a=reinterpret_cast<uintptr_t>(f.actor.data());
    f.set(f.image,0xdf95d0,w);f.set(f.world,0xa690,a);f.set(f.world,0xa698,a+0x34e8);
    f.set(f.actor,0x78,0);f.set(f.world,0x6ba0,0);f.set(f.actor,0x2c,Vec3{110,75,8});
    state.observe(a,w,100,100,2000,2000,now);player_view::supported=true;
    player_view::toggle();assert(fp::enabled&&player_view::sample(now));
    assert(player_view::anchor.x==110&&player_view::anchor.y==75&&player_view::anchor.z==123);
    {
        fp::live=true;fp::settings.soften=true;
        auto eye=player_view::anchor;
        assert(light_fraction(eye)==0&&light_fraction(eye+Vec3{80,20,-50})==0);
        assert(std::abs(light_fraction(eye+Vec3{192,0,0})-.5f)<.001f);
        assert(light_fraction(eye+Vec3{0,0,250})==1);
        assert(shot_opacity(.75f,true)==0&&shot_opacity(.75f,false)==.75f);
        fp::settings.soften=false;
        assert(light_fraction(eye)==1&&shot_opacity(.75f,true)==.75f);
        fp::settings.soften=true;
        f.image.resize(0xfc4ce8);base=reinterpret_cast<uintptr_t>(f.image.data());
        f.set(f.image,0xfc6d08,.5);
        std::vector<unsigned char> shot(0x200),weapon(0x758);
        auto ptr=reinterpret_cast<uintptr_t>(shot.data());
        f.set(weapon,0x228,2);f.set(shot,0x98,reinterpret_cast<uintptr_t>(weapon.data()));
        f.set(shot,0x78,a);f.set(shot,0xbc,uint8_t(1));f.set(shot,0x54,Vec3{2000,0,0});
        f.set(shot,0x188,eye+Vec3{90,0,0});f.set(shot,0x194,eye+Vec3{110,0,0});
        assert(local_round(ptr,1).radius>0&&local_round(ptr,0).radius==0);
        fp::vehicle=true;assert(light_fraction(eye)==1&&local_round(ptr,1).radius==0);
        fp::vehicle=false;fp::live=false;assert(light_fraction(eye)==1&&local_round(ptr,1).radius==0);
        fp::live=true;f.set(shot,0x78,uintptr_t(0));assert(local_round(ptr,1).radius==0);
        f.set(shot,0x78,a);f.set(shot,0xbc,uint8_t(0));assert(local_round(ptr,1).radius==0);
        f.set(shot,0xbc,uint8_t(1));f.set(weapon,0x228,9);assert(local_round(ptr,1).radius==0);
        fp::live=false;
        std::cout<<"PASS retracted flash, distance fade, native fallback and visible local shot filters\n";
    }
    f.set(f.actor,0x34,40.f);assert(player_view::sample(now));assert(player_view::anchor.z==155);
    f.set(f.actor,0x8a0,3);assert(!player_view::sample(now));f.set(f.actor,0x8a0,0);
    f.set(f.world,0x160,2);assert(player_view::sample(now)&&!singleplayer()&&!permitted());
    f.set(f.world,0x6a39,uint8_t(1));f.set(f.world,0x2d2,uint8_t(0));
    for(int host:{0,1})for(int dedicated:{0,1})for(int mode=0;mode<=8;++mode){
        f.set(f.world,0x6a38,uint8_t(host));f.set(f.world,0x120,uint8_t(dedicated));
        f.set(f.world,0x128,mode);
        assert(player_view::sample(now)==!(host&&dedicated));
        assert(!permitted());
    }
    f.set(f.world,0x120,uint8_t(0));f.set(f.world,0x128,6);f.set(f.world,0x160,1);
    f.set(f.world,0x6ba0,1);assert(!player_view::sample(now));f.set(f.world,0x6ba0,0);
    for(int offset:{0x7dc,0x78}){
        f.set(f.actor,offset,1);assert(!player_view::sample(now));f.set(f.actor,offset,0);
    }
    f.set(f.actor,0x81,uint8_t(0));assert(!player_view::sample(now));f.set(f.actor,0x81,uint8_t(1));
    f.set(f.world,0x121,uint8_t(1));assert(player_view::sample(now)&&!singleplayer());
    fp::foot={};fp::live=true;
    assert(player_view::sample(now,1000));
    f.set(f.actor,0x2c,Vec3{114,75,42});assert(player_view::sample(now,1008));
    const float eased=player_view::anchor.x;
    assert(eased>110&&eased<114&&player_view::pick_eye().x==eased&&player_view::anchor.z==157);
    assert(player_view::sample(now,1016)&&player_view::anchor.x>eased);
    f.set(f.actor,0x2c,Vec3{130,75,42});assert(player_view::sample(now,1020)&&player_view::anchor.x>=126);
    f.set(f.actor,0x2c,Vec3{400,75,42});assert(player_view::sample(now,1024)&&player_view::anchor.x==400);
    f.set(f.actor,0x2c,Vec3{402,75,42});assert(player_view::sample(now,1200)&&player_view::anchor.x==402);
    fp::settings.smooth_walk=false;f.set(f.actor,0x2c,Vec3{110,75,40});
    assert(player_view::sample(now,1201)&&player_view::anchor.x==110&&!fp::foot.ready);
    fp::settings.smooth_walk=true;fp::live=false;
    std::vector<unsigned char> car(0x100);
    f.set(f.actor,0x2b10,reinterpret_cast<uintptr_t>(car.data()));
    assert(player_view::sample(now)&&fp::vehicle);
    assert(player_view::anchor.z>225&&player_view::anchor.x<-220);
    assert(fp::own_vehicle_label(reinterpret_cast<uintptr_t>(car.data()),true,true));
    assert(!fp::own_vehicle_label(a,true,true));
    fp::view.yaw+=.6f;fp::chase.looked=now;
    assert(player_view::sample(now)&&player_view::anchor.y<-100);
    fp::view.yaw-=.6f;
    assert(std::abs(fp::view.forward().x-1)<.001f);
    f.set(car,0x90,90.f);
    for(int i=1;i<=30;++i)assert(player_view::sample(now+i*16));
    // Panning is world-relative. Steering and held fire must not pull off target.
    assert(std::abs(fp::view.forward().x-1)<.001f);
    assert(std::abs(std::abs(fp::chase.yaw)-180*fp::rad)<.01f);
    fp::live=true;
    {
        std::vector<unsigned char> weapon(0x758);
        auto record=reinterpret_cast<uintptr_t>(weapon.data());
        f.set(f.actor,0x12a0,record);f.set(f.actor,0x2928,0);
        f.set(weapon,0x228,2);
        fp::view.pitch=-.12f;
        for(int k=0;k<8;++k){
            fp::view.yaw=45.f*k*fp::rad;
            assert(player_view::sample(now+480,double(now)+480+k*.5,true));
            Vec3 point{},origin{};
            assert(player_view::cursor_point(0,&point,0,0,40)==&point);
            assert(player_view::cursor_origin(0,&origin)==&origin);
            assert(std::abs(origin.z-208)<.001f);
            f.set(f.actor,0x2964,point);
            float target[3]{},px=0,py=0;
            assert(player_view::shot_point(a,record,target));
            auto delta=Vec3{target[0],target[1],target[2]}-player_view::anchor;
            assert(fp::cursor_offset(fp::view,delta,2560,1440,90,1,px,py));
            assert(std::abs(px)<.005f&&std::abs(py)<.005f);
            assert(dot(point-origin,fp::view.forward())>900);
            assert(!player_view::button(1,true));
        }
        fp::selecting=true;assert(!player_view::local_pick());fp::selecting=false;
        f.set(f.actor,0x12a0,uintptr_t(0));
    }
    // Render at twice the simulation rate. Check sub-ms timing, motion
    // between ticks, teleport recovery and pause-free recentering.
    {
        fp::Chase drive{};fp::View pan{};
        drive.step(pan,0,true,1200,{100,200,30});
        drive.step(pan,.5f,false,1200.75,{110,200,30});
        assert(drive.follow.x>100&&drive.follow.x<110&&pan.yaw>90*fp::rad);
        auto last=drive.follow.x;
        drive.step(pan,.5f,false,1207,{110,200,30});
        assert(drive.follow.x>last&&drive.follow.x<110);
        float yaw=pan.yaw;
        for(int j=1;j<=240;++j)drive.step(pan,1.f,false,1207+j*8,{110,200,30},true);
        assert(pan.yaw==yaw);
        drive.step(pan,1.f,false,3140,{1100,200,30});
        assert(drive.follow.x==1100);
        for(int hz:{60,120,240}){
            drive.step(pan,0,true,4000,{100,200,30});
            for(int j=1;j<=hz;++j)
                drive.step(pan,1.f,false,4000+1000.*j/hz,{100,200,30});
            assert(std::abs(pan.yaw-90*fp::rad-1.f)<.00002f);
        }
    }
    std::cout<<"PASS orbit while steering, 8 vehicle bearings, shot projection, held fire, boost and 60/120/240 Hz follow\n";
    fp::Chase c{};fp::View orbit{};
    c.step(orbit,179*fp::rad,true,1000);
    float prior=orbit.yaw;
    c.step(orbit,-179*fp::rad,false,1016);
    assert(std::abs(c.wrap(orbit.yaw-prior))<2.f*fp::rad);
    c.looked=1016;orbit.yaw+=1;orbit.pitch=1;
    for(int t=1032;t<=3512;t+=16)c.step(orbit,-179*fp::rad,false,t);
    assert(std::abs(c.wrap(orbit.yaw-c.yaw))<.001f&&std::abs(orbit.pitch-c.tilt)<.001f);
    mouse_look(155,32);
    auto exit_view=fp::view;
    f.set(f.actor,0x2b10,uintptr_t(0));assert(!player_view::local_pick());
    assert(player_view::sample(now)&&!fp::vehicle);
    assert(!fp::local_car&&fp::view.pitch==exit_view.pitch&&fp::view.yaw==exit_view.yaw&&player_view::anchor.z==155);
    assert(fp::view.walk({1,0,0,0})==exit_view.walk({1,0,0,0}));
    std::cout<<"PASS exit preserves pan direction, pitch and forward movement\n";
    assert(!player_view::sample(now+501));
    fp::live=true;
    {
        std::vector<unsigned char> item(0x758);
        auto record=reinterpret_cast<uintptr_t>(item.data());
        f.set(f.actor,0x12a0,record);f.set(f.actor,0x2928,0);
        f.set(f.actor,0x2964,Vec3{110,-325,155});
        f.set(item,0x228,2);
        float out[3]{};
        fp::view.yaw=0; fp::view.pitch=.14f;
        auto tryShot=[&](){return player_view::shot_point(a,record,out);};
        assert(tryShot()&&out[1]<75&&out[2]>155);
        fp::view.pitch=-.15f;assert(tryShot()&&out[2]<155);
        assert(!player_view::shot_point(a+1,record,out));
        fp::selecting=true;assert(!tryShot());fp::selecting=false;
        fp::vehicle=true;assert(!tryShot());fp::vehicle=false;
        f.set(item,0x4b4,1.f);assert(!tryShot());f.set(item,0x4b4,0.f);
        f.set(item,0x228,1);assert(!tryShot());f.set(item,0x228,2);
        f.set(f.actor,0x8a4,1);assert(!tryShot());f.set(f.actor,0x8a4,0);
        f.set(f.world,0x120,uint8_t(1));assert(!tryShot());f.set(f.world,0x120,uint8_t(0));
        f.set(f.world,0x160,2);assert(tryShot());f.set(f.actor,0x8a0,3);assert(!tryShot());f.set(f.actor,0x8a0,0);f.set(f.world,0x160,1);
        f.set(f.actor,0x12a0,uintptr_t(0));
    }
    assert(player_view::pick_eye().z==155);
    std::vector<unsigned char> inventory(3*0x758);
    uintptr_t start=reinterpret_cast<uintptr_t>(inventory.data());
    f.set(f.actor,0x12a0,start);f.set(f.actor,0x12a8,start+inventory.size());
    f.set(f.actor,0x2928,1);f.set(inventory,0x758+0x21c,4);
    f.set(inventory,0x758+0x288,6);f.set(inventory,0x758+0x500,12);
    auto held=[&](){return fp::held_item(a,[](uintptr_t p,auto& v){return ssc_freecam::read(p,v);});};
    assert(held().record==start+0x758&&!held().zombie);
    {
        for(int hz:{60,120,240}){
            fp::FootCamera foot{};
            foot.step({0,0,0},1000);
            double dt=1000./hz;
            float prev=0;
            for(int j=1;j<=hz;j++){
                float target=j<=hz/2?16:0;
                foot.step({j*.2f,0,target},1000+j*dt,true);
                float z=foot.position.z;
                assert(z>=0&&z<=16&&std::abs(z-prev)<4);
                assert(j<=hz/2?z>=prev:z<=prev);
                if(j==hz/2)assert(z>15.9f);
                prev=z;
            }
            assert(prev<.1f);
            foot.step({0,0,12},2000+dt,false);assert(foot.position.z==12);
            foot.step({0,0,60},2000+2*dt,true);assert(foot.position.z==60);
            fp::Chase chase{};
            auto desired=chase.pivot()+Vec3{370,0,0};
            Vec3 retracted=chase.clipped(desired,1000,[](Vec3 p){return p.x>=176;});
            assert(retracted.x>100&&retracted.x<=140);
            for(int j=1;j<=hz;++j){
                auto next=chase.clipped(desired,1000+j*dt,[](Vec3){return false;});
                assert(next.x>=retracted.x&&next.x<=370&&next.x-retracted.x<32);
                retracted=next;
            }
            assert(retracted.x>369);
        }
        std::cout<<"PASS 60/120/240 Hz stairs up/down, jump, drop, wall recovery\n";
    }
    {
        // Inventory before the visual observer updates, including a missing speed rule.
        fp::aim.item=4;fp::magazine={};
        auto saved=fp::view;
        const auto priorSeen=state.seen;state.seen=GetTickCount64();
        f.set(f.image,0xfc1da8,640.f);
        f.set(inventory,0x758+0x44c,29.f);f.set(inventory,0x758+0x4b4,1.f);
        f.set(f.actor,0x297c,Vec3{110,75,130});
        for(int id:{1,2,22}){
            f.set(inventory,0x758+0x21c,id);
            float prev=0;
            for(float angle:{-55.f,-20.f,0.f,10.f,22.f,39.f}){
                fp::view={90*fp::rad,angle*fp::rad};
                auto aim=player_view::toss();
                assert(aim.valid&&aim.point.x>prev+30&&aim.fraction>0&&aim.fraction<=1);
                Vec3 hit{},origin{};
                player_view::cursor_point(0,&hit,0,0,40);
                player_view::cursor_origin(0,&origin);
                assert(hit.x==aim.point.x&&std::abs(hit.x-origin.x)<1&&origin.z>hit.z);
                prev=hit.x;
            }
            fp::view.pitch=80*fp::rad;assert(player_view::toss().point.x<prev-300);
            fp::view={-90*fp::rad,40*fp::rad};auto edge=player_view::toss();
            assert(edge.valid&&edge.point.x>=.99f&&edge.point.x<2&&edge.fraction<.1f);
        }
        f.set(inventory,0x758+0x21c,4);assert(!player_view::toss().valid);
        fp::view=saved;state.seen=priorSeen;
        std::cout<<"PASS throwable switch, ground/sky pitches, pick, edge and missing rule\n";
    }

    f.set(f.actor,0x8a4,1);
    assert(held().zombie&&held().id==4&&held().loaded==6&&held().capacity==12);
    f.set(f.actor,0x865,uint8_t(1));assert(!held().record);f.set(f.actor,0x865,uint8_t(0));
    f.set(f.actor,0x2928,3);assert(!held().record);
    f.set(f.actor,0x2928,1);f.set(f.actor,0x12a8,start+1);assert(!held().record);
    f.set(f.actor,0x8a4,0);f.set(f.actor,0x12a0,uintptr_t(0));
    auto flat=[](float,float){return std::optional<capture::Surface>(capture::Surface{});};
    auto land=[&](float degrees){return fp::landing({0,degrees*fp::rad},{0,0,90},0,928,800,flat);};
    assert(land(-50).valid&&land(0).valid&&land(89).valid);
    assert(-land(40).point.y>-land(20).point.y&&-land(40).point.y>-land(75).point.y);
    for(int i=0;i<=89;i++){
        float pitch=i*fp::rad;
        float d=fp::throw_distance(pitch,928,800,90);
        float t=d/(928*std::cos(pitch));
        assert(std::abs(90+928*std::sin(pitch)*t-400*t*t)<.01f);
        assert(land(float(i)).valid&&-land(float(i)).point.y<=.981f*std::sqrt(1076.48f*(1076.48f+180)));
    }
    assert(fp::throw_distance(.4f,0,800,90)==0&&fp::throw_distance(.4f,900,NAN,90)==0);
    assert(fp::charges(1,2,5,1,2,.4f).slots==3&&fp::charges(1,2,5,1,2,.4f).ready==2);
    assert(fp::charges(3,2,5,1,-1,.5f).ready==0&&!fp::charges(1,1,5,1,NAN,0).slots);
    std::cout<<"PASS ballistic distances, max range, dash count, vehicle orbit and return"<<std::endl;
    auto pos=listening_position(1,2,3);
    assert(pos.x==110&&pos.y==75&&pos.z==155);
    for(int yaw=-180;yaw<=180;yaw+=5)for(int pitch:{-89,-60,0,60,89}){
        fp::view.yaw=yaw*fp::rad;fp::view.pitch=pitch*fp::rad;
        auto ori=fp::orientation(fp::view);
        Vec3 front{ori[0],ori[1],ori[2]},up{ori[3],ori[4],ori[5]};
        assert(std::abs(dot(front,up))<.001f);
        assert(dot(cross(front,up),fp::view.right())>.999f);
    }
    static float fake[6]{0,0,-1,0,1,0};
    ear.current=[]()->void*{return fake;};
    ear.get=[](int prop,float* o){assert(prop==0x100f);std::copy(fake,fake+6,o);};
    ear.set=[](int prop,const float* o){assert(prop==0x100f);std::copy(o,o+6,fake);};
    ear.sync(true);assert(ear.saved&&fake[2]>.99f);
    fp::aim.item=4;
    assert(!player_view::button(1,false)&&!player_view::button(2,true));
    assert(player_view::button(1,true)&&fp::aim.held);
    auto look=fp::view.yaw;fp::aim.phase=1;
    player_view::skill_cursor();
    assert(fp::live&&fp::enabled&&fp::selecting&&!fp::aim.held&&fp::aim.phase==0);
    mouse_look(350,120);assert(fp::view.yaw==look);
    assert(player_view::button(1,false)&&!player_view::button(1,true));
    assert(!ssc_creator::freecam_hide);
    fp::selecting=false;assert(player_view::button(1,true));
    player_view::pause();assert(!fp::aim.held&&fp::enabled&&!fp::live);
    assert(!ear.saved&&fake[2]==-1&&fake[4]==1);
    assert(player_view::button(1,false));
    assert(listening_position(1,2,3).z==3);
    for(int id:{1,2,22}){
        fp::live=true;fp::aim.item=id;
        assert(player_view::button(1,true)&&!fp::live&&player_view::ground_aim);
        assert(player_view::button(1,false)&&!player_view::ground_aim);
    }
    fp::live=true;fp::settings.ads=2;fp::aim.item=10;
    assert(!player_view::button(1,true)&&player_view::button(2,true));
    assert(player_view::button(2,false)&&!fp::aim.held);
    fp::settings.ads=0;assert(!player_view::button(1,true));
    fp::settings.ads=1;fp::vehicle=true;assert(!player_view::button(1,true));
    fp::vehicle=false;fp::aim.item=-1;assert(!player_view::button(1,true));
    fp::live=true;suspend_focus();assert(!fp::live&&!ssc_creator::freecam_hide);
    player_view::end();assert(!fp::enabled&&!fp::actor);
    std::cout<<"PASS player anchor, jump, online and co-op play, spectator rejection, bounded walk smoothing, actor identity, driving, stale state focus loss, ADS routing, throwing, listener pan and restore\n";
}
