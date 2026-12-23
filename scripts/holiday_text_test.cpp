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

#include <cassert>
#include <iostream>
namespace n=ssc_names;
namespace h=ssc_holiday;
struct Label {
    union { wchar_t small[8]; const wchar_t* heap; };
    size_t size,capacity;
    template<size_t N> explicit Label(const wchar_t (&text)[N]):size(N-1),capacity(std::max<size_t>(7,N-1)){
        if constexpr(N<=8)std::copy_n(text,N,small);else heap=text;
    }
};
static_assert(sizeof(Label)==32);
int main(){
    Label short_text(L"PLAY"),hud(L"HP 125/150   XP 42"),empty(L"");
    float p=-1;
    h::text_ready=true;
    {n::Foreground off(&short_text,p);assert(p==-1&&!n::holiday_run);}
    h::all_text=true;
    for(bool main_menu:{true,false}){
        h::menu=main_menu;
        for(int tint:{0,1,2,3,4,5,6,7}){
            n::color_scope=tint;
            float phase=-1;
            n::Foreground outer(&hud,phase);
            assert(n::holiday_run==&outer.wave&&phase==0);
            outer.wave.phase=0;
            for(size_t i:{0,3,13,16}){
                float data[]={1,1,1,.65f};
                auto result=n::palette(0,data,255.f*float(i)/float(hud.size),0,0,0);
                assert(result==data&&data[0]>.85f&&data[1]<.16f&&data[3]==.65f);
            }
            {n::Foreground child(&short_text,phase);assert(n::holiday_run==&child.wave);
             child.wave.phase=0;
             float data[3]{};
             n::palette(0,data,127.5f,0,0,0);
             assert(data[0]<.03f&&data[1]>.61f);}
            assert(n::holiday_run==&outer.wave);
            {n::Foreground blank(&empty,phase);assert(!n::holiday_run);}
            assert(n::holiday_run==&outer.wave&&n::color_scope==tint);
        }
        assert(!n::holiday_run);
    }
    std::cout<<"PASS heading and HUD colors, all 8 prior palette modes, nested text, alpha, empty strings, restored scope and opt-out.\n";
}
