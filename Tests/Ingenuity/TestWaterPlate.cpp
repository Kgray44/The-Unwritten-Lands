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
    R.Adjust(1);
    Expect(R.ValveOpening(2)==0. && R.Built.Parts[2].Opening==1,"gate starts from rest");
    {
        // The 60 Hz editor samples a continuous spindle. Store commits
        // remain on the 30 Hz clock. No observer can move the stores.
        auto Coarse=R;
        const auto RevA=A.Revision,RevB=B.Revision;
        Expect(R.Advance(1./60.) && R.ValveOpening(2)>0. && R.ValveOpening(2)<.1 &&
            A.Revision==RevA && B.Revision==RevB && A.VolumeUL==216000000,"partial stroke");
        const double Pose=R.ValveOpening(2);
        Expect(R.ValveOpening(2)==Pose && R.Advance(1./60.) && Coarse.Advance(1./30.) &&
            R.Last.SignedUL==16213 && R.Last.SignedUL==Coarse.Last.SignedUL &&
            Coarse.ValveOpening(2)==R.ValveOpening(2) &&
            A.Revision==RevA+1 && B.Revision==RevB+1,"first metered stroke");
        auto Cut=R;
        Expect(Cut.Advance(1./60.),"start edit in motion");
        const auto Angle=Cut.ValveOpening(2);
        const auto GateId=Cut.Built.Parts[2].Id;
        Cut.Choose(1);
        Expect(Cut.Remove() && !Cut.Path.Valid && Cut.Built.Parts[1].Id==GateId &&
            Cut.ValveOpening(1)==Angle && !Cut.Last.SignedUL,"identity through compaction");
        const auto Left=Cut.Vessel(Kind::TankA).VolumeUL;
        Expect(Cut.Advance(.5) && Cut.ValveOpening(1)==1. &&
               Cut.Vessel(Kind::TankA).VolumeUL==Left && std::abs(Cut.Balance())<1.e-7,
               "unsealed handwheel finishes with no transfer");
        auto Invalid=R;
        Invalid.Built.Parts[2].Opening=4;
        Invalid.Path=Trace(Invalid.Built);
        Expect(!Invalid.Advance(1./30.) && Invalid.ValveOpening(2)==R.ValveOpening(2) &&
               Invalid.Vessel(Kind::TankA).VolumeUL==A.VolumeUL && Invalid.HeatJ==R.HeatJ,
               "stale actuator refused atomically");
    }
    Run(15);
    Expect(A.VolumeUL==212351383 && R.Last.SignedUL==273467 && R.ValveOpening(2)==1.,
           "quarter capture 16 steps after input");
    {
        // Mirror the fixed review through wide, lift-out and rejoin. Use
        // the float frame duration passed to the editor tick, including
        // fractional time paid at each edit.
        auto Script=R;
        const auto& Source=Script.Vessel(Kind::TankA);
        auto Frames=[&](int N)
        {
            for (int I=0;I<N;++I)
                Expect(Script.Advance(double(1.f/60.f)) && std::abs(Script.Balance())<1.e-7,"review clock");
        };
        Frames(8);
        for (int I=0;I<3;++I) Script.Adjust(1);
        Expect(Script.ValveOpening(2)==1. && Script.Last.SignedUL>0,"wide starts from quarter");
        Frames(75);
        Expect(Source.VolumeUL==194128898 && Script.Last.SignedUL==461969 &&
               Script.ValveOpening(2)==4.,"wide capture");
        Frames(5);
        Script.Shift(0.,40.);
        Expect(Script.Commit() && !Script.Path.Valid,"cut live line");
        Frames(40);
        Expect(Source.VolumeUL==192745507 && !Script.Last.SignedUL,"cut capture");
        Script.Shift(0.,-40.);
        Expect(Script.Commit() && Script.Path.Valid && Script.ValveOpening(2)==4.,"rejoin open gate");
        Frames(43);
        Expect(Source.VolumeUL==183167490 && Script.Last.SignedUL==451901,"rejoined capture");
    }
    Run(24);
    const auto Slow=R.Last.FlowM3s;
    Expect(Slow>0. && B.VolumeUL>24000000,"quarter");
    for(int I=0;I<3;++I) R.Adjust(1);
    Run(80);
    const auto Fast=R.Last.FlowM3s;
    Expect(Fast>Slow && R.HeatJ>0.,"open");
    {
        auto Closing=R;
        for (int I=0;I<4;++I) Closing.Adjust(-1);
        Expect(Closing.ValveOpening(2)==4. && Closing.Advance(1./30.) &&
               Closing.Last.FlowM3s>0. && Closing.Last.FlowM3s<Fast &&
               Closing.ValveOpening(2)>0. && Closing.ValveOpening(2)<4.,"progressive close");
        Expect(Closing.Advance(.5) && Closing.Advance(.1) && !Closing.Last.SignedUL &&
               Closing.ValveOpening(2)==0. && std::abs(Closing.Balance())<1.e-7,"gate seats");
    }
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
