#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <iterator>

namespace ssc_cup_observer::player_hud {
struct Mission {
    int id, status, progress, target, seconds_left;
};
struct Draft {
    int points=0;
    std::array<int,3> offers{};
    unsigned count=0;
};
inline constexpr const char* mission_names[]={
    "Kill Any NPC","Kill Targets","Kill Gangsters","Earn Cash","Get 3x NPC Kills Quickly",
    "Destroy Cop Cars","Kill Targets","Kill Targets","Kills While Above Required HP",
    "Police Grenade Kills","Kill Police","Use Jump Pads","Kills Without Bullets",
    "Destroy Crates","Collect Heart Pieces","NPC Kills From a Car","Kill Zombies",
    "Kill Vendors","Kill Frenzy","Place Chemicals","Kill Any NPC","Kill Police",
    "Use Jump Pads","Destroy Crates","Destroy Cop Cars"
};

template<class Read> std::optional<Mission> mission(uintptr_t base,uintptr_t actor,Read read) {
    const uintptr_t record=actor+0x1458;
    Mission result{};
    unsigned char hidden=0,transition=0;
    float seconds=0,notice_age=0,notice_duration=0;
    int expiry_display_window=0;
    // The stock mission panel copies these scalar fields from the local actor.
    if(!actor||!read(actor+0x864,hidden)||hidden||!read(actor+0x865,transition)||transition||
       !read(record,result.id)||result.id<0||result.id>=int(std::size(mission_names))||
       !read(record+0x54,result.status)||result.status<0||result.status>2||
       !read(record+0x4c,result.progress)||result.progress<0||result.progress>100000000||
       !read(record+0x50,result.target)||result.target<1||result.target>100000000||
       !read(record+0x48,seconds)||!std::isfinite(seconds)||seconds<0||seconds>3600) return {};
    if(result.status==0) {
        // The normal multiplayer panel stays hidden until the mission is revealed.
        float delay=0;
        if(!read(record+0x20,expiry_display_window)||expiry_display_window<=0||
           !read(base+0xfbdb80,delay)||!std::isfinite(delay)||delay<0||
           seconds>expiry_display_window-delay) return {};
    } else {
        int duration=0;
        if(!read(record+0x44,notice_age)||!std::isfinite(notice_age)||notice_age<0||
           !read(base+0xfbdbc0,duration)||duration<=0) return {};
        notice_duration=float(duration);
        if(notice_age>=notice_duration) return {};
    }
    result.seconds_left=int(seconds);
    return result;
}

template<class Read> std::optional<Draft> draft(uintptr_t base,uintptr_t actor,Read read) {
    const uintptr_t profile=base+0xe0de98;
    int player_class=-1, profile_class=-2, maximum=0;
    float opacity=0;
    uintptr_t first=0,last=0,capacity=0;
    Draft result;
    // Match the normal local card path. Do not read previous or queued offers.
    if(!actor||!read(base+0xfbb78c,opacity)||!std::isfinite(opacity)||opacity<=0||
       !read(actor+0x1240,result.points)||result.points<1||result.points>1000||
       !read(actor+0x350,player_class)||player_class<0||player_class>=512||
       !read(profile+0x2b0,profile_class)||profile_class!=player_class||
       !read(actor+0x12ec,maximum)||maximum<0||maximum>54||
       !read(profile+0x4b8,first)||!read(profile+0x4c0,last)||!read(profile+0x4c8,capacity)||
       !first||last<first||capacity<last||(last-first)%12||(last-first)/12>3) return {};
    if(maximum>0) {
        uintptr_t owned_first=0,owned_last=0;
        if(!read(actor+0x10b8,owned_first)||!read(actor+0x10c0,owned_last)||
           owned_last<owned_first||(!owned_first&&owned_last)||(owned_last-owned_first)%0x240||
           (owned_last-owned_first)/0x240>=uintptr_t(maximum)) return {};
    }
    for(auto address=first;address!=last;address+=12) {
        int id=-1;
        if(!read(address,id)||id< -1||id>=54) return {};
        if(id<0) continue;
        for(unsigned i=0;i<result.count;++i)
            if(result.offers[i]==id) return {};
        result.offers[result.count++]=id;
    }
    uintptr_t checked_first=0,checked_last=0;
    int points=0;
    if(!result.count||!read(profile+0x4b8,checked_first)||!read(profile+0x4c0,checked_last)||
       checked_first!=first||checked_last!=last||!read(actor+0x1240,points)||points!=result.points) return {};
    return result;
}
}
