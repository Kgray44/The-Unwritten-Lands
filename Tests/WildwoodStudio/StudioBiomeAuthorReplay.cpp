#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomeRecipe.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

// A native-reader portable replay fixture, not a duplicate Python ecology
// simulation. Pass original authored TXT and CLI round-tripped native export.
int main(int argc,char** argv)
{
    if(argc!=3){std::cerr<<"Usage: StudioBiomeAuthorReplay original.txt export.txt\n";return 2;}
    std::ifstream Original(argv[1]),Export(argv[2]);
    auto A=WildwoodStudio::BiomeRecipe::Read(Original);
    auto B=WildwoodStudio::BiomeRecipe::Read(Export);
    if(!A||!B||A->Name!=B->Name||A->Size!=B->Size){std::cerr<<"Actual native reader rejected input or identity changed\n";return 1;}
    WildwoodStudio::TerrainRecipe T;T.Seed=0x57494c44574f4f44ull;T.HalfExtentM=256.;T.CellM=4.;
    T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
    const auto KeyA=A->Fingerprint(T),KeyB=B->Fingerprint(T);
    if(!KeyA||!KeyB||KeyA!=KeyB){std::cerr<<"Actual canonical native recipe fingerprint changed\n";return 1;}
    WildwoodStudio::TerrainField Field;
    if(!Field.Build(T)){std::cerr<<"Actual portable terrain build rejected\n";return 1;}
    unsigned Dry=0,Wet=0,Blend=0;
    for(int Y=-240;Y<=240;Y+=16)for(int X=-240;X<=240;X+=16){
        // Portable SampleMesh is not the actual adaptive collision owner.
        const auto Ground=Field.SampleMesh(X,Y,1.);
        const auto SA=A->Sample(Field,X,Y,Ground),SB=B->Sample(Field,X,Y,Ground);
        if(SA.State!=SB.State||SA.RegionCount!=SB.RegionCount||SA.LineageCount!=SB.LineageCount||SA.Ecology!=SB.Ecology)return 1;
        for(std::size_t I=0;I<SA.RegionCount;++I)
            if(SA.RegionWeights[I].RegionId!=SB.RegionWeights[I].RegionId||SA.RegionWeights[I].Weight!=SB.RegionWeights[I].Weight)return 1;
        for(std::size_t I=0;I<SA.LineageCount;++I)
            if(SA.ProposedLineages[I].LineageId!=SB.ProposedLineages[I].LineageId||SA.ProposedLineages[I].Share!=SB.ProposedLineages[I].Share)return 1;
        if(SA.State==WildwoodStudio::BiomeRecipe::Eco::Status::Dry){++Dry;if(SA.RegionCount>1)++Blend;}
        else if(SA.State==WildwoodStudio::BiomeRecipe::Eco::Status::Water)++Wet;
    }
    if(Dry==0||Wet==0)return 1;
    std::cout<<"Native reader replay "<<A->Name<<" fingerprint "<<std::hex<<std::setw(16)<<std::setfill('0')<<*KeyA
             <<std::dec<<" dry="<<Dry<<" wet="<<Wet<<" blended="<<Blend<<"\n";
    return 0;
}
