// Standalone C++20 integration checks. All placements are independent
// coordinates. No lookup of a prebuilt arrangement or live game state.
#include "Composer.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace Ingenuity::Forge;

void Need(bool Result,const char* Label)
{
    if (Result) return;
    std::fprintf(stderr,"FAIL %s\n",Label);
    std::exit(1);
}
bool Close(double A,double B) { return std::abs(A-B)<1.e-8; }

int Fit(Composer& C,Kind K,Vec At,int N=20,double Spin=0.)
{
    Need(!C.Holding && !C.Magnet && !C.Grid && !C.Angular && !C.Surface,"manual placement");
    C.Pick(K);
    C.Raw=Make(K,N);
    C.Raw.Pos=At;
    C.Raw.Spin=Spin;
    C.PlacePreview();
    Need(C.Ghost.Spin==Spin && (C.Ghost.Pos-At).Norm()==0.,"unassisted pose");
    if (!C.Commit())
    {
        std::fprintf(stderr,"Cannot place %s (%.4f,%.4f,%.4f) %s\n",Name(K),At.X,At.Y,At.Z,C.Note);
        for (int I=0;I<C.Built.Count;++I)
            if (C.Contacts[I].Status==State::Block) std::fprintf(stderr," against %d: %s\n",I,C.Contacts[I].Text);
        std::exit(1);
    }
    return C.Active;
}

int Mount(Composer& C,Vec At,Kind End)
{
    Fit(C,Kind::Shaft,{0.,At.Y,At.Z});
    Fit(C,Kind::Bearing,{35.,At.Y,At.Z});
    return Fit(C,End,{-27.,At.Y,At.Z});
}

void NoStart(Composer& C,const char* Label)
{
    const double Input=C.Power.InputJ, Light=C.Power.LightJ;
    C.Turn();
    Need(!C.Network.Valid && !C.Power.Turning,Label);
    Need(C.Power.Advance(C.Built,C.Network,.25) && C.Power.InputJ==Input &&
         C.Power.LightJ==Light && C.Power.Omega==0.,Label);
}

void Drive(Composer& C,bool Lamp)
{
    const double Input=C.Power.InputJ, Light=C.Power.LightJ;
    C.Turn();
    Need(C.Network.Valid && C.Power.Turning && !C.Power.Trip,"start supported drive");
    for (int I=0;I<120;++I)
    {
        const double Heat=C.Power.HeatJ;
        Need(C.Power.Advance(C.Built,C.Network,1./60.) && !C.Power.Trip &&
             C.Power.HeatJ>=Heat-1.e-10 && Close(C.Power.Balance(C.Network),0.),"running energy");
    }
    Need(C.Power.InputJ>Input && C.Power.Omega>0.,"actual rotation");
    Need(Lamp ? C.Power.LightJ>Light && C.Power.OutputW>0. :
                C.Power.LightJ==Light && C.Power.OutputW==0.,"lamp response");
    C.Turn();
    Need(!C.Power.Turning && !C.Power.Omega && !C.Power.OutputW &&
         Close(C.Power.Balance(C.Network),0.),"stop dissipates kinetic energy");
}

void Facing(bool Reverse,bool Mirror)
{
    Composer C;
    constexpr int NA=23, NB=41;
    const double Angle=Mirror ? -2.563 : .427;
    const Vec A{0.,-47.38,144.01};
    const Vec B=A+Vec{0.,std::cos(Angle),std::sin(Angle)}*64.137;
    // Face a tooth directly along AB and a gap along BA. No calls to
    // Phase, Compare or Evaluate to create the initial alignment.
    const double SpinA=Angle, SpinB=Angle+.5*Tau-.5*Tau/NB;
    const int Left=Fit(C,Kind::Gear,A,NA,SpinA);
    const int Right=Fit(C,Kind::Gear,B,NB,SpinB);
    const auto Contact=C.Contacts[Left];
    Need(Contact.Status==State::Good && Contact.Contact.Backlash>.12 &&
         Close(Contact.Contact.Distance,64.137),"off-grid working centre distance");
    Mount(C,A,Reverse ? Kind::Generator : Kind::Crank);
    Mount(C,B,Reverse ? Kind::Crank : Kind::Generator);
    const double Expected=Reverse ? -double(NB)/NA : -double(NA)/NB;
    const int Output=Reverse ? Left : Right;
    for (int I=0;I<3;++I)
    {
        Drive(C,true);
        Need(Close(C.Network.Ratios[Output],Expected),"reverse ratio");
        const auto& P=C.Built.Parts[Left];
        const auto& Q=C.Built.Parts[Right];
        Need(std::abs(Phase(P,Q))<1.e-8 && Compare(P,Q).Connected() && Compare(Q,P).Connected(),
             "stopped gears retain phase after full turns");
        Need(Close(std::remainder((P.Spin-SpinA)*NA+(Q.Spin-SpinB)*NB,Tau),0.),"signed tooth travel");
    }
}

void Overload(bool Reverse)
{
    Composer C;
    const Vec A{0.,-60.,140.}, B{7.999,0.,140.};
    Fit(C,Kind::Gear,A);
    const int Rim=Fit(C,Kind::Gear,B,40,Tau/80.);
    Need(C.Signal==State::Limited && C.Contacts[0].Contact.ForceN<.2,"sliver of common face");
    Mount(C,A,Reverse ? Kind::Generator : Kind::Crank);
    Mount(C,B,Reverse ? Kind::Crank : Kind::Generator);
    const auto Before=C.Built;
    C.Turn();
    Need(C.Network.Valid && C.Power.Turning,"rated train exists");
    Need(C.Power.Advance(C.Built,C.Network,.25) && C.Power.Trip && !C.Power.Turning &&
         !C.Power.InputJ && !C.Power.LightJ && !C.Power.HeatJ && !C.Power.Omega && !C.Power.Debt,
         "overload stops before spending");
    for (int I=0;I<C.Built.Count;++I)
        Need(C.Built.Parts[I].Spin==Before.Parts[I].Spin,"no turn on trip");
    C.Select(Rim);
    C.Translate({-B.X,0.,0.});
    Need(C.Commit() && !C.Power.Trip,"restore full face");
    Drive(C,true);
}

void Support()
{
    Composer C;
    Fit(C,Kind::Gear,{0.,-60.,140.});
    Fit(C,Kind::Gear,{0.,0.,140.},40,Tau/80.);
    Fit(C,Kind::Crank,{-27.,-60.,140.});
    NoStart(C,"unmounted crank");
    Fit(C,Kind::Shaft,{0.,-60.,140.});
    NoStart(C,"missing driver bearing");
    Fit(C,Kind::Bearing,{35.,-60.,140.});
    NoStart(C,"floating driven gear");
    Fit(C,Kind::Shaft,{0.,0.,140.});
    Fit(C,Kind::Generator,{-27.,0.,140.});
    NoStart(C,"missing driven bearing");
    Fit(C,Kind::Bearing,{34.,0.,140.});
    NoStart(C,"bearing not against plate");
    C.Translate({1.,0.,0.});
    Need(C.Commit(),"seat bearing");
    Drive(C,true);
    C.Remove();
    NoStart(C,"removed bearing");
    C.History(false);
    Drive(C,true);
}

void Neighbours()
{
    Composer C;
    const int A=Fit(C,Kind::Gear,{0.,-40.,140.});
    const int B=Fit(C,Kind::Gear,{0.,40.,140.});
    C.Pick(Kind::Gear);
    C.Raw.Pos={.641,.326,140.};
    C.Raw.Spin=.043;
    const auto Start=C.Raw;
    C.Grid=C.Angular=C.Magnet=true;
    C.PlacePreview();
    Need(C.Candidates==2 && C.Hits==2 && C.Contacts[A].Connected() && C.Contacts[B].Connected(),
         "two neighbours in preview");
    C.Cycle();
    Need(!C.Blocked && C.Candidates==2,"alternate target");
    C.Grid=C.Angular=C.Magnet=false;
    C.PlacePreview();
    Need(C.Ghost.Spin==Start.Spin && (C.Ghost.Pos-Start.Pos).Norm()==0. && C.Blocked,"snap off restores raw pose");
    const auto Revision=C.Revision;
    Need(!C.Commit() && C.Holding && C.Revision==Revision && C.Built.Count==2,"invalid preview transactional");
    C.Raw.Pos={0.,0.,140.};
    C.Raw.Spin=Tau/40.;
    C.PlacePreview();
    Need(!C.Blocked && C.Hits==2 && C.Commit(),"manual centre between two gears");
    const auto Id=C.Focus();
    C.Edit();
    C.Translate({0.,0.,3.});
    C.Cancel();
    Need(C.Focus()==Id && C.Built.Parts[C.Active].Pos.Z==140.,"cancel preserves pose");
    C.History(false);
    Need(C.Built.Count==2 && C.Built.Index(Id)<0,"undo fit");
    C.History(true);
    Need(C.Built.Count==3 && C.Focus()==Id,"redo preserves id");
    C.Remove();
    C.Select(B);
    C.Edit();
    C.Raw.Spin=Tau/40.;
    C.PlacePreview();
    Need(C.Commit(),"turn one neighbour half a pitch");
    C.Magnet=true;
    C.Pick(Kind::Gear);
    C.Raw.Pos={0.,0.,140.};
    for (int I=0;I<2;++I)
    {
        C.PlacePreview();
        Need(C.Candidates==2 && C.Hits==2 && C.Blocked &&
             C.Contacts[A].Connected()!=C.Contacts[B].Connected() && !C.Commit(),
             "an alternative snap cannot suppress a clash");
        C.Cycle();
    }
    C.Cancel();
    Need(C.Built.Count==2,"clashing third wheel absent");
}

void RoutePair(Composer& C,int A,int B)
{
    C.Select(A);
    C.RouteWheel();
    C.RouteWheel();
    Need(C.Draft.Count==1,"duplicate rim ignored");
    C.Select(B);
    C.RouteWheel();
    Need(C.Preview.Engaged && C.Commit(),"fit tensioned loop");
}

void BadLoop()
{
    Composer C;
    const Vec A{0.,-60.,140.}, B{0.,0.,140.};
    Mount(C,A,Kind::Crank);
    Mount(C,B,Kind::Generator);
    Fit(C,Kind::Gear,A);
    Fit(C,Kind::Gear,B,40,Tau/80.);
    const int P=Fit(C,Kind::Pulley,{15.,A.Y,A.Z});
    const int Q=Fit(C,Kind::Pulley,{15.,B.Y,B.Z});
    Drive(C,true);
    // Gears turn opposite ways. An open belt would force equal directions.
    RoutePair(C,P,Q);
    NoStart(C,"conflicting drive constraints");
    C.Tension(1);
    Need(!C.Built.Routes,"remove second constraint");
    Drive(C,true);
}

void LoosePath(Kind Rim)
{
    Composer C;
    const Vec A{0.,-40.,140.}, B{0.,40.,140.};
    Mount(C,A,Kind::Crank);
    const int Light=Mount(C,B,Kind::Generator);
    const int P=Fit(C,Rim,A);
    const int Q=Fit(C,Rim,B,40);
    RoutePair(C,P,Q);
    Drive(C,true);
    // Translate the whole supported output shaft toward the crank. Keep
    // the *same* belt or chain and wheel ids. Nothing comes off its bearing.
    auto L=C.Built;
    for (int I=0;I<L.Count;++I) if (L.Parts[I].Pos.Y==B.Y) L.Parts[I].Pos.Y-=10.;
    const double Stationary=L.Parts[Light].Spin;
    C.Change(L,Q);
    const auto& T=C.Network.Tracks[0];
    const int Axle=C.Network.Mount[Light];
    Need(C.Built.Routes==1 && T.Valid && !T.Engaged && T.SlackCm>10. &&
         Axle>=0 && Axle<C.Built.Count && C.Network.Supported[Axle],"slack installation on supported shafts");
    Drive(C,false);
    Need(!C.Network.Ratios[Q] && C.Built.Parts[Light].Spin==Stationary,"loose output never turns");
    C.History(false);
    Drive(C,true);
}

void Intermittent()
{
    Composer C;
    const Vec A{0.,-61.5,140.}, B{0.,0.,140.};
    Fit(C,Kind::Gear,A);
    const int Wheel=Fit(C,Kind::Gear,B,40,Tau/80.);
    const auto R=C.Contacts[0];
    Need(R.Status==State::Near && !R.Connected() && R.Contact.Overlap>0. &&
        R.Contact.Contact>0. && R.Contact.Contact<1.,"intermittent tooth path");
    auto Tangled=C.Built.Parts[0];
    Tangled.Spin+=Tau/40.;
    Need(Compare(Tangled,C.Built.Parts[Wheel]).Status==State::Block,"turning would hit a tip");
    Mount(C,A,Kind::Crank);
    Mount(C,B,Kind::Generator);
    NoStart(C,"intermittent contact must arrest the driven shaft");
    C.Select(Wheel);
    C.Translate({8.,0.,0.});
    Need(C.Commit(),"axial clearance");
    Drive(C,false);
    // Intermittent contacts off the driven island must stay harmless.
    Fit(C,Kind::Gear,{0.,95.,140.});
    Fit(C,Kind::Gear,{0.,156.5,140.},40,Tau/80.);
    Drive(C,false);
}
}

int main()
{
    for (bool Reverse : {false,true})
    {
        for (bool Mirror : {false,true}) Facing(Reverse,Mirror);
        Overload(Reverse);
    }
    Support();
    Neighbours();
    BadLoop();
    LoosePath(Kind::Pulley);
    LoosePath(Kind::Sprocket);
    Intermittent();
    std::puts("PASS manual reciprocal drive, overload, support, snap and history, conflicts, slack and tooth obstruction");
}
