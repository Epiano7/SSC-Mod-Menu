#include "build_version.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include "color_picker.h"
#include "privacy_native.h"
#include "anonymous_lobby.h"
#include <GL/gl.h>
#include <bcrypt.h>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <cstring>
#include "text_editor.h"
#include "sound_module.h"
#include "cosmetic_adapter.h"
#include "holiday_lights.h"
#include "beta_auth.h"
#include "cosmetics_access.h"
#include "presence_source.h"
#include "weapon_lab.h"
#include "local_recorder.h"
#include "recorder_source.h"
#include "challenge_modes.h"
#include "hud_editor.h"
#include "blind_display.h"
#include "dark_flash.h"
#include "geri_mode.h"
#include "creator_controls.h"
#include "freecam.h"
#include "draft_advisor.h"
#include "vehicle_adapter.h"
#include "quick_chat.h"
#include "auto_messages_source.h"
#include "tracking_recording.h"
#include "draft_training_source.h"
#include "statistics_reader.h"
#include "postgame_report.h"
#include "postgame_history.h"
#include "update_module.h"
#include "diagnostics.h"
#include "challenge_native.h"
#include "mirrored_controls.h"
#include "loading_tips.h"
#include "render_dispatch.h"
#include "planned_module_settings.h"
#include "kos_kill_tracking.h"
#include "achievement_notice.h"
#include "cup_observer.h"
#include "first_person_visuals.h"

namespace {
bool native_supported=false;
bool presence_supported=false;
#include "menu_ui.h"

void first_person_damage(int width,int height,uint64_t now){
    const auto& loss=ssc_fp::loss;
    float alpha=loss.opacity(now);
    if(alpha<=0)return;
    if(!canvas)prepare_canvas();
    auto& f=face(true);
    if(f.atlas.empty()||f.cap_height<=0)return;
    static GLuint atlas=0;
    static unsigned version=0;
    static const LocalFont* source=nullptr;
    if(!atlas)glGenTextures(1,&atlas);
    if(!atlas)return;
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,atlas);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    if(source!=&f||version!=f.revision){
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);
        glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,f.w,f.h,0,GL_LUMINANCE_ALPHA,GL_UNSIGNED_BYTE,f.atlas.data());
        source=&f;version=f.revision;
    }
    wchar_t label[32]{};swprintf(label,32,L"-%d HP",loss.amount);
    int size=std::clamp(height/69,12,34);
    float scale=size/f.cap_height,left=std::round((width-text_width(label,size))*.5f);
    float top=std::round(height*.82f-f.cap_top*scale);
    for(int shadow=1;shadow>=0;--shadow){
        float x=left+shadow*2,y=top+shadow*2;
        if(shadow)glColor4f(.05f,.01f,.04f,alpha);else glColor4f(1.f,.4f,.37f,alpha);
        glBegin(GL_QUADS);
        const bool tint=!shadow&&ssc_holiday::text_active();
        ssc_holiday::WordWave wave{label,size_t(lstrlenW(label)),ssc_holiday::text_phase()};
        size_t glyph_index=0;
        for(int c:label){
            auto index=glyph_index++;
            if(tint&&c){const auto rgb=wave.sample(index,.375f);glColor4f(rgb[0],rgb[1],rgb[2],alpha);}
            if(!c)break;
            if(c==' '){x+=size*.4f;continue;}
            if(c<f.start||c>f.end)continue;
            const auto& g=f.glyphs[c-f.start];float end=x+g.width*f.w*scale,bottom=y+g.height*f.h*scale;
            glTexCoord2f(g.u0,g.v0);glVertex2f(x,y);glTexCoord2f(g.u1,g.v0);glVertex2f(end,y);
            glTexCoord2f(g.u1,g.v1);glVertex2f(end,bottom);glTexCoord2f(g.u0,g.v1);glVertex2f(x,bottom);
            x=end;
        }
        glEnd();
    }
    glDisable(GL_TEXTURE_2D);
}


bool attach_sound() {
    auto base=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));auto dos=reinterpret_cast<IMAGE_DOS_HEADER*>(base);auto nt=reinterpret_cast<IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);auto dir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];const auto size=nt->OptionalHeader.SizeOfImage;
    auto module=GetModuleHandleW(L"openal32_x64.dll");auto buffer=module?GetProcAddress(module,"alBufferData"):nullptr;if(!buffer)return false;
    auto bind=[&](auto& value,const char* name){auto proc=GetProcAddress(module,name);static_assert(sizeof(value)==sizeof(proc));std::memcpy(&value,&proc,sizeof(value));return proc!=nullptr;};
    ssc_sound::original=reinterpret_cast<ssc_sound::BufferData>(buffer);ssc_sound_pool::buffer_data_original=ssc_sound::original;
    const bool random_ready=!ssc_sound_pool::prepared.empty()&&bind(ssc_sound_pool::gen_buffers,"alGenBuffers")&&bind(ssc_sound_pool::delete_buffers,"alDeleteBuffers")&&bind(ssc_sound_pool::play_original,"alSourcePlay")&&bind(ssc_sound_pool::stop_source,"alSourceStop")&&bind(ssc_sound_pool::source_i,"alSourcei")&&bind(ssc_sound_pool::get_source_i,"alGetSourcei")&&bind(ssc_sound_pool::delete_sources_original,"alDeleteSources")&&bind(ssc_sound_pool::current_context,"alcGetCurrentContext")&&bind(ssc_sound_pool::destroy_original,"alcDestroyContext");
    struct Hook{const char* name;uintptr_t expected,replacement;void** slot;};
    std::vector<Hook> hooks={{"alBufferData",reinterpret_cast<uintptr_t>(buffer),reinterpret_cast<uintptr_t>(ssc_sound::buffer_data),nullptr}};
    if(random_ready){hooks.push_back({"alGetSourcei",reinterpret_cast<uintptr_t>(ssc_sound_pool::get_source_i),reinterpret_cast<uintptr_t>(ssc_sound_pool::get_source_integer),nullptr});hooks.push_back({"alDeleteSources",reinterpret_cast<uintptr_t>(ssc_sound_pool::delete_sources_original),reinterpret_cast<uintptr_t>(ssc_sound_pool::delete_sources),nullptr});hooks.push_back({"alSourcei",reinterpret_cast<uintptr_t>(ssc_sound_pool::source_i),reinterpret_cast<uintptr_t>(ssc_sound_pool::source_integer),nullptr});hooks.push_back({"alDeleteBuffers",reinterpret_cast<uintptr_t>(ssc_sound_pool::delete_buffers),reinterpret_cast<uintptr_t>(ssc_sound_pool::delete_native_buffers),nullptr});hooks.push_back({"alSourcePlay",reinterpret_cast<uintptr_t>(ssc_sound_pool::play_original),reinterpret_cast<uintptr_t>(ssc_sound_pool::source_play),nullptr});hooks.push_back({"alcDestroyContext",reinterpret_cast<uintptr_t>(ssc_sound_pool::destroy_original),reinterpret_cast<uintptr_t>(ssc_sound_pool::destroy_context),nullptr});}
    if(dir.VirtualAddress>=size||dir.Size>size-dir.VirtualAddress)return false;
    for(size_t offset=0;offset+sizeof(IMAGE_IMPORT_DESCRIPTOR)<=dir.Size;offset+=sizeof(IMAGE_IMPORT_DESCRIPTOR)){
        auto d=reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base+dir.VirtualAddress+offset);if(!d->Name)break;
        if(d->Name>=size||!memchr(base+d->Name,0,size-d->Name))return false;
        if(_stricmp(reinterpret_cast<char*>(base+d->Name),"openal32_x64.dll"))continue;
        if(!d->OriginalFirstThunk)return false;
        for(size_t i=0;;++i){size_t nr=d->OriginalFirstThunk+i*8,ar=d->FirstThunk+i*8;if(nr+8>size||ar+8>size)return false;auto n=reinterpret_cast<IMAGE_THUNK_DATA64*>(base+nr),a=reinterpret_cast<IMAGE_THUNK_DATA64*>(base+ar);if(!n->u1.AddressOfData)break;if(IMAGE_SNAP_BY_ORDINAL64(n->u1.Ordinal))continue;auto rva=n->u1.AddressOfData;if(rva+2>=size||!memchr(base+rva+2,0,size-rva-2))return false;
         for(auto& hook:hooks)if(!strcmp(reinterpret_cast<char*>(base+rva+2),hook.name)){if(a->u1.Function!=hook.expected)return false;hook.slot=reinterpret_cast<void**>(&a->u1.Function);}
        }
    }
    if(std::any_of(hooks.begin(),hooks.end(),[](const Hook& h){return !h.slot;}))return false;
    size_t committed=0;
    for(auto& hook:hooks){DWORD protect=0;if(!VirtualProtect(hook.slot,8,PAGE_READWRITE,&protect))break;auto before=InterlockedCompareExchangePointer(hook.slot,reinterpret_cast<void*>(hook.replacement),reinterpret_cast<void*>(hook.expected));DWORD unused;VirtualProtect(hook.slot,8,protect,&unused);if(before!=reinterpret_cast<void*>(hook.expected))break;++committed;}
    if(committed!=hooks.size()){for(size_t i=0;i<committed;++i){auto& hook=hooks[i];DWORD protect;if(VirtualProtect(hook.slot,8,PAGE_READWRITE,&protect)){InterlockedCompareExchangePointer(hook.slot,reinterpret_cast<void*>(hook.expected),reinterpret_cast<void*>(hook.replacement));DWORD unused;VirtualProtect(hook.slot,8,protect,&unused);}}return false;}
    ssc_sound_pool::attached=random_ready;return true;
}

template<class T> T gl_proc(const char* name) {
    auto p=wglGetProcAddress(name);auto v=reinterpret_cast<intptr_t>(p);
    return (v==0||v==1||v==2||v==3||v==-1)?nullptr:reinterpret_cast<T>(p);
}
void upload_canvas_texture() {
    static GLuint allocated_texture=0;
    static int allocated_w=0,allocated_h=0;
    if(allocated_texture!=texture||allocated_w!=raster_w||allocated_h!=raster_h){
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,raster_w,raster_h,0,0x80E1,GL_UNSIGNED_BYTE,pixels);
        allocated_texture=texture;allocated_w=raster_w;allocated_h=raster_h;
    }else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,raster_w,raster_h,0x80E1,GL_UNSIGNED_BYTE,pixels);
}
void sample_performance(HWND window,ULONGLONG now){
    auto& recorder=ssc_record::state();
    static ssc_perf::FrameWindow sample;
    static ULONGLONG window_started=0,match_started=0;
    static double prior_frame_at=0;
    static bool prior_focus=false,prior_menu=false;
    static unsigned dropped_at=0;

    const bool enabled=recorder.enabled&&recorder.match_open;
    if(!enabled&&!ssc_perf::recording)return;
    const unsigned dropped=recorder.dropped.load();
    if(!enabled||!ssc_perf::recording||match_started!=recorder.match_started){
        sample={};
        prior_frame_at=0;
        window_started=now;
        match_started=recorder.match_started;
        dropped_at=dropped;
    }
    ssc_perf::recording=enabled;
    if(!enabled)return;

    const double frame_at=ssc_perf::clock_ms();
    if(prior_frame_at)
        sample.add(frame_at-prior_frame_at,prior_focus,prior_menu,ssc_perf::milliseconds,ssc_perf::calls,ssc_perf::overlay_times,now);
    ssc_perf::milliseconds.fill(0);
    ssc_perf::calls.fill(0);
    ssc_perf::overlay_times.fill(0);
    prior_frame_at=frame_at;
    prior_focus=GetForegroundWindow()==window;
    prior_menu=opened;
    if(!sample.frames||now-window_started<10000)return;

    ssc_perf::Scope emission(ssc_perf::diagnostics_emit);
    RECT client{};
    GetClientRect(window,&client);
    const auto& phase=sample.phase_ms;
    const auto named_phases=[](const ssc_perf::OverlayTimes& values){
        auto result=ssc_record::Json::object();
        for(size_t i=0;i<values.size();++i)if(values[i]>0)result[ssc_perf::overlay_phase_names[i]]=values[i];
        return result;
    };
    const auto describe_frames=[&](const auto& frames){
        auto result=ssc_record::Json::array();
        for(const auto& slow:frames){
            if(!slow.frame_ms)break;
            result.push_back({{"frame_ms",slow.frame_ms},{"overlay_ms",slow.overlay_ms},
                {"native_present_ms",slow.present_ms},{"shared_lookup_ms",slow.sharing_ms},
                {"native_draft_ms",slow.draft_ms},{"overlay_graphics_ms",slow.graphics_ms},
                {"focused",slow.focused},{"menu_open",slow.menu_open},
                {"ended_tick_ms",slow.ended_tick_ms},{"diagnostics_emit_ms",slow.diagnostics_ms},
                {"overlay_phase_ms",named_phases(slow.overlay_phases)}});
        }
        return result;
    };
    ssc_record::diagnostic({
        {"event","performance_sample"},{"timing_schema",2},{"window_ms",now-window_started},
        {"frames",sample.frames},{"focused_frames",sample.focused_frames},{"menu_frames",sample.menu_frames},
        {"average_fps",1000*sample.frames/sample.sum_ms},{"mean_frame_ms",sample.sum_ms/sample.frames},
        {"frame_p50_ms",sample.percentile(50)},{"frame_p95_ms",sample.percentile(95)},
        {"frame_p99_ms",sample.percentile(99)},{"max_frame_ms",sample.max_ms},
        {"frames_over_16_67ms",sample.over_16ms},{"frames_over_25ms",sample.over_25ms},
        {"frames_over_33ms",sample.over_33ms},{"frames_over_50ms",sample.over_50ms},
        {"frames_over_100ms",sample.over_100ms},{"slowest_frames",describe_frames(sample.slowest)},
        {"overlay_detail_version",1},{"sample_tick_ms",now},
        {"slowest_overlay_frames",describe_frames(sample.slowest_overlay)},
        {"overlay_phase_ms",named_phases(sample.overlay_phase_ms)},{"diagnostics_emit_ms",phase[ssc_perf::diagnostics_emit]},
        {"mod_overlay_ms",phase[ssc_perf::overlay]},{"native_present_ms",phase[ssc_perf::present]},
        {"overlay_graphics_ms",phase[ssc_perf::overlay_gl]},{"advisor_prepare_ms",phase[ssc_perf::advisor]},{"shared_lookup_ms",phase[ssc_perf::sharing]},
        {"kos_tracking_ms",phase[ssc_perf::kos]},{"achievements_ms",phase[ssc_perf::achievements]},
        {"match_tracker_ms",phase[ssc_perf::tracker]},{"native_draft_ms",phase[ssc_perf::draft]},
        {"fp_world_ms",phase[ssc_perf::fp_world]},{"fp_drive_ms",phase[ssc_perf::fp_drive]},
        {"fp_weapon_ms",phase[ssc_perf::fp_weapon]},{"fp_mesh_ms",phase[ssc_perf::fp_mesh]},
        {"fp_world_passes",sample.phase_calls[ssc_perf::fp_world]},{"fp_drive_passes",sample.phase_calls[ssc_perf::fp_drive]},
        {"fp_weapon_passes",sample.phase_calls[ssc_perf::fp_weapon]},{"fp_mesh_redraws",sample.phase_calls[ssc_perf::fp_mesh]},
        {"timed_calls",sample.phase_calls},{"recorder_drops",dropped>=dropped_at?dropped-dropped_at:dropped},
        {"client_width",client.right-client.left},{"client_height",client.bottom-client.top},
        {"focused",prior_focus},{"menu_open",prior_menu},{"advisor_attached",ssc_advisor::attached},
        {"advisor_enabled",ssc_advisor::enabled},{"shared_receive",shared_receive},{"shared_publish",shared_publish},
        {"random_drafts",ssc_challenge::random.enabled},{"blind_drafts",ssc_challenge::blind()}
    });
    sample={};
    window_started=now;
    dropped_at=dropped;
}
void render(HDC dc) {
    HWND window=WindowFromDC(dc); HGLRC context=wglGetCurrentContext();
    if(!window||!context) return;
    const float native_flash=ssc_dark_flash::take_intensity(context);
    const bool flash_picture=ssc_dark_flash::enabled.load()&&ssc_flash_image::mode.load()==1&&native_flash>0&&ssc_flash_image::ready();
    if(!game_window) {
        if(GetWindowThreadProcessId(window,nullptr)!=GetCurrentThreadId()) {log("Window/render threads differ; input hook refused");return;}
        SetLastError(0);auto old=SetWindowLongPtrW(window,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(window_proc));
        if(!old) {log("Window input hook failed");return;}
        previous_proc=reinterpret_cast<WNDPROC>(old);game_window=window;log("Render and input attached; menu key configurable in Interface");
    }
    ULONGLONG now=GetTickCount64();float seconds=last_frame?float(now-last_frame)/1000.f:0.f;last_frame=now;
    if(window==game_window)sample_performance(window,now);
    static ULONGLONG calendar_at=0;
    if(now-calendar_at>=1000){calendar_at=now;ssc_holiday::refresh();}
    static bool last_decorated=false;
    const bool festive=window==game_window&&ssc_names::holiday_menu();
    ssc_holiday::menu=festive;
    if(last_decorated!=festive){last_decorated=festive;dirty=true;}
    using ssc_perf::OverlayPhase;
    ssc_perf::OverlayTimer timing(window==game_window);
    if(presence_supported)ssc_sound::tick_music_apply();
    static bool music_was_busy=false;if(music_was_busy!=ssc_sound::music_busy.load()){music_was_busy=ssc_sound::music_busy.load();dirty=true;}
    timing.mark(OverlayPhase::chat_speech);
    ssc_chat_tts::tick(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),now);
    timing.mark(OverlayPhase::kos);
    ssc_kos::tick_recent(now);
    if(ssc_kos::tick_kills(now))dirty=true;
    timing.mark(OverlayPhase::privacy);
    static uint64_t command_revision=0;if(command_revision!=ssc_commands::revision){command_revision=ssc_commands::revision;dirty=true;}
    static uint64_t anonymous_at=0;if(!anonymous_at||now-anonymous_at>=100){anonymous_at=now;ssc_privacy::lobby=ssc_privacy::lobby_anonymity(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),ssc_compat::supports(4)&&ssc_planned_native::kos,[](uintptr_t p,auto& v){return ssc_names::read(p,v);});}
    const bool privacy=ssc_privacy::blocked();
    static bool prior_privacy=false;if(privacy!=prior_privacy){prior_privacy=privacy;dirty=true;ssc_auto::engine.reset();save();}
    timing.mark(OverlayPhase::private_access);
    const auto private_view=ssc_auth::service().view();
    ssc_names::begin_render_frame(shared_receive&&!privacy,ssc_names::attached&&ssc_names::bot_layout&&private_view.active);
    static ULONGLONG auth_start_at=0;
    if(now-auth_start_at>=1000){auth_start_at=now;ssc_auth::service().start();}
    timing.mark(OverlayPhase::shared_cosmetics);
    static ULONGLONG shared_at=0,shared_retry_at=0;static uint64_t shared_privacy=0;
    const auto privacy_revision=ssc_privacy::generation.load();
    ssc_names::refresh_shared_accounts(now,shared_receive&&!privacy,privacy_revision);
    if(now>=shared_retry_at&&(now-shared_at>=1000||shared_privacy!=privacy_revision)){
      std::string own;if(ssc_names::attached)ssc_names::account_string(ssc_names::image_base+ssc_compat::resolve(0xe131e8),own);
      ssc_shared::Style appearance;appearance.mode=ssc_names::gradient?ssc_shared::Mode::gradient:ssc_names::rainbow?ssc_shared::Mode::rainbow:ssc_shared::Mode::solid;
      appearance.count=ssc_names::gradient?unsigned(std::clamp(ssc_names::gradient_count,2,3)):ssc_names::rainbow?0:1;
      appearance.colors=ssc_names::gradient?ssc_names::gradient_colors:std::array<unsigned,3>{ssc_names::solid_rgb,0,0};
      ssc_cosmetic_access::refresh(own,now);
      ssc_shared::Style permitted;const bool can_share=ssc_cosmetic_access::publication(ssc_cosmetic_access::current,appearance,ssc_names::solid_rgb,permitted);
      if(can_share)appearance=permitted;
      if(ssc_shared::service().update(own,shared_receive?ssc_names::shared_accounts():std::vector<std::string>{},
                                    appearance,shared_receive&&ssc_names::attached,
                                    shared_publish&&!privacy&&ssc_names::cosmetics.load()&&can_share,true)){
        shared_at=now;
        shared_privacy=privacy_revision;
      }
      shared_retry_at=now+50;
      if(settings_page==22||cosmetics_popup)dirty=true;
    }
    ssc_names::refresh_shared_labels(now,shared_receive||ssc_names::render_private_active());
    timing.mark(OverlayPhase::private_access);
    static uint64_t private_cleared=0;auto cleared=private_view.cleared;if(cleared!=private_cleared){private_cleared=cleared;ssc_auth::license::wipe(private_code);private_editing=false;dirty=true;}
    static auto private_last=ssc_auth::license::State::idle;auto private_state=private_view.state;if(private_state!=private_last){private_last=private_state;if(settings_page==19)dirty=true;}
    static bool private_was_visible=false;
    bool private_visible=ssc_names::attached&&ssc_names::bot_layout&&private_view.available;
    if(private_visible!=private_was_visible){private_was_visible=private_visible;dirty=true;controls.clear();pressed=hovered=keyboard_focus=0;if(!private_visible&&settings_page==18)show_manager(-1);}
    static ULONGLONG diagnostics_at=0;
    if(developer_tools&&now-diagnostics_at>15000){diagnostics_at=now;char report[160];snprintf(report,sizeof(report),"Draw diagnostics: rainbow=%u audio=%u",ssc_names::cosmetic_draws.load(),ssc_sound::substituted.load());log(report);}
    timing.mark(OverlayPhase::game_tracking);
    ssc_auto::tick(now,ssc_record::state().enabled||ssc_challenge::random.enabled||ssc_challenge::chaos.enabled||ssc_challenge::blind(),ssc_achievements::enabled);
    timing.mark(OverlayPhase::challenges);
    ssc_challenge::tick(now,opened||ssc_hud::editing);
    ssc_mirror::tick(now,ssc_challenge::active()&&ssc_challenge::chaos.effects[8]&&GetForegroundWindow()==window);
    timing.mark(OverlayPhase::achievements);
    ssc_achievements::tick(now,presence_supported,ssc_render::dispatch.pixel_supported());
    timing.mark(OverlayPhase::match_review);
    const auto& pg=ssc_auto::tracking_observation;
    if(presence_supported&&rpc_preview.phase==1&&!pg.connected)ssc_challenge::blind_locked=false;
    ssc_blind::scoreboard_drawn=false;
    const bool pg_fresh=ssc_auto::tracking_at&&now>=ssc_auto::tracking_at&&now-ssc_auto::tracking_at<=500;
    ssc_postgame_live::state.observe(pg.session,pg_fresh&&pg.valid,pg.active,pg.ending,pg.preparing,pg.round,pg.last_round);
    if(postgame_visible()&&(ssc_challenge::blind()||(!ssc_postgame_live::state.eligible&&rpc_preview.phase!=1)))close_menu(true);
    // Capture only when a fresh tracking sample exists; no profile scan each frame.
    static ULONGLONG review_sample_at=0;
    if(!ssc_record::state().enabled){ssc_review_context::state.reset();review_sample_at=0;}
    else if(pg_fresh&&pg.valid&&review_sample_at!=ssc_auto::tracking_at){
        review_sample_at=ssc_auto::tracking_at;
        ssc_review_context::Rating rating;
        auto& context=ssc_review_context::state;
        if(presence_supported&&(!context.decided||(context.start_observed&&!context.starting.player_id)||(context.start_observed&&!context.starting.ranked&&pg.recording_round_seconds>=0&&pg.recording_round_seconds<=2)||context.session!=pg.session||pg.round<context.last_round)&&pg.active&&pg.round==1){
            ssc_rpc::Snapshot snapshot;snapshot.phase=2;
            ssc_rpc::sample_rating(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),snapshot,&rating);
        }
        context.observe(pg.session,pg.round,pg.active,ssc_auto::round_tracker.complete,pg.recording_round_seconds,now,rating,ssc_record::state().dropped.load());
        if(context.decided&&!context.emitted&&ssc_record::state().match_open){
            ssc_record::diagnostic({{"event","post_game_context"},{"data",context.json()}});
            context.emitted=true;
        }
    }
    // Open the asynchronous recording before the first build observation;
    // leave round/match closure until after its final snapshot is appended.
    timing.mark(OverlayPhase::recorder);
    if(pg.active)ssc_record::track_observation(now);
    timing.mark(OverlayPhase::training);
    ssc_training::tick(now,state_dir);
    timing.mark(OverlayPhase::match_review);

    refresh_postgame_history();
    static unsigned analysis_revision=0;static std::string analysis_match_seen;auto analysis_now=ssc_review_online::revision.load();if(analysis_now!=analysis_revision||analysis_match_seen!=ssc_postgame_live::state.match_id){analysis_revision=analysis_now;analysis_match_seen=ssc_postgame_live::state.match_id;if(ssc_review_online::requested||analysis_now){auto answer=ssc_review_online::client().snapshot(analysis_match_seen);postgame_analysis_match=answer->match;postgame_analysis_status=answer->status;postgame_analysis_message=answer->message;postgame_analysis=answer->report;}else{postgame_analysis=nullptr;postgame_analysis_match.clear();}if(postgame_visible())dirty=true;}
    if(postgame_visible()&&animations&&postgame_score_started&&now>=postgame_score_started&&now-postgame_score_started<1000)dirty=true;
    timing.mark(OverlayPhase::camera);
    // Live advisor retired; recording collection remains separately gated.
    if(rpc_preview.phase==1&&!ssc_fp::live)ssc_freecam::stop();
    bool was_freecam=ssc_freecam::state.active;auto pending_freecam=ssc_freecam::pending_since;
    ssc_freecam::tick(now,opened,game_window,ssc_freecam::frame_seconds());
    ssc_freecam::player_view::update(now,opened||ssc_hud::editing,game_window);
    if(!was_freecam&&ssc_freecam::state.active)finish_freecam_entry();
    if(pending_freecam!=ssc_freecam::pending_since)dirty=true;
    ssc_vehicle::blocked=opened||ssc_freecam::state.active||GetForegroundWindow()!=game_window;
    timing.mark(OverlayPhase::recorder);
    if(!pg.active)ssc_record::track_observation(now);
    timing.mark(OverlayPhase::presence);
    static ULONGLONG presence_at=0;
    if(now-presence_at>=1000){presence_at=now;rpc_preview=presence_supported?ssc_rpc::sample_steam(rpc_rating):ssc_rpc::Snapshot{};static int source_phase=-1;if(source_phase!=rpc_preview.phase){source_phase=rpc_preview.phase;log(source_phase==0?"RPC source: game status unavailable":source_phase==1?"RPC source: verified main menu":"RPC source: verified game session");}ssc_rpc::submit(rpc_requested&&presence_supported,rpc_id,rpc_timer,rpc_preview);refresh_dynamic_panel(now,true);if(ssc_record::state().enabled){timing.mark(OverlayPhase::recorder);auto observed=presence_supported?ssc_rpc::native_fallback(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))):ssc_rpc::Snapshot{};ssc_record::sample(observed.phase,observed.details,observed.state,now,observed.phase==2?ssc_record::sample_local_build(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))):ssc_record::Json(nullptr));if(opened&&manager&&settings_page==12)dirty=true;}}
    timing.mark(OverlayPhase::updater);
    static ULONGLONG update_at=0;
    if(now-update_at>=1000){update_at=now;
        if(presence_supported&&rpc_preview.phase==1&&!welcome_seen&&!opened){opened=true;show_manager(8);}
        if(presence_supported&&rpc_preview.phase==1&&!opened&&ssc_cosmetic_access::account_id&&ssc_cosmetic_access::tier(ssc_cosmetic_access::current)!=ssc_cosmetic_access::Tier::checking&&!cosmetics_policy.known(ssc_cosmetic_access::account_id)){bool show=cosmetics_policy.consume(ssc_cosmetic_access::account_id);save();if(show){cosmetics_notice_shown=true;show_cosmetics_notice();}}
        if(update_notes_due(rpc_preview.phase)){opened=true;show_manager(14);}
        if(!ssc_update::checked)ssc_update::check(state_dir);
        if(ssc_update::poll(window,rpc_preview.phase==1||!presence_supported))dirty=true;
        if(rpc_preview.phase==2&&opened&&(update_popup||cosmetics_popup||(manager&&settings_page==7)))close_menu(true);
        if(ssc_update::notification_due(!presence_supported||rpc_preview.phase!=2)&&!opened){ssc_update::notified=true;manager=false;update_popup=true;opened=true;dirty=true;}
    }
    timing.mark(OverlayPhase::hud);
    RECT hud_client{};GetClientRect(window,&hud_client);ssc_achievements::update_popup_bounds(hud_client.right,hud_client.bottom);ssc_kos::client_width=hud_client.right;ssc_kos::client_height=hud_client.bottom;if(!ssc_kos::enabled||!ssc_kos::tab_held())ssc_kos::rows.clear();if(window==game_window){ssc_chat::chat_viewport_width=float(hud_client.right-hud_client.left);ssc_chat::chat_viewport_dc=dc;}if(ssc_hud::finish_frame(hud_client.right,hud_client.bottom,now)&&ssc_hud::editing)dirty=true;
    if(opened&&manager&&settings_page==11&&ssc_lab::duel_animating()){ssc_lab::advance_duel(seconds);static ULONGLONG duel_paint_at=0;if(now-duel_paint_at>=16||!ssc_lab::duel_animating()){duel_paint_at=now;dirty=true;}}
    poll_live_hud_drag(window);
    advance_animation(seconds);
    timing.mark(OverlayPhase::chat_completion);
    auto command_popup=ssc_commands::completion_popup(hud_client.right,hud_client.bottom);const auto& command_completions=command_popup.items;
    bool command_notice=!command_completions.empty();
    static std::string command_layout;
    if(command_notice){
        std::string command_stamp;
        for(const auto& item:command_completions)command_stamp+=item.text+"\n";
        command_stamp+=std::to_string(command_popup.selected)+":"+std::to_string(command_popup.anchor.x)
            +":"+std::to_string(command_popup.anchor.y)+":"+std::to_string(hud_client.right)+":"+std::to_string(hud_client.bottom);
        if(command_stamp!=command_layout){command_layout=std::move(command_stamp);dirty=true;}
    }else if(!command_layout.empty()){
        command_layout.clear();
        dirty=true;
    }
    const bool cup_hud_allowed=!opened&&!ssc_freecam::state.active&&hud_client.right>=480&&hud_client.bottom>=320;
    ssc_cup_observer::mask_local_hud=cup_hud_allowed?ssc_cup_observer::replaces_native_hud:nullptr;
    ssc_cup_observer::draw_native_vitals=cup_hud_allowed&&ssc_hud::attached&&ssc_cup_observer::native_vitals_supported?
        ssc_cup_observer::draw_followed_vitals:nullptr;
    ssc_cup_observer::team_view_actor=cup_hud_allowed&&ssc_hud::attached&&ssc_cup_observer::native_team_supported?
        ssc_cup_observer::followed_for_team_hud:nullptr;
    ssc_cup_observer::name_color=cup_hud_allowed&&ssc_cup_observer::native_hud::names_supported?
        ssc_cup_observer::spectator_name_color:nullptr;
    ssc_cup_observer::draw_native_wanted=cup_hud_allowed&&ssc_cup_observer::native_wanted_hook?
        ssc_cup_observer::draw_vanilla_wanted:nullptr;
    ssc_cup_observer::draw_native_status=cup_hud_allowed&&ssc_cup_observer::native_hearts_hook?
        ssc_cup_observer::draw_vanilla_status:nullptr;
    const auto previous_spectator_status=ssc_cup_observer::status;
    const auto previous_spectator_access=ssc_cup_observer::access_label();
    ssc_cup_observer::tick(now,reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),state_dir);
    if(manager&&(settings_page==9||settings_page==44)&&
       (previous_spectator_status!=ssc_cup_observer::status||previous_spectator_access!=ssc_cup_observer::access_label()))
        dirty=true;
    ssc_cup_observer::update_projection_view(cup_hud_allowed);
    ssc_cup_observer::update_low_hp_tint(cup_hud_allowed);
    const auto cup_frame=cup_hud_allowed?ssc_cup_observer::sample_frame():ssc_cup_observer::Frame{};
    bool achievement_notice=ssc_achievements::engine.has_notice();
    bool freecam_notice=now<ssc_freecam::notice_until||command_notice;
    const bool blind=ssc_challenge::blind();
    bool advisor_border=!blind&&(ssc_advisor::border_ready()||ssc_advisor::stim_ready());
    if(!advisor_border||opened){ssc_advisor::border.pending=false;ssc_advisor::stim_border.pending=false;}
    if(!achievement_notice&&!flash_picture&&!freecam_notice&&!opened&&visibility==0.f&&ssc_freecam::state.active&&(ssc_freecam::hide_hud||ssc_freecam::hide_all_gui))return;
    if(window!=game_window||(!opened&&visibility==0.f&&modal_visibility==0.f&&!clock_enabled&&!freecam_notice&&!advisor_border&&!ssc_challenge::active()&&!flash_picture&&!achievement_notice&&!cup_frame&&!ssc_fp::live&&!festive))return;
    int width=hud_client.right,height=hud_client.bottom;
    if(width<=0||height<=0)return;
    timing.mark(OverlayPhase::graphics);
    layout_panel(width,height);
    if(!owner_context) owner_context=context;
    if(context!=owner_context) return; // Never reuse texture IDs across GL contexts.
    ssc_render::dispatch.update(context,[](const char* name){return wglGetProcAddress(name);},[](GLenum name,GLint* value){glGetIntegerv(name,value);});
    const auto& graphics=ssc_render::dispatch;
    auto use_program=graphics.use;
    auto active_texture=graphics.active;
    auto bind_framebuffer=graphics.framebuffer;
    auto bind_buffer=graphics.buffer;
    GLint unpack_buffer=0;
    if(bind_buffer) glGetIntegerv(0x88EF,&unpack_buffer);
    GLint program=0,active=0,framebuffer=0,mode=0;
    glGetIntegerv(0x8B8D,&program);glGetIntegerv(0x84E0,&active);glGetIntegerv(GL_MATRIX_MODE,&mode);
    if(bind_framebuffer) glGetIntegerv(0x8CA6,&framebuffer);
    glPushAttrib(GL_ALL_ATTRIB_BITS);glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);
    if(use_program) use_program(0);
    if(bind_buffer) bind_buffer(0x88EC,0);
    if(bind_framebuffer) bind_framebuffer(0x8CA9,0); // Draw framebuffer only; do not disturb read binding.
    if(active_texture) {
        GLint units=graphics.texture_units;
        for(int i=0;i<units;++i) {active_texture(0x84C0+i);glDisable(GL_TEXTURE_2D);glDisable(GL_TEXTURE_1D);}
        active_texture(0x84C0);
    }
    glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);
    if(auto eq=graphics.equation)eq(0x8006);
    glDisable(GL_COLOR_LOGIC_OP);
    for(int i=0;i<6;++i)glDisable(GL_CLIP_PLANE0+i);
    glDisable(GL_TEXTURE_GEN_S);glDisable(GL_TEXTURE_GEN_T);
    glDisable(GL_ALPHA_TEST);glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);glDisable(GL_FOG);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glViewport(0,0,width,height);glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,width,height,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();glMatrixMode(GL_TEXTURE);glPushMatrix();glLoadIdentity();
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    if(ssc_challenge::active()&&ssc_challenge::chaos.effects[7])ssc_render::pixelation.apply(graphics,width,height);
    if(festive){
        ssc_holiday::scene_lights(width,height);
        static bool reported=false;
        if(!reported){reported=true;log("Holiday lights drawn in main menu");}
    }
    ssc_challenge::draw_chaos(width,height);
    if(!opened&&ssc_fp::live){
        if(!flash_picture&&native_flash<=0&&ssc_fp::settings.show_hits&&!ssc_fp::vehicle)
            ssc_fp::visuals::marker(width,height,ssc_fp::feedback.marker(now));
        ssc_freecam::player_view::reticle(width,height);
        if(!flash_picture&&native_flash<=0)first_person_damage(width,height,now);
    }
    // Blind Drafts concealment is handled by the native HUD hooks.
    if(!blind){ssc_advisor::render_border();ssc_advisor::render_stim(width,height);}
    const float opacity=ease(visibility);
    if(modal_visibility>0.f&&!ssc_hud::editing) {
        glDisable(GL_TEXTURE_2D);glColor4f(.01f,.03f,.07f,.45f*ease(modal_visibility));
        glBegin(GL_QUADS);glVertex2i(0,0);glVertex2i(width,0);glVertex2i(width,height);glVertex2i(0,height);glEnd();
    }
    if(ssc_hud::editing){
        glDisable(GL_TEXTURE_2D);glLineWidth(1);
        for(int i=0;i<int(ssc_hud::items.size());++i)if(ssc_hud::visible(i,now)){
            const auto& a=ssc_hud::items[i];float x=a.x*width,y=a.y*height,w=a.w*a.scale*width,h=a.h*a.scale*height;
            if(i==ssc_hud::selected)glColor4f(.2f,.85f,1.f,1.f);else glColor4f(.7f,.8f,.9f,.65f);
            glBegin(GL_LINE_LOOP);glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);glEnd();
            glBegin(GL_QUADS);glVertex2f(x+w-5,y+h-5);glVertex2f(x+w+5,y+h-5);glVertex2f(x+w+5,y+h+5);glVertex2f(x+w-5,y+h+5);glEnd();
        }
    }
    if(opened||visibility>0.f||clock_enabled||freecam_notice) {
    if(!texture){glGenTextures(1,&texture);dirty=true;}
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,texture);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
    glPixelStorei(GL_UNPACK_ALIGNMENT,4);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);
    bool menu_visible=opened||visibility>0.f;static bool was_menu=true;static int clock_second=-1;
    if(menu_visible!=was_menu){dirty=true;was_menu=menu_visible;}
    refresh_dynamic_panel(now);
    if(menu_visible) {if(dirty){if(ssc_hud::editing)paint_live_hud_toolbar();else paint_panel();upload_canvas_texture();dirty=false;}}
    else {
        SYSTEMTIME time;GetLocalTime(&time);
        if(dirty||(!command_notice&&clock_second!=time.wSecond)) {
            clock_second=time.wSecond;prepare_canvas();std::memset(pixels,0,raster_w*raster_h*4);
            panel_w=freecam_notice?640:310;panel_h=42;
            if(!command_notice){
                rectangle(0,0,panel_w,panel_h,RGB(8,21,41));wchar_t value[80];swprintf(value,80,L"TEST CLOCK  %02u:%02u:%02u",time.wHour,time.wMinute,time.wSecond);
                text(12,13,freecam_notice?ssc_freecam::entry_status:value,freecam_notice?RGB(255,190,120):ink,false,14);finish_canvas();
            }
            if(!command_completions.empty()){
                float widest=0;for(const auto& item:command_completions)widest=std::max(widest,text_width(ssc_chat::widen(item.label).c_str(),16));
                auto popup=ssc_commands::popup_layout(command_popup.anchor,width,height,widest,command_completions.size(),command_popup.selected);
                rectangle(0,340,int(popup.width),int(popup.height),RGB(8,21,41));
                for(size_t i=0;i<popup.count;++i){size_t index=popup.first+i;int row=344+int(i)*26;if(index==command_popup.selected)rectangle(4,row,int(popup.width)-8,26,RGB(38,65,101));auto label=ssc_chat::widen(command_completions[index].label);int keep=SaveDC(canvas);IntersectClipRect(canvas,8,row,int(popup.width)-8,row+26);text(10,row+5,label.c_str(),index==command_popup.selected?cyan:ink,false,16);RestoreDC(canvas,keep);}
                GdiFlush();auto out=static_cast<unsigned char*>(pixels);for(int py=int(340*raster_scale);py<int((340+popup.height)*raster_scale);++py)for(int px=0;px<int(popup.width*raster_scale);++px)out[(py*raster_w+px)*4+3]=245;
            }
            upload_canvas_texture();dirty=false;
        }
    }
    float x=menu_visible?float(panel_x):24.f,y=menu_visible?float(panel_y):command_notice?std::max(24.f,float(height)-panel_h-70.f):24.f;
    float w=menu_visible?std::round(panel_w*draw_scale):float(panel_w),h=menu_visible?std::round(panel_h*draw_scale):float(panel_h);
    float u=std::round(panel_w*raster_scale)/raster_w,v=std::round(panel_h*raster_scale)/raster_h;
    if(!menu_visible&&command_notice&&w>width-48){float scale=std::max(1.f,float(width-48))/w;w*=scale;h*=scale;y=std::max(24.f,float(height)-h-70.f);}
    glColor4f(1,1,1,menu_visible?opacity:1.f);
    if(menu_visible||!command_notice){
    glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2f(x,y);glTexCoord2f(u,0);glVertex2f(x+w,y);
    glTexCoord2f(u,v);glVertex2f(x+w,y+h);glTexCoord2f(0,v);glVertex2f(x,y+h);glEnd();
    }
    if(!menu_visible&&!command_completions.empty()){
        float widest=0;for(const auto& item:command_completions)widest=std::max(widest,text_width(ssc_chat::widen(item.label).c_str(),16));auto popup=ssc_commands::popup_layout(command_popup.anchor,width,height,widest,command_completions.size(),command_popup.selected);
        float pu=std::round(popup.width*raster_scale)/raster_w,pv0=std::round(340*raster_scale)/raster_h,pv1=std::round((340+popup.height)*raster_scale)/raster_h;
        glBegin(GL_QUADS);glTexCoord2f(0,pv0);glVertex2f(popup.x,popup.y);glTexCoord2f(pu,pv0);glVertex2f(popup.x+popup.width,popup.y);glTexCoord2f(pu,pv1);glVertex2f(popup.x+popup.width,popup.y+popup.height);glTexCoord2f(0,pv1);glVertex2f(popup.x,popup.y+popup.height);glEnd();
    }
    }
    if(cup_frame) ssc_cup_observer::draw(dc,width,height,cup_frame);
    ssc_achievements::draw_notice(width,height,now,flash_picture||native_flash>0);
    if(flash_picture)ssc_flash_image::draw_final(width,height,native_flash);
    glMatrixMode(GL_TEXTURE);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(mode);
    glPopClientAttrib();glPopAttrib();
    if(bind_buffer) bind_buffer(0x88EC,unpack_buffer);
    if(bind_framebuffer) bind_framebuffer(0x8CA9,framebuffer);
    if(use_program) use_program(program);
    if(active_texture) active_texture(active);
}
BOOL WINAPI swap_hook(HDC dc) {
    if(ssc_freecam::capture::session.active()&&WindowFromDC(dc)==game_window){
        bool valid=!opened&&ssc_freecam::state.active&&ssc_freecam::singleplayer()&&!ssc_freecam::focus_suspended&&ssc_freecam::state.world==ssc_freecam::capture::session.world&&ssc_freecam::state.actor==ssc_freecam::capture::session.actor;
        if(!valid)ssc_freecam::capture::session.cancel();
        else try {if(!ssc_freecam::capture::session.read_frame(state_dir/L"captures")&&!ssc_freecam::capture::session.active())ssc_freecam::reject(GetTickCount64(),L"Capture interrupted. Try again with the menu closed.");}catch(...){ssc_freecam::capture::session.cancel();ssc_freecam::reject(GetTickCount64(),L"Capture failed. Try a smaller window.");}
    }
    int capture_result=ssc_freecam::capture::writer().result.exchange(0);
    if(capture_result)ssc_freecam::reject(GetTickCount64(),capture_result>0?L"Location capture saved in captures.":L"Capture could not be saved. Check disk space.");
    render(dc);
    ssc_perf::Scope present_timing(ssc_perf::present,ssc_perf::recording&&WindowFromDC(dc)==game_window);
    return original_swap(dc);
}
void log_game_build() {
    wchar_t path[32768];if(!GetModuleFileNameW(nullptr,path,32768))return;
    std::ifstream in(std::filesystem::path(path),std::ios::binary);if(!in)return;
    BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;unsigned char digest[32];
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return;
    bool ok=BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)>=0;char block[65536];size_t size=0;
    while(ok&&in){in.read(block,sizeof(block));auto n=in.gcount();size+=size_t(n);if(n)ok=BCryptHashData(hash,reinterpret_cast<PUCHAR>(block),ULONG(n),0)>=0;}
    if(ok)ok=BCryptFinishHash(hash,digest,32,0)>=0;
    if(hash)BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg,0);
    if(ok){char line[160];std::snprintf(line,sizeof(line),"Game bytes=%llu SHA256=",static_cast<unsigned long long>(size));std::string value=line;for(auto c:digest){char h[3];std::snprintf(h,3,"%02X",c);value+=h;}log(value.c_str());}
}
bool attach_swap() {
    auto base=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    auto dos=reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0 || dos->e_lfanew>4096) return false;
    auto nt=reinterpret_cast<IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC) return false;
    auto size=nt->OptionalHeader.SizeOfImage;
    auto imports=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if(!imports.VirtualAddress || imports.VirtualAddress>=size || imports.Size>size-imports.VirtualAddress) return false;
    auto expected=GetProcAddress(GetModuleHandleW(L"gdi32.dll"),"SwapBuffers");
    for(DWORD offset=0;offset+sizeof(IMAGE_IMPORT_DESCRIPTOR)<=imports.Size;offset+=sizeof(IMAGE_IMPORT_DESCRIPTOR)) {
        auto d=reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base+imports.VirtualAddress+offset);
        if(!d->Name) break;
        if(d->Name>=size||!memchr(base+d->Name,0,size-d->Name)) return false;
        if(_stricmp(reinterpret_cast<char*>(base+d->Name),"GDI32.dll")) continue;
        if(!d->OriginalFirstThunk) return false;
        for(DWORD i=0;;++i) {
            size_t nr=d->OriginalFirstThunk+size_t(i)*8,ar=d->FirstThunk+size_t(i)*8;
            if(nr+8>size||ar+8>size) return false;
            auto name=reinterpret_cast<IMAGE_THUNK_DATA64*>(base+nr);auto address=reinterpret_cast<IMAGE_THUNK_DATA64*>(base+ar);
            if(!name->u1.AddressOfData) break;
            if(IMAGE_SNAP_BY_ORDINAL64(name->u1.Ordinal)) continue;
            size_t rva=name->u1.AddressOfData;
            if(rva+2>=size||!memchr(base+rva+2,0,size-rva-2)) return false;
            if(strcmp(reinterpret_cast<char*>(base+rva+2),"SwapBuffers")) continue;
            if(address->u1.Function!=reinterpret_cast<ULONGLONG>(expected)) {log("SwapBuffers already hooked; refusing conflict");return false;}
            DWORD old;if(!VirtualProtect(&address->u1.Function,8,PAGE_READWRITE,&old)) return false;
            original_swap=reinterpret_cast<Swap>(expected);
            auto prior=InterlockedCompareExchangePointer(reinterpret_cast<PVOID volatile*>(&address->u1.Function),reinterpret_cast<PVOID>(swap_hook),reinterpret_cast<PVOID>(expected));
            DWORD unused;VirtualProtect(&address->u1.Function,8,old,&unused);
            return prior==reinterpret_cast<PVOID>(expected);
        }
    }
    return false;
}
}
extern "C" __declspec(dllexport) void WINAPI SscModInitialize() {
    wchar_t path[32768];DWORD n=GetEnvironmentVariableW(L"SSCMODS_STATE_DIR",path,32768);
    if(n&&n<32768) state_dir=path;
    else {n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,32768);if(!n||n>=32768)return;state_dir=std::filesystem::path(path)/L"SkillshotCityMod";}
    std::error_code error;std::filesystem::create_directories(state_dir,error);if(error)return;
    ssc_diagnostics::initialize(state_dir);ssc_auth::service().configure(state_dir);ssc_shared::service().configure(state_dir);
    if(std::filesystem::exists(state_dir/L"runtime.log",error)&&std::filesystem::file_size(state_dir/L"runtime.log",error)>2*1024*1024){std::filesystem::remove(state_dir/L"runtime.previous.log",error);std::filesystem::rename(state_dir/L"runtime.log",state_dir/L"runtime.previous.log",error);}
    ssc_dark_flash::diagnostic=log;
    log(ssc_version::startup);log_game_build();
    // Updates must remain available when native gameplay guards reject a build.
    ssc_update::check(state_dir);
    auto started=GetTickCount64();auto supported=ssc_compat::initialize(log);
    log(ssc_privacy::initialize_native(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)))?"Anonymous setting detector validated":"Anonymous setting detector unavailable; privacy defaults protected");
    if(!supported){native_supported=false;log("Unsupported executable; runtime inactive");ssc_update::notify_without_overlay();return;}
    ssc_cup_observer::initialize_player_hud(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_cup_observer::mission_layout&&ssc_cup_observer::draft_layout?
        "Spectator player HUD readers validated":"Spectator player HUD readers unavailable: native guards");
    // Validate the recorder layout before Random Stims patches the shared draft routine.
    log(ssc_record::build_code_supported(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)))?
        "Acquired skill recording validated":"Acquired skill recording unavailable: native guards");
    ssc_planned_native::initialize(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_kos::attach_kill_tracking()?"KOS kill tracking attached":"KOS kill tracking unavailable: native guards");
    log(ssc_achievements::airborne::attach()?"Airborne knife tracking attached":"Airborne knife tracking unavailable: native guards");
    ssc_achievements::native_events::attach();
    ssc_achievements::account_stats::attach();
    log(ssc_achievements::account_stats::profile_supported&&ssc_achievements::account_stats::xp_supported&&ssc_achievements::account_stats::cash_supported?"Achievement Account Statistics and gains attached":"Achievement Account Statistics or gains unavailable");
    log(ssc_achievements::native_events::death_attached?"Achievement death timing attached":"Achievement death timing unavailable");
    log(ssc_achievements::native_events::award_attached?"Multiplayer bullet award attached":"Multiplayer bullet award unavailable");
    log(ssc_achievements::jumps::attach()?"Jump milestone tracking attached":"Jump milestone tracking unavailable: native guards");
    presence_supported=(supported&4)!=0;native_supported=true;
    log((supported&8)?"Weapon Lab definitions supported":"Weapon Lab unavailable on this game version");
    char result[128];std::snprintf(result,sizeof(result),"Compatibility: cosmetics=%d HUD=%d presence=%d scan=%llums",int((supported&1)!=0),int((supported&2)!=0),int(presence_supported),static_cast<unsigned long long>(GetTickCount64()-started));log(result);
    load_settings();
    ssc_holiday::directory=state_dir;
    ssc_holiday::refresh();
    // Validate pristine text before Cosmetics patches its wrapped-text call.
    ssc_loading_tips::attached=ssc_loading_tips::attach();log(ssc_loading_tips::attached?"Custom loading tips attached":"Custom loading tips unavailable: native guards");
    ssc_vehicle::attached=ssc_vehicle::attach();log(ssc_vehicle::attached?"Driving adapter attached":"Driving adapter unavailable");
    ssc_freecam::attached=ssc_freecam::attach();ssc_challenge::view_supported=ssc_freecam::attached;log(ssc_freecam::attached?"Freecam adapter attached":"Freecam adapter unavailable");
    ssc_chat::chat_layout_diagnostic=log;ssc_chat::attached=ssc_chat::attach();log(ssc_chat::attached?"Custom quick chat adapter attached":"Custom quick chat unavailable");
    ssc_commands::attached=ssc_commands::attach();log(ssc_local_chat::attach(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)))?"Native local chat replies attached":"Native local chat replies unavailable");ssc_commands::execute=local_command;ssc_commands::shortcut_supported=ssc_commands::attach_shortcut();log(ssc_commands::shortcut_supported?"Slash chat shortcut attached":"Slash chat shortcut unavailable");log(ssc_commands::attached?"Local typed command adapters attached":"Local commands unavailable");
    ssc_names::local_effect_active=+[](){return ssc_kos::enabled&&ssc_planned_native::kos;};ssc_names::local_actor_tint=ssc_kos::tint;ssc_names::score_observer=ssc_blind::scoreboard_row;
    ssc_names::cosmetics=cosmetic_requested&&ssc_compat::supports(1);
    ssc_combat::attached=ssc_combat::attach();log(ssc_combat::attached?"Combat event counters attached":"Combat event counters unavailable");
    ssc_names::attached=ssc_names::attach();
    log(ssc_holiday::text_ready?"Holiday text supported":"Holiday text unavailable");
    ssc_names::validate_bot_layout();log(ssc_names::bot_layout?"Private module compatibility supported":"Private module unavailable: native compatibility check failed");log(ssc_names::attached?"Tab and overhead name adapters attached":"Name adapters unavailable");
    try {
        wchar_t executable[32768];DWORD length=GetModuleFileNameW(nullptr,executable,32768);
        if(length&&length<32768){const auto game_root=std::filesystem::path(executable).parent_path();ssc_achievements::audio::prepare_default(game_root/L"data"/L"sounds"/ssc_achievements::audio::default_name,state_dir);ssc_sound::initialize(game_root,state_dir,sound_requested);ssc_sound::attached=attach_sound();log(ssc_music::attach()?"Music file adapter attached":"Music file adapter unavailable");log(ssc_sound::attached?"Audio buffer adapter attached (WAV effects / OGG music; restart applies changes)":"Audio adapter unavailable");}
    }catch(const std::exception&){log("Sound catalog unavailable; originals preserved");}
    ssc_advisor::attached=ssc_advisor::attach();log(ssc_advisor::attached?"Post-game recording adapter validated":"Post-game recording adapter unavailable");
    ssc_challenge::input_supported=ssc_mirror::attach();log(ssc_challenge::input_supported?"Mirrored on-foot movement attached":"Mirrored movement unavailable: native guards");
    ssc_challenge::attached=ssc_challenge::attach();log(ssc_challenge::attached?"Random Drafts action guards attached":"Random Drafts unavailable: native guards");
    ssc_geri::hide_panel=+[](){if(!ssc_challenge::blind())return false;if(GetAsyncKeyState(VK_CONTROL)&0x8000)return true;unsigned char actor=0,global=0;const auto& observed=ssc_auto::tracking_observation;if(observed.valid&&observed.actor)ssc_names::read(observed.actor+0x26d9,actor);ssc_names::read(ssc_challenge::game+0xfc17e8,global);return actor||global;};ssc_geri::after_panel=ssc_challenge::dispatch_panel;ssc_geri::before_panel=nullptr;ssc_geri::restore_panel=nullptr;
    ssc_geri::attached=ssc_geri::attach();log(ssc_geri::attached?"Geri panel adapter attached":"Geri panel adapter unavailable");
    if(!ssc_geri::attached){ssc_challenge::attached=false;ssc_challenge::reroll_supported=false;}
    ssc_creator::attached=ssc_creator::attach();log(ssc_creator::attached?"Creator crosshair adapter attached":"Creator crosshair adapter unavailable");
    ssc_freecam::first_person_pass=ssc_fp::visuals::before_hud;
    ssc_freecam::player_view::supported=ssc_freecam::attached&&ssc_creator::attached&&ssc_names::attached&&ssc_challenge::input_supported;
    log(ssc_freecam::player_view::supported?"First person preview ready":"First person unavailable");
    ssc_hud::diagnostics_draw=ssc_freecam::attached?reinterpret_cast<uintptr_t>(ssc_freecam::debug_draw):0;
    ssc_cup_observer::native_vitals_supported=ssc_cup_observer::native_hud::attach(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_cup_observer::native_vitals_supported?"Vanilla spectator vitals renderer attached":"Vanilla spectator vitals unavailable: native guards");
    log(ssc_cup_observer::native_presentation_supported?"Spectator badges and draft guards validated":"Spectator badges and draft unavailable: native guards");
    log(ssc_cup_observer::native_team_supported?"Vanilla spectator team cards available":"Vanilla spectator team cards unavailable: native guards");
    ssc_cup_observer::pool_draw_supported=ssc_cup_observer::attach_pool_draw(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_cup_observer::pool_draw_supported?"Spectator XP pool perspective attached":"Spectator XP pool perspective unavailable: native guards");
    ssc_cup_observer::map_dot_supported=ssc_cup_observer::attach_map_dot(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_cup_observer::map_dot_supported?"Spectator minimap marker attached":"Spectator minimap marker unavailable: native guards");
    ssc_cup_observer::tint_supported=ssc_cup_observer::attach_tint(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_cup_observer::tint_supported?"Native spectator low-health tint attached":"Native spectator low-health tint unavailable: native guards");
    ssc_cup_observer::chem_color_supported=ssc_cup_observer::attach_chem_color(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_cup_observer::chem_color_supported?"Spectator chemical label color attached":"Spectator chemical label color unavailable: native guards");
    ssc_cup_observer::world_hp_color_supported=ssc_cup_observer::attach_world_hp_color(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_cup_observer::world_hp_color_supported?"Spectator overhead health palette attached":"Spectator overhead health palette unavailable: native guards");
    ssc_cup_observer::vitals_smoothing_supported=ssc_cup_observer::attach_vitals_smoothing(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_cup_observer::vitals_smoothing_supported?"Spectator health smoothing attached":"Spectator health smoothing unavailable: native guards");
    ssc_cup_observer::skill_color_supported=ssc_cup_observer::attach_skill_color(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_cup_observer::skill_color_supported?"Spectator skill effect palette attached":"Spectator skill effect palette unavailable: native guards");
    ssc_cup_observer::spectator_labels_supported=ssc_cup_observer::attach_spectator_labels(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    log(ssc_cup_observer::spectator_labels_supported?"Spectator late draft and banner attached":"Spectator late draft and banner unavailable: native guards");
    ssc_cup_observer::hearts_draw_supported=ssc_cup_observer::attach_hearts_draw(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    ssc_cup_observer::native_hearts_hook=ssc_cup_observer::hearts_draw_supported&&ssc_cup_observer::spectator_labels_supported;
    ssc_cup_observer::native_wanted_hook=ssc_cup_observer::wanted_layout;
    log(ssc_cup_observer::ammo_layout&&ssc_cup_observer::native_hearts_hook&&ssc_cup_observer::native_wanted_hook?
        "Native spectator combat HUD validated":"Spectator combat HUD unavailable: native guards");
    ssc_hud::attached=ssc_hud::attach();ssc_challenge::render_supported=ssc_hud::attached;log(ssc_hud::attached?"HUD draw groups attached":"HUD adapter unavailable");log(ssc_hud::attached&&ssc_challenge::blind_supported?"Blind build draws attached":"Blind build draws unavailable: native guards");
    log(attach_swap()?"Compatibility checks complete; SwapBuffers import attached":"SwapBuffers attachment refused");
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {if(reason==DLL_PROCESS_ATTACH)DisableThreadLibraryCalls(module);return TRUE;}


