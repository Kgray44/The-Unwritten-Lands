#include "Tether/Shot.h"
#include "Tether/StemSight.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace Tether;
static void Need(bool Ok,const char* Why){if(!Ok){std::cerr<<"FAIL "<<Why<<"\n";std::exit(1);}}
struct Wall {
    Point Target{},HitPoint{};
    double HalfHeight=10.;
    int Sweeps=0;
    bool Covered(Point,double) const {return false;}
    Point Sight(Point,Point) const {return Target;}
    bool ClearPath(Point,Point,bool) const{return true;}
    bool Resolve(End& E) const {E={99,3,1,{},HitPoint};return true;}
    bool Sweep(Point A,Point B,double Radius,FImpact& Hit){
        ++Sweeps;
        const double X=Target.X-Radius;
        if(A.X>X||B.X<X||B.X<=A.X)return false;
        const auto C=A+(B-A)*((X-A.X)/(B.X-A.X));
        if(std::abs(C.Z-Target.Z)>HalfHeight||std::abs(C.Y-Target.Y)>HalfHeight)return false;
        HitPoint=C+Point{Radius,0.,0.}; Hit={C,HitPoint,{-1.,0.,0.},false};return true;
    }
};
static void Start(FShot& S,Wall& W,Point Target,double Gravity,double Reach){
    const Point M{0.,0.,0.};W.Target=Target;
    S.SetFocus(true);S.Raise(true);Need(S.Trigger(true),"actual shot edge");
    S.Launch(W,{2,3,4,6,5},{7,7,5,{},M},M,Target*(1./Target.Size()),Gravity,Reach);
    Need(S.Mode==EStage::Flight,"actual launch");
}
static Point OldArc(Point Offset,Point Gravity,double Reach){
    auto Aim=Offset;
    for(int i=0;i<3;++i){const double T=std::min(Reach,Aim.Size())/FShot::SpeedCmS;Aim=Offset-Gravity*(.5*T*T);}
    return Aim;
}
static double Error(Point Offset,Point Gravity,Point Aim){
    // At the requested X plane, compute exact height of the ballistic
    // trajectory using the launch's actual speed and normalized aim.
    const auto V=Aim*(FShot::SpeedCmS/Aim.Size());
    const double T=Offset.X/V.X;
    return (V*T+Gravity*(.5*T*T)-Offset).Size();
}
int main(int argc,char**argv){
    Need(argc==2,"case");
    const std::string Mode=argv[1];
    if(Mode=="ledge"){
        for(double Hz:{24.,30.,60.,120.,144.}){
            Wall W;
            FShot S;Start(S,W,{1200.,0.,2000.},-980.,24.);
            for(int i=0;i<2*Hz&&S.Mode==EStage::Flight;++i)S.Advance(W,{},1./Hz);
            Need(S.Mode==EStage::Seated&&S.Cue==ECue::Caught,"steep narrow in-range ledge missed despite direct sight");
            Need(std::abs(S.Head.Z-W.Target.Z)<=W.HalfHeight,"actual swept contact in ledge");
            Need(S.Read().Current.B.WorldCm==W.HitPoint&&!S.Claimed(),"exact actual contact only, no movement authority");
            Need(S.Read().Current.PaidM<=S.Read().CapacityM,"line range retained");
            std::cout<<"contact "<<Hz<<"Hz deltaZ="<<S.Head.Z-W.Target.Z<<"cm\n";
        }
    }else if(Mode=="trajectory"){
        for(Point O:{Point{1200.,0.,2000.},Point{500.,0.,2200.},Point{2400.,0.,0.},Point{2000.,0.,-1200.},Point{800.,800.,800.}})
            for(double G:{0.,-980.}){
                const Point Gravity{0.,0.,G};
                const double E=Error(O,Gravity,FShot::LowArc(O,Gravity,2400.));
                Need(E<1.e-8,"reachable ballistic target error");
            }
        // Exact tangent solution: maximum level range v²/g = 32.4 m
        // under stronger gravity, with no numerical cancellation.
        const Point Tangent{3240.,0.,0.},HighG{0.,0.,-4000.};
        const auto At=FShot::LowArc(Tangent,HighG,3300.);
        Need(std::isfinite(At.Size())&&Error(Tangent,HighG,At)<1.e-8,"tangent discriminant");
        const Point Near{3239.999,0.,0.};
        Need(Error(Near,HighG,FShot::LowArc(Near,HighG,3300.))<1.e-8,"near tangent reachable target");
        const Point Over{3240.001,0.,0.};
        Need(FShot::LowArc(Over,HighG,3300.)==OldArc(Over,HighG,3300.),"negative discriminant retains fallback");
        Need(FShot::LowArc({},{},2400.)==Point{},"zero-distance degenerate");
        Need(FShot::LowArc({900.,30.,51.},{},2400.)==Point{900.,30.,51.},"zero gravity direct");
        Need(FShot::LowArc({0.,0.,2200.},{0.,0.,-980.},2400.).X==0.,"vertical aim preserved");
    }else if(Mode=="controls"){
        const Point G{0.,0.,-980.};
        // Out-of-line and physically impossible targets retain legacy
        // unpromised direction; actual native sweep/range still decides.
        for(const auto O:{Point{2600.,0.,0.},Point{400.,0.,2400.}})
            Need(FShot::LowArc(O,G,2400.)==OldArc(O,G,2400.),"out-of-reach fallback altered");
        const Point Hard{0.,0.,2200.},Huge{0.,0.,-4000.};
        Need(FShot::LowArc(Hard,Huge,2400.)==OldArc(Hard,Huge,2400.),"unreachable fallback altered");
        // Invalid launch inputs never reach the solver or collision owner.
        for(double Bad:{std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity(),1.,-4001.}){
            FShot Invalid;Wall Unsafe;Unsafe.Target={900.,0.,100.};
            Invalid.SetFocus(true);Invalid.Raise(true);Need(Invalid.Trigger(true),"invalid fixture edge");
            Invalid.Launch(Unsafe,{2,3,4,6,5},{7,7,5,{},{}},{},{1.,0.,0.},Bad,24.);
            Need(Invalid.Mode==EStage::Ready&&Invalid.Cue==ECue::Blocked&&!Unsafe.Sweeps,"invalid gravity fails closed");
        }
        Wall W;FShot Shot;Start(Shot,W,{900.,0.,100.},-980.,24.);
        Shot.SetFocus(false);Shot.Advance(W,{},1./60.);
        Need(!Shot.Loaded()&&Shot.Mode!=EStage::Seated&&!W.Sweeps,"focus loss must recall before latching");
        Wall Narrow;Narrow.HalfHeight=.1;
        FShot Miss;Start(Miss,Narrow,{1200.,0.,2000.},-980.,24.);
        for(int i=0;i<120&&Miss.Mode==EStage::Flight;++i)Miss.Advance(Narrow,{},1./60.);
        Need(!Miss.Loaded()&&!Miss.Claimed(),"narrow physical sweep still refuses");
        Wall Beyond;FShot Range;Start(Range,Beyond,{2600.,0.,0.},-980.,24.);
        for(int i=0;i<120&&Range.Mode==EStage::Flight;++i)Range.Advance(Beyond,{},1./60.);
        Need(!Range.Loaded()&&!Range.Claimed(),"range still refuses unreachable wall");
    }else Need(false,"unknown case");
    std::cout<<"PASS "<<Mode<<"\n";
}
