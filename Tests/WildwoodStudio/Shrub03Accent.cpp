#include "../../Source/UnwrittenLands/WildwoodStudio/Shrub03Accent.h"
#include <cassert>
#include <set>
#include <cstdio>
using namespace WildwoodStudio::Ecology::Shrub03;
int main(){
    Admission admitted{true,true,true,true,true,true};auto full=[](double,double){return Site{true,false,false,true,18.,.1,0.,.62,.55,.48,.12,8.};};
    auto clear=[](double,double,double){return true;};
    assert(Plan(42,0,0,{},RawExpected,320,full,clear).empty());
    auto absent=admitted;absent.ActualRootAndCrownMotion=false;assert(Plan(42,0,0,absent,RawExpected,320,full,clear).empty());
    auto wrong=RawExpected;wrong[2].MaxZ+=.001;assert(Plan(42,0,0,admitted,wrong,320,full,clear).empty());
    assert(Plan(42,0,0,admitted,RawExpected,0,full,clear).empty());
    std::set<std::uint64_t> ids;std::set<unsigned> variants;unsigned total=0,empty=0,wetTotal=0,shadeTotal=0,meadowTotal=0,blockedTotal=0;
    for(int y=-5;y<=5;++y)for(int x=-5;x<=5;++x){
        auto a=Plan(42,x,y,admitted,RawExpected,320,full,clear);assert(a==Plan(42,x,y,admitted,RawExpected,320,full,clear)&&a.size()<=PerTile);
        auto limited=Plan(42,x,y,admitted,RawExpected,1,full,clear);assert(limited.size()<=1&&std::equal(limited.begin(),limited.end(),a.begin()));
        total+=unsigned(a.size());empty+=unsigned(a.empty());
        for(auto p:a){assert(ids.insert(p.Id).second&&p.Variant<4&&p.Scale>=.90&&p.Scale<=1.05&&Cell(p.RootX,TileM)==x&&Cell(p.RootY,TileM)==y);variants.insert(p.Variant);const auto b=RawExpected[p.Variant];const double actualZ=p.OriginZ+p.Scale*b.MinZ;assert(std::abs(actualZ-17.997)<1.e-8);}
        auto wet=[&](double a,double b){auto s=full(a,b);s.Wet=true;s.WaterDepthM=.01;return s;};
        auto shade=[&](double a,double b){auto s=full(a,b);s.Exposure=.10;s.Canopy=.95;return s;};
        auto meadow=[&](double a,double b){auto s=full(a,b);s.Exposure=.95;s.Canopy=.05;return s;};
        wetTotal+=unsigned(Plan(42,x,y,admitted,RawExpected,320,wet,clear).size());shadeTotal+=unsigned(Plan(42,x,y,admitted,RawExpected,320,shade,clear).size());meadowTotal+=unsigned(Plan(42,x,y,admitted,RawExpected,320,meadow,clear).size());blockedTotal+=unsigned(Plan(42,x,y,admitted,RawExpected,320,full,[](double,double,double){return false;}).size());
    }
    assert(total>100&&total<=121*PerTile&&empty>0&&variants.size()==4&&wetTotal==0&&shadeTotal==0&&meadowTotal==0&&blockedTotal==0);
    std::printf("SHRUB03 independent accent source fixture: %u placements, %zu variants, %u empty tiles; no wet/shade/meadow/blocked admission\n",total,variants.size(),empty);
}
