#include "WildwoodStudio/HanamiMeadowStripDiagnostic.h"
#include <cassert>
#include <cstdio>
namespace D=WildwoodStudio::HanamiMeadowStripDiagnostic;
int main(){
 const std::array<D::Point,5> R{{{44.798963,96.35443},{36.798963,96.35443},{28.798963,96.35443},{36.798963,96.35443},{44.798963,96.35443}}};
 const auto S=D::Make(R);assert(S.Valid&&std::abs(S.LengthM-16.)<1.e-9);
 for(unsigned I=0;I<D::Bins;++I)for(unsigned J=0;J<D::SamplesPerBin;++J)assert(D::Bin(S,D::Sample(S,I,J))==int(I));
 assert(D::Bin(S,D::At(S,-.01,0.))<0&&D::Bin(S,D::At(S,16.01,0.))<0&&D::Bin(S,D::At(S,4.,.51))<0);
 auto Wrong=R;Wrong[3].Y+=.1;assert(!D::Make(Wrong).Valid);
 const std::array<D::Point,5> Signed{{{-10.,-16.},{-10.,-8.},{-10.,0.},{-10.,-8.},{-10.,-16.}}};
 const auto T=D::Make(Signed);assert(T.Valid&&D::Bin(T,D::At(T,3.5,.25))==3);
 auto A=D::At(S,1.5,0.);auto B=D::At(S,1.8,.2);
 std::vector<D::RootRecord> Root{{1,0,4294967295u,1,0,A.X,A.Y,3.,.021,.10},{2,7,11,4,0,B.X,B.Y,3.,-1.,-1.}};
 std::array<D::BinStock,D::Bins> Stock{};assert(D::Summarize(S,Root,Stock)&&Stock[1].Counts[1]==1&&Stock[1].Counts[4]==1&&Stock[1].RawProjectionUnknown==1&&Stock[1].EnvelopeUnknown==1&&Stock[1].RawProjectionKnownSum==.021);
 assert(Stock[0].RawProjectionUnknown==0&&Stock[0].Counts[4]==0); // no roots is not unknown projected area
 Root.push_back(Root[1]);assert(!D::Summarize(S,Root,Stock));Root.pop_back();Root[1].RawSourceProjectionM2=-.5;assert(!D::Summarize(S,Root,Stock));
 std::puts("PASS signed fixed walk strip, 64 midpoint samples, rooted per-bin stock, explicit unknown area and duplicate rejection");
}
