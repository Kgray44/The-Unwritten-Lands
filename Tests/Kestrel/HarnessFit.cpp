#include "../../Source/UnwrittenLands/Kestrel/MechanicalWing.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include "../../Source/UnwrittenLands/Kestrel/PresentationCadence.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
using namespace Kestrel::Mechanical;
void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
Vec Rotate(Vec P,double Pitch,double Bank){
 const Vec A{P.x*std::cos(Pitch)-P.z*std::sin(Pitch),P.y,P.x*std::sin(Pitch)+P.z*std::cos(Pitch)};
 return {A.x,A.y*std::cos(Bank)-A.z*std::sin(Bank),A.y*std::sin(Bank)+A.z*std::cos(Bank)};
}
int main(){
 const Rig rig=Derive(Example(Archetype::Sparrow)).R;
 const auto wing=Pose(rig,1.,{300,1.4,.3,1.});
 HarnessBody baseline;const auto oldMesh=Harness(wing,baseline);
 int poses=0;double maxRadialError=0.,maxUnderThigh=0.;
 for(double pitch:{0.,.25,.80,1.35})for(double bank:{-.75,0.,.75})for(int gait=0;gait<9;++gait){
   HarnessBody F;
   for(std::size_t i=0;i<2;++i){
     const double side=i?1.:-1.;
     const double stride=(gait-4)*.075*side;
     const Vec hip{0.,side*13.,-12.};const auto knee=hip+Rotate({0.,0.,-43.},pitch+stride,bank);
     const auto a=F.Leg[i].front(),b=F.Leg[i].back();
     Check(FitLegRing(F,i,hip,knee,Rotate({1.,0.,0.},pitch+stride,bank),Rotate({0.,side,0.},pitch+stride,bank)),"valid articulated upper-thigh fit");
     const auto& ring=F.LegFit[i];Check(ring.Valid&&ring.FrontRadius<12.1&&ring.OuterRadius<11.1,"bounded clothed thigh radius");
     Check((F.Leg[i].front()-a).Length()<1.e-8&&(F.Leg[i].back()-b).Length()<1.e-8,"board anchors never drift with gait or bank");
     const auto S=RibbonSamples(F.Leg[i],F.LegOut[i],&ring);
     for(std::size_t n=8;n<=28;++n){
       const auto D=S[n].Center-ring.Center;
       const double radial=std::hypot(D.Dot(ring.Front)/ring.FrontRadius,D.Dot(ring.Outer)/ring.OuterRadius);
       maxRadialError=std::max(maxRadialError,std::abs(radial-1.));
       maxUnderThigh=std::max(maxUnderThigh,(S[n].Center-hip).Dot(ring.Axis));
       Check(std::abs(radial-1.)<1.e-8&&std::abs(D.Dot(ring.Axis))<1.e-8,"curved ribbon remains on ellipse, not suspended or penetrating");
       Check(std::abs(S[n].Side.Dot(S[n].Normal))<1.e-6&&S[n].Center.Finite(500),"continuous valid transport surface");
       Check(S[n].Normal.Dot(Unit(ring.Front*(D.Dot(ring.Front)/(ring.FrontRadius*ring.FrontRadius))+ring.Outer*(D.Dot(ring.Outer)/(ring.OuterRadius*ring.OuterRadius))))>.75,"outward-facing moving strap frame");
       if(n>8)Check(S[n].Side.Dot(S[n-1].Side)>.5,"no adjacent strap flip");
     }
     Mesh buckle;StrapBuckle(buckle,S[20],2.8,2.);
     for(const auto& v:buckle.Vertices)Check((v.P-S[20].Center).Dot(S[20].Normal)>.15-1.e-8,"buckle rides the leather outside face");
   }
   auto mesh=Harness(wing,F);
   for(std::size_t i=0;i<Sections;++i)Check(mesh[i].Vertices.size()==oldMesh[i].Vertices.size()&&mesh[i].Indices==oldMesh[i].Indices,"same topology for Unreal procedural updates");
   ++poses;
 }
 Check(maxUnderThigh<14.,"webbing hugs upper thigh instead of dangling toward knee");
 Vec slack{22.,12.,7.};const auto original=slack;
 Check(SnugFrontGuide(slack,{0,0,0},{1,0,0},{0,1,0},19.)&&slack.x<original.x&&original.x-slack.x<=4.000001&&slack.y==original.y&&slack.z==original.z,"bounded shoulder slack is reduced without pulling through uncertain clothing");
 const RibbonSample Inward{{0,0,0},{0,-1,0},{-1,0,0}};Mesh shoulderBuckle;
 StrapBuckle(shoulderBuckle,Inward,3.1,2.4,{1,0,0});
 for(const auto& v:shoulderBuckle.Vertices)Check(v.P.x>.15-1.e-8,"shoulder buckle sits on the body-exterior leather surface");
 HarnessBody missing;
 auto before=missing.Leg[0];
 Check(!FitLegRing(missing,0,{0,0,0},{0,0,0},{1,0,0},{0,-1,0})&&!missing.LegFit[0].Valid&&missing.Leg[0]==before,"bad/missing skeleton safely retains existing fit");
 PresentationCadence C;int frames=0;for(int i=0;i<120;++i)frames+=C.Due(1./120.,60.,true);
 Check(frames==60,"preserve bounded 60Hz cadence");
 std::printf("PASS %d stand/gait/crouch/bank transforms; max elliptical error %.10f, upper-thigh station %.2fcm, strap topology stable\n",poses,maxRadialError,maxUnderThigh);
}
