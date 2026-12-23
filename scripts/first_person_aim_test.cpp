#include "first_person_core.h"
#include <cassert>
#include <cstdio>
using namespace ssc_fp;
int main(){
    for(int i=-1;i<26;i++){
        Aim a;a.step(i,100,0,8,9);
        if(!sighted(i)){assert(a.item==(throwable(i)?i:-1)&&a.magnification()==1);continue;}
        a.held=true;a.step(i,sniper(i)?222:195,0,8,9);assert(std::abs(a.blend()-.5f)<.004f);
        a.step(i,sniper(i)?345:290,0,8,9);assert(a.speed()<.66f&&a.magnification()==(sniper(i)?3.f:1.55f));
        assert(a.scope()==(sniper(i)?1.f:0.f));
        float rest=a.extra;
        a.step(i,371,357,9,10);assert(a.extra>rest&&a.kick(371)>0);
        a.step(i,390,357,10,11);assert(a.burst==1);
        a.step(i,405,400,10,11);assert(a.burst==2);
        a.held=false;a.step(i,560,400,10,11);assert(a.phase==0);
        for(int j=0;j<150;j++)a.step(i,576+16*j,400,10,11);
        assert(a.extra<=profiles[i].base*1.1f+.01f&&a.kick(2800)==0);
        a.step(i,5000,400,10,11);assert(!a.held&&!a.extra);
        a.held=true;a.step(1,5020,0,10,11);assert(!a.held&&a.item==1);
    }
    for(int i=-1;i<=25;i++){
        assert(sniper(i)==(i>=19&&i<=21));
        for(float duration:{.25f,1.f,1.2f,1.5f,1.7f,2.f,2.2f}){
            Aim a;a.step(i,100,0,8,9);a.held=true;a.step(i,350,0,8,9);
            for(int n=0;n<=100;n++){
                auto state=reloading(i,1,duration*(1-n/100.f),duration);
                assert(state.active==(sighted(i)&&n<100));
                assert(state.dip()>=0&&state.dip()<=1&&state.seat()>=0&&state.seat()<=1);
                if(n==0||n==100)assert(state.dip()==0);
                a.step(i,350+n*10,0,8,9,state);
                if(n==50&&sighted(i))assert(state.dip()==1&&a.scope()==0&&a.magnification()==1);
            }
            if(sighted(i)){
                a.step(i,1650,0,8,9);assert(a.phase==1);
                a.step(i,1700,0,8,9,reloading(i,1,.6f,1.f));
                a.step(i,1750,0,8,9);assert(!a.reload.active);
                a.step(i,1770,0,8,9,reloading(i,1,.6f,1.f));
                a.step(i,1800,0,8,9,reloading(i,1,.55f,1.f));
                a.step(i==4?5:4,1820,0,8,9);assert(!a.held&&!a.reload.active&&!a.scope());
            }
        }
    }
    assert(!reloading(4,0,.5f,1).active&&!reloading(4,2,.5f,1).active);
    assert(!reloading(4,1,NAN,1).active&&!reloading(4,1,1,0).active&&!reloading(4,1,3,1).active);
    assert(throwable(1)&&throwable(2)&&throwable(22)&&!throwable(0));
    for(int angle=-360;angle<=360;angle++){
        View v;v.yaw=angle*rad;v.pitch=89*rad;
        for(auto p:{v.forward(),v.right(),v.forward()*-1,v.right()*-1}){
            float x=0,y=0;assert(bearing(v,p.x*2000,p.y*2000,x,y));
            assert(std::abs(x-ssc_freecam::dot(v.right(),p))<.001f);
            assert(std::abs(y+ssc_freecam::dot(v.forward(),p))<.001f);
        }
    }
    float x=0,y=0;assert(!bearing({},0,0,x,y)&&!bearing({},NAN,0,x,y));
    for(int deg=-180;deg<=180;++deg)for(float pitch:{-89.f,-45.f,0.f,25.f,89.f}){
        View v;v.yaw=deg*rad;v.pitch=pitch*rad;
        Vec3 eye{2400,1300,64};
        for(auto keys:{Buttons{},Buttons{1,0,0,0},Buttons{0,0,1,0},Buttons{0,0,0,1}}){
            v.walk(keys);
            auto delta=pick_end(v,eye,0)-eye;
            assert(std::abs(ssc_freecam::dot(delta,v.right()))<.001f);
            assert(ssc_freecam::dot(delta,v.forward())>47.9f&&delta.z>=-64&&delta.z<=0);
        }
    }
    // Targeted skills use the same ground-plane request as the game's cursor.
    // A ledge changes the distance. A steep angle clamps away from the player.
    for(float base:{0.f,512.f,2048.f})for(float height:{32.f,64.f,160.f}){
        Vec3 eye{2480,1640,base+height};
        for(int deg=0;deg<360;deg+=15){
            View v;v.yaw=deg*rad;
            float last=961;
            for(float pitch:{89.f,0.f,-.01f,-15.f,-30.f,-45.f,-85.f,-89.f}){
                v.pitch=pitch*rad;
                auto p=pick_end(v,eye,base);auto d=p-eye;
                float f=ssc_freecam::dot(d,v.forward());
                assert(std::isfinite(f)&&f<=last+.002f&&f>=47.998f&&f<=960.002f);
                assert(std::abs(ssc_freecam::dot(d,v.right()))<.002f);
                assert(p.z>=base-.002f&&p.z<=eye.z+.002f);
                if(pitch>=0)assert(std::abs(f-960)<.002f&&p.z==eye.z);
                if(pitch==-45)assert(std::abs(f-std::max(height,48.f))<.002f);
                if(pitch<=-85)assert(std::abs(f-48.f)<.002f&&std::abs(p.z-base)<.002f);
                last=f;
            }
        }
    }
    HpLoss loss;
    loss.observe(120,120,0,10);assert(!loss.opacity(10));
    loss.observe(117.8f,120,0,90);assert(loss.amount==2);
    loss.observe(114,120,0,330);assert(loss.amount==6&&loss.opacity(600)==1);
    loss.observe(80,120,0,700);assert(loss.amount==34&&loss.opacity(1500)<1&&!loss.opacity(1650));
    loss.observe(65,120,1,730);assert(!loss.amount);
    loss.observe(60,100,1,780);assert(!loss.amount);
    loss.observe(50,100,1,1600);assert(!loss.amount);
    loss.observe(NAN,100,1,1650);assert(!loss.opacity(1650));
    for(float focal:{-1.778f,-2.75f}){
        float p[16]{};p[5]=focal;p[11]=-1;
        for(int row=0;row<3;++row)for(bool reward:{false,true}){
            float m[16]{};m[0]=m[5]=1;
            assert(status_plane(m,p,row,reward));
            assert(std::abs(m[13]*p[5]/-m[14]-(reward?.43f:.19f)-row*.073f)<.0001f);
        }
        float invalid[16]{};assert(!status_plane(invalid,p,0,false));
    }
    puts("PASS 1728 ground placement samples, scope, reload, cancellation, recovery, cursor headings, status placement, HP loss, bearings at 721 headings,  25 item profiles, transition timing, movement, shot decay, stale state and swaps");
}
