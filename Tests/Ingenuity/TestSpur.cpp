// Standalone C++20. Point the include path at the Forge headers.
#include "Spur.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace Ingenuity::Forge;
constexpr double Pi=std::numbers::pi_v<double>;

void Require(bool OK,const char* Label)
{
    if (!OK)
    {
        std::fprintf(stderr,"FAIL %s\n",Label);
        std::exit(1);
    }
}

bool Close(double A,double B) { return std::abs(A-B)<1.e-9; }

bool Refused(Mesh Result)
{
    return Result.Blocked && !Result.Engaged && Result.ForceN==0. && Result.Ratio==0. && *Result.Why;
}

// Sample real points on flanks and tip arcs through a complete tooth period.
// Test against the other gear's solid profile in its rotating frame without
// consulting Evaluate's clearance or contact-ratio formula.
bool Penetrates(const Tooth& A,const Tooth& B,double D,double Phase)
{
    const double Root=Pitch(A)-1.25*A.Module, Tip=Pitch(A)+A.Module;
    const double OtherTip=Pitch(B)+B.Module, OtherRoot=Pitch(B)-1.25*B.Module;
    for (int T=0;T<36;++T)
    {
        const double Turn=T/36.;
        for (int I=-4;I<=4;++I)
        {
            const double Centre=2.*Pi*(I+Turn)/A.Count;
            auto Inside=[&](double R,double Theta)
            {
                const double X=D-R*std::cos(Theta), Y=-R*std::sin(Theta);
                const double Other=std::sqrt(X*X+Y*Y);
                if (Other>=OtherTip-1.e-9) return false;
                if (Other<OtherRoot-1.e-9) return true;
                const double ToothPos=std::atan2(Y,X)*B.Count/(2.*Pi)-(.5+Phase-Turn);
                const double Error=std::abs(std::remainder(ToothPos,1.))*2.*Pi/B.Count;
                return Error<HalfTooth(B,Other)-1.e-9;
            };
            for (int J=0;J<=48;++J)
            {
                const double F=J/48., R=Root+F*(Tip-Root), H=HalfTooth(A,R);
                if (Inside(R,Centre-H) || Inside(R,Centre+H) ||
                    Inside(Tip,Centre+(2.*F-1.)*HalfTooth(A,Tip))) return true;
            }
        }
    }
    return false;
}

void Fit()
{
    const Tooth A, B{40};
    const Mesh M=Evaluate(A,B,60.,0.,0.,0.);
    Require(M.Engaged && !M.Blocked && !M.Partial && M.Near && M.Distance==60. &&
            M.Overlap==8. && M.Ratio==-.5,"nominal mesh");
    Require(Close(M.Backlash,.12) && Close(M.Contact,1.63518596357146) &&
            Close(M.ForceN,1048.5275548771774),"reference measurements");
    Require(Close(Pitch(A),20.) && Close(Pitch(B),40.),"radii");
    const double Edge=M.Backlash/(4.*Pi);
    for (double Sign : {-1.,1.})
    {
        auto Half=Evaluate(A,B,60.,4.*Sign,0.,0.);
        Require(Half.Engaged && Half.Partial && Half.Overlap==4. && Half.ForceN==.5*M.ForceN,"half face");
        auto Miss=Evaluate(A,B,60.,8.*Sign,0.,0.);
        Require(!Miss.Engaged && !Miss.Blocked && Miss.Near && !Miss.Overlap,"faces touch only");
        Require(Evaluate(A,B,60.,0.,0.,Sign*(10.+Edge)).Engaged,"flank touch");
        Require(Refused(Evaluate(A,B,60.,0.,0.,Sign*(Edge+.0001))),"flank penetration");
        Require(Refused(Evaluate(A,B,60.,0.,0.,Sign*.5)),"tip clash");
        const auto Almost=Evaluate(A,B,60.,0.,0.,Sign*1.002);
        Require(Almost.Engaged && Close(Almost.PhaseError,Sign*.002),"phase wrap");
        const auto Skew=Evaluate(A,B,60.,0.,.2*Sign,0.);
        Require(Skew.Engaged && Skew.Partial && Skew.ForceN>0. && Skew.ForceN<M.ForceN,"lead loss");
        Require(Refused(Evaluate(A,B,60.,0.,1.*Sign,0.)),"edge bind");
        Require(Refused(Evaluate(A,B,60.,0.,90.*Sign,0.)),"crossed axes");
        Require(Refused(Evaluate(A,B,60.,7.999,42.*Sign,0.)),"tilted rim at thin overlap");
        Require(Refused(Evaluate(A,B,60.,0.,180.*Sign,0.)),"overlapping reversed shafts");
        Require(!Evaluate(A,B,60.,12.,180.*Sign,0.).Blocked,"separated reversed shafts");
        Require(!Evaluate(A,B,60.,1.e-13,1.e-6*Sign,0.).Partial,"nominal vector rounding");
    }
    const auto Wide=Evaluate(Tooth{20,2.,20.},B,60.,2.,0.,0.);
    Require(Wide.Engaged && !Wide.Partial && Wide.ForceN==M.ForceN,"one face inside another");
    for (double Angle : {14.5,17.,20.,22.5,25.})
    {
        const Tooth Custom{40,2.,8.,Angle};
        const auto Pair=Evaluate(Custom,Custom,80.,0.,0.,0.);
        Require(Pair.Engaged && !Pair.Partial && Pair.Contact>1. && Pair.ForceN>0. &&
            Close(Pair.Backlash,.12) && !Penetrates(Custom,Custom,80.,0.),"nondefault pressure angle");
    }
    Require(Refused(Evaluate(A,B,0.,0.,0.,0.)) && Refused(Evaluate(A,B,59.49,0.,0.,0.)),"root stop");
    const auto Tight=Evaluate(A,B,59.8,0.,0.,0.);
    Require(Refused(Tight) && Tight.Backlash<0.,"negative clearance");
    Require(Evaluate(A,B,59.9,0.,0.,0.).Engaged,"inside nominal circle");
    const auto Loose=Evaluate(A,B,61.,0.,0.,0.);
    Require(Loose.Engaged && Loose.Backlash>M.Backlash && Loose.Contact>1. && Loose.Contact<1.2,"loose mesh");
    const auto Skip=Evaluate(A,B,61.5,0.,0.,0.);
    Require(Skip.Near && !Skip.Blocked && !Skip.Engaged && Skip.Contact<1. && !Skip.ForceN,"intermittent");
    const auto Outside=Evaluate(A,B,64.,0.,0.,.5);
    Require(!Outside.Blocked && !Outside.Engaged && Outside.Near,"tip circles touch only");
    Require(Refused(Evaluate(A,Tooth{40,2.1},60.,0.,0.,0.)),"different module");
    Require(Refused(Evaluate(A,Tooth{40,2.,8.,25.},60.,0.,0.,0.)),"different tooth angle");
    const auto Far=Evaluate(A,Tooth{40,2.1},90.,0.,0.,0.);
    Require(!Far.Blocked && !Far.Engaged && !Far.Near,"distant mismatched blanks");
    Require(Refused(Evaluate(Tooth{10},Tooth{10},20.,0.,0.,0.)),"below base circle interference");
    for (const double D : {59.9,60.,60.6,61.})
    {
        const auto FitPair=Evaluate(A,B,D,0.,0.,0.);
        Require(FitPair.Engaged && !Penetrates(A,B,D,0.) && !Penetrates(B,A,D,0.),"meshing solid profiles");
        const double ThicknessA=2.*D/3.*HalfTooth(A,D/3.);
        const double ThicknessB=4.*D/3.*HalfTooth(B,2.*D/3.);
        Require(Close(FitPair.Backlash+ThicknessA+ThicknessB,2.*Pi*D/60.),"tooth plus clearance");
    }
    Require(Penetrates(A,B,60.,.5) && Penetrates(A,B,59.8,0.) &&
            Penetrates(A,B,60.,Edge+.001) && !Penetrates(A,B,60.,Edge-.001),"solid interference");
}

void Sweep()
{
    int Checks=0;
    for (int N : {18,20,23,32,40,75,128,256})
    for (int K : {18,26,42,81,120})
    for (double Scale : {.01,1.,10.})
    {
        const Tooth A{N,Scale,8.*Scale}, B{K,Scale,8.*Scale};
        const double Nominal=Pitch(A)+Pitch(B);
        const Mesh Mid=Evaluate(A,B,Nominal,0.,0.,0.);
        Require(Mid.Engaged && Close(Mid.Backlash,.06*Scale) && Mid.Contact>1.,"gear size sweep");
        double Prior=Pi/N;
        for (int I=0;I<=40;++I)
        {
            const double H=HalfTooth(A,Pitch(A)+Scale*(-1.25+2.25*I/40.));
            Require(H>0. && H<=Prior+1.e-12,"involute tapers");
            Prior=H;
        }
        for (int I=-20;I<=50;++I)
        {
            const double D=Nominal+Scale*I/20.;
            const auto F=Evaluate(A,B,D,Scale,0.,.002), G=Evaluate(B,A,D,-Scale,0.,-.002);
            Require(F.Blocked==G.Blocked && F.Engaged==G.Engaged && F.Partial==G.Partial &&
                Close(F.Contact,G.Contact) && Close(F.Backlash,G.Backlash) && Close(F.ForceN,G.ForceN),
                "reciprocal fit");
            if (F.Engaged) Require(!F.Blocked && F.Partial && Close(F.Ratio*G.Ratio,1.) &&
                F.ForceN>0. && F.Contact>=1. && F.Backlash>0.,"working state");
            else Require(!F.ForceN && !F.Ratio,"free or blocked transmits nothing");
            ++Checks;
        }
    }
    const Tooth A;
    const double Bad=std::numeric_limits<double>::quiet_NaN(), Huge=std::numeric_limits<double>::infinity();
    for (const auto& T : {Tooth{0},Tooth{1025},Tooth{20,-1.},Tooth{20,Bad},Tooth{20,2.,0.},
                           Tooth{20,2.,8.,Huge},Tooth{20,2.,8.,0.}})
        Require(Refused(Evaluate(A,T,40.,0.,0.,0.)) && HalfTooth(T,10.)==0.,"malformed gear");
    for (double V : {Bad,Huge,-Huge})
        Require(Refused(Evaluate(A,A,V,0.,0.,0.)) && Refused(Evaluate(A,A,40.,V,0.,0.)) &&
                Refused(Evaluate(A,A,40.,0.,V,0.)) && Refused(Evaluate(A,A,40.,0.,0.,V)) &&
                !HalfTooth(A,V),"nonfinite placement");
    std::printf("PASS spur fit, solid profile contacts, invalid input and %d reciprocal placements\n",Checks);
}
}

int main()
{
    Fit();
    Sweep();
    constexpr int Trials=200000;
    double Sum=0.;
    const auto Start=std::chrono::steady_clock::now();
    for (int I=0;I<Trials;++I)
    {
        const auto R=Evaluate(Tooth{},Tooth{40},59.8+.001*(I%1800),.01*(I%850),.01*(I%20),.0001*(I%150));
        Sum+=R.ForceN+R.Contact+R.Backlash+int(R.Blocked);
    }
    const auto Elapsed=std::chrono::steady_clock::now()-Start;
    Require(std::isfinite(Sum) && Sum>0.,"benchmark finite");
    std::printf("%d varied placements, %.1f ns/evaluation, checksum %.6f\n",Trials,
        std::chrono::duration<double,std::nano>(Elapsed).count()/Trials,Sum);
}
