#include "Aether/FirstLight.h"
#include "Aether/BerthSurvey.h"
#include "Artisan/WorkshopRecord.h"
#include <cassert>
#include <iostream>

using namespace Aether;
static bool command(Session& s,const std::string& c){return s.submit(s.log.size()+1,c).ok;}
static void enter(Session& s,const std::string& c){assert(command(s,c));}
static void refuse(Session& s,const std::string& c){
    auto before=s.save();
    assert(!command(s,c)&&s.save()==before);
}
static void terrain(){
    auto clear=[](double,double,double){return false;};
    auto plain=[](int x,int){return Footing{true,false,x/24.};};
    assert(surveyBerth(plain,clear)==BerthFit::Clear);
    assert(surveyBerth(plain,[](double floor,double radius,double half){
        return floor==17&&radius==240&&half==164;})==BerthFit::Blocked);
    assert(surveyBerth([](int x,int y){return Footing{true,x==120&&y==-120,0};},clear)==BerthFit::Water);
    assert(surveyBerth([](int x,int){return Footing{true,false,x/20.};},clear)==BerthFit::Grade);
    assert(surveyBerth([](int,int){return Footing{true,false,NAN};},clear)==BerthFit::Unknown);
    assert(surveyBerth([](int,int){return Footing{};},clear)==BerthFit::Unknown);
    const Coast::Field field{1166,512.,84.};
    auto site=[&](int east,int north){return surveyBerth([&](int x,int y){
        auto f=Coast::RillFace((east+x*.01)*.25,(north+y*.01)*.25);
        auto h=[&](int a,int b){return Coast::TerrainHeight(field,7,4.*a,4.*b);};
        const double z=f.At(h(f.X,f.Y),h(f.X+f.Step,f.Y),h(f.X,f.Y+f.Step));
        return Footing{true,z<=2.,z*100.};
    },clear);
    };
    assert(site(-248,-240)==BerthFit::Grade);
    for(int x=-256;x<=-224;x+=4)for(int y=-256;y<=-224;y+=4)
        if(site(x,y)==BerthFit::Clear){
            std::cout<<"PASS clear dry patch "<<x<<","<<y<<" m, rejected ridge slope"<<std::endl;
            return;
        }
    assert(false);
}
int main(){
    terrain();
    Session field(31,1,7);
    enter(field,"awakening");enter(field,"bank");
    for(auto c:{"loft log","wind port","prove coils","rig hull","retire kit"})refuse(field,c);
    Session s;
    enter(s,"awakening");enter(s,"prepared");
    assert(!s.submit(s.log.size()+1,"loft log",{false}).ok);
    enter(s,"loft log");
    refuse(s,"survey log");refuse(s,"turn form");
    enter(s,"clamp blank");enter(s,"release blank");enter(s,"clamp blank");
    auto serial=s.log.size()+1;
    enter(s,"turn form");
    assert(s.submit(serial,"turn form").ok&&!s.submit(serial,"release blank").ok);
    assert(s.yard.shop.crankJ==100);
    refuse(s,"release blank");
    Artisan::BatchJob loaded;
    assert(Artisan::DecodeWorkshop(Artisan::EncodeWorkshop(s.yard.shop.job),1,loaded)&&loaded.ProgressJ==80);
    auto blocked=s;
    auto& graph=blocked.stock.graph;
    graph.Nodes[Quartermaster::FindPack(graph,821)].Pinned=true;
    refuse(blocked,"turn form");assert(blocked.yard.shop.crankJ==100);
    for(auto c:{"turn form","clamp blank","turn form","turn form"})enter(s,c);
    auto& j=s.yard.shop;
    assert(j.job.Done==2&&j.crankJ==400&&j.lossJ==80&&!s.stock.parent(821)&&!s.stock.parent(822));
    refuse(s,"turn form");refuse(s,"wind starboard");
    auto pinned=s;
    auto& pg=pinned.stock.graph;
    pg.Nodes[Quartermaster::FindPack(pg,823)].Pinned=true;
    refuse(pinned,"wind port");assert(pinned.stock.parent(826)==803);
    for(auto c:{"wind port","reverse starboard","lace sail"})enter(s,c);
    refuse(s,"prove coils");assert(s.stock.core.joules==600);
    enter(s,"swap leads");
    auto low=s;low.stock.core.joules=9;refuse(low,"prove coils");
    const auto revision=s.stock.core.revision;
    serial=s.log.size()+1;
    enter(s,"prove coils");
    assert(s.submit(serial,"prove coils").ok);
    assert(s.stock.core.revision==revision+1&&s.stock.core.joules==590&&std::abs(j.wireJ-2.5)<1.e-10&&std::abs(j.brakeJ-7.5)<1.e-10);
    refuse(s,"prove coils");refuse(s,"swap leads");
    for(auto c:{"sling log","land log","saw billet","carve light","shape rudder","ridge hull"})enter(s,c);
    refuse(s,"retire kit");
    auto broken=s;
    broken.yard.shop.history[6].Parents[0]={822,84822};
    assert(!broken.yard.intact(broken.stock)&&broken.save().empty());
    refuse(broken,"board deck 80");
    assert(!s.submit(s.log.size()+1,"retire kit",{},10).ok);
    for(auto c:{"board deck 80","launch ship","lost footing","reset catches","pack hull","retire kit"})enter(s,c);
    refuse(s,"retire kit");refuse(s,"rig hull");
    for(Id piece:{823,824,825,826,827,828,829})assert(s.stock.parent(piece)==803);
    const int reserve=s.lift.source;
    for(auto c:{"wind port","wind starboard","lace sail","prove coils","rig hull"})enter(s,c);
    Session cold;
    assert(cold.restore(s.save())&&cold.stock.graph==s.stock.graph&&cold.yard.shop.history==j.history);
    assert(cold.lift.source==reserve&&cold.stock.core.joules==580&&cold.yard.shop.crankJ==400);
    std::cout<<"PASS lift shop, Coast survey, 400 J crank, 320 J cut, 380 g shavings, 2 proofs, rig "<<reserve<<" J\n";
}
