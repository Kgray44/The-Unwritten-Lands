#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiForestFloorAssemblies.h"
#include <cassert>
#include <map>
#include <set>
namespace G=WildwoodStudio::GroundLife;
namespace A=G::Assemblies;
struct Site {
    bool Valid=true,Wet=false,Channel=false;
    double WaterDepthM=0.,Slope=.12,NormalX=.12/std::sqrt(1.+.12*.12),NormalY=0.,NormalZ=1./std::sqrt(1.+.12*.12);
    double HeightM=0.,Exposure=.25,CanopyPotential=.72,Moisture=.64;
    struct {bool Active=true;double HanamiFloor=.8,Grass=.12;} Biome;
};
int main(){
    const std::vector<G::DriftShelter> Parents={
        {9,1,4.,4.,0.,.35,.30},{5,2,9.,4.,.2,.8,.30},{7,3,4.,10.,.4,.4,.4}};
    const auto Sample=[](double X,double){Site H;H.HeightM=-.12*X;return H;};
    const auto Clear=[&](double X,double Y,double Radius){
        if(X-Radius<.8||std::abs(Y-7.)<.25+Radius)return false;
        for(const auto& P:Parents)if(std::hypot(X-P.X,Y-P.Y)<std::max(P.HalfLength,P.HalfWidth)+Radius+.025)return false;
        return true;
    };
    std::vector<G::Litter> Baseline,Candidate,Repeat,FlatOld,FlatNext,DryOld,DryNext;
    std::vector<std::uint64_t> Changed,Again,FlatChanged,DryChanged;
    const auto O=A::Append(37,0,0,Sample,Clear,Parents,Baseline);
    const auto N=A::Append(37,0,0,Sample,Clear,Parents,Candidate,true,&Changed);
    auto Reversed=Parents;std::reverse(Reversed.begin(),Reversed.end());
    A::Append(37,0,0,Sample,Clear,Reversed,Repeat,true,&Again);
    assert(Candidate==Repeat&&Changed==Again);
    assert(N.Children==O.Children&&N.Clusters==O.Clusters&&N.Leaf==O.Leaf&&N.Wood==O.Wood&&N.Redirected==Changed.size());
    assert(!Changed.empty()&&N.DirectionalParents<=3&&Changed.size()<=Candidate.size()/4);
    std::set<std::uint64_t> Seen(Changed.begin(),Changed.end());assert(Seen.size()==Changed.size());
    std::map<std::uint64_t,unsigned> ParentTotal,ParentChanged;
    for(std::size_t I=0;I<Candidate.size();++I){
        const auto& P=Baseline[I];const auto& Q=Candidate[I];++ParentTotal[P.DriftParent];
        assert(P.Id==Q.Id&&P.Code==Q.Code&&P.Scale==Q.Scale&&P.Yaw==Q.Yaw&&P.DriftParent==Q.DriftParent&&P.DriftCluster==Q.DriftCluster);
        if(Seen.contains(P.Id)){++ParentChanged[P.DriftParent];assert(Q.Z<P.Z&&Q.X>P.X&&Q.Code>=401&&Q.Code<=404&&Clear(Q.X,Q.Y,Verdant::Arbor::Litter::Find(Q.Code)->RadiusM*Q.Scale));}
        else assert(P==Q);
    }
    for(const auto& [ID,C]:ParentChanged)assert(C<=ParentTotal[ID]/4);
    const auto Flat=[](double,double){Site H;H.Slope=H.NormalX=0.;H.NormalZ=1.;return H;};
    A::Append(37,0,0,Flat,Clear,Parents,FlatOld);
    A::Append(37,0,0,Flat,Clear,Parents,FlatNext,true,&FlatChanged);
    assert(FlatOld==FlatNext&&FlatChanged.empty());
    const auto Dry=[](double X,double){Site H;H.HeightM=-.12*X;H.Moisture=.08;H.Exposure=.95;return H;};
    A::Append(37,0,0,Dry,Clear,Parents,DryOld);
    A::Append(37,0,0,Dry,Clear,Parents,DryNext,true,&DryChanged);
    assert(DryOld==DryNext&&DryChanged.empty());
}
