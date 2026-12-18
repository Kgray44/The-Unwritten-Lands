#include "Reeving.h"
#include <cstdio>
#include <cstdlib>
using namespace Ingenuity::Rigging;

int main()
{
    Hoist H;
    auto& R=H.Installed;
    auto Require=[&](bool OK) {
        if (!OK) {std::fprintf(stderr,"FAIL %s / %s\n",H.Note,R.Note);std::exit(1);}
    };
    auto Part=[&](Kind K){H.Pick(K);Require(H.Allowed);H.Commit();Require(R.Get(K).Id!=0);};
    Geometry Shape;
    auto Length=[&]()
    {
        Shape.Trace(R,H.Preview);
        Require(Shape.Count>0 && Shape.Count<=int(Shape.Points.size()));
        double Sum=0.;
        for (int I=1;I<Shape.Count;++I)
        {
            const auto A=Shape.Points[I-1],B=Shape.Points[I];
            Sum+=std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);
        }
        // 9-degree visual chords understate three quarter circles by <0.05 cm.
        Require(std::abs(Sum+R.TravelCm-R.LengthCm)<.05);
        return Sum;
    };
    Part(Kind::Drum); Part(Kind::Guide); Part(Kind::Load);
    const auto Id=R.Get(Kind::Load).Id;
    H.Line(); H.Turn(1); Require(R.Falls==1 && !R.Motion && R.Demand()>125.);
    const double Single=R.Demand();
    H.Line();
    H.Move(1,0);H.Commit();
    Require(!H.Preview.Ready() && R.Get(Kind::Load).Id==Id);
    Part(Kind::Block);Part(Kind::Anchor);
    H.Move(1,0); Require(!H.Preview.Ready()); H.Cancel();
    H.Line();Require(R.Falls==2 && R.Demand()<125.);
    const auto Taut=Length();
    Require(Shape.Resting);
    H.Turn(1);Require(H.Advance(4.) && std::abs(R.LiftCm-58.125)<1.e-7);
    Require(std::abs(Taut-Length()-116.25)<1.e-7);
    H.Turn(0); H.Line(); H.Remove(); H.Cargo(1);
    Require(R.Line && R.MassKg==16. && R.Get(Kind::Anchor).Id && R.NeedsStep());
    H.Turn(-1); Require(H.Advance(6.) && R.SlackCm==20.);
    const auto Loose=Length();
    Require(std::abs(Taut-Loose+20.)<1.e-5 && std::abs(R.Balance())<1.e-7);
    Require(!Shape.Resting && Shape.Return.Sleeping && std::abs(R.GuideTravelCm()+16.)<1.e-7);
    Require(Shape.Upper.Nodes[8].Z<230. && Shape.Fall.Nodes[8].X<0.);
    const auto Init=Shape.Fall.Nodes;
    const auto Upper=Shape.Upper.ArcCm(),Fall=Shape.Fall.ArcCm();
    const auto Paid=R.InputJ,Heat=R.HeatJ;
    for (int I=0;I<15;++I) Shape.Trace(R,H.Preview,1./60.);
    Require(Shape.Fall.Nodes!=Init && Shape.Fall.Nodes.front()==Init.front() &&
            Shape.Fall.Nodes.back()==Init.back());
    Require(std::abs(Shape.Fall.ArcCm()-Fall)<.25 && std::abs(Shape.Upper.ArcCm()-Upper)<.25);
    for (auto P:Shape.Fall.Nodes) Require(P.Z>=60.-1.e-7);
    Require(R.InputJ==Paid && R.HeatJ==Heat && R.SlackCm==20.);
    H.Turn(1);
    for (int I=0;I<90;++I)
    {
        Require(H.Advance(1./60.));
        Shape.Trace(R,H.Preview,1./60.);
    }
    Require(Shape.Resting && R.LiftCm>0. && !R.SlackCm && std::abs(R.Balance())<1.e-7);
    Require(std::abs(Taut-Length()-R.TravelCm)<1.e-6);
    // Same command and idle gates as the plate. Space must still tick the
    // freewheeling winch. Reversing during payout must brake before lifting.
    auto Frames=[&](int Count)
    {
        for (int I=0;I<Count;++I)
        {
            const bool Running=R.NeedsStep();
            if (Running) Require(H.Advance(1./60.));
            if (Running || !Shape.Resting) Shape.Trace(R,H.Preview,1./60.);
            Require(std::abs(R.Balance())<1.e-7);
        }
    };
    Frames(60);
    const double AtBrake=R.LiftCm,Applied=R.InputJ;
    H.Turn(0);
    Require(R.NeedsStep() && !R.Motion);
    Frames(1);
    Require(R.LiftCm>AtBrake && R.SpeedMs>0. && R.SpeedMs<.30);
    Frames(20);
    Require(!R.NeedsStep() && !R.SpeedMs && Shape.Resting);
    const double Held=R.LiftCm;
    Frames(20);
    Require(R.LiftCm==Held && std::abs(R.InputJ-Applied)<1.e-7);
    H.Turn(-1);
    Frames(30);
    const double AtReverse=R.LiftCm;
    Require(AtReverse<Held && std::abs(R.SpeedMs+.30)<1.e-7);
    H.Turn(1);
    Frames(4);
    Require(R.Motion==1 && R.SpeedMs<0. && R.SpeedMs>-.30 && R.LiftCm<AtReverse);
    Require(std::abs(R.InputJ-Applied)<1.e-7);
    Frames(56);
    Require(R.SpeedMs>0. && R.LiftCm>AtReverse && R.InputJ>Applied && R.ReturnN>0.);
    Require(std::abs(Taut-Length()-R.TravelCm)<1.e-6);
    std::printf("Reeve %.6f -> %.6f N. Taut %.6f cm, payout %.6f cm. Input and heat %.6f J\n",
        Single,R.Demand(),Taut,Loose,Paid);
}
