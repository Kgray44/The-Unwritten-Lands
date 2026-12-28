#include "../../Source/UnwrittenLands/Keystone/CanoeCrossRule.h"
#include <cstdio>
#include <cstdlib>
using namespace Keystone::CanoeCrossRule;
static void Check(bool ok,const char* msg){if(!ok){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
int main(){
    int axes=0,layouts=0,suggested=0;
    for(int error:{1,3,15,80,500,1000})for(int delta=-2000;delta<=2000;++delta){
        const auto b=CompareAxis(700000+delta,error,700000);
        Check(b.Low==delta-error&&b.High==delta+error,"exact interval");
        const auto state=b.High<0?Margin::Short:b.Low<0?Margin::Uncertain:Margin::Clear;
        Check(b.State==state,"outward uncertainty decision");++axes;
    }
    for(int beam:{0,490,520,570,700,760,850,1000})for(int floor:{35,55,100})
    for(int wall:{30,45,85})for(int error:{1,50,1000})
    for(int head:{0,10000})for(int tail:{0,10000})
    for(int offset:{-10001,-1000,-1,0,1,1000,10001}){
        const int compared=std::max({beam,490,400+2*wall});
        const int widthNeed=1000*compared+205000;
        const int lengthNeed=2600000+head+tail;
        const int depthNeed=1000*std::max(255,200+floor);
        const Dimensions d{lengthNeed+error,widthNeed+offset,depthNeed+error,error,head,tail};
        auto r=CompareStock(d,beam,floor,wall);
        Check(r.ComparedBeam==compared&&r.Width.Low==offset-error&&r.Length.Low==0&&r.Depth.Low==0,"original drawing and stock measurements");
        Check(r.Width.High==offset+error&&r.Length.State==Margin::Clear&&r.Depth.State==Margin::Clear,"axis clearances exact");
        int recommended=0;
        for(int b=std::max(490,400+2*wall);b<compared&&b<=850;++b)
            if(r.Width.State!=Margin::Clear&&!head&&!tail&&d.Width-error>=1000LL*b+205000)recommended=b;
        Check(r.NarrowTo==recommended,"maximal narrower candidate by independent integer sweep");
        if(r.NarrowTo){++suggested;Check(r.NarrowTo<compared,"strict decrease");}
        ++layouts;
    }
    Dimensions d{2600000,695000,255000,1,0,0};
    auto r=CompareStock(d,490,35,30);Check(r.Width.State==Margin::Uncertain&&r.Length.State==Margin::Uncertain&&r.Depth.State==Margin::Uncertain&&!r.NarrowTo,"boundary needs resurvey");
    d.Error=0;r=CompareStock(d,490,35,30);Check(r.Width.State==Margin::Missing&&r.Length.State==Margin::Missing&&r.Depth.State==Margin::Missing,"invalid uncertainty refuses");
    d.Error=1001;Check(CompareStock(d,490,35,30).Width.State==Margin::Missing,"excess uncertainty refuses");
    d.Error=1;d.Head=-1;Check(!CompareStock(d,490,35,30).ComparedBeam,"malformed end loss refuses");
    d.Head=0;Check(!CompareStock(d,490,34,30).ComparedBeam&&!CompareStock(d,490,35,86).ComparedBeam,"malformed drawing refuses");
    Check(CompareAxis(0,1,1).State==Margin::Missing&&CompareAxis(1,1,0).State==Margin::Missing,"missing observed or target");
    std::printf("PASS %d exact axis uncertainty bands, %d cross-rule layouts, %d narrower-only suggestions, malformed refusal\n",axes,layouts,suggested);
}
