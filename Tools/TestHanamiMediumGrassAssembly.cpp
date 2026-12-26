#include "HanamiMediumGrassAssembly.h"
#include <cassert>
#include <iostream>
namespace M=WildwoodStudio::HanamiMediumGrassAssembly;
int main(){
 // Synthetic mask math only. Native actual source qualification never
 // inferred from this fixture. No native/optical acceptance.
 M::Form F{1,100,1,.4,.4,.25,.04,true,true,true,true};
 M::Candidate A{1,7,1,0.,0.,0.,0.,1.,.9,true,true,true,true,{{0.,0.,0.}},{}};
 for(int y=0;y<10;++y)for(int x=0;x<10;++x)A.WorldMask.insert({x,y});A.ActualPoseMaskAreaM2=.04;
 auto B=A;B.Id=2;B.X=.25;B.Roots={{.25,0.,0.}};B.WorldMask.clear();for(int y=0;y<10;++y)for(int x=9;x<19;++x)B.WorldMask.insert({x,y});
 auto C=B;C.Id=3;C.Scale=2.;
 M::Occupied O;O.CompleteCanonicalAndSupplement=true;O.ConservativeUnknownEnvelope.insert({0,0});O.ExactSourceMask.insert({1,0});
 M::Mask Eligible;for(int y=0;y<10;++y)for(int x=0;x<19;++x)Eligible.insert({x,y});
 auto P=M::Assemble({F},{A,B,C},O,Eligible,2,200,2);
 assert(P.Clumps.size()==2&&P.Added.Triangles==200&&P.Added.Roots==2&&P.AddedSourceMask.size()==188);
 assert(P.Added.SourceUnionM2>.075&&P.Added.SourceUnionM2<.076);
 assert(!P.AddedSourceMask.count({0,0})&&!P.AddedSourceMask.count({1,0}));
 O.CompleteCanonicalAndSupplement=false;assert(M::Assemble({F},{A,B},O,Eligible,2,200,2).Clumps.empty());
 O.CompleteCanonicalAndSupplement=true;F.ActualWindProof=false;assert(M::Assemble({F},{A,B},O,Eligible,2,200,2).Clumps.empty());
 std::cout<<"MEDIUM_GRASS_ASSEMBLY synthetic union_pixels="<<P.AddedSourceMask.size()<<" source_triangles="<<P.Added.Triangles<<" no_native=1\n";
}
