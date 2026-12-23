#pragma once
#include <filesystem>
#include <string>
namespace ssc_sound {
// The five standalone holiday selections follow the normal and intense pairs.
// Include them in both all-music routes while keeping individual choices separate.
inline std::string music_family(const std::filesystem::path& path){
 auto name=path.stem().wstring();
 for(const auto* base:{L"stabBeat",L"skyCity",L"grooveRide",L"outRunner",L"acidSpray",L"nitrogen",L"onAWire",L"darkTension",L"cyberneticIndustry",L"sonicWarfare",L"epicAssault"}){
  if(name==base||name==std::wstring(base)+L"Intense"){std::wstring stem(base);return "music:"+std::string(stem.begin(),stem.end());}
 }
 return "";
}
inline bool used_music(const std::filesystem::path& path){
 const auto name=path.stem();
 return name==L"nightDrive"||name==L"cyberOfTheBells"||name==L"jingleBells"||
        name==L"deckTheHalls"||name==L"sugarPlum"||name==L"carolOfTheBells"||
        !music_family(path).empty();
}
}
