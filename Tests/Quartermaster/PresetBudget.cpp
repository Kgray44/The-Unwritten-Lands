#include "../../Source/UnwrittenLands/Quartermaster/ExpeditionPreset.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
int main()
{
    const PackLimits root{1000000,10000000,{5000,5000,5000},{5000,5000,5000}};
    const PackLimits tiny{100,100,{50,50,50},{50,50,50}};
    PackGraph g{};g.World=1;g.Revision=1;g.Count=54;
    g.Nodes[0]={1,0,{1,1,{1,1,1}},root,true,false,false};
    g.Nodes[1]={2,0,{1,1,{1,1,1}},root,true,false,false};
    for(std::size_t I=2;I<6;++I)g.Nodes[I]={I+1,1,{100,1000,{100,100,100}},tiny,true,false,false};
    for(std::size_t I=6;I<54;++I)g.Nodes[I]={I+1,2,{1000,1000,{100,100,100}},{},false,false,false};
    std::array<PresetRole,8> Roles{};
    for(std::size_t I=0;I<Roles.size();++I) {
        Roles[I].Id=100+I;Roles[I].Required=true;Roles[I].Count=6;
        for(std::size_t J=0;J<6;++J)Roles[I].Options[J]={7+I*6+J,false,true,4,{3,4,5,6}};
    }
    const auto Start=std::chrono::steady_clock::now();
    const auto P=PlanPreset(g,1,1,Roles,false);
    const double Ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-Start).count();
    if(P.Status!=PresetStatus::SearchLimit||P.Graph!=g||P.Trials>32)return 1;
    std::printf("PASS Quartermaster PresetBudget: %zu candidate combinations, %.3f ms, unchanged kit\n",P.Trials,Ms);
}
