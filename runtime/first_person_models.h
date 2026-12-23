#pragma once
#include "first_person_core.h"
#include <array>
#include <vector>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <string>
#include <locale>
#include <utility>
namespace ssc_fp::models {
// Fixed local paths. No assets are embedded in the mod or fetched from a server.
struct Item { const char* mesh;const char* pose;float height; };
inline constexpr Item items[]={
    {"Knife01","Knife01",1.88f},{"Grenade","Nade01",1.74f},{"FlashBang","Nade01",1.74f},
    {"Bazooka","Bazooka",2.21f},{"USP","Pistol",1.89f},{"Deagle","Pistol",1.89f},
    {"Tasers","DualPistol",1.80f},{"UZI","Rifle",1.82f},{"MP5","Rifle",1.83f},
    {"Nailgun","Rifle",1.88f},{"M3","Rifle",1.78f},{"SPAS","Rifle",1.78f},
    {"BlastCannon","Rifle",1.85f},{"AK47","Rifle",1.79f},{"M4A1","Rifle",1.79f},
    {"SeekRifle","Rifle",1.88f},{"M249","MGun",1.76f},{"M60","MGun",1.76f},
    {"Minigun","Minigun",1.70f},{"Ruger","Rifle",1.95f},{"M98B","Rifle",1.95f},
    {"PhotonBeam","Rifle",1.96f},{"Molotov","Nade01",1.81f},{"FlareGun","Pistol",1.87f},
    {"Flamethrower","MGun",1.69f}
};
constexpr int count=int(std::size(items));
inline int index(std::string name){
    size_t n=0;
    for(char c:name)if(c>='A'&&c<='Z')name[n++]=char(c+32);
                   else if((c>='a'&&c<='z')||(c>='0'&&c<='9'))name[n++]=c;
    name.resize(n);
    static constexpr const char* names[]={"combatknife","grenade","flashbang","bazooka","usptactical","deagle","tasers","uzi","mp5","nailgun","m3super","spas12","blastcannon","ak47","m4a1","seekrifle","m249saw","m60","minigun","ruger","m98b","photonbeam","molotov","flaregun","flamethrower"};
    static_assert(std::size(names)==count);
    for(int i=0;i<count;++i)if(name==names[i])return i;
    if(name=="knife")return 0;
    if(name=="deserteagle")return 5;
    if(name=="usp")return 4;
    if(name=="m3")return 10;
    if(name=="spas")return 11;
    if(name=="m249")return 16;
    return -1;
}
struct UV{float u,v;};
struct Vertex{Vec3 pos;UV uv;float light;};
using Mesh=std::vector<Vertex>;
inline bool safe(Vec3 p){return std::abs(p.x)<8&&std::abs(p.y)<8&&std::abs(p.z)<8;}
inline bool parse(std::istream& stream,Mesh& dest){
    std::vector<Vec3> positions,normals;std::vector<UV> coords;
    Mesh part;std::string line;size_t bytes=0;
    while(std::getline(stream,line)){
        if(line.size()>2048||(bytes+=line.size()+1)>524288||part.size()>24000)return false;
        if(line.empty()||(line[0]!='v'&&line[0]!='f'))continue;
        std::istringstream row(line);row.imbue(std::locale::classic());
        std::string tag;row>>tag;
        if(tag=="v"||tag=="vn"){
            Vec3 p;
            if(!(row>>p.x>>p.y>>p.z)||!safe(p))return false;
            (tag=="v"?positions:normals).push_back(p);
        } else if(tag=="vt"){
            UV uv;if(!(row>>uv.u>>uv.v)||!(uv.u>=0&&uv.u<=1&&uv.v>=0&&uv.v<=1))return false;
            coords.push_back(uv);
        } else if(tag=="f"){
            Vertex first{},last{};int size=0;
            for(;;){
                row>>std::ws;if(row.eof())break;
                size_t v,t,n;char a,b;
                if(!(row>>v>>a>>t>>b>>n)||a!='/'||b!='/'||!v||v>positions.size()||
                    !t||t>coords.size()||!n||n>normals.size()||++size>8)return false;
                auto normal=normals[n-1];
                const float light=std::clamp(.78f+.31f*normal.z+.15f*normal.y-.09f*normal.x,.48f,1.18f);
                Vertex next{positions[v-1],coords[t-1],light};
                if(size==1)first=next;
                if(size>=3)part.insert(part.end(),{first,last,next});
                last=next;
            }
            if(size<3)return false;
        }
    }
    if(part.empty()||stream.bad())return false;
    dest.insert(dest.end(),part.begin(),part.end());return true;
}
inline bool load(const std::filesystem::path& root,const std::string& name,Mesh& out){
    auto p=root/(name+".obj");std::error_code ec;
    if(std::filesystem::file_size(p,ec)>524288||ec)return false;
    std::ifstream in(p);return in&&parse(in,out);
}
inline Mesh compose(const std::filesystem::path& root,int id,bool zombie=false){
    Mesh result;if(id<0||id>=count)return result;
    const auto& item=items[id];
    if(!load(root,std::string("playerWep")+item.mesh,result))return {};
    Mesh arms;
    if(load(root,std::string("playerArms")+item.pose+(zombie?"Zombie":"Guard"),arms)&&
       load(root,std::string("playerGloves")+item.pose,arms))result.insert(result.end(),arms.begin(),arms.end());
    return result;
}
}
