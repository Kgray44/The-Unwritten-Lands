#include "../../Source/UnwrittenLands/Engineering/Alternator.h"
#include "../../Source/UnwrittenLands/Engineering/Machine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity;

namespace
{
constexpr double Dt=Machine::Step, Pi=std::numbers::pi;
void Require(bool Ok,int Line)
{
    if (Ok) return;
    std::fprintf(stderr,"Alternator check failed at line %d\n",Line);
    std::exit(1);
}
#define CHECK(Expression) Require((Expression),__LINE__)
bool Near(double A,double B)
{
    return std::abs(A-B)<2.e-10*(1.+std::abs(A)+std::abs(B));
}

ACStep Check(double Speed,const ACSpec& S={},double OfferedW=152.)
{
    double Left=OfferedW*Dt;
    const ACStep R=RunAC(Left,0.,Speed*Dt,Dt,S);
    const double N=S.Layout==ACLayout::Single ? 1. : 3.;
    CHECK(R.Valid && R.Energized && R.Layout==S.Layout && Left>=0.);
    CHECK(Near(R.Hz,std::abs(Speed)*S.GearRatio*S.PolePairs/(2.*Pi)));
    CHECK(R.InputJ<=S.MaxInputW*Dt && Near(Left+R.InputJ,OfferedW*Dt));
    CHECK(Near(R.InputJ,R.UsefulJ+R.CopperJ+R.ConversionJ));
    CHECK(R.CopperJ>=0. && R.ConversionJ>=0. && R.UsefulJ>0.);
    CHECK(Near(R.CopperJ,N*R.LineA*R.LineA*S.CopperOhm*Dt));
    CHECK(Near(R.ConversionJ,(1.-S.Efficiency)*R.InputJ));
    CHECK(Near(R.PrimaryV*S.TurnsRatio,R.SecondaryV) && Near(R.PrimaryA,R.LineA*S.TurnsRatio));
    CHECK(R.PrimaryV<=std::min(S.MaxPrimaryV,R.Hz*S.PrimaryVPerHz)+1.e-9);
    CHECK(R.LineA<=S.MaxLineA+1.e-9 && R.LineV<=R.SecondaryV+1.e-9);
    CHECK(Near(std::sqrt(N)*R.PrimaryV*R.PrimaryA*std::cos(R.SourceLagRad)*Dt,
               R.UsefulJ+R.CopperJ));
    CHECK(Near(R.RealW*Dt,R.UsefulJ) && Near(R.RealW,N*R.BranchA*R.BranchA*S.BranchOhm));
    CHECK(Near(R.ReactiveVar,N*R.BranchA*R.BranchA*2.*Pi*R.Hz*S.BranchH));
    CHECK(Near(R.ApparentVA,std::hypot(R.RealW,R.ReactiveVar)));
    CHECK(Near(R.ApparentVA,N*R.BranchV*R.BranchA));
    CHECK(Near(R.PowerFactor,R.RealW/R.ApparentVA) && R.PowerFactor>0. && R.PowerFactor<=1.);
    return R;
}

// Independent phase grid, unrelated to the machine's fixed clock. Check
// terminal KVL/KCL, load v=Ri+L di/dt, means and the signed waveforms.
void Waves(double Speed,const ACSpec& S)
{
    const auto R=Check(Speed,S);
    constexpr int Points=192;
    double V2=0.,I2=0.,P=0.;
    bool Negative=false;
    for (int J=0;J<Points;++J)
    {
        const double T=2.*Pi*J/Points;
        const auto A=R.AtPhase(T), B=R.AtPhase(T+Pi*.5), C=R.AtPhase(T+Pi);
        const bool Single=S.Layout==ACLayout::Single;
        CHECK(A.Count==(Single ? 1 : 3));
        double Instant=0., Neutral=0.;
        for (int K=0;K<A.Count;++K)
        {
            const int Next=(K+1)%A.Count, Last=(K+2)%A.Count;
            const double Drop=S.CopperOhm*(A.LineA[K]-(Single ? 0. : A.LineA[Next]));
            const double Source=std::numbers::sqrt2*R.SecondaryV*
                std::sin(T-2.*Pi*K/3.+(Single ? 0. : Pi/6.));
            CHECK(Near(Source,Drop+A.LineV[K]));
            CHECK(Near(A.LineA[K],-C.LineA[K]) && Near(A.BranchV[K],-C.BranchV[K]));
            CHECK(Near(A.BranchV[K],S.BranchOhm*A.BranchA[K]+
                S.BranchH*Speed*S.PolePairs*S.GearRatio*B.BranchA[K]));
            if (S.Layout==ACLayout::Delta)
            {
                CHECK(Near(A.LineA[K],A.BranchA[K]-A.BranchA[Last]));
                CHECK(Near(A.LineV[K],A.BranchV[K]));
            }
            if (S.Layout==ACLayout::Wye)
                CHECK(Near(A.LineV[K],A.BranchV[K]-A.BranchV[Next]));
            Instant+=A.BranchV[K]*A.BranchA[K];
            Neutral+=A.LineA[K];
        }
        if (!Single) CHECK(Near(Neutral,0.) && Near(Instant,R.RealW));
        Negative|=Instant<0.;
        V2+=A.LineV[0]*A.LineV[0];
        I2+=A.LineA[0]*A.LineA[0];
        P+=Instant;
    }
    if (S.Layout==ACLayout::Single && S.BranchH>0.) CHECK(Negative);
    CHECK(Near(std::sqrt(V2/Points),R.LineV) && Near(std::sqrt(I2/Points),R.LineA));
    CHECK(Near(P/Points,R.RealW));
}

void Circuits()
{
    const auto Pair=Check(8.);
    CHECK(Near(Pair.PowerFactor,1.) && Pair.ReactiveVar==0. && Near(Pair.SecondaryV,24.));
    CHECK(Near(Pair.RealW,2.*Pair.LineV*Pair.LineV/18.) && Pair.RealW>60. && Pair.RealW<62.);
    const auto Alias=Check(3.*Pi);
    CHECK(Near(Alias.Hz,60.) && Near(Alias.AtPhase(Alias.EndPhaseRad).LineV[0],0.));
    CHECK(Near(Alias.AtPhase(Pi/2.).LineV[0],Alias.LineV*std::numbers::sqrt2) && Alias.RealW>60.);
    auto Limited=Check(8.,{},9.);
    CHECK(Near(Limited.InputJ,9.*Dt) && Limited.LineV<Pair.LineV);
    ACSpec S;
    S.MaxInputW=12.;
    CHECK(Near(Check(8.,S).InputJ,12.*Dt));
    S={};
    S.MaxLineA=1.;
    CHECK(Near(Check(8.,S).LineA,1.));
    S={};
    S.TurnsRatio=1.;
    CHECK(Near(Check(8.,S).RealW*4.,Pair.RealW));
    S={};
    S.CopperOhm=0.;
    S.Efficiency=1.;
    const auto Ideal=Check(8.,S);
    CHECK(Near(Ideal.RealW,64.) && Ideal.UsefulJ==Ideal.InputJ);
    S={};
    S.BranchH=.035;
    const auto Lag=Check(8.,S);
    CHECK(Lag.ReactiveVar>0. && Lag.PowerFactor<Pair.PowerFactor && Lag.RealW<Pair.RealW);
    Waves(8.,S);
    Waves(-8.,S);
    S.Layout=ACLayout::Wye;
    const auto Star=Check(8.,S);
    CHECK(Near(Star.RealW,Lag.RealW) && Near(Star.LineA*std::numbers::sqrt3,Lag.LineA));
    Waves(8.,S);
    Waves(-8.,S);
    S.Layout=ACLayout::Delta;
    S.BranchOhm*=3.;
    S.BranchH*=3.;
    const auto Triangle=Check(8.,S);
    CHECK(Near(Star.RealW,Triangle.RealW) && Near(Star.ReactiveVar,Triangle.ReactiveVar));
    CHECK(Near(Star.LineA,Triangle.LineA) && Near(Star.LineV,Triangle.LineV));
    Waves(8.,S);
    Waves(-8.,S);
    std::printf("Pair %.4f Hz %.4f V %.4f A %.4f W, 35 mH %.4f W %.4f var PF %.5f\n",
                Pair.Hz,Pair.LineV,Pair.LineA,Pair.RealW,Lag.RealW,Lag.ReactiveVar,Lag.PowerFactor);
}

void OffAndInvalid()
{
    constexpr double NaN=std::numeric_limits<double>::quiet_NaN();
    double Budget=1.;
    const auto Stall=RunAC(Budget,3.,3.,Dt);
    CHECK(Stall.Valid && !Stall.Energized && Stall.AtPhase(.2).Count==0 && Budget==1.);
    CHECK(!RunAC(Budget,0.,.1,0.).Valid && !RunAC(Budget,NaN,.1,Dt).Valid);
    CHECK(!RunAC(Budget,0.,10.,Dt).Valid && !RunAC(Budget,0.,.1,NaN).Valid);
    ACSpec S;
    S.Layout=ACLayout(99);
    CHECK(!RunAC(Budget,0.,.1,Dt,S).Valid);
    S={};
    S.PolePairs=0;
    CHECK(!RunAC(Budget,0.,.1,Dt,S).Valid);
    for (auto Field : {&ACSpec::BranchOhm,&ACSpec::BranchH,&ACSpec::CopperOhm,&ACSpec::GearRatio,
            &ACSpec::PrimaryVPerHz,&ACSpec::MaxPrimaryV,&ACSpec::TurnsRatio,&ACSpec::MaxLineA,
            &ACSpec::MaxInputW,&ACSpec::Efficiency})
        for (double Bad : {-1.,1.e11,NaN,std::numeric_limits<double>::infinity()})
        {
            S={};
            S.*Field=Bad;
            CHECK(!RunAC(Budget,0.,.1,Dt,S).Valid);
        }
    CHECK(Budget==1.);
    Budget=-1.;
    CHECK(!RunAC(Budget,0.,.1,Dt).Valid && Budget==-1.);
    Budget=.01;
    const auto First=RunAC(Budget,0.,.1,Dt);
    CHECK(First.Energized && First.AtPhase(NaN).Count==0 && Budget==0.);
    const auto Repeat=RunAC(Budget,0.,.1,Dt);
    CHECK(Repeat.Valid && !Repeat.Energized && Repeat.InputJ==0. && Repeat.AtPhase(.2).Count==0);
}

void Shaft()
{
    Machine M;
    for (int I=0;I<4;++I) CHECK(M.Command(Action::Snap));
    CHECK(M.Command(Action::Select) && M.Mode==Charge);
    for (int I=0;I<4;++I) CHECK(M.Command(Action::Open));
    const double Initial=PotentialJ(M.Tanks);
    double Upstream=0.,Useful=0.,Waste=0.,Brake=0.;
    for (int I=0;I<780;++I)
    {
        if (I==600) for (int K=0;K<4;++K) CHECK(M.Command(Action::Close));
        const double Angle=M.Angle, Loss=M.LostJ;
        CHECK(M.Advance(Dt) && M.Valid());
        // Use the existing solver only as the mechanical reference. Substitute
        // one AC ledger for the entire DC path, including all DC heat and stores.
        double Work=19.*(M.Angle-Angle);
        CHECK(Near(Work,M.Meter.Electric.InputJ));
        Upstream+=M.LostJ-Loss-M.Meter.Electric.HeatJ;
        const auto R=RunAC(Work,Angle,M.Angle,Dt);
        CHECK(R.Valid && Work>=0. && Near(R.InputJ+Work,M.Meter.Electric.InputJ));
        Useful+=R.UsefulJ;
        Waste+=R.ConversionJ+R.CopperJ;
        Brake+=Work;
        CHECK(Near(Initial,PotentialJ(M.Tanks)+M.KineticJ()+Upstream+Useful+Waste+Brake));
    }
    CHECK(M.Quiet() && Useful>0. && Waste>0. && Brake>0.);
    std::printf("Alternate mechanical ledger %.5f J load %.5f J losses %.5f J excess brake, residual %.3g J\n",
                Useful,Waste,Brake,Initial-PotentialJ(M.Tanks)-M.KineticJ()-Upstream-Useful-Waste-Brake);
}
}

int main()
{
    Circuits();
    OffAndInvalid();
    Shaft();
    constexpr int Steps=120000;
    double Total=0.;
    ACSpec S;
    S.BranchH=.025;
    const auto Start=std::chrono::steady_clock::now();
    for (int I=0;I<Steps;++I)
    {
        S.Layout=ACLayout(I%3);
        double J=2.;
        const auto R=RunAC(J,0.,Dt*(2.+.01*(I%700)),Dt,S);
        Total+=R.UsefulJ+R.LineV+R.ReactiveVar+R.EndPhaseRad+R.SourceLagRad;
    }
    const auto Stop=std::chrono::steady_clock::now();
    const double Ns=std::chrono::duration<double,std::nano>(Stop-Start).count()/Steps;
    std::printf("PASS %d alternating layouts %.2f ns/solve, checksum %.5f\n",Steps,Ns,Total);
}
