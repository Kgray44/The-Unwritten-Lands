#include "WaterPlate.h"
#include <cstdio>
#include <cstdlib>

using namespace Ingenuity::Fittings;

int main()
{
    WaterPlate R;
    const auto& A=R.Vessel(Kind::TankA);
    const auto& B=R.Vessel(Kind::TankB);
    const auto First=A.Id;
    auto Expect=[&](bool OK,const char* What)
    {
        if (!OK || A.VolumeUL+B.VolumeUL!=240000000 || std::abs(R.Balance())>1.e-7)
        {
            std::fprintf(stderr,"FAIL %s (%s, %s) at %d, drift %.12g J\n",
                         What,R.Note,R.Last.Why,R.Built.Count,R.Balance());
            std::exit(1);
        }
    };
    auto Add=[&](Kind K,double Y,double Z,int Turns=0,int Extra=0)
    {
        R.Pick(K);
        R.Shift(Y,Z);
        for(int I=0;I<Turns;++I) R.Rotate();
        for(int I=0;I<Extra;++I) R.Adjust(1);
        Expect(R.Commit(),Label(K));
    };
    auto Run=[&](int Frames)
    {
        for(int I=0;I<Frames;++I) Expect(R.Advance(1./30.),"fixed step");
    };
    Add(Kind::TankA,0,0);
    R.Pick(Kind::TankA);
    R.Shift(150.,0.);
    Expect(!R.Allowed && !R.Commit() && A.Id==First && R.Built.Count==1,"no duplicate");
    R.Cancel();
    Add(Kind::Pipe,60,0);
    Add(Kind::Valve,40,0);
    Add(Kind::Elbow,40,0);
    Add(Kind::Pipe,0,-60,1,4);
    Add(Kind::Elbow,0,-60,2);
    Add(Kind::Pipe,40,0);
    Add(Kind::TankB,60,0);
    Run(10);
    Expect(R.Path.Valid && R.Last.Valid && R.Last.SignedUL==0 && A.VolumeUL==216000000,"closed");
    for(int I=0;I<3;++I) R.Cycle();
    Expect(R.Active==2,"select valve");
    R.Adjust(1); Run(40);
    const auto Slow=R.Last.FlowM3s;
    Expect(Slow>0. && B.VolumeUL>24000000,"quarter");
    for(int I=0;I<3;++I) R.Adjust(1);
    Run(80);
    const auto Fast=R.Last.FlowM3s;
    Expect(Fast>Slow && R.HeatJ>0.,"open");
    R.Edit(); R.Shift(0.,.1);
    Expect(R.Hits==2 && R.Neighbours[1].Status==Match::Near &&
           R.Neighbours[3].Status==Match::Near,"both collars");
    auto Prior=A.VolumeUL;
    Run(1);
    Expect(A.VolumeUL<Prior,"preview keeps live route");
    R.Cancel();
    {
        auto Probe=R;
        auto Baseline=R;
        Probe.Pick(Kind::Elbow);
        Probe.Shift(-100.,-110.);
        Expect(Probe.Advance(1./60.) && Probe.Commit() && Probe.Advance(1./60.) &&
            Baseline.Advance(1./30.) && Probe.Vessel(Kind::TankA).VolumeUL==Baseline.Vessel(Kind::TankA).VolumeUL &&
            Probe.Last.FlowM3s==Baseline.Last.FlowM3s,"off-route edits preserve fractional steps");
        const auto At=Probe.Vessel(Kind::TankA).VolumeUL;
        Probe.Choose(2);
        Probe.Shift(0.,40.);
        Expect(Probe.Advance(1./60.) && Probe.Commit() && !Probe.Path.Valid &&
               Probe.Vessel(Kind::TankA).VolumeUL<At && std::abs(Probe.Balance())<1.e-7,"pay old path through disconnect");
        Expect(!Baseline.Advance(-1.) && !Baseline.Last.SignedUL && Baseline.Advance(1.) &&
               Baseline.Vessel(Kind::TankA).VolumeUL==At,"failed clock freezes and clears meter");
    }
    R.Shift(0.,40.);
    Expect(R.Commit() && !R.Path.Valid,"disconnect");
    Prior=A.VolumeUL; Run(40);
    Expect(A.VolumeUL==Prior && !R.Last.SignedUL,"quick disconnect shuts");
    R.Shift(0.,-39.9);
    R.Snap=true; R.Preview();
    Expect(R.Targets==2 && R.Ghost.Pos==Point{-30.,160.} && R.Commit(),"snap to either end");
    Run(20);
    Expect(A.VolumeUL<Prior,"reconnect");
    R.Choose(0);
    Prior=A.VolumeUL;
    const double Lift=R.LiftJ;
    Expect(R.Remove() && A.FloorM==0. && A.VolumeUL==Prior && R.SetDownJ>0.,"stow water");
    Add(Kind::TankA,-60,0);
    Expect(A.VolumeUL==Prior && A.Id==First && R.LiftJ>Lift,"lift same vessel");
    Run(1200);
    Expect(A.VolumeUL==0 && B.VolumeUL==240000000 && !R.Last.SignedUL,"finite depletion");
    std::printf("WATER plate 8 pieces, Q %.6f -> %.6f L/s, lift %.6f, set down %.6f, heat %.6f, error %.12g J\n",
                Slow*1000.,Fast*1000.,R.LiftJ,R.SetDownJ,R.HeatJ,R.Balance());
}
