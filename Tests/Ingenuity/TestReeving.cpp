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
    auto Length=[&]()
    {
        Geometry Shape;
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
    H.Turn(1);Require(H.Advance(4.) && R.LiftCm==60.);
    Require(std::abs(Taut-Length()-120.)<1.e-7);
    H.Turn(0); H.Line(); H.Remove(); H.Cargo(1);
    Require(R.Line && R.MassKg==16. && R.Get(Kind::Anchor).Id);
    H.Turn(-1); Require(H.Advance(5.) && R.SlackCm==20.);
    Require(std::abs(Taut-Length()+20.)<1.e-5 && std::abs(R.Balance())<1.e-7);
    std::printf("Reeve %.6f -> %.6f N. Taut %.6f cm, payout %.6f cm. Input and heat %.6f J\n",
        Single,R.Demand(),Taut,Length(),R.InputJ);
}
