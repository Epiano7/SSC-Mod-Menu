#pragma once
#include <windows.h>
#include <atomic>
#include <array>
#include <cmath>
#include <filesystem>

namespace ssc_holiday {
inline std::atomic<bool> enabled{true};
// A separate local preference, independent of the seasonal menu decorations.
inline std::atomic<bool> all_text{false};
inline std::atomic<bool> text_ready{false};
inline bool text_active(){return all_text.load(std::memory_order_relaxed)&&text_ready.load(std::memory_order_relaxed);}
inline float text_phase(){return float(GetTickCount64()%7000)/7000.f;}
inline std::atomic<int> season{0};
inline std::atomic<bool> menu{false};
inline std::filesystem::path directory;
constexpr int event_year(int year,int month,int day){
    return month==12 && day>=20 && day<=30 ? year : 0;
}
inline void refresh(){
    SYSTEMTIME t{};
    GetLocalTime(&t);
    season=event_year(t.wYear,t.wMonth,t.wDay);
}
inline bool active(){return enabled.load() && season.load()!=0;}
inline bool decorated(){return menu.load() && active();}
inline bool menu_scene(bool supported,int session,double joining){
    return supported && session==1 && std::isfinite(joining) && joining<=0;
}
// Two generous plateaus keep short names visibly red AND green as the wave moves.
inline std::array<float,3> gradient(float phase){
    const float wave=std::isfinite(phase)?std::cos(phase*6.2831853f):1.f;
    const float t=.5f-.5f*wave*(1.5f-.5f*wave*wave);
    // Blend crimson and evergreen in squared RGB so the middle letters
    // stay legible on the navy account panel.
    const auto blend=[t](float a,float b){return std::sqrt((1.f-t)*a*a+t*b*b)/255.f;};
    return {blend(220,6),blend(37,158),blend(55,78)};
}
// Keep the native 3/4-glyph color sample, restarting the wave at each word.
// A forward scan touches each word once, even on long chat lines.
struct WordWave {
    const wchar_t* data;
    size_t count;
    float phase;
    size_t first=0,end=0;
    std::array<float,3> sample(size_t i,float fraction){
        if(i>=count||!data)return gradient(phase);
        if(i<first||i>=end){
            first=i;
            while(first>0&&data[first-1]>L' ')--first;
            end=i+1;
            while(end<count&&data[end]>L' ')++end;
        }
        return gradient(phase+(float(i-first)+fraction)/float(end-first));
    }
    std::array<float,3> native(float position){
        // With the game phase set to zero, each glyph produces samples at
        // i and i + .75 in a 255-unit cycle over the UTF-16 string.
        if(!std::isfinite(position)||position<0||position>=255)return gradient(phase);
        const float p=position*(float(count)/255.f);
        const size_t i=size_t(p+.125f);
        return sample(i,p-float(i)>.375f?.75f:0.f);
    }
};
inline COLORREF packed(std::array<float,3> c){
    return RGB(std::lround(c[0]*255),std::lround(c[1]*255),std::lround(c[2]*255));
}
inline void text_out(HDC dc,int x,int y,WordWave wave){
    const auto old=GetTextColor(dc);
    for(size_t i=0;i<wave.count;++i){
        SIZE size{};
        GetTextExtentPoint32W(dc,wave.data+i,1,&size);
        SetTextColor(dc,packed(wave.sample(i,.375f)));
        TextOutW(dc,x,y,wave.data+i,1);
        x+=size.cx;
    }
    SetTextColor(dc,old);
}
// Tint cached, antialiased text masks without disturbing glyph coverage.
inline void tint_mask(unsigned char* p,int x,bool bgra,float phase){
    const auto c=gradient(phase+float(x)/84.f);
    p[bgra?2:0]=static_cast<unsigned char>(c[0]*255);
    p[1]=static_cast<unsigned char>(c[1]*255);
    p[bgra?0:2]=static_cast<unsigned char>(c[2]*255);
}
inline constexpr const char* greeting="Merry Christmas! (if you celebrate it)";
inline constexpr const char* hints[]={
    "Dashing through the snow, with a car and rambulance...",
    "SSC: Jolly Edition!"
};
inline constexpr size_t hint_count=sizeof(hints)/sizeof(*hints);
inline const char* festive_roll(size_t roll){return roll<hint_count?hints[roll]:nullptr;}

// One marker per greeting, per local year. The loading hook calls this once per
// process. Exclusive open stops two simultaneous starts spending the same boot.
inline bool greeting_due(const std::filesystem::path& dir,int year) noexcept {
    if(dir.empty()||!year)return false;
    try {
        const auto path=dir/(L"holiday-greetings-"+std::to_wstring(year)+L".dat");
        const HANDLE file=CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,
            OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        BY_HANDLE_FILE_INFORMATION info{};
        DWORD written=0;
        const bool due=GetFileInformationByHandle(file,&info) &&
            !(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) && info.nNumberOfLinks==1 &&
            info.nFileSizeHigh==0 && info.nFileSizeLow<3 &&
            SetFilePointer(file,0,nullptr,FILE_END)==info.nFileSizeLow &&
            WriteFile(file,"*",1,&written,nullptr) && written==1;
        CloseHandle(file);
        return due;
    } catch(...){return false;}
}
template<class Roll> const char* boot_hint(bool custom_tips,Roll roll){
    if(!custom_tips||!active())return nullptr;
    if(greeting_due(directory,season.load()))return greeting;
    size_t index=0;
    return roll(2*hint_count,index)?festive_roll(index):nullptr;
}
}
