#pragma once
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace ssc_fp {
// Local presentation only. These timestamps never enter recording, stats or game state.
struct Feedback {
    std::atomic<uintptr_t> owner{0};
    std::atomic<uint64_t> shot{0}, impact{0};
    void bind(uintptr_t who) {
        if(owner.load(std::memory_order_relaxed)==who)return;
        owner.store(0);
        shot.store(0);impact.store(0);
        owner.store(who);
    }
    bool accepts(uintptr_t who) const {return who&&who==owner.load(std::memory_order_relaxed);}
    void fire(uintptr_t who,int count,int category,uint64_t now) {
        if(accepts(who)&&count>0&&count<=10000&&category>=2&&category<=7)shot.store(now);
    }
    void hit(uintptr_t who,uintptr_t other,int kind,float damage,uint64_t now){
        if(accepts(who)&&other&&who!=other&&kind>=0&&kind<=3&&damage>0&&damage<=1000000)impact.store(now);
    }
    static float tail(uint64_t now,uint64_t stamp,unsigned duration){
        if(!stamp||now<stamp||now-stamp>=duration)return 0;
        return 1.f-float(now-stamp)/duration;
    }
    float kick(uint64_t now)const{
        uint64_t start=shot.load();
        float t=tail(now,start,145);
        return t*t*std::min(1.f,float(now>=start?now-start:0)/14.f);
    }
    float marker(uint64_t now)const{return std::min(1.f,1.48f*tail(now,impact.load(),165));}
};
inline Feedback feedback;

// Some local modes consume ammunition without visiting the multiplayer spawn callback.
// Track a single uninterrupted active magazine. A refill or inventory change only reseeds.
struct Magazine {
    uintptr_t player=0,slot=0;
    int item=-1,loaded=-1,capacity=-1;
    uint64_t seen=0;
    bool observe(uintptr_t who,uintptr_t record,int id,int rounds,int limit,uint64_t now){
        if(!who||!record||id<0||rounds<0||rounds>limit||limit<=0||limit>10000){*this={};return false;}
        bool spent=player==who&&slot==record&&item==id&&capacity==limit&&
            now>=seen&&now-seen<=250&&loaded>rounds;
        *this={who,record,id,rounds,limit,now};return spent;
    }
};
inline Magazine magazine;

}
