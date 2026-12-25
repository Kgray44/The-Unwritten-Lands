#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::ForestArt;
namespace {
Placement Crown(std::uint64_t Id,double X,double Y,Role Kind=Role::Aspen){Placement P;P.Id=Id;P.AssemblyId=Id;P.X=X;P.Y=Y;P.Z=2.;P.Kind=Kind;P.Interaction=Contact::Trunk;P.HeelRadiusM=.60;return P;}
// Exact original fb431c expression, without any change to distance or contact.
template<class Sampler> bool Reference(const Placement& P,const std::vector<Placement>& Signature,double Spacing,bool ConnectedGroves,const Sampler& sample)
{
    for(const auto& Q:Signature)if(PhysicalConflict(P,Q)||(P.Kind==Role::Yoshino&&std::hypot(P.X-Q.X,P.Y-Q.Y)<Spacing)||(ConnectedGroves&&sample(P.X,P.Y).Biome.SignatureGroveIntent>.65&&std::hypot(P.X-Q.X,P.Y-Q.Y)<5.3))return true;
    return false;
}
struct Counter {
    double Intent=0.;mutable unsigned Calls=0;
    Site operator()(double,double)const{++Calls;Site S;S.Biome.SignatureGroveIntent=Intent;return S;}
};
void Pair(const Placement& P,const std::vector<Placement>& Q,double Spacing,bool Connected,double Intent,bool Expected,unsigned Before,unsigned After)
{
    Counter A{Intent},B{Intent};assert(Reference(P,Q,Spacing,Connected,A)==Expected);assert(ReservedSignatureConflict(P,Q,Spacing,Connected,B)==Expected);assert(A.Calls==Before&&B.Calls==After);
}
}
int main(){
    const auto P=Crown(1,0.,0.);
    auto Q=[](double X){return Crown(2,X,0.,Role::Yoshino);};
    Pair(P,{},5.3,true,.95,false,0,0);
    Pair(P,{Q(4.3)},5.3,true,.95,true,0,0); // physical overlap wins
    Pair(P,{Q(5.3)},5.3,true,.95,false,1,0); // strict exact distance boundary
    Pair(P,{Q(4.7),Q(4.9),Q(5.1)},5.3,true,.65,false,3,1); // strict intent threshold and repeated nearby candidates
    Pair(P,{Q(10.),Q(4.7),Q(5.1)},5.3,true,.650001,true,2,1);
    Pair(P,{Q(4.7),Q(4.9)},5.3,false,.95,false,0,0);
    Pair(Crown(1,0.,0.,Role::Yoshino),{Q(5.)},5.3,true,.1,true,0,0);
    std::vector<Placement> Distant;
    for(unsigned I=0;I<64;++I)Distant.push_back(Crown(100+I,32.+I,50.,Role::Yoshino));
    Pair(P,Distant,5.3,true,.95,false,64,0);
    std::uint64_t Before=0,After=0;unsigned Scenarios=0;
    for(unsigned Seed=1;Seed<=256;++Seed)for(bool Connected:{false,true}){
        std::vector<Placement> Signature,Crowns;
        for(unsigned I=0;I<64;++I){const auto K=Mix(std::uint64_t(Seed)*1009u+I);Signature.push_back(Crown(K,80.*Unit(K^1u)-40.,80.*Unit(K^2u)-40.,Role::Yoshino));}
        for(unsigned I=0;I<100;++I){const auto K=Mix(std::uint64_t(Seed)*701u+I);auto C=Crown(K,80.*Unit(K^3u)-40.,80.*Unit(K^4u)-40.,I%3==0?Role::Yoshino:I%3==1?Role::Spruce:Role::Aspen);C.Yaw=Unit(K^5u)*Pi;C.Z=Unit(K^6u)*4.;Crowns.push_back(C);}
        auto Baseline=Crowns,Optimized=Crowns;unsigned A=0,B=0;
        const auto Value=[](double X,double Y){Site S;S.Biome.SignatureGroveIntent=(1.+std::sin(.1*X+.15*Y))*.5;return S;};
        const auto OldSample=[&](double X,double Y){++A;return Value(X,Y);};const auto NewSample=[&](double X,double Y){++B;return Value(X,Y);};
        const double Spacing=Seed%2?5.3:7.5;
        std::erase_if(Baseline,[&](const Placement& C){return Reference(C,Signature,Spacing,Connected,OldSample);});
        std::erase_if(Optimized,[&](const Placement& C){return ReservedSignatureConflict(C,Signature,Spacing,Connected,NewSample);});
        assert(Baseline==Optimized); // exact retained placements, including all native identity/pose fields
        assert(B<=A&&B<=Crowns.size());Before+=A;After+=B;++Scenarios;
    }
    assert(Scenarios==512&&Before>0&&After<Before/4);
    std::printf("Exact reference/optimized retained placement parity scenarios=%u sample_calls_before=%llu after=%llu\n",Scenarios,static_cast<unsigned long long>(Before),static_cast<unsigned long long>(After));
}
