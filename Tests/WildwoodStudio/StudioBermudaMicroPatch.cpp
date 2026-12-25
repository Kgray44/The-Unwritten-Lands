#include "WildwoodStudio/BermudaMicroPatch.h"
#include "BermudaPrivateMicroPatchFixture.h" // generated privately from exact source manifest, never public assets
#include <cassert>
#include <iostream>
using namespace WildwoodStudio;
using namespace WildwoodStudio::Ecology::BermudaMicroPatch;
int main()
{
    const auto Data=ExactBermudaMicroParts();assert(Valid(Data));
    auto Invalid=Data;Invalid.Part[1].Roots.front().OriginalOrdinal=Invalid.Part[0].Roots.front().OriginalOrdinal;assert(!Valid(Invalid));
    auto Flat=[](double,double){ForestArt::Site H;H.Valid=true;H.HeightM=1.;H.Moisture=.8;H.RockPotential=.05;H.DrainageDistanceM=20.;return H;};
    const auto Light=[](double,double,const ForestArt::Site&){return .97;};
    const auto Patch=[](double,double){return .95;};
    const auto Clear=[](double,double,double){return true;};
    for(const auto& Part:Data.Part){
        Seat S;unsigned Roots=0;
        auto Probe=[&](double,double,double Radius){assert(Radius==.004);++Roots;return true;};
        assert(FitAt(Part,1,0.,0.,0.,.5,Flat,Light,Patch,Clear,Probe,S)==Disposition::Accepted);
        assert(Roots==2*Part.Roots.size()&&S.Pose.MaxResidualM==0.);
        auto Bowl=[&](double X,double Y){auto H=Flat(X,Y);H.HeightM+=.18*(X*X+Y*Y);H.Slope=.18*2*std::hypot(X,Y);H.NormalZ=1./std::sqrt(1.+H.Slope*H.Slope);H.NormalX=-.36*X*H.NormalZ;H.NormalY=-.36*Y*H.NormalZ;return H;};
        assert(FitAt(Part,2,0.,0.,0.,.5,Bowl,Light,Patch,Clear,Clear,S)==Disposition::Accepted);
        assert(S.Pose.MaxResidualM<.008);
        auto HeelReject=[](double,double,double){return false;};
        assert(FitAt(Part,3,0.,0.,0.,.5,Flat,Light,Patch,Clear,HeelReject,S)==Disposition::Clearance);
        auto Wet=[&](double X,double Y){auto H=Flat(X,Y);H.Wet=true;return H;};
        assert(FitAt(Part,4,0.,0.,0.,.5,Wet,Light,Patch,Clear,Clear,S)==Disposition::Habitat);
    }
    auto A=Build(0,0,102,Data,true,Flat,Light,Patch,Clear,Clear);auto B=Build(-1,0,102,Data,true,Flat,Light,Patch,Clear,Clear);
    assert(!A.Seats.empty()&&!B.Seats.empty());
    assert(A.Considered==A.HabitatRejected+A.FitRejected+A.ClearanceRejected+A.BudgetRejected+A.Seats.size());
    assert(A.Submitted.Units<=TileUnits&&A.Submitted.Triangles<=TileTriangles&&A.Submitted.Roots<=TileRoots);
    for(const auto& X:A.Seats)for(const auto& Y:B.Seats)assert(X.Pose.Id!=Y.Pose.Id&&std::hypot(X.Pose.X-Y.Pose.X,X.Pose.Y-Y.Pose.Y)>=X.RadiusM+Y.RadiusM);
    std::vector<Seat> Pool=A.Seats;Pool.insert(Pool.end(),B.Seats.begin(),B.Seats.end());Budget Submitted;const auto Nearby=Near(Pool,0.,0.,{},Submitted);
    assert(Nearby.size()==Submitted.Units&&Submitted.Units<=NearUnits&&Submitted.Triangles<=NearTriangles&&Submitted.Roots<=NearRoots);
    std::cout<<"Micro source exact roots/triangles: 762/9995; tile units "<<A.Submitted.Units<<" roots "<<A.Submitted.Roots<<" triangles "<<A.Submitted.Triangles<<"\n";
}
