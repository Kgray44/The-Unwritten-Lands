#include "../../Source/UnwrittenLands/Quartermaster/PackGraph.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b, const char* What) { if (!b) { std::fprintf(stderr,"%s\n",What); std::exit(1); } }
int main()
{
    const PackLimits bag{10000,18000,{600,350,250},{600,350,250}};
    const PackLimits pouch{3000,4000,{250,200,150},{250,200,150}};
    const PackLimits person{15000,50000,{1100,800,500},{1100,800,500}};
    const PackLimits shelf{50000,100000,{1500,1000,1000},{1500,1000,1000}};
    PackGraph g{};
    g.World=7; g.Revision=1; g.Count=7;
    g.Nodes[0]={1,0,{100,1000,{100,100,100}},person,true,false,false};
    g.Nodes[1]={2,0,{100,1000,{100,100,100}},shelf,true,false,false};
    g.Nodes[2]={3,1,{1000,20000,{600,350,250}},bag,true,false,false};
    g.Nodes[3]={4,3,{200,5000,{250,200,150}},pouch,true,false,false};
    g.Nodes[4]={5,4,{500,500,{100,100,100}},{},false,false,false};
    g.Nodes[5]={6,1,{100,100,{50,50,50}},{},false,true,false}; // pinned belt camera
    g.Nodes[6]={7,2,{13000,1000,{200,100,100}},{},false,false,false};
    Check(ValidateGraph(g)==PackResult::Ready,"valid nested graph");
    const auto mass=LoadOf(g,3);
    Check(mass.Valid && mass.Contents.MassGrams==700 && mass.Contents.VolumeCm3==5000,"count nested mass, exterior volume only");
    const auto source=g;
    auto p=MovePack(g,{7,1,3,2,true,true,true});
    Check(p.Status==PackResult::Ready && p.Graph.Nodes[2].Parent==2 && p.Graph.Nodes[4].Parent==4,"set down entire pack");
    Check(LoadOf(p.Graph,1).Contents.MassGrams==100,"camera remains on belt");
    Check(LoadOf(p.Graph,3).Contents.MassGrams==700,"contents remain intact");
    Check(g==source,"preview does not mutate authority");
    Check(MovePack(g,{7,1,3,4,true,true,true}).Status==PackResult::Cycle,"cannot contain ancestor");
    Check(MovePack(g,{7,1,6,3,true,true,true}).Status==PackResult::Pinned,"pinned gear preserved");
    Check(MovePack(g,{7,1,3,2,true,false,true}).Status==PackResult::Denied,"access denied");
    Check(MovePack(g,{7,1,3,2,true,true,false}).Status==PackResult::Denied,"no physical reach");
    Check(MovePack(g,{7,0,3,2,true,true,true}).Status==PackResult::Stale,"stale snapshot");
    Check(MovePack(g,{7,1,7,3,true,true,true}).Status==PackResult::Mass,"bag mass exceeded");
    auto sealed=g; sealed.Nodes[3].Sealed=true;
    Check(MovePack(sealed,{7,1,5,3,true,true,true}).Status==PackResult::Sealed,"sealed pouch keeps goods");
    auto bad=g; bad.Nodes[4].Id=4;
    Check(ValidateGraph(bad)==PackResult::Invalid,"duplicate identity");
    bad=g; bad.Nodes[2].Parent=4;
    Check(ValidateGraph(bad)==PackResult::Cycle,"corrupt cycle");
    bad=g; bad.Nodes[4].Shell.MassGrams=4000;
    Check(ValidateGraph(bad)==PackResult::Mass,"nested load checked");
    std::puts("PASS Quartermaster PackGraph: nested custody, atomic previews, limits, access, pins");
}
