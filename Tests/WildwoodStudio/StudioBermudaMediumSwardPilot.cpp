#include "WildwoodStudio/BermudaMediumSwardPilot.h"
#include <cassert>
using namespace WildwoodStudio;
namespace G=WildwoodStudio::Ecology::BermudaMediumSwardPilot;
namespace M=WildwoodStudio::Ecology::BermudaMicroPatch;
int main()
{
    // Synthetic shape only; actual fixture must be generated from native fresh
    // verified root metadata before game enablement.
    G::Source Data;Data.SourceGeometryVerified=Data.SourceRootSeparationVerified=true;
    for(unsigned V=0;V<G::Parts;++V){auto& P=Data.Part[V];P.Variant=V;P.Triangles=30000;P.StaticRadiusM=.60;P.ClearanceRadiusM=.603;
        P.Roots={{0,{-.30,0.,-.30,0.}},{1,{.30,0.,.30,0.}}};}
    assert(G::Valid(Data));auto Rejected=Data;Rejected.SourceRootSeparationVerified=false;assert(!G::Valid(Rejected));
    auto Flat=[](double,double){ForestArt::Site H;H.Valid=true;H.HeightM=1.;H.Moisture=.8;H.RockPotential=.05;H.DrainageDistanceM=20.;return H;};
    const auto Light=[](double,double,const ForestArt::Site&){return .97;};const auto Patch=[](double,double){return .95;};const auto Clear=[](double,double,double){return true;};
    std::vector<G::Candidate> Pool;
    for(unsigned I=0;I<20;++I)Pool.push_back({I+1,I%2,double(I%5)*1.5,double(I/5)*1.5,0.,.9});
    unsigned Probes=0;const auto Heel=[&](double,double,double R){assert(R==.004);++Probes;return true;};
    auto Near=G::Near(Data,true,Pool,{},false,0.,0.,Flat,Light,Patch,Clear,Heel);
    assert(Near.Actual.Units==4&&Near.Actual.Triangles==120000&&Near.FitAttempts==4&&Probes==16);
    auto Cached=G::Near(Data,true,Pool,Near.Seats,true,0.,0.,Flat,Light,Patch,Clear,Heel);assert(Cached.Cached==4&&Cached.FitAttempts==0);
    auto RejectHeel=[](double,double,double){return false;};auto NotTrusted=G::Near(Data,true,Pool,Near.Seats,false,0.,0.,Flat,Light,Patch,Clear,RejectHeel);assert(NotTrusted.Seats.empty()&&NotTrusted.FitAttempts==G::MaximumNewFitAttempts&&NotTrusted.Deferred>0);
    auto Bowl=[&](double X,double Y){auto H=Flat(X,Y);H.HeightM+=.4*(X*X+Y*Y);return H;};
    auto Curved=G::Near(Data,true,{{1,0,0.,0.,0.,.9}},{},false,0.,0.,Bowl,Light,Patch,Clear,Clear);assert(Curved.Seats.empty()&&Curved.FitRejected==1);
    auto Wet=[&](double X,double Y){auto H=Flat(X,Y);H.Wet=true;return H;};auto Bad=G::Near(Data,true,Pool,{},false,0.,0.,Wet,Light,Patch,Clear,Clear);assert(Bad.Seats.empty()&&Bad.FitAttempts<=G::MaximumNewFitAttempts);
    const auto A=G::Discover(-1,0,204,Data,true,Flat,Light,Patch,Clear);const auto B=G::Discover(0,0,204,Data,true,Flat,Light,Patch,Clear);assert(!A.empty()&&!B.empty());for(const auto& X:A)for(const auto& Y:B)assert(X.Id!=Y.Id&&X.X<0.&&Y.X>0.);
}
