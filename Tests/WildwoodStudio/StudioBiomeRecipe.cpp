#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomeRecipe.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iomanip>
namespace R=WildwoodStudio::BiomeRecipe;
namespace W=WildwoodStudio;
using R::Eco::Status;
static bool Admit(const char* S){std::istringstream In(S);return R::Read(In).has_value();}
int main(int argc,char** argv){
    assert(argc==2||argc==3);std::ifstream In(argv[1]);const auto Data=R::Read(In);assert(Data&&Data->Size==3);
    const auto Copy=*Data;assert(Copy.Name=="blossom-and-ridge-study");
    constexpr const char* Good="biome-map 1 study\nregion 1 a background 0 0 0 0 0 1 .65 -.8 .6 .28 86\n";
    assert(Admit(Good));assert(!Admit("biome-map 2 study\n"));
    assert(!Admit((std::string(Good)+"region 1 b local 0 0 10 60 3 1 .65 -.8 .6 .28 86\n").c_str()));
    assert(!Admit((std::string(Good)+"family a mixed 1 1 1 1 60 70 60 50 30 40 40 10 40\n").c_str()));
    assert(!Admit((std::string(Good)+"accent a 1001 2 3 22 .15\n").c_str()));
    assert(!Admit((std::string(Good)+"region 2 b background 0 0 0 0 0 1 .65 -.8 .6 .28 86\n").c_str()));
    assert(!Admit((std::string(Good)+"region 2 b local 0 0 10 12 2 1 .65 -.8 .6 .28 86\n").c_str()));
    W::TerrainRecipe Terrain;Terrain.Seed=92461;Terrain.HalfExtentM=256.;W::TerrainField Field;assert(Field.Build(Terrain));
    const auto Identity=Copy.Fingerprint(Terrain);assert(Identity);auto Reordered=Copy;std::swap(Reordered.Regions[0],Reordered.Regions[2]);assert(Reordered.Fingerprint(Terrain)==Identity);
    unsigned Dry=0,Cross=0,Water=0;std::ofstream CSV;if(argc==3){CSV.open(argv[2]);assert(CSV);CSV<<"x_m,y_m,status,region7,region9,region13,conifer,hardwood,pioneer,wetwood,density,closure,shrub,grass,moss,litter,deadwood";for(auto Name:R::FamilyNames)CSV<<",family-"<<Name;CSV<<"\n";CSV<<std::setprecision(9);}
    for(int y=-240;y<=240;y+=8)for(int x=-240;x<=240;x+=8){
        const auto Ground=Field.SampleMesh(x,y,1.);const auto S=Copy.Sample(Field,x,y,Ground);if(S.State==Status::Water)++Water;
        if(S.State!=Status::Dry){if(CSV)CSV<<x<<','<<y<<','<<(S.State==Status::Water?"water":"missing")<<"\n";continue;}
        ++Dry;const auto B=Reordered.Sample(Field,x,y,Ground);assert(B.Ecology==S.Ecology&&S.RegionCount>0);
        double Sum=0.;std::array<double,3> Weight{};
        for(std::size_t I=0;I<S.RegionCount;++I){const auto& V=S.RegionWeights[I];Sum+=V.Weight;assert(V.Weight>0.&&V.Weight<=1.);Weight[V.RegionId==7?0u:V.RegionId==9?1u:2u]=V.Weight;}
        assert(std::abs(Sum-1.)<1.e-10);if(S.RegionCount>1)++Cross;
        if(CSV){const auto& C=S.Ecology;CSV<<x<<','<<y<<",dry,"<<Weight[0]<<','<<Weight[1]<<','<<Weight[2]<<','<<C.Conifer<<','<<C.Hardwood<<','<<C.Pioneer<<','<<C.Wetwood<<','<<C.Density<<','<<C.Closure<<','<<C.Shrub<<','<<C.Grass<<','<<C.Moss<<','<<C.Litter<<','<<C.Deadwood;for(float V:C.Weights)CSV<<','<<V;CSV<<"\n";}
    }
    assert(Dry>100&&Cross>20&&Water>0);std::cout<<"Authored data dry="<<Dry<<" blended="<<Cross<<" water="<<Water<<"\n";
}
