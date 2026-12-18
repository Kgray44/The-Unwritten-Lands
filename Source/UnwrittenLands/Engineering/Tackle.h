#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace Ingenuity::Rigging
{
// Vertical falls on the bearing board. All measurements at rope centres.
// Supports are fixed to the board. The hook rides a vertical guide and
// the load must rest on its cradle before changing the rope or hardware.
enum class Kind { Drum,Guide,Block,Load,Anchor };
inline const char* Name(Kind K)
{
    constexpr const char* Names[]={"Winch","Fixed sheave","Moving block","Cargo","Dead end"};
    return Names[int(K)];
}
struct Mount
{
    unsigned Id=0;
    double Y=0.,Z=0.;
    bool operator==(const Mount&) const=default;
};

struct Plan
{
    const char* Why="Fit a winch and cargo";
    int Falls=0,Side=1,Direction=1;
    double Length=0.,Rise=0.,Efficiency=1.;
    bool Ready() const {return Falls>0;}
};

class Rig
{
    static bool Real(double V)
    {
        constexpr std::uint64_t Mask=0x7ff0000000000000ULL;
        return (std::bit_cast<std::uint64_t>(V)&Mask)!=Mask;
    }
    static constexpr double Radius=10.,Pi=std::numbers::pi;
    static constexpr double Gravity=9.80665,MaxForce=125.,Rate=30.;
    static bool Same(double A,double B) {return std::abs(A-B)<1.e-6;}
    unsigned Next=1;
    std::array<Mount,5> Layout{};
    double Mass=0.;
    void Step(double Time)
    {
        const double End=RiseCm*Falls;
        const double Before=LiftCm;
        TravelCm=std::clamp(TravelCm+Motion*Rate*Time,-20.,End);
        LiftCm=std::max(0.,TravelCm)/Falls;
        SlackCm=std::max(0.,-TravelCm);
        // A self-locking drum dissipates returned work at its brake.
        // During take-up the line is unloaded until it becomes taut.
        const double Work=Mass*Gravity*(LiftCm-Before)*.01;
        if (Work>0.)
        {
            InputJ+=Work/Efficiency;
            HeatJ+=Work*(1./Efficiency-1.);
        }
        else HeatJ-=Work;
        if ((TravelCm>=End && Motion>0) || (TravelCm<=-20. && Motion<0))
        {
            Motion=0;
            Note=TravelCm>=End ? "Upper stop   Brake locked" : "Payout stop   Take up slack";
        }
        TensionN=LiftCm<=0. ? 0. : Motion>0 ? Demand() :
            Mass*Gravity/Falls*(Motion<0 ? Efficiency : 1.);
    }
public:
    unsigned Line=0;
    double MassKg=16.,LiftCm=0.,SlackCm=0.,InputJ=0.,HeatJ=0.,TensionN=0.,TravelCm=0.;
    double RiseCm=0.,LengthCm=0.,Efficiency=1.;
    int Falls=0,Side=1,Direction=1,Motion=0;
    const char* Note="Fit a winch, then a load";
    const Mount& Get(Kind K) const {return Layout[int(K)];}
    double Demand() const {return Line ? Mass*Gravity/(Falls*Efficiency) : 0.;}
    double Balance() const {return InputJ-HeatJ-Mass*Gravity*LiftCm*.01;}
    double GrossKg() const {return MassKg+(Get(Kind::Block).Id ? 2. : 0.);}
    bool Place(Kind K,double Y,double Z)
    {
        if (Line) {Note="Lower and release the line first";return false;}
        if (!Real(Y) || !Real(Z) || K<Kind::Drum || K>Kind::Anchor || Next==0xffffffffu)
        { Note="Invalid fitting";return false; }
        const int Slot=int(K);
        const double W[]={15.,12.,12.,12.,5.},H[]={15.,12.,12.,20.,5.};
        if (std::abs(Y)+W[Slot]>240. || Z-H[Slot]<4. || Z+H[Slot]>276.)
        {Note="Outside the board";return false;}
        if (K==Kind::Load && !Same(Z,30.)) {Note="Rest the load at Z 30 cm";return false;}
        for(int I=0;I<5;++I)
        {
            const auto& Item=Layout[I];
            if (!Item.Id || I==Slot) continue;
            const bool Link=(K==Kind::Load && I==int(Kind::Block)) ||
                (K==Kind::Block && I==int(Kind::Load));
            if (std::abs(Y-Item.Y)<W[Slot]+W[I] && std::abs(Z-Item.Z)<H[Slot]+H[I]-(Link ? 2. : 0.))
            {Note="Hardware overlaps";return false;}
        }
        auto& Part=Layout[Slot];
        if (!Part.Id) Part.Id=Next++;
        Part.Y=Y; Part.Z=Z;
        Note=Name(K);return true;
    }
    bool Remove(Kind K)
    {
        if (Line || K<Kind::Drum || K>Kind::Anchor || !Get(K).Id) return false;
        Layout[int(K)]={};Note="Fitting removed";return true;
    }
    Plan Inspect() const
    {
        Plan P;
        const auto& Drum=Get(Kind::Drum);
        const auto& Guide=Get(Kind::Guide);
        const auto& Load=Get(Kind::Load);
        const auto& Block=Get(Kind::Block);
        const auto& End=Get(Kind::Anchor);
        if (!Drum.Id || !Load.Id) return P;
        auto Refuse=[&](const char* Why){ P.Why=Why; return P; };
        if (!Real(MassKg) || MassKg<1. || MassKg>40.) return Refuse("Cargo outside 1 to 40 kg");
        const auto& Top=Guide.Id ? Guide : Drum;
        const double Hook=Load.Z+20.;
        if (Guide.Id)
        {
            if (!Same(Guide.Z,Drum.Z)) return Refuse("Level the guide with the drum");
            P.Direction=Guide.Y>Drum.Y ? 1 : -1;
            P.Length=std::abs(Guide.Y-Drum.Y)+.5*Pi*Radius;
            P.Efficiency*=.94;
        }
        // No prescribed handedness. Pick the tangent facing the hook
        // or moving sheave. A guide can turn the upper run outwards only.
        const double Target=Block.Id ? Block.Y : Load.Y;
        P.Side=Target>Top.Y ? 1 : -1;
        if (Guide.Id && P.Side!=P.Direction) return Refuse("Route past the outer guide edge");
        P.Direction=P.Side;
        const double Fall=Top.Y+P.Side*Radius;
        if (!Block.Id)
        {
            if (End.Id) return Refuse("Free the end or add a moving block");
            if (!Same(Load.Y,Fall)) return Refuse("Hang 10 cm to the side of the top axle");
            P.Length+=Top.Z-Hook;
            P.Rise=Top.Z-Hook-22.;
        }
        else
        {
            if (!Same(Block.Z,Hook+10.) || !Same(Block.Y,Load.Y))
                return Refuse("Centre block 30 cm above cargo");
            if (!Same(Block.Y,Fall+P.Side*Radius))
                return Refuse("Block needs a vertical inlet tangent");
            if (!End.Id) return Refuse("Add a dead end above the return");
            if (!Same(End.Y,Block.Y+P.Side*Radius))
                return Refuse("Align the return with the dead end");
            if (End.Z>Top.Z+10.) return Refuse("Lower the dead end to the top run");
            P.Length+=Top.Z-Block.Z+Pi*Radius+End.Z-Block.Z;
            P.Rise=std::min(Top.Z-Block.Z-32.,End.Z-Block.Z-23.);
            P.Efficiency*=.94;
        }
        if (P.Rise<1.) return Refuse("Raise the upper supports");
        if (P.Length>680.) return Refuse("Need more than 7 m with slack");
        // The paid-out line retains at least 20 cm spare at the drum.
        P.Falls=Block.Id ? 2 : 1;
        P.Why="Vertical tangents aligned";
        return P;
    }
    bool Reeve()
    {
        if (Line || Next==0xffffffffu) return false;
        const auto P=Inspect();
        if (!P.Ready()) {Note=P.Why;return false;}
        Line=Next++;
        Mass=GrossKg(); Falls=P.Falls; Efficiency=P.Efficiency;
        Side=P.Side; Direction=P.Direction; RiseCm=P.Rise; LengthCm=P.Length;
        Note=Demand()>MaxForce ? "Overload   Reduce mass or add a fall" : "Line fitted   Brake locked";
        return true;
    }
    bool Release()
    {
        if (!Line || LiftCm>0. || Motion) {Note="Lower to the cradle and stop";return false;}
        Line=0; Falls=0; LengthCm=RiseCm=TravelCm=SlackCm=TensionN=Mass=0.;
        Efficiency=1.;
        Note="Line returned to drum";return true;
    }
    bool Drive(int Sign)
    {
        if (!Line || Sign< -1 || Sign>1) {Note="Fit the rope first";return false;}
        if (Sign>0 && (Demand()>MaxForce || LiftCm>=RiseCm))
        {
            Motion=0; Step(0.);
            Note=Demand()>MaxForce ? "Overload   Drum locked" : "At upper stop";
            return false;
        }
        if (Sign<0 && SlackCm>=20.) {Motion=0;Step(0.);Note="At payout stop";return false;}
        Motion=Sign;
        Note=Sign>0 ? "Winding in" : Sign<0 ? "Paying out" : "Brake locked";
        Step(0.);
        return true;
    }
    bool Advance(double Seconds)
    {
        if (!Real(Seconds) || Seconds<0. || Seconds>3600.) return false;
        if (!Motion) return true;
        if (!Line || Falls<1 || Falls>2 || Mass!=GrossKg()) return false;
        Step(Seconds);
        return true;
    }
};
}
