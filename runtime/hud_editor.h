#pragma once
#include "cup_observer_hud_gate.h"
#include "challenge_modes.h"
#include "compatibility.h"
#include "cooldown_pulse.h"
#include "blind_render_guards.h"
#include "blind_question_icon.h"
#include <array>
namespace ssc_hud {
struct Item {
    const wchar_t* name;const char* key;float home_x,home_y,w,h,x,y,scale;
    float min_scale=.25f,max_scale=6.f,default_scale=1.f;
};
inline constexpr float popup_max_scale=2.f;
inline constexpr float popup_default_x=.874609f,popup_default_y=.952811f,popup_default_scale=.751315f;
inline constexpr int achievement_popup=9;
inline std::array<Item,10> items={{{L"","team",.76f,.02f,.23f,.13f,.76f,.02f,1},
{L"Event feed","events",.76f,.18f,.23f,.23f,.76f,.18f,1},
{L"Minimap","map",.032f,.724f,.13f,.25f,.032f,.724f,1},
{L"Version / FPS","fps",.032f,.005f,.14f,.025f,.032f,.005f,1},
{L"Round timer","timer",.042f,.050f,.065f,.031f,.042f,.050f,1},
{L"Round / players","round",.032f,.084f,.115f,.032f,.032f,.084f,1},
{L"Money / syringes","currency",.91f,.022f,.085f,.07f,.91f,.022f,1},
{L"Weapons / ammo","weapons",.83f, .78f,.16f,.19f,.83f,.78f,1},
{L"Health / skills","health",.38f,.81f,.24f,.17f,.38f,.81f,1},
{L"Achievement popup","achievement_popup",popup_default_x,popup_default_y,.166895f,.0628092f,
 popup_default_x,popup_default_y,popup_default_scale,.5f,popup_max_scale,popup_default_scale}}};
inline bool enabled=false,attached=false,hover_fade=true;
// Slot zero is retained only for legacy saved layouts; v0.992 removed its panel.
inline bool available(int index){return index>0&&index<int(items.size());}
inline int next_item(int index,int direction){
 for(size_t n=0;n<items.size();++n){index=(index+(direction<0?int(items.size())-1:1))%int(items.size());if(available(index))return index;}
 return 1;
}
inline int selected=1;
inline float bounded_scale(const Item& item){
    return std::clamp(std::isfinite(item.scale)?item.scale:1.f,item.min_scale,item.max_scale);
}
inline void constrain(Item& item){
    item.scale=bounded_scale(item);
    if(!std::isfinite(item.x))item.x=item.home_x;
    if(!std::isfinite(item.y))item.y=item.home_y;
    float right=1-item.w*item.scale,bottom=1-item.h*item.scale;
    item.x=std::clamp(item.x,std::min(0.f,right),std::max(0.f,right));item.y=std::clamp(item.y,std::min(0.f,bottom),std::max(0.f,bottom));
}
inline void reset_item(Item& item){item.x=item.home_x;item.y=item.home_y;item.scale=item.default_scale;}
inline void reset(){for(auto& item:items)reset_item(item);}
inline std::array<float,16> transform(const Item& item){
    float ax=2*item.home_x-1,ay=1-2*item.home_y,bx=2*item.x-1,by=1-2*item.y;
    return {item.scale,0,0,0,0,item.scale,0,0,0,0,1,0,bx-item.scale*ax,by-item.scale*ay,0,1};
}
using Draw=void(__cdecl*)(uintptr_t);
inline std::array<Draw,2> originals{};
template<int Index> void __cdecl draw(uintptr_t object){
    const auto& item=items[Index];
    if(!enabled||(item.scale==1&&item.x==item.home_x&&item.y==item.home_y)){originals[Index](object);return;}
    GLint mode=GL_MODELVIEW;GLfloat projection[16];glGetIntegerv(GL_MATRIX_MODE,&mode);glGetFloatv(GL_PROJECTION_MATRIX,projection);
    auto matrix=transform(item);glMatrixMode(GL_PROJECTION);glLoadMatrixf(matrix.data());glMultMatrixf(projection);glMatrixMode(mode);
    originals[Index](object);
    GLint after=GL_MODELVIEW;glGetIntegerv(GL_MATRIX_MODE,&after);glMatrixMode(GL_PROJECTION);glLoadMatrixf(projection);glMatrixMode(after);
}
// Hook only validated call sites. Renderer hooks forward 14/20 native arguments.
struct Hook {uintptr_t call,target;int item;unsigned stack_bytes;bool map_root=false;bool fade=false;bool skills_root=false;unsigned blind_alpha=0,blind_registers=0;bool blind_local=false,exact=false;};
inline Hook hooks[]={
 {0x3bcffb,0x43e3f0,1,0},
 {0x3bcb87,0x428040,2,0,true},{0x3bcede,0x428040,2,0,true},
 {0x1ac8d3,0x1ac990,3,0},
 {0x42dd56,0x3bd8c0,5,0},
 {0x3bd3b0,0x40f0e0,6,0,true},
 {0x3bd371,0x41e5d0,7,0},
 {0x3bd379,0x3f7250,-1,0,false,false,false,0,0,false,true},
 {0x85176a,0x488b50,-7,128,false,false,false,0,0,false,true},
 {0x851934,0x488b50,-7,128,false,false,false,0,0,false,true},
 {0x3bd364,0x40cb60,-8,0,false,false,false,0,0,false,true},
 {0x3be3bc,0x23e600,-1,24,false,false,false,0,0,false,true},
 {0x3bd33f,0x3ef050,8,0},{0x3bd355,0x412240,8,0,false,false,true},
 // These draws are called from the map routine but are not part of the map.
 {0x42dced,0x41aaa0,-1,0},{0x42dd34,0x41c950,-1,0},
 {0x42dd46,0x3ee4c0,-1,0},{0x42dd6b,0x41db90,-1,0},
 {0x3bd03d,0x421470,-1,0,false,false,false,0,0,false,true},
 // Timer icon and its three text branches inside the round/player renderer.
 {0x3c03a8,0x488b50,4,128},{0x3c05d1,0x483a00,4,80},
 {0x3c067c,0x483a00,4,80},{0x3c0712,0x483a00,4,80},
 {0x43e512,0x44c1c0,-2,32,false,true},
 {0x3ef151,0x44c1c0,-2,32,false,true},
 {0x40f1eb,0x44c1c0,-2,32,false,true},
 {0x412839,0x44c1c0,-2,32,false,true},
 {0x41e6c3,0x44c1c0,-2,32,false,true},
 {0x428152,0x44c1c0,-2,32,false,true},
 {0x3bdae7,0x44c1c0,-2,32,false,true},
 {0x3beda7,0x44c1c0,-2,32,false,true},
 {0x3ee5d3,0x44c1c0,-2,32,false,true},
 {0x41ad34,0x44c1c0,-2,32,false,true},
 {0x41cb24,0x44c1c0,-2,32,false,true},
 {0x41dd2a,0x44c1c0,-2,32,false,true},
 {0x1c7ac2,0x1c50f0,-3,112},
 {0x1c7bbd,0x1c50f0,-3,112},
 {0x1c92f7,0x1c50f0,-3,112},
 {0x1c9450,0x1c50f0,-3,112},
 {0x1c9576,0x1c50f0,-3,112},
 {0x1ca642,0x1c50f0,-3,112},
 {0x1ca72f,0x1c50f0,-3,112},
 {0x488c6f,0x1c50f0,-3,112},
 {0x48a40f,0x1c50f0,-3,112},
 // Screen-wide progress strips share the currency function, but are not counters.
 {0x40f586,0x488b50,-1,128},{0x40f6b3,0x488b50,-1,128},{0x40f7e4,0x489300,-1,120},
 // Local skill readiness and only its icon draw (not health/background).
 {0x412aeb,0x96ca00,-4,0},{0x413257,0x48a2a0,-5,80,false,false,false,0x28},
 // Build-list presentation only: preserve native side effects and layout returns.
 {0x3bec87,0x409940,-6,128,false,false,false,0,24,true,true},
 {0x3dc0f9,0x409940,-6,128,false,false,false,0,24,false,true},
 {0x3fa37a,0x409940,-6,128,false,false,false,0,24,true,true},
 {0x4064c0,0x409940,-6,128,false,false,false,0,24,true,true},
 {0x3dc27f,0x3e2f90,-6,32,false,false,false,0,4,false,true},
 // Ctrl-only active-skill name; key labels and cooldown numbers use other calls.
 {0x4131e2,0x483a00,-6,80,false,false,false,0x20,0,false,true}
};
inline uintptr_t game_base=0;
// One owner for the version/FPS call; Freecam can wrap its native target.
inline uintptr_t diagnostics_draw=0;
inline bool changed(const Item& item){return item.scale!=1||item.x!=item.home_x||item.y!=item.home_y;}
#include "hud_geometry.h"
inline thread_local const float* map_projection=nullptr;
inline thread_local float skill_pulse=0;
inline thread_local int skill_icon=-1;
inline constexpr std::array<uintptr_t,3> concealed_build{{0,0,0}};
struct Scope {unsigned stack_bytes;unsigned alpha_offset;float alpha;unsigned zero_registers;uintptr_t replacement_vector;std::array<float,3> rgb;unsigned tint_badge;bool skills_root;bool active;bool root;const float* previous;GLfloat projection[16];int previous_item;bool capture;bool cup_masked;GLboolean cup_color[4];};
static_assert(sizeof(Scope)<=0xa0);
static_assert(offsetof(Scope,alpha_offset)==4&&offsetof(Scope,alpha)==8&&offsetof(Scope,zero_registers)==12&&offsetof(Scope,replacement_vector)==16&&
              offsetof(Scope,rgb)==24&&offsetof(Scope,tint_badge)==36);
inline void begin(Scope& scope,const Hook& hook){
 scope={};scope.stack_bytes=hook.stack_bytes;scope.previous=map_projection;scope.previous_item=active_item;scope.skills_root=hook.skills_root;
 if(scope.skills_root){skill_pulse=0;skill_icon=-1;}
 if(hook.fade||hook.item<=-3)return;
 if(hook.item==8&&ssc_cup_observer::mask_local_hud&&ssc_cup_observer::mask_local_hud(hook.item)){
  glGetBooleanv(GL_COLOR_WRITEMASK,scope.cup_color);glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);scope.cup_masked=true;
 }
 active_item=hook.item;
 if(editing&&capture_frame&&available(hook.item))last_drawn[hook.item]=capture_at;
 const bool challenge=ssc_challenge::active();
 if(!challenge&&hook.item>=0&&capture_frame&&(!measured[hook.item]||editing||enabled))scope.capture=start_capture();
 if(!enabled&&!challenge)return;
 Item effective=hook.item>=0?items[hook.item]:Item{};
 if(!enabled){effective.x=effective.home_x;effective.y=effective.home_y;effective.scale=1;}
 if(challenge&&hook.item>=0){auto p=ssc_challenge::placement(hook.item,effective.x,effective.y,effective.scale,effective.w,effective.h,double(ssc_challenge::frame_ms)*.001);effective.x=p.x;effective.y=p.y;effective.scale=p.scale;}
 const bool modified=hook.item>=0&&changed(effective);
 const bool root_needed=hook.map_root&&(challenge||changed(items[2])||changed(items[4])||changed(items[5]));
 if(!modified&&!map_projection&&!root_needed)return;
 GLint mode;glGetIntegerv(GL_MATRIX_MODE,&mode);glGetFloatv(GL_PROJECTION_MATRIX,scope.projection);
 scope.active=true;scope.root=hook.map_root;
 const float* base=map_projection?map_projection:scope.projection;
 if(scope.root)map_projection=scope.projection;
 glMatrixMode(GL_PROJECTION);
 if(modified){auto matrix=transform(effective);glLoadMatrixf(matrix.data());glMultMatrixf(base);}
 else glLoadMatrixf(base);
 glMatrixMode(mode);
}
inline void end(Scope& scope){
 if(scope.cup_masked) glColorMask(scope.cup_color[0],scope.cup_color[1],scope.cup_color[2],scope.cup_color[3]);
 if(scope.skills_root){skill_pulse=0;skill_icon=-1;}
 if(scope.active){GLint mode;glGetIntegerv(GL_MATRIX_MODE,&mode);glMatrixMode(GL_PROJECTION);glLoadMatrixf(scope.projection);glMatrixMode(mode);}
 if(scope.capture)stop_capture();
 active_item=scope.previous_item;map_projection=scope.previous;
}
using Fade= float(__cdecl*)(uintptr_t,float,float,float,float,float,float,char);
inline void fade_rectangle(const Item& item,float& x,float& y,float& w,float& h,float& feather){
 x=(x-item.home_x*view_w)*item.scale+item.x*view_w;
 y=(y-item.home_y*view_h)*item.scale+item.y*view_h;
 w*=item.scale;h*=item.scale;feather*=item.scale;
}
inline int fade_w=0,fade_h=0;
inline float __cdecl fade_hook(uintptr_t object,float alpha,float x,float y,float w,float h,float feather,char global){
 // Native mouse coordinates use the game's logical canvas, not the GL viewport.
 int width=fade_w?fade_w:view_w,height=fade_h?fade_h:view_h;
 if(game_base==reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))){
  width=*reinterpret_cast<const int*>(game_base+ssc_compat::resolve(0xfbac80));height=*reinterpret_cast<const int*>(game_base+ssc_compat::resolve(0xfbac84));
 }
 if(width<=0||height<=0){width=view_w;height=view_h;}
 if(editing&&active_item>=0)return std::abs(alpha);
 const float native_feather=feather;auto original=reinterpret_cast<Fade>(game_base+ssc_compat::resolve(0x44c1c0));
 // Move only the proximity test away; preserve native global/status opacity.
 if(!hover_fade)return original(object,alpha,-1000000.f,-1000000.f,0,0,std::max(1.f,feather),global);
 if(enabled&&active_item>=0&&width>0&&height>0){const auto& a=items[active_item];
  if(measured[active_item]){x=a.x*width;y=a.y*height;w=a.w*a.scale*width;h=a.h*a.scale*height;feather*=a.scale;}
  else {x=(x-a.home_x*width)*a.scale+a.x*width;y=(y-a.home_y*height)*a.scale+a.y*height;w*=a.scale;h*=a.scale;feather*=a.scale;}
 }
 float result=original(object,alpha,x,y,w,h,feather,global);
 // Reveal the whole native health/skill region, preserving its normal opacity,
 // backgrounds, key labels and status fades instead of brightening only an icon.
 if(active_item==8){float pulse=ssc_cooldown::tracker.reveal(GetTickCount64(),ssc_cooldown::settings);
  if(pulse>0){float normal=original(object,alpha,-1000000.f,-1000000.f,0,0,std::max(1.f,feather),global);
   result+=(normal-result)*pulse;}}
 if(enabled&&active_item==5&&measured[4]){const auto& t=items[4];result=std::min(result,original(object,alpha,t.x*width,t.y*height,t.w*t.scale*width,t.h*t.scale*height,native_feather*t.scale,global));}
 return result;
}
using Ready=bool(__cdecl*)(uintptr_t,uintptr_t);
template<class T> inline T native_field(uintptr_t object,size_t offset){T v;std::memcpy(&v,reinterpret_cast<const void*>(object+offset),sizeof(v));return v;}
inline bool __cdecl skill_ready_hook(uintptr_t skill,uintptr_t actor){
    const bool ready=reinterpret_cast<Ready>(game_base+ssc_compat::resolve(0x96ca00))(skill,actor);
    skill_pulse=0;skill_icon=-1;
    if(!ssc_cooldown::settings.enabled){ssc_cooldown::tracker.clear();return ready;}
    // Arguments are native-owned records at a fingerprint-validated HUD call site.
    // Preserve the game's result; only observe the local living player's cooldown.
    const int local=native_field<int>(game_base+ssc_compat::resolve(0xe27698),0);
    if(!skill||!actor||local<0||native_field<int>(actor,0x78)!=local||native_field<unsigned char>(actor,0)!=0||
       !native_field<unsigned char>(actor,0x81)){ssc_cooldown::tracker.clear();return ready;}
    ssc_cooldown::Sample sample{actor,native_field<int>(skill,0),native_field<float>(skill,0x220),native_field<float>(skill,0x224),ready};
    skill_icon=native_field<int>(skill,0x10);
    skill_pulse=ssc_cooldown::tracker.observe(sample,GetTickCount64(),ssc_cooldown::settings);
    return ready;
}
inline void prepare_skill_alpha(Scope& scope,const unsigned char* stack){
    if(!ssc_cooldown::settings.enabled||editing||skill_pulse<=0||!stack)return;
    int icon;float alpha;std::memcpy(&icon,stack+0x10,4);std::memcpy(&alpha,stack+0x28,4);
    if(icon==skill_icon&&std::isfinite(alpha)&&alpha>=0&&alpha<skill_pulse){scope.alpha_offset=0x28;scope.alpha=skill_pulse;}
    skill_pulse=0;skill_icon=-1;
}
inline void __cdecl with_cup_vitals(uintptr_t object){
 reinterpret_cast<Draw>(game_base+0x3f7250)(object);
 if(ssc_cup_observer::draw_native_vitals)ssc_cup_observer::draw_native_vitals(object);
}
inline void __cdecl hidden_viewer_hud(uintptr_t){}
using TeamRoster=uintptr_t(__cdecl*)(uintptr_t,uintptr_t,uintptr_t,float,unsigned char,unsigned char,unsigned char);
inline uintptr_t __cdecl cup_team_roster(uintptr_t world,uintptr_t result,uintptr_t actor,float alpha,
                                    unsigned char first,unsigned char second,unsigned char third){
 if(ssc_cup_observer::team_view_actor)
  if(const auto followed=ssc_cup_observer::team_view_actor(world))actor=followed;
 return reinterpret_cast<TeamRoster>(game_base+0x23e600)(world,result,actor,alpha,first,second,third);
}
extern "C" void ssc_hud_bridge();
extern "C" __attribute__((used,noinline)) uintptr_t ssc_hud_before(unsigned index,Scope* scope,const unsigned char* stack,uintptr_t actor=0){
    const auto& hook=hooks[index];begin(*scope,hook);
    if(ssc_challenge::blind()&&(hook.blind_alpha||hook.blind_registers)){
      bool conceal=!hook.blind_local;if(hook.blind_local){int local=-1,slot=-2;conceal=actor&&ssc_names::read(actor+0x78,slot)&&ssc_names::read(game_base+ssc_compat::resolve(0xe27698),local)&&local>=0&&slot==local;}
      if(conceal){scope->alpha_offset=hook.blind_alpha;scope->alpha=0;scope->zero_registers=hook.blind_registers;if(hook.blind_registers&16)scope->replacement_vector=reinterpret_cast<uintptr_t>(concealed_build.data());}
    }
    if(hook.item==-5&&ssc_challenge::blind()){
      static thread_local uintptr_t checked_base=0;static thread_local uint64_t checked_at=0;static thread_local bool valid=false;auto now=GetTickCount64();
      if(checked_base!=game_base||!checked_at||now<checked_at||now-checked_at>=1000){checked_base=game_base;checked_at=now;const auto record=game_base+0xe32390;int width=0,height=0,columns=0,rows=0,tile=0;
        valid=ssc_names::read(record+0x24,width)&&ssc_names::read(record+0x28,height)&&ssc_names::read(record+0x2c,columns)&&ssc_names::read(record+0x30,rows)&&ssc_names::read(record+0x34,tile)&&ssc_blind::question_frame(ssc_rpc::native_string(record),width,height,columns,rows,tile)==807;
      }
      if(valid){scope->alpha_offset=0;scope->zero_registers|=32;}
    }
    if(hook.item==-7&&ssc_cup_observer::name_color){
      auto& rgb=scope->rgb;
      scope->tint_badge=ssc_cup_observer::name_color(ssc_names::drawing_actor,rgb[0],rgb[1],rgb[2])!=0;
    }
    if(hook.item==-8&&ssc_cup_observer::mask_local_hud&&ssc_cup_observer::mask_local_hud(6))
      return reinterpret_cast<uintptr_t>(hidden_viewer_hud);
    if(hook.item==-3)capture_queued_rectangle(stack);
    if(hook.call==0x3bec87&&ssc_cup_observer::team_view_actor&&ssc_cup_observer::team_view_actor(0)){
      scope->zero_registers|=16;
      scope->replacement_vector=reinterpret_cast<uintptr_t>(concealed_build.data());
    }
    if(hook.call==0x3be3bc&&ssc_cup_observer::team_view_actor)
      return reinterpret_cast<uintptr_t>(cup_team_roster);
    if(hook.target==0x41db90&&ssc_cup_observer::draw_native_wanted)
      return reinterpret_cast<uintptr_t>(ssc_cup_observer::draw_native_wanted);
    if(hook.call==0x3bd03d&&ssc_cup_observer::draw_native_status)
      return reinterpret_cast<uintptr_t>(ssc_cup_observer::draw_native_status);
    if(hook.call==0x3bd379&&ssc_cup_observer::draw_native_vitals)
      return reinterpret_cast<uintptr_t>(with_cup_vitals);
    if((hook.item==6||hook.item==7)&&ssc_cup_observer::mask_local_hud&&ssc_cup_observer::mask_local_hud(hook.item))
      return reinterpret_cast<uintptr_t>(hidden_viewer_hud);
    if(hook.item==-4)return reinterpret_cast<uintptr_t>(skill_ready_hook);
    // The group fade hook now restores the complete native appearance.
    if(hook.item==3&&diagnostics_draw)return diagnostics_draw;
    return hook.fade?reinterpret_cast<uintptr_t>(fade_hook):game_base+hook.target;
}
extern "C" __attribute__((used,noinline)) void ssc_hud_after(Scope* scope){end(*scope);}
inline bool attach(){
 if(!ssc_compat::supports(2))return false;
 const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
 ssc_challenge::blind_supported=ssc_blind_render::validate(base,[](uintptr_t p,auto& value){return ssc_names::read(p,value);});
 std::vector<unsigned> selected;
 for(unsigned i=0;i<std::size(hooks);++i){
   auto& hook=hooks[i];
   if(hook.call==0x3bd03d){if(!ssc_cup_observer::native_hearts_hook)continue;}
   else if(hook.call==0x3bd379){if(!ssc_cup_observer::native_vitals_supported)continue;}
   else if(hook.call==0x3be3bc){if(!ssc_cup_observer::native_team_supported)continue;}
   else if(hook.item==-7||hook.item==-8){if(!ssc_cup_observer::native_presentation_supported)continue;}
   else if(hook.exact&&!ssc_challenge::blind_supported&&
           !(hook.call==0x3bec87&&ssc_cup_observer::native_team_supported))continue;
   if(!hook.exact){hook.call=ssc_compat::resolve(uint32_t(hook.call));hook.target=ssc_compat::resolve(uint32_t(hook.target));}
   selected.push_back(i);
 }
 for(auto i:selected){const auto& hook=hooks[i];auto p=reinterpret_cast<const unsigned char*>(base+hook.call);int32_t relative;std::memcpy(&relative,p+1,4);if(p[0]!=0xe8||base+hook.call+5+relative!=base+hook.target)return false;}
 static_assert(std::size(hooks)*32<=4096,"HUD bridge capacity");unsigned char* bridge=nullptr;
 for(uintptr_t d=0x10000;d<0x60000000&&!bridge;d+=0x10000)bridge=static_cast<unsigned char*>(VirtualAlloc(reinterpret_cast<void*>((base+d)&~uintptr_t(0xffff)),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
 if(!bridge)return false;
 const uintptr_t entry=reinterpret_cast<uintptr_t>(ssc_hud_bridge);
 for(unsigned i=0;i<std::size(hooks);++i){auto p=bridge+i*32;p[0]=0x41;p[1]=0xba;std::memcpy(p+2,&i,4);const unsigned char jump[]={0xff,0x25,0,0,0,0};std::memcpy(p+6,jump,6);std::memcpy(p+12,&entry,8);}
 DWORD old;if(!VirtualProtect(bridge,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(bridge,0,MEM_RELEASE);return false;}FlushInstructionCache(GetCurrentProcess(),bridge,4096);
 DWORD protection[std::size(hooks)]{};size_t acquired=0;
 for(auto i:selected){if(!VirtualProtect(reinterpret_cast<void*>(base+hooks[i].call),5,PAGE_EXECUTE_READWRITE,&protection[i])){while(acquired){auto j=selected[--acquired];DWORD ignored;VirtualProtect(reinterpret_cast<void*>(base+hooks[j].call),5,protection[j],&ignored);}VirtualFree(bridge,0,MEM_RELEASE);return false;}++acquired;}
 game_base=base;
 for(auto i:selected){int32_t rel=static_cast<int32_t>(reinterpret_cast<uintptr_t>(bridge+i*32)-(base+hooks[i].call+5));std::memcpy(reinterpret_cast<void*>(base+hooks[i].call+1),&rel,4);FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(base+hooks[i].call),5);}
 while(acquired){auto i=selected[--acquired];DWORD ignored;VirtualProtect(reinterpret_cast<void*>(base+hooks[i].call),5,protection[i],&ignored);}return true;
}
}
