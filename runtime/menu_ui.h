#include "build_version.h"
#include "cosmetics_notice.h"
// Included inside the runtime's private namespace. No game code addresses or bundled assets.
constexpr bool developer_tools=false;
int menu_hotkey=VK_RSHIFT;bool menu_binding=false;int menu_binding_release=0;
bool valid_menu_key(int key){return key>=VK_BACK&&key<=0xFE&&key!=VK_PACKET;}
int physical_menu_key(WPARAM key,LPARAM data){
 if(key==VK_SHIFT)return ((data>>16)&255)==0x36?VK_RSHIFT:VK_LSHIFT;
 if(key==VK_CONTROL)return (data&(1LL<<24))?VK_RCONTROL:VK_LCONTROL;
 if(key==VK_MENU)return (data&(1LL<<24))?VK_RMENU:VK_LMENU;
 return int(key);
}
std::wstring key_label(int key){
 wchar_t label[80]{};UINT scan=MapVirtualKeyW(UINT(key),MAPVK_VK_TO_VSC);
 bool extended=key==VK_RCONTROL||key==VK_RMENU||(key>=VK_PRIOR&&key<=VK_DOWN)||key==VK_INSERT||key==VK_DELETE||key==VK_DIVIDE||key==VK_NUMLOCK;
 if(GetKeyNameTextW(LONG(scan<<16)|(extended?1<<24:0),label,80))return label;
 return L"Key "+std::to_wstring(key);
}
std::wstring menu_key_label(){return key_label(menu_hotkey);}
using Swap=BOOL(WINAPI*)(HDC);
Swap original_swap;
WNDPROC previous_proc;
HWND game_window;
bool opened=false,clock_enabled=false,dirty=true,save_failed=false,suppress_escape_up=false;
bool animations=true,sound_requested=false,cosmetic_requested=false,match_sound_level=true;
bool shared_receive=true,shared_publish=true;bool shared_defaults_applied=false;
std::wstring shared_notice;
std::string cosmetics_notice_account;bool cosmetics_notice_shown=false;ssc_cosmetic_notice::Policy cosmetics_policy;
bool rpc_requested=false,rpc_timer=true,rpc_rating=true,rpc_editing=false,rpc_select_all=false,rpc_error=false;
std::string private_code;bool private_editing=false;
std::string private_label="Bot highlight",private_label_buffer;bool private_label_editing=false;
bool credits_popup=false;int credits_page=0;
bool valid_private_label(const std::string& value){return !value.empty()&&value.size()<=18&&value.find_first_not_of(" ")!=std::string::npos&&std::all_of(value.begin(),value.end(),[](unsigned char c){return c>=32&&c<=126&&c!='=';});}
std::string rpc_id=ssc_rpc::bundled_application_id;std::wstring rpc_buffer;ssc_rpc::Snapshot rpc_preview;
int sound_wheel_remainder=0;
bool sound_search_editing=false;std::wstring sound_query;size_t sound_page=0;std::vector<size_t> sound_results;
void filter_sounds(){sound_results=ssc_sound::grouped_entries(sound_query);if(ssc_sound::selection<ssc_sound::entries.size()){auto key=ssc_sound::pool_key(ssc_sound::entries[ssc_sound::selection]);auto same=std::find_if(sound_results.begin(),sound_results.end(),[&](size_t index){return ssc_sound::pool_key(ssc_sound::entries[index])==key;});if(same!=sound_results.end())ssc_sound::selection=*same;}sound_page=0;dirty=true;}
int settings_page=0,ui_scale=100,module_filter=0;
int achievement_filter=0;size_t achievement_selected=0;
enum class AchievementSort {alphabetical,fewest_unlocks,most_unlocks,rarity_high,rarity_low};
constexpr const wchar_t* achievement_sort_labels[]={
 L"SORT: A-Z",L"SORT: FEWEST UNLOCKS",L"SORT: MOST UNLOCKS",L"SORT: RARITY HIGH",L"SORT: RARITY LOW"
};
AchievementSort achievement_sort=AchievementSort::alphabetical;
int achievement_wheel_remainder=0;
int achievement_wheel_step(int delta){
 constexpr int step=2*WHEEL_DELTA;
 achievement_wheel_remainder+=delta;
 int rows=achievement_wheel_remainder/step;
 achievement_wheel_remainder%=step;
 return rows;
}
std::vector<size_t> achievement_rows(){
 using namespace ssc_achievements;
 std::vector<size_t> rows;
 for(size_t i=0;i<catalog.size();++i){
  const auto& d=catalog[i];if(d.tier>1)continue;
  const auto row=tier_display(engine.ledger,i);
  const bool unlocked=row.earned!=catalog.size();
  if(!achievement_filter||(achievement_filter==2)==unlocked)rows.push_back(i);
 }
 std::stable_sort(rows.begin(),rows.end(),[](size_t a,size_t b){
  auto alphabetic=[&](){
   std::string_view x=catalog[a].name,y=catalog[b].name;
   return std::lexicographical_compare(x.begin(),x.end(),y.begin(),y.end(),
      [](unsigned char x,unsigned char y){return std::tolower(x)<std::tolower(y);});
  };
  if(achievement_sort==AchievementSort::alphabetical)return alphabetic();
  const auto x=tier_display(engine.ledger,a),y=tier_display(engine.ledger,b);
  if(achievement_sort==AchievementSort::fewest_unlocks||achievement_sort==AchievementSort::most_unlocks){
   const int first=completion_rates.unlocked(x.shown),second=completion_rates.unlocked(y.shown);
   if((first>=0)!=(second>=0))return first>=0;
   if(first==second)return alphabetic();
   return achievement_sort==AchievementSort::fewest_unlocks?first<second:first>second;
  }
  const auto rarity_a=catalog[x.shown].rarity,rarity_b=catalog[y.shown].rarity;
  return rarity_a==rarity_b?alphabetic():(achievement_sort==AchievementSort::rarity_high?rarity_a>rarity_b:rarity_a<rarity_b);
 });
 return rows;
}
std::wstring achievement_rate(size_t id){
 const int rate=ssc_achievements::completion_rates.percent(id);
 if(rate<0)return {};
 auto percent=std::to_wstring(rate/100);
 if(rate%100){percent+=L".";if(rate%100<10)percent+=L"0";percent+=std::to_wstring(rate%100);}
 return percent+L"% of Mod Menu users have unlocked";
}
std::wstring achievement_detail_rate(size_t id){
 const auto& rates=ssc_achievements::completion_rates;
 const int count=rates.unlocked(id);
 if(count<0)return L"Community unlock stats unavailable";
 auto fraction=std::to_wstring(count)+L"/"+std::to_wstring(rates.participants)+L" synced users";
 const auto percent=achievement_rate(id);
 return percent.empty()?fraction:percent+L" ("+std::to_wstring(count)+L"/"+std::to_wstring(rates.participants)+L")";
}
int statistics_class=0,statistics_round=0,statistics_metric=0,statistics_intervals=6;
bool statistics_select_latest=false,statistics_all_runs=false;
float statistics_mouse_x=-1,statistics_mouse_y=-1;bool recording_requested=false;
int cosmetic_stop=-1;
int color_popup=-2,picker_drag=0;unsigned picker_original=0;bool picker_old_gradient=false,picker_old_rainbow=false,picker_editing=false;
ssc_color::HSV picker_hsv;std::wstring picker_hex;
void close_color_picker(bool cancel=false);
unsigned quick_mask=127;
constexpr int quick_module_count=16;int quick_scroll=0;
int quick_count(){int n=0;for(int i=0;i<quick_module_count;++i)n+=(quick_mask>>i)&1;return n;}
int quick_height(){return 186+64*std::min(7,quick_count())+(quick_count()>7?36:0);}
bool auto_rule_editor=false,auto_guide=false;int auto_list_page=0,auto_guide_page=0;
int dropdown=-1,dropdown_choice=0,chat_field=0,chat_variant=0;std::vector<std::wstring> dropdown_items;
bool chat_editing=false,chat_select_all=false,chat_new=false;std::string chat_buffer;
ssc_edit::Cursor edit_cursor;
struct EditVisual {std::wstring value;int id=0,x=0,y=0,w=0,size=15;size_t first=0;};
std::vector<EditVisual> edit_visuals;
int lab_drag=-1;bool speed_dragging=false,slow_binding=false,photo_binding=false,capture_binding=false;
int tts_drag=0;
bool scale_dragging=false;int scale_preview=100;float scale_drag_left=0,scale_drag_width=1;
bool bot_color_error=false;
bool manager=false,welcome_seen=false,color_editing=false;std::wstring color_buffer;
#include "postgame_share.h"
#include "postgame_summary_share.h"
#include "postgame_graph.h"
bool postgame_imported=false,postgame_import_full=false;nlohmann::json postgame_import_analysis=nullptr;std::vector<nlohmann::json> postgame_import_rounds;std::string postgame_share_status;
int postgame_tab=0,postgame_round=0,postgame_skill_page=0,postgame_build_step=-1,postgame_detail=4;bool postgame_tab_up=false;
int postgame_hotkey=VK_F7,postgame_binding_release=0;bool postgame_binding=false;
bool postgame_history_pending=false,postgame_history_shortcut=false,postgame_saved=false;unsigned postgame_history_revision=0;std::wstring postgame_history_error;
nlohmann::json postgame_analysis;std::string postgame_analysis_match,postgame_analysis_status,postgame_analysis_message,postgame_score_token;uint64_t postgame_score_started=0;
int postgame_graph_metric=0,postgame_graph_cached_metric=-1;unsigned postgame_graph_revision=~0u;std::string postgame_graph_match;
float postgame_mouse_x=-1,postgame_mouse_y=-1;
std::vector<ssc_review_graph::Round> postgame_graph_data;
std::vector<std::pair<int,int>> postgame_graph_events;
bool postgame_visible(){return opened&&manager&&settings_page==29;}
bool statistics_graph_visible(){return manager&&settings_page==21&&!ssc_hud::editing;}
bool auto_guide_visible(){return manager&&settings_page==16&&auto_guide&&!ssc_hud::editing;}

// Advance this ID when publishing a new set of release notes.
constexpr int release_notes_id=20261106;
bool update_popup=false,cosmetics_popup=false;
bool show_update_notes=true;int seen_release_notes=0;
bool update_notes_due(int phase){return presence_supported&&phase==1&&welcome_seen&&show_update_notes&&seen_release_notes!=release_notes_id&&!opened;}
int canvas_w=1120,canvas_h=720;
float raster_scale=1.f;int raster_w=canvas_w,raster_h=canvas_h;
int panel_w=540,panel_h=384,panel_x=24,panel_y=40;
float draw_scale=1.f,visibility=0.f,modal_visibility=0.f;
ULONGLONG last_frame=0;
int hovered=0,pressed=0,keyboard_focus=0;
std::map<int,int> option_scroll,option_limits;
GLuint texture;
HGLRC owner_context;
HDC canvas;
HBITMAP bitmap;
HFONT font,title_font;
void* pixels;
std::filesystem::path state_dir;
const COLORREF ink=RGB(236,242,255),muted=RGB(153,175,206),cyan=RGB(76,193,255);
struct Control {int id,x,y,w,h;bool enabled;};
struct WheelHit {int id;POINT points[4];};
std::vector<WheelHit> wheel_hits;
bool inside_wheel(int id,float x,float y){for(const auto& shape:wheel_hits)if(shape.id==id){bool positive=false,negative=false;for(int i=0;i<4;++i){auto a=shape.points[i],b=shape.points[(i+1)%4];float cross=(b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);positive|=cross>0;negative|=cross<0;}return !(positive&&negative);}return true;}
std::vector<Control> controls;

float unit(float value){return std::clamp(value,0.f,1.f);}
void log(const char* message) {
    if(state_dir.empty())return;
    SYSTEMTIME now;GetSystemTime(&now);char stamp[64];std::snprintf(stamp,sizeof(stamp),"[%04u-%02u-%02u %02u:%02u:%02u UTC] ",now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond);
    const std::string line=std::string(stamp)+message+"\r\n";
    auto append=[](const std::filesystem::path& path,const std::string& text){
        HANDLE file=CreateFileW(path.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return GetLastError();
        DWORD written=0;BOOL ok=WriteFile(file,text.data(),DWORD(text.size()),&written,nullptr);DWORD error=ok?(written==text.size()?ERROR_SUCCESS:ERROR_WRITE_FAULT):GetLastError();CloseHandle(file);return error;
    };
    DWORD error=append(state_dir/L"runtime.log",line);
    if(error){
        // Keep startup evidence when a viewer or another process locks the main log.
        auto fallback=state_dir/(L"runtime-"+std::to_wstring(GetCurrentProcessId())+L".log");
        append(fallback,std::string(stamp)+"runtime.log append failed (Windows error "+std::to_string(error)+"); "+message+"\r\n");
        OutputDebugStringA(line.c_str());
    }
}
void activate(int id);
void commit_text(){if(color_editing&&settings_page==4&&color_buffer.size()==6)activate(189);if(chat_editing)activate(321);if(color_editing&&settings_page==18&&ssc_names::private_visible()){unsigned rgb,alpha;if(ssc_names::parse_bot_color(color_buffer,rgb,alpha))activate(537);}}
std::string kos_handle;bool kos_handle_editing=false;bool command_sender_editing=false;std::string command_sender_buffer;
int fp_drag=0,fp_release=0;
bool fp_binding=false;
bool fp_key_ok(int k){
    return k>=VK_F1&&k<=VK_F12&&k!=VK_F3&&k!=VK_F4&&k!=VK_F10&&k!=VK_F12&&
        k!=menu_hotkey&&k!=postgame_hotkey&&k!=ssc_freecam::photo_key&&
        k!=ssc_freecam::capture_key&&k!=ssc_freecam::slow_key;
}
struct FpSlider {int& value;int lo,hi;};
FpSlider fp_slider(int id){
    auto& s=ssc_fp::settings;
    switch(id){
        case 2210:return {s.fov,60,120};
        case 2211:return {s.sensitivity,5,300};
        case 2212:return {s.vertical,5,300};
        case 2213:return {s.size,1,18};
        case 2215:return {s.range,55,120};
        default:return {s.gap,0,12};
    }
}
void fp_move(int x){
    auto s=fp_slider(fp_drag);
    float t=std::clamp(((x-panel_x)/draw_scale-560)/350.f,0.f,1.f);
    s.value=s.lo+int(std::lround((s.hi-s.lo)*t));dirty=true;
}
void cancel_edit(){fp_binding=false;fp_drag=0;kos_handle_editing=false;command_sender_editing=false;postgame_binding=false;capture_binding=false;photo_binding=false;slow_binding=false;speed_dragging=false;close_color_picker();private_editing=false;private_label_editing=false;credits_popup=false;commit_text();dropdown=-1;chat_editing=false;sound_search_editing=false;color_editing=false;rpc_editing=false;rpc_error=false;dirty=true;}
void save() {
    ssc_names::cosmetics=cosmetic_requested&&ssc_compat::supports(1);
    ssc_rpc::submit(rpc_requested&&presence_supported,rpc_id,rpc_timer,rpc_preview);
    if(state_dir.empty())return;
    bool chat_saved=ssc_chat::save(state_dir);
    bool auto_saved=ssc_auto::save(state_dir);
    auto path=state_dir/L"menu.ini",temp=state_dir/L"menu.ini.tmp";
    std::ofstream out(temp);
    out<<"private_menu_label="<<private_label<<"\n";
    auto bot_hex=ssc_names::bot_color_hex();out<<"bot_name_hex="<<std::string(bot_hex.begin(),bot_hex.end())<<"\n";
    out<<"quick_modules="<<quick_mask<<"\nquick_freecam_known=1\n";
    out<<"ignored_update_version="<<ssc_update::ignored_version<<"\n";
    out<<"cosmetics_policy_seen="<<cosmetics_notice_account<<"\n";
    out<<"cosmetics_notice_migration="<<cosmetics_policy.existing_users<<"\ncosmetics_notice_accounts="<<cosmetics_policy.encode()<<"\n";
    out<<"holiday_all_text="<<ssc_holiday::all_text.load()<<"\n";
    out<<"holiday_menu="<<ssc_holiday::enabled.load()<<"\n";
    out<<"show_update_notes="<<show_update_notes<<"\nseen_release_notes="<<seen_release_notes<<"\n";
    out<<"camera_relative_driving="<<ssc_vehicle::enabled.load()<<"\n";
    {const auto& s=ssc_fp::settings;
     out<<"fp_smooth_walk="<<s.smooth_walk<<"\n";
     out<<"fp_horizon="<<s.horizon<<"\n";
     out<<"fp_hide_shadows="<<s.hide_shadows<<"\n";
     out<<"fp_distance="<<s.range<<"\nfp_fov="<<s.fov<<"\nfp_sens="<<s.sensitivity<<"\nfp_vertical="<<s.vertical
        <<"\nfp_separate="<<s.separate<<"\nfp_key="<<s.key<<"\nfp_size="<<s.size
        <<"\nfp_gap="<<s.gap<<"\nfp_color="<<s.color<<"\nfp_show_item="<<s.show_item<<"\nfp_show_hits="<<s.show_hits<<"\nfp_animate="<<s.animate<<"\nfp_soften="<<s.soften<<"\nfp_ads="<<s.ads<<"\nfp_dynamic="<<s.dynamic<<"\n";}
    out<<"freecam_hide_shadows="<<ssc_freecam::hide_shadows<<"\n";
    out<<"freecam_hide_diagnostics="<<ssc_freecam::hide_diagnostics<<"\n";
    out<<"freecam_hide_all_gui="<<ssc_freecam::hide_all_gui<<"\n";
    out<<"freecam_hide_hud="<<ssc_freecam::hide_hud<<"\n";
    out<<"freecam_fps="<<ssc_freecam::fps<<"\n";out<<"freecam_eye_height="<<int(ssc_freecam::eye_height)<<"\n";
    out<<"freecam_fly="<<ssc_freecam::fly<<"\n";
    out<<"freecam_capture_key="<<ssc_freecam::capture_key<<"\n";
    out<<"freecam_photo_enabled="<<ssc_freecam::photo_enabled<<"\n";out<<"freecam_photo_key="<<ssc_freecam::photo_key<<"\n";
    out<<"freecam_slow_key="<<ssc_freecam::slow_key<<"\n";out<<"freecam_slow_toggle="<<ssc_freecam::slow_toggle<<"\n";
    out<<"freecam_fly_speed="<<int(ssc_freecam::fly_speed)<<"\n";
    out<<"freecam_speed="<<int(ssc_freecam::state.speed)<<"\n";
    out<<"freecam_draw_distance="<<ssc_freecam::draw_distance<<"\n";
    out<<"hide_crosshair="<<ssc_creator::hide_crosshair.load()<<"\n";
    out<<"better_spectating="<<int(ssc_cup_observer::better_spectating)<<"\n";
    out<<"cup_hide_spectating_label="<<int(ssc_cup_observer::ssc_cup_hide_banner)<<"\n";
    out<<"draft_advisor="<<ssc_advisor::enabled<<"\n";
    out<<"draft_advisor_api="<<ssc_advisor::use_api<<"\n";
    out<<"postgame_online_analysis="<<ssc_review_online::requested<<"\n";
    out<<"lab_pellet_hits_0="<<ssc_lab::pellet_hit_percent[0]<<"\nlab_pellet_hits_1="<<ssc_lab::pellet_hit_percent[1]<<"\n";
    out<<"draft_training_upload="<<ssc_training::enabled<<"\n";
    out<<"geri_mode="<<ssc_geri::enabled.load()<<"\n";
    out<<"cooldown_pulse="<<ssc_cooldown::settings.enabled<<"\ncooldown_duration_ms="<<ssc_cooldown::settings.duration_ms<<"\n";
    out<<"dark_flashbang="<<ssc_dark_flash::enabled.load()<<"\n";
    out<<"flash_image_mode="<<ssc_flash_image::mode.load()<<"\n";
    out<<"hud_hover_fade="<<ssc_hud::hover_fade<<"\n";out<<"hud_enabled="<<ssc_hud::enabled<<"\n";for(const auto& item:ssc_hud::items){out<<"hud_box_"<<item.key<<"="<<item.home_x<<","<<item.home_y<<","<<item.w<<","<<item.h<<"\n";out<<"hud_"<<item.key<<"="<<item.x<<","<<item.y<<","<<item.scale<<"\n";}
    out<<"shared_defaults_applied=1\n";
    out<<"respect_anonymous="<<ssc_privacy::respect.load()<<"\nprivacy_uploads_held="<<ssc_privacy::uploads_held.load()<<"\n";
    out<<"shared_receive="<<shared_receive<<"\nshared_publish="<<shared_publish<<"\n";
    out<<"cosmetic_motion="<<int(ssc_names::animation.motion)<<"\ncosmetic_animation_speed="<<ssc_names::animation.speed_percent<<"\ncosmetic_breathing="<<ssc_names::animation.breathing<<"\ncosmetic_breath_min="<<ssc_names::animation.minimum_percent<<"\ncosmetic_breath_period="<<ssc_names::animation.period_seconds<<"\n";
    out<<"cosmetic_gradient="<<ssc_names::gradient<<"\ncosmetic_gradient_count="<<ssc_names::gradient_count<<"\n";for(int i=0;i<3;++i)out<<"cosmetic_gradient_"<<i<<"="<<ssc_names::gradient_colors[i]<<"\n";
    out<<"cosmetic_rainbow="<<ssc_names::rainbow<<"\ncosmetic_rgb="<<ssc_names::solid_rgb<<"\n";out<<"welcome_seen="<<welcome_seen<<"\n";out<<"schema=2\nclock="<<clock_enabled
       <<"\nsound_requested="<<sound_requested<<"\ncosmetic_requested="<<cosmetic_requested<<"\nmatch_sound_level="<<match_sound_level
       <<"\nrpc_requested="<<rpc_requested<<"\nrpc_id="<<rpc_id<<"\nrpc_timer="<<rpc_timer<<"\nrpc_rating="<<rpc_rating
       <<"\npostgame_hotkey="<<postgame_hotkey<<"\nmenu_hotkey="<<menu_hotkey<<"\nrecording_enabled="<<recording_requested<<"\nanimations="<<animations<<"\nui_scale="<<ui_scale<<"\n";out.close();
    // Attempt every independent save, even if another settings file failed.
    bool menu_saved=out&&MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    bool planned_saved=ssc_planned::save(state_dir);
    save_failed=!auto_saved||!chat_saved||!menu_saved||!planned_saved;dirty=true;
}
constexpr float hud_view_x=266,hud_view_y=188,hud_view_w=820,hud_view_h=461;
int hud_drag=-1;bool hud_resize=false;float hud_start_x=0,hud_start_y=0,hud_item_x=0,hud_item_y=0,hud_item_scale=1;
float live_hud_start_w=0,live_hud_start_h=0;
void constrain_hud_item(int index){
    if(index==ssc_hud::achievement_popup)ssc_achievements::update_popup_bounds(ssc_hud::view_w,ssc_hud::view_h);
    else ssc_hud::constrain(ssc_hud::items[index]);
}
void finish_hud_drag(){ssc_hud::freeze_bounds=false;if(hud_drag>=0){
    const auto& a=ssc_hud::items[hud_drag];char report[192];snprintf(report,sizeof(report),"HUD drag ended: item=%s x=%.4f y=%.4f scale=%.3f",a.key,a.x,a.y,a.scale);log(report);
    hud_drag=-1;save();}}
int hud_hit(float x,float y){
    for(int i=int(ssc_hud::items.size())-1;i>=0;--i){if(!ssc_hud::available(i))continue;auto& item=ssc_hud::items[i];float bx=hud_view_x+item.x*hud_view_w,by=hud_view_y+item.y*hud_view_h;
        if(x>=bx-6&&x<=bx+item.w*item.scale*hud_view_w+6&&y>=by-6&&y<=by+item.h*item.scale*hud_view_h+6)return i;}
    return -1;
}
void move_hud(float x,float y){
    if(hud_drag<0)return;
    auto& item=ssc_hud::items[hud_drag];float dx=(x-hud_start_x)/hud_view_w,dy=(y-hud_start_y)/hud_view_h;
    if(hud_resize)item.scale=hud_item_scale+std::max(dx/item.w,dy/item.h);else{item.x=hud_item_x+dx;item.y=hud_item_y+dy;}
    constrain_hud_item(hud_drag);dirty=true;
}
void load_settings() {
    ssc_achievements::configure(state_dir);
    ssc_achievements::audio::load(state_dir);
    ssc_flash_image::load(state_dir);
    ssc_chat::load(state_dir);ssc_auto::load(state_dir);ssc_planned::load(state_dir);
    std::ifstream in(state_dir/L"menu.ini");std::string line;const bool had_settings=in.good();bool notice_known=false;bool version2=false,quick_freecam_known=false;
    // Defaults are inert. Only v2 carries the test clock forward.
    while(std::getline(in,line)) {
        auto at=line.find('=');if(at==std::string::npos)continue;
        std::string key=line.substr(0,at),value=line.substr(at+1);int number=0;
        if(key=="private_menu_label"){if(!value.empty()&&value.back()=='\r')value.pop_back();if(valid_private_label(value))private_label=value;continue;}
        if(key=="bot_name_hex"){unsigned rgb,alpha;if(ssc_names::parse_bot_color(std::wstring(value.begin(),value.end()),rgb,alpha)){ssc_names::bot_rgb=rgb;ssc_names::bot_alpha=alpha;}continue;}
        if(key=="dark_flashbang"){ssc_dark_flash::enabled=value=="1";continue;}
        if(key=="flash_image_mode"){ssc_flash_image::mode=value=="1"?1:0;continue;}
        if(key=="hud_hover_fade"){ssc_hud::hover_fade=value!="0";continue;}
        if(key=="hud_enabled"){ssc_hud::enabled=value=="1";continue;}
        // Popup geometry is computed from the viewport. Old box data cannot set its default.
        if(key=="hud_box_achievement_popup")continue;
        if(key.rfind("hud_box_",0)==0){for(int i=0;i<int(ssc_hud::items.size());++i)if(key==std::string("hud_box_")+ssc_hud::items[i].key){float x,y,w,h;char extra;if(std::sscanf(value.c_str(),"%f,%f,%f,%f%c",&x,&y,&w,&h,&extra)==4&&std::isfinite(x)&&std::isfinite(y)&&std::isfinite(w)&&std::isfinite(h)&&x>=-.5f&&y>=-.5f&&w>0&&h>0){ssc_hud::apply_bounds(i,{x,y,x+w,y+h,2});ssc_hud::measured[i]=false;}}continue;}
        if(key.rfind("hud_",0)==0){for(auto& item:ssc_hud::items)if(key==std::string("hud_")+item.key){float x,y,z;char extra;if(std::sscanf(value.c_str(),"%f,%f,%f%c",&x,&y,&z,&extra)==3){item.x=x;item.y=y;item.scale=z;ssc_hud::constrain(item);}}continue;}
        if(key=="ignored_update_version"){if(ssc_update::valid_version(value))ssc_update::ignored_version=value;continue;}
        if(key=="rpc_id"){if(value.empty()||ssc_rpc::valid_id(value))rpc_id=value.empty()?ssc_rpc::bundled_application_id:value;continue;}
        if(key=="cosmetics_notice_migration"){notice_known=true;cosmetics_policy.existing_users=value=="1";continue;}
        if(key=="cosmetics_notice_accounts"){cosmetics_policy.parse(value);continue;}
        if(key=="cosmetics_policy_seen"){if(ssc_shared::account_valid(value))cosmetics_notice_account=value;continue;}
        try {size_t used=0;number=std::stoi(value,&used);if(used!=value.size())continue;}catch(...){continue;}
        if(key=="fp_smooth_walk")ssc_fp::settings.smooth_walk=number==1;
        if(key=="fp_horizon")ssc_fp::settings.horizon=number==1;
        else if(key=="fp_hide_shadows")ssc_fp::settings.hide_shadows=number==1;
        else if(key=="fp_distance")ssc_fp::settings.range=number;
        else if(key=="fp_fov")ssc_fp::settings.fov=number;
        else if(key=="fp_sens")ssc_fp::settings.sensitivity=number;
        else if(key=="fp_vertical")ssc_fp::settings.vertical=number;
        else if(key=="fp_separate")ssc_fp::settings.separate=number==1;
        else if(key=="fp_key")ssc_fp::settings.key=number;
        else if(key=="fp_size")ssc_fp::settings.size=number;
        else if(key=="fp_gap")ssc_fp::settings.gap=number;
        else if(key=="fp_color")ssc_fp::settings.color=number;
        else if(key=="fp_show_item")ssc_fp::settings.show_item=number==1;
        else if(key=="fp_show_hits")ssc_fp::settings.show_hits=number==1;
        else if(key=="fp_animate")ssc_fp::settings.animate=number==1;
        else if(key=="fp_ads")ssc_fp::settings.ads=number;
        else if(key=="fp_dynamic")ssc_fp::settings.dynamic=number==1;
        else if(key=="fp_soften")ssc_fp::settings.soften=number==1;
        else if(key=="quick_modules"&&number>=0&&number<(1<<quick_module_count))quick_mask=unsigned(number);
        else if(key=="quick_freecam_known")quick_freecam_known=number==1;
        else if(key=="holiday_all_text")ssc_holiday::all_text=number!=0;
        else if(key=="holiday_menu")ssc_holiday::enabled=number!=0;
        else if(key=="show_update_notes")show_update_notes=number!=0;
        else if(key=="seen_release_notes")seen_release_notes=number;
        else if(key=="camera_relative_driving")ssc_vehicle::enabled=number!=0;
        else if(key=="freecam_hide_shadows")ssc_freecam::hide_shadows=number!=0;
        else if(key=="freecam_hide_diagnostics")ssc_freecam::hide_diagnostics=number!=0;
        else if(key=="freecam_hide_all_gui")ssc_freecam::hide_all_gui=number!=0;
        else if(key=="freecam_hide_hud")ssc_freecam::hide_hud=number!=0;
        else if(key=="freecam_fps")ssc_freecam::fps=number!=0;
        else if(key=="freecam_eye_height")ssc_freecam::eye_height=float(std::clamp(number,8,64));
        else if(key=="freecam_fly")ssc_freecam::fly=number!=0;
        else if(key=="freecam_capture_key")ssc_freecam::capture_key=ssc_freecam::valid_slow_key(number)?number:VK_F9;
        else if(key=="freecam_photo_enabled")ssc_freecam::photo_enabled=number!=0;
        else if(key=="freecam_photo_key")ssc_freecam::photo_key=ssc_freecam::valid_slow_key(number)?number:VK_F8;
        else if(key=="freecam_slow_key")ssc_freecam::slow_key=ssc_freecam::valid_slow_key(number)?number:VK_F6;
        else if(key=="freecam_slow_toggle")ssc_freecam::slow_toggle=number!=0;
        else if(key=="freecam_fly_speed")ssc_freecam::fly_speed=float(std::clamp(number,30,12000));
        else if(key=="freecam_speed")ssc_freecam::state.speed=float(std::clamp(number,30,600));
        else if(key=="freecam_draw_distance")ssc_freecam::draw_distance=(number==1000||number==2000||number==4000||number==8000)?number:0;
        else if(key=="hide_crosshair")ssc_creator::hide_crosshair=number!=0;
        else if(key=="better_spectating")ssc_cup_observer::better_spectating=number!=0;
        else if(key=="cup_hide_spectating_label")ssc_cup_observer::ssc_cup_hide_banner=number!=0;
        else if(key=="draft_advisor")ssc_advisor::enabled=false;
        else if(key=="draft_advisor_api")ssc_advisor::use_api=false;
        else if(key=="draft_training_upload")ssc_training::enabled=number!=0;
        else if(key=="geri_mode")ssc_geri::enabled=number!=0;
        else if(key=="cooldown_pulse")ssc_cooldown::settings.enabled=number!=0;
        else if(key=="cooldown_duration_ms"&&(number==1000||number==1500||number==2500))ssc_cooldown::settings.duration_ms=unsigned(number);
        else if(key=="cosmetic_motion"&&number>=0&&number<=2)ssc_names::animation.motion=ssc_cosmetic_animation::Motion(number);
        else if(key=="cosmetic_animation_speed"&&number>=25&&number<=200)ssc_names::animation.speed_percent=number;
        else if(key=="cosmetic_breathing")ssc_names::animation.breathing=number==1;
        else if(key=="cosmetic_breath_min"&&number>=25&&number<=100)ssc_names::animation.minimum_percent=number;
        else if(key=="cosmetic_breath_period"&&number>=2&&number<=12)ssc_names::animation.period_seconds=number;
        else if(key=="cosmetic_gradient")ssc_names::gradient=number==1;
        else if(key=="shared_defaults_applied")shared_defaults_applied=number==1;
        else if(key=="respect_anonymous")ssc_privacy::respect=number==1;
        else if(key=="privacy_manual")ssc_privacy::manual=false; // Retired private-test control.
        else if(key=="privacy_uploads_held")ssc_privacy::uploads_held=number==1;
        else if(key=="shared_receive")shared_receive=number==1;
        else if(key=="shared_publish")shared_publish=number==1;
        else if(key=="cosmetic_gradient_count"&&number>=2&&number<=3)ssc_names::gradient_count=number;
        else if(key.size()==19&&key.rfind("cosmetic_gradient_",0)==0&&key.back()>='0'&&key.back()<='2'&&number>=0&&number<=0xffffff)ssc_names::gradient_colors[key.back()-'0']=unsigned(number);
        else if(key=="cosmetic_rainbow")ssc_names::rainbow=number!=0;
        else if(key=="cosmetic_rgb"&&number>=0&&number<=0xffffff)ssc_names::solid_rgb=unsigned(number);
        else if(key=="welcome_seen")welcome_seen=number==1;
        else if(key=="schema")version2=number==2;
        else if(key=="clock")clock_enabled=number==1;
        else if(key=="sound_requested")sound_requested=number==1;
        else if(key=="cosmetic_requested")cosmetic_requested=number==1;
        else if(key=="rpc_requested")rpc_requested=number==1;
        else if(key=="rpc_rating")rpc_rating=number!=0;
        else if(key=="rpc_timer")rpc_timer=number!=0;
        else if(key=="match_sound_level")match_sound_level=number==1;
        else if(key=="recording_enabled")recording_requested=number==1;
        else if(key=="animations")animations=number!=0;
        else if(key=="postgame_online_analysis")ssc_review_online::requested=number!=0;
        else if(key=="lab_pellet_hits_0"&&number>=5&&number<=100)ssc_lab::pellet_hit_percent[0]=unsigned(number);
        else if(key=="lab_pellet_hits_1"&&number>=5&&number<=100)ssc_lab::pellet_hit_percent[1]=unsigned(number);
        else if(key=="postgame_hotkey")postgame_hotkey=valid_menu_key(number)&&number!=VK_ESCAPE?number:VK_F7;
        else if(key=="menu_hotkey")menu_hotkey=valid_menu_key(number)?number:VK_RSHIFT;
        else if(key=="ui_scale"&&number>=50&&number<=200)ui_scale=number;
    }
    // Windows readers do not grant delete sharing: close before atomic replacement.
    in.close();
    if(ssc_challenge::random.enabled)ssc_geri::enabled=false;
    if(!notice_known)cosmetics_policy.migrate(had_settings,welcome_seen,!cosmetics_notice_account.empty());
    bool migrate_sharing=!shared_defaults_applied;
    if(migrate_sharing){shared_receive=shared_publish=true;shared_defaults_applied=true;}
    ssc_fp::settings.sanitize();
    if(!quick_freecam_known)quick_mask|=64;
    if(ssc_freecam::photo_key==ssc_freecam::slow_key)ssc_freecam::photo_key=ssc_freecam::slow_key==VK_F8?VK_F9:VK_F8;
    if(!version2||!developer_tools)clock_enabled=false;
    if(migrate_sharing)save();
    if(recording_requested)ssc_record::start(state_dir/L"recordings");
}
void finish_lab_slider(){if(lab_drag>=0){lab_drag=-1;ssc_lab::recompute();dirty=true;}}
void move_lab_slider(int x){float fraction=std::clamp(((x-panel_x)/draw_scale-580)/248.f,0.f,1.f);int lo=lab_drag==1?0:1,hi=lab_drag==0?1000:lab_drag==1?200:int(ssc_lab::target.max_health);ssc_lab::editing=lab_drag;ssc_lab::edit_buffer=std::to_wstring(int(std::lround(lo+(hi-lo)*fraction)));ssc_lab::commit_edit(false);dirty=true;}
void finish_tts_slider(){if(tts_drag){tts_drag=0;save();}}
void set_tts_percent(int id,int value){if(id==1804)ssc_chat_tts::volume=std::clamp(value,0,200);else ssc_chat_tts::speed_percent=std::clamp(value,50,200);ssc_chat_tts::speech().configure(ssc_chat_tts::settings);dirty=true;}
void move_tts_slider(int x){const int low=tts_drag==1804?0:50;const float fraction=std::clamp(((x-panel_x)/draw_scale-560)/350.f,0.f,1.f);set_tts_percent(tts_drag,int(std::lround(low+(200-low)*fraction)));}
void finish_scale(){if(scale_dragging){ui_scale=scale_preview;scale_dragging=false;save();}}
void move_scale(int x){scale_preview=std::clamp(int(std::lround(50+150*(x-scale_drag_left)/std::max(1.f,scale_drag_width))),50,200);dirty=true;}
float ease(float t) {return 1.f-(1.f-t)*(1.f-t)*(1.f-t);}
void advance_animation(float seconds) {
    float goal=opened?1.f:0.f;
    if(!animations){visibility=goal;modal_visibility=manager&&opened?1.f:0.f;}
    else {float delta=std::max(0.f,std::min(seconds,.05f))/(opened?.18f:.14f);visibility=std::max(0.f,std::min(1.f,visibility+(opened?delta:-delta)));float modal_goal=manager&&opened?1.f:0.f;modal_visibility=modal_goal>modal_visibility?std::min(modal_goal,modal_visibility+delta):std::max(modal_goal,modal_visibility-delta);}
}
void refresh_dynamic_panel(ULONGLONG now,bool presence_tick=false) {
    static ULONGLONG holiday_tick=0;
    if(opened&&ssc_holiday::text_active()&&now-holiday_tick>=66){holiday_tick=now;dirty=true;}
    if(opened&&cosmetics_popup){static ULONGLONG notice_at=0;if(now-notice_at>=50){notice_at=now;dirty=true;}return;}
    if(!opened||!manager||ssc_hud::editing)return;
    if(settings_page==34||settings_page==35){static uint64_t assets_revision=0,speech_revision=0;auto asset=ssc_piper::assets().snapshot();auto voice=ssc_chat_tts::speech().revision();if(asset.revision!=assets_revision||voice!=speech_revision){assets_revision=asset.revision;speech_revision=voice;dirty=true;}}
    if(settings_page==34){static uint64_t source_revision=0;if(source_revision!=ssc_chat_tts::source_revision){source_revision=ssc_chat_tts::source_revision;dirty=true;}static size_t count=0;auto next=ssc_chat_tts::speech().voices().size();if(next!=count){count=next;dirty=true;}}
    static bool freecam_notice=false;bool notice=now<ssc_freecam::notice_until;if(notice!=freecam_notice){freecam_notice=notice;dirty=true;}
    static uint64_t sync_revision=0;if(sync_revision!=ssc_achievements::community_sync.revision){sync_revision=ssc_achievements::community_sync.revision;if(settings_page==43)dirty=true;}
    static uint64_t rates_revision=0;if(rates_revision!=ssc_achievements::completion_rates.revision){rates_revision=ssc_achievements::completion_rates.revision;if(settings_page==40||settings_page==41)dirty=true;}
    static uint64_t achievements_revision=0;static std::wstring achievements_status;auto next_achievement_revision=ssc_achievements::engine.ledger.revision;if(achievements_revision!=next_achievement_revision||achievements_status!=ssc_achievements::status){achievements_revision=next_achievement_revision;achievements_status=ssc_achievements::status;if(settings_page==40||settings_page==41||settings_page==-1)dirty=true;}
    static unsigned statistics_revision=0;auto revision=ssc_stats::reader().revision.load();if(statistics_revision!=revision){statistics_revision=revision;if(statistics_select_latest){statistics_round=0;statistics_select_latest=false;}if(settings_page==20||settings_page==21)dirty=true;}
    if(presence_tick&&(settings_page==5||settings_page==16))dirty=true;
    static ULONGLONG caret_at=0;if((picker_editing||private_editing||chat_editing||sound_search_editing||color_editing||rpc_editing||(settings_page==11&&(ssc_lab::picker>=0||ssc_lab::editing>=0)))&&now/500!=caret_at){caret_at=now/500;dirty=true;}
    static ULONGLONG rainbow_at=0;
    if((((settings_page==4||settings_page==31)&&(ssc_names::rainbow||ssc_names::gradient||ssc_names::animation.breathing))||(settings_page==13&&credits_popup&&credits_page==0))&&now-rainbow_at>=50){rainbow_at=now;dirty=true;}
}
void close_menu(bool immediate=false) {ssc_sound::stop_preview();if(cosmetics_popup&&ssc_cosmetic_access::tier(ssc_cosmetic_access::current)!=ssc_cosmetic_access::Tier::checking){cosmetics_notice_account=ssc_cosmetic_access::account_key;save();}if(update_popup||cosmetics_popup)immediate=true;update_popup=false;cosmetics_popup=false;finish_scale();finish_lab_slider();finish_tts_slider();if(manager&&settings_page==8){welcome_seen=true;seen_release_notes=release_notes_id;save();}if(manager&&settings_page==14){seen_release_notes=release_notes_id;save();}if(ssc_hud::editing){ssc_hud::editing=false;save();}finish_hud_drag();opened=false;dirty=true;pressed=0;keyboard_focus=0;cancel_edit();if(immediate){visibility=0;modal_visibility=0;}ReleaseCapture();log("Menu closed");}
void finish_freecam_entry(){
    if(previous_proc&&game_window){
        for(int key=8;key<256;++key)CallWindowProcW(previous_proc,game_window,WM_KEYUP,key,(1LL<<31)|(1LL<<30)|1);
        CallWindowProcW(previous_proc,game_window,WM_LBUTTONUP,0,0);
        CallWindowProcW(previous_proc,game_window,WM_RBUTTONUP,0,0);
    }
    close_menu(true);
}
void show_manager(int page=-1) {
    if(page!=3&&page!=36)ssc_sound::stop_preview();
    if(page!=29)postgame_imported=false;
    if(page==18&&!ssc_names::private_visible())page=-1;
    update_popup=false;cosmetics_popup=false;
    finish_scale();finish_lab_slider();finish_tts_slider();if(page!=11){ssc_lab::picker=-1;ssc_lab::editing=-1;}
    // Navigation inside the full window is not a new opening transition.
    const bool already_visible=manager&&opened&&visibility>0.f;
    finish_hud_drag();ReleaseCapture();cancel_edit();manager=true;settings_page=page;if(page==15){chat_variant=0;chat_new=false;}
    if(!already_visible){modal_visibility=0;visibility=animations?0.f:1.f;}
    dirty=true;hovered=pressed=keyboard_focus=0;controls.clear();
}
void show_quick() {cosmetics_popup=false;update_popup=false;finish_hud_drag();ReleaseCapture();cancel_edit();manager=false;visibility=animations?0.f:1.f;dirty=true;hovered=pressed=keyboard_focus=0;controls.clear();}
void show_cosmetics_notice(){show_quick();cosmetics_popup=true;opened=true;modal_visibility=0;dirty=true;}
void start_live_hud(){log("HUD editor opened");if(!ssc_hud::available(ssc_hud::selected))ssc_hud::selected=ssc_hud::next_item(0,1);finish_hud_drag();ReleaseCapture();cancel_edit();if(ssc_hud::selected!=ssc_hud::achievement_popup)ssc_hud::enabled=true;ssc_hud::editing=true;ssc_hud::capture_frame=true;opened=true;manager=false;visibility=1;modal_visibility=0;controls.clear();pressed=hovered=keyboard_focus=0;dirty=true;save();}
int live_hud_hit(float x,float y){
 auto inside=[&](int i){if(!ssc_hud::visible(i,GetTickCount64()))return false;const auto& a=ssc_hud::items[i];float px=6.f/std::max(1,ssc_hud::view_w),py=6.f/std::max(1,ssc_hud::view_h);return x>=a.x-px&&x<=a.x+a.w*a.scale+px&&y>=a.y-py&&y<=a.y+a.h*a.scale+py;};
 if(inside(ssc_hud::selected))return ssc_hud::selected;
 int best=-1;float area=100;
 for(int i=0;i<int(ssc_hud::items.size());++i)if(inside(i)){const auto& a=ssc_hud::items[i];float size=a.w*a.h*a.scale*a.scale;if(size<area){best=i;area=size;}}
 return best;
}
void live_hud_move(float x,float y){
 if(hud_drag<0)return;
 auto& item=ssc_hud::items[hud_drag];const float dx=x-hud_start_x,dy=y-hud_start_y;
 if(hud_resize)item.scale=hud_item_scale+std::max(dx/live_hud_start_w,dy/live_hud_start_h);
 else{item.x=hud_item_x+dx;item.y=hud_item_y+dy;}
 constrain_hud_item(hud_drag);dirty=true;
}
// Some Proton desktops coalesce or omit WM_MOUSEMOVE during capture.
// Poll only an already-started gesture, and finish it if mouse-up was missed.
void sample_live_hud_drag(int x,int y,int width,int height,bool down){
 if(!ssc_hud::editing||hud_drag<0||width<=0||height<=0)return;
 live_hud_move(float(x)/width,float(y)/height);
 if(!down){finish_hud_drag();ReleaseCapture();}
}
void poll_live_hud_drag(HWND window){
 static const bool wine=GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"wine_get_version")!=nullptr;
 if(!wine||!ssc_hud::editing||hud_drag<0||GetForegroundWindow()!=window)return;
 POINT cursor{};RECT client{};
 if(!GetCursorPos(&cursor)||!ScreenToClient(window,&cursor)||!GetClientRect(window,&client))return;
 sample_live_hud_drag(cursor.x,cursor.y,client.right,client.bottom,(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0);
}
void live_hud_wheel(int delta,int hovered_item){
 if(hud_drag>=0){finish_hud_drag();ReleaseCapture();}
 if(hovered_item>=0)ssc_hud::selected=hovered_item;
 auto& item=ssc_hud::items[ssc_hud::selected];
 item.scale*=std::pow(1.1f,float(delta)/WHEEL_DELTA);
 constrain_hud_item(ssc_hud::selected);save();
}
bool module_ready(int id){
    if(id==285)return ssc_holiday::text_ready.load();
    if(id==2225)return ssc_combat::attached;
    if(id==2227)return ssc_render::dispatch.equation!=nullptr;
    if(id==1950)return ssc_loading_tips::attached;
    if(id==1945||id==1946)return ssc_challenge::view_supported;
    if(id==1948)return ssc_challenge::input_supported;
    if(id==1947)return ssc_render::dispatch.pixel_supported();
    if(id==998||id==1001||id==1002)return ssc_advisor::private_access();
    if(id==510||id==511||(id>=530&&id<=537))return ssc_names::private_visible();
    if(!ssc_compat::initialized)return true;
    if(id==1903)return ssc_challenge::attached&&ssc_challenge::render_supported&&ssc_challenge::blind_supported;
    return (id==1900)?ssc_challenge::attached:(id==1910)?ssc_hud::attached:id==981?ssc_vehicle::attached:id==586?ssc_creator::attached:id==570?ssc_geri::attached:id==330?ssc_auto::supported():id==80?ssc_sound::attached:id==81?ssc_names::attached:id==83?presence_supported:(id==86||id==193)?ssc_hud::attached:true;
}
bool wheel_round_ended=false;
int chaos_options_page=0;
void open_dropdown(int id,std::vector<std::wstring> labels,int choice){dropdown=dropdown==id?-1:id;dropdown_items=std::move(labels);dropdown_choice=choice;dirty=true;}
int parent_page(int page){switch(page){case 41:case 42:case 43:return 40;case 31:return 4;case 35:return 34;case 36:return 3;case 39:return 38;default:return -1;}}
std::vector<ssc_kos::NativeTarget> kos_choices;
std::wstring kos_status;

struct SpeechChoice {int backend=0,index=0;std::string model;};
std::vector<SpeechChoice> speech_choices;
std::vector<std::wstring> speech_options(const std::vector<ssc_chat_tts::InstalledVoice>& voices,const std::vector<ssc_piper::Model>& models){
 speech_choices.clear();std::vector<std::wstring> labels;for(size_t i=0;i<voices.size()&&i<64;++i){speech_choices.push_back({0,int(i),{}});labels.push_back(voices[i].label);}for(const auto& model:models){if(!ssc_piper::identifier(model.id))continue;speech_choices.push_back({1,0,model.id});labels.push_back(ssc_piper::wide(model.label));}return labels;
}
std::wstring command_example(const std::string& action){auto it=std::find_if(ssc_commands::router.bindings.begin(),ssc_commands::router.bindings.end(),[&](const ssc_commands::Binding& item){return item.action==action;});return it==ssc_commands::router.bindings.end()?L"(unassigned)":std::wstring(L"/")+ssc_chat::widen(it->name);}
void select_dropdown(int value){int id=dropdown;dropdown=-1;dirty=true;
 if(id==1602){if(value>=0&&size_t(value)<kos_choices.size()){ssc_kos::NativeTarget next;if(ssc_kos::resolve_choice(kos_choices[size_t(value)],next)){ssc_kos::selected=std::move(next);kos_status.clear();}else{ssc_kos::selected={};kos_status=L"Player is no longer publicly available";}}return;}
 if(id==1802){if(value>=0&&size_t(value)<speech_choices.size()){const auto& choice=speech_choices[size_t(value)];ssc_chat_tts::backend=choice.backend;if(choice.backend==0)ssc_chat_tts::voice_choice=choice.index;else{if(ssc_chat_tts::piper_voice!=choice.model)ssc_chat_tts::piper_speaker=0;ssc_chat_tts::piper_voice=choice.model;}ssc_chat_tts::speech().configure(ssc_chat_tts::settings);save();}return;}if(id==602){statistics_class=std::clamp(value,0,8);statistics_round=0;return;}if(id==610){statistics_round=std::max(0,value);return;}if(id==611){statistics_intervals=4+2*std::clamp(value,0,2);return;}auto& r=ssc_auto::current();if(id==500){chat_variant=std::clamp(value,0,int(ssc_chat::message_count(ssc_chat::slots[ssc_chat::order[ssc_chat::selected]]))-1);chat_editing=false;}else if(id==488){const int levels[]={0,50,75,100,125,150,200,250,300};if(value>=0&&value<9)ssc_sound::set_volume(levels[value]);}else if(id==462){wheel_round_ended=value==1;auto visible=ssc_chat::visible_order(wheel_round_ended);if(std::find(visible.begin(),visible.end(),ssc_chat::selected)==visible.end())ssc_chat::selected=visible.back();chat_variant=0;chat_editing=false;}else if(id==324){auto& slot=ssc_chat::slots[ssc_chat::order[ssc_chat::selected]];slot.icon=value;slot.custom=false;}else if(id==581)r.hold_seconds=value;else if(id==582)r.delay_seconds=value;else if(id==326)r.event=ssc_auto::choice_event(value);else if(id==344)ssc_auto::variable=value;else if(id==405)r.any=value==1;else if(id==406)r.repeats=value+1;else if(id==208){ssc_lab::sort_mode=value;ssc_lab::picker_page=0;}else if(id>=410&&id<413)r.conditions[id-410].stat=value;else if(id>=420&&id<423)r.conditions[id-420].comparison=value;save();}
unsigned& picker_value(){return color_popup==-3?ssc_kos::color_rgb:color_popup<0?ssc_names::solid_rgb:ssc_names::gradient_colors[color_popup];}
void picker_refresh_hex(){wchar_t buffer[8];swprintf(buffer,8,L"%06X",picker_value());picker_hex=buffer;}
void picker_apply(){picker_value()=picker_hsv.rgb();if(color_popup>=-1){ssc_names::gradient=color_popup>=0;if(color_popup<0)ssc_names::rainbow=false;}picker_refresh_hex();dirty=true;}
void close_color_picker(bool cancel){if(color_popup==-2)return;if(cancel){picker_value()=picker_original;if(color_popup>=-1){ssc_names::gradient=picker_old_gradient;ssc_names::rainbow=picker_old_rainbow;}}color_popup=-2;picker_drag=0;picker_editing=false;pressed=keyboard_focus=hovered=0;ReleaseCapture();save();}
void open_color_picker(int slot){color_popup=slot;picker_original=picker_value();picker_old_gradient=ssc_names::gradient;picker_old_rainbow=ssc_names::rainbow;picker_hsv.set(picker_original);picker_refresh_hex();picker_drag=0;picker_editing=false;color_editing=false;pressed=keyboard_focus=hovered=0;dirty=true;}
void move_color_picker(int x,int y){float px=(x-panel_x)/draw_scale,py=(y-panel_y)/draw_scale;
 if(picker_drag==1){picker_hsv.s=unit((px-420)/275);picker_hsv.v=1-unit((py-244)/189);}else if(picker_drag==2)picker_hsv.h=unit((px-420)/275);
 picker_apply();
}
void activate(int id) {
    if(id==2228){auto& v=ssc_fp::settings.ads;v=(v+1)%3;dirty=true;save();return;}
    if(id==2231){auto& v=ssc_fp::settings.smooth_walk;v=!v;ssc_fp::foot={};dirty=true;save();return;}
    if(id==2232){auto& v=ssc_fp::settings.horizon;v=!v;dirty=true;save();return;}
    if(id==2230){auto& v=ssc_fp::settings.hide_shadows;v=!v;dirty=true;save();return;}
    if(id==2229){auto& v=ssc_fp::settings.dynamic;v=!v;dirty=true;save();return;}
    if(id==2200){ssc_freecam::player_view::toggle();dirty=true;return;}
    if(id==2201){show_manager(45);return;}
    if(id==2202){auto& s=ssc_fp::settings;s.separate=!s.separate;save();return;}
    if(id==2224){auto& v=ssc_fp::settings.show_item;v=!v;dirty=true;save();return;}
    if(id==2225){auto& v=ssc_fp::settings.show_hits;v=!v;dirty=true;save();return;}
    if(id==2226){auto& v=ssc_fp::settings.animate;v=!v;dirty=true;save();return;}
    if(id==2227){auto& v=ssc_fp::settings.soften;v=!v;dirty=true;save();return;}
    if(id==2203){fp_binding=!fp_binding;dirty=true;return;}
    if(id>=2220&&id<=2223){ssc_fp::settings.color=id-2220;save();return;}
    if(id==1980)id=1982;
    if(id==1981){achievement_wheel_remainder=0;ssc_achievements::request_statistics();show_manager(40);return;}
    if(id==1982){ssc_achievements::engine.ledger.notifications=!ssc_achievements::engine.ledger.notifications;ssc_achievements::options_changed();dirty=true;return;}
    if(id==1983){ssc_achievements::engine.preview();dirty=true;return;}
    if(id==1984||id==1985||id==1987){achievement_filter=id==1984?0:id==1985?1:2;option_scroll[40]=0;dirty=true;return;}
    if(id==1988){ssc_hud::selected=ssc_hud::achievement_popup;start_live_hud();return;}
    if(id==1989){achievement_sort=AchievementSort((size_t(achievement_sort)+1)%std::size(achievement_sort_labels));option_scroll[40]=0;dirty=true;return;}
    if(id==1994){show_manager(42);return;}
    if(id==1998){show_manager(43);return;}
    if(id==2990){
        using namespace ssc_achievements;
        community_request(community_sync.enabled?community::Action::pause:community::Action::enable);
        dirty=true;return;
    }
    if(id==2993){ssc_achievements::community_request(ssc_achievements::community::Action::start);dirty=true;return;}
    if(id==2991){
        const auto& state=ssc_achievements::community_sync.state;
        if(ssc_achievements::community::hex(state,32)){
            const auto url=L"https://api.epiano7.dev/v1/achievements/link?state="+ssc_chat::widen(state);
            ShellExecuteW(game_window,L"open",url.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        }
        return;
    }
    if(id==2992){ssc_achievements::community_request(ssc_achievements::community::Action::withdraw);dirty=true;return;}
    if(id==1995){
        ssc_sound::stop_preview();
        wchar_t path[32768]{};
        OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=game_window;
        dialog.lpstrFilter=L"Audio files\0*.wav;*.mp3\0\0";dialog.lpstrFile=path;dialog.nMaxFile=32768;
        dialog.lpstrTitle=L"Choose an achievement sound";
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
        if(GetOpenFileNameW(&dialog))ssc_achievements::audio::import_file(path);
        dirty=true;return;
    }
    if(id==1996){ssc_achievements::audio::preview();dirty=true;return;}
    if(id==1997){ssc_sound::stop_preview();ssc_achievements::audio::restore();dirty=true;return;}
    if(id>=1990&&id<1994){auto rows=achievement_rows();size_t row=size_t(option_scroll[40]+id-1990);if(row<rows.size()){achievement_selected=rows[row];show_manager(41);}return;}
    if(id==1901){show_manager(37);return;}
    if(id==1960){show_manager(39);return;}

    if(id==1930||id==1931){chaos_options_page=id-1930;dirty=true;return;}
    if(id==1950){ssc_loading_tips::enabled=!ssc_loading_tips::enabled.load();save();return;}
    if(id==1911){show_manager(38);return;}
    if(id==1900||id==1902||id==1903)ssc_achievements::engine.challenge_changed(true);
    if(id==1910||id==1917||(id>=1940&&id<1949))ssc_achievements::engine.challenge_changed(false);
    if(id==1900){if(ssc_challenge::attached){ssc_challenge::draft_settings_changed();ssc_challenge::random.enabled=!ssc_challenge::random.enabled;ssc_challenge::picker.reset();ssc_challenge::reroller.reset();ssc_challenge::commit={};ssc_challenge::prepared={};ssc_challenge::status=ssc_challenge::random.enabled?L"Waiting for a round":L"Off";if(ssc_challenge::random.enabled)ssc_geri::enabled=false;}save();return;}
    if(id==1903){if(!ssc_challenge::blind_supported)return;ssc_challenge::draft_settings_changed();ssc_challenge::random.blind=!ssc_challenge::random.blind;save();dirty=true;return;}
    if(id==1902){ssc_challenge::draft_settings_changed();ssc_challenge::random.stims=!ssc_challenge::random.stims;save();return;}
    if(id==1910){if(ssc_hud::attached){if(!ssc_challenge::chaos.enabled){show_manager(38);ssc_challenge::status=L"Read the warning and confirm below";}else ssc_challenge::chaos.enabled=false;}save();return;}
    if(id>=1940&&id<1949){size_t effect=size_t(id-1940);if((effect==5||effect==6)&&!ssc_challenge::view_supported)return;if(effect==7&&!ssc_render::dispatch.pixel_supported())return;if(effect==8&&!ssc_challenge::input_supported)return;ssc_challenge::chaos.effects[effect]=!ssc_challenge::chaos.effects[effect];ssc_challenge::chaos.enabled=false;ssc_challenge::chaos.visual_confirmed=false;save();return;}
    if(id==1917){if(ssc_hud::attached){ssc_challenge::chaos.visual_confirmed=true;ssc_challenge::chaos.enabled=true;}dirty=true;return;}
    if(id>=2100&&id<2100+quick_module_count){quick_mask^=1u<<(id-2100);quick_scroll=0;save();return;}
    if(id==2120||id==2121){quick_scroll=std::clamp(quick_scroll+(id==2120?-1:1),0,std::max(0,quick_count()-7));dirty=true;return;}

    if(id==1890){show_manager(parent_page(settings_page));return;}
    if(id==1608){open_color_picker(-3);return;}
    if(id==1600){if(ssc_planned_native::kos)ssc_kos::enabled=!ssc_kos::enabled;save();return;}
    if(id==1601){show_manager(32);return;}
    if(id==1602){kos_choices=ssc_kos::choices();std::vector<std::wstring> names;int current=0;for(size_t i=0;i<kos_choices.size();++i){names.push_back(ssc_chat::widen(kos_choices[i].target.player.handle)+(kos_choices[i].historical?L" (recent)":L""));if(kos_choices[i].actor==ssc_kos::selected.actor)current=int(i);}if(names.empty()){kos_status=L"No public players available";dirty=true;}else open_dropdown(id,names,current);return;}
    if(id==1603){auto status=ssc_kos::add_selected();kos_status=ssc_chat::widen(status);ssc_commands::reply(status);dirty=true;return;}
    if(id==1605){kos_handle_editing=true;edit_cursor.begin(kos_handle.size());dirty=true;return;}
    if(id==1606||id==1607){kos_status=ssc_chat::widen(ssc_kos::manage_handle(kos_handle,id==1606?"add":"remove"));kos_handle_editing=false;dirty=true;return;}
    if(id==1604){if(!ssc_kos::list.entries().empty()){auto account=ssc_kos::list.entries().back().account;ssc_kos::list.remove(account);ssc_kos::save();}dirty=true;return;}
    if(id>=1630&&id<1635){
        const auto index=size_t(option_scroll[32]+id-1630);
        if(index<ssc_kos::list.entries().size())kos_status=ssc_chat::widen(ssc_kos::save_mark(ssc_kos::list.increase(ssc_kos::list.entries()[index].account)));
        dirty=true;return;
    }
    if(id>=1620&&id<1625){size_t index=size_t(option_scroll[32]+id-1620);if(index<ssc_kos::list.entries().size()){auto account=ssc_kos::list.entries()[index].account;ssc_kos::list.remove(account);ssc_kos::save();}dirty=true;return;}
    if(id==1705){command_sender_buffer=ssc_commands::sender_name;command_sender_editing=true;edit_cursor.begin(command_sender_buffer.size());dirty=true;return;}
    if(id==1700){if(ssc_commands::attached)ssc_commands::router.enabled=!ssc_commands::router.enabled;ssc_commands::router.channel=ssc_commands::Channel::unchanged;save();return;}
    if(id==1701){show_manager(33);return;}
    if(id==1702){auto& p=ssc_commands::router.prefix;p=p=='!'?'/':p=='/'?'.':'!';save();return;}
    if(id==1703){ssc_auto::copy_clipboard(game_window,ssc_planned::command_config());ssc_commands::reply("Command settings copied; edit aliases and paste to import");dirty=true;return;}
    if(id==1704){bool ok=ssc_planned::import_commands(ssc_auto::read_clipboard(game_window,8192));ssc_commands::reply(ok?"Command settings imported":"Invalid command configuration");if(ok)save();dirty=true;return;}
    if(id==1850){ssc_sound::pool_choice=ssc_sound::pool_page=0;show_manager(36);return;}
    if(id==1851){ssc_sound::import_pool(game_window,match_sound_level);dirty=true;return;}
    if(id==1852||id==1853){ssc_sound::remove_pool_clip(id==1853);dirty=true;return;}
    if(id==1854){if(ssc_sound::preview_active)ssc_sound::stop_preview();else ssc_sound::preview_pool_clip();dirty=true;return;}
    if(id==1855){show_manager(3);return;}
    if(id==1858){if(ssc_sound::selection<ssc_sound::entries.size())ssc_sound::use_saved_pool(ssc_sound::entries[ssc_sound::selection]);dirty=true;return;}
    if(id==1856||id==1857){if(id==1856){if(ssc_sound::pool_page)--ssc_sound::pool_page;}else if(ssc_sound::selection<ssc_sound::entries.size()&&(ssc_sound::pool_page+1)*6<ssc_sound::pool_count(ssc_sound::entries[ssc_sound::selection]))++ssc_sound::pool_page;ssc_sound::pool_choice=ssc_sound::pool_page*6;dirty=true;return;}
    if(id>=1860&&id<1866){ssc_sound::pool_choice=ssc_sound::pool_page*6+size_t(id-1860);dirty=true;return;}
    if(id==1800){if(ssc_planned_native::tts)ssc_chat_tts::settings.enabled=!ssc_chat_tts::settings.enabled;ssc_chat_tts::speech().configure(ssc_chat_tts::settings);save();return;}
    if(id==1801){ssc_chat_tts::speech().start();show_manager(34);return;}
    if(id==1802){ssc_chat_tts::speech().start();auto labels=speech_options(ssc_chat_tts::speech().voices(),ssc_piper::assets().snapshot().models);int current=0;for(size_t i=0;i<speech_choices.size();++i){const auto& choice=speech_choices[i];if(choice.backend==ssc_chat_tts::backend&&(choice.backend?choice.model==ssc_chat_tts::piper_voice:choice.index==ssc_chat_tts::voice_choice))current=int(i);}if(!labels.empty())open_dropdown(id,labels,current);return;}
    if(id==1803){ssc_chat_tts::speech().preview();return;}
    if(id==1804||id==1805){set_tts_percent(id,(id==1804?ssc_chat_tts::volume:ssc_chat_tts::speed_percent)+1);save();return;}
    if(id==1806){ssc_chat_tts::settings.system=!ssc_chat_tts::settings.system;save();return;}
    if(id==1807){ssc_chat_tts::settings.own=!ssc_chat_tts::settings.own;save();return;}
    if(id==1808){ssc_chat_tts::settings.read_names=!ssc_chat_tts::settings.read_names;save();return;}
    if(id==1810){show_manager(35);return;}
    if(id==1811){ssc_chat_tts::backend=0;auto voices=ssc_chat_tts::speech().voices();auto it=std::find_if(voices.begin(),voices.end(),[](const auto& voice){return voice.label.find(L"David")!=std::wstring::npos;});if(it!=voices.end())ssc_chat_tts::voice_choice=int(it-voices.begin());ssc_chat_tts::speech().configure(ssc_chat_tts::settings);save();return;}
    if(id==1812){auto assets=ssc_piper::assets().snapshot();auto model=std::find_if(assets.models.begin(),assets.models.end(),[](const auto& m){return m.id=="norman";});if(model==assets.models.end())ssc_piper::assets().start(1);else{ssc_chat_tts::backend=1;ssc_chat_tts::piper_voice="norman";ssc_chat_tts::piper_speaker=0;ssc_chat_tts::speech().configure(ssc_chat_tts::settings);save();}dirty=true;return;}
    if(id==1813){ssc_piper::assets().cancel();dirty=true;return;}
    if(id==1814){
     if(!ssc_piper::assets().snapshot().ready){ssc_commands::reply("Download the optional engine before importing a Piper model");return;}
     wchar_t path[32768]{};OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=game_window;dialog.lpstrFilter=L"Piper ONNX models\0*.onnx\0\0";dialog.lpstrFile=path;dialog.nMaxFile=32768;dialog.lpstrTitle=L"Import Piper model (matching .onnx.json required)";dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
     if(GetOpenFileNameW(&dialog))ssc_piper::assets().start(2,std::filesystem::path(path));
     dirty=true;return;
    }
    if(id==1815){auto values=ssc_piper::assets().snapshot().models;if(!values.empty()){auto current=std::find_if(values.begin(),values.end(),[](const auto& v){return v.id==ssc_chat_tts::piper_voice;});size_t index=current==values.end()?0:(size_t(current-values.begin())+1)%values.size();ssc_chat_tts::piper_voice=values[index].id;ssc_chat_tts::piper_speaker=0;save();}dirty=true;return;}
    if(id==1816){ssc_chat_tts::speech().clear();ssc_piper::assets().start(0);dirty=true;return;}
    if(id==1817){auto models=ssc_piper::assets().snapshot().models;if(std::any_of(models.begin(),models.end(),[](const auto& v){return v.id==ssc_chat_tts::piper_voice;})){ssc_chat_tts::backend=1;ssc_chat_tts::speech().configure(ssc_chat_tts::settings);save();}return;}
    if(id==1818){auto values=ssc_piper::assets().snapshot().models;auto model=std::find_if(values.begin(),values.end(),[](const auto& v){return v.id==ssc_chat_tts::piper_voice;});if(model!=values.end()){ssc_chat_tts::piper_speaker=(ssc_chat_tts::piper_speaker+1)%model->speakers;ssc_chat_tts::speech().configure(ssc_chat_tts::settings);save();}return;}
    if(id==1821){show_manager(34);return;}
    if(id==1819){ShellExecuteW(nullptr,L"open",ssc_piper::assets().models().c_str(),nullptr,nullptr,SW_SHOWNORMAL);return;}
    if(id==1809){ssc_chat_tts::speech().clear();return;}
    if(id==3300){ShellExecuteW(nullptr,L"open",L"https://ssg.epiano7.dev/contribute",nullptr,nullptr,SW_SHOWNORMAL);return;}
    if(id==3301){if(!ssc_capture_upload::connect(ssc_auto::read_clipboard(game_window,128)))ssc_capture_upload::status=-1;dirty=true;return;}
    if(id==3302){if(!ssc_capture_upload::enabled.load()&&ssc_capture_upload::token().empty())ssc_capture_upload::status=-1;else ssc_capture_upload::enabled=!ssc_capture_upload::enabled.load();dirty=true;return;}
    if(id==3303){if(!ssc_freecam::capture::writer().retry())ssc_capture_upload::status=-1;dirty=true;return;}
    if(id==3304){ssc_capture_upload::disconnect();dirty=true;return;}

    if(id==1310||id==1311){postgame_graph_metric=id-1310;dirty=true;return;}
    if(id>=1320&&id<1325&&!postgame_imported){postgame_detail=id-1320;postgame_tab=3;dirty=true;return;}
    if(id>=1400&&id<1500&&size_t(id-1400)<postgame_graph_events.size()&&!postgame_imported){auto [round,step]=postgame_graph_events[size_t(id-1400)];postgame_round=round;postgame_build_step=step;postgame_skill_page=0;postgame_tab=1;dirty=true;return;}

    if(id==1125){ssc_review_online::requested=!ssc_review_online::requested;save();return;}
    if(ssc_challenge::blind()&&(id==1300||id==1003||id==1113))return;
    if(id==1300){const auto& rounds=postgame_imported?postgame_import_rounds:ssc_postgame_live::state.rounds;auto analysis=postgame_imported?postgame_import_analysis:postgame_analysis_match==ssc_postgame_live::state.match_id?postgame_analysis:nlohmann::json(nullptr);auto code=ssc_review_share::encode_summary(rounds,analysis);postgame_share_status=code.empty()?"Could not encode this summary":ssc_auto::copy_clipboard(game_window,code)?"Full summary code copied":"Could not copy summary";dirty=true;return;}
    if(id==1301){auto code=ssc_auto::read_clipboard(game_window,ssc_review_share::summary_code_limit);auto summary=ssc_review_share::decode_summary(code);auto build=summary.is_null()?ssc_review_share::decode(code):nlohmann::json(nullptr);if(summary.is_null()&&build.is_null()){postgame_share_status="Clipboard does not contain a valid summary/build code";dirty=true;return;}postgame_import_full=!summary.is_null();postgame_import_analysis=postgame_import_full?summary["analysis"]:nlohmann::json(nullptr);postgame_import_rounds=postgame_import_full?summary["rounds"].get<std::vector<nlohmann::json>>():std::vector<nlohmann::json>{{{"round",1},{"duration_ms",0},{"events",nlohmann::json::array({{{"type",0},{"ms",0},{"build",build}}})}}};show_manager(29);postgame_imported=true;postgame_history_pending=false;postgame_history_error.clear();postgame_saved=false;postgame_tab=postgame_import_full?0:1;postgame_round=0;postgame_build_step=-1;postgame_graph_revision=~0u;postgame_share_status=postgame_import_full?"Shared summary / supplied data":"Legacy build snapshot";dirty=true;return;}
    if(id==1290||id==1291){option_scroll[settings_page]=std::clamp(option_scroll[settings_page]+(id==1290?-1:1),0,option_limits[settings_page]);keyboard_focus=hovered=pressed=0;dirty=true;return;}
    if(id==1127){if(ssc_review_online::requested)ssc_review_online::client().submit(ssc_postgame_live::state.rounds);dirty=true;return;}
    if(id>=1120&&id<=1124){postgame_detail=id-1120;dirty=true;return;}
    if(id==1113){
        if(presence_supported&&rpc_preview.phase==1&&!ssc_review_history::busy.load()){
            show_manager(29);postgame_imported=false;opened=true;postgame_tab=0;postgame_history_error.clear();postgame_history_pending=true;postgame_history_shortcut=false;
            postgame_history_revision=ssc_postgame_live::state.revision;ssc_review_history::load(state_dir/L"recordings");dirty=true;
        }return;
    }
    if(id==1110||id==1111){postgame_build_step=std::max(0,postgame_build_step+(id==1110?-1:1));postgame_skill_page=0;dirty=true;return;}
    if(id==1109&&!postgame_imported){postgame_tab=3;dirty=true;return;}
    if(id>=1100&&id<=1102&&(!postgame_imported||id==1101)){postgame_tab=id-1100;dirty=true;return;}
    if(id==1103||id==1104){postgame_round=std::clamp(postgame_round+(id==1103?-1:1),0,std::max(0,int((postgame_imported?postgame_import_rounds:ssc_postgame_live::state.rounds).size())-1));postgame_skill_page=0;postgame_build_step=-1;dirty=true;return;}
    if(id==1105||id==1106){postgame_skill_page=std::clamp(postgame_skill_page+(id==1105?-1:1),0,8);dirty=true;return;}
    if(id==1107){postgame_binding=!postgame_binding;dirty=true;return;}
    if(id==1108){postgame_binding=false;postgame_hotkey=VK_F7;save();return;}
    if(id==55){menu_binding=!menu_binding;dirty=true;return;}
    if(id==56){menu_binding=false;menu_hotkey=VK_RSHIFT;save();return;}
    if(!module_ready(id))return;
    if(color_editing&&settings_page==18&&id!=536&&id!=537&&!(id>=530&&id<536))commit_text();
    if(color_editing&&settings_page==4&&id!=189&&id!=188&&!(id>=546&&id<=548)&&color_buffer.size()==6)activate(189);
    if(id==504&&settings_page==15){chat_new=false;chat_editing=false;chat_buffer.clear();dirty=true;return;}
    int active_field=chat_field==0?320:chat_field==1?400:chat_field==2?401:450+chat_field-3;
    if(chat_editing&&id!=321&&id!=active_field&&id!=345){commit_text();if(chat_editing)return;}
    if(id!=120&&id!=121)rpc_editing=false;
    if(id!=104)sound_search_editing=false;
    if(id>=1000&&dropdown>=0&&id-1000<int(dropdown_items.size())){select_dropdown(id-1000);return;}
    if(id!=521)private_editing=false;
    if(id!=566&&id!=567&&private_label_editing){if(ssc_names::private_visible()&&valid_private_label(private_label_buffer))private_label=private_label_buffer;private_label_editing=false;save();}
    if(id==585){show_manager(24);}
    else if(id==980){show_manager(26);}
    else if(id==981){if(ssc_vehicle::attached){ssc_vehicle::enabled=!ssc_vehicle::enabled.load();save();}}
    else if(id==586){if(ssc_creator::attached){ssc_creator::hide_crosshair=!ssc_creator::hide_crosshair.load();save();}}
    else if(id==587){show_manager(9);}
    else if(id==588){ssc_freecam::player_view::end();if(ssc_freecam::state.active||ssc_freecam::pending_since){ssc_freecam::stop();dirty=true;}else {if(ssc_freecam::request_start(GetTickCount64()))finish_freecam_entry();dirty=true;}}
    else if(id==592||id==593||id==993){ssc_freecam::select_mode(id==592?0:id==593?1:2);save();}
    else if(id==994||id==995){float old=ssc_freecam::eye_height;ssc_freecam::eye_height=std::clamp(old+(id==994?-1.f:1.f),8.f,64.f);if(ssc_freecam::fps&&ssc_freecam::camera.seeded)ssc_freecam::limit_floor();save();}
    else if(id==962){show_manager(25);}
    else if(id==990){show_manager(27);}
    else if(id==991){capture_binding=true;photo_binding=false;slow_binding=true;dirty=true;}
    else if(id==992){std::error_code error;std::filesystem::create_directories(state_dir/L"captures",error);ShellExecuteW(nullptr,L"open",(state_dir/L"captures").c_str(),nullptr,nullptr,SW_SHOWNORMAL);}
    else if(id==963){ssc_freecam::photo_enabled=!ssc_freecam::photo_enabled;ssc_freecam::photo_frozen=false;save();}
    else if(id==964){capture_binding=false;photo_binding=true;slow_binding=true;dirty=true;}
    else if(id==960){capture_binding=false;photo_binding=false;slow_binding=true;dirty=true;}
    else if(id==961){ssc_freecam::slow_toggle=!ssc_freecam::slow_toggle;ssc_freecam::slow_latched=false;save();}
    else if(id==999){ssc_freecam::hide_all_gui=!ssc_freecam::hide_all_gui;save();}
    else if(id==589){ssc_freecam::hide_hud=!ssc_freecam::hide_hud;save();}
    else if(id==590){ssc_freecam::state.speed=std::clamp(ssc_freecam::state.speed-30,30.f,600.f);save();}
    else if(id==591){ssc_freecam::state.speed=std::clamp(ssc_freecam::state.speed+30,30.f,600.f);save();}
    else if(id>=594&&id<=598){constexpr int distances[]={1000,2000,4000,8000,0};ssc_freecam::draw_distance=distances[id-594];save();}
    else if(id==580){show_manager(23);}
    else if(id==584){auto_rule_editor=true;show_manager(16);}
    else if(id==581||id==582){std::vector<std::wstring> labels;for(int seconds=0;seconds<=60;++seconds)labels.push_back(seconds?std::to_wstring(seconds)+L" seconds":L"Off / immediate");open_dropdown(id,labels,id==581?ssc_auto::current().hold_seconds:ssc_auto::current().delay_seconds);}
    else if(id==583){ssc_auto::current().cancel_on_death=!ssc_auto::current().cancel_on_death;save();}
    else if(id==1971){show_cosmetics_notice();}
    else if(id==560){shared_notice.clear();show_manager(22);}
    else if(id==3400){ssc_privacy::respect=!ssc_privacy::respect.load();ssc_privacy::blocked();save();}
    else if(id==3402){ssc_privacy::resume_uploads();save();dirty=true;}
    else if(id==561){shared_receive=!shared_receive;save();}
    else if(id==562){shared_publish=!shared_publish;save();}
    else if(id==566&&ssc_names::private_visible()){private_label_buffer=private_label;private_label_editing=true;edit_cursor.begin(private_label_buffer.size());dirty=true;}
    else if(id==567&&ssc_names::private_visible()){if(valid_private_label(private_label_buffer))private_label=private_label_buffer;private_label_editing=false;save();}
    else if(id==568&&ssc_names::private_visible()){private_label="Bot highlight";private_label_editing=false;save();}
    else if(id==997){settings_page=28;}
    else if(id==1001){ssc_advisor::use_api=!ssc_advisor::use_api;save();}
    else if(id==1002){ssc_training::enabled=!ssc_training::enabled;save();}
    else if(id==998){if(ssc_advisor::attached){ssc_advisor::enabled=!ssc_advisor::enabled;save();}}
    else if(id==1970){credits_popup=true;credits_page=0;dirty=true;}
    else if(id==571){credits_popup=false;dirty=true;}
    else if(id==572){credits_page=std::max(0,credits_page-1);dirty=true;}
    else if(id==573){credits_page=std::min(2,credits_page+1);dirty=true;}
    else if(id==565){show_manager(4);}
    else if(id==520){show_manager(19);}
    else if(id==521){if(!ssc_auth::service().busy()){private_editing=true;edit_cursor.begin(private_code.size());ssc_auth_privacy::secrets_used=true;dirty=true;}}
    else if(id==522){ssc_auth::service().request(private_code);dirty=true;}
    else if(id==2530){ssc_cup_observer::toggle_sharing();dirty=true;}
    else if(id==2534){ssc_cup_observer::better_spectating=!ssc_cup_observer::better_spectating;save();}
    else if(id==2535){show_manager(44);}
    else if(id==2536){ssc_cup_observer::verify_commentator();dirty=true;}
    else if(id==2537){ssc_cup_observer::toggle_commentator();dirty=true;}
    else if(id==2531){ssc_cup_observer::toggle_override();dirty=true;}
    else if(id==2532&&ssc_cup_observer::tint_supported){ssc_cup_observer::low_hp_tint=!ssc_cup_observer::low_hp_tint;dirty=true;}
    else if(id==2533&&ssc_cup_observer::spectator_labels_supported){ssc_cup_observer::ssc_cup_hide_banner=!ssc_cup_observer::ssc_cup_hide_banner;save();}
    else if(id==510){show_manager(18);}
    else if(id>=530&&id<536){const unsigned colors[]={0xffffff,0x55ccff,0xff66cc,0x66ee99,0xffbc41,0xff6655};ssc_names::bot_rgb=colors[id-530];ssc_names::bot_alpha=255;color_editing=false;bot_color_error=false;save();}
    else if(id==536){if(!color_editing){color_buffer=ssc_names::bot_color_hex();color_editing=true;bot_color_error=false;edit_cursor.begin(color_buffer.size());dirty=true;}}
    else if(id==537){unsigned rgb,alpha;if(ssc_names::parse_bot_color(color_buffer,rgb,alpha)){ssc_names::bot_rgb=rgb;ssc_names::bot_alpha=alpha;color_editing=false;bot_color_error=false;save();}else{bot_color_error=true;dirty=true;}}
    else if(id==511){ssc_auth::service().enable(!ssc_auth::active());dirty=true;}
    else if(id==490){edit_cursor.begin(ssc_lab::query.size());dirty=true;}
    else if(id==487){ssc_sound::toggle_variants();dirty=true;}
    else if(id==488){if(ssc_sound::selection<ssc_sound::entries.size()){auto v=ssc_sound::clip_volume(ssc_sound::entries[ssc_sound::selection]);open_dropdown(id,{L"0%",L"50%",L"75%",L"100%",L"125%",L"150%",L"200%",L"250%",L"300%"},v==0?0:v==50?1:v==75?2:v==100?3:v==125?4:v==150?5:v==200?6:v==250?7:8);}}
    else if(id==489){if(ssc_sound::preview_active)ssc_sound::stop_preview();else ssc_sound::preview_custom(game_window);dirty=true;}
    else if(id==480){show_manager(17);}
    else if(id==967){ssc_freecam::hide_shadows=!ssc_freecam::hide_shadows;save();}
    else if(id==966){ssc_freecam::hide_diagnostics=!ssc_freecam::hide_diagnostics;save();}
    else if(id==982){quick_mask^=128;save();}
    else if(id==965){quick_mask^=64;save();}
    else if(id>=481&&id<=486){quick_mask^=1u<<(id-481);save();}
    else if(id==300&&ssc_chat::attached){ssc_chat::enabled=!ssc_chat::enabled;save();}
    else if(id==301){show_manager(15);}
    else if(id==302){auto_rule_editor=false;auto_list_page=0;ssc_auto::import_pending=ssc_auto::delete_pending=false;show_manager(16);}
    else if(id>=310&&id<=318){ssc_chat::selected=id-310;chat_variant=0;chat_editing=false;dirty=true;}
    else if(id==320){if(chat_editing&&chat_field==0){dirty=true;return;}chat_field=0;chat_buffer=settings_page==15?ssc_chat::message_at(ssc_chat::slots[ssc_chat::order[ssc_chat::selected]],chat_variant):ssc_auto::current().message;chat_editing=true;chat_select_all=false;edit_cursor.begin(chat_buffer.size());dirty=true;}
    else if(id==321){bool ok=false;if(settings_page==15){auto candidate=ssc_chat::slots[ssc_chat::order[ssc_chat::selected]];if(!chat_buffer.empty()){if(chat_new&&!candidate.text.empty()){if(ssc_chat::message_count(candidate)>=ssc_chat::max_messages)return;candidate.variants.push_back(chat_buffer);chat_variant=int(candidate.variants.size());}else ssc_chat::message_at(candidate,chat_new?0:chat_variant)=chat_buffer;}ok=ssc_chat::valid_slot(candidate);if(ok){ssc_chat::slots[ssc_chat::order[ssc_chat::selected]]=candidate;chat_new=false;}}else{auto candidate=ssc_auto::current();if(chat_field==0)candidate.message=chat_buffer;else if(chat_field==1)candidate.name=chat_buffer;else{try{size_t used=0;int value=std::stoi(chat_buffer,&used);if(used!=chat_buffer.size())throw 0;if(chat_field==2)candidate.threshold=value;else candidate.conditions.at(chat_field-3).value=value;}catch(...){ssc_auto::status=L"Enter a valid number";dirty=true;return;}}ok=ssc_auto::valid(candidate);if(ok)ssc_auto::current()=candidate;}if(ok){chat_editing=false;ssc_auto::status.clear();save();}else{ssc_auto::status=L"Check the name, message or number";dirty=true;}}

    else if(id==500){auto& slot=ssc_chat::slots[ssc_chat::order[ssc_chat::selected]];std::vector<std::wstring> labels;for(size_t i=0;i<ssc_chat::message_count(slot);++i){auto label=ssc_chat::message_at(slot,i);if(label.empty())label="Use original message";if(label.size()>30)label=label.substr(0,27)+"...";labels.push_back(ssc_chat::widen(label));}open_dropdown(id,labels,chat_variant);}
    else if(id==501){auto& slot=ssc_chat::slots[ssc_chat::order[ssc_chat::selected]];if(slot.text.empty()||ssc_chat::message_count(slot)<ssc_chat::max_messages){chat_new=true;chat_field=0;chat_buffer.clear();chat_editing=true;chat_select_all=false;edit_cursor.begin(0);dirty=true;}}
    else if(id==502){auto& slot=ssc_chat::slots[ssc_chat::order[ssc_chat::selected]];ssc_chat::remove_message(slot,chat_variant);chat_variant=std::min(chat_variant,int(ssc_chat::message_count(slot))-1);save();}
    else if(id==503){auto& slot=ssc_chat::slots[ssc_chat::order[ssc_chat::selected]];ssc_chat::make_first(slot,chat_variant);chat_variant=0;save();}
    else if(id==322){ssc_chat::move_visible(-1,wheel_round_ended);chat_editing=false;save();}
    else if(id==323){ssc_chat::move_visible(1,wheel_round_ended);chat_editing=false;save();}
    else if(id==324){open_dropdown(id,std::vector<std::wstring>(ssc_chat::names,ssc_chat::names+9),ssc_chat::slots[ssc_chat::order[ssc_chat::selected]].icon);}
    else if(id==462){open_dropdown(id,{L"During round",L"Round ended"},wheel_round_ended?1:0);}
    else if(id==325){ssc_chat::reset();chat_variant=0;chat_editing=false;save();}
    else if(id==328){int slot=ssc_chat::order[ssc_chat::selected];if(ssc_wheel_images::choose(game_window,state_dir,slot)){ssc_chat::slots[slot].custom=true;save();}dirty=true;}
    else if(id==329){ssc_chat::slots[ssc_chat::order[ssc_chat::selected]].custom=false;save();}
    else if(id==326){std::vector<std::wstring> labels;for(int event:ssc_auto::selectable_events)labels.emplace_back(ssc_auto::events[event]);open_dropdown(id,labels,ssc_auto::event_choice(ssc_auto::current().event));}
    else if(id==327){ssc_auto::current().message="GG!";chat_editing=false;save();}
    else if(id==330){ssc_auto::enabled=!ssc_auto::enabled;ssc_auto::engine.reset();save();}
    else if(id==331){auto& r=ssc_auto::current();r.enabled=!r.enabled;save();}
    else if((id==332||id==333)&&!ssc_auto::rules.empty()){ssc_auto::selected=std::clamp(ssc_auto::selected+(id==332?-1:1),0,int(ssc_auto::rules.size())-1);chat_editing=false;ssc_auto::delete_pending=ssc_auto::import_pending=false;dirty=true;}
    else if(id==334&&ssc_auto::rules.size()<12){ssc_auto::rules.push_back({});ssc_auto::selected=int(ssc_auto::rules.size())-1;auto_rule_editor=true;ssc_auto::delete_pending=false;chat_editing=false;save();}
    else if(id==335&&!ssc_auto::rules.empty()){if(ssc_auto::delete_pending){ssc_auto::rules.erase(ssc_auto::rules.begin()+ssc_auto::selected);ssc_auto::current();auto_rule_editor=false;auto_list_page=std::min(auto_list_page,std::max(0,(int(ssc_auto::rules.size())-1)/6));ssc_auto::delete_pending=false;ssc_auto::engine.reset();chat_editing=false;save();}else {ssc_auto::delete_pending=true;dirty=true;}}
    else if(id==336){ssc_auto::status=ssc_auto::copy_clipboard(game_window,ssc_auto::code(ssc_auto::current()))?L"Rule code copied":L"Could not copy rule";dirty=true;}
    else if(id==337){ssc_auto::import_pending=ssc_auto::decode(ssc_auto::read_clipboard(game_window),ssc_auto::imported);ssc_auto::status=ssc_auto::import_pending?L"Review this rule before importing":L"Clipboard does not contain a supported rule code";chat_editing=false;dirty=true;}
    else if(id==338&&ssc_auto::import_pending&&ssc_auto::rules.size()<12){ssc_auto::rules.push_back(ssc_auto::imported);ssc_auto::selected=int(ssc_auto::rules.size())-1;ssc_auto::import_pending=false;auto_rule_editor=false;auto_list_page=ssc_auto::selected/6;ssc_auto::status=L"Imported with rule disabled";save();}
    else if(id==339){ssc_auto::import_pending=ssc_auto::delete_pending=false;dirty=true;}
    else if(id==346){auto_guide=!auto_guide;dirty=true;}
    else if(id==460){auto_guide_page=std::max(0,auto_guide_page-1);dirty=true;}
    else if(id==461){auto_guide_page=std::min((ssc_auto::selectable_variable_count-1)/5,auto_guide_page+1);dirty=true;}
    else if(id==347){auto_guide=false;dirty=true;}
    else if(id==348){if(chat_editing)activate(321);if(chat_editing)return;auto_rule_editor=false;ssc_auto::delete_pending=false;auto_list_page=ssc_auto::selected/6;dirty=true;}
    else if(id==349||id==350){auto_list_page=std::clamp(auto_list_page+(id==349?-1:1),0,std::max(0,(int(ssc_auto::rules.size())-1)/6));dirty=true;}
    else if(id>=360&&id<372){int index=id-360;if(index<int(ssc_auto::rules.size())){ssc_auto::rules[index].enabled=!ssc_auto::rules[index].enabled;save();}}
    else if(id>=380&&id<392){int index=id-380;if(index<int(ssc_auto::rules.size())){ssc_auto::selected=index;auto& rule=ssc_auto::current();if(rule.min_level){rule.conditions.push_back({0,0,rule.min_level});rule.min_level=0;}auto_rule_editor=true;ssc_auto::delete_pending=false;chat_editing=false;dirty=true;}}
    else if(id==400||id==401||(id>=450&&id<453)){int next_field=id==400?1:id==401?2:3+id-450;if(chat_editing&&chat_field==next_field){dirty=true;return;}chat_field=next_field;auto& r=ssc_auto::current();chat_buffer=chat_field==1?r.name:std::to_string(chat_field==2?r.threshold:r.conditions[chat_field-3].value);chat_editing=true;chat_select_all=false;edit_cursor.begin(chat_buffer.size());dirty=true;}
    else if(id==405){open_dropdown(id,{L"All conditions (AND)",L"Any condition (OR)"},ssc_auto::current().any?1:0);}
    else if(id==406){open_dropdown(id,{L"1 time",L"2 times",L"3 times",L"4 times",L"5 times"},ssc_auto::current().repeats-1);}
    else if(id==407&&ssc_auto::current().conditions.size()<3){ssc_auto::current().conditions.push_back({});save();}
    else if(id>=410&&id<413){open_dropdown(id,std::vector<std::wstring>(ssc_auto::condition_labels,ssc_auto::condition_labels+ssc_auto::selectable_condition_count),ssc_auto::current().conditions[id-410].stat);}
    else if(id>=420&&id<423){open_dropdown(id,{L"At least",L"At most",L"Equal to"},ssc_auto::current().conditions[id-420].comparison);}
    else if(id>=430&&id<433){auto& v=ssc_auto::current().conditions;v.erase(v.begin()+id-430);chat_editing=false;save();}
    else if(id==340||id==341){auto& value=ssc_auto::current().threshold;value=std::clamp(value+(id==340?-1:1)*((GetKeyState(VK_SHIFT)&0x8000)?10:1),1,1000);save();}
    else if(id==342||id==343){auto& value=ssc_auto::current().min_level;value=std::clamp(value+(id==342?-1:1),0,1000);save();}
    else if(id==344){ssc_auto::variable=std::clamp(ssc_auto::variable,0,ssc_auto::selectable_variable_count-1);open_dropdown(id,std::vector<std::wstring>(ssc_auto::variable_labels,ssc_auto::variable_labels+ssc_auto::selectable_variable_count),ssc_auto::variable);}
    else if(id==345){ssc_auto::variable=std::clamp(ssc_auto::variable,0,ssc_auto::selectable_variable_count-1);std::string token="{"+std::string(ssc_auto::variables[ssc_auto::variable])+"}";if(!chat_editing||chat_field!=0){chat_field=0;chat_buffer=ssc_auto::current().message;chat_editing=true;edit_cursor.begin(chat_buffer.size());}edit_cursor.insert(chat_buffer,token,100);chat_select_all=false;dirty=true;}

    else if(id==172){ssc_diagnostics::open_logs(state_dir);}
    else if(id==160){if(!presence_supported||rpc_preview.phase!=2)ssc_update::check(state_dir);dirty=true;}
    else if(id==161){if(!presence_supported||rpc_preview.phase==1)ssc_update::apply();dirty=true;}
    else if(id==283){if(ssc_update::valid_version(ssc_update::version)){ssc_update::ignored_version=ssc_update::version;save();}close_menu();}
    else if(id==1500){show_manager(31);}
    else if(id==1501){ssc_names::animation.motion=ssc_cosmetic_animation::Motion((int(ssc_names::animation.motion)+1)%3);save();}
    else if(id==1502){auto& speed=ssc_names::animation.speed_percent;speed=speed>=200?50:std::min(200,((speed/50)+1)*50);save();}
    else if(id==1503){ssc_names::animation.breathing=!ssc_names::animation.breathing;save();}
    else if(id==1504){auto& value=ssc_names::animation.minimum_percent;value=value<55?55:value<80?80:25;save();}
    else if(id==1505){auto& value=ssc_names::animation.period_seconds;value=value<4?4:value<6?6:2;save();}
    else if(id==1506){ssc_names::animation={};save();}
    else if(id==540){ssc_names::gradient=true;color_editing=false;save();}
    else if(id==541||id==542){ssc_names::gradient_count=id==541?2:3;color_editing=false;save();}
    else if(id>=546&&id<=548){if(color_editing)activate(189);cosmetic_stop=id-546;wchar_t value[8];swprintf(value,8,L"%06X",ssc_names::gradient_colors[cosmetic_stop]);color_buffer=value;color_editing=true;edit_cursor.begin(color_buffer.size());dirty=true;}
    else if((id>=543&&id<=545)||id==550){open_color_picker(id==550?-1:id-543);}
    else if(id==553){close_color_picker();}
    else if(id==554){close_color_picker(true);}
    else if(id==556){picker_editing=true;edit_cursor.begin(picker_hex.size());dirty=true;}
    else if(id==180||id==181){ssc_names::rainbow=id==180;ssc_names::gradient=false;cosmetic_stop=-1;color_editing=false;save();}
    else if(id>=182&&id<=187){const unsigned colors[]={0xffffff,0x55ccff,0xff66cc,0x66ee99,0xffbb44,0xff6655};ssc_names::solid_rgb=colors[id-182];ssc_names::rainbow=false;ssc_names::gradient=false;cosmetic_stop=-1;save();}
    else if(id==188){cosmetic_stop=-1;if(color_editing){dirty=true;return;}wchar_t value[8];swprintf(value,8,L"%06X",ssc_names::solid_rgb);color_buffer=value;color_editing=true;edit_cursor.begin(color_buffer.size());dirty=true;}
    else if(id==189){if(color_buffer.size()==6){auto value=std::stoul(color_buffer,nullptr,16);if(cosmetic_stop>=0){ssc_names::gradient_colors[cosmetic_stop]=value;ssc_names::gradient=true;}else {ssc_names::solid_rgb=value;ssc_names::rainbow=false;ssc_names::gradient=false;}color_editing=false;save();}}
    else if(id==170){opened=true;show_manager(8);}
    else if(id==171){close_menu();}
    else if(id==285){ssc_holiday::all_text=!ssc_holiday::all_text.load();dirty=true;save();}
    else if(id==284){ssc_holiday::enabled=!ssc_holiday::enabled.load();dirty=true;save();}
    else if(id==280){show_update_notes=!show_update_notes;save();}
    else if(id==281){opened=true;show_manager(14);}
    else if(id==282){close_menu();}
    else if(id==105){ssc_sound::preview_original();dirty=true;}
    else if(id==1)close_menu();
    else if(id==3)show_manager();
    else if(id==4){ssc_freecam::player_view::end();ssc_challenge::stop();ssc_kos::enabled=false;ssc_commands::router.enabled=false;ssc_commands::router.channel=ssc_commands::Channel::unchanged;ssc_chat_tts::settings.enabled=false;ssc_chat_tts::speech().configure(ssc_chat_tts::settings);ssc_capture_upload::enabled=false;ssc_dark_flash::enabled=false;ssc_vehicle::enabled=false;ssc_freecam::stop();ssc_creator::hide_crosshair=false;ssc_geri::enabled=false;ssc_auth::service().enable(false);ssc_auto::enabled=false;ssc_auto::engine.reset();ssc_chat::enabled=false;ssc_hud::enabled=false;sound_requested=false;ssc_sound::set_enabled(false);cosmetic_requested=false;rpc_requested=false;clock_enabled=false;save();}
    else if(id==5)show_quick();
    else if(id>=10&&id<=12){show_manager(id==10?-1:id-10);}
    else if(id==40){animations=!animations;visibility=opened?1.f:0.f;modal_visibility=opened&&manager?1.f:0.f;save();}
    else if(id==41&&developer_tools){clock_enabled=!clock_enabled;save();}
    else if(id>=50&&id<=52){ui_scale=id==50?85:id==51?100:115;save();}
    else if(id==54){ui_scale=100;save();}
    else if(id==80){sound_requested=!sound_requested;ssc_sound::set_enabled(sound_requested);ssc_sound::status=sound_requested?L"Sound replacements enabled; restart if newly configured":L"Sound replacements off";save();}
    else if(id==81){cosmetic_requested=!cosmetic_requested;save();}
    else if(id==82){match_sound_level=!match_sound_level;save();}
    else if(id==86){ssc_hud::enabled=!ssc_hud::enabled;save();}
    else if(id==94){if(module_ready(86))start_live_hud();else show_manager(6);}
    else if(id==146){if(module_ready(86))start_live_hud();}
    else if(id==147)close_menu(true);
    else if(id==148){ssc_hud::reset_item(ssc_hud::items[ssc_hud::selected]);constrain_hud_item(ssc_hud::selected);save();}
    else if(id==143){show_manager(10);}
    else if(id==190){ssc_hud::reset();save();show_manager(6);}
    else if(id==191){show_manager(6);}
    else if(id==997){settings_page=28;}
    else if(id==998){if(ssc_advisor::attached){ssc_advisor::enabled=!ssc_advisor::enabled;save();}}
    else if(id==570){if(ssc_geri::attached){ssc_geri::enabled=!ssc_geri::enabled.load();if(ssc_geri::enabled){ssc_challenge::random.enabled=false;ssc_challenge::picker.reset();}save();}}
    else if(id==193){ssc_cooldown::settings.enabled=!ssc_cooldown::settings.enabled;ssc_cooldown::tracker.clear();save();}
    else if(id>=197&&id<=199){ssc_cooldown::settings.duration_ms=id==197?1000:id==198?1500:2500;save();}
    else if(id==1201){show_manager(30);}
    else if(id==1202){ssc_flash_image::mode=0;save();}
    else if(id==1203&&ssc_flash_image::ready()){ssc_flash_image::mode=1;save();}
    else if(id==1204){if(ssc_flash_image::choose(game_window,state_dir)){ssc_dark_flash::enabled=true;save();}dirty=true;}
    else if(id==1200){ssc_dark_flash::enabled=!ssc_dark_flash::enabled.load();save();}
    else if(id==192){ssc_hud::hover_fade=!ssc_hud::hover_fade;save();}
    else if(id==13){show_manager(9);}
    else if(id==15){show_manager(12);}
    else if(id==270){recording_requested=!recording_requested;if(recording_requested)ssc_record::start(state_dir/L"recordings");else ssc_record::stop();save();}
    else if(id==271){ShellExecuteW(nullptr,L"open",(state_dir/L"recordings").c_str(),nullptr,nullptr,SW_SHOWNORMAL);}
    else if(id==1003){postgame_imported=false;if(presence_supported&&rpc_preview.phase==1&&ssc_postgame_live::state.rounds.empty()){activate(1113);}else if((presence_supported&&rpc_preview.phase==1)||ssc_postgame_live::state.eligible){show_manager(29);opened=true;postgame_history_error.clear();postgame_round=std::max(0,int(ssc_postgame_live::state.rounds.size())-1);}}
    else if(id>=1870&&id<=1872){module_filter=id-1870;option_scroll[-1]=0;dirty=true;}
    else if(id==600){statistics_round=0;statistics_select_latest=true;show_manager(20);ssc_stats::refresh(state_dir/L"recordings");}
    else if(id==601){statistics_round=0;statistics_select_latest=true;ssc_stats::refresh(state_dir/L"recordings");dirty=true;}
    else if(id==602){std::vector<std::wstring> choices;for(auto name:ssc_stats::classes)choices.push_back(ssc_chat::widen(name));open_dropdown(602,choices,statistics_class);}
    else if(id==603||id==604){auto report=ssc_stats::snapshot();auto rows=ssc_stats::runs(*report,statistics_class);statistics_round=std::clamp(statistics_round+(id==603?-1:1),0,std::max(0,int(rows.size())-1));dirty=true;}
    else if(id==608){show_manager(21);}
    else if(id==609){show_manager(20);}
    else if(id==610){auto report=ssc_stats::snapshot();auto runs=ssc_stats::runs(*report,statistics_class);std::vector<std::wstring> names;for(size_t i=0;i<runs.size();++i)names.push_back(L"Run "+std::to_wstring(i+1)+(i==0?L" (latest) - ":L" - ")+ssc_stats::local_date(runs[i].started_utc_ms));if(!names.empty())open_dropdown(610,names,statistics_round);}
    else if(id==612){statistics_all_runs=!statistics_all_runs;dirty=true;}
    else if(id==611){open_dropdown(611,{L"Light grid",L"Standard grid",L"Detailed grid"},(statistics_intervals-4)/2);}
    else if(id>=605&&id<=607){statistics_metric=id-605;dirty=true;}
    else if(id==260){if(ssc_lab::duel_playing)ssc_lab::duel_playing=false;else ssc_lab::start_duel();dirty=true;}
    else if(id==276){ShellExecuteW(nullptr,L"open",L"https://discord.gg/skillshotcity",nullptr,nullptr,SW_SHOWNORMAL);}
    else if(id==261){++ssc_lab::seed;ssc_lab::recompute();dirty=true;}
    else if(id==262||id==263){if(!ssc_lab::shotgun_column(id-262))ssc_lab::miss_enabled[id-262]=!ssc_lab::miss_enabled[id-262];ssc_lab::recompute();dirty=true;}
    else if(id==264||id==265){int col=id-264;if(ssc_lab::shotgun_column(col)){auto& value=ssc_lab::pellet_hit_percent[col];value=value>=100?5:std::min(100u,value+5);save();}else{auto& value=ssc_lab::miss_percent[col];value=value>=100?0:value+10;}ssc_lab::recompute();dirty=true;}
    else if(id==16){show_manager(13);}
    else if(id==272){ssc_lab::comparison_count=std::min(4,ssc_lab::comparison_count+1);dirty=true;}
    else if(id==273){ssc_lab::comparison_count=std::max(2,ssc_lab::comparison_count-1);dirty=true;}
    else if(id==274||id==275){ssc_lab::open_picker(id-272);edit_cursor.begin(ssc_lab::query.size());dirty=true;}
    else if(id==14){ssc_lab::refresh();show_manager(11);}
    else if(id>=200&&id<=203){ssc_lab::select(id>=202,id%2?1:-1);ssc_lab::recompute();dirty=true;}
    else if(id==204){ssc_lab::refresh();dirty=true;}
    else if(id==205){ssc_lab::guards=!ssc_lab::guards;ssc_lab::recompute();dirty=true;}
    else if(id==206||id==207){ssc_lab::open_picker(id-206);edit_cursor.begin(ssc_lab::query.size());dirty=true;}
    else if(id==208){open_dropdown(id,{L"Name A-Z",L"Fire rate",L"Game DPS"},ssc_lab::sort_mode);}
    else if(id>=230&&id<=233){ssc_lab::editing=-1;ssc_lab::tab=id-230;controls.clear();dirty=true;}
    else if(id>=250&&id<=254){if(ssc_lab::commit_edit()){ssc_lab::begin_edit(id-250);edit_cursor.begin(ssc_lab::edit_buffer.size());}dirty=true;}
    else if(id==255){ssc_lab::allow_reload=!ssc_lab::allow_reload;ssc_lab::recompute();dirty=true;}
    else if(id==256){ssc_lab::target={};ssc_lab::damage_percent=ssc_lab::reload_percent=100;ssc_lab::allow_reload=true;ssc_lab::guards=false;ssc_lab::editing=-1;ssc_lab::recompute();dirty=true;}
    else if(id>=240&&id<=245){ssc_lab::duel_shown=false;ssc_lab::duel_playing=false;int col=(id-240)%2;auto& cursor=ssc_lab::shot_cursor[col];auto count=ssc_lab::trials[col].shots.size();if(id<242)cursor=std::min(cursor+1,count);else if(id<244)cursor=0;else cursor=count;dirty=true;}
    else if(id==209){ssc_lab::picker=-1;dirty=true;controls.clear();}
    else if(id==210){if(ssc_lab::picker_page>=6)ssc_lab::picker_page-=6;dirty=true;}
    else if(id==211){if(ssc_lab::picker_page+6<ssc_lab::filtered().size())ssc_lab::picker_page+=6;dirty=true;}
    else if(id>=220&&id<226){auto results=ssc_lab::filtered();auto row=ssc_lab::picker_page+id-220;if(row<results.size()){ssc_lab::column(ssc_lab::picker)=results[row];ssc_lab::picker=-1;ssc_lab::recompute();controls.clear();dirty=true;}}
    else if(id==144||id==145){ssc_hud::selected=ssc_hud::next_item(ssc_hud::selected,id==144?-1:1);dirty=true;}
    else if(id==83){rpc_requested=!rpc_requested;save();}
    else if(id==85){rpc_rating=!rpc_rating;save();}
    else if(id==84){rpc_timer=!rpc_timer;save();}
    else if(id==120){rpc_editing=true;rpc_select_all=false;rpc_error=false;rpc_buffer=std::wstring(rpc_id.begin(),rpc_id.end());edit_cursor.begin(rpc_buffer.size());dirty=true;}
    else if(id==121){std::string value(rpc_buffer.begin(),rpc_buffer.end());if(value.empty()||ssc_rpc::valid_id(value)){rpc_id=value.empty()?ssc_rpc::bundled_application_id:value;rpc_editing=false;rpc_error=false;save();}else {rpc_error=true;dirty=true;}}
    else if(id>=91&&id<=93){int page=id==91?3:id==92?4:5;show_manager(page);}
    else if(id==100){if(sound_page>=5)sound_page-=5;dirty=true;}
    else if(id==101){if(sound_page+5<sound_results.size())sound_page+=5;dirty=true;}
    else if(id==102){if(ssc_sound::selection<ssc_sound::entries.size()&&(ssc_sound::shared_category(ssc_sound::entries[ssc_sound::selection])||ssc_sound::pool_count(ssc_sound::entries[ssc_sound::selection])))ssc_sound::import_pool(game_window,match_sound_level);else ssc_sound::import_selected(game_window,match_sound_level);if(IsWindow(game_window)&&GetForegroundWindow()==game_window){opened=true;manager=true;settings_page=3;visibility=1.f;modal_visibility=1.f;}dirty=true;}
    else if(id==103){if(ssc_sound::selection<ssc_sound::entries.size()&&(ssc_sound::shared_category(ssc_sound::entries[ssc_sound::selection])||(ssc_sound::entries[ssc_sound::selection].music&&ssc_sound::pool_count(ssc_sound::entries[ssc_sound::selection]))))ssc_sound::restore_category();else ssc_sound::remove_selected();dirty=true;}
    else if(id==104){sound_search_editing=true;edit_cursor.begin(sound_query.size());dirty=true;}
    else if(id>=110&&id<115){size_t index=sound_page+id-110;if(index<sound_results.size())ssc_sound::selection=sound_results[index];dirty=true;}

}
int hit(int x,int y) {
    if(!opened||visibility<.85f)return 0;
    float lx=(x-panel_x)/draw_scale,ly=(y-panel_y)/draw_scale;
    for(auto it=controls.rbegin();it!=controls.rend();++it){auto& c=*it;if(dropdown>=0&&c.id<1000&&c.id!=dropdown)continue;if(c.enabled&&lx>=c.x&&lx<c.x+c.w&&ly>=c.y&&ly<c.y+c.h&&inside_wheel(c.id,lx,ly))return c.id;}
    return 0;
}
void place_caret(int id,int screen_x);
template<class S,class Accept> bool edit_input(S& value,UINT message,WPARAM wp,size_t limit,Accept accept,HWND window){
 bool ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0,shift=(GetKeyState(VK_SHIFT)&0x8000)!=0;
 if(message==WM_KEYDOWN){
  // WM_CHAR inserts printable input; do not let Space activate a menu button first.
  if(wp==VK_SPACE)return true;
  if(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_HOME||wp==VK_END){edit_cursor.move(value,int(wp),shift,ctrl);dirty=true;return true;}
  if(wp==VK_DELETE){edit_cursor.del(value);dirty=true;return true;}
  if(ctrl&&wp=='A'){edit_cursor.anchor=0;edit_cursor.pos=value.size();dirty=true;return true;}
  if(ctrl&&(wp=='C'||wp=='X')){edit_cursor.clamp(value);if(edit_cursor.selected()){auto part=value.substr(std::min(edit_cursor.pos,edit_cursor.anchor),std::max(edit_cursor.pos,edit_cursor.anchor)-std::min(edit_cursor.pos,edit_cursor.anchor));if(ssc_auto::copy_clipboard(window,std::string(part.begin(),part.end()))&&wp=='X')edit_cursor.erase(value);}dirty=true;return true;}
  if(ctrl&&wp=='V'){auto incoming=ssc_auto::read_clipboard(window);if(incoming.empty())return true;S text;for(auto c:incoming){if(!accept(unsigned(c)))return true;text+=typename S::value_type(c);}edit_cursor.insert(value,text,limit);dirty=true;return true;}
 }
 if(message==WM_CHAR){unsigned c=unsigned(wp);if(c==8)edit_cursor.backspace(value);else if(!ctrl&&accept(c))edit_cursor.insert(value,S(1,typename S::value_type(c)),limit);dirty=true;return true;}
 return false;
}
bool postgame_shortcut_available(){
    if(ssc_challenge::blind())return false;
    return postgame_visible()||(ssc_postgame_live::state.eligible&&!ssc_postgame_live::state.rounds.empty())||(presence_supported&&rpc_preview.phase==1);
}
void toggle_postgame_shortcut(){
    if(ssc_challenge::blind())return;
    if(postgame_visible()){close_menu(true);return;}
    if(presence_supported&&rpc_preview.phase==1&&ssc_postgame_live::state.rounds.empty()){
        // Open immediately; disk history and API results never gate the window.
        show_manager(29);opened=true;visibility=1;postgame_tab=0;postgame_imported=false;postgame_history_error.clear();postgame_history_revision=ssc_postgame_live::state.revision;
        if(ssc_review_history::busy.load()){postgame_history_pending=true;dirty=true;return;}
        postgame_history_pending=postgame_history_shortcut=true;postgame_history_revision=ssc_postgame_live::state.revision;
        ssc_review_history::load(state_dir/L"recordings");return;
    }
    postgame_history_pending=postgame_history_shortcut=false;postgame_imported=false;postgame_history_error.clear();
    if(ssc_postgame_live::state.eligible)postgame_saved=false;
    show_manager(29);opened=true;visibility=1;postgame_tab=0;postgame_round=std::max(0,int(ssc_postgame_live::state.rounds.size())-1);postgame_skill_page=0;postgame_build_step=-1;
}
void refresh_postgame_history(){
    if(!postgame_history_pending||ssc_review_history::busy.load())return;
    postgame_history_pending=false;bool shortcut=postgame_history_shortcut;postgame_history_shortcut=false;
    auto saved=std::atomic_load(&ssc_review_history::result);
    if((!postgame_visible()&&!shortcut)||!presence_supported||rpc_preview.phase!=1||postgame_history_revision!=ssc_postgame_live::state.revision)return;
    if(shortcut){
        if(!saved||!saved->error.empty()||saved->rounds.empty())return;
        show_manager(29);opened=true;visibility=1;postgame_tab=0;postgame_imported=false;postgame_skill_page=0;
    }
    postgame_history_error=saved?ssc_chat::widen(saved->error):L"Could not load saved match.";
    if(saved&&saved->error.empty()){
        ssc_postgame_art::images=saved->icons;ssc_postgame_art::states.clear();
        ssc_postgame_live::state.rounds.clear();ssc_postgame_live::state.bytes=0;
        for(const auto& round:saved->rounds)ssc_postgame_live::state.capture(round);
        postgame_round=std::max(0,int(saved->rounds.size())-1);postgame_build_step=-1;
        postgame_saved=true;if(ssc_review_online::requested)ssc_review_online::client().load(ssc_postgame_live::state.match_id);
    }dirty=true;
}
bool kos_context_tab_release=false;
std::string local_command(const std::string& action,const std::string& argument){
 if(action=="summary"){toggle_postgame_shortcut();return "Match summary";}
 if(action=="record")return recording_requested?"Recording is on":"Recording is off";
 if(action=="tts"){
  auto split=argument.find(' ');auto verb=ssc_kos::canonical(argument.substr(0,split));auto rest=split==std::string::npos?std::string{}:argument.substr(split+1);auto first=rest.find_first_not_of(" \t");rest=first==std::string::npos?std::string{}:rest.substr(first);
  if(verb=="mute"||verb=="unmute"||verb=="volume")return local_command(verb,rest);
  if(verb=="mutelist"){auto names=ssc_chat_tts::speech().muted();std::string out="Muted for TTS:";if(names.empty())return "No speakers muted for TTS";for(const auto& name:names)out+="\n"+name;return out;}
  if(verb=="on"&&ssc_planned_native::tts)ssc_chat_tts::settings.enabled=true;else if(verb=="off")ssc_chat_tts::settings.enabled=false;else return "Use /tts on|off|mute NAME|unmute NAME|mutelist|volume 0-200";
  ssc_chat_tts::speech().configure(ssc_chat_tts::settings);save();return ssc_chat_tts::settings.enabled?"Chat speech on":"Chat speech off";
 }
 if(action=="volume"){if(argument.empty()||argument.size()>3||argument.find_first_not_of("0123456789")!=std::string::npos)return "Use /tts volume 0 to 200";int n=std::stoi(argument);if(n>200)return "Use volume 0 to 200";ssc_chat_tts::volume=n;save();return "Speech volume "+std::to_string(n);}
 if(action=="mute"||action=="unmute"){if(!ssc_kos::valid_text(argument,128))return "Use /tts mute NAME or /tts unmute NAME";ssc_chat_tts::speech().mute(argument,action=="mute");return action=="mute"?"Muted for local chat speech":"Unmuted for local chat speech";}
  if(action=="kos"){
   if(argument.empty()){opened=true;show_manager(32);return "KOS list";}
   if(argument=="list"){
    std::string out="KOS kills remaining";
    for(const auto& e:ssc_kos::list.entries())out+="\n"+e.handle+" x"+std::to_string(e.marks);
    return out;
   }
   const auto split=argument.find_first_of(" \t");
   const auto verb=ssc_kos::canonical(argument.substr(0,split));
   if(verb=="add"||verb=="remove"){
    if(split==std::string::npos)return "Use /kos add HANDLE or /kos remove HANDLE";
    return ssc_kos::manage_handle(argument.substr(split+1),verb);
   }
   const auto count=ssc_kos::parse_count(argument);
   if(!count.valid)return "Use a kill count from 1 to "+std::to_string(ssc_kos::List::max_marks);
   return ssc_kos::manage_handle(std::string(count.handle),count.marks?"add":"toggle",count.marks);
  }
 return "Unknown local action";
}
LRESULT CALLBACK window_proc(HWND window,UINT message,WPARAM wp,LPARAM lp) {
    if(window==game_window&&message==WM_SIZE)ssc_chat::chat_viewport_dc=nullptr;
    if(ssc_commands::slash_input(message,wp,lp,opened||visibility>0.f||ssc_hud::editing||ssc_freecam::state.active||((message==WM_KEYDOWN||message==WM_KEYUP)&&int(wp)==menu_hotkey)))return 0;


    if(message==WM_KEYUP&&wp==VK_TAB&&kos_context_tab_release){kos_context_tab_release=false;return CallWindowProcW(previous_proc,window,message,wp,lp);}
    const int report_key=physical_menu_key(wp,lp);
    const bool report_down=message==WM_KEYDOWN||message==WM_SYSKEYDOWN;
    const bool report_up=message==WM_KEYUP||message==WM_SYSKEYUP;
    if(message==WM_KILLFOCUS||(message==WM_ACTIVATEAPP&&!wp)){postgame_tab_up=false;postgame_binding=false;postgame_binding_release=0;}
    if(postgame_binding_release){
        if(message==WM_CHAR||message==WM_SYSCHAR)return 0;
        if(report_key==postgame_binding_release&&(report_down||report_up)){if(report_up)postgame_binding_release=0;return 0;}
    }
    if(postgame_binding&&opened&&manager&&settings_page==28&&report_down){
        if(!(lp&(1LL<<30))){
            if(report_key==VK_ESCAPE){postgame_binding=false;postgame_binding_release=report_key;dirty=true;}
            else if(valid_menu_key(report_key)&&report_key!=menu_hotkey){postgame_hotkey=report_key;postgame_binding=false;postgame_binding_release=report_key;save();}
        }return 0;
    }
    if(report_up&&report_key==postgame_hotkey&&postgame_tab_up){postgame_tab_up=false;return 0;}
    if(report_down&&report_key==postgame_hotkey&&!menu_binding&&!ssc_hud::editing&&postgame_shortcut_available()){
        postgame_tab_up=true;if(!(lp&(1LL<<30)))toggle_postgame_shortcut();return 0;
    }

    if(message==WM_KILLFOCUS||(message==WM_ACTIVATEAPP&&!wp))ssc_freecam::suspend_focus();
    if(message==WM_SETFOCUS||(message==WM_ACTIVATEAPP&&wp))ssc_freecam::resume_focus();
    if(message==WM_DESTROY)ssc_freecam::lose_focus();
    if(message==WM_POWERBROADCAST&&(wp==PBT_APMSUSPEND||wp==PBT_APMRESUMEAUTOMATIC||wp==PBT_APMRESUMESUSPEND||wp==PBT_APMRESUMECRITICAL)){ssc_freecam::lose_focus();ssc_beta::service().invalidate();ssc_auth::service().invalidate();dirty=true;}
    if(message==WM_DESTROY){ssc_chat_tts::speech().stop();ssc_piper::assets().stop();ssc_beta::service().stop();ssc_auth::service().stop();}
    if(opened&&!manager&&quick_count()>7&&message==WM_MOUSEWHEEL){quick_scroll=std::clamp(quick_scroll-GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA,0,quick_count()-7);dirty=true;return 0;}
    if(opened&&manager&&option_limits.count(settings_page)&&message==WM_MOUSEWHEEL){POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(window,&p);float x=(p.x-panel_x)/draw_scale,y=(p.y-panel_y)/draw_scale;if(x>=260&&x<=1100&&y>=155&&y<=640){const int delta=GET_WHEEL_DELTA_WPARAM(wp);const int rows=settings_page==40?achievement_wheel_step(delta):delta/WHEEL_DELTA;if(rows){option_scroll[settings_page]=std::clamp(option_scroll[settings_page]-rows,0,option_limits[settings_page]);keyboard_focus=hovered=pressed=0;dirty=true;}return 0;}}
    if(opened&&dropdown>=0){if(message==WM_MOUSEWHEEL){dropdown_choice=std::clamp(dropdown_choice-GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA,0,int(dropdown_items.size())-1);dirty=true;return 0;}if(message==WM_KEYDOWN){if(wp==VK_ESCAPE){dropdown=-1;dirty=true;suppress_escape_up=true;return 0;}if(wp==VK_UP||wp==VK_DOWN||wp==VK_TAB){dropdown_choice=std::clamp(dropdown_choice+(wp==VK_UP?-1:1),0,int(dropdown_items.size())-1);dirty=true;return 0;}if(wp==VK_RETURN){select_dropdown(dropdown_choice);return 0;}}if(message==WM_LBUTTONDOWN&&hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp))==0){dropdown=-1;pressed=0;dirty=true;return 0;}}

    if(opened&&manager&&settings_page==3&&message==WM_MOUSEWHEEL){POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(window,&p);float x=(p.x-panel_x)/draw_scale,y=(p.y-panel_y)/draw_scale;if(x>=266&&x<=1086&&y>=187&&y<=452){sound_wheel_remainder+=GET_WHEEL_DELTA_WPARAM(wp);int steps=sound_wheel_remainder/WHEEL_DELTA;sound_wheel_remainder%=WHEEL_DELTA;int last=std::max(0,int(sound_results.size())-5);sound_page=size_t(std::clamp(int(sound_page)-steps,0,last));dirty=true;return 0;}}
    const int physical_key=physical_menu_key(wp,lp);
    const bool key_down=message==WM_KEYDOWN||message==WM_SYSKEYDOWN;
    const bool key_up=message==WM_KEYUP||message==WM_SYSKEYUP;
    if(message==WM_KILLFOCUS||(message==WM_ACTIVATEAPP&&!wp)){menu_binding=false;menu_binding_release=0;}
    if(message==WM_KILLFOCUS||message==WM_DESTROY||(message==WM_ACTIVATEAPP&&!wp)){
        fp_binding=false;fp_release=0;ssc_freecam::player_view::captured=0;ssc_freecam::player_view::ground_aim=false;
    }
    if(fp_drag&&(message==WM_CAPTURECHANGED||message==WM_KILLFOCUS)){fp_drag=0;save();}
    if(window==game_window){
        using ssc_freecam::player_view::button;
        if(message==WM_RBUTTONUP&&button(1,false))return 0;
        if(message==WM_MBUTTONUP&&button(2,false))return 0;
        if(!opened&&ssc_fp::live){
            if((key_down&&wp==VK_MENU)||GetKeyState(VK_MENU)<0)
                ssc_freecam::player_view::pause();
            else if((key_down&&wp==VK_CONTROL)||GetKeyState(VK_CONTROL)<0)
                ssc_freecam::player_view::skill_cursor();
            else if((message==WM_RBUTTONDOWN||message==WM_RBUTTONDBLCLK)&&button(1,true))return 0;
            else if((message==WM_MBUTTONDOWN||message==WM_MBUTTONDBLCLK)&&button(2,true))return 0;
        }
        if(message>=WM_MOUSEFIRST&&message<=WM_MOUSELAST&&ssc_freecam::player_view::captured)
            wp&=~WPARAM(ssc_freecam::player_view::captured==1?MK_RBUTTON:MK_MBUTTON);
    }
    if(key_up&&fp_release&&physical_key==fp_release){fp_release=0;return 0;}
    if(key_down&&fp_release&&physical_key==fp_release&&(lp&(1LL<<30)))return 0;
    if(opened&&manager&&settings_page==45){
        if(fp_binding&&key_down){
            if(wp==VK_ESCAPE){fp_binding=false;suppress_escape_up=true;dirty=true;}
            else if(fp_key_ok(physical_key)){ssc_fp::settings.key=physical_key;fp_binding=false;fp_release=physical_key;save();}
            return 0;
        }
        if(message==WM_LBUTTONDOWN){
            int id=hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
            if(id>=2210&&id<=2215){keyboard_focus=fp_drag=id;fp_move(GET_X_LPARAM(lp));SetCapture(window);return 0;}
        }
        if(message==WM_MOUSEMOVE&&fp_drag){fp_move(GET_X_LPARAM(lp));return 0;}
        if(message==WM_LBUTTONUP&&fp_drag){fp_move(GET_X_LPARAM(lp));fp_drag=0;save();ReleaseCapture();return 0;}
        if(message==WM_KEYDOWN&&keyboard_focus>=2210&&keyboard_focus<=2215&&(wp==VK_LEFT||wp==VK_RIGHT)){
            auto s=fp_slider(keyboard_focus);s.value=std::clamp(s.value+(wp==VK_RIGHT?1:-1),s.lo,s.hi);save();return 0;
        }
    }
    if(!opened&&window==game_window){
        if(message==WM_KEYDOWN&&physical_key==ssc_fp::settings.key&&fp_key_ok(physical_key)&&
           !(GetKeyState(VK_CONTROL)&0x8000)&&!(GetKeyState(VK_SHIFT)&0x8000)&&
           (ssc_fp::enabled||(!ssc_freecam::state.active&&ssc_freecam::state.ready&&ssc_freecam::player_view::allowed()))){
            if(!(lp&(1LL<<30))){ssc_freecam::player_view::toggle();fp_release=physical_key;dirty=true;}
            return 0;
        }
        if(ssc_fp::live&&!ssc_fp::selecting){
            if(message==WM_INPUT){ssc_freecam::raw_motion(lp);return DefWindowProcW(window,message,wp,lp);}
            if(message==WM_SETCURSOR){SetCursor(nullptr);return TRUE;}
            if(message==WM_KEYDOWN&&wp==VK_ESCAPE){ssc_freecam::player_view::end();suppress_escape_up=true;dirty=true;return 0;}
        }
    }
    if(menu_binding_release){
     if(message==WM_CHAR||message==WM_SYSCHAR)return 0;
     if(physical_key==menu_binding_release&&(key_down||key_up)){if(key_up)menu_binding_release=0;return 0;}
    }
    if(menu_binding&&opened&&manager&&settings_page==1&&key_down){
     if(!(lp&(1LL<<30))&&valid_menu_key(physical_key)){menu_hotkey=physical_key;menu_binding=false;menu_binding_release=physical_key;save();}
     return 0;
    }
    const bool menu_key=physical_key==menu_hotkey;
    if(key_down&&menu_key) {
        if(!(lp&(1LL<<30))) {
            if(opened)close_menu(ssc_hud::editing);
            else {
                ssc_freecam::player_view::pause();opened=true;manager=false;dirty=true;hovered=pressed=keyboard_focus=0;controls.clear();
                for(int key=8;key<256;++key)if(GetKeyState(key)&0x8000)
                    CallWindowProcW(previous_proc,window,WM_KEYUP,key,(1LL<<31)|(1LL<<30)|1);
                CallWindowProcW(previous_proc,window,WM_LBUTTONUP,0,0);CallWindowProcW(previous_proc,window,WM_RBUTTONUP,0,0);
                ReleaseCapture();SetCursor(LoadCursor(nullptr,IDC_ARROW));log("Quick menu opened");
            }
        }return 0;
    }
    if(key_up&&menu_key)return 0;
    if(opened&&manager&&(settings_page==24||settings_page==25||settings_page==27)&&slow_binding&&(message==WM_KEYDOWN||message==WM_SYSKEYDOWN)){
        if(wp==VK_ESCAPE){capture_binding=false;photo_binding=false;slow_binding=false;suppress_escape_up=true;dirty=true;}
        else if(ssc_freecam::valid_slow_key(int(wp))&&(capture_binding||int(wp)!=ssc_freecam::capture_key)&&(photo_binding||int(wp)!=ssc_freecam::photo_key)&&((!capture_binding&&!photo_binding)||int(wp)!=ssc_freecam::slow_key)){if(capture_binding)ssc_freecam::capture_key=int(wp);else if(photo_binding)ssc_freecam::photo_key=int(wp);else ssc_freecam::slow_key=int(wp);capture_binding=false;photo_binding=false;ssc_freecam::slow_latched=false;slow_binding=false;save();}
        return 0;
    }
    if(message==WM_CAPTURECHANGED||message==WM_KILLFOCUS||(message==WM_ACTIVATEAPP&&!wp)){if(speed_dragging){speed_dragging=false;save();}slow_binding=false;}
    if(message==WM_KEYDOWN&&wp==VK_ESCAPE&&ssc_freecam::state.active){ssc_freecam::stop();suppress_escape_up=true;dirty=true;return 0;}
    if(message==WM_SYSKEYDOWN&&wp==VK_F4&&ssc_freecam::state.active){ssc_freecam::stop();return CallWindowProcW(previous_proc,window,message,wp,lp);}
    if(ssc_freecam::key(message,wp,opened))return 0;
    if(ssc_freecam::state.active&&!opened){if(message==WM_MOUSEWHEEL){ssc_freecam::wheel(float(GET_WHEEL_DELTA_WPARAM(wp))/WHEEL_DELTA,(GET_KEYSTATE_WPARAM(wp)&MK_SHIFT)!=0);return 0;}if(message==WM_SETCURSOR&&ssc_freecam::mouse_window){SetCursor(nullptr);return TRUE;}if(message==WM_INPUT){ssc_freecam::raw_motion(lp);return DefWindowProcW(window,message,wp,lp);}if(message==WM_CHAR||(message>=WM_MOUSEFIRST&&message<=WM_MOUSELAST))return 0;}

    if(message==WM_KEYUP&&wp==VK_ESCAPE&&suppress_escape_up){suppress_escape_up=false;return 0;}
    if(message==WM_KILLFOCUS||(message==WM_ACTIVATEAPP&&!wp)){
        // Keep the current panel and unfinished text edits across Alt+Tab,
        // but release gestures whose mouse/key-up may go to another app.
        finish_scale();finish_lab_slider();finish_tts_slider();finish_hud_drag();if(picker_drag){picker_drag=0;save();}ReleaseCapture();pressed=hovered=0;
        suppress_escape_up=false;dirty=true;
        return CallWindowProcW(previous_proc,window,message,wp,lp);
    }
    if(opened&&color_popup!=-2){
        if(message==WM_SETCURSOR){SetCursor(LoadCursor(nullptr,IDC_ARROW));return TRUE;}
        if(message==WM_CAPTURECHANGED){picker_drag=0;return 0;}
        if(message==WM_KEYDOWN&&wp==VK_ESCAPE){close_color_picker(true);suppress_escape_up=true;return 0;}
        if(message==WM_KEYDOWN&&wp==VK_RETURN){close_color_picker();return 0;}
        if(message==WM_KEYDOWN&&wp==VK_TAB){picker_editing=false;keyboard_focus=keyboard_focus==557?558:keyboard_focus==558?556:keyboard_focus==556?553:keyboard_focus==553?554:557;if(keyboard_focus==556){picker_editing=true;edit_cursor.begin(picker_hex.size());}dirty=true;return 0;}
        if(picker_editing&&edit_input(picker_hex,message,wp,7,[](unsigned c){return c=='#'||(c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F');},window)){unsigned value;if(ssc_color::parse(picker_hex,value)){picker_value()=value;picker_hsv.set(value);if(color_popup>=-1){ssc_names::gradient=color_popup>=0;if(color_popup<0)ssc_names::rainbow=false;}}return 0;}
        if(message==WM_KEYDOWN&&(keyboard_focus==557||keyboard_focus==558)&&(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_UP||wp==VK_DOWN)){float step=(wp==VK_LEFT||wp==VK_DOWN)?-.01f:.01f;if(keyboard_focus==558)picker_hsv.h=unit(picker_hsv.h+step);else if(wp==VK_UP||wp==VK_DOWN)picker_hsv.v=unit(picker_hsv.v+step);else picker_hsv.s=unit(picker_hsv.s+step);picker_apply();return 0;}
        if(message==WM_KEYDOWN&&wp==VK_SPACE){if(keyboard_focus==553||keyboard_focus==554)activate(keyboard_focus);return 0;}
        if(message==WM_LBUTTONDOWN){int id=hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));pressed=id;keyboard_focus=id;picker_editing=id==556;if(id==557||id==558){picker_drag=id==557?1:2;move_color_picker(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));SetCapture(window);}else if(id==556){edit_cursor.begin(picker_hex.size());place_caret(id,GET_X_LPARAM(lp));}dirty=true;return 0;}
        if(message==WM_MOUSEMOVE){if(picker_drag)move_color_picker(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;}
        if(message==WM_LBUTTONUP){if(picker_drag){move_color_picker(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));picker_drag=0;ReleaseCapture();save();}else{int id=hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));if(id==pressed&&(id==553||id==554))activate(id);}pressed=0;return 0;}
        if((message>=WM_KEYFIRST&&message<=WM_KEYLAST)||(message>=WM_MOUSEFIRST&&message<=WM_MOUSELAST))return 0;
        if(message==WM_INPUT){ssc_freecam::raw_motion(lp);return DefWindowProcW(window,message,wp,lp);}
    }
    if(ssc_hud::editing){
        if(message==WM_SETCURSOR){SetCursor(LoadCursor(nullptr,IDC_ARROW));return TRUE;}
        if(message==WM_KEYDOWN&&wp==VK_ESCAPE){suppress_escape_up=true;close_menu(true);return 0;}
        if(message==WM_KEYDOWN&&wp==VK_TAB&&!(lp&(1LL<<30))){activate((GetKeyState(VK_SHIFT)&0x8000)?144:145);return 0;}
        if(message==WM_KEYDOWN&&wp==VK_HOME){activate(148);return 0;}
        POINT cursor{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        if(message==WM_MOUSEWHEEL)ScreenToClient(window,&cursor);
        float x=float(cursor.x)/std::max(1,ssc_hud::view_w),y=float(cursor.y)/std::max(1,ssc_hud::view_h);
        if(message==WM_LBUTTONDOWN){pressed=hit(cursor.x,cursor.y);if(pressed)return 0;int i=live_hud_hit(x,y);if(i>=0){ssc_hud::selected=i;hud_drag=i;ssc_hud::freeze_bounds=true;auto& a=ssc_hud::items[i];hud_start_x=x;hud_start_y=y;hud_item_x=a.x;hud_item_y=a.y;hud_item_scale=a.scale;live_hud_start_w=a.w;live_hud_start_h=a.h;hud_resize=cursor.x>=(a.x+a.w*a.scale)*ssc_hud::view_w-12&&cursor.y>=(a.y+a.h*a.scale)*ssc_hud::view_h-12;SetCapture(window);char report[192];snprintf(report,sizeof(report),"HUD drag started: item=%s capture=%d view=%dx%d",a.key,GetCapture()==window,ssc_hud::view_w,ssc_hud::view_h);log(report);dirty=true;}else{unsigned visible=0;for(int j=0;j<int(ssc_hud::items.size());++j)if(ssc_hud::visible(j,GetTickCount64()))visible|=1u<<j;char report[192];snprintf(report,sizeof(report),"HUD click missed: x=%.4f y=%.4f view=%dx%d visible=0x%X",x,y,ssc_hud::view_w,ssc_hud::view_h,visible);log(report);}return 0;}
        if(message==WM_MOUSEMOVE){if(hud_drag>=0)live_hud_move(x,y);return 0;}
        if(message==WM_LBUTTONUP){if(hud_drag>=0){live_hud_move(x,y);finish_hud_drag();ReleaseCapture();}else{int id=hit(cursor.x,cursor.y),down=pressed;pressed=0;if(id&&id==down)activate(id);}return 0;}
        if(message==WM_MOUSEWHEEL){live_hud_wheel(GET_WHEEL_DELTA_WPARAM(wp),live_hud_hit(x,y));return 0;}
        if(message==WM_CAPTURECHANGED){if(hud_drag>=0)log("HUD mouse capture lost");finish_hud_drag();return 0;}
        if((message>=WM_KEYFIRST&&message<=WM_KEYLAST)||(message>=WM_MOUSEFIRST&&message<=WM_MOUSELAST))return 0;
        if(message==WM_INPUT){ssc_freecam::raw_motion(lp);return DefWindowProcW(window,message,wp,lp);}
    }
    if(opened&&manager&&settings_page==33&&command_sender_editing){
        if(message==WM_KEYDOWN&&(wp==VK_ESCAPE||wp==VK_RETURN||wp==VK_TAB)){if(wp!=VK_ESCAPE&&ssc_kos::valid_text(command_sender_buffer,32))ssc_commands::sender_name=command_sender_buffer;command_sender_editing=false;save();dirty=true;if(wp==VK_ESCAPE)suppress_escape_up=true;return 0;}
        if(edit_input(command_sender_buffer,message,wp,32,[](unsigned c){return c>=32&&c<127;},window))return 0;
    }
    if(opened&&manager&&settings_page==32&&kos_handle_editing){
        if(message==WM_KEYDOWN&&wp==VK_ESCAPE){kos_handle_editing=false;suppress_escape_up=true;dirty=true;return 0;}
        if(message==WM_KEYDOWN&&wp==VK_RETURN){activate(1606);return 0;}
        if(message==WM_KEYDOWN&&wp==VK_TAB){kos_handle_editing=false;keyboard_focus=1606;dirty=true;return 0;}
        if(edit_input(kos_handle,message,wp,64,[](unsigned c){return c>=32&&c<127;},window))return 0;
    }
    if(opened||visibility>0.f) {
        if(opened&&credits_popup&&message==WM_KEYDOWN&&wp==VK_ESCAPE){credits_popup=false;dirty=true;suppress_escape_up=true;return 0;}
        if(opened&&manager&&settings_page==18&&private_label_editing&&ssc_names::private_visible()){
            if(message==WM_KEYDOWN&&wp==VK_ESCAPE){private_label_editing=false;dirty=true;suppress_escape_up=true;return 0;}
            if(message==WM_KEYDOWN&&(wp==VK_RETURN||wp==VK_TAB)){activate(567);return 0;}
            if(edit_input(private_label_buffer,message,wp,18,[](unsigned c){return c>=32&&c<=126&&c!='=';},window))return 0;
        }
        if(opened&&manager&&settings_page==19&&private_editing){
            if(message==WM_KEYDOWN&&(wp==VK_ESCAPE||wp==VK_RETURN||wp==VK_TAB)){private_editing=false;dirty=true;return 0;}
            if(message==WM_KEYDOWN&&wp=='V'&&(GetKeyState(VK_CONTROL)&0x8000)){
                auto pasted=ssc_auto::read_clipboard(window);ssc_auth::license::trim(pasted);
                if(pasted.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_")==std::string::npos)edit_cursor.insert(private_code,pasted,256);
                ssc_auth::license::wipe(pasted);dirty=true;return 0;
            }
            if(edit_input(private_code,message,wp,256,[](unsigned c){return c>=32&&c<=126;},window))return 0;
        }

        if(opened&&manager&&(settings_page==15||settings_page==16)&&chat_editing){
            if(message==WM_KEYDOWN&&wp==VK_ESCAPE){chat_editing=false;dirty=true;suppress_escape_up=true;return 0;}
            if(message==WM_KEYDOWN&&wp==VK_RETURN){activate(321);return 0;}
            if(edit_input(chat_buffer,message,wp,settings_page==15?ssc_chat::max_custom_send_length:chat_field==1?32:100,[](unsigned c){return c>=32&&c<=126;},window))return 0;
        }
        if(opened&&manager&&settings_page==34){
            if(message==WM_LBUTTONDOWN){int id=hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));if(id==1804||id==1805){keyboard_focus=id;tts_drag=id;move_tts_slider(GET_X_LPARAM(lp));SetCapture(window);return 0;}}
            if(message==WM_MOUSEMOVE&&tts_drag){move_tts_slider(GET_X_LPARAM(lp));return 0;}
            if(message==WM_LBUTTONUP&&tts_drag){move_tts_slider(GET_X_LPARAM(lp));finish_tts_slider();ReleaseCapture();return 0;}
            if(message==WM_CAPTURECHANGED)finish_tts_slider();
            if(message==WM_KEYDOWN&&(keyboard_focus==1804||keyboard_focus==1805)&&(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_UP||wp==VK_DOWN||wp==VK_HOME||wp==VK_END)){int id=keyboard_focus,low=id==1804?0:50,current=id==1804?ssc_chat_tts::volume:ssc_chat_tts::speed_percent;set_tts_percent(id,wp==VK_HOME?low:wp==VK_END?200:current+((wp==VK_RIGHT||wp==VK_UP)?1:-1));save();return 0;}
        }
        if(opened&&manager&&settings_page==24){
            auto move_speed=[&](int x){ssc_freecam::selected_speed()=float(std::lround(30+(ssc_freecam::speed_limit()-30)*std::clamp(((x-panel_x)/draw_scale-560)/460.f,0.f,1.f)));dirty=true;};
            if(message==WM_LBUTTONDOWN&&hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp))==599){keyboard_focus=599;speed_dragging=true;move_speed(GET_X_LPARAM(lp));SetCapture(window);return 0;}
            if(message==WM_MOUSEMOVE&&speed_dragging){move_speed(GET_X_LPARAM(lp));return 0;}
            if(message==WM_LBUTTONUP&&speed_dragging){move_speed(GET_X_LPARAM(lp));speed_dragging=false;save();ReleaseCapture();return 0;}
            if(message==WM_KEYDOWN&&keyboard_focus==599&&(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_UP||wp==VK_DOWN||wp==VK_HOME||wp==VK_END)){
                ssc_freecam::selected_speed()=wp==VK_HOME?30:wp==VK_END?ssc_freecam::speed_limit():std::clamp(ssc_freecam::selected_speed()+((wp==VK_RIGHT||wp==VK_UP)?1.f:-1.f)*ssc_freecam::speed_step(),30.f,ssc_freecam::speed_limit());save();return 0;
            }
        }
        if(opened&&manager&&settings_page==11&&ssc_lab::tab==2&&ssc_lab::picker<0){
            if(message==WM_LBUTTONDOWN){int id=hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));if(id>=250&&id<=252){keyboard_focus=id;lab_drag=id-250;move_lab_slider(GET_X_LPARAM(lp));SetCapture(window);return 0;}}
            if(message==WM_MOUSEMOVE&&lab_drag>=0){move_lab_slider(GET_X_LPARAM(lp));return 0;}
            if(message==WM_LBUTTONUP&&lab_drag>=0){move_lab_slider(GET_X_LPARAM(lp));finish_lab_slider();ReleaseCapture();return 0;}
            if(message==WM_CAPTURECHANGED)finish_lab_slider();
            if(message==WM_KEYDOWN&&keyboard_focus>=250&&keyboard_focus<=252&&(wp==VK_LEFT||wp==VK_RIGHT)){
                int field=keyboard_focus-250;int value=field==0?int(ssc_lab::target.max_health):field==1?int(std::lround(100*ssc_lab::target.shield/ssc_lab::target.max_health)):int(ssc_lab::target.health);
                int lo=field==1?0:1,hi=field==1?200:field==0?1000:int(ssc_lab::target.max_health);
                ssc_lab::editing=field;ssc_lab::edit_buffer=std::to_wstring(std::clamp(value+(wp==VK_RIGHT?1:-1),lo,hi));ssc_lab::commit_edit();dirty=true;return 0;
            }
        }
        if(opened&&manager&&settings_page==11&&ssc_lab::picker>=0){
            if(message==WM_KEYDOWN&&(wp==VK_ESCAPE||wp==VK_RETURN)){ssc_lab::picker=-1;controls.clear();dirty=true;suppress_escape_up=wp==VK_ESCAPE;return 0;}
            if(edit_input(ssc_lab::query,message,wp,48,[](unsigned c){return c>=32&&c<127;},window)){ssc_lab::picker_page=0;return 0;}
            if(message==WM_MOUSEWHEEL){activate(GET_WHEEL_DELTA_WPARAM(wp)>0?210:211);return 0;}
        }
        if(opened&&manager&&settings_page==11&&ssc_lab::editing>=0){
            if(message==WM_KEYDOWN&&wp==VK_ESCAPE){ssc_lab::editing=-1;dirty=true;suppress_escape_up=true;return 0;}
            if(message==WM_KEYDOWN&&(wp==VK_RETURN||wp==VK_TAB)){ssc_lab::commit_edit();dirty=true;return 0;}
            if(edit_input(ssc_lab::edit_buffer,message,wp,7,[](unsigned c){return c>='0'&&c<='9';},window)){ssc_lab::edit_error=false;return 0;}
        }
        if(opened&&manager&&settings_page==1){
            if(message==WM_LBUTTONDOWN&&hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp))==53){keyboard_focus=53;scale_dragging=true;scale_drag_left=panel_x+282*draw_scale;scale_drag_width=650*draw_scale;scale_preview=ui_scale;move_scale(GET_X_LPARAM(lp));SetCapture(window);return 0;}
            if(message==WM_MOUSEMOVE&&scale_dragging){move_scale(GET_X_LPARAM(lp));return 0;}
            if(message==WM_LBUTTONUP&&scale_dragging){move_scale(GET_X_LPARAM(lp));finish_scale();finish_lab_slider();finish_tts_slider();ReleaseCapture();return 0;}
            if(message==WM_CAPTURECHANGED){finish_scale();finish_lab_slider();finish_tts_slider();}
            if(message==WM_KEYDOWN&&keyboard_focus==53&&(wp==VK_LEFT||wp==VK_RIGHT||wp==VK_HOME||wp==VK_END)){ui_scale=wp==VK_HOME?50:wp==VK_END?200:std::clamp(ui_scale+(wp==VK_RIGHT?1:-1),50,200);save();return 0;}
        }
        if(opened&&color_editing&&manager&&settings_page==18){
            if(!ssc_names::private_visible()){color_editing=false;dirty=true;return 0;}
            if(message==WM_KEYDOWN&&wp==VK_ESCAPE){color_editing=false;bot_color_error=false;dirty=true;suppress_escape_up=true;return 0;}
            if(message==WM_KEYDOWN&&wp==VK_RETURN){activate(537);return 0;}
            if(edit_input(color_buffer,message,wp,9,[](unsigned c){return c=='#'||(c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F');},window)){bot_color_error=false;return 0;}
        }
        if(opened&&color_editing&&manager&&settings_page==4){
            if(message==WM_KEYDOWN&&wp==VK_ESCAPE){color_editing=false;dirty=true;return 0;}
            if(message==WM_KEYDOWN&&wp==VK_RETURN){activate(189);return 0;}
            if(edit_input(color_buffer,message,wp,6,[](unsigned c){return (c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F');},window))return 0;
        }
        if(opened&&rpc_editing){
            if(message==WM_KEYDOWN&&wp==VK_ESCAPE){rpc_editing=false;rpc_error=false;dirty=true;suppress_escape_up=true;return 0;}
            if(message==WM_KEYDOWN&&wp==VK_RETURN){activate(121);return 0;}
            if(edit_input(rpc_buffer,message,wp,20,[](unsigned c){return c>='0'&&c<='9';},window)){rpc_error=false;return 0;}
        }
        if(sound_search_editing&&opened&&manager&&settings_page==3){
            if(message==WM_KEYDOWN&&(wp==VK_ESCAPE||wp==VK_RETURN)){sound_search_editing=false;dirty=true;return 0;}
            if(edit_input(sound_query,message,wp,48,[](unsigned c){return c>=32&&c<127;},window)){filter_sounds();return 0;}
        }
        if(message==WM_SETCURSOR){SetCursor(LoadCursor(nullptr,IDC_ARROW));return TRUE;}
        if(message==WM_KEYDOWN&&wp==VK_ESCAPE){finish_hud_drag();ReleaseCapture();suppress_escape_up=true;if(manager&&opened&&(settings_page==8||settings_page==14)){close_menu();}else if(manager&&opened&&settings_page>=0){show_manager(parent_page(settings_page));}else if(manager&&opened)show_quick();else close_menu();return 0;}
        if(opened&&message==WM_KEYDOWN&&wp==VK_TAB&&!(lp&(1LL<<30))) {
            std::vector<int> ids;for(auto& c:controls)if(c.enabled)ids.push_back(c.id);
            auto it=std::find(ids.begin(),ids.end(),keyboard_focus);int n=int(ids.size());
            if(n){int pos=it==ids.end()?-1:int(it-ids.begin());pos=(pos+((GetKeyState(VK_SHIFT)&0x8000)?n-1:1)+n)%n;keyboard_focus=ids[pos];dirty=true;}return 0;
        }
        if(opened&&message==WM_KEYDOWN&&(wp==VK_RETURN||wp==VK_SPACE)&&!(lp&(1LL<<30))){activate(keyboard_focus);return 0;}
        if(manager&&settings_page==6&&visibility>=.85f){
            float mx=(GET_X_LPARAM(lp)-panel_x)/draw_scale,my=(GET_Y_LPARAM(lp)-panel_y)/draw_scale;
            if(message==WM_LBUTTONDOWN){int i=hud_hit(mx,my);if(i>=0){ssc_hud::selected=i;hud_drag=i;auto& item=ssc_hud::items[i];hud_start_x=mx;hud_start_y=my;hud_item_x=item.x;hud_item_y=item.y;hud_item_scale=item.scale;
                hud_resize=mx>=hud_view_x+(item.x+item.w*item.scale)*hud_view_w-12&&my>=hud_view_y+(item.y+item.h*item.scale)*hud_view_h-12;SetCapture(window);dirty=true;return 0;}}
            if(message==WM_MOUSEMOVE&&hud_drag>=0){move_hud(mx,my);return 0;}
            if(message==WM_LBUTTONUP&&hud_drag>=0){move_hud(mx,my);finish_hud_drag();ReleaseCapture();return 0;}
            if(message==WM_MOUSEWHEEL){if(hud_drag>=0)return 0;POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(window,&p);int i=hud_hit((p.x-panel_x)/draw_scale,(p.y-panel_y)/draw_scale);if(i>=0){ssc_hud::selected=i;auto& item=ssc_hud::items[i];item.scale*=std::pow(1.1f,GET_WHEEL_DELTA_WPARAM(wp)/120.f);ssc_hud::constrain(item);save();}return 0;}
        }
        if(message==WM_CAPTURECHANGED)finish_hud_drag();
        if(message==WM_MOUSEMOVE){if(postgame_visible()){postgame_mouse_x=(GET_X_LPARAM(lp)-panel_x)/draw_scale;postgame_mouse_y=(GET_Y_LPARAM(lp)-panel_y)/draw_scale;dirty=true;}if(statistics_graph_visible()){statistics_mouse_x=(GET_X_LPARAM(lp)-panel_x)/draw_scale;statistics_mouse_y=(GET_Y_LPARAM(lp)-panel_y)/draw_scale;dirty=true;}int id=hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));if(hovered!=id){hovered=id;keyboard_focus=0;dirty=true;}}
        if(message==WM_LBUTTONDOWN){
            pressed=hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));dirty=true;
        }else if(message==WM_LBUTTONDBLCLK&&manager&&settings_page==40&&hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp))==1989){
            pressed=1989;dirty=true;
        }
        if(message==WM_LBUTTONUP){int id=hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));int down=pressed;pressed=0;if(id&&id==down){activate(id);place_caret(id,GET_X_LPARAM(lp));}else if(!id){commit_text();}dirty=true;}
        if((message>=WM_KEYFIRST&&message<=WM_KEYLAST)||(message>=WM_MOUSEFIRST&&message<=WM_MOUSELAST))return 0;
        if(message==WM_INPUT){ssc_freecam::raw_motion(lp);return DefWindowProcW(window,message,wp,lp);}
    }
    if(message==WM_NCDESTROY){ssc_sound::stop_preview();opened=false;visibility=0;game_window=nullptr;}
    return CallWindowProcW(previous_proc,window,message,wp,lp);
}

// Bounds-checked reader for the local game's legacy GLF atlas. Pointer fields are ignored.
struct Glyph {float width,height,u0,v0,u1,v1;};
struct LocalFont {
    unsigned revision=0;int w=0,h=0,start=0,end=-1;float cap_height=64,cap_top=24;std::vector<Glyph> glyphs;std::vector<unsigned char> atlas;
    bool load(const std::filesystem::path& path) {
        std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return false;
        auto size=in.tellg();if(size<24||size>16*1024*1024)return false;in.seekg(0);
        uint32_t head[6];in.read(reinterpret_cast<char*>(head),24);
        if(head[1]<16||head[1]>2048||head[2]<16||head[2]>2048||head[3]>head[4]||head[4]>255)return false;
        size_t count=head[4]-head[3]+1,bytes=size_t(head[1])*head[2]*2;
        if(size_t(size)!=24+count*sizeof(Glyph)+bytes)return false;
        std::vector<Glyph> gs(count);std::vector<unsigned char> data(bytes);
        in.read(reinterpret_cast<char*>(gs.data()),gs.size()*sizeof(Glyph));in.read(reinterpret_cast<char*>(data.data()),data.size());if(!in)return false;
        for(auto& g:gs)if(!std::isfinite(g.width)||!std::isfinite(g.height)||!std::isfinite(g.u0)||!std::isfinite(g.v0)||!std::isfinite(g.u1)||!std::isfinite(g.v1)||g.width<-.001f||g.width>1||g.height<=0||g.height>1||g.u0<-.00001f||g.v0<-.00001f||g.u1>1.00001f||g.v1>1.00001f||g.u1+.00001f<g.u0||g.v1+.00001f<g.v0)return false;
        ++revision;w=head[1];h=head[2];start=head[3];end=head[4];glyphs=std::move(gs);atlas=std::move(data);
        if(start<='H'&&end>='H') {
            auto& g=glyphs['H'-start];int top=h,bottom=-1;
            for(int y=std::max(0,int(g.v0*h));y<std::min(h,int(g.v1*h));++y)
                for(int x=std::max(0,int(g.u0*w));x<std::min(w,int(g.u1*w));++x)
                    if(atlas[(y*w+x)*2+1]>128){top=std::min(top,y);bottom=std::max(bottom,y);}
            if(bottom>=top){cap_height=float(bottom-top+1);cap_top=top-g.v0*h;}
        }
        return true;
    }
};
LocalFont local_font,heavy_font;
LocalFont& face(bool heavy) {return heavy&&!heavy_font.atlas.empty()?heavy_font:local_font;}
void rectangle(int x,int y,int w,int h,COLORREF color) {
    RECT r{x,y,x+w,y+h};HBRUSH b=CreateSolidBrush(color);FillRect(canvas,&r,b);DeleteObject(b);
}
void polygon(int x,int y,int w,int h,COLORREF color) {
    POINT p[]={{x+8,y},{x+w-8,y},{x+w,y+8},{x+w,y+h-8},{x+w-8,y+h},{x+8,y+h},{x,y+h-8},{x,y+8}};
    HBRUSH b=CreateSolidBrush(color);auto old=SelectObject(canvas,b);auto pen=SelectObject(canvas,GetStockObject(NULL_PEN));Polygon(canvas,p,8);SelectObject(canvas,old);SelectObject(canvas,pen);DeleteObject(b);
}
void prepare_canvas() {
    canvas_w=auto_guide_visible()||statistics_graph_visible()?1440:1120;canvas_h=statistics_graph_visible()?900:postgame_visible()?820:720;
    int rw=std::max(1,int(std::lround(canvas_w*raster_scale))),rh=std::max(1,int(std::lround(canvas_h*raster_scale)));
    if(canvas&&rw==raster_w&&rh==raster_h)return;
    if(canvas){DeleteDC(canvas);DeleteObject(bitmap);DeleteObject(font);DeleteObject(title_font);canvas=nullptr;}
    raster_w=rw;raster_h=rh;canvas=CreateCompatibleDC(nullptr);
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=raster_w;info.bmiHeader.biHeight=-raster_h;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    bitmap=CreateDIBSection(canvas,&info,DIB_RGB_COLORS,&pixels,nullptr,0);SelectObject(canvas,bitmap);
    font=CreateFontW(-18,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    title_font=CreateFontW(-27,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");SetBkMode(canvas,TRANSPARENT);SetMapMode(canvas,MM_ANISOTROPIC);SetWindowExtEx(canvas,canvas_w,canvas_h,nullptr);SetViewportExtEx(canvas,raster_w,raster_h,nullptr);
    wchar_t exe[32768];if(GetModuleFileNameW(nullptr,exe,32768)) {
        auto dir=std::filesystem::path(exe).parent_path()/L"data/translations";
        if(!local_font.load(dir/L"black128_60.glf")&&local_font.atlas.empty())local_font.load(dir/L"regular128_72.glf");
        heavy_font.load(dir/L"thick128_60.glf");
    }
    log(local_font.atlas.empty()?"Menu font: system fallback":"Menu font: local game atlas");
}
float text_width(const wchar_t* value,int size) {
    auto& f=face(true);float width=0,scale=size/f.cap_height;
    for(auto s=value;*s;++s){if(*s==L' '){width+=size*.4f;continue;}int c=int(*s);
        if(c>=f.start&&c<=f.end&&!f.atlas.empty())width+=std::max(0.f,f.glyphs[c-f.start].width)*f.w*scale;
        else width+=size*.7f;
    }return width;
}
// Native rainbow palette: asymmetric channel ramps and luminance balancing.
// A glyph spans index/length to (index + .75)/length, with edge lifts .2/.1.
std::array<float,3> rainbow_rgb(float phase,float lift){
    float t=unit(std::max(0.f,(phase-std::floor(phase))*255.f-1.f)*1.003937006f/255.f);
    auto ramp=[](float d,bool broad){return d<1.0/6?1.f:std::max(0.f,float(1-(double(d)-1.0/6)*(broad?4:6)));};
    float gd=float(std::abs(1.0/3-t)),bd=float(std::abs(2.0/3-t));
    std::array<float,3> c={unit(ramp(std::min(t,1-t),false)+lift),unit(ramp(std::min(gd,1-gd),t<1.0/3||t>5.0/6)+lift),unit(ramp(std::min(bd,1-bd),t<1.0/6||t>2.0/3)+lift)};
    auto luminance=[&](){return c[0]*.35f+c[1]*.55f+c[2]*.1f;};float l=luminance();
    if(l>=.5f){float factor=.5f/l;for(auto& v:c)v=std::min(1.f,v*factor)*.5f+v*.5f;}
    else {for(auto& v:c)v=std::min(1.f,v+(.5f-l)*.5f);l=luminance();if(l<.5f)for(auto& v:c)v=std::min(1.f,v+(.5f-l)*.5f);}
    return c;
}
// Cache the expensive 4x4 atlas integration; color/rainbow blending stays live.
// Bounded and process-local: no rendered text or masks are persisted.
struct TextGlyphMask {int x,y,w,h;float cursor,width;size_t index;std::vector<float> alpha;};
struct TextMask {std::vector<TextGlyphMask> glyphs;size_t bytes=0;};
struct TextCacheEntry {const LocalFont* font;unsigned revision;int x,y,size,rw,rh;float scale;std::wstring value;TextMask mask;unsigned long long used;};
std::vector<TextCacheEntry> text_cache;
size_t text_cache_bytes=0;
unsigned long long text_cache_clock=0;
constexpr size_t text_cache_limit=8*1024*1024,text_cache_entries=128;
TextMask make_text_mask(const LocalFont& f,int x,int y,const wchar_t* value,int size) {
    TextMask result;float cursor=x*raster_scale,scale=size*raster_scale/f.cap_height;
    auto coverage=[&](float fx,float fy) {
        fx=std::max(0.f,std::min(float(f.w-1),fx));fy=std::max(0.f,std::min(float(f.h-1),fy));
        int ax=std::min(f.w-2,int(fx)),ay=std::min(f.h-2,int(fy));float tx=fx-ax,ty=fy-ay;
        auto a=[&](int xx,int yy){return f.atlas[(yy*f.w+xx)*2+1]/255.f;};
        return (a(ax,ay)*(1-tx)+a(ax+1,ay)*tx)*(1-ty)+(a(ax,ay+1)*(1-tx)+a(ax+1,ay+1)*tx)*ty;
    };
    for(const wchar_t* s=value;*s;++s) {
        if(*s==L' '){cursor+=size*.4f*raster_scale;continue;}
        int c=int(*s);if(c<f.start||c>f.end)c='?';if(c<f.start||c>f.end)continue;
        const auto& g=f.glyphs[c-f.start];float gw=std::max(0.f,g.width)*f.w*scale,gh=g.height*f.h*scale;
        if(gw<=0)continue;
        float top=y*raster_scale-f.cap_top*scale,sx=g.u0*f.w,sy=g.v0*f.h;
        int left=std::max(0,int(std::floor(cursor))),upper=std::max(0,int(std::floor(top)));
        int right=std::min(raster_w,int(std::ceil(cursor+gw))),bottom=std::min(raster_h,int(std::ceil(top+gh)));
        if(right>left&&bottom>upper){
            TextGlyphMask mask{left,upper,right-left,bottom-upper,cursor,gw,size_t(s-value),{}};
            mask.alpha.reserve(size_t(mask.w)*mask.h);
            for(int dy=upper;dy<bottom;++dy)for(int dx=left;dx<right;++dx){
                float a=0;
                for(int oy=0;oy<4;++oy)for(int ox=0;ox<4;++ox){float px=dx+(ox+.5f)/4,py=dy+(oy+.5f)/4;
                    if(px>=cursor&&px<cursor+gw&&py>=top&&py<top+gh)a+=coverage(sx+(px-cursor)/scale-.5f,sy+(py-top)/scale-.5f)/16.f;}
                mask.alpha.push_back(a);
            }
            result.bytes+=mask.alpha.size()*sizeof(float)+sizeof(TextGlyphMask);
            result.glyphs.push_back(std::move(mask));
        }
        cursor+=gw;
    }
    return result;
}
const TextMask& cached_text_mask(const LocalFont& f,int x,int y,const wchar_t* value,int size,TextMask& scratch){
    const auto stamp=++text_cache_clock;
    for(auto& e:text_cache)if(e.font==&f&&e.revision==f.revision&&e.x==x&&e.y==y&&e.size==size&&e.rw==raster_w&&e.rh==raster_h&&e.scale==raster_scale&&e.value==value){e.used=stamp;return e.mask;}
    auto mask=make_text_mask(f,x,y,value,size);
    const size_t bytes=mask.bytes+(wcslen(value)+1)*sizeof(wchar_t)+sizeof(TextCacheEntry);
    if(bytes>text_cache_limit){scratch=std::move(mask);return scratch;}
    while(!text_cache.empty()&&(text_cache.size()>=text_cache_entries||text_cache_bytes+bytes>text_cache_limit)){
        auto oldest=std::min_element(text_cache.begin(),text_cache.end(),[](const auto& a,const auto& b){return a.used<b.used;});
        text_cache_bytes-=oldest->mask.bytes+(oldest->value.size()+1)*sizeof(wchar_t)+sizeof(TextCacheEntry);text_cache.erase(oldest);
    }
    text_cache.push_back({&f,f.revision,x,y,size,raster_w,raster_h,raster_scale,value,std::move(mask),stamp});text_cache_bytes+=bytes;
    return text_cache.back().mask;
}
void text(int x,int y,const wchar_t* value,COLORREF color=ink,bool title=false,int custom_size=0,float rainbow_phase=-1) {
    int size=custom_size?custom_size:title?22:15;auto& f=face(title||custom_size!=0);
    const bool festive_text=ssc_holiday::text_active();
    ssc_holiday::WordWave wave{value,size_t(lstrlenW(value)),ssc_holiday::text_phase()};
    if(f.atlas.empty()){
        SelectObject(canvas,title?title_font:font);SetTextColor(canvas,color);
        if(festive_text)ssc_holiday::text_out(canvas,x,y,wave);
        else TextOutW(canvas,x,y,value,int(wave.count));
        return;
    }
    GdiFlush();TextMask scratch;const auto& mask=cached_text_mask(f,x,y,value,size,scratch);auto dest=static_cast<unsigned char*>(pixels);
    const unsigned char rgb[]={GetBValue(color),GetGValue(color),GetRValue(color)};
    const float n=float(wave.count);
    for(const auto& g:mask.glyphs){
        std::array<float,3> left{},right{};
        if(festive_text){left=wave.sample(g.index,0);right=wave.sample(g.index,.75f);}
        else if(rainbow_phase>=0){left=!cosmetics_popup&&(settings_page==4||settings_page==31)&&ssc_names::gradient?ssc_names::gradient_rgb(float(g.index)/n+rainbow_phase):rainbow_rgb(float(g.index)/n+rainbow_phase,.2f);right=!cosmetics_popup&&(settings_page==4||settings_page==31)&&ssc_names::gradient?ssc_names::gradient_rgb((float(g.index)+.75f)/n+rainbow_phase):rainbow_rgb((float(g.index)+.75f)/n+rainbow_phase,.1f);if(!cosmetics_popup&&(settings_page==4||settings_page==31)){const float factor=ssc_names::local_brightness();for(auto& c:left)c*=factor;for(auto& c:right)c*=factor;}}
        size_t i=0;
        for(int dy=g.y;dy<g.y+g.h;++dy)for(int dx=g.x;dx<g.x+g.w;++dx){
            const float a=g.alpha[i++];auto pixel=dest+(dy*raster_w+dx)*4;
            for(int k=0;k<3;++k){float channel=rgb[k];if(festive_text||rainbow_phase>=0){float t=unit((dx+.5f-g.cursor)/g.width);channel=255*(left[2-k]*(1-t)+right[2-k]*t);}pixel[k]=static_cast<unsigned char>(pixel[k]*(1-a)+channel*a);}
            pixel[3]=255;
        }
    }
}

void button(int id,int x,int y,int w,int h,const wchar_t* label,bool selected=false,bool enabled=true,bool centered=false,bool grayscale=false) {
    controls.push_back({id,x,y,w,h,enabled});bool focus=enabled&&(hovered==id||keyboard_focus==id);
    COLORREF base=selected?RGB(27,106,196):RGB(33,57,88);
    if(focus)base=RGB(46,121,193);
    if(enabled&&pressed==id)base=RGB(26,81,133);
    if(!enabled)base=RGB(22,35,51);
    COLORREF edge=focus?cyan:RGB(63,91,132);
    if(ssc_holiday::decorated()&&enabled){
        if(selected){base=RGB(12,112,80);edge=RGB(86,222,150);}
        if(focus){base=RGB(147,44,63);edge=RGB(255,196,123);}
        if(pressed==id)base=RGB(109,32,45);
    }
    if(grayscale){
        base=selected?RGB(65,69,76):RGB(43,46,51);
        if(focus)base=RGB(74,78,85);
        if(enabled&&pressed==id)base=RGB(55,59,66);
        edge=focus?RGB(174,178,185):RGB(78,82,89);
    }
    polygon(x,y,w,h,base);rectangle(x+8,y+1,w-16,1,edge);
    if(focus)rectangle(x+8,y+h-2,w-16,2,edge);
    int size=15;while(size>11&&text_width(label,size)>w-28)--size;
    text(centered?x+(w-text_width(label,size))/2:x+14,y+(h-size)/2,label,enabled?ink:muted,false,size);
}
void editbox(int id,int x,int y,int w,int h,const std::wstring& value,bool active,const wchar_t* placeholder=L""){
 button(id,x,y,w,h,L"",active);constexpr int size=15;size_t first=0;
 if(active){edit_cursor.clamp(value);first=std::min(edit_cursor.view,edit_cursor.pos);while(first<edit_cursor.pos&&text_width(value.substr(first,edit_cursor.pos-first).c_str(),size)>w-32)++first;edit_cursor.view=first;}
 size_t last=first;while(last<value.size()&&text_width(value.substr(first,last-first+1).c_str(),size)<=w-32)++last;
 if(active&&edit_cursor.selected()){size_t lo=std::max(first,std::min(edit_cursor.pos,edit_cursor.anchor)),hi=std::min(last,std::max(edit_cursor.pos,edit_cursor.anchor));if(hi>lo){int left=int(text_width(value.substr(first,lo-first).c_str(),size)),right=int(text_width(value.substr(first,hi-first).c_str(),size));rectangle(x+14+left,y+6,right-left,h-12,RGB(30,108,178));}}
 auto shown=value.substr(first,last-first);text(x+14,y+(h-size)/2,value.empty()&&!active?placeholder:shown.c_str(),value.empty()&&!active?muted:ink,false,size);
 if(active&&(GetTickCount64()/500)%2==0){int offset=int(text_width(value.substr(first,edit_cursor.pos-first).c_str(),size));rectangle(x+14+offset,y+7,2,h-14,cyan);}
 edit_visuals.push_back({value,id,x,y,w,size,first});
}
void place_caret(int id,int screen_x){auto it=std::find_if(edit_visuals.begin(),edit_visuals.end(),[&](const EditVisual& v){return v.id==id;});if(it==edit_visuals.end())return;float x=(screen_x-panel_x)/draw_scale-it->x-14;size_t at=it->first;while(at<it->value.size()){float left=text_width(it->value.substr(it->first,at-it->first).c_str(),it->size),right=text_width(it->value.substr(it->first,at-it->first+1).c_str(),it->size);if(x<(left+right)/2)break;++at;}edit_cursor.pos=edit_cursor.anchor=at;dirty=true;}
std::vector<std::wstring> wrap_label(const std::wstring& value,int width,int size){std::vector<std::wstring> lines;size_t start=0;while(start<value.size()){size_t end=start,space=std::wstring::npos;while(end<value.size()&&text_width(value.substr(start,end-start+1).c_str(),size)<=width){if(value[end]==L' ')space=end;++end;}if(end==start)++end;if(end<value.size()&&space!=std::wstring::npos&&space>start)end=space;lines.push_back(value.substr(start,end-start));start=end;while(start<value.size()&&value[start]==L' ')++start;}return lines;}
void toggle(int id,int x,int y,bool enabled) {if(!module_ready(id)){button(id,x,y,94,36,L"PAUSED",false,false);return;}button(id,x,y,94,36,enabled?L"ON":L"OFF",enabled);rectangle(x+70,y+10,10,16,enabled?RGB(99,239,173):muted);}
void finish_canvas() {
    GdiFlush();auto b=static_cast<unsigned char*>(pixels);
    int pw=int(std::lround(panel_w*raster_scale)),ph=int(std::lround(panel_h*raster_scale));
    for(int y=0;y<ph;++y)for(int x=0;x<pw;++x)b[(y*raster_w+x)*4+3]=255;
    int corner=int(std::lround(10*raster_scale));
    for(int y=0;y<corner;++y)for(int x=0;x<corner-y;++x){b[(y*raster_w+x)*4+3]=0;b[(y*raster_w+pw-1-x)*4+3]=0;b[((ph-1-y)*raster_w+x)*4+3]=0;b[((ph-1-y)*raster_w+pw-1-x)*4+3]=0;}

}

void preview_pixels(int x,int y,int size,const unsigned char* source,int width,int height,int sx=0,int sy=0,int sw=0,int sh=0){
 if(!source||width<=0||height<=0){return;}
 if(!sw){sw=width;}if(!sh){sh=height;}GdiFlush();auto dest=static_cast<unsigned char*>(pixels);
 int left=int(x*raster_scale),top=int(y*raster_scale),extent=std::max(1,int(size*raster_scale));for(int dy=0;dy<extent;++dy)for(int dx=0;dx<extent;++dx){int px=left+dx,py=top+dy;if(px<0||py<0||px>=raster_w||py>=raster_h)continue;int tx=sx+dx*sw/extent,ty=sy+dy*sh/extent;if(tx<0||ty<0||tx>=width||ty>=height)continue;auto src=source+(ty*width+tx)*4;auto dst=dest+(py*raster_w+px)*4;float a=src[3]/255.f;for(int k=0;k<3;++k)dst[k]=static_cast<unsigned char>(dst[k]*(1-a)+src[2-k]*a);dst[3]=255;}
}
struct ReportAtlasCache {GLuint cached=0;HGLRC context=nullptr;int width=0,height=0,cols=0,rows=0,tile=0;std::vector<unsigned char> atlas;};
bool preview_native_tile(uintptr_t record,int index,int x,int y,int size,ReportAtlasCache& cache){
 auto& cached=cache.cached;auto& width=cache.width;auto& height=cache.height;auto& cols=cache.cols;auto& rows=cache.rows;auto& tile=cache.tile;auto& atlas=cache.atlas;
 if(cache.context!=wglGetCurrentContext()){cache={};cache.context=wglGetCurrentContext();}
 if(wglGetCurrentContext()){GLuint id=0;int w=0,h=0,c=0,r=0,t=0;using ssc_names::read;if(record&&read(record+0x20,id)&&read(record+0x24,w)&&read(record+0x28,h)&&read(record+0x2c,c)&&read(record+0x30,r)&&read(record+0x34,t)&&w>0&&h>0&&w<=4096&&h<=4096&&c>0&&r>0&&t>0&&c*t<=w&&r*t<=h&&glIsTexture(id)&&id!=cached){GLint bound=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&bound);atlas.resize(size_t(w)*h*4);glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);using Bind=void(APIENTRY*)(GLenum,GLuint);auto bind=reinterpret_cast<Bind>(wglGetProcAddress("glBindBuffer"));GLint pack=0;if(bind){glGetIntegerv(0x88ed,&pack);bind(0x88eb,0);}glBindTexture(GL_TEXTURE_2D,id);glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,atlas.data());glBindTexture(GL_TEXTURE_2D,bound);if(bind)bind(0x88eb,pack);glPopClientAttrib();cached=id;width=w;height=h;cols=c;rows=r;tile=t;}}
 if(index>=0&&!atlas.empty()&&index<cols*rows){preview_pixels(x,y,size,atlas.data(),width,height,index%cols*tile,index/cols*tile,tile,tile);return true;}return false;
}
bool preview_stock_tile(int index,int x,int y,int size){static ReportAtlasCache cache;return preview_native_tile(ssc_chat::attached?ssc_chat::stock_atlas():0,index,x,y,size,cache);}
bool preview_skill_tile(int index,int x,int y,int size){
 static ReportAtlasCache cache;
 // Use the same validated native skill atlas as recorded build images.
 const auto record=ssc_advisor::attached?ssc_advisor::game+0xe383f0:0;
 return preview_native_tile(record,index,x,y,size,cache);
}

void preview_icon(int slot,int x,int y,int size){
 const auto& config=ssc_chat::slots[slot];if(config.custom&&!ssc_wheel_images::images[slot].empty()){preview_pixels(x,y,size,ssc_wheel_images::images[slot].data(),64,64);return;}
 if(preview_stock_tile(0x200+config.icon,x,y,size))return;
 const wchar_t* symbols[]={L">>",L"!",L"YES",L"NO",L"WP",L"THX",L"HI",L"GLHF",L"GG"};text(x,y+size/3,symbols[config.icon],cyan,false,12);
}

void wheel_preview(){
 const float cx=479,cy=375,radius=158;auto visible=ssc_chat::visible_order(wheel_round_ended);
 for(int position=0;position<8;++position){int i=visible[position];double angle=ssc_chat::preview_angle(position);float x=cx+float(std::cos(angle))*radius,y=cy+float(std::sin(angle))*radius;
  POINT points[4]={{LONG(cx+std::cos(angle-.30)*93),LONG(cy+std::sin(angle-.30)*93)},{LONG(cx+std::cos(angle-.30)*192),LONG(cy+std::sin(angle-.30)*192)},{LONG(cx+std::cos(angle+.30)*192),LONG(cy+std::sin(angle+.30)*192)},{LONG(cx+std::cos(angle+.30)*93),LONG(cy+std::sin(angle+.30)*93)}};
  auto brush=CreateSolidBrush(i==ssc_chat::selected?RGB(27,106,196):RGB(24,47,75));auto old=SelectObject(canvas,brush);auto pen=SelectObject(canvas,GetStockObject(NULL_PEN));Polygon(canvas,points,4);SelectObject(canvas,pen);SelectObject(canvas,old);DeleteObject(brush);
  WheelHit shape{};shape.id=310+i;int left=points[0].x,right=left,top=points[0].y,bottom=top;for(int j=0;j<4;++j){shape.points[j]=points[j];left=std::min(left,int(points[j].x));right=std::max(right,int(points[j].x));top=std::min(top,int(points[j].y));bottom=std::max(bottom,int(points[j].y));}wheel_hits.push_back(shape);controls.push_back({310+i,left,top,right-left+1,bottom-top+1,true});preview_icon(ssc_chat::order[i],int(x)-22,int(y)-22,44);
 }
 auto& selected=ssc_chat::slots[ssc_chat::order[ssc_chat::selected]];auto value=chat_editing&&!chat_new&&chat_variant==0?chat_buffer:selected.text;auto label=value.empty()?std::wstring(ssc_chat::names[ssc_chat::order[ssc_chat::selected]]):ssc_chat::widen(value);auto lines=wrap_label(label,166,13);int size=lines.size()>6?11:13;if(size==11)lines=wrap_label(label,166,size);int top=int(cy)-int(lines.size())*(size+3)/2;for(size_t row=0;row<lines.size();++row)text(int(cx)-text_width(lines[row].c_str(),size)/2,top+int(row)*(size+3),lines[row].c_str(),ink,false,size);button(462,329,574,300,32,wheel_round_ended?L"ROUND ENDED":L"DURING ROUND");
}

std::wstring statistics_whole(double value){wchar_t buffer[64];swprintf(buffer,64,L"%.0f",value);return buffer;}
std::wstring statistics_clock(double ms){auto signed_seconds=int64_t(std::ceil(ms/1000));auto seconds=uint64_t(std::abs(signed_seconds));wchar_t buffer[64];swprintf(buffer,64,L"%ls%llu:%02llu",signed_seconds<0?L"-":L"",seconds/60,seconds%60);return buffer;}


void paint_statistics_comparison(std::shared_ptr<const ssc_stats::Report> report){
 ssc_stats::request_comparison(report,statistics_class,statistics_metric);auto result=std::atomic_load(&ssc_stats::comparison_result);
 if(!result||result->report!=report||result->filter!=statistics_class||result->metric!=statistics_metric){text(112,340,L"Preparing full-run comparison...",muted,false,16);return;}
 const auto& chart=result->chart;if(!chart.eligible){text(112,340,L"No complete three-round runs for this class.",muted,false,16);return;}
 constexpr int left=112,top=306,width=1280,height=448,bottom=top+height;const double column=double(width)/3;
 double maximum=1;for(const auto& r:chart.rounds)for(const auto& trace:r.traces)for(auto p:trace)if(std::isfinite(p.second))maximum=std::max(maximum,p.second);
 for(const auto& r:chart.rounds)for(const auto& p:r.points){if(p.median)maximum=std::max(maximum,*p.median);if(p.mean)maximum=std::max(maximum,*p.mean);}
 double step=ssc_stats::axis_step(maximum,statistics_intervals);maximum=std::ceil(maximum/step)*step;rectangle(left,top,width,height,RGB(16,37,62));
 auto line=[&](int x,int y,int x2,int y2,COLORREF color,int weight=1){auto pen=CreatePen(PS_SOLID,weight,color);auto old=SelectObject(canvas,pen);MoveToEx(canvas,x,y,nullptr);LineTo(canvas,x2,y2);SelectObject(canvas,old);DeleteObject(pen);};
 for(double v=0;v<=maximum+.01;v+=step){int y=bottom-int(height*v/maximum);line(left,y,left+width,y,RGB(41,64,88));text(24,y-6,statistics_whole(v).c_str(),muted,false,11);}
 auto info=std::to_wstring(chart.eligible)+L" full runs   /   "+std::to_wstring(chart.excluded)+L" excluded";text(820,120,info.c_str(),muted,false,11);
 text(500,120,L"RUNS",RGB(86,115,151),false,12);text(578,120,L"MEDIAN",cyan,false,12);text(688,120,L"MEAN",RGB(240,207,123),false,12);
 std::wstring detail;
 for(size_t rn=0;rn<3;++rn){const auto& r=chart.rounds[rn];int x0=left+int(column*rn);line(x0,top,x0,bottom,RGB(41,64,88));text(x0+10,top-30,(L"ROUND "+std::to_wstring(rn+1)).c_str(),ink,false,14);
  auto X=[&](double ms){return x0+int(column*std::clamp(ms/r.end,0.0,1.0));};auto Y=[&](double v){return bottom-int(height*v/maximum);};
  auto pen=CreatePen(PS_SOLID,1,RGB(57,82,113));auto old=SelectObject(canvas,pen);
  for(const auto& trace:r.traces){bool previous=false;for(auto p:trace){if(!std::isfinite(p.second)){previous=false;continue;}int x=X(p.first),y=Y(p.second);if(previous)LineTo(canvas,x,y);else MoveToEx(canvas,x,y,nullptr);previous=true;}}
  SelectObject(canvas,old);DeleteObject(pen);
  for(int kind=0;kind<2;++kind){pen=CreatePen(PS_SOLID,kind?1:3,kind?RGB(240,207,123):cyan);old=SelectObject(canvas,pen);bool previous=false;for(const auto& p:r.points){auto value=kind?p.mean:p.median;if(!value){previous=false;continue;}int x=X(p.ms),y=Y(*value);if(previous)LineTo(canvas,x,y);else MoveToEx(canvas,x,y,nullptr);previous=true;}SelectObject(canvas,old);DeleteObject(pen);}
  text(x0+5,bottom+14,statistics_clock(r.axis.label(0)).c_str(),muted,false,11);auto end=statistics_clock(r.axis.label(r.end));text(x0+int(column)-8-text_width(end.c_str(),11),bottom+14,end.c_str(),muted,false,11);
  if(!r.axis.countdown())text(x0+10,bottom+38,L"Elapsed (mixed or unavailable clocks)",muted,false,10);
  if(statistics_mouse_x>=x0&&statistics_mouse_x<x0+column&&statistics_mouse_y>=top&&statistics_mouse_y<=bottom){const auto& p=r.points[size_t(std::clamp(int(std::lround((statistics_mouse_x-x0)*64/column)),0,64))];if(p.median&&p.mean)detail=L"R"+std::to_wstring(rn+1)+L"  "+statistics_clock(r.axis.label(p.ms))+L"   Median "+statistics_whole(*p.median)+L"   Mean "+statistics_whole(*p.mean)+L"   n="+std::to_wstring(p.count);}
 }
 text(112,810,detail.empty()?L"Local recordings only. API peer references are in Match Summary.":detail.c_str(),cyan,false,13);
}

void paint_statistics_graph(){
    text(32,111,L"RUN GRAPHS",ink,true);
    button(609,1140,108,268,38,L"< STATISTICS");
    auto report=ssc_stats::snapshot();auto runs=ssc_stats::runs(*report,statistics_class);
    button(602,32,162,270,38,ssc_chat::widen(ssc_stats::classes[size_t(statistics_class)]).c_str());
    button(601,1248,162,160,38,L"REFRESH",false,!ssc_stats::reader().busy.load());
    if(runs.empty()){text(40,280,report->error.empty()?L"No recorded runs for this class.":ssc_chat::widen(report->error).c_str(),muted);return;}
    statistics_round=std::clamp(statistics_round,0,int(runs.size())-1);const auto& run=runs[size_t(statistics_round)];
    auto label=L"Run "+std::to_wstring(statistics_round+1)+L" / "+std::to_wstring(runs.size())+(statistics_round==0?L" (latest) - ":L" - ")+ssc_stats::local_date(run.started_utc_ms);
    button(603,318,162,46,38,L"<",false,!statistics_all_runs&&statistics_round>0);
    button(610,374,162,790,38,statistics_all_runs?L"ALL ELIGIBLE FULL RUNS":label.c_str(),false,!statistics_all_runs);
    button(604,1174,162,46,38,L">",false,!statistics_all_runs&&statistics_round+1<int(runs.size()));
    const wchar_t* labels[]={L"LEVEL",L"XP",L"CASH"};for(int i=0;i<3;++i)button(605+i,32+i*150,216,138,38,labels[i],statistics_metric==i);
    button(611,1150,216,258,38,statistics_intervals==4?L"GRID: LIGHT":statistics_intervals==8?L"GRID: DETAILED":L"GRID: STANDARD");
    button(612,500,216,300,38,statistics_all_runs?L"ALL FULL RUNS":L"SINGLE RUN",statistics_all_runs);
    if(statistics_all_runs){paint_statistics_comparison(report);return;}
    int rounds=3;double maximum=1;std::array<ssc_stats::RoundAxis,9> axes{};bool available=false,unknown_time=false;
    for(auto index:run.rounds){const auto& r=report->rounds[index];rounds=std::max(rounds,r.number);if(r.number>=1&&r.number<=8)axes[size_t(r.number)].include(r);for(const auto& p:r.points){if(p.values[size_t(statistics_metric)]){maximum=std::max(maximum,*p.values[size_t(statistics_metric)]);available=true;}if(!p.round_time)unknown_time=true;}}
    // A malformed local recording must never produce thousands of paint calls.
    if(rounds>8){text(40,290,L"This recording has an unsupported round number.",muted);return;}
    double step=ssc_stats::axis_step(maximum,statistics_intervals);maximum=std::ceil(maximum/step)*step;
    constexpr int left=112,top=306,width=1280,height=448,bottom=top+height;
    rectangle(left,top,width,height,RGB(16,37,62));
    auto grid=CreatePen(PS_SOLID,1,RGB(41,64,88));auto old=SelectObject(canvas,grid);
    for(double v=0;v<=maximum+.01;v+=step){int y=bottom-int(height*v/maximum);MoveToEx(canvas,left,y,nullptr);LineTo(canvas,left+width,y);text(24,y-6,statistics_whole(v).c_str(),muted,false,11);}
    const double column=double(width)/rounds;
    for(int r=0;r<rounds;++r){int x=left+int(column*r);MoveToEx(canvas,x,top,nullptr);LineTo(canvas,x,bottom);text(x+10,top-30,(L"ROUND "+std::to_wstring(r+1)).c_str(),ink,false,14);
        const auto& axis=axes[size_t(r+1)];if(axis.end>0){text(x+5,bottom+14,statistics_clock(axis.label(0)).c_str(),muted,false,11);text(x+int(column/2)-25,bottom+14,statistics_clock(axis.label(axis.end/2)).c_str(),muted,false,11);auto end_label=statistics_clock(axis.label(axis.end));text(int(x+column-8-text_width(end_label.c_str(),11)),bottom+14,end_label.c_str(),muted,false,11);if(!axis.countdown())text(x+10,bottom+38,L"Elapsed (older recording)",muted,false,10);}
    }
    SelectObject(canvas,old);DeleteObject(grid);
    const ssc_stats::Point* nearest=nullptr;int nearest_round=0,nearest_x=0,nearest_y=0;double nearest_distance=1e99;
    int hovered_round=statistics_mouse_x>=left&&statistics_mouse_x<left+width&&statistics_mouse_y>=top&&statistics_mouse_y<=bottom?int((statistics_mouse_x-left)/column)+1:0;
    auto pen=CreatePen(PS_SOLID,2,cyan);old=SelectObject(canvas,pen);
    for(auto index:run.rounds){const auto& r=report->rounds[index];bool previous=false,plotted=false;
        if(r.number<1||r.number>rounds)continue;
        for(const auto& p:r.points){auto value=p.values[size_t(statistics_metric)];if(!value||!p.round_time){previous=false;continue;}
            int x=left+int(column*(r.number-1)+column*std::clamp(*p.round_time/std::max(1.0,axes[size_t(r.number)].end),0.0,1.0)),y=bottom-int(height*(*value)/maximum);
            if(previous&&!p.gap&&!p.breaks[size_t(statistics_metric)]&&!r.rollback)LineTo(canvas,x,y);else MoveToEx(canvas,x,y,nullptr);
            rectangle(x-1,y-1,3,3,cyan);previous=plotted=true;
            double distance=std::abs(x-statistics_mouse_x);if(hovered_round==r.number&&distance<nearest_distance){nearest=&p;nearest_distance=distance;nearest_round=r.number;nearest_x=x;nearest_y=y;}
        }
        if(!plotted)text(left+int(column*(r.number-1))+12,top+height/2,available?L"Round time unavailable":L"No recorded values",muted,false,11);
    }
    SelectObject(canvas,old);DeleteObject(pen);
    if(nearest){rectangle(nearest_x-4,nearest_y-4,8,8,ink);auto value=L"Round "+std::to_wstring(nearest_round)+L"  "+statistics_clock(axes[size_t(nearest_round)].label(*nearest->round_time))+L"  |  "+labels[statistics_metric]+L": "+statistics_whole(*nearest->values[size_t(statistics_metric)]);text(112,810,value.c_str(),cyan,false,16);}
    else if(unknown_time)text(112,810,L"Some older or partial recordings lack a round clock.",muted,false,12);
    else if(!available)text(112,810,L"This metric was not available in this recording.",muted,false,12);
}
int option_list(int count,int visible,int controls_y=108,int scroll_y=166,int scroll_h=450){int limit=std::max(0,count-visible);option_limits[settings_page]=limit;int& start=option_scroll[settings_page];start=std::clamp(start,0,limit);if(limit){button(1290,958,controls_y,54,38,L"^",false,start>0);button(1291,1026,controls_y,54,38,L"v",false,start<limit);rectangle(1094,scroll_y,4,scroll_h,RGB(18,41,72));rectangle(1094,scroll_y+scroll_h*start/count,4,std::max(16,scroll_h*visible/count),cyan);}return start;}
#include "postgame_menu.h"
constexpr int manager_footer_top=669;
void paint_manager_navigation(bool show_private_module){
    constexpr int top=108,row_height=44;
    constexpr int regular_pitch=54,expanded_pitch=50;
    static_assert(top+10*expanded_pitch+row_height<manager_footer_top);
    const int pitch=show_private_module?expanded_pitch:regular_pitch;
    int y=top;
    const auto tab=[&](int id,const wchar_t* label,bool selected){
        button(id,24,y,192,row_height,label,selected);
        y+=pitch;
    };
    tab(10,L"MODULES",settings_page==-1||settings_page==45||(settings_page>=3&&settings_page<=6));
    tab(11,L"INTERFACE",settings_page==1);
    tab(997,L"MATCH SUMMARY",settings_page==28);
    tab(13,L"MISC",settings_page==9||settings_page==44);
    tab(12,L"ABOUT",settings_page==2);
    tab(14,L"WEAPON LAB",settings_page==11);
    tab(15,L"RECORDING",settings_page==12);
    tab(16,L"CREDITS",settings_page==13);
    tab(1981,L"ACHIEVEMENTS",settings_page==40||settings_page==41);
    tab(520,L"PRIVATE ACCESS",settings_page==19);
    if(show_private_module)tab(510,ssc_chat::widen(private_label).c_str(),settings_page==18);
    rectangle(238,108,1,584,RGB(38,65,101));
}

void holiday_header() {
    // Draw into the cached menu texture. No per-frame GDI allocations.
    rectangle(4,4,panel_w-8,78,RGB(13,54,55));
    rectangle(4,82,panel_w/2-4,2,RGB(245,74,83));
    rectangle(panel_w/2,82,panel_w/2-4,2,RGB(62,214,137));
    const int left=334,right=panel_w-92;
    const int arcs=right-left>500?3:1;
    const int count=arcs*6;
    auto y=[&](float t){
        const float f=t*arcs-std::floor(t*arcs);
        return 9+int(100*f*(1-f));
    };
    auto wire=CreatePen(PS_SOLID,2,RGB(117,154,131));
    auto pen=SelectObject(canvas,wire);
    MoveToEx(canvas,left,9,nullptr);
    for(int i=1;i<=72;++i)LineTo(canvas,left+(right-left)*i/72,y(i/72.f));
    SelectObject(canvas,GetStockObject(NULL_PEN));
    const auto prior=SelectObject(canvas,GetStockObject(DC_BRUSH));
    const COLORREF lights[]={RGB(255,67,79),RGB(255,211,100),RGB(54,238,142)};
    const COLORREF halos[]={RGB(77,57,60),RGB(73,88,65),RGB(20,100,78)};
    for(int i=0;i<count;++i){
        const float t=(i+.5f)/count;
        const int px=left+int(t*(right-left)),py=y(t)+11;
        SetDCBrushColor(canvas,halos[i%3]);Ellipse(canvas,px-9,py-10,px+9,py+11);
        SetDCBrushColor(canvas,RGB(187,157,102));Rectangle(canvas,px-3,py-11,px+3,py-5);
        SetDCBrushColor(canvas,lights[i%3]);Ellipse(canvas,px-5,py-7,px+5,py+7);
        SetDCBrushColor(canvas,RGB(255,249,210));Ellipse(canvas,px-3,py-5,px,py);
    }
    SelectObject(canvas,prior);SelectObject(canvas,pen);DeleteObject(wire);
}

void paint_panel() {
    prepare_canvas();if(!pixels)return;controls.clear();wheel_hits.clear();
    if(postgame_visible()){paint_postgame();return;}
    edit_visuals.clear();
    panel_w=cosmetics_popup?960:statistics_graph_visible()?1440:manager?1120:640;panel_h=cosmetics_popup?600:statistics_graph_visible()?900:postgame_visible()?820:manager?720:update_popup?310:quick_height();
    std::memset(pixels,0,raster_w*raster_h*4);
    rectangle(0,0,panel_w,panel_h,RGB(8,21,41));rectangle(4,4,panel_w-8,78,RGB(18,41,72));
    rectangle(4,82,panel_w-8,2,RGB(48,135,208));
    if(ssc_holiday::decorated())holiday_header();
    text(26,24,L"SSC MOD MENU",ssc_holiday::decorated()?RGB(255,238,193):ink,true);text(26,58,cosmetics_popup?L"COSMETICS UPDATE":update_popup?L"UPDATE AVAILABLE":manager?L"MODULE SETTINGS":L"QUICK MENU",muted);
    if(!(manager&&(settings_page==8||settings_page==14)))button(1,panel_w-60,23,36,36,L"X");
    if(cosmetics_popup){
        const auto& access=ssc_cosmetic_access::current;
        const auto lines=ssc_cosmetic_access::notice(access,access.dlcs.size()==2&&access.active_pass);
        int y=116;
        for(const auto& line:lines)for(const auto& row:wrap_label(line,900,14)){
            const auto at=row.find(L"Acid Pass");
            if(at==std::wstring::npos)text(26,y,row.c_str(),ink,false,14);
            else{
                const auto before=row.substr(0,at),after=row.substr(at+9);
                const int x=26+int(text_width(before.c_str(),14));
                text(26,y,before.c_str(),ink,false,14);
                text(x,y,L"Acid Pass",ink,false,14,float(GetTickCount64()%6000)/6000.f);
                text(x+int(text_width(L"Acid Pass",14)),y,after.c_str(),ink,false,14);
            }
            y+=28;
        }
        button(1,26,538,908,40,L"GOT IT",true,true,true);
    }else if(update_popup){
        text(26,116,L"MOD UPDATE AVAILABLE",cyan);
        text(26,156,ssc_update::message.c_str(),ink,false,14);
        button(161,26,199,280,40,ssc_update::action_label(),true,ssc_update::available());
        button(1,326,199,284,40,L"LATER");
        button(283,26,255,584,34,L"DON'T SHOW AGAIN FOR THIS UPDATE");
    }else if(!native_supported){
        text(26,116,L"GAME UPDATE DETECTED",cyan);
        text(26,156,L"Modules are paused until a compatible mod update.",muted,false,14);
        text(26,209,ssc_update::message.c_str(),ink,false,14);
        button(160,26,270,250,42,L"CHECK FOR UPDATES",false,!ssc_update::process);
        button(161,294,270,310,42,ssc_update::action_label(),true,ssc_update::available());
    } else if(statistics_graph_visible()){
        paint_statistics_graph();
    } else if(manager&&settings_page==8){
        text(50,125,L"WELCOME TO SSC MOD MENU",ink,true);
        text(50,200,L"Press RIGHT SHIFT to open the mod menu.");
        text(50,244,L"Toggle modules there, or open Settings to customize them.",muted);
        text(50,328,L"The mod is installed in your Steam game folder.");
        text(50,372,L"Launch Skillshot City through Steam as usual.",muted);
        text(50,416,L"You do not need to run the installer again.",muted);
        text(50,512,L"Reopen this guide from Interface > Welcome guide.",muted);
        button(171,410,610,300,48,L"GOT IT",true,true,true);
    } else if(manager&&settings_page==14){
        text(50,111,L"WHAT'S NEW",ink,true);
        auto bullet=[&](int y,const wchar_t* label){rectangle(54,y+7,5,5,cyan);text(72,y,label,ink,false,15);};
        text(50,153,ssc_version::label,cyan);
        bullet(201,L"Anonymous-mode safeguards for shared colors and messages");
        bullet(247,L"Match Summary API toggle and early rating capture fixes");
        bullet(293,L"Shotgun pellet-hit estimates in Weapon Lab");
        bullet(339,L"Chat colors and queued weapon-name fixes");
        bullet(385,L"Linux HUD fallback, backed-up Repair and simpler access");
        text(50,585,L"Manage this popup in Interface > Show update notes",muted,false,14);
        button(282,410,624,300,48,L"GOT IT",true,true,true);
    } else if(!manager) {
        const wchar_t* names[]={L"SOUND REPLACER",L"COSMETICS",L"DISCORD PRESENCE",L"HUD EDITOR",L"CUSTOM QUICK CHAT",L"AUTO MESSAGES",L"FREECAM",L"DRIVING",L"FLASHBANG",L"KOS",L"CHAT COMMANDS",L"CHAT SPEECH",L"RANDOM DRAFTS",L"CHAOS MODE",L"ACHIEVEMENT POPUPS",L"FIRST PERSON"};
        const bool enabled[]={sound_requested,cosmetic_requested,rpc_requested,ssc_hud::enabled,ssc_chat::enabled,ssc_auto::enabled,ssc_freecam::state.active,ssc_vehicle::enabled.load(),ssc_dark_flash::enabled.load(),ssc_kos::enabled,ssc_commands::router.enabled,ssc_chat_tts::settings.enabled,ssc_challenge::random.enabled,ssc_challenge::chaos.enabled,ssc_achievements::engine.ledger.notifications,ssc_fp::enabled};
        const int ids[]={80,81,83,86,300,330,588,981,1200,1600,1700,1800,1900,1910,1980,2200},settings[]={91,92,93,94,301,302,585,980,1201,1601,1701,1801,1901,1911,1981,2201};
        quick_scroll=std::clamp(quick_scroll,0,std::max(0,quick_count()-7));int row=0,selected=0;for(int i=0;i<quick_module_count;++i)if(quick_mask&(1u<<i)){if(selected++<quick_scroll||row>=7)continue;int y=100+row++*64;rectangle(20,y,600,56,RGB(16,37,62));text(32,y+20,names[i],ink,false,15);toggle(ids[i],350,y+10,enabled[i]);button(settings[i],456,y+10,146,36,L"SETTINGS");}
        if(quick_count()>7){button(2120,20,100+row*64,286,30,L"EARLIER",false,quick_scroll>0);button(2121,322,100+row*64,298,30,L"LATER",false,quick_scroll<quick_count()-7);}
        int bottom=118+row*64+(quick_count()>7?36:0);button(3,20,bottom,366,42,L"ALL MODULES",true,true,true);button(4,402,bottom,218,42,L"DISABLE ALL");
        if(save_failed)text(24,bottom+51,L"Could not save settings",RGB(247,191,83));
        else if(GetTickCount64()<ssc_freecam::notice_until)text(24,bottom+51,ssc_freecam::entry_status,RGB(255,190,120),false,11);
    } else {
        paint_manager_navigation(ssc_names::private_visible());

        if(settings_page==40){
            using namespace ssc_achievements;
            const auto& ledger=engine.ledger;
            text(266,111,L"ACHIEVEMENTS",ink,true);
            button(1988,670,106,196,38,L"MOVE POPUP");button(1983,876,106,210,38,L"PREVIEW POPUP",false,ready);
            text(280,166,L"Unlock popups",ink,false,14);toggle(1982,438,152,ledger.notifications);
            button(1994,539,152,182,38,L"UNLOCK SOUND");
            button(1984,266,209,100,34,L"ALL",achievement_filter==0);button(1985,374,209,130,34,L"LOCKED",achievement_filter==1);button(1987,512,209,150,34,L"UNLOCKED",achievement_filter==2);
            button(1998,676,209,140,34,L"SYNC STATS");
            button(1989,830,209,256,34,achievement_sort_labels[size_t(achievement_sort)]);
            auto rows=achievement_rows();int first=option_list(int(rows.size()),4,282,264,352);
            for(int row=0;row<4&&first+row<int(rows.size());++row){
                const auto root=rows[size_t(first+row)];const auto view=tier_display(ledger,root);
                const auto& d=catalog[view.shown];int y=264+row*88;
                const bool earned=view.earned<catalog.size();
                const auto row_ink=earned?ink:RGB(184,187,194);
                const auto row_muted=earned?muted:RGB(158,162,170);
                const auto row_value=earned?cyan:row_ink;
                button(1990+row,266,y,820,81,L"",achievement_selected==root,true,false,!earned);
                rectangle(270,y+8,4,65,rarity_color(d.rarity));
                auto name=ssc_chat::widen(d.name);
                if(d.tier)name+=L" / Tier "+std::to_wstring(d.tier);
                text(280,y+8,name.c_str(),row_ink,false,15);
                const auto tag=rarity_names[size_t(d.rarity)];
                const int rarity_x=1068-int(text_width(tag,12));

                text(rarity_x,y+8,tag,earned?rarity_color(d.rarity):row_muted,false,12);
                auto value=earned?(view.next<catalog.size()||!d.tier?L"Unlocked":L"Highest tier unlocked"):
                    (engine.available(view.shown)?ssc_chat::widen(progress_text(d,ledger.items[view.shown])):L"Pending");
                const int value_x=1068-int(text_width(value.c_str(),12));
                const auto lines=wrap_label(ssc_chat::widen(d.description),value_x-298,12);
                if(!lines.empty())text(280,y+31,lines[0].c_str(),row_muted,false,12);
                if(lines.size()>1&&!(earned&&view.next<catalog.size()))text(280,y+47,lines[1].c_str(),row_muted,false,12);
                text(value_x,y+31,value.c_str(),earned?RGB(118,235,160):row_value,false,12);
                if(earned&&view.next<catalog.size()){
                    const auto& goal=catalog[view.next];
                    auto remaining=engine.available(view.next)?ssc_chat::widen(progress_text(goal,ledger.items[view.next])):L"Pending";
                    const int remaining_x=1068-int(text_width(remaining.c_str(),11));
                    const auto next=wrap_label(L"Next: "+ssc_chat::widen(goal.description),remaining_x-298,11);
                    if(!next.empty())text(280,y+49,next[0].c_str(),muted,false,11);
                    text(remaining_x,y+49,remaining.c_str(),cyan,false,11);
                }
                if(completion_rates.percent(view.shown)>=0){
                    const auto rate=achievement_detail_rate(view.shown);
                    text(280,y+65,rate.c_str(),row_muted,false,10);
                }
            }
            if(!ready||api_busy||storage_error)text(266,648,status.c_str(),muted,false,11);
        }else if(settings_page==41){
            using namespace ssc_achievements;
            const auto view=tier_display(engine.ledger,achievement_selected);
            if(view.shown<catalog.size()){
                const auto& d=catalog[view.shown];
                button(1981,850,106,236,38,L"< ALL ACHIEVEMENTS");
                text(282,115,ssc_chat::widen(d.name).c_str(),ink,true,20);
                std::wstring rarity=rarity_names[size_t(d.rarity)];if(d.tier)rarity+=L" / Tier "+std::to_wstring(d.tier);
                rectangle(282,173,4,16,rarity_color(d.rarity));
                text(296,172,rarity.c_str(),rarity_color(d.rarity),false,15);
                const auto lines=wrap_label(ssc_chat::widen(d.description),794,14);
                int y=222;
                for(const auto& line:lines){text(282,y,line.c_str(),ink,false,14);y+=21;}
                text(282,std::max(259,y+9),achievement_detail_rate(view.shown).c_str(),muted,false,13);
                if(view.next<catalog.size()){
                    const auto& goal=catalog[view.next];
                    if(view.next!=view.shown)text(282,327,(L"Next: "+ssc_chat::widen(goal.description)).c_str(),ink,false,14);
                    const auto line=engine.available(view.next)?ssc_chat::widen(progress_text(goal,engine.ledger.items[view.next])):std::wstring(availability(view.next));
                    text(282,372,line.c_str(),cyan,false,14);
                }else text(282,327,d.tier?L"Highest tier unlocked":L"Unlocked",RGB(118,235,160),false,14);
            }
        }else if(settings_page==42){
            using namespace ssc_achievements;
            text(266,111,L"ACHIEVEMENT SOUND",ink,true);
            button(1981,850,106,236,38,L"< ALL ACHIEVEMENTS");
            text(282,184,audio::custom?L"Custom sound":L"Campaign item unlock",ink,false,16);
            button(1995,266,223,260,38,L"CHOOSE AUDIO FILE");
            button(1996,536,223,216,38,L"PREVIEW SOUND");
            button(1997,762,223,240,38,L"USE GAME SOUND",false,audio::custom);
            if(!audio::message.empty())text(282,284,audio::message.c_str(),muted,false,13);
        }else if(settings_page==43){
            const auto& sync=ssc_achievements::community_sync;
            text(266,111,L"ACHIEVEMENT SYNC",ink,true);
            button(1981,850,106,236,38,L"< ALL ACHIEVEMENTS");
            text(282,176,ssc_achievements::community::public_scope,muted,false,13);
            const bool available=ssc_achievements::ready&&sync.loaded&&!sync.busy;
            button(2990,266,221,268,38,sync.enabled?L"PAUSE SYNC":L"ENABLE SYNC",false,available&&sync.state.empty());
            const auto label=sync.message.empty()?L"Uses the Steam account open in Skillshot City":sync.message.c_str();
            text(282,290,label,ink,false,14);
            if(!sync.state.empty()){
                button(2991,266,350,268,38,L"OPEN STEAM SIGN-IN");
                text(550,368,ssc_chat::widen(sync.code).c_str(),cyan,false,16);
            }else if(!sync.token.empty()){
                button(2992,266,350,326,38,L"REMOVE SHARED PROGRESS",false,available);
            }else{
                button(2993,266,350,326,38,L"CONFIRM STEAM TO REMOVE",false,available);
            }
        }else if(settings_page==23){
            auto& r=ssc_auto::current();text(266,111,L"MESSAGE TIMING",ink,true);
            button(584,850,106,236,38,L"< EDIT RULE");
            text(282,180,ssc_chat::widen(r.name).c_str(),cyan);
            text(282,243,L"CONDITION MUST STAY TRUE",ink,false,15);
            button(581,786,231,300,38,(std::to_wstring(r.hold_seconds)+L" seconds").c_str());
            text(282,285,L"Restarts if a condition fails or data becomes unavailable.",muted,false,13);
            text(282,350,L"DELAY BEFORE SENDING",ink,false,15);
            button(582,786,338,300,38,(std::to_wstring(r.delay_seconds)+L" seconds").c_str());
            text(282,392,L"Starts after the trigger and condition duration are satisfied.",muted,false,13);
            text(282,457,L"CANCEL IF YOU DIE",ink,false,15);toggle(583,978,445,r.cancel_on_death);
            text(282,499,L"Also prevents this rule from triggering while you are dead.",muted,false,13);
            text(282,561,L"Pending messages cancel on round changes, disconnects or rule edits.",muted,false,12);
            text(282,596,L"Each rule still triggers at most once per round.",muted,false,12);
        } else if(settings_page==22){
            text(266,111,L"SHARED COSMETICS",ink,true);
            text(266,188,L"SEE OTHER PLAYERS' COLORS",ink);toggle(561,986,176,shared_receive);
            text(266,252,L"SHARE MY COLORS",ink);toggle(562,986,240,shared_publish);
            text(266,304,ssc_cosmetic_access::status(),muted,false,13);
            button(1971,266,350,300,36,L"SHARING BENEFITS");
            text(266,426,ssc_shared::label(ssc_shared::service().status()),cyan,false,14);
            text(266,472,shared_notice.c_str(),muted,false,13);
            button(565,266,590,260,40,L"< COSMETICS");
        } else if(settings_page==19){
            text(266,111,L"PRIVATE ACCESS",ink,true);
            text(266,190,L"Activation code",muted,false,15);
            editbox(521,266,222,820,42,ssc_chat::widen(private_code),private_editing);
            button(522,266,282,200,40,L"ACTIVATE",false,!ssc_auth::service().busy()&&!private_code.empty());
            text(266,356,ssc_auth::license::label(ssc_auth::service().state()),cyan,false,15);
            if(ssc_auth::license::label(ssc_auth::service().state())==std::wstring_view(L"Server unavailable - try again later"))
                text(266,389,L"Try syncing your system clock, then retry.",muted,false,13);
        } else if(settings_page==18&&ssc_names::private_visible()){
            text(266,111,ssc_chat::widen(private_label).c_str(),ink,true);toggle(511,986,106,ssc_auth::active());
            text(266,555,L"MENU LABEL",muted,false,13);
            editbox(566,266,584,430,40,ssc_chat::widen(private_label_editing?private_label_buffer:private_label),private_label_editing);
            button(567,710,584,150,40,L"SAVE",false,private_label_editing&&valid_private_label(private_label_buffer));
            button(568,876,584,210,40,L"RESET LABEL");
            text(266,186,L"NAME COLOR",muted);
            editbox(536,266,222,306,40,color_editing?color_buffer:ssc_names::bot_color_hex(),color_editing);
            button(537,590,222,140,40,L"APPLY",false,color_editing);
            text(752,233,L"#RRGGBB or #RRGGBBAA",muted,false,12);
            const wchar_t* labels[]={L"WHITE",L"CYAN",L"PINK",L"GREEN",L"GOLD",L"CORAL"};
            for(int i=0;i<6;++i)button(530+i,266+i*136,292,126,36,labels[i]);
            unsigned rgb=ssc_names::bot_rgb,alpha=ssc_names::bot_alpha;
            if(color_editing)ssc_names::parse_bot_color(color_buffer,rgb,alpha);
            auto blend=[&](unsigned value,unsigned background){return (value*alpha+background*(255-alpha))/255;};
            auto tint=RGB(blend((rgb>>16)&255,28),blend((rgb>>8)&255,39),blend(rgb&255,58));
            text(266,384,L"PREVIEW",muted);
            text(282,430,L"Example bot",tint,true);text(640,430,L"Example player",ink,true);
            text(266,500,bot_color_error?L"Enter 6 or 8 hex digits":L"Applies to overhead names and the scoreboard",bot_color_error?RGB(255,120,100):muted,false,13);
        } else if(settings_page==17){
            text(266,111,L"QUICK MENU",ink,true);
            const wchar_t* names[]={L"Sound replacer",L"Cosmetics",L"Discord presence",L"HUD editor",L"Custom quick chat",L"Auto messages",L"Freecam",L"Driving",L"Flashbang",L"KOS",L"Chat commands",L"Chat speech",L"Random Drafts",L"Chaos Mode",L"Achievements",L"First person"};
            int first=option_list(quick_module_count,7);for(int row=0;row<7&&first+row<quick_module_count;++row){int i=first+row,y=164+row*66;text(282,y+9,names[i]);toggle(2100+i,978,y,(quick_mask&(1u<<i))!=0);}
        } else if(settings_page==-1) {
            text(266,111,L"MODULES",ink,true);
            const wchar_t* names[]={L"Sound replacer",L"Cosmetics",L"Discord presence",L"HUD editor",L"Custom quick chat",L"Auto messages",L"Freecam",L"Driving",L"Flashbang",L"KOS",L"Chat commands",L"Chat speech",L"Random Drafts",L"Chaos Mode",L"Achievements",L"First person"};
            const bool enabled[]={sound_requested,cosmetic_requested,rpc_requested,ssc_hud::enabled,ssc_chat::enabled,ssc_auto::enabled,ssc_freecam::state.active,ssc_vehicle::enabled.load(),ssc_dark_flash::enabled.load(),ssc_kos::enabled,ssc_commands::router.enabled,ssc_chat_tts::settings.enabled,ssc_challenge::random.enabled,ssc_challenge::chaos.enabled,ssc_achievements::enabled,ssc_fp::enabled};
            const int ids[]={80,81,83,86,300,330,588,981,1200,1600,1700,1800,1900,1910,1980,2200},settings[]={91,92,93,94,301,302,585,980,1201,1601,1701,1801,1901,1911,1981,2201};
            button(1870,550,108,94,36,L"ALL",module_filter==0);button(1871,652,108,120,36,L"ON",module_filter==1);button(1872,780,108,120,36,L"OFF",module_filter==2);std::vector<int> visible;for(int i=0;i<quick_module_count;++i)if(i!=14&&(!module_filter||(module_filter==1)==enabled[i]))visible.push_back(i);int first=option_list(int(visible.size()),7);text(266,146,(std::to_wstring(visible.size())+L" modules").c_str(),muted,false,10);for(int row=0;row<7&&first+row<int(visible.size());++row){int i=visible[size_t(first+row)],y=164+row*66;rectangle(266,y,820,60,RGB(16,37,62));text(284,y+15,names[i],ink,true);toggle(ids[i],822,y+9,enabled[i]);button(settings[i],932,y+9,138,36,L"SETTINGS");}
            if(GetTickCount64()<ssc_freecam::notice_until){rectangle(266,636,820,26,RGB(50,37,53));text(276,640,ssc_freecam::entry_status,RGB(255,190,120),false,12);}
        } else if(settings_page==37){
            text(266,111,L"RANDOM DRAFTS",ink,true);toggle(1900,986,106,ssc_challenge::random.enabled);
            text(266,177,L"Rerolls, then spends skill points automatically.",muted,false,15);
            text(266,211,L"Random Stims uses syringes when a mutation is available.",muted,false,15);
            rectangle(266,260,820,65,RGB(16,37,62));text(282,281,L"RANDOM STIMS");toggle(1902,978,274,ssc_challenge::random.stims);

            rectangle(266,333,820,65,RGB(16,37,62));text(282,354,L"BLIND DRAFTS");toggle(1903,978,347,ssc_challenge::random.blind);
            text(266,408,ssc_challenge::blind_supported?L"Hide the build until the final round ends.":L"Blind Drafts unavailable: native draw guards changed.",muted,false,14);
            text(266,438,L"Paid rerolls spend cash. Free modes stop at 100 per choice.",muted,false,14);
            text(266,486,ssc_challenge::status.c_str(),cyan,false,14);
        } else if(settings_page==39){
            text(266,111,L"MOVEMENT CONTROLS",ink,true);toggle(1948,986,106,ssc_challenge::chaos.effects[8]);
            text(266,176,L"Active while Chaos Mode is on.",muted,false,15);
            text(266,250,L"Swaps up/down and left/right while on foot.",ink,false,17);

            text(266,350,L"Chat, aiming and driving are unaffected.",muted,false,14);
        } else if(settings_page==38){
            text(266,111,L"CHAOS MODE",ink,true);toggle(1910,986,106,ssc_challenge::chaos.enabled);
            text(266,150,L"Effects stay active while menus are open.",muted,false,12);
            button(1930,266,171,240,30,L"HUD / COLORS",chaos_options_page==0);button(1931,522,171,240,30,L"VIEW",chaos_options_page==1);
            const wchar_t* effects[]={L"HUD shuffle [motion]",L"HUD drift [motion]",L"HUD size pulse [motion]",L"Slow color wash [visual warning]",L"Moving view obstructions [motion]",L"Upside-down camera [visual warning]",L"Zoomed-in camera (1.8x)",L"Pixelated view (visual effect)",L"Mirrored movement (on foot)"};
            for(int row=0;row<(chaos_options_page?4:5);++row){int i=(chaos_options_page?5:0)+row,y=209+row*49;bool available=module_ready(1940+i);rectangle(266,y,820,44,RGB(16,37,62));text(282,y+11,(std::wstring(effects[i])+L" [+"+std::to_wstring(ssc_challenge::effect_weights[size_t(i)])+L"]").c_str(),available?ink:muted,false,15);if(i==8)button(1960,810,y+4,150,36,L"OPTIONS");toggle(1940+i,978,y+4,ssc_challenge::chaos.effects[size_t(i)]);}
            if(chaos_options_page){text(266,418,L"Freecam overrides camera effects.",muted,false,13);text(266,442,L"Pixelation adds GPU work.",muted,false,13);if(ssc_render::pixelation.blocked_msaa)text(266,462,L"Pixelation unavailable with the current anti-aliasing.",RGB(255,190,100),false,12);}
            auto preview=ssc_challenge::chaos;preview.enabled=true;int level=ssc_challenge::severity(preview);
            text(266,481,(L"CHAOS SCORE: "+std::to_wstring(level)).c_str(),cyan,true);
            text(266,517,L"Motion and color effects may cause discomfort or trigger symptoms.",RGB(255,190,100),false,13);
            text(266,544,L"No setting is guaranteed safe for photosensitive users.",RGB(255,190,100),false,13);
            button(1917,266,576,500,40,L"I UNDERSTAND - ENABLE",false,level>0&&ssc_hud::attached&&!ssc_challenge::chaos.enabled);
        } else if(settings_page==15){
            text(266,111,L"CUSTOM QUICK CHAT",ink,true);toggle(300,986,106,ssc_chat::enabled);
            wheel_preview();auto& slot=ssc_chat::slots[ssc_chat::order[ssc_chat::selected]];
            chat_variant=std::clamp(chat_variant,0,int(ssc_chat::message_count(slot))-1);
            text(720,166,L"SAVED MESSAGES",muted,false,13);
            auto listed=ssc_chat::message_at(slot,chat_variant);if(listed.empty())listed="Use original message";if(listed.size()>30)listed=listed.substr(0,27)+"...";
            button(500,720,189,366,36,ssc_chat::widen(listed).c_str());
            text(720,237,chat_new?L"NEW MESSAGE":L"EDIT SELECTED MESSAGE",chat_new?cyan:muted,false,13);
            auto value=chat_editing?chat_buffer:ssc_chat::message_at(slot,chat_variant);
            editbox(320,720,259,366,40,ssc_chat::widen(value),chat_editing,chat_new?L"Type a new message":L"Type to edit this message");
            button(321,720,310,180,34,chat_new?L"ADD TO LIST":L"SAVE CHANGES",true,chat_editing);button(504,910,310,176,34,L"CANCEL",false,chat_editing);
            button(501,720,352,180,34,L"NEW MESSAGE",false,slot.text.empty()||ssc_chat::message_count(slot)<ssc_chat::max_messages);button(502,910,352,176,34,L"REMOVE",false,!slot.text.empty()&&!chat_new);
            button(503,720,394,366,34,chat_variant==0?L"SHOWN ON WHEEL":L"USE AS WHEEL LABEL",chat_variant==0,!chat_new&&chat_variant>0);
            text(720,448,L"ICON",muted,false,13);button(324,720,470,366,34,slot.custom?L"Custom image":ssc_chat::names[slot.icon]);button(328,720,512,220,34,L"IMPORT IMAGE");button(329,952,512,134,34,L"RESET",false,slot.custom);
            button(322,720,554,175,34,L"MOVE UP",false,ssc_chat::selected>0);button(323,911,554,175,34,L"MOVE DOWN",false,ssc_chat::selected<8);
            button(325,720,596,366,34,L"RESET WHEEL");if(!ssc_wheel_images::status.empty())text(720,639,ssc_wheel_images::status.substr(0,40).c_str(),cyan,false,11);
            text(286,613,L"Each use sends a random saved message",muted,false,12);
            text(266,649,(L"Custom wheel messages are limited to "+std::to_wstring(ssc_chat::max_custom_send_length)+L" characters.").c_str(),muted,false,12);
        } else if(settings_page==16){
            text(266,111,L"AUTO MESSAGES",ink,true);
            text(266,137,L"Shares the game's chat cooldown.",muted,false,12);
            auto& r=ssc_auto::current();
            if(ssc_auto::import_pending){
                const auto& incoming=ssc_auto::imported;text(266,185,ssc_chat::widen(incoming.name).c_str(),cyan,true);auto event=std::wstring(ssc_auto::events[incoming.event]);if(incoming.event==3||incoming.event==4)event+=L" "+std::to_wstring(incoming.threshold);text(266,234,event.c_str());
                text(266,275,L"Sends once per trigger");
                if(incoming.min_level)text(660,275,(L"Minimum level: "+std::to_wstring(incoming.min_level)).c_str(),muted,false,14);
                if(!incoming.conditions.empty()){text(266,311,incoming.any?L"Any condition (OR)":L"All conditions (AND)",muted,false,14);const auto& stats=ssc_auto::condition_labels;const wchar_t* op[]={L"at least",L"at most",L"equal to"};for(int i=0;i<int(incoming.conditions.size());++i){auto& c=incoming.conditions[i];auto line=std::wstring(stats[c.stat])+L" "+op[c.comparison]+L" "+std::to_wstring(c.value);text(266,340+i*27,line.c_str(),ink,false,14);}}
                text(266,438,ssc_chat::widen(incoming.message.substr(0,65)).c_str(),ink,false,14);if(incoming.message.size()>65)text(266,465,ssc_chat::widen(incoming.message.substr(65)).c_str(),ink,false,14);
                text(266,481,(L"Hold: "+std::to_wstring(incoming.hold_seconds)+L"s / Delay: "+std::to_wstring(incoming.delay_seconds)+L"s / Cancel on death: "+(incoming.cancel_on_death?L"Yes":L"No")).c_str(),muted,false,12);text(266,514,L"The imported rule starts disabled",muted,false,14);button(338,266,561,300,40,L"IMPORT RULE",true,ssc_auto::rules.size()<12);button(339,590,561,180,40,L"CANCEL");

            }else if(!auto_rule_editor){
                button(334,266,163,220,40,L"NEW RULE",true,ssc_auto::rules.size()<12);button(337,502,163,200,40,L"IMPORT CODE");button(346,718,163,250,40,L"VARIABLE GUIDE",auto_guide);
                auto_list_page=std::clamp(auto_list_page,0,std::max(0,(int(ssc_auto::rules.size())-1)/6));
                if(ssc_auto::rules.empty()){text(286,278,L"No rules yet",cyan,true);text(286,323,L"Choose New Rule to set when a message is sent",muted,false,15);}
                for(int row=0;row<6;++row){int index=auto_list_page*6+row;if(index>=int(ssc_auto::rules.size()))break;const auto& item=ssc_auto::rules[index];int y=218+row*63;
                    rectangle(266,y,820,55,RGB(16,37,62));auto label=ssc_chat::widen(item.name);
                    text(280,y+7,label.c_str(),ink,false,15);auto message=ssc_chat::widen(item.message.substr(0,52));if(item.message.size()>52)message+=L"...";auto warning=ssc_auto::rule_warning(item);if(!warning.empty())message=ssc_chat::widen(warning);text(280,y+31,message.c_str(),warning.empty()?muted:RGB(255,190,75),false,12);
                    toggle(360+index,822,y+9,item.enabled);button(380+index,938,y+9,132,36,L"EDIT");
                }
                if(!ssc_auto::supported())text(266,598,L"Paused: round data unavailable on this game version",RGB(255,190,75),false,11);else if(!ssc_auto::status.empty())text(266,598,ssc_auto::status.substr(0,76).c_str(),cyan,false,11);
                auto count=std::count_if(ssc_auto::rules.begin(),ssc_auto::rules.end(),[](const ssc_auto::Rule& item){return item.enabled;});
                text(266,619,(std::to_wstring(count)+L" enabled / "+std::to_wstring(ssc_auto::rules.size())+L" rules").c_str(),muted,false,13);
                if(ssc_auto::rules.size()>6){button(349,850,607,44,36,L"<",false,auto_list_page>0);text(917,618,(std::to_wstring(auto_list_page+1)+L" / "+std::to_wstring((ssc_auto::rules.size()+5)/6)).c_str(),ink,false,13);button(350,1026,607,44,36,L">",false,(auto_list_page+1)*6<int(ssc_auto::rules.size()));}
            }else{
                button(348,266,157,205,34,L"< ALL RULES");button(335,822,157,156,34,ssc_auto::delete_pending?L"CONFIRM":L"DELETE");toggle(331,986,155,r.enabled);
                text(266,209,L"NAME",muted,false,13);editbox(400,366,201,720,34,ssc_chat::widen(chat_editing&&chat_field==1?chat_buffer:r.name),chat_editing&&chat_field==1);
                text(266,252,L"WHEN",muted,false,13);button(326,366,244,510,34,ssc_auto::events[r.event]);if(r.event==3||r.event==4)editbox(401,894,244,192,34,ssc_chat::widen(chat_editing&&chat_field==2?chat_buffer:std::to_string(r.threshold)),chat_editing&&chat_field==2);
                text(266,295,L"ONLY IF",muted,false,13);if(!r.conditions.empty())button(405,366,287,330,32,r.any?L"ANY CONDITION (OR)":L"ALL CONDITIONS (AND)");else text(366,296,L"No conditions",muted,false,14);button(407,826,287,260,32,L"ADD CONDITION",false,r.conditions.size()<3);
                const auto& stats=ssc_auto::condition_labels;const wchar_t* comparisons[]={L"At least",L"At most",L"Equal to"};
                for(int i=0;i<int(r.conditions.size());++i){auto& c=r.conditions[i];int y=326+i*36;button(410+i,366,y,245,30,stats[c.stat]);button(420+i,621,y,205,30,comparisons[c.comparison]);editbox(450+i,836,y,196,30,ssc_chat::widen(chat_editing&&chat_field==3+i?chat_buffer:std::to_string(c.value)),chat_editing&&chat_field==3+i);button(430+i,1044,y,42,30,L"X");}
                text(266,447,L"MESSAGE",muted,false,13);auto value=chat_editing&&chat_field==0?chat_buffer:r.message;editbox(320,366,437,720,36,ssc_chat::widen(value),chat_editing&&chat_field==0);
                text(266,490,L"MESSAGE",muted,false,13);text(366,490,L"Once per trigger",muted,false,13);button(344,546,479,295,34,ssc_auto::variable_labels[ssc_auto::variable]);button(345,853,479,233,34,L"INSERT VARIABLE");
                std::string preview,error;auto previewRule=r;previewRule.message=value;error=ssc_auto::rule_warning(previewRule);if(error.empty())ssc_auto::format(value,ssc_auto::examples(),preview,error);text(266,528,L"EXAMPLE",cyan,false,12);text(366,528,ssc_chat::widen((error.empty()?preview:error).substr(0,76)).c_str(),ink,false,12);
                button(321,266,562,150,36,L"SAVE",true,chat_editing);button(336,432,562,302,36,L"COPY RULE CODE");button(580,750,562,336,36,L"TIMING / CANCELLATION");
                auto warning=ssc_auto::rule_warning(r);auto ruleStatus=warning.empty()?ssc_auto::status:ssc_chat::widen(warning)+L" - this rule cannot send with the current counter";if(!ruleStatus.empty())text(266,616,ruleStatus.substr(0,88).c_str(),cyan,false,12);

            }
        } else if(settings_page==1) {
            text(266,111,L"INTERFACE",ink,true);button(480,800,106,286,38,L"QUICK MENU MODULES");
            rectangle(266,174,820,66,RGB(16,37,62));text(282,198,L"MENU ANIMATIONS");toggle(40,978,189,animations);
            text(266,326,L"UI SCALE");auto scale_text=std::to_wstring(scale_dragging?scale_preview:ui_scale)+L"%";text(850,326,scale_text.c_str(),cyan);
            controls.push_back({53,266,365,682,44,true});rectangle(282,384,650,6,muted);int knob=282+int(650*((scale_dragging?scale_preview:ui_scale)-50)/150.f);rectangle(282,384,knob-282,6,cyan);rectangle(knob-6,374,12,26,keyboard_focus==53?ink:cyan);
            text(266,414,L"50%",muted,false,12);text(890,414,L"200%",muted,false,12);button(54,966,368,120,40,L"RESET");
            button(55,266,444,610,40,menu_binding?L"PRESS A KEY (CLICK TO CANCEL)":(L"MENU KEY: "+menu_key_label()).c_str());button(56,900,444,186,40,L"RESET KEY");text(266,494,L"ESCAPE",cyan);text(450,494,L"Back to quick menu, then close");
            text(266,534,L"TAB / ENTER",cyan);text(450,534,L"Focus controls / activate");
            rectangle(266,560,402,50,RGB(16,37,62));rectangle(678,560,408,50,RGB(16,37,62));
            text(282,568,L"HOLIDAY MENU");text(282,590,L"Dec 20-30 lights, names and tips",muted,false,11);
            toggle(284,560,567,ssc_holiday::enabled.load());
            text(694,568,L"XMAS TEXT");text(694,590,L"All text in menus and matches",muted,false,11);
            toggle(285,978,567,ssc_holiday::all_text.load());
            button(170,266,615,300,40,L"WELCOME GUIDE");button(281,584,615,250,40,L"WHAT'S NEW");
            text(282,269,L"SHOW UPDATE NOTES");toggle(280,978,258,show_update_notes);
        } else if(settings_page==3) {
            text(266,111,L"SOUND REPLACER",ink,true);toggle(80,986,106,sound_requested);
            text(266,152,L"WAV / MP3. Restart for effects; music changes at the next track.",muted);
            if(sound_results.empty()&&sound_query.empty())filter_sounds();
            editbox(104,266,187,540,36,sound_query,sound_search_editing,L"Search sounds");
            button(100,822,187,120,36,L"PREVIOUS");button(101,958,187,128,36,L"NEXT");
            for(size_t i=0;i<5&&sound_page+i<sound_results.size();++i){size_t index=sound_results[sound_page+i];const auto& entry=ssc_sound::entries[index];auto label=ssc_sound::list_label(entry);button(110+int(i),266,236+int(i)*34,820,30,label.c_str(),index==ssc_sound::selection);}

            if(ssc_sound::selection<ssc_sound::entries.size()){
                auto& e=ssc_sound::entries[ssc_sound::selection];std::wstring info=ssc_sound::shared_category(e)?ssc_sound::coverage_label(e):ssc_sound::display_name(e)+L" / "+std::to_wstring(e.rate)+L" Hz / "+std::to_wstring(e.channels)+L" ch";
                text(266,424,info.c_str(),cyan,false,14);
            }
            const bool selected_sound=ssc_sound::selection<ssc_sound::entries.size();const bool grouped_sound=selected_sound&&ssc_sound::shared_category(ssc_sound::entries[ssc_sound::selection]);const bool single_sound=selected_sound&&!ssc_sound::pool_count(ssc_sound::entries[ssc_sound::selection]);button(102,266,454,242,36,(grouped_sound||(selected_sound&&!single_sound))?L"ADD SOUNDS":L"IMPORT AUDIO",false,selected_sound&&ssc_sound::pool_count(ssc_sound::entries[ssc_sound::selection])<ssc_sound_pool::max_clips);button(103,526,454,242,36,L"RESTORE ORIGINAL",false,grouped_sound?!ssc_sound::original_groups.count(ssc_sound::pool_key(ssc_sound::entries[ssc_sound::selection])):single_sound);
            text(792,464,L"MATCH LEVEL",muted,false,12);toggle(82,982,454,match_sound_level);
            text(266,640,ssc_sound::status.c_str(),ink,false,11);
            if(ssc_sound::selection<ssc_sound::entries.size()){auto& e=ssc_sound::entries[ssc_sound::selection];text(266,514,e.music?L"ALL MUSIC TRACKS":ssc_sound::shared_category(e)?L"SHARED RANDOM LIST":L"ALL RELATED SOUNDS",muted,false,13);button(487,600,500,150,36,ssc_sound::pool_count(e)?L"POOL ACTIVE":ssc_sound::shared_category(e)?(ssc_sound::original_groups.count(ssc_sound::pool_key(e))?L"ORIGINAL":L"NOT SET"):ssc_sound::all_variants(e)?L"ON":L"OFF",ssc_sound::pool_count(e)||ssc_sound::all_variants(e),!ssc_sound::shared_category(e)&&!ssc_sound::pool_count(e)&&(ssc_sound::all_variants(e)||e.imported)&&!ssc_sound::variant_group(e).empty());text(792,514,L"VOLUME",muted,false,13);button(488,914,500,172,36,(std::to_wstring(ssc_sound::clip_volume(e))+L"%").c_str(),false,ssc_sound::has_replacement(e));}
            button(489,566,586,280,38,ssc_sound::preview_active?L"STOP PREVIEW":L"PREVIEW CUSTOM",false,ssc_sound::preview_active||(ssc_sound::selection<ssc_sound::entries.size()&&ssc_sound::has_replacement(ssc_sound::entries[ssc_sound::selection])));
            button(105,266,586,280,38,L"PREVIEW ORIGINAL",false,ssc_sound::selection<ssc_sound::entries.size());
            if(ssc_sound::selection<ssc_sound::entries.size())button(1850,862,586,224,38,(L"SOUND LIST ("+std::to_wstring(ssc_sound::pool_count(ssc_sound::entries[ssc_sound::selection]))+L")").c_str());
        } else if(settings_page==36) {
            text(266,111,L"RANDOM SOUND POOL",ink,true);
            if(ssc_sound::selection<ssc_sound::entries.size()){
                const auto& entry=ssc_sound::entries[ssc_sound::selection];auto key=ssc_sound::pool_key(entry);auto found=ssc_sound::pools.find(key);size_t count=ssc_sound::pool_count(entry);
                auto heading=entry.music?L"Music - all tracks":ssc_sound::category_label(entry);
                text(266,162,heading.c_str(),cyan,false,16);text(266,190,(count?std::to_wstring(count)+(entry.music?L" tracks / equal chance at each track change":L" sounds / one random choice per sound event"):L"No shared pool configured yet").c_str(),muted,false,13);
                button(1856,822,163,120,34,L"PREVIOUS",false,ssc_sound::pool_page>0);button(1857,958,163,128,34,L"NEXT",false,(ssc_sound::pool_page+1)*6<count);
                if(found!=ssc_sound::pools.end())for(size_t i=0;i<6&&ssc_sound::pool_page*6+i<count;++i){size_t index=ssc_sound::pool_page*6+i;auto label=ssc_chat::widen(found->second[index].label);if(label.size()>65)label=label.substr(0,62)+L"...";button(1860+int(i),266,218+int(i)*40,820,36,label.c_str(),ssc_sound::pool_choice==index);}
                if(!count){
                    auto saved=ssc_sound::saved_custom_count(entry);
                    text(282,246,saved?L"Saved replacements are available.":L"Add sounds to create a random pool.",muted,false,14);
                    if(saved&&!entry.music){text(282,282,(std::to_wstring(saved)+L" saved replacements available.").c_str(),muted,false,13);button(1858,282,326,740,40,L"USE SAVED CUSTOM SOUNDS");}
                }
                button(1851,266,486,250,40,L"ADD SOUNDS",false,count<ssc_sound_pool::max_clips);button(1852,534,486,250,40,L"REMOVE SELECTED",false,count&&ssc_sound::pool_choice<count);button(1853,802,486,284,40,L"CLEAR POOL",false,count>0);
                button(1854,266,552,820,40,ssc_sound::preview_active?L"STOP PREVIEW":L"PREVIEW SELECTED",false,ssc_sound::preview_active||(count&&ssc_sound::pool_choice<count));
                text(266,600,(entry.music?L"Shared across all game music; each file is streamed from disk.":ssc_sound::coverage_label(entry)).c_str(),muted,false,12);text(266,620,entry.music?L"Edits apply at the next track change; clearing restores single-file choices.":ssc_sound::automatic_group(ssc_sound::family(entry))?L"Restart after edits. Clearing uses original game sounds.":L"Restart after edits. Clearing restores saved single-file choices.",muted,false,12);text(266,640,ssc_sound::status.c_str(),ink,false,11);
            }
        } else if(settings_page==4) {
            text(266,111,L"COSMETICS",ink,true);toggle(81,986,106,cosmetic_requested);
            if(!ssc_names::attached)text(266,160,L"Unavailable on this game version",RGB(247,191,83));
            button(180,266,198,250,42,L"RAINBOW",ssc_names::rainbow&&!ssc_names::gradient);button(181,534,198,250,42,L"SOLID COLOR",!ssc_names::rainbow&&!ssc_names::gradient);button(540,802,198,280,42,L"CUSTOM GRADIENT",ssc_names::gradient);
            if(ssc_names::gradient){
                button(541,266,258,180,36,L"2 COLORS",ssc_names::gradient_count==2);button(542,462,258,180,36,L"3 COLORS",ssc_names::gradient_count==3);
                for(int x=0;x<810;++x){auto c=ssc_names::gradient_rgb(float(x)/809*(ssc_names::gradient_count-1)/ssc_names::gradient_count);rectangle(266+x,316,1,36,RGB(int(c[0]*255),int(c[1]*255),int(c[2]*255)));}
                for(int i=0;i<ssc_names::gradient_count;++i){int x=266+i*276;auto value=ssc_names::gradient_colors[i];button(543+i,x,374,42,40,L"");rectangle(x+6,380,30,28,RGB((value>>16)&255,(value>>8)&255,value&255));wchar_t hex[16];swprintf(hex,16,L"#%06X",value);bool edit=color_editing&&cosmetic_stop==i;editbox(546+i,x+52,374,202,40,edit?color_buffer:std::wstring(hex),edit);}
                text(266,438,L"Click a color square to choose a color",muted,false,13);
            }else{
                const wchar_t* labels[]={L"WHITE",L"CYAN",L"PINK",L"GREEN",L"GOLD",L"CORAL"};
                for(int i=0;i<6;++i)button(182+i,266+i*136,266,126,36,labels[i]);
                wchar_t hex[16];swprintf(hex,16,L"#%06X",ssc_names::solid_rgb);
                editbox(188,266,328,240,40,color_editing?color_buffer:std::wstring(hex),color_editing);button(189,520,328,140,40,L"APPLY",false,color_editing&&color_buffer.size()==6);
                auto value=ssc_names::solid_rgb;button(550,680,328,42,40,L"");rectangle(686,334,30,28,RGB((value>>16)&255,(value>>8)&255,value&255));
            }
            text(266,494,L"PREVIEW",muted);
            float phase=0;ssc_names::local_phase(phase);
            auto rgb=ssc_names::solid_rgb;auto color=RGB((rgb>>16)&255,(rgb>>8)&255,rgb&255);
            text(282,540,L"Example player",color,true,0,(ssc_names::rainbow||ssc_names::gradient)?phase:-1);
            button(560,266,598,300,40,L"SHARED COSMETICS");button(1500,584,598,300,40,L"ANIMATION");

        } else if(settings_page==31) {
            text(266,111,L"COSMETIC ANIMATION",ink,true);
            const wchar_t* motions[]={L"FORWARD",L"REVERSE",L"PING-PONG"};
            text(266,176,L"DIRECTION");button(1501,696,164,386,42,motions[int(ssc_names::animation.motion)],false,ssc_names::rainbow||ssc_names::gradient);
            text(266,242,L"SPEED");button(1502,696,230,386,42,(std::to_wstring(ssc_names::animation.speed_percent)+L"%").c_str(),false,ssc_names::rainbow||ssc_names::gradient);
            text(266,308,L"BREATHING");toggle(1503,986,296,ssc_names::animation.breathing);
            text(266,374,L"MINIMUM BRIGHTNESS");button(1504,696,362,386,42,(std::to_wstring(ssc_names::animation.minimum_percent)+L"%").c_str(),false,ssc_names::animation.breathing);
            text(266,440,L"BREATH CYCLE");button(1505,696,428,386,42,(std::to_wstring(ssc_names::animation.period_seconds)+L" SECONDS").c_str(),false,ssc_names::animation.breathing);
            float phase=0;ssc_names::local_phase(phase);auto c=ssc_names::solid_rgb;float factor=ssc_names::local_brightness();
            text(282,510,L"Example player",RGB(int(((c>>16)&255)*factor),int(((c>>8)&255)*factor),int((c&255)*factor)),true,0,(ssc_names::rainbow||ssc_names::gradient)?phase:-1);
            text(266,566,L"Animation is visible only to you.",muted,false,13);
            button(1506,266,612,300,40,L"RESET ANIMATION");
        } else if(settings_page==32) {
            text(266,111,L"KOS",ink,true);toggle(1600,986,106,ssc_kos::enabled);
            text(266,170,L"Anonymous players stay unmarked.",muted,false,14);button(1608,800,154,282,40,L"MARK COLOR");
            button(1602,266,207,520,40,ssc_kos::selected.target.player.handle.empty()?L"CURRENT / RECENT PLAYERS":ssc_chat::widen(ssc_kos::selected.target.player.handle).c_str());
            button(1603,802,207,280,40,L"ADD MARK",false,ssc_kos::eligible(ssc_kos::selected.target.player));
            editbox(1605,266,264,460,38,ssc_chat::widen(kos_handle.empty()&&!kos_handle_editing?"Player handle":kos_handle),kos_handle_editing);button(1606,742,264,160,38,L"ADD MARK");button(1607,918,264,164,38,L"REMOVE");
            text(266,322,L"SAVED PLAYERS",muted,false,14);text(746,322,L"KILLS LEFT",muted,false,14);
            int first=option_list(int(ssc_kos::list.entries().size()),5,312,350,220);
            for(int row=0;row<5&&first+row<int(ssc_kos::list.entries().size());++row){
                const auto& entry=ssc_kos::list.entries()[size_t(first+row)];
                const int y=350+row*44;
                auto name=ssc_chat::widen(entry.handle);
                if(text_width(name.c_str(),18)>454){
                    while(!name.empty()&&text_width((name+L"...").c_str(),18)>454)name.pop_back();
                    name+=L"...";
                }
                const auto count=L"x"+std::to_wstring(entry.marks);
                rectangle(266,y,820,38,RGB(16,37,62));
                text(282,y+8,name.c_str(),RGB((ssc_kos::color_rgb>>16)&255,(ssc_kos::color_rgb>>8)&255,ssc_kos::color_rgb&255),false,18);
                text(int(840-text_width(count.c_str(),16)),y+8,count.c_str(),muted,false,16);
                button(1630+row,852,y+3,60,32,L"+1",false,entry.marks<ssc_kos::List::max_marks);
                button(1620+row,920,y+3,150,32,L"REMOVE");
            }
            text(266,594,!kos_status.empty()?kos_status.c_str():ssc_kos::saved?L"Saved locally":L"Could not save KOS list",muted,false,13);
            text(266,646,!ssc_planned_native::kos?L"Unavailable on this game build":ssc_kos::kill_tracking_supported?L"/kos NAME toggles     /kos NAME 3 sets three kills":L"Automatic kill tracking unavailable on this game build",muted,false,13);
        } else if(settings_page==33) {
            text(266,111,L"LOCAL CHAT COMMANDS",ink,true);toggle(1700,986,106,ssc_commands::router.enabled);
            text(266,165,L"LOCAL SENDER",muted,false,15);editbox(1705,650,152,432,38,ssc_chat::widen(command_sender_editing?command_sender_buffer:ssc_commands::sender_name),command_sender_editing);
            text(266,214,L"ALIAS PREFIX",muted,false,15);button(1702,800,201,280,38,std::wstring(1,wchar_t(ssc_commands::router.prefix)).c_str());
            struct CommandHint {const char* action;const wchar_t* args;const wchar_t* description;};
            const CommandHint hints[]={{"help",L"",L"List every local command"},{"team",L"",L"Switch to team chat"},{"all",L"",L"Switch to public chat"},{"summary",L"",L"Open match summary"},{"kos",L" NAME",L"Toggle marked name"},{"tts",L" mute/unmute NAME",L"Speech controls"}};
            for(size_t i=0;i<std::size(hints);++i){int y=265+int(i)*34;text(266,y,(command_example(hints[i].action)+hints[i].args).c_str(),cyan,false,16);text(690,y,hints[i].description,ink,false,15);}
            text(266,480,L"Tab completes; arrows choose. Use ./ to send a leading slash.",muted,false,13);
            button(1703,266,520,390,42,L"COPY ALIAS SETTINGS");button(1704,672,520,410,42,L"IMPORT FROM CLIPBOARD");
            if(!ssc_commands::attached)text(266,595,L"Unavailable on this game version",muted,false,13);
        } else if(settings_page==34) {
            text(266,111,L"CHAT SPEECH",ink,true);toggle(1800,986,106,ssc_chat_tts::settings.enabled);
            auto voices=ssc_chat_tts::speech().voices();std::wstring label=L"Loading local voices";if(!voices.empty())label=voices[size_t(ssc_chat_tts::voice_choice)%voices.size()].label;if(ssc_chat_tts::backend==1){label=L"Piper voice";for(const auto& model:ssc_piper::assets().snapshot().models)if(model.id==ssc_chat_tts::piper_voice)label=ssc_piper::wide(model.label);}
            button(1802,266,170,610,42,label.c_str());button(1803,892,170,190,42,L"PREVIEW");
            auto speech_slider=[&](int id,int y,const wchar_t* label,int value,int low){text(266,y+12,label);controls.push_back({id,550,y,390,42,true});rectangle(560,y+20,350,6,muted);int knob=560+int(std::lround(350.f*(value-low)/(200-low)));rectangle(560,y+20,knob-560,6,cyan);rectangle(knob-6,y+10,12,26,keyboard_focus==id?ink:cyan);text(950,y+12,(std::to_wstring(value)+L"%").c_str(),cyan);};
            speech_slider(1804,230,L"VOLUME",ssc_chat_tts::volume,0);
            speech_slider(1805,296,L"SPEED",ssc_chat_tts::speed_percent,50);
            text(266,374,L"ANNOUNCEMENTS");toggle(1806,986,362,ssc_chat_tts::settings.system);
            text(266,440,L"READ OWN MESSAGES");toggle(1807,986,428,ssc_chat_tts::settings.own);
            text(266,506,L"READ SENDER NAMES");toggle(1808,986,494,ssc_chat_tts::settings.read_names);
            button(1809,266,568,330,42,L"STOP SPEECH / CLEAR");button(1810,612,568,470,42,L"NEURAL VOICES / IMPORT");
            text(266,630,ssc_chat::widen(ssc_chat_tts::source_status).c_str(),muted,false,13);
            text(266,650,ssc_chat::widen(ssc_chat_tts::speech().status()).c_str(),muted,false,13);
        } else if(settings_page==35) {
            text(266,111,L"LOCAL NEURAL VOICES",ink,true);
            auto state=ssc_piper::assets().snapshot();bool norman=std::any_of(state.models.begin(),state.models.end(),[](const auto& v){return v.id=="norman";});
            text(266,171,state.ready?L"Piper engine installed":L"Optional engine: 73 MB. Norman voice: 64 MB.",muted,false,14);
            button(1812,266,216,390,42,norman?L"USE NORMAN":state.ready?L"DOWNLOAD NORMAN - 64 MB":L"DOWNLOAD NORMAN - 137 MB",ssc_chat_tts::backend==1&&ssc_chat_tts::piper_voice=="norman",!state.busy);
            button(1811,672,216,410,42,L"USE WINDOWS (DAVID)",ssc_chat_tts::backend==0);
            button(1814,266,284,390,42,L"IMPORT PIPER MODEL",false,state.ready&&!state.busy);
            button(1816,672,284,410,42,state.ready?L"VERIFY / REPAIR ENGINE":L"DOWNLOAD ENGINE - 73 MB",false,!state.busy);
            const ssc_piper::Model* selected=nullptr;for(const auto& model:state.models)if(model.id==ssc_chat_tts::piper_voice)selected=&model;
            button(1815,266,358,610,42,selected?ssc_piper::wide(selected->label).c_str():L"NO PIPER VOICE SELECTED",false,!state.models.empty());
            button(1817,892,358,190,42,L"USE VOICE",ssc_chat_tts::backend==1,selected!=nullptr);
            text(266,432,L"SPEAKER",muted,false,15);button(1818,800,418,280,38,(std::to_wstring(ssc_chat_tts::piper_speaker+1)+L" / "+std::to_wstring(selected?selected->speakers:1)).c_str(),false,selected&&selected->speakers>1);
            text(266,484,L"Import an .onnx model and matching .onnx.json. Limit: 256 MiB.",muted,false,13);
            text(266,516,L"Runs locally on your CPU.",muted,false,13);
            if(state.busy){button(1813,266,560,260,40,L"CANCEL DOWNLOAD");if(state.total){auto percent=std::min(uint64_t(100),state.done*100/state.total);text(552,572,(std::to_wstring(percent)+L"%").c_str(),cyan,false,18);}}
            else button(1819,266,560,330,40,L"OPEN VOICE FOLDER",false,!state.models.empty());

            text(266,634,ssc_piper::wide(state.message).c_str(),muted,false,12);
        } else if(settings_page==5) {
            text(266,111,L"DISCORD PRESENCE",ink,true);toggle(83,986,106,rpc_requested);
            auto connection=presence_supported?ssc_rpc::status():std::wstring(L"Unavailable on this game version");text(266,168,connection.c_str(),cyan);
            rectangle(266,212,820,130,RGB(16,37,62));text(282,226,L"ACTIVITY PREVIEW",muted,false,13);
            auto wide=[](const std::string& value){int n=MultiByteToWideChar(CP_UTF8,0,value.data(),int(value.size()),nullptr,0);std::wstring out(n,0);MultiByteToWideChar(CP_UTF8,0,value.data(),int(value.size()),out.data(),n);return out;};
            auto details=wide(rpc_preview.details),state=wide(rpc_preview.state);
            text(282,266,details.c_str(),ink,false,14);text(282,306,state.c_str(),muted,false,14);
            text(266,388,L"SHOW ELAPSED TIME",ink);toggle(84,986,378,rpc_timer);
            text(266,444,L"SHOW SSC RATING WHEN RANKED",ink);toggle(85,986,434,rpc_rating);

        } else if(settings_page==7){
            text(266,111,L"UPDATE AVAILABLE",ink,true);
            text(266,180,ssc_update::message.c_str(),cyan);
            text(266,238,L"Download, install and restart Skillshot City.",muted);
            button(161,266,308,340,48,ssc_update::action_label(),true,ssc_update::available()&&(rpc_preview.phase==1||!presence_supported));
            button(1,630,308,180,48,L"LATER");
        } else if(settings_page==9){
            text(266,111,L"MISC",ink,true);int first=option_list(8,3);
            for(int visible=0;visible<3;++visible){int item=first+visible-1,y=168+visible*150;rectangle(266,y,820,138,RGB(16,37,62));
             if(item==-1){
                text(282,y+18,L"SPECTATING");
                button(2535,869,y+9,195,36,L"SETTINGS");
                text(282,y+64,L"Better Spectating",ink,false,15);
                toggle(2534,494,y+50,ssc_cup_observer::better_spectating);
                text(673,y+64,L"Share my HUD data",ink,false,15);
                toggle(2530,978,y+50,ssc_cup_observer::share_requested);
                text(282,y+111,ssc_cup_observer::status,muted,false,12);
             }
             else if(item==0){text(282,y+18,L"HUD HOVER FADE");toggle(192,978,y+9,ssc_hud::hover_fade);text(282,y+68,L"Fade HUD elements near your cursor.",muted,false,14);}
             else if(item==1){text(282,y+18,L"READY SKILL PULSE");toggle(193,978,y+9,ssc_cooldown::settings.enabled);text(282,y+58,L"Restore the health / skill HUD when a cooldown ends.",muted,false,14);button(197,282,y+88,210,38,L"1 SECOND",ssc_cooldown::settings.duration_ms==1000);button(198,508,y+88,210,38,L"1.5 SECONDS",ssc_cooldown::settings.duration_ms==1500);button(199,734,y+88,210,38,L"2.5 SECONDS",ssc_cooldown::settings.duration_ms==2500);}
             else if(item==2){text(282,y+18,L"GERI CHALLENGE");toggle(570,978,y+9,ssc_geri::enabled.load());text(282,y+68,ssc_geri::attached?L"Hide the skill draft and syringe selection panel.":L"Unavailable for this game build.",muted,false,14);text(282,y+102,L"UI only; challenge rules are not enforced.",muted,false,12);}
             else if(item==3){text(282,y+18,L"HIDE CROSSHAIR");toggle(586,978,y+9,ssc_creator::hide_crosshair.load());text(282,y+68,L"Hide your crosshair for captures.",muted,false,14);}
             else if(item==4){text(282,y+18,L"RESPECT ANONYMOUS MODE");toggle(3400,978,y+9,ssc_privacy::respect.load());text(282,y+60,L"Pause identifying mod features when the game hides your name.",muted,false,14);text(282,y+96,ssc_privacy::status(),cyan,false,12);}
             else if(item==6){text(282,y+18,L"CUSTOM LOADING TIPS");toggle(1950,978,y+9,ssc_loading_tips::enabled.load());text(282,y+60,L"Add community loading tips.",muted,false,14);}
             else if(item==5){text(282,y+18,L"CAPTURE UPLOADS");text(282,y+58,L"Capture uploads stay held after anonymity until resumed.",muted,false,14);button(3402,282,y+88,320,36,L"RESUME HELD UPLOADS",false,!ssc_privacy::blocked()&&ssc_privacy::uploads_held.load());}
            }
        } else if(settings_page==44){
            text(266,111,L"SPECTATING",ink,true);
            button(13,866,106,220,38,L"< MISC");
            text(282,174,L"Better Spectating",ink,false,16);
            toggle(2534,978,162,ssc_cup_observer::better_spectating);
            text(282,211,L"Use the game HUD data available for the followed player.",muted,false,13);
            text(282,265,L"Share my HUD data",ink,false,16);
            toggle(2530,978,253,ssc_cup_observer::share_requested);
            text(282,302,L"Share your match alias and HUD with an authorized commentator during a rehearsal.",muted,false,13);
            if(ssc_cup_observer::tint_supported){
                text(282,356,L"Low-health tint",ink,false,15);
                toggle(2532,456,344,ssc_cup_observer::low_hp_tint);
            }
            if(ssc_cup_observer::spectator_labels_supported){
                text(669,356,L"Spectating label",ink,false,15);
                toggle(2533,978,344,!ssc_cup_observer::ssc_cup_hide_banner);
            }
#ifndef SSC_CUP_PARTICIPANT_ONLY
            text(282,440,L"SUPER SPECTATOR",ink,true,18);
            if(ssc_cup_observer::access_active())toggle(2537,978,425,ssc_cup_observer::commentator_enabled);
            else button(2537,978,425,94,36,L"LOCKED",false,false);
            button(2536,282,482,268,38,L"VERIFY PRIVATE ACCESS",false,
                   ssc_cup_observer::access_state!=ssc_cup_observer::AccessState::verifying);
            text(574,493,ssc_cup_observer::access_label(),muted,false,13);
            if(ssc_cup_observer::current.allow_rehearsal) {
                text(282,572,L"Allow non-Cup test lobby",ink,false,15);
                toggle(2531,978,558,ssc_cup_observer::test_override);
            }
#endif
        } else if(settings_page==30){
            text(266,111,L"FLASHBANG",ink,true);
            text(282,204,L"FLASH REPLACEMENT",ink,false,18);toggle(1200,978,190,ssc_dark_flash::enabled.load());
            button(1202,282,270,250,42,L"BLACK",ssc_flash_image::mode.load()==0);
            button(1203,550,270,250,42,L"IMAGE",ssc_flash_image::mode.load()==1,ssc_flash_image::ready());
            button(1204,282,340,350,42,L"CHOOSE IMAGE");
            text(282,410,L"Stretched to fill the screen. No transparent images.",muted,false,14);
            text(282,446,L"Native flash strength and fade timing are preserved.",muted,false,14);
            if(!ssc_flash_image::status.empty())text(282,505,ssc_flash_image::status.c_str(),cyan,false,14);
        } else if(settings_page==28){
            text(266,111,L"MATCH SUMMARY",ink,true);
            text(282,204,recording_requested?L"RECORDING ON":L"RECORDING OFF",recording_requested?cyan:muted);button(15,710,190,330,44,L"RECORDING SETTINGS");
            text(282,258,L"Enable Recording before the match starts.",muted,false,15);

            button(1003,282,338,330,44,L"OPEN POST-GAME REPORT",false,presence_supported&&rpc_preview.phase==1&&!ssc_postgame::busy.load());
            button(1113,630,338,330,44,L"LAST SAVED MATCH",false,presence_supported&&rpc_preview.phase==1&&!ssc_review_history::busy.load());
            text(282,412,L"USE GAME API",ink,false,16);toggle(1125,978,402,ssc_review_online::requested);
            text(282,452,L"Fetch match results and rating comparisons; scoring stays local.",muted,false,13);
            if(ssc_advisor::private_access()){
                text(282,492,L"SHARE EXTENDED DRAFT RESEARCH",muted,false,13);toggle(1002,978,480,ssc_training::enabled);
            }
            button(1107,282,550,540,40,postgame_binding?L"PRESS KEY (ESC CANCEL)":(L"SUMMARY KEY: "+key_label(postgame_hotkey)).c_str());button(1108,838,550,202,40,L"RESET KEY");
            button(1301,282,606,330,40,L"PASTE SUMMARY CODE");if(!postgame_share_status.empty())text(282,661,ssc_chat::widen(postgame_share_status).c_str(),cyan,false,12);
        } else if(settings_page==26){
            text(266,111,L"DRIVING",ink,true);
            text(282,204,L"CAMERA-RELATIVE CONTROLS");toggle(981,978,195,ssc_vehicle::enabled.load());
            text(282,272,L"Experimental: singleplayer only.",muted);
            text(282,330,L"Steer relative to the camera. Driver only.",muted,false,15);



            if(!ssc_vehicle::attached)text(282,526,L"Unavailable on this game version",muted,false,14);
        } else if(settings_page==25){
            text(266,111,L"FREECAM PHOTO",ink,true);button(585,850,106,236,38,L"< FREECAM");
            text(282,204,L"PHOTO FREEZE");toggle(963,978,195,ssc_freecam::photo_enabled);
            text(282,254,L"Pause the game while moving the camera.",muted,false,13);
            text(282,286,L"Requires single-player Freecam.",muted,false,13);
            text(282,350,L"FREEZE KEY");{std::wstring key=ssc_freecam::photo_key>=VK_F1&&ssc_freecam::photo_key<=VK_F12?L"F"+std::to_wstring(ssc_freecam::photo_key-VK_F1+1):std::wstring(1,wchar_t(ssc_freecam::photo_key));button(964,600,337,430,40,photo_binding?L"PRESS KEY (ESC CANCEL)":key.c_str());}
            text(282,420,L"Press again to resume. Leaving Freecam always resumes.",muted,false,13);
            button(990,282,450,748,40,L"LOCATION CAPTURE");
            text(282,520,L"HIDE SHADOWS IN FREECAM",muted,false,16);toggle(967,978,510,ssc_freecam::hide_shadows);
            text(282,590,L"HIDE ALL GUI",muted,false,16);toggle(999,978,580,ssc_freecam::hide_all_gui);
        } else if(settings_page==27){
            text(266,111,L"LOCATION CAPTURE",ink,true);button(962,850,106,236,38,L"< PHOTO");
            text(282,195,L"SAVE STILL + LOOK-AROUND",ink,false,18);
            text(282,240,L"Single-player 3D Freecam only. Simulation pauses briefly.",muted,false,13);
            text(282,275,L"Saves locally. Sending is opt-in and starts off each launch.",muted,false,13);
            {int binding=ssc_freecam::capture_key;std::wstring key=binding>=VK_F1&&binding<=VK_F12?L"F"+std::to_wstring(binding-VK_F1+1):std::wstring(1,wchar_t(binding));button(991,282,320,748,40,capture_binding?L"PRESS KEY (ESC CANCEL)":(L"CAPTURE KEY: "+key).c_str());}
            button(992,282,390,350,40,L"OPEN CAPTURE FOLDER");button(3303,646,390,384,40,L"RETRY LAST UPLOAD",false,!ssc_freecam::capture::writer().busy);
            button(3300,282,445,350,36,L"GET UPLOAD CODE");button(3301,646,445,384,36,L"PASTE UPLOAD CODE");
            text(282,500,L"SEND NEW F9 CAPTURES FOR REVIEW",muted,false,14);toggle(3302,978,490,ssc_capture_upload::enabled.load());
            text(282,540,ssc_capture_upload::message(),muted,false,12);
            text(282,564,L"Limit: 20 captures per day. Submissions are reviewed.",muted,false,12);
            button(3304,282,582,270,36,L"CLEAR UPLOAD CODE");
            text(282,634,(L"FLOOR CLEARANCE: "+std::to_wstring(int(ssc_freecam::eye_height))).c_str(),muted,false,13);button(994,850,620,80,36,L"-");button(995,950,620,80,36,L"+");
        } else if(settings_page==45){
            auto& s=ssc_fp::settings;
            text(266,111,L"FIRST PERSON",ink,true);button(10,866,106,220,38,L"< MODULES");
            text(274,177,L"Enabled",ink,false,16);toggle(2200,356,165,ssc_fp::enabled);
            text(470,177,L"Smooth walk",ink,false,16);toggle(2231,598,165,s.smooth_walk);
            text(710,177,L"Horizon",ink,false,16);toggle(2232,790,165,s.horizon);
            button(2203,896,165,190,38,fp_binding?L"PRESS F-KEY / ESC":(L"TOGGLE    F"+std::to_wstring(s.key-VK_F1+1)).c_str());
            auto slider=[&](int id,int y,const wchar_t* label,const wchar_t* suffix){
                auto r=fp_slider(id);
                text(280,y+12,label);controls.push_back({id,550,y,390,42,true});
                int k=560+int(std::lround(350.f*(r.value-r.lo)/(r.hi-r.lo)));
                rectangle(560,y+19,350,6,muted);if(k>560)rectangle(560,y+19,k-560,6,cyan);
                rectangle(k-6,y+9,12,26,keyboard_focus==id?ink:cyan);
                text(965,y+12,(std::to_wstring(r.value)+suffix).c_str(),cyan);
            };
            slider(2210,207,L"Horizontal FOV",L" deg");
            slider(2215,247,L"Draw distance",L"%");
            slider(2211,287,s.separate?L"Horizontal sens.":L"Mouse sensitivity",L"%");
            text(280,339,L"Separate Y sensitivity",ink,false,16);toggle(2202,545,327,s.separate);
            text(699,339,L"Hide shadows",ink,false,16);toggle(2230,977,327,s.hide_shadows);
            if(s.separate)slider(2212,365,L"Vertical sens.",L"%");
            slider(2213,405,L"Crosshair size",L" px");slider(2214,445,L"Center gap",L" px");
            text(280,500,L"Crosshair color");const wchar_t* colors[]={L"WHITE",L"GREEN",L"CYAN",L"GOLD"};
            for(int i=0;i<4;i++)button(2220+i,555+i*130,490,122,38,colors[i],s.color==i);
            text(280,545,L"Held model",ink,false,16);toggle(2224,545,535,s.show_item);
            text(699,545,L"Hitmarker",ink,false,16);toggle(2225,977,535,s.show_hits);
            text(280,592,L"Shot motion",ink,false,16);toggle(2226,545,582,s.animate);
            text(699,592,L"Soften glare",ink,false,16);toggle(2227,977,582,s.soften);
            button(2228,280,624,358,36,s.ads==1?L"HOLD ADS   RIGHT MOUSE":s.ads==2?L"HOLD ADS   MIDDLE MOUSE":L"HOLD ADS   OFF");
            text(699,633,L"Dynamic crosshair",ink,false,16);toggle(2229,977,622,s.dynamic);
            text(280,148,L"Ctrl frees the skill cursor. Alt or throwable ADS switches to overhead aim.",muted,false,12);
        } else if(settings_page==24){
            text(266,111,L"FREECAM",ink,true);button(962,610,106,220,38,L"PHOTO SETTINGS");button(587,850,106,236,38,L"< MISC");
            button(592,282,190,230,38,L"PAN",!ssc_freecam::fly,!ssc_freecam::capture::session.active());button(593,528,190,250,38,L"3D FREECAM",ssc_freecam::fly&&!ssc_freecam::fps,!ssc_freecam::capture::session.active());button(993,794,190,236,38,L"3D + FLOOR",ssc_freecam::fps,!ssc_freecam::capture::session.active()&&ssc_freecam::ground_supported);
            button(588,282,244,400,40,ssc_freecam::pending_since?L"CANCEL REQUEST":ssc_freecam::state.active?L"EXIT FREECAM":L"ENTER FREECAM",ssc_freecam::state.active,true);
            text(282,298,ssc_freecam::fly?L"Mouse: look. W / S: forward / back. A / D: strafe.":L"WASD / arrows: pan. Scroll: zoom. Shift + scroll: fine zoom.",muted,false,12);
            text(282,325,ssc_freecam::fps?L"Space / Shift: up / down. Terrain floor limit. Scroll: lens zoom.":ssc_freecam::fly?L"Space / Shift: up / down. Scroll: move. Shift + scroll: fine.":L"Multiplayer: dead or spectating. Single-player: unrestricted.",muted,false,12);
            text(282,352,(L"Escape: exit camera. "+menu_key_label()+L": menu. Alt-tab retains your view.").c_str(),muted,false,12);
            text(282,405,L"HIDE HUD",muted,false,14);toggle(589,460,395,ssc_freecam::hide_hud);text(600,405,L"HIDE VERSION / FPS / PING",muted,false,12);toggle(966,978,395,ssc_freecam::hide_diagnostics);
            text(282,453,L"SPEED (UNITS / SEC)",muted,false,12);text(490,453,std::to_wstring(int(ssc_freecam::selected_speed())).c_str(),cyan,false,14);
            controls.push_back({599,550,430,480,44,true});rectangle(560,455,460,6,muted);{int knob=560+int(460*(ssc_freecam::selected_speed()-30)/(ssc_freecam::speed_limit()-30));rectangle(560,455,knob-560,6,cyan);rectangle(knob-6,445,12,26,keyboard_focus==599?ink:cyan);}
            text(282,494,L"Drag or click, then use arrow keys for fine adjustments.",muted,false,12);
            text(282,543,L"SLOW MOVEMENT",muted,false,14);
            {std::wstring key=ssc_freecam::slow_key>=VK_F1&&ssc_freecam::slow_key<=VK_F12?L"F"+std::to_wstring(ssc_freecam::slow_key-VK_F1+1):std::wstring(1,wchar_t(ssc_freecam::slow_key));button(960,530,530,260,36,slow_binding?L"PRESS KEY (ESC CANCEL)":key.c_str());}
            button(961,806,530,224,36,ssc_freecam::slow_toggle?L"TOGGLE":L"HOLD");
            text(282,596,L"DRAW DISTANCE (UNITS)",muted,false,12);
            {constexpr int distances[]={1000,2000,4000,8000,0};const wchar_t* labels[]={L"1,000",L"2,000",L"4,000",L"8,000",L"FULL"};for(int i=0;i<5;++i)button(594+i,530+110*i,582,100,32,labels[i],ssc_freecam::draw_distance==distances[i],ssc_freecam::fly);}
            text(282,636,(GetTickCount64()<ssc_freecam::notice_until)?ssc_freecam::entry_status:L"Draw distance controls scenery range, not texture resolution.",muted,false,12);
        } else if(settings_page==13){
            text(266,111,L"CREDITS",ink,true);
            text(282,204,L"bencelot",cyan,true);text(282,248,L"Skillshot City developer.",muted,false,14);
            text(282,326,L"Epiano7",cyan,true);text(282,370,L"SSC Mod Menu developer",muted,false,14);
            text(282,448,L"SSC Discord community",cyan,true);
            text(282,492,L"To everyone in the SSC Discord who provided feedback",muted,false,14);
            text(282,523,L"during early module development, thank you!",muted,false,14);
            button(276,282,572,360,38,L"discord.gg/skillshotcity");
            button(1970,670,572,360,38,L"MORE PEOPLE");
        } else if(settings_page==20){
            text(266,111,L"PERSONAL STATISTICS",ink,true);
            button(601,926,108,160,38,L"REFRESH",false,!ssc_stats::reader().busy.load());
            button(602,266,166,300,38,ssc_chat::widen(ssc_stats::classes[size_t(statistics_class)]).c_str());
            button(608,776,166,310,38,L"VIEW RUN GRAPHS");
            auto report=ssc_stats::snapshot();auto summary=ssc_stats::summarize(*report,statistics_class);
            auto row=[&](int y,const wchar_t* label,const std::wstring& value){rectangle(266,y,820,49,RGB(16,37,62));text(282,y+15,label,ink,false,14);text(int(1070-text_width(value.c_str(),14)),y+15,value.c_str(),cyan,false,14);};
            row(228,L"Recorded rounds",std::to_wstring(summary.observed));
            row(281,L"Complete rounds",std::to_wstring(summary.complete));
            wchar_t avg[48];swprintf(avg,48,L"%.2f",summary.average.value_or(0));
            row(334,L"Average ending level",summary.average?avg:L"Unavailable");
            row(387,L"Most played class",ssc_chat::widen(summary.most_played.empty()?"Unavailable":summary.most_played));
            row(440,L"Ending level samples",std::to_wstring(summary.level_samples));
            if(ssc_stats::reader().busy)text(282,520,L"Reading recordings...",muted,false,13);
            if(!report->error.empty())text(282,557,ssc_chat::widen(report->error).c_str(),muted,false,12);
        } else if(settings_page==12){
            text(266,111,L"LOCAL RECORDING",ink,true);
            text(266,200,L"RECORDING");toggle(270,520,190,recording_requested);
            button(271,646,190,420,44,L"OPEN RECORDINGS FOLDER");
            const wchar_t* statuses[]={L"Stopped",L"Recording locally",L"Unable to write recording",L"Storage limit reached",L"Starting",L"Stopping",L"Waiting for an active BR round"};text(266,267,statuses[std::min(6u,ssc_record::state().status.load())],cyan);
            text(266,318,L"Records stats, builds and match reports.",muted,false,14);
            text(266,356,L"Enable before joining a match.",muted,false,14);
            button(600,266,422,400,44,L"VIEW PERSONAL STATISTICS");button(997,682,422,384,44,L"POST-GAME SUMMARY");
        } else if(settings_page==11){
            text(266,111,L"WEAPON LAB",ink,true);
            if(ssc_lab::weapons.empty())text(266,157,ssc_lab::status.c_str(),muted,false,14);
            button(204,914,105,172,38,L"REFRESH");
            button(230,266,190,194,38,L"CALCULATOR",ssc_lab::tab==0);
            button(231,470,190,204,38,L"WEAPON STATS",ssc_lab::tab==1);
            button(232,684,190,210,38,L"TARGET SETUP",ssc_lab::tab==2);
            button(233,904,190,182,38,L"INFO",ssc_lab::tab==3);
            if(ssc_lab::tab==3){
                text(282,265,L"Select a weapon for Player A and Player B.",ink,false,15);

                text(282,356,L"PLAY DUEL runs shots and reloads until someone wins.",ink,false,14);
                text(282,396,L"Target Setup sets both players' starting health and shield.",muted,false,13);
                text(282,447,L"MISS adds a chance for each projectile to miss.",ink,false,14);
                text(282,487,L"REROLL MISSES tries a different pattern of hits and misses.",muted,false,13);
                text(282,538,L"Weapon Stats compares up to four weapons; blue marks the best values.",muted,false,12);
                text(282,588,L"Estimates exclude travel, recovery and automatic perk effects.",muted,false,12);
            }
            if(!ssc_lab::weapons.empty()&&ssc_lab::tab!=3){
                auto number=[](double v,const wchar_t* unit=L""){if(!std::isfinite(v))return std::wstring(L"Not modeled");wchar_t b[80];swprintf(b,80,std::abs(v-std::round(v))<.0001?L"%.0f%ls":L"%.2f%ls",v,unit);return std::wstring(b);};
                if(ssc_lab::tab==2){
                    const wchar_t* labels[]={L"MAX HEALTH",L"CURRENT HEALTH",L"SHIELD",L"DAMAGE %",L"RELOAD TIME %"};
                    const int fields[]={0,2,1,3,4};
                    const int values[]={int(ssc_lab::target.max_health),int(ssc_lab::target.health),int(ssc_lab::target.shield),ssc_lab::damage_percent,ssc_lab::reload_percent};
                    for(int row=0;row<5;++row){int field=fields[row];text(282,255+row*49,labels[row],muted,false,13);auto value=ssc_lab::editing==field?ssc_lab::edit_buffer+L"_":std::to_wstring(values[row]);
                        if(field<=2){int lo=field==1?0:1,hi=field==0?1000:field==1?200:int(ssc_lab::target.max_health);int v=field==1?int(std::lround(100*ssc_lab::target.shield/ssc_lab::target.max_health)):values[row];
                            if(field==1)value=std::to_wstring(int(std::lround(ssc_lab::target.shield)))+L" ("+std::to_wstring(v)+L"%)";
                            text(580,242+row*49,value.c_str(),cyan,false,12);controls.push_back({250+field,580,243+row*49,260,44,true});rectangle(580,277+row*49,248,4,muted);int knob=580+int(248.f*(v-lo)/std::max(1,hi-lo));rectangle(knob-4,269+row*49,8,20,cyan);
                        }else editbox(250+field,580,243+row*49,260,38,ssc_lab::editing==field?ssc_lab::edit_buffer:std::to_wstring(values[row]),ssc_lab::editing==field);}
                    button(205,858,243,212,38,ssc_lab::guards?L"GUARDS":L"PLAYERS");
                    button(255,858,295,212,70,ssc_lab::allow_reload?L"RELOAD: ON":L"RELOAD: OFF",ssc_lab::allow_reload);
                    button(256,858,390,212,38,L"RESET TARGET");
                    text(282,511,ssc_lab::edit_error?L"Enter a value within range; current HP cannot exceed max HP.":L"Drag sliders or use Left / Right for one-step changes.",ssc_lab::edit_error?RGB(255,190,80):muted,false,12);
                    text(282,543,L"Health: 1-1,000. Shield: 0-200% of max health.",muted,false,12);
                    text(282,575,L"Modifiers are manual totals, not automatic perk or class effects.",muted,false,12);
                    text(282,608,L"No regeneration, travel time, armor, evasion or death-prevention perks.",muted,false,11);
                }else if(ssc_lab::tab==1){
                    const wchar_t* labels[]={L"DAMAGE / SHOT",L"FIRE RATE",L"MAGAZINE",L"RELOAD TIME",L"GAME DPS",L"DPS INCL. RELOADS"};
                    button(272,266,244,190,34,L"ADD WEAPON",false,ssc_lab::comparison_count<4);
                    button(273,266,284,190,30,L"REMOVE LAST",false,ssc_lab::comparison_count>2);
                    for(int row=0;row<6;++row)text(266,345+row*36,labels[row],muted,false,11);
                    double values[4][6]{};
                    for(int col=0;col<ssc_lab::comparison_count;++col){const auto& w=ssc_lab::weapons[ssc_lab::column(col)];auto m=ssc_lab::calculate(w,ssc_lab::guards);
                        double v[]={w.hit*(ssc_lab::guards?w.guard:1.f),double(w.rpm),double(w.magazine),w.reload,m.displayed_dps,m.sustained};std::copy(v,v+6,values[col]);}
                    int width=612/ssc_lab::comparison_count;
                    for(int col=0;col<ssc_lab::comparison_count;++col){int x=474+col*width;const auto& w=ssc_lab::weapons[ssc_lab::column(col)];
                        auto name=ssc_lab::wide_name(w.name);while(name.size()>1&&text_width((name+L"...").c_str(),11)>width-30)name.pop_back();if(name!=ssc_lab::wide_name(w.name))name+=L"...";
                        button(col<2?206+col:272+col,x,250,width-10,72,L"");text(x+14,263,name.c_str(),ink,false,11);auto suffix=ssc_lab::metadata(w);if(!suffix.empty())text(x+14,294,(L"("+suffix+L")").c_str(),cyan,false,10);
                        for(int row=0;row<6;++row){bool better=false,worse=false;double v=values[col][row];
                            for(int other=0;other<ssc_lab::comparison_count;++other)if(other!=col&&std::isfinite(v)&&std::isfinite(values[other][row])){double diff=(v-values[other][row])*(row==3?-1:1);better|=diff>1e-6;worse|=diff< -1e-6;}
                            bool best=better&&!worse;if(best)rectangle(x,337+row*36,width-10,31,RGB(24,76,116));
                            text(x+8,345+row*36,number(v,row==1?L" RPM":row==3?L" s":L"").c_str(),best?cyan:ink,false,12);}
                    }
                    text(266,581,L"Game DPS: firing damage rate. DPS incl. reloads: average over firing + reloads.",muted,false,11);
                    text(266,612,L"Blue marks best comparable values. Damage assumes every projectile hits.",muted,false,11);
                }else{
                    for(int col=0;col<2;++col){int x=266+col*418;const auto& w=ssc_lab::weapons[col?ssc_lab::right:ssc_lab::left];auto name=ssc_lab::label(w);button(206+col,x,247,402,44,name.c_str());
                        text(x+10,295,col?L"PLAYER B":L"PLAYER A",cyan,false,11);
                        auto& trial=ssc_lab::trials[col];size_t cursor=std::min(ssc_lab::shot_cursor[col],trial.shots.size());
                        float hp=ssc_lab::target.health,shield=ssc_lab::target.shield;double time=0;unsigned reloads=0;
                        if(cursor){auto& shot=trial.shots[cursor-1];time=shot.time;reloads=shot.reloads;}
                        auto& incoming=ssc_lab::trials[1-col];auto hits=std::min(ssc_lab::shot_cursor[1-col],incoming.shots.size());if(hits){hp=incoming.shots[hits-1].health;shield=incoming.shots[hits-1].shield;}
                        if(ssc_lab::duel_shown){hp=ssc_lab::duel_result.players[col].health;shield=ssc_lab::duel_result.players[col].shield;time=ssc_lab::duel_result.time;reloads=ssc_lab::duel_result.reloads[col];cursor=ssc_lab::duel_result.shots[col];}
                        text(x+10,318,(hp<=0?L"DEAD":L"HP "+number(hp)+L" / "+number(ssc_lab::target.max_health)).c_str(),hp<=0?RGB(255,80,80):ink,false,12);
                        auto visual=ssc_lab::duel_shown?ssc_lab::visual_target(ssc_lab::trials[1-col],ssc_lab::target,ssc_lab::duel_elapsed,ssc_lab::duel_visual_time):ssc_lab::Target{hp,shield,ssc_lab::target.max_health};
                        // Compact overhead-style bars, rather than the bottom HUD strip.
                        rectangle(x+10,337,380,9,RGB(12,26,39));rectangle(x+10,337,int(380*std::clamp(visual.health/ssc_lab::target.max_health,0.f,1.f)),9,RGB(0,237,105));
                        text(x+10,361,(L"SHIELD "+number(shield)+L" ("+std::to_wstring(int(std::lround(100*shield/ssc_lab::target.max_health)))+L"%)").c_str(),cyan,false,12);
                        rectangle(x+10,388,380,7,RGB(12,26,39));rectangle(x+10,388,int(380*std::clamp(visual.shield/std::max(1.f,ssc_lab::target.shield),0.f,1.f)),7,RGB(46,163,250));
                        if(auto reason=ssc_lab::exclusion(w))text(x+10,422,reason,RGB(255,190,80),false,11);
                        else{auto outcome=trial.killed?std::to_wstring(trial.shots.size())+L" shots  /  "+number(trial.shots.back().time,L" s"):trial.capped?L"Exceeds 10,000-shot limit":L"Not lethal within one magazine";
                            if(ssc_lab::duel_shown){bool reloading=cursor>0&&cursor<trial.shots.size()&&trial.shots[cursor].reloads>trial.shots[cursor-1].reloads;
                                text(x+10,417,hp<=0?L"DEAD":ssc_lab::duel_playing?(reloading?L"RELOADING":L"FIRING"):ssc_lab::duel_elapsed<ssc_lab::duel_complete.time?L"DUEL STOPPED":L"DUEL FINISHED",cyan,false,13);
                            }else text(x+10,417,outcome.c_str(),ink,false,13);
                            text(x+10,452,(L"Shot "+std::to_wstring(cursor)+L"   "+number(time,L" s")+L"   Reloads "+std::to_wstring(reloads)).c_str(),muted,false,11);
                            if(ssc_lab::duel_shown&&ssc_lab::duel_playing&&cursor>0&&cursor<trial.shots.size()&&trial.shots[cursor].reloads>trial.shots[cursor-1].reloads){
                                double start=trial.shots[cursor-1].time,end=trial.shots[cursor].time;float progress=float(std::clamp((time-start)/std::max(.001,end-start),0.,1.));
                                rectangle(x+10,486,380,5,RGB(12,26,39));rectangle(x+10,486,int(380*progress),5,cyan);
                            }
                            if(cursor&&!ssc_lab::duel_shown){auto& shot=trial.shots[cursor-1];text(x+10,483,(L"Last hit: "+number(shot.hp_damage)+L" HP / "+number(shot.shield_damage)+L" shield").c_str(),muted,false,11);}
                        }
                        button(240+col,x+10,521,176,36,col?L"FIRE AT A":L"FIRE AT B",false,!ssc_lab::duel_shown&&cursor<trial.shots.size());button(242+col,x+202,521,188,36,L"RESET SHOTS",false,cursor>0);
                        bool spread=ssc_lab::shotgun(w);button(244+col,x+10,568,180,36,L"SHOW RESULT",false,!ssc_lab::duel_shown&&!trial.shots.empty());button(262+col,x+202,568,100,36,spread?L"PELLETS":L"MISS",!spread&&ssc_lab::miss_enabled[col],!spread);button(264+col,x+310,568,80,36,(std::to_wstring(spread?ssc_lab::pellet_hit_percent[col]:ssc_lab::miss_percent[col])+L"%").c_str());
                    }
                    button(260,266,614,236,34,ssc_lab::duel_playing?L"STOP DUEL":L"PLAY DUEL",false,!ssc_lab::trials[0].shots.empty()&&!ssc_lab::trials[1].shots.empty());if(ssc_lab::miss_enabled[0]||ssc_lab::miss_enabled[1])button(261,514,614,220,34,L"REROLL MISSES");text(748,625,ssc_lab::duel_playing?L"DUEL IN PROGRESS":ssc_lab::duel_shown&&ssc_lab::duel_elapsed<ssc_lab::duel_complete.time?L"DUEL STOPPED":ssc_lab::duel_shown?(ssc_lab::duel_result.winner==2?L"EST. DRAW":ssc_lab::duel_result.winner==0?L"PLAYER A WINS":ssc_lab::duel_result.winner==1?L"PLAYER B WINS":L"NO WINNER / LIMIT"):L"",cyan,false,11);
                }
                if(ssc_lab::picker>=0){
                    controls.erase(std::remove_if(controls.begin(),controls.end(),[](const Control& c){return c.id>=200&&c.id<=275;}),controls.end());
                    rectangle(266,188,820,463,RGB(16,37,62));editbox(490,282,194,430,36,ssc_lab::query,true,L"Search weapons");
                    const wchar_t* sorts[]={L"NAME A-Z",L"FIRE RATE",L"GAME DPS"};button(208,730,194,220,36,sorts[ssc_lab::sort_mode]);button(209,966,194,104,36,L"CLOSE");
                    auto matches=ssc_lab::filtered();
                    for(size_t r=0;r<6&&ssc_lab::picker_page+r<matches.size();++r){auto idx=matches[ssc_lab::picker_page+r];auto label=ssc_lab::label(ssc_lab::weapons[idx]);button(220+int(r),282,247+int(r)*52,788,44,label.c_str(),idx==ssc_lab::column(ssc_lab::picker));}
                    if(matches.empty())text(282,265,L"No matching weapons",muted);
                    button(210,282,580,180,38,L"PREVIOUS",false,ssc_lab::picker_page>=6);button(211,478,580,180,38,L"NEXT",false,ssc_lab::picker_page+6<matches.size());
                }
            }
        } else if(settings_page==10){
            text(266,111,L"RESET HUD LAYOUT?",ink,true);
            text(266,194,L"Restore every HUD element's position and size?",muted);
            button(190,266,280,300,44,L"RESET HUD LAYOUT",true);
            button(191,586,280,180,44,L"CANCEL");
        } else if(settings_page==6){
            text(266,111,L"HUD EDITOR",ink,true);if(!ssc_hud::attached)text(266,160,L"Unavailable on this game version",RGB(247,191,83));toggle(86,986,106,ssc_hud::enabled);
            button(146,266,188,300,48,L"EDIT HUD",false,ssc_hud::attached);button(143,266,254,300,40,L"RESET LAYOUT");
        } else {
            text(266,111,L"ABOUT SSC MOD MENU",ink,true);
            text(266,157,ssc_version::label,cyan);
            text(266,203,L"Optional client-side features for Skillshot City.",muted);
            rectangle(266,255,820,118,RGB(16,37,62));
            text(282,273,L"GAME COMPATIBILITY");
            text(282,314,L"Modules checked independently at startup",muted);
            text(282,343,L"Changed dependencies pause only the affected modules.",muted);
            text(266,414,L"UPDATES");
            text(266,455,ssc_update::message.c_str(),muted,false,14);
            button(160,266,492,260,40,L"CHECK FOR UPDATES",false,!ssc_update::process&&(rpc_preview.phase==1||!presence_supported));
            button(161,542,492,340,40,ssc_update::action_label(),true,ssc_update::available()&&(rpc_preview.phase==1||!presence_supported));

            button(172,266,545,260,34,L"OPEN LOGS");
            text(266,605,L"Unofficial mod client. Not affiliated with the game developer.",muted,false,14);

        }
        rectangle(20,manager_footer_top,1080,1,RGB(38,65,101));if(save_failed)text(28,687,L"Could not save settings",RGB(247,191,83));
        if(settings_page==31||settings_page==35||settings_page==36||settings_page==39)button(1890,266,677,320,34,settings_page==31?L"< COLORS":settings_page==35?L"< CHAT SPEECH":settings_page==39?L"< CHAOS":L"< SOUNDS");
        button(5,862,677,226,34,L"<  QUICK MENU");
    }
    if(dropdown>=0){auto owner=std::find_if(controls.begin(),controls.end(),[](const Control& c){return c.id==dropdown;});if(owner!=controls.end()){int x=owner->x,w=std::max(owner->w,210),rows=std::min(8,int(dropdown_items.size())),first=std::clamp(dropdown_choice-rows/2,0,std::max(0,int(dropdown_items.size())-rows)),height=rows*32,y=owner->y+owner->h+3;if(y+height>panel_h-66)y=std::max(90,owner->y-height-3);w=std::min(w,panel_w-20-x);rectangle(x-2,y-2,w+4,height+4,cyan);for(int row=0;row<rows;++row){int i=first+row;button(1000+i,x,y+row*32,w,32,dropdown_items[i].c_str(),i==dropdown_choice);}}}

    if(credits_popup&&manager&&settings_page==13){
        controls.clear();edit_visuals.clear();rectangle(118,118,884,532,RGB(38,65,101));rectangle(120,120,880,528,RGB(17,35,57));
        text(146,141,L"MORE PEOPLE",ink,true);
        struct Credit {const wchar_t* name;const wchar_t* lines[4];};
        static const Credit people[]={
          {L"yari_check<3",{L"For testing out the Linux build and helping me suffer through",L"an Arch VM install",nullptr,nullptr}},
          {L"jyxalag",{L"For reviewing early builds and testing out the private access feature",nullptr,nullptr,nullptr}},
          {L"alsamandal",{L"For resisting against the Manga Recruit monopoly!",nullptr,nullptr,nullptr}},
          {L"ironmonkey808",{L"For giving great feedback and making a really cool SSC Starter Guide!",L"And for putting up with me joining his lobbies in the last 2 minutes",L"and winning",nullptr}},
          {L"chill",{L"For being a chill guy (and for giving some great suggestions)",nullptr,nullptr,nullptr}},
          {L"geri",{L"Founder of the Geri Challenge (fan-made challenge where",L"you aren't allowed to draft skills or use stims)",nullptr,nullptr}},
          {L"mang",{L"For answering a ton of questions I had as a new player and for their",L"work on a synergy chart (which is planned to be implemented in",L"the mod soon)",nullptr}},
          {L"deus",{L"For building my hatred for snipers so much that I always keep one",L"in my second weapon slot :D",nullptr,nullptr}},
          {L"RageMC",{L"For existing!",nullptr,nullptr,nullptr}}};
        for(int row=0;row<3;++row){int index=credits_page*3+row;if(index>=int(std::size(people)))break;int y=193+row*126;bool acid=std::wcscmp(people[index].name,L"alsamandal")==0;COLORREF name_color=std::wcscmp(people[index].name,L"yari_check<3")==0?RGB(199,0,255):std::wcscmp(people[index].name,L"ironmonkey808")==0?RGB(172,165,216):std::wcscmp(people[index].name,L"geri")==0?RGB(46,214,255):std::wcscmp(people[index].name,L"chill")==0?RGB(255,215,0):std::wcscmp(people[index].name,L"RageMC")==0?RGB(252,248,3):std::wcscmp(people[index].name,L"mang")==0?RGB(60,179,113):std::wcscmp(people[index].name,L"deus")==0?RGB(207,196,0):std::wcscmp(people[index].name,L"jyxalag")==0?RGB(239,191,4):cyan;text(146,y,people[index].name,name_color,true,20,acid?float(GetTickCount64()%6000)/6000.f:-1.f);for(int line=0;line<4&&people[index].lines[line];++line)text(146,y+33+line*23,people[index].lines[line],muted,false,14);}
        button(572,146,590,100,36,L"<",false,credits_page>0);button(573,260,590,100,36,L">",false,credits_page<2);
        auto page=std::to_wstring(credits_page+1)+L" / 3";text(390,599,page.c_str(),muted,false,14);button(571,794,590,180,36,L"CLOSE");
    }
    if(color_popup!=-2&&manager&&(settings_page==4||settings_page==32)){
        controls.clear();edit_visuals.clear();rectangle(398,178,324,406,RGB(38,65,101));rectangle(400,180,320,402,RGB(17,35,57));
        text(420,200,L"CHOOSE COLOR",ink,true,20);
        button(557,420,244,276,190,L"");button(558,420,454,276,22,L"");
        GdiFlush();auto data=static_cast<unsigned char*>(pixels);
        for(int band=0;band<2;++band){int x0=int(420*raster_scale),y0=int((band?454:244)*raster_scale),w=std::max(2,int(276*raster_scale)),h=std::max(2,int((band?22:190)*raster_scale));
            for(int y=0;y<h;++y)for(int x=0;x<w;++x){int px=x0+x,py=y0+y;if(px<0||py<0||px>=raster_w||py>=raster_h)continue;ssc_color::HSV hsv=picker_hsv;if(band){hsv.h=float(x)/(w-1);hsv.s=hsv.v=1;}else{hsv.s=float(x)/(w-1);hsv.v=1-float(y)/(h-1);}auto rgb=hsv.rgb();auto dest=data+(size_t(py)*raster_w+px)*4;dest[0]=rgb&255;dest[1]=(rgb>>8)&255;dest[2]=(rgb>>16)&255;dest[3]=255;}
        }
        int sx=420+int(picker_hsv.s*275),sy=244+int((1-picker_hsv.v)*189),hx=420+int(picker_hsv.h*275);
        rectangle(sx-4,sy-4,9,2,ink);rectangle(sx-4,sy+3,9,2,ink);rectangle(sx-4,sy-4,2,9,ink);rectangle(sx+3,sy-4,2,9,ink);rectangle(hx-1,451,3,28,ink);
        auto rgb=picker_value();rectangle(420,494,32,32,RGB((rgb>>16)&255,(rgb>>8)&255,rgb&255));editbox(556,466,490,230,40,picker_hex,picker_editing);
        button(553,420,540,132,32,L"DONE");button(554,566,540,130,32,L"CANCEL");
    }
    finish_canvas();
    if(auto_guide_visible()){
        GdiFlush();auto data=static_cast<unsigned char*>(pixels);
        panel_w=1440;
        rectangle(1132,100,284,514,RGB(8,21,41));rectangle(1132,100,284,46,RGB(18,41,72));rectangle(1132,146,284,2,cyan);
        text(1146,116,L"VARIABLE GUIDE",ink,false,17);button(347,1374,106,30,30,L"X",false,true,true);
        text(1146,167,L"Use {name} or [name]",muted,false,13);
        for(int row=0;row<5;++row){int i=auto_guide_page*5+row;if(i>=ssc_auto::selectable_variable_count)break;int y=205+row*68;text(1146,y,ssc_auto::variable_labels[i],ink,false,14);auto token=L"{"+ssc_chat::widen(ssc_auto::variables[i])+L"}";text(1146,y+21,token.c_str(),cyan,false,13);text(1146,y+42,ssc_auto::variable_details[i],muted,false,11);}
        button(460,1146,560,62,30,L"<",false,auto_guide_page>0);button(461,1338,560,62,30,L">",false,auto_guide_page<(ssc_auto::selectable_variable_count-1)/5);text(1225,569,(std::to_wstring(auto_guide_page+1)+L" / "+std::to_wstring((ssc_auto::selectable_variable_count+4)/5)).c_str(),muted,false,13);
        GdiFlush();int left=int(std::lround(1132*raster_scale)),right=int(std::lround(1416*raster_scale)),top=int(std::lround(100*raster_scale)),bottom=int(std::lround(614*raster_scale));
        for(int y=top;y<bottom;++y)for(int x=left;x<right;++x)data[(size_t(y)*raster_w+x)*4+3]=255;
    }
}
void paint_live_hud_toolbar(){
 prepare_canvas();if(!pixels)return;std::memset(pixels,0,raster_w*raster_h*4);controls.clear();edit_visuals.clear();rectangle(0,0,panel_w,panel_h,RGB(12,30,50));
 wchar_t label[128];const auto& a=ssc_hud::items[ssc_hud::selected];swprintf(label,128,L"%ls  %d%%",a.name,int(std::lround(a.scale*100)));text(12,10,label,cyan,false,16);
 text(12,42,ssc_hud::selected==ssc_hud::achievement_popup?L"Drag to move / Wheel or drag corner to resize / Esc done":L"Drag / wheel resize / Tab select / Esc done",muted,false,12);
 button(144,386,8,34,28,L"<");button(145,428,8,34,28,L">");button(148,474,8,168,28,L"RESET ITEM");button(147,654,8,94,28,L"DONE");finish_canvas();
}
void layout_panel(int width,int height) {
    if(ssc_hud::editing){panel_w=760;panel_h=68;float base=std::min(1.f,std::max(.1f,float(width-24)/panel_w));if(std::abs(raster_scale-base)>.00001f){raster_scale=base;dirty=true;}draw_scale=base;panel_x=int((width-panel_w*base)*.5f);panel_y=ssc_hud::items[ssc_hud::selected].y<.13f?int(height-panel_h*base-12):12;return;}

    panel_w=cosmetics_popup?960:auto_guide_visible()||statistics_graph_visible()?1440:manager?1120:640;panel_h=cosmetics_popup?600:statistics_graph_visible()?900:postgame_visible()?820:manager?720:update_popup?310:quick_height();
    float fit=std::min(float(width-40)/(auto_guide_visible()?1760:panel_w),float(height-40)/panel_h);
    float base=postgame_visible()?std::min(float(ui_scale)/100.f,std::max(.1f,fit*.78f)):std::min(float(ui_scale)/100.f,std::max(.1f,fit));float e=ease(visibility);
    if(std::abs(raster_scale-base)>.00001f){raster_scale=base;dirty=true;}
    draw_scale=base*(manager?(.88f+.12f*e):(.96f+.04f*e));
    panel_x=manager?int((width-(auto_guide_visible()?1120:panel_w)*draw_scale)*.5f):int(width-panel_w*draw_scale-24+(1-e)*24);
    panel_y=manager?int((height-panel_h*draw_scale)*.5f+(1-e)*18):int(40+(1-e)*12);
}

