#include "first_person_feedback.h"
#include "first_person_models.h"
#include "first_person_presentation.h"
#include "music_catalog.h"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
 using namespace ssc_fp;
 Feedback f;f.fire(5,1,3,300);assert(f.shot==0);
 f.bind(5);f.fire(6,1,3,300);f.fire(5,0,3,300);f.fire(5,1,0,300);assert(f.shot==0);
 f.fire(5,5,3,400);assert(f.shot==400&&f.kick(414)>.7f&&f.kick(487)<.2f&&f.kick(545)==0);
 f.hit(5,5,0,10,500);f.hit(6,3,0,10,500);f.hit(5,3,0,0,500);f.hit(5,3,0,NAN,500);f.hit(5,3,4,1,500);assert(f.impact==0);
 f.hit(5,3,1,5,500);assert(f.marker(499)==0&&f.marker(500)==1&&f.marker(630)<.4f&&f.marker(665)==0);
 f.hit(5,4,2,1,710);assert(f.marker(710)==1);f.bind(0);assert(!f.impact&&!f.shot);
 Magazine m;
 assert(!m.observe(1,2,3,5,6,100));
 assert(m.observe(1,2,3,4,6,110));
 assert(!m.observe(1,2,3,4,6,120));
 assert(!m.observe(1,2,3,6,6,130));
 assert(!m.observe(1,3,3,2,6,140));
 assert(!m.observe(1,3,4,1,6,150));
 assert(!m.observe(1,3,4,0,6,450));
 assert(!m.observe(1,3,4,10,6,460));
 assert(!m.observe(1,3,4,1,6,470));
 assert(m.observe(1,3,4,0,6,490));
 using namespace ssc_fp::models;
 assert(index("AK-47")==13&&index("USP Tactical")==4&&index("Combat Knife")==0&&index("???")==-1);
 std::istringstream bad("v 0 0 0\nvt 0 0\nvn 0 0 1\nf 1/1/1 1/1/1 9/1/1\n");Mesh invalid;
 assert(!parse(bad,invalid)&&invalid.empty());assert(argc==2);
 auto root=std::filesystem::path(argv[1]).parent_path()/"data"/"models";
 for(int i=0;i<count;++i){
    auto& item=items[i];Mesh mesh;
    for(auto name:{std::string("playerWep")+item.mesh,std::string("playerArms")+item.pose+"Guard",std::string("playerGloves")+item.pose}){
        if(!load(root,name,mesh)){std::cerr<<name<<" failed\n";return 1;}
    }
    assert(compose(root,i).size()==mesh.size()&&mesh.size()%3==0);
    if(i>0){
        Mesh arms;assert(load(root,std::string("playerArms")+item.pose+"Zombie",arms));
        assert(compose(root,i,true).size()>arms.size());
    }
 }
 int tracks=0;
 for(auto& e:std::filesystem::directory_iterator(root.parent_path()/"sounds"))
    if(e.path().extension()==".ogg"&&ssc_sound::used_music(e.path()))tracks++;
 assert(tracks==28&&!ssc_sound::used_music("trainingDay.ogg"));
 for(auto name:{"jingleBells","carolOfTheBells","cyberOfTheBells","deckTheHalls","sugarPlum"})
    assert(ssc_sound::used_music(std::string(name)+".ogg"));
 for(auto v:{Vec3{0,0,2000},Vec3{1300,-50,-100},Vec3{0,0,-450},Vec3{-1800,20,90}}){
    auto shot=flight({0,0,300},{20,0,300},v,.25,{});
    assert(shot.head.x==15&&shot.radius>0&&shot.length>4*shot.radius);
    assert(std::abs(dot(shot.side,shot.up))<.001f&&std::abs(dot(shot.axis,shot.up))<.001f);
    assert(dot(shot.axis,v)>0);
 }
 assert(!flight({},{},{},1,{}).radius&&!flight({},{},{1,0,40},NAN,{}).radius);
 assert(!flight({0,0,300},{0,0,300},{0,NAN,2},0,{}).radius);
 float matrix[]={0,1,0,0,-1,0,0,0,0,0,1,0,20,10,-450,1};
 face_drop(matrix,0,1,19);assert(matrix[0]==1&&matrix[5]==1&&matrix[12]==20&&matrix[13]==-9&&matrix[14]==-450);
 assert(lower_item(-60*rad,0)>.2f&&lower_item(-60*rad,1)==0&&lower_item(0,0)==0);
 View aimDown{0,-10*rad};
 auto ground=pick_end(aimDown,standing_eye({}),0);
 assert(-ground.y>650&&-ground.y<655&&ground.z<.001f);
 assert(-pick_end(aimDown,standing_eye({}),0).y > -pick_end(aimDown,{0,0,64},0).y*1.75f);
 std::cout<<"PASS 28 music tracks, 24 zombie poses, shot interpolation, 3D axes, loot, ground reach\n";
 std::cout<<"PASS 25 local poses, invalid geometry, hit attribution, shot confirmation, fade and reset\n";
}
