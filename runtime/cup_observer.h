#pragma once
#include "holiday.h"
#include <winhttp.h>
#include <mutex>
#include <memory>
#include <optional>
#include <fstream>
#include <limits>
#include <vector>
#include "auto_messages_source.h"
#include "cup_observer_hud_gate.h"
#include "cup_observer_native_hud.h"
#include "cup_observer_pool_draw.h"
#include "cup_observer_perspective.h"
#include "recorder_source.h"
#include "cup_observer_player_hud.h"
#include "cup_observer_combat_hud.h"

namespace ssc_cup_observer {
using Json = nlohmann::json;

inline bool mission_layout=false,draft_layout=false,ammo_layout=false,wanted_layout=false,hearts_layout=false;
inline void initialize_player_hud(uintptr_t base) {
    auto exact=[base](uintptr_t rva,size_t size,uint64_t expected) {
        std::vector<unsigned char> bytes(size);
        if(!ssc_names::read_bytes(base+rva,bytes.data(),bytes.size())) return false;
        uint64_t hash=14695981039346656037ULL;
        for(auto byte:bytes) hash=(hash^byte)*1099511628211ULL;
        return hash==expected;
    };
    mission_layout=exact(0x41a820,0x1ea8,0x088ea1df236afd73ULL)&&
                   exact(0x1dca90,0x29,0x7dd17d1fe329b7b6ULL)&&
                   exact(0x1e2d90,0xca,0x0a725735aefaea78ULL)&&
                   exact(0x3aea10,0x56c,0x64ffb6c447aef013ULL);
    draft_layout=exact(0x3e2cc0,0x3960,0xe8830a31f03f1be1ULL)&&
                 exact(0x40ee60,0x315e,0x55a7d38f005e93adULL);
    ammo_layout=exact(0x41e3b0,0x2bd2,0xff8fe7c68ff9ad6cULL);
    wanted_layout=exact(0x41d970,0xa40,0x6daa6892cafda3c6ULL)&&
                  exact(0x42db1b,0x5,0x60dcec1c8f3f1a56ULL);
    hearts_layout=exact(0x421220,0x69dd,0x26de7d28b77196fbULL)&&
                  exact(0x3bcced,0x5,0xbb2e39d81d2a329cULL);
}

struct Config {
    bool ready=false, participant=false;
    std::string match, token;
    int class_level=0;
    bool allow_rehearsal=false;
    std::optional<int> world;
};
inline bool identifier(const std::string& value, size_t low, size_t high) {
    return value.size()>=low && value.size()<=high &&
        value.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")==std::string::npos;
}
inline Config read_config(const std::filesystem::path& file) {
    try {
        std::error_code error;
        const auto bytes=std::filesystem::file_size(file,error);
        if(error || bytes>4096) return {};
        std::ifstream input(file,std::ios::binary);
        std::string raw(size_t(bytes),'\0');
        if(!input.read(raw.data(),std::streamsize(bytes))) return {};
        const auto j=Json::parse(raw);
        Config c;
        c.match=j.value("match",std::string{});
        c.token=j.value("token",std::string{});
        c.class_level=j.value("class_level",0);
        c.allow_rehearsal=j.value("allow_rehearsal",false);
        const auto role=j.value("role",std::string{});
        c.participant=role=="participant";
        c.ready=(c.participant||role=="commentator")&&identifier(c.match,1,48)&&identifier(c.token,32,96)
            &&c.class_level>=0&&c.class_level<=10000;
#ifdef SSC_CUP_PARTICIPANT_ONLY
        c.ready=c.ready&&c.participant;
#endif
        return c;
    } catch(...) {return {};}
}
struct Response { DWORD status=0; Json body; bool extended_hud=false,combat_hud=false; };
struct HttpHandle {
    HINTERNET value=nullptr;
    explicit HttpHandle(HINTERNET handle):value(handle){}
    ~HttpHandle(){if(value) WinHttpCloseHandle(value);}
    HttpHandle(const HttpHandle&)=delete;
    HttpHandle& operator=(const HttpHandle&)=delete;
};
inline Response exchange(const Config& c, const wchar_t* route, bool get, const Json& body={},bool read_reply=false) {
    HttpHandle session(WinHttpOpen(L"SSC-Cup-Preview/1",WINHTTP_ACCESS_TYPE_NO_PROXY,
        WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0));
    if(!session.value) return {};
    WinHttpSetTimeouts(session.value,1000,1000,1000,1000);
    HttpHandle connection(WinHttpConnect(session.value,L"api.epiano7.dev",INTERNET_DEFAULT_HTTPS_PORT,0));
    if(!connection.value) return {};
    const std::wstring path=std::wstring(L"/v1/cup-preview")+route;
    HttpHandle request(WinHttpOpenRequest(connection.value,get?L"GET":L"POST",path.c_str(),nullptr,
        WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE));
    if(!request.value) return {};
    DWORD disabled=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES;
    if(!WinHttpSetOption(request.value,WINHTTP_OPTION_DISABLE_FEATURE,&disabled,sizeof disabled)) return {};
    std::wstring headers=L"Content-Type: application/json\r\nAuthorization: Bearer ";
    headers.append(c.token.begin(),c.token.end());
    headers+=L"\r\nX-Cup-Lane: preview\r\nX-Cup-Match: ";
    headers.append(c.match.begin(),c.match.end());
    if(c.world)headers+=L"\r\nX-Cup-World: "+std::to_wstring(*c.world);
    headers+=L"\r\n";
    auto payload=get?std::string{}:body.dump();
    const DWORD size=DWORD(payload.size());
    if(!WinHttpSendRequest(request.value,headers.c_str(),DWORD(-1),size?payload.data():nullptr,size,size,0)
        ||!WinHttpReceiveResponse(request.value,nullptr)) return {};
    Response response;
    DWORD length=sizeof response.status;
    if(!WinHttpQueryHeaders(request.value,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,&response.status,&length,WINHTTP_NO_HEADER_INDEX)) return {};
    auto supported=[&](const wchar_t* header) {
        wchar_t version[4]{};
        DWORD size=sizeof version;
        return response.status==200&&WinHttpQueryHeaders(request.value,WINHTTP_QUERY_CUSTOM,
            header,version,&size,WINHTTP_NO_HEADER_INDEX)&&std::wstring_view(version)==L"1";
    };
    response.extended_hud=supported(L"X-Cup-Hud-Version");
    response.combat_hud=supported(L"X-Cup-Combat-Hud-Version");
    if((!get&&!read_reply)||response.status!=200) return response;
    std::string raw;
    for(;;) {
        char chunk[4096];
        DWORD copied=0;
        if(!WinHttpReadData(request.value,chunk,sizeof chunk,&copied)) return {};
        if(!copied) break;
        if(raw.size()+copied>256*1024) return {};
        raw.append(chunk,copied);
    }
    response.body=Json::parse(raw,nullptr,false);
    return response;
}
enum class Action {publish,touch,read,withdraw,access,join};
struct Job { Config config; Action action; Json payload; unsigned generation; };
struct Reply { Job job; Response response; };
struct Worker {
    std::mutex guard;
    bool busy=false;
    std::optional<Reply> reply;
};
inline Worker& worker(){static auto* result=new Worker;return *result;}
inline DWORD WINAPI work(void* opaque) {
    std::unique_ptr<Job> job(static_cast<Job*>(opaque));
    Response response;
    try {
        switch(job->action) {
        case Action::publish: response=exchange(job->config,L"/v1/snapshot",false,job->payload);break;
        case Action::touch: response=exchange(job->config,L"/v1/touch",false);break;
        case Action::read: response=exchange(job->config,L"/v1/roster",true);break;
        case Action::withdraw: response=exchange(job->config,L"/v1/withdraw",false);break;
        case Action::access: response=exchange(job->config,L"/v1/access",true);break;
        case Action::join: response=exchange(job->config,L"/v1/join",false,job->payload,true);break;
        }
    } catch(...) {}
    auto& w=worker();
    std::lock_guard<std::mutex> lock(w.guard);
    w.reply=Reply{std::move(*job),std::move(response)};
    w.busy=false;
    return 0;
}
inline bool enqueue(Job job){
    auto& w=worker();
    std::lock_guard<std::mutex> lock(w.guard);
    if(w.busy||w.reply) return false;
    auto next=std::make_unique<Job>(std::move(job));
    if(!QueueUserWorkItem(work,next.get(),WT_EXECUTEDEFAULT)) return false;
    next.release();
    w.busy=true;
    return true;
}
inline std::optional<Reply> take_reply() {
    auto& w=worker();
    std::lock_guard<std::mutex> lock(w.guard);
    auto reply=std::move(w.reply);
    w.reply.reset();
    return reply;
}
inline bool share_requested=false,better_spectating=false,commentator_enabled=false;
inline bool test_override=false,low_hp_tint=false,live=false,request_access=false;
inline const wchar_t* status=L"HUD sharing is off";
enum class AccessState {locked, verifying, verified, rejected};
inline AccessState access_state=AccessState::locked;
inline uint64_t authorized_until=0,next_access=0;
inline Config publisher;
inline int stream_mode=0;
inline std::optional<int> stream_world;
inline bool access_active(uint64_t now=GetTickCount64()) {
    return access_state==AccessState::verified&&now<authorized_until;
}
inline uint64_t last_step=0,last_touch=0,next_poll=0,next_config=0;
inline unsigned generation=0;
inline Config current, last_publisher;
inline Json sent, visible;
inline bool pending_withdraw=false;
inline int live_round=0;
inline uintptr_t sampled_base=0, sampled_world=0;
inline uint64_t fresh_until=0;
inline bool server_extended_hud=false,server_combat_hud=false;
inline uintptr_t eligible_native_world=0;
inline int watched_slot=-1;
inline std::string watched_alias;

// Exact 27635345 spans cover the followed-slot banner, the alias table
// consumer, pool XP HUD and drain update, and the health/shield codec.
inline bool perspective_supported(uintptr_t base) {
    static uintptr_t checked=0;
    static bool valid=false;
    if(checked==base) return valid;
    checked=base;
    valid=false;
    struct Span {uint32_t address, size; uint64_t hash;};
    constexpr Span spans[]={
        {0x422519,76,0xba5cd5299542ca06ULL},
        {0x4225f4,36,0xe61283e4860328edULL},
        {0x40fe9a,37,0x22323456944a3822ULL},
        {0x2bbad5,36,0xbce9def749f6ec05ULL},
        {0x7e2de8,126,0x21c1d2ce876d18efULL},
        {0x7e2eb0,127,0x2a9e7bac79149631ULL},
        {0x7e2f28,97,0x3314f96bb7de22dcULL},
        {0x8cfcc2,107,0x99ab589bd6e958eeULL},
        {0x8cfd2d,140,0xeae78bfa5d2e2537ULL},
        {0x8d0708,49,0x7280e305d4b5135eULL}
    };
    for(const auto& span:spans) {
        unsigned char bytes[140]{};
        if(!ssc_names::read_bytes(base+span.address,bytes,span.size)) return false;
        uint64_t hash=14695981039346656037ULL;
        for(uint32_t i=0;i<span.size;++i) hash=(hash^bytes[i])*1099511628211ULL;
        if(hash!=span.hash) return false;
    }
    valid=true;
    return valid;
}
inline std::string public_alias(uintptr_t base, uintptr_t world, uintptr_t actor,
                                int expected_slot, bool cup) {
    using ssc_names::read;
    int kind=-1, slot=-1;
    unsigned char active=0, anonymous=2;
    if(!read(actor+0x78,slot)||slot!=expected_slot||slot<0||slot>=2048||
        !read(actor+0x7dc,kind)||kind!=0||!read(actor+0x81,active)||active!=1||
        !read(actor+0x209,anonymous)||anonymous>1) return {};
    if(!cup&&!anonymous) return ssc_rpc::native_string(actor+0x798);

    // Select the generated public alias without reading an anonymous actor's
    // underlying name or account. Only active numbered rounds reach this code.
    uintptr_t begin=0,end=0;
    int seed=0;
    // The game uses a separate public alias table in Community Cup matches.
    const uintptr_t table_begin=cup?0xfc1b40:0xfc1b28;
    const uintptr_t table_end=cup?0xfc1b48:0xfc1b30;
    if(!read(base+table_begin,begin)||!read(base+table_end,end)||!read(world+0x150,seed)) return {};
    auto entry=public_alias_entry(begin,end,slot,seed);
    return entry?ssc_rpc::native_string(*entry):std::string{};
}
inline void toggle_sharing() {
    share_requested=!share_requested;next_poll=0;
    if(!share_requested)pending_withdraw=publisher.ready||last_publisher.ready;
}
inline void toggle_commentator() {
    if(!access_active())return;
    commentator_enabled=!commentator_enabled;
    visible=nullptr;next_poll=0;
}
inline void verify_commentator() {
    request_access=true;
    if(!access_active())access_state=AccessState::verifying;
    next_config=0;next_access=0;
}
inline const wchar_t* access_label() {
    if(access_active())return L"Commentator access verified";
    if(access_state==AccessState::verifying)return L"Checking commentator code";
    if(access_state==AccessState::rejected)return L"Code unavailable for this rehearsal";
    return L"Commentator access locked";
}
inline void toggle_override() {test_override=!test_override;visible=nullptr;eligible_native_world=0;}
inline Json snapshot(uintptr_t base,const Config& c,const ssc_auto::Observation& o,
                     const std::string& alias,bool extended_hud,bool extended_combat) {
    auto local=ssc_record::sample_local_build(base);
    Json data={{"alias",alias},{"round",o.round}};
    float pool_xp=0.f;
    if(ssc_names::read(o.actor+0xfdc,pool_xp)) {
        if(const auto xp=displayed_pool_xp(pool_xp)) data["pool_xp"]=*xp;
    }
    if(c.class_level>0) data["class_level"]=c.class_level;
    const auto& v=o.values;
    auto number=[&](const char* source,const char* field) {
        const auto item=v.find(source);
        if(item!=v.end()) data[field]=int(std::stod(item->second));
    };
    number("money","cash");
    number("syringes","syringes");
    number("xp","xp");
    number("level","match_level");
    auto name=v.find("className");
    if(name!=v.end()&&!name->second.empty()) data["class"]=name->second;
    if(local["skills"].is_array()) {
        data["skills"]=Json::array();
        for(const auto& skill:local["skills"]) {
            const int level=skill.value("effective_level",0);
            if(level>0) data["skills"].push_back({{"id",skill.at("id")},{"level",level}});
        }
    }
    if(extended_hud) {
        auto read=[](uintptr_t address,auto& value){return ssc_names::read(address,value);};
        if(mission_layout)
            if(const auto mission=player_hud::mission(base,o.actor,read))
                data["mission"]={{"id",mission->id},{"status",mission->status},
                    {"progress",mission->progress},{"target",mission->target},{"seconds_left",mission->seconds_left}};
        if(draft_layout&&!ssc_challenge::blind())
            if(const auto draft=player_hud::draft(base,o.actor,read))
                data["draft"]={{"points",draft->points},
                    {"offers",std::vector<int>(draft->offers.begin(),draft->offers.begin()+draft->count)}};
    }
    if(extended_combat) {
        auto read=[](uintptr_t address,auto& value){return ssc_names::read(address,value);};
        if(ammo_layout) if(const auto state=combat_hud::read_weapons(o.actor,read)) {
            Json slots=Json::array();
            for(size_t i=0;i<state->count;++i) {
                const auto& w=state->slots[i];
                slots.push_back({w.id,w.slot,w.loaded,w.capacity,w.clips,w.reserve,w.stage});
            }
            data["weapons"]={{"active",state->active},{"slots",std::move(slots)}};
        }
        if(wanted_layout) if(const auto w=combat_hud::read_wanted(o.actor,read))
            data["wanted"]={w->stars,w->threshold,w->timer,w->pulse};
        if(hearts_layout) if(const auto h=combat_hud::read_hearts(o.actor,read))
            data["hearts"]={h->progress,h->state};
    }
    return data;
}

inline std::optional<combat_hud::Weapons> wire_weapons(const Json& value) {
    if(!value.is_object()||value.size()!=2||!value.contains("slots")||!value.contains("active")||
       !value["active"].is_number_integer()) return {};
    const auto& rows=value["slots"];
    if(!rows.is_array()||rows.empty()||rows.size()>combat_hud::slot_limit||
       value["active"]<0||value["active"]>=rows.size()) return {};
    combat_hud::Weapons result;
    result.count=rows.size();
    result.active=value["active"].get<size_t>();
    std::array<bool,combat_hud::slot_limit> used{};
    for(size_t i=0;i<rows.size();++i) {
        const auto& row=rows[i];
        if(!row.is_array()||row.size()!=7) return {};
        for(const auto& item:row) if(!item.is_number_integer()||item<0||item>100000) return {};
        const auto fields=row.get<std::array<int,7>>();
        const combat_hud::Weapon w{fields[0],fields[1],fields[2],fields[3],fields[4],fields[5],fields[6]};
        if(!combat_hud::valid(w)||used[w.slot]) return {};
        used[w.slot]=true;
        result.slots[i]=w;
    }
    return result;
}
inline std::optional<combat_hud::Wanted> wire_wanted(const Json& value) {
    if(!value.is_array()||value.size()!=4) return {};
    for(const auto& n:value) if(!n.is_number()) return {};
    const auto v=value.get<std::array<float,4>>();
    const combat_hud::Wanted w{v[0],v[1],v[2],v[3]};
    return combat_hud::valid(w)?std::optional<combat_hud::Wanted>(w):std::nullopt;
}
inline std::optional<combat_hud::Hearts> wire_hearts(const Json& value) {
    if(!value.is_array()||value.size()!=2||!value[0].is_number_integer()||!value[1].is_number_integer()||
       value[0]<0||value[0]>100000||value[1]<1||value[1]>16) return {};
    return combat_hud::Hearts{value[0].get<int>(),value[1].get<int>()};
}

inline bool valid_row(const Json& row) {
    if(!row.is_object()||!row.contains("alias")||!row["alias"].is_string()||
        !row.contains("handle")||!row["handle"].is_string()||
        !row.contains("round")||!row["round"].is_number_integer()) return false;
    if(row["handle"].get_ref<const std::string&>().size()>192||
        row["alias"].get_ref<const std::string&>().size()>192) return false;
    for(const auto* field:{"class_level","match_level","cash","xp","pool_xp","hp","max_hp","shield","syringes"}) {
        auto it=row.find(field);
        if(it!=row.end()&&(!it->is_number_integer()||*it<0||*it>100000000)) return false;
    }
    if(row.contains("class")&&!row["class"].is_string()) return false;
    if(row.contains("hp")!=row.contains("max_hp")||
        (row.contains("hp")&&(row["max_hp"]==0||row["hp"]>row["max_hp"]))) return false;
    if(row.contains("skills")){
        if(!row["skills"].is_array()||row["skills"].size()>64) return false;
        for(const auto& skill:row["skills"]){
            if(!skill.is_object()||!skill.contains("id")||!skill["id"].is_number_integer()||
                skill["id"]<0||skill["id"]>511||!skill.contains("level")||
                !skill["level"].is_number_integer()||skill["level"]<1||skill["level"]>300) return false;
        }
    }
    auto bounded=[](const Json& object,const char* key,int low,int high){
        const auto item=object.find(key);
        return item!=object.end()&&item->is_number_integer()&&*item>=low&&*item<=high;
    };
    if(row.contains("mission")){
        const auto& m=row["mission"];
        if(!m.is_object()||!bounded(m,"id",0,24)||!bounded(m,"status",0,2)||
           !bounded(m,"progress",0,100000000)||!bounded(m,"target",1,100000000)||
           !bounded(m,"seconds_left",0,3600)) return false;
    }
    if(row.contains("draft")){
        const auto& d=row["draft"];
        if(!d.is_object()||!bounded(d,"points",1,1000)||!d.contains("offers")) return false;
        const auto& offers=d["offers"];
        if(!offers.is_array()||offers.empty()||offers.size()>3) return false;
        std::array<bool,54> seen{};
        for(const auto& id:offers){
            if(!id.is_number_integer()||id<0||id>=54||seen[id.get<size_t>()]) return false;
            seen[id.get<size_t>()]=true;
        }
    }
    return (!row.contains("weapons")||wire_weapons(row["weapons"]))&&
           (!row.contains("wanted")||wire_wanted(row["wanted"]))&&
           (!row.contains("hearts")||wire_hearts(row["hearts"]));
}
struct NativeView { uintptr_t actor, world, viewer, first, last; int slot; };

inline std::optional<NativeView> observe_native_view(uintptr_t base) {
    using ssc_names::read;
    uintptr_t world=0,first=0,last=0,registry=0;
    int phase=0,local=-1,mode=-1,stored=-1,follow=-1;
    unsigned char offline=1;
    if(!read(base+ssc_compat::resolve(0xfbe8cc),phase)||phase!=2||
       !read(base+ssc_compat::resolve(0xdf65d0),world)||!world||
       !read(world+0x2d2,offline)||offline||
       !read(world+0xa660,first)||!read(world+0xa668,last)||!first||
       !read(base+ssc_compat::resolve(0xe2e160),registry)||registry!=first||
       !read(base+ssc_compat::resolve(0xe2a698),local)) return {};
    if(last<first||(last-first)%actor_stride||(last-first)/actor_stride>2048||
       local<0||uintptr_t(local)>=(last-first)/actor_stride) return {};
    const auto viewer=first+uintptr_t(local)*actor_stride;
    if(!read(viewer+0x78,stored)||stored!=local||!read(viewer+0x8a0,mode)||mode!=3||
       !read(viewer+0x7c,follow)) return {};
    if(const auto actor=followed_actor(first,last,local,follow))
        return NativeView{*actor,world,viewer,first,last,follow};
    return {};
}

inline void tick(uint64_t now, uintptr_t base, const std::filesystem::path& state_dir) {
    if(now-last_step<250) return;
    last_step=now;
    sampled_base=base;
    if(!access_active(now)&&commentator_enabled) {
        commentator_enabled=false;
        visible=nullptr;
    }
    if(now>=next_config&&(request_access||commentator_enabled||access_active(now))) {
        next_config=now+1000;
        auto config=read_config(state_dir/L"cup-observer-preview.json");
        if(config.participant)config={};
        if(config.ready!=current.ready||config.match!=current.match||config.token!=current.token) {
            if(access_active(now)){access_state=AccessState::locked;commentator_enabled=false;visible=nullptr;}
            authorized_until=0;
            next_access=0;
        }
        current=std::move(config);
    }
    if(request_access&&!current.ready) {
        request_access=false;
        access_state=AccessState::rejected;
    }

    using ssc_names::read;
    const auto view=(better_spectating||commentator_enabled)&&perspective_supported(base)?
        observe_native_view(base):std::nullopt;
    eligible_native_world=view?view->world:0;
    uintptr_t actor=0, world=0;
    ssc_auto::Observation observation;
    if((share_requested||commentator_enabled)&&ssc_privacy::tournament_validated.load()&&perspective_supported(base))
        observation=ssc_auto::sample(base,actor,world,share_requested);

    unsigned char solo=1;
    int mode=-1,local_slot=-1,follow_slot=-1,world_seed=0;
    float ending=0.f;
    std::string alias;
    const bool context=observation.valid&&world&&actor&&observation.round>=1&&observation.round<=3&&
        read(world+0x2d2,solo)&&solo==0&&read(actor+0x8a0,mode)&&
        read(actor+0x78,local_slot)&&read(world+0x6ae8,ending)&&ending==0.f&&read(world+0x150,world_seed);
    const auto cup=context?ssc_privacy::community_cup_anonymity(world,
        [](uintptr_t p,auto& v){return read(p,v);}):ssc_privacy::Detection::unavailable;
    const bool indicated_cup=cup==ssc_privacy::Detection::on;
    const bool rehearsal=test_override&&current.allow_rehearsal&&cup==ssc_privacy::Detection::off;
    const bool observed=commentator_enabled&&access_active(now)&&view&&view->world==world&&context&&
        mode==3&&(indicated_cup||rehearsal);
    const bool sharing=share_requested&&context&&mode!=3&&observation.active&&
        (indicated_cup||cup==ssc_privacy::Detection::off);
    if(observed) {
        follow_slot=view->slot;
        alias=public_alias(base,world,view->actor,follow_slot,indicated_cup);
    } else if(sharing) alias=public_alias(base,world,actor,local_slot,indicated_cup);

    const int next_mode=alias.empty()?0:(observed?2:1);
    const std::optional<int> next_world=next_mode?std::optional<int>(world_seed):std::nullopt;
    if(next_mode!=stream_mode||next_world!=stream_world||world!=sampled_world||
       observation.round!=live_round||follow_slot!=watched_slot||alias!=watched_alias) {
        if(stream_mode==1&&(next_mode!=1||next_world!=stream_world||alias!=watched_alias))
            pending_withdraw=publisher.ready||last_publisher.ready;
        visible=nullptr;sent=nullptr;next_poll=0;++generation;
    }
    stream_mode=next_mode;
    stream_world=next_world;
    watched_slot=follow_slot;
    watched_alias=std::move(alias);
    live=next_mode==2;
    sampled_world=world;
    live_round=observation.round;

    if(auto reply=take_reply()) {
        auto& response=reply->response;
        const auto& job=reply->job;
        if(job.action==Action::access&&job.config.token==current.token&&job.config.match==current.match) {
            if(response.status==200) {
                authorized_until=now+25000;
                access_state=AccessState::verified;
            } else {
                authorized_until=0;
                access_state=AccessState::rejected;
                commentator_enabled=false;
                visible=nullptr;
            }
        } else if(job.action==Action::join&&response.status==200) {
            const auto& data=response.body;
            if(data.is_object()&&data.contains("token")&&data["token"].is_string()&&
               data.contains("match")&&data["match"].is_string()) {
                Config joined;
                joined.match=data["match"].get<std::string>();
                joined.token=data["token"].get<std::string>();
                joined.participant=true;
                joined.world=job.config.world;
                joined.ready=identifier(joined.match,1,48)&&identifier(joined.token,32,96)&&joined.world.has_value();
                if(joined.ready&&job.generation==generation&&stream_mode==1&&share_requested) {
                    publisher=std::move(joined);
                    server_extended_hud=response.extended_hud;
                    server_combat_hud=response.combat_hud;
                    next_poll=0;
                } else if(joined.ready) {
                    last_publisher=std::move(joined);
                    pending_withdraw=true;
                }
            }
        } else if(job.generation==generation) {
            if(job.action==Action::publish&&response.status==200) {
                sent=std::move(reply->job.payload);
                last_touch=now;
                status=L"Sharing your HUD with the verified commentator";
            } else if(job.action==Action::touch&&response.status==200) last_touch=now;
            else if(job.action==Action::publish||job.action==Action::touch) {
                sent=nullptr;
                if(response.status==401||response.status==403||response.status==404||response.status==410)
                    publisher={};
            } else if(job.action==Action::read) {
                visible=nullptr;
                const auto& data=response.body;
                if(response.status==200&&access_active(now)&&data.is_object()&&data.contains("rows")&&data["rows"].is_array())
                    for(const auto& row:data["rows"]) if(valid_row(row)&&row.value("alias",std::string{})==watched_alias&&
                       row.value("round",0)==live_round){visible=row;fresh_until=now+2500;break;}
                if(response.status==401||response.status==403||response.status==404||response.status==410) {
                    authorized_until=0;
                    access_state=AccessState::rejected;
                    commentator_enabled=false;
                }
            }
        }
    }

    if(pending_withdraw) {
        const auto& withdraw=last_publisher.ready?last_publisher:publisher;
        if(withdraw.ready&&!enqueue(Job{withdraw,Action::withdraw,{},generation}))return;
        publisher={};last_publisher={};pending_withdraw=false;
        return;
    }
    if((request_access||commentator_enabled||access_active(now))&&current.ready&&now>=next_access&&
       enqueue(Job{current,Action::access,{},generation})) {
        request_access=false;next_access=now+10000;
        return;
    }
    if(!access_active(now)||now>=fresh_until)visible=nullptr;
    if(stream_mode==0) {
        status=share_requested?L"Waiting for an eligible multiplayer round":L"HUD sharing is off";
        return;
    }
    if(now<next_poll)return;
    if(stream_mode==1) {
        if(!publisher.ready) {
            Config discovery;
            discovery.world=stream_world;
            if(enqueue(Job{discovery,Action::join,Json{{"world",world_seed},{"cup",indicated_cup}},generation})) {
                next_poll=now+4000;
                status=L"Waiting for the rehearsal to accept HUD sharing";
            }
            return;
        }
        auto data=snapshot(base,publisher,observation,watched_alias,server_extended_hud,server_combat_hud);
        if(data!=sent) {
            if(enqueue(Job{publisher,Action::publish,std::move(data),generation})) {
                last_publisher=publisher;next_poll=now+750;
            }
        } else if(now-last_touch>=8000&&enqueue(Job{publisher,Action::touch,{},generation})) next_poll=now+1000;
    } else if(access_active(now)) {
        auto observer=current;observer.world=stream_world;
        if(enqueue(Job{observer,Action::read,{},generation}))next_poll=now+1000;
    }
}
inline std::optional<NativeView> native_view() {
    if((!better_spectating&&!(commentator_enabled&&access_active()))||!eligible_native_world||!sampled_base) return {};
    const auto view=observe_native_view(sampled_base);
    return view&&view->world==eligible_native_world?view:std::nullopt;
}
inline void update_projection_view(bool hud_allowed) {
    const auto previous=ssc_cup_pool_view;
    ssc_cup_pool_view={};
    ssc_cup_hud_viewer=0;
    const auto view=hud_allowed&&(pool_draw_supported||map_dot_supported||chem_color_supported||world_hp_color_supported||skill_color_supported||spectator_labels_supported)
        ?native_view():std::nullopt;
    if(!view) return;
    ssc_cup_hud_world=view->world;
    ssc_cup_hud_viewer=view->viewer;
    if(!read_spectator_vitals(view->actor,view->slot,
         [](uintptr_t address,auto& value){return ssc_names::read(address,value);})) return;
    uintptr_t begin=0,end=0;
    float total=-1.f;
    const bool pools=pool_draw_supported&&
        ssc_names::read(view->actor+0xfe0,begin)&&ssc_names::read(view->actor+0xfe8,end)&&
        begin&&end>begin&&(end-begin)%8==0&&(end-begin)/8<=512&&
        ssc_names::read(view->actor+0xfdc,total)&&displayed_pool_xp(total).has_value();
    static ULONGLONG next_team_check=0;
    const auto now=GetTickCount64();
    if(previous.world!=view->world||previous.actor!=view->actor||previous.first!=view->first||
       previous.last!=view->last||now>=next_team_check) {
        std::fill(std::begin(ssc_cup_visible_team),std::end(ssc_cup_visible_team),0);
        ssc_cup_visible_team[view->slot]=view->actor;
        if(native_hud::allies) for(auto actor=view->first;actor<view->last;actor+=actor_stride) {
            if(actor==view->viewer||actor==view->actor) continue;
            int kind=-1,mode=-1,slot=-1;
            unsigned char active=0;
            if(ssc_names::read(actor+0x81,active)&&active==1&&
               ssc_names::read(actor+0x7dc,kind)&&kind>=0&&kind<=1&&
               ssc_names::read(actor+0x8a0,mode)&&mode!=3&&
               ssc_names::read(actor+0x78,slot)&&slot>=0&&slot<2048&&
               view->first+uintptr_t(slot)*actor_stride==actor&&native_hud::allies(actor,view->actor,0))
                ssc_cup_visible_team[slot]=actor;
        }
        next_team_check=now+100;
    }
    ssc_cup_pool_view={view->world,view->viewer,view->actor,view->first,view->last,view->slot,pools?1:0};
}
inline void update_low_hp_tint(bool hud_allowed) {
    static uintptr_t last_world=0,last_actor=0;
    static float fade=0;
    ssc_cup_tint_owner=0;
    const auto view=hud_allowed&&tint_supported&&low_hp_tint?native_view():std::nullopt;
    if(!view||!read_spectator_vitals(view->actor,view->slot,
         [](uintptr_t address,auto& value){return ssc_names::read(address,value);})){
        last_world=last_actor=0;fade=0;
        return;
    }
    float hp=0,maximum=0;
    int mode=0;
    double seconds=0;
    if(!ssc_names::read(view->actor+0x13a4,hp)||!ssc_names::read(view->actor+0x858,maximum)||
       !ssc_names::read(view->world+0x128,mode)||!ssc_names::read(sampled_base+0xfc3c80,seconds)) return;
    if(view->world!=last_world||view->actor!=last_actor)fade=0;
    last_world=view->world;last_actor=view->actor;
    fade=stock_low_hp_fade(fade,hp,maximum,mode,seconds);
    ssc_cup_tint_slot=view->slot;
    ssc_cup_tint_value=fade;
    ssc_cup_tint_owner=view->viewer;
}
inline bool has_stats(const NativeView& view) {
    return commentator_enabled&&access_active()&&live&&view.world==sampled_world&&view.slot==watched_slot&&visible.is_object()&&GetTickCount64()<fresh_until;
}
inline std::optional<SpectatorVitals> native_vitals(const NativeView& view) {
    return read_spectator_vitals(view.actor,view.slot,[](uintptr_t address,auto& value){
        return ssc_names::read(address,value);
    });
}
inline void draw_vanilla_ammo(uintptr_t context,const NativeView& view);
inline void draw_followed_vitals(uintptr_t context) {
    const auto view=native_view();
    const auto vitals=view?native_vitals(*view):std::nullopt;
    if(!vitals) {
        native_hud::scratch.actor=0;
        native_hud::last_slot=-1;
        return;
    }
    auto& hud=native_hud::scratch;
    static uintptr_t last_world=0;
    static SpectatorVitals display{};
    const bool changed=hud.actor!=view->actor||native_hud::last_slot!=view->slot||last_world!=view->world;
    if(changed) {
        hud.trails={};
        display=*vitals;
    }
    last_world=view->world;
    hud.actor=view->actor;
    native_hud::last_slot=view->slot;
    // Preserve the game's layout offset. Player-specific animations use the
    // native followed actor and dedicated health/shield smoothing storage.
    ssc_names::read(context+0x30d4,hud.position);
    float maximum=0.f;
    double seconds=0.;
    if(vitals_smoothing_supported&&ssc_names::read(view->actor+0x858,maximum)&&
       ssc_names::read(sampled_base+0xfc3c80,seconds)) {
        display.health_fill=smooth_spectator_fill(display.health_fill,vitals->health_fill,seconds);
        display.shield_fill=smooth_spectator_fill(display.shield_fill,vitals->shield_fill,seconds);
        ssc_cup_smooth_hp_fill=display.health_fill;
        ssc_cup_smooth_shield=display.shield_fill*maximum;
        ssc_cup_smooth_context=reinterpret_cast<uintptr_t>(&hud);
    }
    native_hud::render(reinterpret_cast<uintptr_t>(&hud));
    ssc_cup_smooth_context=0;
    draw_vanilla_ammo(context,*view);
}
inline uintptr_t followed_for_team_hud(uintptr_t world) {
    const auto view=native_view();
    return view&&(!world||view->world==world)?view->actor:0;
}
inline int spectator_name_color(uintptr_t actor,float& r,float& g,float& b) {
    const auto view=native_view();
    if(!view||!actor) return 0;
    std::array<float,3> color{};
    if(actor==view->actor) {
        if(!ssc_names::read(sampled_base+0xfc3748,color)||
           !(color[1]>color[0]&&color[1]>color[2])) color={.08f,1.f,.35f};
        r=color[0];g=color[1];b=color[2];
        return 1;
    }
    int kind=-1, mode=-1;
    if(!ssc_names::read(actor+0x7dc,kind)||kind<0||kind>1||
       !ssc_names::read(actor+0x8a0,mode)||mode==3||
       !native_hud::allies(actor,view->actor,0)) return 0;
    if(!ssc_names::read(sampled_base+0xfc3748,color)||
       !(color[1]>color[0]&&color[1]>color[2])) color={.08f,1.f,.35f};
    r=color[0];g=color[1];b=color[2];
    return 2;
}
struct Frame {
    bool stats=false;
    explicit operator bool() const {return stats;}
};
inline Frame sample_frame() {
    const auto view=native_view();
    return Frame{view&&has_stats(*view)};
}
inline bool replaces_native_hud(int item) {
    const auto view=native_view();
    if(!view) return false;
    return item==6||item==7||(item==8&&draw_native_vitals&&native_vitals(*view).has_value());
}
inline void quad(float x,float y,float w,float h){
    glBegin(GL_QUADS);glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);glEnd();
}
inline std::wstring label_text(const Json& row) {
    std::string line=row.value("alias",std::string{});
    const auto handle=row.value("handle",std::string{});
    if(!handle.empty()&&handle!=line)line=handle+"  |  "+line;
    if(row.contains("class")) line+="  |  "+row["class"].get<std::string>();
    if(row.contains("class_level")) line+=" "+std::to_string(row["class_level"].get<int>());
    if(row.contains("match_level")) line+="  |  Match lvl "+std::to_string(row["match_level"].get<int>());
    return ssc_chat::widen(line);
}
inline std::vector<std::wstring> hud_rows(const Json& row) {
    std::vector<std::wstring> lines{label_text(row)};
    std::wstring stats;
    if(row.contains("cash")) stats+=L"$"+std::to_wstring(row["cash"].get<int>())+L"   ";
    if(row.contains("syringes")) stats+=std::to_wstring(row["syringes"].get<int>())+L" syringes   ";
    if(row.contains("xp")) stats+=std::to_wstring(row["xp"].get<int>())+L" round XP   ";
    if(!stats.empty()) lines.push_back(std::move(stats));
    if(row.contains("pool_xp")) lines.push_back(L"XP in pools: "+std::to_wstring(row["pool_xp"].get<int>()));
    if(row.contains("mission")) {
        const auto& m=row["mission"];
        const auto title=ssc_chat::widen(player_hud::mission_names[m["id"].get<size_t>()]);
        const int status=m["status"].get<int>(),seconds=m["seconds_left"].get<int>();
        std::wstring line=status==2?L"Completed  ":status==1?L"Failed  ":L"Mission  ";
        line+=title;
        if(status==0){
            line+=L"   "+std::to_wstring(seconds/60)+L":"+
                  (seconds%60<10?L"0":L"")+std::to_wstring(seconds%60);
        }
        lines.push_back(std::move(line));
        lines.push_back(std::to_wstring(m["progress"].get<int>())+L" / "+std::to_wstring(m["target"].get<int>()));
    }
    if(row.contains("draft")) {
        const auto& d=row["draft"];
        const int points=d["points"].get<int>();
        lines.push_back(L"Skill Draft   "+std::to_wstring(points)+(points==1?L" skill point":L" skill points"));
        for(const auto& offer:d["offers"])
            if(const auto* name=ssc_record::skill_name(offer.get<int>())) lines.push_back(ssc_chat::widen(name));
    }
    if(row.contains("skills")) {
        std::wstring line;
        for(const auto& skill:row["skills"]) {
            const auto name=ssc_record::skill_name(skill["id"].get<int>());
            if(!name||!*name) continue;
            auto part=ssc_chat::widen(name)+L" "+std::to_wstring(skill["level"].get<int>());
            if(!line.empty()&&line.size()+part.size()>49){lines.push_back(std::move(line));line.clear();}
            if(!line.empty()) line+=L"   ";
            line+=part;
            if(lines.size()>=12) break;
        }
        if(!line.empty()&&lines.size()<12) lines.push_back(std::move(line));
    }
    return lines;
}
inline void draw(HDC device,int width,int height,const Frame& frame) {
    if(!frame||width<480||height<320) return;
    constexpr int panel_width=420, line_height=18;
    const float x=(width-panel_width)/2.f;
    static Json previous;
    static std::vector<std::wstring> lines;
    if(previous!=visible) lines=hud_rows(visible);
    const int panel_height=int(lines.size())*line_height+14;
    const float y=height-panel_height-(draw_native_vitals?106.f:64.f);
    glDisable(GL_TEXTURE_2D);
    glColor4f(.06f,.11f,.19f,.92f);
    quad(x,y,panel_width,panel_height);
    // Fixed-size, cached raster. No font work or network traffic on ordinary frames.
    static GLuint texture=0;
    static HGLRC owner=nullptr;
    const auto context=wglGetCurrentContext();
    if(context!=owner){owner=context;texture=0;previous=nullptr;}
    static bool cached_festive=false;
    const bool festive_text=ssc_holiday::text_active();
    if(!texture||previous!=visible||cached_festive!=festive_text) {
        constexpr int bitmap_height=256;
        BITMAPINFO info{};info.bmiHeader.biSize=sizeof info.bmiHeader;
        info.bmiHeader.biWidth=panel_width;info.bmiHeader.biHeight=-bitmap_height;
        info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
        auto dc=CreateCompatibleDC(device);
        if(!dc) return;
        void* pixels=nullptr;
        auto bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
        if(!bitmap||!pixels){if(bitmap) DeleteObject(bitmap);DeleteDC(dc);return;}
        auto old=SelectObject(dc,bitmap);
        auto font=CreateFontW(-15,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        auto old_font=font?SelectObject(dc,font):nullptr;
        std::memset(pixels,0,panel_width*bitmap_height*4);
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(232,243,255));
        for(size_t i=0;i<lines.size();++i){
            RECT rect{10,LONG(6+i*line_height),panel_width-8,LONG(6+(i+1)*line_height)};
            DrawTextW(dc,lines[i].c_str(),-1,&rect,DT_LEFT|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
        }
        GdiFlush();
        const float phase=ssc_holiday::text_phase();
        auto* rgba=static_cast<unsigned char*>(pixels);
        for(size_t i=0;i<size_t(panel_width*bitmap_height);++i){
            const auto intensity=std::max({rgba[i*4],rgba[i*4+1],rgba[i*4+2]});
            rgba[i*4]=232;rgba[i*4+1]=243;rgba[i*4+2]=255;rgba[i*4+3]=intensity;
            if(festive_text&&intensity)ssc_holiday::tint_mask(rgba+i*4,int(i%panel_width),false,phase);
        }
        if(!texture) glGenTextures(1,&texture);
        glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,texture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glPixelStorei(GL_UNPACK_ALIGNMENT,4);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,panel_width,bitmap_height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
        if(old_font) SelectObject(dc,old_font);
        if(font) DeleteObject(font);
        SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);
        cached_festive=festive_text;previous=visible;
    }
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,texture);glColor4f(1,1,1,1);
    const float bottom=float(panel_height)/256.f;
    glBegin(GL_QUADS);
    glTexCoord2f(0,0);glVertex2f(x,y);
    glTexCoord2f(1,0);glVertex2f(x+panel_width,y);
    glTexCoord2f(1,bottom);glVertex2f(x+panel_width,y+panel_height);
    glTexCoord2f(0,bottom);glVertex2f(x,y+panel_height);
    glEnd();glDisable(GL_TEXTURE_2D);
}
}

#include "cup_observer_combat_draw.h"
