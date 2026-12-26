#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <set>
#include <tuple>
#include <vector>
namespace WildwoodStudio::HanamiMeadowStripDiagnostic {
inline constexpr unsigned Bins=16,SamplesPerBin=4,MaxRootRecords=65536;
inline constexpr double WidthM=1.,SampleAreaM2=.25;
struct Point{double X=0.,Y=0.;};
struct Strip{Point Start,End;double UX=0.,UY=0.,LengthM=0.;bool Valid=false;};
inline double Distance(Point A,Point B){return std::hypot(A.X-B.X,A.Y-B.Y);}
inline Strip Make(const std::array<Point,5>& Route){
 for(const auto& P:Route)if(!std::isfinite(P.X+P.Y))return {};
 const auto A=Route[2],B=Route[0];const double D=Distance(A,B);
 if(!std::isfinite(D)||std::abs(D-16.)>.01||Distance(Route[4],B)>.01||Distance(Route[3],Route[1])>.01||
    Distance(Route[1],{.5*(A.X+B.X),.5*(A.Y+B.Y)})>.01)return {};
 return {A,B,(B.X-A.X)/D,(B.Y-A.Y)/D,D,true};
}
inline Point At(const Strip& S,double Along,double Cross){return {S.Start.X+Along*S.UX-Cross*S.UY,S.Start.Y+Along*S.UY+Cross*S.UX};}
inline int Bin(const Strip& S,Point P){
 if(!S.Valid||!std::isfinite(P.X+P.Y))return -1;
 const double X=P.X-S.Start.X,Y=P.Y-S.Start.Y,A=X*S.UX+Y*S.UY,C=-X*S.UY+Y*S.UX;
 // Half-open signed strip; the last metre ends exactly at the source route.
 if(A<0.||A>=S.LengthM||C<-.5||C>=.5)return -1;
 const int I=int(std::floor(A*Bins/S.LengthM));return I>=0&&I<int(Bins)?I:-1;
}
inline Point Sample(const Strip& S,unsigned I,unsigned J){
 const double Along=(double(I)+.25+.5*double(J%2))*S.LengthM/double(Bins),Cross=-.25+.5*double(J/2);
 return At(S,Along,Cross);
}
enum class Kind:std::uint32_t{OrdinaryOrV9=0,BroadField=1,HabitatRecovery=2,Horizon=3,AtlasBlade=4};
// Actual native root center/heel position, source role and row generation.
// Projection is raw source top-area, neither clipped to the bin nor opacity;
// Envelope is native transformed AABB footprint, not source projected union.
// -1 is explicitly unknown, not zero coverage.
struct RootRecord{
 std::uint64_t Id=0;
 std::uint32_t Generation=0,Ordinal=std::numeric_limits<std::uint32_t>::max(),Role=0,Variant=0;
 double X=0.,Y=0.,Z=0.,RawSourceProjectionM2=-1.,EnvelopeM2=-1.;
};
static_assert(sizeof(RootRecord)==64&&sizeof(double)==8&&std::numeric_limits<double>::is_iec559);
struct BinStock{std::array<unsigned,5> Counts{};unsigned RawProjectionUnknown=0,EnvelopeUnknown=0;double RawProjectionKnownSum=0.,EnvelopeKnownSum=0.;};
inline bool Summarize(const Strip& S,const std::vector<RootRecord>& Rows,std::array<BinStock,Bins>& Out){
 if(!S.Valid||Rows.size()>MaxRootRecords)return false;Out={};
 std::set<std::tuple<std::uint64_t,std::uint32_t,std::uint32_t>> Seen;
 for(const auto& R:Rows){
  const int I=Bin(S,{R.X,R.Y});
  if(!R.Id||I<0||R.Role>std::uint32_t(Kind::AtlasBlade)||!std::isfinite(R.Z+R.RawSourceProjectionM2+R.EnvelopeM2)||(R.RawSourceProjectionM2<0.&&R.RawSourceProjectionM2!=-1.)||(R.EnvelopeM2<0.&&R.EnvelopeM2!=-1.)||
     !Seen.emplace(R.Id,R.Generation,R.Ordinal).second)return false;
  auto& C=Out[std::size_t(I)];++C.Counts[R.Role];
  if(R.RawSourceProjectionM2<0.)++C.RawProjectionUnknown;else C.RawProjectionKnownSum+=R.RawSourceProjectionM2;
  if(R.EnvelopeM2<0.)++C.EnvelopeUnknown;else C.EnvelopeKnownSum+=R.EnvelopeM2;
 }
 return true;
}
}
