#pragma once
#include "Tackle.h"

namespace Ingenuity::Rigging
{
// Piecewise centreline on the pitch circles, from the winch towards the
// hook or dead end. A loose fall bows out of the board plane. Its sag is
// a length-constrained display shape, not a dynamic rope simulation.
struct Geometry
{
    struct Point {double X,Y,Z;};
    std::array<Point,64> Points{};
    int Count=0;
    void Trace(const Rig& R,const Plan& P)
    {
        Count=0;
        if (!P.Ready()) return;
        const auto& Drum=R.Get(Kind::Drum);
        const auto& Guide=R.Get(Kind::Guide);
        const auto& Load=R.Get(Kind::Load);
        const auto& Block=R.Get(Kind::Block);
        const auto& End=R.Get(Kind::Anchor);
        const auto& Top=Guide.Id ? Guide : Drum;
        const auto Add=[&](double Y,double Z,double X=0.){Points[Count++]={X,Y,Z};};
        constexpr double Pi=std::numbers::pi;
        const double S=P.Side;
        if (Guide.Id)
        {
            Add(Drum.Y,Drum.Z+10.);
            for(int I=0;I<=10;++I)
                Add(Guide.Y+S*10.*std::sin(Pi*I/20.),Guide.Z+10.*std::cos(Pi*I/20.));
        }
        else Add(Drum.Y+S*10.,Drum.Z);
        const double Y=Top.Y+S*10.;
        const double Foot=(Block.Id ? Block.Z : Load.Z+20.)+R.LiftCm;
        const double H=Top.Z-Foot;
        constexpr int N=16;
        double Amp=0.;
        static const auto Offsets=[]()
        {
            std::array<double,17> V{};
            for (int I=0;I<=16;++I) V[I]=.5-.5*std::cos(std::numbers::pi*2.*I/16.);
            return V;
        }();
        if (R.SlackCm>0.)
        {
            double Lo=0.,Hi=(H+R.SlackCm)*.5;
            for(int J=0;J<28;++J)
            {
                const double A=(Lo+Hi)*.5;
                double Arc=0.;
                for(int I=1;I<=N/4;++I) Arc+=4.*std::hypot(H/N,A*(Offsets[I]-Offsets[I-1]));
                if (Arc<H+R.SlackCm) Lo=A; else Hi=A;
            }
            Amp=(Lo+Hi)*.5;
        }
        for(int I=1;I<=N;++I) Add(Y,Top.Z-H*I/N,-Amp*Offsets[I]);
        if (Block.Id)
        {
            for(int I=1;I<=20;++I)
                Add(Block.Y-S*10.*std::cos(Pi*I/20.),Foot-10.*std::sin(Pi*I/20.));
            Add(End.Y,End.Z);
        }
    }
};

// Edits are proposals against the last unreeved installation. The five
// kinds are independent, reusable items in this particular rigging kit.
struct Hoist
{
    Rig Installed;
    Kind Active=Kind::Drum;
    bool Held=false,Allowed=false,Fine=false,Detail=false;
    double Y=-90.,Z=220.;
    const char* Note="1   Position the winch";
    Rig Trial{};
    Plan Preview{};
    void Evaluate()
    {
        Trial=Installed;
        Allowed=!Held || Trial.Place(Active,Y,Z);
        Preview=Allowed ? Trial.Inspect() : Plan{};
        Note=Allowed ? Preview.Why : Trial.Note;
    }
    void Pick(Kind K)
    {
        Active=K;
        if (Installed.Line) {Note="Take down the line before editing";return;}
        const auto& At=Installed.Get(K);
        if (At.Id) {Y=At.Y;Z=At.Z;}
        else
        {
            const auto& Drum=Installed.Get(Kind::Drum);
            const auto& Guide=Installed.Get(Kind::Guide);
            const auto& Top=Guide.Id ? Guide : Drum;
            const auto& Load=Installed.Get(Kind::Load);
            const auto& Block=Installed.Get(Kind::Block);
            const double Side=Guide.Id && Guide.Y<Drum.Y ? -1. : 1.;
            switch (K)
            {
            case Kind::Drum:   Y=-90.; Z=220.; break;
            case Kind::Guide:  Y=Drum.Id ? Drum.Y+90. : 0.; Z=Drum.Id ? Drum.Z : 220.;break;
            case Kind::Load:   Y=Block.Id ? Block.Y : Top.Y+10.*Side; Z=30.;break;
            case Kind::Block:  Y=Load.Id ? Load.Y : Top.Y+20.*Side; Z=60.;break;
            case Kind::Anchor: Y=Block.Id ? Block.Y+10.*Side : Top.Y+30.*Side; Z=Top.Id ? Top.Z : 220.;break;
            }
        }
        Held=true; Evaluate();
    }
    void Move(int H,int V)
    {
        if (!Held) Pick(Active);
        if (!Held) return;
        const double Step=Fine ? .1 : 10.;
        Y+=H*Step; Z+=V*Step;
        Evaluate();
    }
    void Cancel() {Held=false;Evaluate();Note="Placement cancelled";}
    void Commit()
    {
        if (!Held) {Pick(Active);return;}
        if (!Installed.Place(Active,Y,Z)) {Note=Installed.Note;return;}
        Held=false; Evaluate();
    }
    void Remove()
    {
        if (Held) {Cancel();return;}
        if (!Installed.Remove(Active)) {Note="Remove the line first or select a fitting";return;}
        Evaluate();
    }
    void Cargo(int Direction)
    {
        if (Installed.Line) {Note="Unreeve before changing mass";return;}
        Installed.MassKg=std::clamp(Installed.MassKg+Direction*2.,2.,40.);
        Evaluate();
    }
    void Line()
    {
        if (Held) { Note="Fit the part first";return; }
        if (Installed.Line) Installed.Release();
        else Installed.Reeve();
        Evaluate();
        Note=Installed.Note;
    }
    void Turn(int Sign)
    {
        if (Held) {Note="Fit or cancel first";return;}
        Installed.Drive(Sign); Note=Installed.Note;
    }
    bool Advance(double Seconds)
    {
        const int Before=Installed.Motion;
        const bool Good=Installed.Advance(Seconds);
        if (!Good) {Installed.Drive(0); Note="Hoist stopped   Check load";}
        else if (Before!=Installed.Motion) Note=Installed.Note;
        return Good;
    }
};
}
