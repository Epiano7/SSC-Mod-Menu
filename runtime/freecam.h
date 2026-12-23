#pragma once
#include "challenge_modes.h"
#include "performance_metrics.h"
#include "creator_controls.h"
#include "first_person_core.h"
#include "first_person_presentation.h"
#include "render_dispatch.h"
#include "freecam_state.h"
#include "freecam_camera.h"
#include "freecam_capture.h"
#include "freecam_ground.h"
#include <future>
#include <chrono>
namespace ssc_freecam {
inline State state;
inline bool hide_shadows=false;
inline bool hide_all_gui=false;
inline bool clean_view(){return state.active&&(hide_all_gui||capture::session.active());}
inline bool attached=false,hide_hud=false,fly=false,focus_suspended=false;
inline Camera camera;
inline bool fps=false,ground_supported=false;
inline float eye_height=24.f,capture_fov=75.f;
// Zero retains the native/expanded far distance. Optional shorter distances
// are explicit scenery clipping, not a change to simulation or network state.
inline int draw_distance=0;
inline float fly_speed=1200;
inline float& selected_speed(){return fly?fly_speed:state.speed;}
inline float speed_limit(){return fly?12000.f:600.f;}
inline float speed_step(){return fly?10.f:1.f;}
inline float frame_seconds(){static LARGE_INTEGER previous{},frequency{};LARGE_INTEGER current{};if(!frequency.QuadPart)QueryPerformanceFrequency(&frequency);if(!QueryPerformanceCounter(&current)||!frequency.QuadPart)return 0;double dt=previous.QuadPart?double(current.QuadPart-previous.QuadPart)/frequency.QuadPart:0;previous=current;return dt>=0&&dt<=.5?float(dt):0.f;}
inline Vec3 pan_origin{};inline float pan_x=0,pan_y=0;inline std::array<float,16> saved_projection{};
inline HWND mouse_window=nullptr;inline POINT mouse_center{},saved_cursor{};inline RECT saved_clip{};inline HCURSOR saved_shape=nullptr;
inline bool raw_mouse=false,had_raw_mouse=false,absolute_seen=false;inline LONG absolute_x=0,absolute_y=0;inline RAWINPUTDEVICE saved_raw_mouse{};
inline bool bounds_saved=false;inline float saved_bounds[4]{};
inline bool keys[256]{};
inline int slow_key=VK_F6,photo_key=VK_F8,capture_key=VK_F9;
inline bool photo_enabled=false,photo_frozen=false,hide_diagnostics=false;
using TimeScale=float(*)(uintptr_t,unsigned char);inline TimeScale native_time_scale=nullptr;
inline bool slow_toggle=false,slow_latched=false;
inline bool valid_slow_key(int key){return (key>=VK_F1&&key<=VK_F12)||(key>='A'&&key<='Z'&&key!='W'&&key!='A'&&key!='S'&&key!='D'&&key!='Q'&&key!='E')||(key>='0'&&key<='9');}
inline bool slowing(){return state.active&&(slow_toggle?slow_latched:keys[slow_key]);}
inline uintptr_t base=0;
inline uintptr_t observed_context=0,pending_actor=0,pending_world=0;
inline uint64_t pending_since=0;
inline const wchar_t* entry_status=L"";
inline uint64_t notice_until=0;
inline bool reject(uint64_t now,const wchar_t* message){entry_status=message;notice_until=now+3500;return false;}
using SpectatorRequest=void(*)(uintptr_t);
inline SpectatorRequest native_spectator_request=nullptr;
using Center=float*(*)(uintptr_t,float*);
using Hud=void(*)(uintptr_t);
inline Center original_center=nullptr;
inline Hud original_hud=nullptr;
template<class T> bool read(uintptr_t p,T& value){MEMORY_BASIC_INFORMATION m{};if(!p||!VirtualQuery(reinterpret_cast<void*>(p),&m,sizeof m)||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))||p<reinterpret_cast<uintptr_t>(m.BaseAddress)||sizeof(T)>m.RegionSize-(p-reinterpret_cast<uintptr_t>(m.BaseAddress)))return false;std::memcpy(&value,reinterpret_cast<void*>(p),sizeof(T));return true;}
inline std::optional<capture::Surface> floor_at(float x,float y){uintptr_t map=0;if(!ground_supported||!read(base+0xdf65d8,map))return std::nullopt;return capture::terrain(map,x,y,[](uintptr_t address,auto& value){return read(address,value);});}
inline void limit_floor(){auto surface=floor_at(camera.eye.x,camera.eye.y);if(surface)camera.eye.z=std::max(camera.eye.z,surface->z+eye_height);}
inline void wheel(float steps,bool fine){if(capture::session.active())return;if(fps){capture_fov=std::clamp(capture_fov-steps*(fine?1.f:5.f),20.f,100.f);}else camera.wheel(steps,fine,fly);}
inline void mouse_look(float dx,float dy){
 if(!ssc_fp::live){if(!capture::session.active())camera.look(dx,dy);return;}
 if(ssc_fp::selecting||(!dx&&!dy))return;
 const float rate=ssc_fp::aim.speed();
 ssc_fp::view.look(dx*rate,dy*rate,ssc_fp::settings);
 if(ssc_fp::vehicle){
  ssc_fp::chase.looked=ssc_perf::clock_ms();
  ssc_fp::Chase::limit(ssc_fp::view);
 }
}
inline bool spectator(){int mode=-1;return read(state.actor+0x8a0,mode)&&mode==3;}
// +6a39 means a transport exists, not that the session has other players.
// Native pause logic also uses local authority (+6a38), dedicated-server
// state (+120), solo/campaign (+2d2) and human count (+160). The count is
// incremented only for actor kind 0 at 2dc508, excluding bots (kind 1).
// Campaign alone is insufficient: co-op and remote clients stay restricted.
inline bool singleplayer(){
 unsigned char host=0,transport=1,dedicated=1,solo=0,survival=0;int humans=0,mode=-1;
 if(!state.world||!read(state.world+0x6a38,host)||!read(state.world+0x6a39,transport)||!read(state.world+0x120,dedicated)||!read(state.world+0x2d2,solo)||!read(state.world+0x160,humans)||!read(state.world+0x485,survival)||!read(state.world+0x128,mode))return false;
 return host==1&&dedicated==0&&humans==1&&(transport==0||solo==1||(mode==6&&survival==1));
}
inline bool dead(){float health=1;return state.actor&&read(state.actor+0x13a4,health)&&std::isfinite(health)&&health<=0;}
inline bool permitted(){return singleplayer()||spectator()||dead();}
inline bool toggle_photo(uint64_t now){
 if(!state.active||!photo_enabled)return false;
 if(!singleplayer())return reject(now,L"Photo freeze is available only in offline single-player.");
 photo_frozen=!photo_frozen;return true;
}
inline float time_scale(uintptr_t world,unsigned char update){
 float native=native_time_scale(world,update);uintptr_t current=0;
 return state.active&&((photo_enabled&&photo_frozen)||capture::session.active())&&world==state.world&&read(base+0xdf65d0,current)&&current==world&&singleplayer()?0.f:native;
}
inline bool request_start(uint64_t now){
 if(fps&&!ground_supported)return reject(now,L"FPS terrain camera unavailable for this build.");
 if(fps)fly=true;
 if(!attached||!state.ready||now<state.seen||now-state.seen>500)return reject(now,L"Freecam unavailable: no active session.");
 uintptr_t actor=0,world=0;int local=-1,slot=-2,kind=-1;unsigned char active=0;
 if(!read(observed_context,actor)||actor!=state.actor||!read(base+0xdf65d0,world)||world!=state.world||!read(world+0x6b98,local)||!read(actor+0x78,slot)||slot!=local||slot<0||!read(actor+0x7dc,kind)||kind!=0||!read(actor+0x81,active)||!active)return reject(now,L"Freecam unavailable: local player not ready.");
 if(!permitted())return reject(now,L"Freecam requires death or spectator mode in multiplayer.");
 camera.reset();slow_latched=false;focus_suspended=false;entry_status=L"";notice_until=0;return state.start(now);
}
inline bool register_mouse(HWND window){
 UINT count=0;if(GetRegisteredRawInputDevices(nullptr,&count,sizeof(RAWINPUTDEVICE))==UINT(-1)||count>256)return false;
 std::vector<RAWINPUTDEVICE> devices(count);if(count&&GetRegisteredRawInputDevices(devices.data(),&count,sizeof(RAWINPUTDEVICE))==UINT(-1))return false;
 absolute_seen=false;had_raw_mouse=false;for(const auto& d:devices)if(d.usUsagePage==1&&d.usUsage==2){saved_raw_mouse=d;had_raw_mouse=true;}
 RAWINPUTDEVICE d{1,2,0,window};raw_mouse=RegisterRawInputDevices(&d,1,sizeof d)!=FALSE;return raw_mouse;
}
inline bool restore_mouse_registration(){if(!raw_mouse)return true;RAWINPUTDEVICE d=had_raw_mouse?saved_raw_mouse:RAWINPUTDEVICE{1,2,RIDEV_REMOVE,nullptr};if(!RegisterRawInputDevices(&d,1,sizeof d))return false;raw_mouse=false;return true;}
inline void release_mouse(){if(mouse_window){restore_mouse_registration();ClipCursor(&saved_clip);if(GetForegroundWindow()==mouse_window){SetCursorPos(saved_cursor.x,saved_cursor.y);SetCursor(saved_shape);}mouse_window=nullptr;}}
inline void restore_bounds(){if(bounds_saved&&base){std::memcpy(reinterpret_cast<void*>(base+0xfbde68),saved_bounds,sizeof saved_bounds);bounds_saved=false;}}
inline void stop(){capture::session.cancel();photo_frozen=false;focus_suspended=false;slow_latched=false;state.stop();pending_since=0;pending_actor=pending_world=0;entry_status=L"";camera.reset();release_mouse();restore_bounds();ssc_creator::freecam_hide=false;}
inline bool start(uint64_t now){camera.reset();return state.start(now);}
inline bool select_mode(int mode){
 bool target_fps=mode==2,target_fly=mode!=0;
 if(target_fps&&!ground_supported)return reject(GetTickCount64(),L"FPS terrain camera unavailable for this build.");
 if(capture::session.active())return false;
 if(state.active&&camera.seeded){
  if(target_fps)limit_floor();
  else if(!target_fly){pan_origin=camera.eye;pan_x=state.x;pan_y=state.y;camera.zoom=1;}
 }
 fps=target_fps;fly=target_fly;return true;
}

inline void capture_mouse(HWND window,bool menu){
 if(((!state.active||!fly)&&!ssc_fp::live)||menu||!window||GetForegroundWindow()!=window){release_mouse();return;}
 RECT r{};if(!GetClientRect(window,&r)||r.right<=0||r.bottom<=0){stop();return;}
 POINT origin{0,0};ClientToScreen(window,&origin);RECT clip{origin.x,origin.y,origin.x+r.right,origin.y+r.bottom};
 if(!mouse_window){if(!GetCursorPos(&saved_cursor)||!GetClipCursor(&saved_clip)||!register_mouse(window)){stop();return;}saved_shape=GetCursor();mouse_window=window;mouse_center={r.right/2,r.bottom/2};SetCursorPos(origin.x+mouse_center.x,origin.y+mouse_center.y);}
 mouse_center={r.right/2,r.bottom/2};if(!ssc_fp::live)ClipCursor(&clip);SetCursor(nullptr);
}
inline void raw_motion(LPARAM lp){
 if(!raw_mouse||!mouse_window||capture::session.active())return;
 RAWINPUT input{};UINT size=sizeof input;UINT got=GetRawInputData(reinterpret_cast<HRAWINPUT>(lp),RID_INPUT,&input,&size,sizeof(RAWINPUTHEADER));
 if(got==UINT(-1)||got<sizeof(RAWINPUTHEADER)+sizeof(RAWMOUSE)||input.header.dwType!=RIM_TYPEMOUSE)return;
 if(input.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE){
  LONG x=input.data.mouse.lLastX,y=input.data.mouse.lLastY;
  if(absolute_seen){bool desktop=(input.data.mouse.usFlags&MOUSE_VIRTUAL_DESKTOP)!=0;float dx=float(x-absolute_x)*GetSystemMetrics(desktop?SM_CXVIRTUALSCREEN:SM_CXSCREEN)/65535.f,dy=float(y-absolute_y)*GetSystemMetrics(desktop?SM_CYVIRTUALSCREEN:SM_CYSCREEN)/65535.f;mouse_look(dx,dy);}
  absolute_x=x;absolute_y=y;absolute_seen=true;
 }else {absolute_seen=false;mouse_look(float(input.data.mouse.lLastX),float(input.data.mouse.lLastY));}
}
// Use the current game-owned OpenAL context only, with no device or mixer changes.
struct Ear {
    using Current=void*(*)();
    using Get=void(*)(int,float*);
    using Set=void(*)(int,const float*);
    Current current=nullptr;Get get=nullptr;Set set=nullptr;
    void* saved=nullptr;
    std::array<float,6> prior{};
    void sync(bool active){
        if(!active&&!saved)return;
        if(!current){
            auto al=GetModuleHandleW(L"openal32_x64.dll");if(!al)return;
            get=reinterpret_cast<Get>(GetProcAddress(al,"alGetListenerfv"));
            set=reinterpret_cast<Set>(GetProcAddress(al,"alListenerfv"));
            current=reinterpret_cast<Current>(GetProcAddress(al,"alcGetCurrentContext"));
        }
        if(!current||!get||!set)return;
        auto ctx=current();if(!ctx)return;
        if(saved!=ctx)saved=nullptr;
        if(!active){
            if(saved)set(0x100f,prior.data());
            saved=nullptr;return;
        }
        if(!saved){
            get(0x100f,prior.data());
            for(float k:prior)if(!std::isfinite(k))return;
            if((prior[0]==0&&prior[1]==0&&prior[2]==0)||(prior[3]==0&&prior[4]==0&&prior[5]==0))return;
            saved=ctx;
        }
        const auto direction=ssc_fp::orientation(ssc_fp::view);
        set(0x100f,direction.data());
    }
};
inline Ear ear;
#include "first_person_horizon.h"
#include "first_person_runtime.h"
// Called at the final translation of each world render pass, before native
// inverse-view caches are calculated. Never affects menu/portrait transforms.
// Paint in the map pass (1f38b1). The later actor pass may already have cleared depth.
inline void apply_view(float x,float y,float z,bool mainWorld){
 glTranslatef(x,y,z);if(player_view::render(mainWorld))return;
 if(!state.active){ssc_challenge::world_view();return;}
 GLfloat m[16]{},projection[16]{};glGetFloatv(GL_MODELVIEW_MATRIX,m);glGetFloatv(GL_PROJECTION_MATRIX,projection);camera.projection(projection[0],projection[5]);
 if(!camera.seeded){if(!camera.seed(m)){stop();return;}if(fps)limit_floor();pan_origin=camera.eye;pan_x=state.x;pan_y=state.y;std::copy(projection,projection+16,saved_projection.begin());}
 // A followed player can jump or change the native zoom. Both view and
 // projection belong to the free camera until exit, never to that player.
 std::copy(saved_projection.begin(),saved_projection.end(),projection);
 if(!fly){camera.eye=pan_origin+Vec3{state.x-pan_x,state.y-pan_y,0};float distance=std::abs(pan_origin.z);camera.eye=camera.eye+camera.back*(distance*(camera.zoom-1));}
 // Keep the working 3D projection and its axis signs; lens zoom only scales it.
 if(fps){float lens=std::tan(75.f*.00872664626f)/std::tan(capture_fov*.00872664626f);projection[0]*=lens;projection[5]*=lens;}

 Camera rendered_camera=camera;capture::session.view(rendered_camera,projection);
 auto matrix=rendered_camera.matrix();glLoadMatrixf(matrix.data());
 glMatrixMode(GL_PROJECTION);glLoadMatrixf(projection);glMatrixMode(GL_MODELVIEW);
 // Preserve native near-plane precision: the old .5-to-1,000,000 range
 // introduced depth fighting even at normal zoom.
 if(projection[11]==-1.f&&projection[15]==0.f){float near_plane=projection[14]/(projection[10]-1),far_plane=projection[14]/(projection[10]+1);
  float wanted=fly?std::max(far_plane,std::hypot(state.max_x,state.max_y)+std::sqrt(dot(camera.eye,camera.eye))):far_plane*std::max(1.f,camera.zoom);
  if(fly&&draw_distance>0)wanted=std::max(near_plane+1.f,float(draw_distance));
  if(std::isfinite(wanted)&&near_plane>0&&wanted>near_plane&&wanted!=far_plane){projection[10]=-(wanted+near_plane)/(wanted-near_plane);projection[14]=-2*wanted*near_plane/(wanted-near_plane);glMatrixMode(GL_PROJECTION);glLoadMatrixf(projection);glMatrixMode(GL_MODELVIEW);}
 }
 if(base&&(fly||camera.zoom>1.f)){if(!bounds_saved){std::memcpy(saved_bounds,reinterpret_cast<void*>(base+0xfbde68),sizeof saved_bounds);bounds_saved=true;}
  float bounds[4];if(fly){bounds[0]=-256;bounds[1]=-256;bounds[2]=state.max_x+512;bounds[3]=state.max_y+512;rendered_camera.visible_bounds(projection,state.max_x,state.max_y,bounds);}
  else {bounds[0]=state.x+(saved_bounds[0]-state.x)*camera.zoom;bounds[1]=state.y+(saved_bounds[1]-state.y)*camera.zoom;bounds[2]=saved_bounds[2]*camera.zoom;bounds[3]=saved_bounds[3]*camera.zoom;}
  std::memcpy(reinterpret_cast<void*>(base+0xfbde68),bounds,sizeof bounds);
 }
}
inline float* center(uintptr_t context,float* output){
 observed_context=context;
 restore_bounds();auto result=original_center(context,output);uintptr_t actor=0,world=0,map=0;int width=0,height=0;
 bool valid=read(context,actor)&&read(base+0xdf65d0,world)&&read(base+0xdf65d8,map)&&read(map+0x98,width)&&read(map+0x9c,height)&&width>0&&height>0&&width<=10000&&height<=10000;
 if(focus_suspended&&actor==state.actor&&world==state.world)state.seen=GetTickCount64();
 state.observe(valid?actor:0,valid?world:0,output[0],output[1],float(width)*32,float(height)*32,GetTickCount64());
 if(state.active&&!permitted())stop();
 if(!state.active){photo_frozen=false;slow_latched=false;camera.reset();if(!ssc_fp::live)release_mouse();}
 ssc_creator::freecam_hide=state.active||(ssc_fp::live&&!ssc_fp::selecting);
 if(state.active){output[0]=fly&&camera.seeded?camera.eye.x:state.x;output[1]=fly&&camera.seeded?camera.eye.y:state.y;}return result;
}
inline void APIENTRY view(float x,float y,float z){apply_view(x,y,z,false);}
inline void APIENTRY world_view(float x,float y,float z){apply_view(x,y,z,true);}
inline void (*first_person_pass)()=nullptr;
inline void hud(uintptr_t context){restore_bounds();if(ssc_fp::live&&first_person_pass)first_person_pass();if(clean_view()||(state.active&&hide_hud)){ssc_creator::WriteMask mask;original_hud(context);}else original_hud(context);}
inline void poll_entry(uint64_t now){
 if(pending_since){
  if(state.actor!=pending_actor||state.world!=pending_world||!state.ready||now<state.seen||now-state.seen>500||now<pending_since||now-pending_since>5000){pending_since=0;entry_status=L"Spectator switch was not confirmed. Try the game menu.";}
  else if(spectator()){pending_since=0;camera.reset();if(state.start(now))entry_status=L"";}
 }
}
inline void tick(uint64_t now,bool menu,HWND window=nullptr,float precise_dt=-1){
 if(capture::session.active()){if(menu||focus_suspended||!state.active||!singleplayer()||state.world!=capture::session.world||state.actor!=capture::session.actor||now-capture::session.started>10000)capture::session.cancel();else {state.last=now;return;}}
 if(focus_suspended){state.last=now;release_mouse();return;}
 poll_entry(now);
 float speed=state.speed;float scale=slowing()&&!menu?.1f:1.f;state.speed=speed*scale;
 auto previous=state.last;state.tick(now,fly?0.f:float(keys['D']||keys[VK_RIGHT])-float(keys['A']||keys[VK_LEFT]),fly?0.f:float(keys['S']||keys[VK_DOWN])-float(keys['W']||keys[VK_UP]),menu,precise_dt);state.speed=speed;
 if(state.active&&fly&&!menu){float dt=precise_dt>=0?precise_dt:float(now-previous)/1000;float side=float(keys['D']||keys[VK_RIGHT])-float(keys['A']||keys[VK_LEFT]),forward=float(keys['W']||keys[VK_UP])-float(keys['S']||keys[VK_DOWN]);
 float rise=float(keys[VK_SPACE])-float(keys[VK_SHIFT]||keys[VK_LSHIFT]||keys[VK_RSHIFT]);
 if(fps)capture::floor_flight(camera,side,forward,rise,fly_speed*scale*dt,eye_height,[](float x,float y){return floor_at(x,y);});
 else camera.move(side,forward,rise,fly_speed*scale*dt);}

 if(!state.active){photo_frozen=false;slow_latched=false;camera.reset();restore_bounds();}
 if(!ssc_fp::live)capture_mouse(window,menu);
 ssc_creator::freecam_hide=state.active;
}
inline void suspend_focus(){player_view::pause();capture::session.cancel();focus_suspended=true;release_mouse();slow_latched=false;std::fill(std::begin(keys),std::end(keys),false);}
inline void resume_focus(){focus_suspended=false;state.last=GetTickCount64();if(state.ready)state.seen=state.last;}
inline void lose_focus(){player_view::end();stop();std::fill(std::begin(keys),std::end(keys),false);}
inline bool key(UINT message,WPARAM key,bool menu){
 if(key>=256)return false;
 bool down=message==WM_KEYDOWN||message==WM_SYSKEYDOWN,up=message==WM_KEYUP||message==WM_SYSKEYUP;
 if(!down&&!up)return false;
 if(up){bool was=keys[key];keys[key]=false;return !menu&&(state.active||was);}
 if(menu){keys[key]=false;return false;}
 if(state.active){if(int(key)==capture_key&&!keys[key]){if(!fly||!singleplayer()||!camera.seeded)reject(GetTickCount64(),L"Location capture requires 3D Freecam in single-player.");else if(!capture::session.begin(camera,state.actor,state.world,GetTickCount64()))reject(GetTickCount64(),L"Capture already in progress. Please wait.");else {capture::session.package.manifest["ground_verified"]=false;capture::session.package.manifest["terrain_floor_limit_enabled"]=fps;capture::session.package.manifest["eye_height_native_units"]=fps?capture::Json(eye_height):capture::Json(nullptr);capture::session.package.manifest["map_extent_native_units"]={state.max_x,state.max_y};}}if(int(key)==photo_key&&photo_enabled&&!keys[key])toggle_photo(GetTickCount64());if(int(key)==slow_key&&slow_toggle&&!keys[key])slow_latched=!slow_latched;keys[key]=true;return true;}
 return keys[key]; // Ignore held-key repeats after exiting until its release.
}
// Replace only the paired billboard rotations, retaining native translation,
// scale, visibility decisions and matrix push/pop. Pan remains entirely native.
inline bool billboard_active(){return ssc_fp::live||(state.active&&fly&&camera.seeded);}
inline void APIENTRY billboard_yaw(float angle,float x,float y,float z){if(!billboard_active())glRotatef(angle,x,y,z);}
inline void APIENTRY billboard_pitch(float angle,float x,float y,float z){
 // Native callers push a matrix around each label assembly. Collapse only
 // that assembly, including its bars/icons, until the caller's matching pop.
 // No world geometry, gameplay state or persistent GL write mask is changed.
 if(clean_view()){glScalef(0,0,0);return;}
 if(!billboard_active()){glRotatef(angle,x,y,z);return;}
 // Parent objects can add their own tilt. Remove the complete current
 // rotation, not just the camera's rotation, keeping the anchor and scale.
 float m[16];glGetFloatv(GL_MODELVIEW_MATRIX,m);
 const float size=ssc_fp::live?ssc_fp::label_scale(m[14]/ssc_fp::aim.magnification(),float(ssc_fp::settings.fov)):1.f;
 for(int col=0;col<3;++col){float scale=size*std::sqrt(m[col*4]*m[col*4]+m[col*4+1]*m[col*4+1]+m[col*4+2]*m[col*4+2]);for(int row=0;row<3;++row)m[col*4+row]=col==row?scale:0;}
 glLoadMatrixf(m);
}
// Only the local actor's no-world-target notifications should follow the view.
// SSC also uses these passes for other actors and for explicit impact points.
inline bool actor_origin=false;
inline int notice_row=0,reward_row=0;
inline void APIENTRY notice_place(float x,float y,float z){
    actor_origin=false;
    if(ssc_fp::live&&ssc_fp::actor){
        Vec3 point{};
        actor_origin=read(ssc_fp::actor+0x2ca0,point)&&point.x==x&&point.y==y;
    }
    glTranslatef(x,y,z);
}
template<bool Reward> inline void APIENTRY notice_pitch(float angle,float x,float y,float z){
    bool local=actor_origin;actor_origin=false;
    if(local&&ssc_fp::live){
        float m[16],p[16];glGetFloatv(GL_MODELVIEW_MATRIX,m);glGetFloatv(GL_PROJECTION_MATRIX,p);
        auto& row=Reward?reward_row:notice_row;
        if(ssc_fp::status_plane(m,p,row,Reward)){++row;glLoadMatrixf(m);return;}
    }
    billboard_pitch(angle,x,y,z);
}
using Listener3f=void(*)(int,float,float,float);inline Listener3f native_listener=nullptr;
inline Vec3 listening_position(float x,float y,float z){
 if(ssc_fp::live)return player_view::anchor;
 if(!state.active)return{x,y,z};
 if(fly&&camera.seeded)return camera.eye;
 return{state.x,state.y,z};
}
inline void listener(int property,float x,float y,float z){
 if(property==0x1004){auto point=listening_position(x,y,z);x=point.x;y=point.y;z=point.z;
  // The sound distance checks share these listener coordinates with OpenAL.
  float position[]={x,y,z};std::memcpy(reinterpret_cast<void*>(base+0xe13508),position,sizeof position);
 }
 native_listener(property,x,y,z);
 if(property==0x1004)ear.sync(ssc_fp::live);
}
using Scene=void(*)();inline Scene native_scene=nullptr;
inline void scene(){
 notice_row=reward_row=0;actor_origin=false;
 // This is the native render-only Shadows switch, scoped to one world draw.
 // Restore it even when Freecam stops during that draw; never save game config.
 auto flag=reinterpret_cast<unsigned char*>(base+0xfbdb9d);
 const unsigned char previous=*flag;
 const bool chaos_view=!ssc_fp::live&&!state.active&&ssc_challenge::active()&&ssc_challenge::view_supported&&(ssc_challenge::chaos.effects[5]||ssc_challenge::chaos.effects[6]);
 std::array<float,16> prior_projection{};const bool restore_projection=chaos_view||ssc_fp::live;
 if(restore_projection){glGetFloatv(GL_PROJECTION_MATRIX,prior_projection.data());ssc_challenge::view_output_valid=false;}
 const bool hidden=(state.active&&hide_shadows)||(ssc_fp::live&&ssc_fp::settings.hide_shadows);
 if(hidden)*flag=0;
 {
  ssc_perf::Scope world_time(ssc_perf::fp_world,ssc_fp::live);
  ssc_perf::Scope drive_time(ssc_perf::fp_drive,ssc_fp::live&&ssc_fp::vehicle);
  native_scene();
 }
 if(restore_projection){GLint mode=GL_MODELVIEW;glGetIntegerv(GL_MATRIX_MODE,&mode);glMatrixMode(GL_PROJECTION);glLoadMatrixf(prior_projection.data());glMatrixMode(mode);ssc_challenge::view_output_valid=false;}
 if(hidden)*flag=previous;
}
using DebugDraw=void(*)(uintptr_t,uintptr_t,uintptr_t,int);inline DebugDraw native_debug=nullptr;
inline void debug_draw(uintptr_t a,uintptr_t b,uintptr_t c,int d){if(clean_view()||(state.active&&hide_diagnostics)){ssc_creator::WriteMask mask;native_debug(a,b,c,d);}else native_debug(a,b,c,d);}
// The native navigation layer calculates a screen-space angle from two projections.
// Keep the original radius so normal visibility thresholds and distance formatting
// still apply. This call is scoped to the destination, never the aiming projection.
struct ScreenPoint{float x,y;};
using ProjectPoint=ScreenPoint*(*)(uintptr_t,ScreenPoint*,float,float,float,unsigned char);
inline ProjectPoint project_point=nullptr;
inline ScreenPoint* objective(uintptr_t scene_ptr,ScreenPoint* dst,float x,float y,float z,unsigned char mode){
    auto result=project_point(scene_ptr,dst,x,y,z,mode);
    if(!ssc_fp::live||!dst||dst!=result)return result;
    int width=0,height=0;
    if(!read(base+0xfbdc80,width)||!read(base+0xfbdc84,height)||width<100||height<100||width>32768||height>32768)return result;
    const auto pos=player_view::anchor;
    float right=0,down=0;
    if(!ssc_fp::bearing(ssc_fp::view,x-pos.x,y-pos.y,right,down))return result;
    float radius=std::hypot(dst->x-width*.5f,dst->y-height*.5f);
    if(!std::isfinite(radius)||radius>1.e7f)return result;
    dst->x=width*.5f+right*radius;dst->y=height*.5f+down*radius;
    return result;
}
// Let SSC advance its model and attachments even when drawing inside the
// local mesh. Mask only that actor, with no near-plane change to scenery.
using BodyPass=void(*)(uintptr_t,uintptr_t,float,float,float,unsigned char,unsigned char,unsigned char,float,float);
inline void player_body(uintptr_t actor,uintptr_t scene,float x,float y,float z,
                        unsigned char a,unsigned char b,unsigned char c,float u,float v){
    auto render_body=reinterpret_cast<BodyPass>(base+0x839770);
    if(ssc_fp::live&&!ssc_fp::vehicle&&actor&&actor==ssc_fp::actor&&actor==state.actor&&
       ssc_fp::world==state.world&&player_view::allowed()){
        ssc_creator::WriteMask mask;
        render_body(actor,scene,x,y,z,a,b,c,u,v);
    }else render_body(actor,scene,x,y,z,a,b,c,u,v);
}
// All added transforms are local to an SSC matrix push/pop pair. Preserve
// the original camera rotations for top-down play and the separate Freecam.
inline void APIENTRY panel_yaw(float a,float x,float y,float z){
 if(!ssc_fp::live)glRotatef(a,x,y,z);
}
inline void APIENTRY panel_pitch(float a,float x,float y,float z){
 if(ssc_fp::live)billboard_pitch(a,x,y,z);else glRotatef(a,x,y,z);
}
// Overhead vitals use a separate call from the local bottom HUD. Retain the
// native pass and suppress just its billboard, including airborne frames.
inline bool local_vitals=false;
using VitalsPass=void(*)(uintptr_t,float,unsigned char,uintptr_t,unsigned char);
inline void vitals_pass(uintptr_t who,float alpha,unsigned char flag,uintptr_t ctx,unsigned char opt){
 const bool saved=local_vitals;
 local_vitals=ssc_fp::local_label(who)&&who==state.actor&&ssc_fp::world==state.world;
 reinterpret_cast<VitalsPass>(base+0x859220)(who,alpha,flag,ctx,opt);
 local_vitals=saved;
}
inline void APIENTRY vitals_pitch(float a,float x,float y,float z){
 if(local_vitals&&ssc_fp::live){glScalef(0,0,0);return;}
 billboard_pitch(a,x,y,z);
}
// SSC takes a snapshot of a plain shot's local cursor here. For other
// players, explicit skill targets, throws and the overhead camera the
// original value is always passed through. Never write to the actor.
inline void copy_local_cursor(uintptr_t queue,const Vec3* source){
    using Copy=void(*)(uintptr_t,const Vec3*);
    auto actor=ssc_fp::actor;
    float target[3]{};
    if(ssc_fp::live&&actor&&queue==actor+0x2a10&&reinterpret_cast<uintptr_t>(source)==actor+0x292c){
        uintptr_t begin=0,end=0;int slot=-1;
        if(read(actor+0x12a0,begin)&&read(actor+0x12a8,end)&&begin&&end>=begin&&
           (end-begin)%0x758==0&&(end-begin)/0x758<=16&&read(actor+0x28fc,slot)&&
           slot>=0&&uintptr_t(slot)<(end-begin)/0x758&&
           player_view::shot_point(actor,begin+uintptr_t(slot)*0x758,target)){
            const Vec3 cursor{target[0],target[1],target[2]};
            reinterpret_cast<Copy>(base+0x1ec40)(queue,&cursor);
            return;
        }
    }
    reinterpret_cast<Copy>(base+0x1ec40)(queue,source);
}
#include "first_person_world.h"
inline bool matches(const unsigned char* b,size_t size){
 if(size<0xa139f5)return false;
 // World light sprites and their shared quad writer, including all seven direct calls.
 if(ssc_creator::hash(b+0x31fe40,0x2148)!=0x7e216319cca25669ULL)return false;
 if(ssc_creator::hash(b+0x1c51e0,0x24d)!=0x8492f1e35785b69fULL)return false;
 if(ssc_creator::hash(b+0x7c2f60,0x50)!=0x4331324a7a71655aULL||
    ssc_creator::hash(b+0x84fdd5,0x718)!=0xe8c4b953a9a1b4faULL||
    ssc_creator::hash(b+0x7d9c10,0xc6)!=0x578a4a950e190fceULL)return false;
 if(ssc_creator::hash(b+0x33a9cf,0x22)!=0xd2dcb36442d6e694ULL)return false;
 if(ssc_creator::hash(b+0x782980,0x2e5)!=0xc2e4078e4f19b584ULL)return false;
 if(ssc_creator::hash(b+0x5941aa,0x2c)!=0x29951eccc6adb3caULL)return false;
 if(ssc_creator::hash(b+0x594430,0x2b)!=0xb9b258248d1ba63aULL)return false;
 if(ssc_creator::hash(b+0x596d1a,0x32)!=0xca5ac799b4bb270aULL)return false;
 if(ssc_creator::hash(b+0xa132eb,0x4d)!=0xcdddd9bf04369bf5ULL)return false;
 if(ssc_creator::hash(b+0x7fc27f,0x13)!=0xbe31b0b18e07050cULL||
    ssc_creator::hash(b+0x1ec40,0x98)!=0xd4ec9db224b1c9c5ULL)return false;
 struct Panel{uint32_t yaw,pitch;uint64_t expected;};
 static constexpr Panel panels[]={
  {0x59463d,0x594654,0x458b30a188819ef6ULL},
  {0x595286,0x5952a0,0x2e56aa709a0500ULL},
  {0x598c66,0x598c7d,0xade5764d95726a4bULL},
  {0x598fd7,0x598fef,0x632dfed244976f8fULL},
  {0x5993a0,0x5993b8,0xda237bbb39328802ULL},
  {0x850f13,0x850f2c,0x637550820d91fe18ULL},
  {0x854108,0x854120,0xd0515f5b2e041753ULL},
  {0x85442e,0x854446,0x31d5a7610e7096dcULL},
  {0x8548c4,0x8548db,0x9b53d6689d1256adULL},
  {0x854d86,0x854d9e,0x97396d117d66fbbdULL},
  {0x85ddbf,0x85ddd7,0x6623687252039ee3ULL},
  {0x9ed31e,0x9ed338,0x96af901c8a4bbdd5ULL},
  {0x9ed6ad,0x9ed6c6,0xa8e8417373e00e09ULL},
  {0x9ed9ed,0x9eda06,0xdeb4847ab0985a86ULL},
  {0x9edd05,0x9edd1f,0xcfb0bf2ad2e4a908ULL},
  {0xa139d8,0xa139ef,0x7fc8a575ee31c3fbULL},
 };
 for(auto p:panels){
  if(ssc_creator::hash(b+p.yaw-12,p.pitch-p.yaw+18)!=p.expected)return false;
  for(auto site:{p.yaw,p.pitch}){
   int32_t d=0;std::memcpy(&d,b+site+2,4);
   if(b[site]!=0xff||b[site+1]!=0x15||int64_t(site)+6+d!=0xdfc878)return false;
  }
 }
 for(uint32_t site:{0x34019eu,0x3401e5u}){
  int32_t d=0;std::memcpy(&d,b+site+1,4);
  if(b[site]!=0xe8||int64_t(site)+5+d!=0x859220)return false;
 }
 if(ssc_creator::hash(b+0x839770,0x6c9f)!=0x41c403b75ad1f067ULL)return false;
 for(uint32_t site:{0x838cb3u,0x839268u}){
    int32_t rel=0;std::memcpy(&rel,b+site+1,4);
    if(b[site]!=0xe8||int64_t(site)+5+rel!=0x839770)return false;
 }
 if(ssc_creator::hash(b+0x834e70,0xdfd)!=0x28ad27e407e121fdULL||
    ssc_creator::hash(b+0x1d25e0,0x48f)!=0x22794d7fb33b6af7ULL||
    ssc_creator::hash(b+0x1d3020,0xd4)!=0xa944b632a017dabbULL)return false;
 if(ssc_creator::hash(b+0x3ccd20,0xb74)!=0xacbc943351faa6ddULL||
    ssc_creator::hash(b+0x1d2a70,0x5aa)!=0x876bd2a436232c24ULL)return false;
 const unsigned char caller[]={0x0,0xf,0x28,0xc2,0xf2,0xf,0x59,0xd8,0xf2,0xf,0x11,0x1d,0x84,0x55,0x75,0x0,0xe8,0x2f,0x31,0x98,0xff,0x40,0x32,0xff,0xf2,0xf,0x11,0x35,0x74,0x55,0x75,0x0};
 if(std::memcmp(b+0x86e6ec,caller,sizeof caller)!=0)return false;
 if(ssc_creator::hash(b+0x85e030,0x1b36)!=0xcd7e1c04d1a73519ULL)return false;
 if(ssc_creator::hash(b+0x1aca80,0x7e7)!=0xacf4ad24141d512bULL)return false;
 {int32_t d=0;std::memcpy(&d,b+0x1f19ce,4);if(b[0x1f19cc]!=0xff||b[0x1f19cd]!=0x15||int64_t(0x1f19d2)+d!=0xb91b30)return false;}
 if(ssc_creator::hash(b+0x2b9520,0x355)!=0x1ba80fca6139346eULL||ssc_creator::hash(b+0x217629,0x30)!=0xe8422df524aaa2b1ULL)return false;
 if(ssc_creator::hash(b+0x859220,0x49a9)!=0xe1804694b3f276b1ULL||ssc_creator::hash(b+0x8558f0,0x392b)!=0xfb3d9d8bb78d3d13ULL||ssc_creator::hash(b+0x852880,0xdb4)!=0x91b0d386ee65e7a5ULL)return false;
 for(auto function:{std::pair<uint32_t,uint64_t>{0x58be90,0x710d83420dfb6411ULL},{0x5914b0,0x2584ff2fcbd88cc2ULL},{0x851570,0xf506359af2c90022ULL}}){size_t length=function.first==0x58be90?0x1e09:function.first==0x5914b0?0xa3e:0x1302;if(ssc_creator::hash(b+function.first,length)!=function.second)return false;}
 for(uint32_t site:{0x58bfdau,0x58bff4u,0x5915ffu,0x591618u,0x85205eu,0x852078u,0x859903u,0x85991du,0x858dd5u,0x858deeu,0x8529a8u,0x8529c2u,0x85e4a6u,0x85e4c0u}){int32_t d=0;std::memcpy(&d,b+site+2,4);if(b[site]!=0xff||b[site+1]!=0x15||int64_t(site)+6+d!=0xdfc878)return false;}
 if(ssc_creator::hash(b+0x434a90,0x2e5)!=0x585e0522077010a0ULL)return false;
 if(ssc_creator::hash(b+0x1f3930,0x1d1)!=0xd14c99b9502c1816ULL)return false;
 for(uint32_t site:{0x1f2b98u,0x1f2e3cu,0x1f3a61u}){int32_t d=0;std::memcpy(&d,b+site+2,4);if(b[site]!=0xff||b[site+1]!=0x15||int64_t(site)+6+d!=0xdfc870)return false;}
 if(ssc_creator::hash(b+0x453770,0x490)!=0x2bd2530a13a722adULL||ssc_creator::hash(b+0x1f1830,6563)!=0x2d622682939e9d5cULL||ssc_creator::hash(b+0x3bb680,0x1d72)!=0xeb366bc90baa0766ULL)return false;
 for(auto pair:{std::pair<uint32_t,uint32_t>{0x1f1fce,0x453770},{0x1f3110,0x3bb680},{0x217630,0x2b9520},{0x1ac9c3,0x1aca80}}){int32_t d=0;std::memcpy(&d,b+pair.first+1,4);if(b[pair.first]!=0xe8||int64_t(pair.first)+5+d!=pair.second)return false;}return true;
}
inline bool attach(){
 auto b=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));if(!b)return false;auto dos=reinterpret_cast<IMAGE_DOS_HEADER*>(b);if(dos->e_magic!=IMAGE_DOS_SIGNATURE)return false;auto nt=reinterpret_cast<IMAGE_NT_HEADERS*>(b+dos->e_lfanew);if(nt->Signature!=IMAGE_NT_SIGNATURE||!matches(b,nt->OptionalHeader.SizeOfImage))return false;
 base=reinterpret_cast<uintptr_t>(b);ground_supported=ssc_creator::hash(b+0x584ad0,0x229)==0xc19ec573c33fb8c6ULL;unsigned char* bridge=nullptr;
 native_time_scale=reinterpret_cast<TimeScale>(b+0x2b9520);
 project_point=reinterpret_cast<ProjectPoint>(b+0x1d2a70);
 native_scene=reinterpret_cast<Scene>(b+0x1f1830);
 native_debug=reinterpret_cast<DebugDraw>(b+0x1aca80);
 native_listener=*reinterpret_cast<Listener3f*>(b+0xb91b30);
 native_spectator_request=reinterpret_cast<SpectatorRequest>(b+0x434a90);
 for(uintptr_t d=0x10000;d<0x60000000&&!bridge;d+=0x10000)bridge=static_cast<unsigned char*>(VirtualAlloc(reinterpret_cast<void*>((base+d)&~uintptr_t(0xffff)),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
 if(!bridge)return false;
 uintptr_t hooks[]={
  reinterpret_cast<uintptr_t>(center),
  reinterpret_cast<uintptr_t>(hud),
  reinterpret_cast<uintptr_t>(view),
  reinterpret_cast<uintptr_t>(view),
  reinterpret_cast<uintptr_t>(world_view),
  reinterpret_cast<uintptr_t>(billboard_yaw),
  reinterpret_cast<uintptr_t>(billboard_pitch),
  reinterpret_cast<uintptr_t>(billboard_yaw),
  reinterpret_cast<uintptr_t>(billboard_pitch),
  reinterpret_cast<uintptr_t>(billboard_yaw),
  reinterpret_cast<uintptr_t>(billboard_pitch),
  reinterpret_cast<uintptr_t>(billboard_yaw),
  reinterpret_cast<uintptr_t>(vitals_pitch),
  reinterpret_cast<uintptr_t>(billboard_yaw),
  reinterpret_cast<uintptr_t>(billboard_pitch),
  reinterpret_cast<uintptr_t>(billboard_yaw),
  reinterpret_cast<uintptr_t>(notice_pitch<true>),
  reinterpret_cast<uintptr_t>(time_scale),
  reinterpret_cast<uintptr_t>(listener),
  reinterpret_cast<uintptr_t>(billboard_yaw),
  reinterpret_cast<uintptr_t>(notice_pitch<false>),
  reinterpret_cast<uintptr_t>(scene),
  reinterpret_cast<uintptr_t>(objective),
  reinterpret_cast<uintptr_t>(notice_place),
  reinterpret_cast<uintptr_t>(notice_place),
  reinterpret_cast<uintptr_t>(player_view::cursor_point),
  reinterpret_cast<uintptr_t>(player_view::cursor_origin),
  reinterpret_cast<uintptr_t>(player_view::cursor_point),
  reinterpret_cast<uintptr_t>(player_body),
  reinterpret_cast<uintptr_t>(player_body),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(panel_yaw),
  reinterpret_cast<uintptr_t>(panel_pitch),
  reinterpret_cast<uintptr_t>(vitals_pass),
  reinterpret_cast<uintptr_t>(vitals_pass),reinterpret_cast<uintptr_t>(copy_local_cursor),
  reinterpret_cast<uintptr_t>(render_shot),
  reinterpret_cast<uintptr_t>(ground_icon<19>),reinterpret_cast<uintptr_t>(ground_icon<0>),
  reinterpret_cast<uintptr_t>(ground_icon<19>),reinterpret_cast<uintptr_t>(ground_icon<20>),
  reinterpret_cast<uintptr_t>(light_sprite),
  reinterpret_cast<uintptr_t>(light_sprite),
  reinterpret_cast<uintptr_t>(light_sprite),
  reinterpret_cast<uintptr_t>(light_sprite),
  reinterpret_cast<uintptr_t>(light_sprite),
  reinterpret_cast<uintptr_t>(light_sprite),
  reinterpret_cast<uintptr_t>(light_sprite)};const unsigned char jump[]={0xff,0x25,0,0,0,0};
 for(int i=0;i<int(std::size(hooks));++i){std::memcpy(bridge+16*i,jump,6);std::memcpy(bridge+16*i+6,&hooks[i],8);}DWORD old=0;
 if(!VirtualProtect(bridge,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(bridge,0,MEM_RELEASE);return false;}FlushInstructionCache(GetCurrentProcess(),bridge,sizeof(hooks)/sizeof(hooks[0])*16);
 unsigned char* sites[]={b+0x1f1fce,b+0x1f3110,b+0x1f2b98,b+0x1f2e3c,b+0x1f3a61,b+0x58bfda,b+0x58bff4,b+0x5915ff,b+0x591618,b+0x85205e,b+0x852078,b+0x859903,b+0x85991d,b+0x858dd5,b+0x858dee,b+0x8529a8,b+0x8529c2,b+0x217630,b+0x1f19cc,b+0x85e4a6,b+0x85e4c0,b+0x86e6fc,b+0x3ccdec,b+0x85e43b,b+0x85298f,b+0x834f9a,b+0x834faa,b+0x8355de,b+0x838cb3,b+0x839268,b+0x59463d,b+0x594654,b+0x595286,b+0x5952a0,b+0x598c66,b+0x598c7d,b+0x598fd7,b+0x598fef,b+0x5993a0,b+0x5993b8,b+0x850f13,b+0x850f2c,b+0x854108,b+0x854120,b+0x85442e,b+0x854446,b+0x8548c4,b+0x8548db,b+0x854d86,b+0x854d9e,b+0x85ddbf,b+0x85ddd7,b+0x9ed31e,b+0x9ed338,b+0x9ed6ad,b+0x9ed6c6,b+0x9ed9ed,b+0x9eda06,b+0x9edd05,b+0x9edd1f,b+0xa139d8,b+0xa139ef,b+0x34019e,b+0x3401e5,b+0x7fc28d,b+0x33a9ec,b+0x5941d0,b+0x594455,b+0x596d46,b+0xa13332,b+0x3205a2,b+0x320665,b+0x320d60,b+0x321251,b+0x3218eb,b+0x321bc7,b+0x321c87};DWORD protection[std::size(hooks)]{};const size_t lengths[]={5,5,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,5,6,6,6,5,5,6,6,5,5,5,5,5,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,5,5,5,5,6,6,6,6,5,5,5,5,5,5,5};
 static_assert(std::size(hooks)==std::size(sites)&&std::size(sites)==std::size(lengths)&&sizeof(hooks)/sizeof(hooks[0])*16<=4096);
 for(int i=0;i<int(std::size(hooks));++i)if(!VirtualProtect(sites[i],lengths[i],PAGE_EXECUTE_READWRITE,&protection[i])){for(int j=0;j<i;++j){DWORD ignored;VirtualProtect(sites[j],lengths[j],protection[j],&ignored);}VirtualFree(bridge,0,MEM_RELEASE);return false;}
 original_center=reinterpret_cast<Center>(b+0x453770);original_hud=reinterpret_cast<Hud>(b+0x3bb680);
 for(int i=0;i<int(std::size(hooks));++i){int32_t d=int32_t(reinterpret_cast<uintptr_t>(bridge+16*i)-reinterpret_cast<uintptr_t>(sites[i]+5));sites[i][0]=0xe8;std::memcpy(sites[i]+1,&d,4);if(lengths[i]==6)sites[i][5]=0x90;FlushInstructionCache(GetCurrentProcess(),sites[i],lengths[i]);}
 for(int i=int(std::size(hooks))-1;i>=0;--i){DWORD ignored;VirtualProtect(sites[i],lengths[i],protection[i],&ignored);}return true;
}
}
