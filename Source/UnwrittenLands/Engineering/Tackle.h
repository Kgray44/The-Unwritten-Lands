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
    static constexpr double Gravity=9.80665,MaxForce=125.,Rate=.30,Dt=1./120.;
    // The generalized coordinate is drum surface travel in metres. Refer
    // each rotating inertia to its pitch radius (I/r^2, in kg). The moving
    // sheave rotates at half drum speed and translates with the hook.
    static constexpr double DrumKg=2.5,GuideKg=.35,BlockKg=.30,Transmission=.94;
    static constexpr double LooseFeed=.8;
    static bool Same(double A,double B) {return std::abs(A-B)<1.e-6;}
    unsigned Next=1;
    std::array<Mount,5> Layout{};
    double Mass=0.,Debt=0.;
    double HookInertia() const
    {
        return (Mass+(Falls==2 ? BlockKg : 0.))/(Falls*Falls);
    }
    double Inertia(bool Loaded) const
    {
        const double Ratio=Loaded ? 1. : LooseFeed;
        return DrumKg+(Get(Kind::Guide).Id ? GuideKg*Ratio*Ratio : 0.)+(Loaded ? HookInertia() : 0.);
    }
    void Reactions(int Sense)
    {
        // The first vertical fall and the return add to the accelerating
        // hook's weight. Wheel friction is a load-referred resisting moment
        // in either direction. The fixed sheave bears a right-angle turn.
        const bool Guide=Get(Kind::Guide).Id!=0;
        const double Weight=Mass*Gravity;
        const double Ratio=Sense>0 ? 1./Transmission : Sense<0 ? Transmission : 1.;
        FallN=ReturnN=0.;
        if (Stalled)
        {
            TensionN=MaxForce;
            FallN=Guide ? TensionN*Transmission : TensionN;
            if (Falls==2) ReturnN=2.*FallN*Transmission-FallN;
        }
        else if (TravelCm>0.)
        {
            const double StaticFall=Weight/Falls*(Falls==2 ? Ratio : 1.);
            FallN=StaticFall+HookInertia()*AccelMs2;
            if (Falls==2) ReturnN=Weight+Mass*AccelMs2/Falls-FallN;
            TensionN=FallN+(Guide ? StaticFall*(Ratio-1.)+GuideKg*AccelMs2 : 0.);
        }
        else TensionN=0.;
        GuideN=Guide ? std::hypot(TensionN,FallN) : 0.;
        SupportN=TravelCm>0. ? 0. : std::max(0.,Weight-FallN-ReturnN);
    }
    void Stall()
    {
        Motion=0; Stalled=true; SpeedMs=AccelMs2=0.;
        Reactions(1);
        Note="Stalled   Add a fall or lighten cargo";
    }
    void Step()
    {
        const int Sense=SpeedMs>0. ? 1 : SpeedMs<0. ? -1 : Motion;
        const bool Loaded=TravelCm>0. || (TravelCm==0. && Sense>0);
        const double Limit=Sense>0 ? (Loaded ? RiseCm*Falls : 0.) : (Loaded ? 0. : -20.);
        const double Distance=std::abs(Limit-TravelCm)*.01;
        const double J=Inertia(Loaded);
        const double GravityN=Loaded ? Mass*Gravity/Falls : 0.;
        const double Resist=Sense>0 ? GravityN/Efficiency : GravityN*Efficiency;
        const double V=std::abs(SpeedMs);
        constexpr double Brake=1.8;
        double Time=Dt;
        double NextSpeed=0.;
        if (Motion!=Sense)
        {
            // Release the handle first. Uphill momentum can still lift the
            // load. The brake controls descent and cannot add energy.
            const double Decel=Sense>0 ? std::max(Brake,Resist/J) : Brake;
            Time=std::min(Dt,V/Decel);
            NextSpeed=std::max(0.,V-Decel*Dt);
            AccelMs2=-Sense*Decel;
        }
        else
        {
            // Hand effort is bounded at the drum. Feather the handle ahead
            // of the cradle, take-up and end stops. Gravity drives descent.
            if (Loaded && Sense>0 && Demand()>=MaxForce) {Stall();return;}
            const double Accel=Sense>0 ? std::min(1.2,(MaxForce-Resist)/J) :
                Loaded ? std::min(1.2,Resist/J) : 1.2;
            const double Target=std::min(Rate,std::sqrt(2.*Brake*Distance));
            NextSpeed=std::clamp(Target,V-Brake*Dt,V+Accel*Dt);
            AccelMs2=Sense*(NextSpeed-V)/Dt;
        }
        const double Run=.5*(V+NextSpeed)*Time;
        const bool Contact=Run>=Distance;
        const double Moved=Contact ? Distance : Run;
        const double Work=(Resist+J*AccelMs2)*Sense*Moved;
        InputJ+=std::max(0.,Work);
        HeatJ+=std::max(0.,-Work)+std::abs(Resist-GravityN)*Moved;
        TravelCm=Contact ? Limit : TravelCm+Sense*Moved*100.;
        LiftCm=std::max(0.,TravelCm)/Falls;
        SlackCm=std::max(0.,-TravelCm);
        SpeedMs=Sense*NextSpeed;
        if (Contact)
        {
            // Inelastic capture. Pay only for the distance actually run
            // and dissipate the remaining incident kinetic energy once.
            HeatJ+=.5*J*std::max(0.,V*V+2.*AccelMs2*Sense*Moved);
            SpeedMs=0.;
            if (Limit!=0. && Motion==Sense)
            {
                Motion=0;
                Note=Limit>0. ? "Upper stop   Brake locked" : "Payout stop   Take up slack";
            }
            if (Limit==0. && Motion>0 && Demand()>=MaxForce) {Stall();return;}
        }
        if (SpeedMs==0.)
        {
            AccelMs2=0.;
            if (!Motion && !Contact) Note="Brake locked";
        }
        Reactions(SpeedMs==0. ? 0 : Sense);
    }
public:
    unsigned Line=0;
    double MassKg=16.,LiftCm=0.,SlackCm=0.,InputJ=0.,HeatJ=0.,TensionN=0.,TravelCm=0.;
    double RiseCm=0.,LengthCm=0.,Efficiency=1.;
    double SpeedMs=0.,AccelMs2=0.,FallN=0.,ReturnN=0.,GuideN=0.,SupportN=0.;
    bool Stalled=false;
    int Falls=0,Side=1,Direction=1,Motion=0;
    const char* Note="Fit a winch, then a load";
    const Mount& Get(Kind K) const {return Layout[int(K)];}
    double Demand() const {return Line ? Mass*Gravity/(Falls*Efficiency) : 0.;}
    bool NeedsStep() const {return Motion!=0 || SpeedMs!=0.;}
    // The seated block retains the return. With no hook tension a fifth
    // of payout stays upstream of the guide and the rest feeds the fall.
    double UpperSlackCm() const {return Get(Kind::Guide).Id ? SlackCm*(1.-LooseFeed) : 0.;}
    double GuideTravelCm() const {return TravelCm+UpperSlackCm();}
    double KineticJ() const {return .5*Inertia(TravelCm>0.)*SpeedMs*SpeedMs;}
    double Balance() const {return InputJ-HeatJ-Mass*Gravity*LiftCm*.01-KineticJ();}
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
            P.Efficiency*=Transmission;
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
            P.Efficiency*=Transmission;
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
        Reactions(0);
        Note=Demand()>=MaxForce ? "Overload   Reduce mass or add a fall" : "Line fitted   Brake locked";
        return true;
    }
    bool Release()
    {
        if (!Line || LiftCm>0. || NeedsStep()) {Note="Lower to the cradle and stop";return false;}
        Line=0; Falls=0; LengthCm=RiseCm=TravelCm=SlackCm=TensionN=Mass=0.;
        FallN=ReturnN=GuideN=SupportN=Debt=0.; Stalled=false;
        Efficiency=1.;
        Note="Line returned to drum";return true;
    }
    bool Drive(int Sign)
    {
        if (!Line || Sign< -1 || Sign>1) {Note="Fit the rope first";return false;}
        if (Sign>0 && !SlackCm && Demand()>=MaxForce) {Stall();return false;}
        Stalled=false;
        if (!SpeedMs) Reactions(0);
        if (Sign>0 && LiftCm>=RiseCm) {Motion=0;Note="At upper stop";return false;}
        if (Sign<0 && SlackCm>=20.) {Motion=0;Note="At payout stop";return false;}
        Motion=Sign;
        Note=Sign>0 ? "Winding in" : Sign<0 ? "Paying out" : SpeedMs ? "Braking" : "Brake locked";
        return true;
    }
    bool Advance(double Seconds)
    {
        if (!Real(Seconds) || Seconds<0. || Seconds>3600.) return false;
        if (!NeedsStep()) return true;
        if (!Line || Falls<1 || Falls>2 || Mass!=GrossKg()) return false;
        Debt+=Seconds;
        const int Steps=int(Debt/Dt+1.e-9);
        Debt=std::max(0.,Debt-Steps*Dt);
        for (int I=0;I<Steps && NeedsStep();++I) Step();
        if (!NeedsStep()) Debt=0.;
        return true;
    }
};
}
