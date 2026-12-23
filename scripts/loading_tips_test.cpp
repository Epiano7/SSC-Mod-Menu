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
#include <cassert>
#include <iostream>
#include "loading_tips.h"
#include <string_view>
int main(){
    namespace tips = ssc_loading_tips;
    static_assert(tips::message_count==26 && tips::long_tip==8);
    static_assert(std::string_view(ssc_version::number)=="1.0.0");
    static_assert(std::wstring_view(ssc_version::label)==L"v1.0");
    for(size_t native=1;native<=tips::max_native_tips;++native){
        const size_t total=native+tips::message_count;
        for(size_t i=0;i<total;++i){
            const auto next=[&](uint32_t& w){w=uint32_t(total+i);return true;};
            assert(tips::choose(native,next)==(i<native?-1:int(i-native)));
        }
    }
    const auto never=[](uint32_t&)->bool{assert(false);return false;};
    size_t choice=0;
    assert(!ssc_challenge::uniform(55,never,choice));
    assert(tips::choose(0,never)==-1&&tips::choose(51,never)==-1);
    assert(tips::choose(50,[](uint32_t&){return false;})==-1);
    for(auto s:tips::messages)assert(s && *s);
    for(size_t i=21;i<tips::message_count;i++)std::cout<<tips::messages[i]<<"\n";
    for(auto s:ssc_holiday::hints)std::cout<<s<<"\n";
    std::cout<<"PASS all selections, 1 to 50 native tips, invalid counts, RNG failure and version labels.\n";
}
