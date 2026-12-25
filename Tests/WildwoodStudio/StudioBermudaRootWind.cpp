#include "WildwoodStudio/BermudaRootWind.h"
#include "WildwoodStudio/BermudaTerrainSeat.h"
#include "BermudaPrivateNativeBottomFixture.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace WildwoodStudio::Ecology::BermudaWind;
int main(){
  auto RootData=ExactBermudaRoots();double Max=0.,Difference=0.;V3 Previous{};
  for(unsigned R=0;R<RootCount;++R){const auto Root=RootData.Roots[R];Input I{true,{4.,0.,0.},{Root.X,Root.Y,1.},{0.,0.,1.},0.,.7,(R+.5)/RootCount};
    assert(Dot(OffsetM(I),OffsetM(I))==0.);I.HeightM=.09;auto A=OffsetM(I);assert(A.X>0.&&A.Y==0.&&A.Z<0.);assert(std::abs(std::sqrt(A.X*A.X+(I.HeightM+A.Z)*(I.HeightM+A.Z))-I.HeightM)<1.e-12);
    Max=std::max(Max,std::sqrt(Dot(A,A)));if(R)Difference=std::max(Difference,std::sqrt(Dot(A-Previous,A-Previous)));Previous=A;
    I.ActualWindAvailable=false;assert(Dot(OffsetM(I),OffsetM(I))==0.);I.ActualWindAvailable=true;I.WindMps={0.,0.,8.};assert(Dot(OffsetM(I),OffsetM(I))==0.);
    I.WindMps={-.5,0.,0.};auto Low=OffsetM(I);assert(Low.X<0.&&std::abs(Low.X)<A.X);
    I.WindMps={-10.,0.,0.};auto Gust=OffsetM(I);assert(Gust.X<0.&&std::abs(Gust.X)>std::abs(Low.X));
    I.TimeS+=1.e-7;auto Adj=OffsetM(I);assert(std::sqrt(Dot(Gust-Adj,Gust-Adj))<1.e-5);
  }
  assert(Difference>.005&&Max<.06);Input Invalid{true,{4.,0.,0.},{},{0.,0.,1.},.09,.7,.1};assert(Dot(OffsetM(Invalid),OffsetM(Invalid))==0.);
  std::cout<<"Actual source root ordinals="<<RootCount<<" max offset="<<Max<<" differential="<<Difference<<'\n';
}
