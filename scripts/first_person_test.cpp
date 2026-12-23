#include "first_person_core.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace ssc_fp;
static bool closeEnough(float a,float b){return std::abs(a-b)<.001f;}
// Replay SSC's accumulating input sampler instead of testing only a single
// pure vector rotation. A simulation tick consumes and clears the four bytes.
static void repeated_poll_test(){
 View view;
 WalkLatch latch;
 Buttons pending{};
 auto poll=[&](Buttons keys,int degrees,bool mirror=false){
    if(latch.matches(17,29,pending))pending=latch.input;
    latch={};
    for(unsigned i=0;i<4;i++)pending[i]|=keys[i];
    auto raw=pending;
    view.yaw=degrees*rad;
    pending=view.walk(raw);
    if(mirror)pending={pending[1],pending[0],pending[3],pending[2]};
    latch.store(17,29,raw,pending);
    return pending;
 };
 const Buttons w={1,0,0,0},a={0,0,1,0},s={0,1,0,0},d={0,0,0,1};
 const Buttons compass[]={w,{1,0,0,1},d,{0,1,0,1},s,{0,1,1,0},a,{1,0,1,0}};
 for(int angle=0;angle<8;angle++)for(int side=0;side<8;side++)for(bool mirrored:{false,true}){
    pending={};
    for(int i=0;i<20;i++){
        auto expected=compass[(angle+side+(mirrored?4:0))%8];
        assert(poll(compass[side],angle*45,mirrored)==expected);
    }
    assert(!latch.matches(19,29,pending)&&!latch.matches(17,30,pending));
    pending={};assert(poll({},0)==Buttons{});
 }
 // A tap stays buffered until consumption. New keys join the raw input.
 assert(poll(w,90)==d);assert(poll({},90)==d);
 assert(poll(a,90)==compass[1]);assert(poll(a,180)==compass[3]);
 pending={};assert(poll({},180)==Buttons{});
 for(int i=0;i<720;i++)assert(poll(w,(i%8)*45)==compass[i%8]);
 pending={};assert(poll({1,1,0,0},270)==Buttons{});
 assert(poll({0,0,1,1},45)==Buttons{});
 assert(poll(w,90)==d);assert(!latch.matches(17,29,a));
 walk_latch=latch;clear();assert(!walk_latch.owner);
}
int main(){
 repeated_poll_test();
 Settings s; View v;
 assert(closeEnough(label_scale(-48,90),.125f)&&closeEnough(label_scale(-384,90),1.f));
 assert(label_scale(-2000,60)==1&&label_scale(0,90)==1&&label_scale(NAN,90)==1);
 assert(closeEnough(label_scale(-96,60),2*label_scale(-48,60)));
 Buttons w{1,0,0,0},a{0,0,1,0},d{0,0,0,1},back{0,1,0,0},still{};
 assert(!s.separate&&s.key==0x74&&s.fov==90);
 assert(v.walk(w)==w&&v.walk(d)==d&&v.walk(a)==a&&v.walk(back)==back);
 v.yaw=90*rad;
 assert(v.walk(w)==d&&v.walk(d)==back&&v.walk(a)==w&&v.walk(back)==a);
 assert(v.walk({1,1,1,1})==still);
 v.yaw=45*rad;assert((v.walk(w)==Buttons{1,0,0,1}));
 assert(v.walk({1,0,1,0})==w);
 v={};s.vertical=200;v.look(100,-100,s);assert(closeEnough(v.yaw,v.pitch));
 s.separate=true;v={};v.look(100,-100,s);assert(closeEnough(v.yaw*2,v.pitch));
 v.look(0,30000,s);assert(closeEnough(v.pitch,-89*rad));v.look(0,-30000,s);assert(closeEnough(v.pitch,89*rad));
 v.look(NAN,10,s);assert(closeEnough(v.pitch,89*rad));
 for(int h=-180;h<=180;h++){
    v.yaw=h*rad;v.pitch=0;
    auto level=v.walk(w);
    for(float degrees:{-89.f,0.f,89.f}){
        v.pitch=degrees*rad;Camera c;Vec3 anchor{32,96,24};
        float p[16]={1,0,0,0,0,-1.77777778f,0,0,0,0,-1.002f,-1,0,0,-2,0};
        assert(v.pose(anchor,c,p,s));assert(v.walk(w)==level);
        assert(closeEnough(p[14]/(p[10]-1),14.f));
        assert(closeEnough(p[0],1)&&closeEnough(p[5],-1.77777778f));
        assert(closeEnough(dot(c.up,c.right),0)&&closeEnough(dot(c.back,c.right),0));
        assert(closeEnough(dot(c.up,c.up),1)&&closeEnough(c.right.z,0));
        assert(closeEnough(c.back.z,-std::sin(v.pitch)));
        auto m=c.matrix();assert(closeEnough(dot(anchor,c.right)+m[12],0));
        assert(closeEnough(dot(anchor,c.up)+m[13],0)&&closeEnough(dot(anchor,c.back)+m[14],0));
        assert(!v.pose({NAN,0,0},c,p,s));p[5]=0;assert(!v.pose(anchor,c,p,s));
    }
 }
 for(int h=-180;h<=180;h+=5)for(float pitch:{-60.f,-30.f,-5.f,0.f,45.f}){
    v.yaw=h*rad;v.pitch=pitch*rad;
    auto ray=v.forward()*std::cos(v.pitch)+Vec3{0,0,std::sin(v.pitch)};
    const Vec3 eye{12000,7300,240};
    for(auto stale:{ray*400,v.right()*600,ray*(-800),Vec3{NAN,0,0},ray*4000,ray*12}){
        auto to=center_target(v,eye,eye+stale)-eye;
        float len=dot(to,ray);
        assert(len>=95.995f&&len<=960.005f);
        assert(std::abs(dot(to,v.right()))<.003f);
        auto err=to-ray*len;
        assert(dot(err,err)<.00003f);
    }
    float dx=0,dy=0;
    for(float zoom:{1.f,1.55f,3.f}){
        assert(cursor_offset(v,ray*520,2560,1440,90,zoom,dx,dy));
        assert(std::abs(dx)<.002f&&std::abs(dy)<.002f);
        assert(cursor_offset(v,ray*520+v.right()*13,2560,1440,90,zoom,dx,dy));
        assert(std::abs(dx-32*zoom)<.003f);
        assert(!cursor_offset(v,ray*(-520),2560,1440,90,zoom,dx,dy));
    }
 }
 for(int pct:{55,75,100,120}){
    Settings d; d.range=pct; Camera c;
    float p[16]={1,0,0,0,0,-1.77777778f,0,0,0,0,-1.0002f,-1,0,0,-2,0};
    assert(v.pose({32,96,24},c,p,d));
    assert(std::abs(p[14]/(p[10]+1)-30.f*pct)<.1f);
 }
 s.range=-10;s.sanitize();assert(s.range==55);s.range=999;s.sanitize();assert(s.range==120);
 s.fov=-8;s.key=0x73;s.size=45;s.gap=-10;s.sanitize();assert(s.fov==60&&s.key==0x74&&s.size==18&&s.gap==0);
 live=true;actor=23;assert(local_label(23)&&!local_label(24));clear();assert(!local_label(23));
 puts("PASS camera basis, FOV, fixed eye, pitch, sensitivity, movement, accumulated WASD, taps, continuous turns, local labels and settings");
}
