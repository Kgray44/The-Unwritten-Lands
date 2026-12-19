#pragma once
#include "Tackle.h"
#include "Strand.h"

namespace Ingenuity::Rigging
{
// The drive owns paid length and reactions. The free spans only resolve
// the shape between the tangent contacts. Keep that state across frames.
struct Geometry
{
    using Point=Flex::Point;
    static constexpr int Links=16;
    std::array<Point,3*Links+36> Points{};
    Flex::Span<Links> Upper,Fall,Return;
    unsigned Line=0;
    int Count=0;
    bool Resting=true;
    void Trace(const Rig& R,const Plan& P,double Seconds=0.)
    {
        Count=0; Resting=true;
        if (Line!=R.Line)
        {
            Upper.Reset(); Fall.Reset(); Return.Reset();
            Line=R.Line;
        }
        if (!P.Ready()) return;
        const auto& Drum=R.Get(Kind::Drum);
        const auto& Guide=R.Get(Kind::Guide);
        const auto& Load=R.Get(Kind::Load);
        const auto& Block=R.Get(Kind::Block);
        const auto& End=R.Get(Kind::Anchor);
        const auto& Top=Guide.Id ? Guide : Drum;
        const auto Add=[&](double Y,double Z,double X=0.){Points[Count++]={X,Y,Z};};
        const auto Run=[&](auto& Span,Point To,double Extra)
        {
            const auto From=Points[Count-1];
            Span.Advance(Seconds,From,To,(To-From).Size()+Extra);
            Resting&=Span.Sleeping;
            for (int I=1;I<=Links;++I) Points[Count++]=Span.Nodes[I];
        };
        constexpr double Pi=std::numbers::pi;
        const double S=P.Side;
        if (Guide.Id)
        {
            const double Lip=std::min(14.,.24*std::abs(Guide.Y-Drum.Y));
            Add(Drum.Y,Drum.Z+10.);
            Add(Drum.Y+S*Lip,Drum.Z+10.);
            Run(Upper,{0.,Guide.Y-S*Lip,Guide.Z+10.},R.UpperSlackCm());
            for(int I=0;I<=10;++I)
                Add(Guide.Y+S*10.*std::sin(Pi*I/20.),Guide.Z+10.*std::cos(Pi*I/20.));
        }
        else Add(Drum.Y+S*10.,Drum.Z);
        const double Y=Top.Y+S*10.;
        const double Foot=(Block.Id ? Block.Z : Load.Z+20.)+R.LiftCm;
        // Short straight leads keep the jacket inside both grooves. Route
        // the initial slack bow forward and away from the fixed return.
        const double Lip=std::min(14.,.24*(Top.Z-Foot));
        Add(Y,Top.Z-Lip);
        Fall.Bias={-.75,-.66*S,0.};
        Fall.PlaneNormal={0.,0.,1.};
        Fall.PlaneOffset=Foot;
        Fall.SphereCenter={0.,Top.Y,Top.Z};
        Fall.SphereRadius=10.;
        Run(Fall,{0.,Y,Foot+Lip},R.SlackCm-R.UpperSlackCm());
        Add(Y,Foot);
        if (Block.Id)
        {
            for(int I=1;I<=20;++I)
                Add(Block.Y-S*10.*std::cos(Pi*I/20.),Foot-10.*std::sin(Pi*I/20.));
            Run(Return,{0.,End.Y,End.Z},0.);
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
        const bool Moving=Installed.NeedsStep();
        const bool Good=Installed.Advance(Seconds);
        if (!Good) {Installed.Drive(0); Note="Hoist stopped   Check load";}
        else if (Moving && !Installed.NeedsStep()) Note=Installed.Note;
        return Good;
    }
};
}
