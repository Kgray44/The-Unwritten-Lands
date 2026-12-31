#include "Driftwood/Hydrostatics.h"
#include <cstdio>
#include <cstdlib>
using namespace Driftwood;
static double Required(const Hull& H,const State& S,const Water (&W)[Contacts]) {
    H.draft();
    double Z=-1.e30;
    for(int I=0;I<Contacts;++I) for(int J=0;J<Slices;++J){
        const auto& L=lines(I,J);
        Z=std::max(Z,W[I].bed-L.rocker-L.x*S.trim-H.design.arms[I][J]*S.heel);
    }
    return Z;
}
#define CHECK(X) do{if(!(X)){++Failures; if(Failures<12)std::printf("FAIL %s line %d\n",#X,__LINE__);}}while(false)
int main(){
    unsigned Failures=0,Cases=0;double MaxExtra=0.,MaxBelow=0.;
    for(double Dt : {1./240.,1./120.,1./60.,1./30.}) for(int Count : {0,1,2})
    for(double Fill : {0.,.04,.2,2.}) for(double Pen : {-.2,-.02,-.001,0.,.001,.005,.05})
    for(double Rise : {-1.,0.,.5,1.}) for(double Heel : {-.1,0.,.1}) {
        Hull H;H.count=Count;Water W[Contacts],Blades[2]{};Stroke Row[2]{};State S; S.heel=Heel;S.trim=.03;
        for(int I=0;I<Contacts;++I) {W[I].bed=.01*(I%3);W[I].wet=Fill>0.;W[I].surface=W[I].bed+Fill;W[I].flow={.1,-.2,0.};}
        const double At=Required(H,S,W);S.keel.z=At-Pen;S.velocity={.2,-.1,Rise};
        const auto Before=S;const auto R=advance(S,H,W,Row,Blades,{},Dt);
        const double Unconstrained=Before.keel.z+(Before.velocity.z+R.force.z*Dt/H.mass())*Dt;
        const double Floor=Required(H,S,W);const double Expected=std::max(Floor,Unconstrained);
        MaxExtra=std::max(MaxExtra,S.keel.z-Expected);MaxBelow=std::max(MaxBelow,Floor-S.keel.z);
        CHECK(std::abs(S.keel.z-Expected)<1.e-10);
        CHECK(S.keel.z>=Floor-1.e-10);
        CHECK(std::abs(R.ground-std::max({0.,Pen,Floor-Unconstrained}))<1.e-10);
        const double RawVertical=Before.velocity.z+R.force.z*Dt/H.mass();
        CHECK(std::abs(S.velocity.z-(Floor>Unconstrained ? std::max(0.,RawVertical) : RawVertical))<1.e-10);
        const double Friction=R.ground>0. ? std::exp(-7.*Dt) : 1.;
        const V Raw=Before.velocity+R.force.yaw(Before.yaw)*(Dt/H.mass());
        CHECK(std::abs(S.velocity.x-Raw.x*Friction)<1.e-10 && std::abs(S.velocity.y-Raw.y*Friction)<1.e-10);
        ++Cases;
    }
    // A small dry contact is already separating at the end of this substep.
    { Hull H;State S;Water W[Contacts]{},B[2]{};Stroke St[2]{};double Dt=1./120.;
      const double F=Required(H,S,W);S.keel.z=F-.005;S.velocity.z=1.;
      const auto R=advance(S,H,W,St,B,{},Dt);
      const double Expected=F-.005+(1.-Gravity*Dt)*Dt;
      std::printf("shoal release: clearance_cm=%.6f expected_cm=%.6f receipt_cm=%.6f\n",100.*(S.keel.z-F),100.*(Expected-F),100.*R.ground);
      CHECK(std::abs(S.keel.z-Expected)<1.e-10 && R.ground>0.);
      // New samples in deep water no longer inherit even the contact receipt.
      for(auto& Point:W) {Point.bed=-3.;Point.wet=true;Point.surface=0.;}
      const auto Next=advance(S,H,W,St,B,{},Dt);CHECK(Next.ground==0.);
    }
    std::printf("cases=%u maximum_extra_cm=%.9f maximum_below_cm=%.9f failures=%u\n",Cases,100.*MaxExtra,100.*MaxBelow,Failures);
    return Failures?1:0;
}
