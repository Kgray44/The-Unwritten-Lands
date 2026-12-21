#pragma once
#include "Spur.h"
#include "Flexible.h"
#include "Strand.h"
#include "CopperStock.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <span>

// Centimetres in the fixture frame. Angles are right-handed radians.
// This is a design jig. The tooling plate can hold unmounted parts for
// layout, but only a mechanically supported shaft can transmit work.
namespace Ingenuity::Forge
{
inline constexpr double Tau=2.*std::numbers::pi;
inline constexpr int MaxParts=32, MaxRoutes=4, MaxWires=24;
struct Vec
{
    double X=0.,Y=0.,Z=0.;
    Vec operator+(Vec V) const { return {X+V.X,Y+V.Y,Z+V.Z}; }
    Vec operator-(Vec V) const { return {X-V.X,Y-V.Y,Z-V.Z}; }
    Vec operator*(double S) const { return {X*S,Y*S,Z*S}; }
    double Dot(Vec V) const { return X*V.X+Y*V.Y+Z*V.Z; }
    double Norm() const { return std::sqrt(Dot(*this)); }
};

enum class Kind : unsigned char { Gear, Shaft, Bearing, Crank, Brake, Flywheel, Pulley, Sprocket, Generator, Lamp, Switch, Motor, Battery, Drum, Load, Limit };
inline const char* Name(Kind K)
{
    constexpr const char* Labels[]={"Spur gear","Shaft","Bearing","Hand crank","Brake","Flywheel","Pulley","Sprocket","Generator","Lamp","Switch","DC motor","Battery","Winch drum","Guided load","Limit switch"};
    return K<=Kind::Limit ? Labels[int(K)] : "Unknown";
}

struct Part
{
    std::uint32_t Id=0;
    Kind Type=Kind::Gear;
    Vec Pos{0.,-60.,140.};
    double Tilt=0.,Yaw=0.,Spin=0.;
    Tooth Teeth{};
    double Radius=20.,Length=8.;
    bool Closed=false;
    // Only ground-supported electrical fixtures have a movable back plate.
    bool Pedestal=false;
    double BarrelCm=5.,PayloadKg=4.;
    bool Pressed=false; // normally closed roller contact, driven by travel
    // Transient, surveyed assemblies alone can leave the Workshop jig.
    // Never serialized or admitted as a board placement.
    bool OnStand=false;
    Vec Axis() const { return {std::cos(Yaw)*std::cos(Tilt),std::sin(Yaw)*std::cos(Tilt),-std::sin(Tilt)}; }
    Vec Side() const { return {-std::sin(Yaw),std::cos(Yaw),0.}; }
    Vec Up() const { return {std::cos(Yaw)*std::sin(Tilt),std::sin(Yaw)*std::sin(Tilt),std::cos(Tilt)}; }
    double Azimuth(Vec D) const {return std::atan2(Up().Dot(D),Side().Dot(D));}
    bool Wheel() const {return Type==Kind::Pulley || Type==Kind::Sprocket;}
    bool PlateDevice() const {return Type==Kind::Lamp || Type==Kind::Switch || Type==Kind::Battery ||
        Type==Kind::Load || Type==Kind::Limit;}
    bool Terminal() const {return (PlateDevice() && Type!=Kind::Load) || Type==Kind::Generator || Type==Kind::Motor;}
    bool BedRoller() const {return Type==Kind::Limit && Spin==Tau*.5;}
    bool Conducting() const {return Type==Kind::Limit ? !Pressed : Type==Kind::Switch && Closed;}
    // Binding posts stay with the housing when the armature turns.
    Vec Post(int Pin) const
    {
        const auto Across=PlateDevice() ? Side()*std::cos(Spin)+Up()*std::sin(Spin) : Side();
        return Pos-Axis()*9.+Across*(Pin ? 8. : -8.);
    }
    double Outside() const {return Radius+(Type==Kind::Gear ? Teeth.Module : Type==Kind::Sprocket ? 1.05 : 0.);}
    void Size()
    {
        switch (Type)
        {
        case Kind::Gear: Radius=Pitch(Teeth); Length=Teeth.Width; break;
        case Kind::Shaft: Radius=3.; break;
        case Kind::Bearing: Radius=10.; Length=10.; break;
        case Kind::Crank: Radius=18.; Length=10.; break;
        case Kind::Brake: Radius=12.; Length=8.; break;
        case Kind::Flywheel: Radius=24.; Length=10.; break;
        case Kind::Pulley: Radius=Teeth.Count*.6; Length=8.; break;
        case Kind::Sprocket: Radius=SprocketRadius(Teeth.Count,4.); Length=8.; break;
        case Kind::Generator: case Kind::Motor: Radius=14.; Length=12.; break;
        case Kind::Lamp: case Kind::Switch: Radius=12.; Length=14.; break;
        case Kind::Battery: Radius=15.; Length=14.; break;
        case Kind::Drum: Radius=BarrelCm+2.; Length=10.; break;
        case Kind::Load: Radius=8.; Length=10.; break;
        case Kind::Limit: Radius=12.; Length=14.; break;
        }
    }
    double Mass() const
    {
        if (Type==Kind::Load) return PayloadKg;
        // Effective fraction of the annulus occupied by webs, hub and rim.
        const double Fill=Type==Kind::Shaft ? 1. : Type==Kind::Flywheel ? .50 : .24;
        const double Density=Type==Kind::Gear || Type==Kind::Pulley ? 720. : 7650.;
        const double Bore=Type==Kind::Shaft || PlateDevice() ? 0. : 9.;
        return Fill*Density*std::numbers::pi*(Radius*Radius-Bore)*Length*1.e-6;
    }
    double Moment() const
    {
        return Mass()*Radius*Radius*1.e-4*(Type==Kind::Shaft ? .5 : .7);
    }
    bool Fits() const
    {
        if (!Id || Type>Kind::Limit || (Closed && Type!=Kind::Switch) || Teeth.Count<20 || Teeth.Count>48 ||
            (BarrelCm!=5. && !(Type==Kind::Drum && BarrelCm==8.)) ||
            (PayloadKg!=4. && !(Type==Kind::Load && (PayloadKg==2. || PayloadKg==8.))) ||
            (Pressed && Type!=Kind::Limit) || (Type>=Kind::Drum && Pedestal) ||
            (Type==Kind::Load && (Pos.X!=-15. || Tilt!=0. || Yaw!=0. || Spin!=0.)) ||
            (Type==Kind::Limit && (Pos.X!=33. || Tilt!=0. || Yaw!=0. || (Spin!=0. && !BedRoller()))) ||
            !(Teeth.Module==2. || Teeth.Module==1.5) || Teeth.Width!=8. || Teeth.Pressure!=20. ||
            !(std::abs(Spin)<=Tau && std::abs(Tilt)<=Tau && std::abs(Yaw)<=Tau &&
              Length>=4. && Length<=80.)) return false;
        Part Expected=*this;
        Expected.Size();
        if (Expected.Radius!=Radius || Expected.Length!=Length) return false;
        if (OnStand)
        {
            const bool Post=Type==Kind::Switch || Type==Kind::Lamp;
            const bool WheelPart=Type==Kind::Shaft || Type==Kind::Bearing || Type==Kind::Pulley ||
                Type==Kind::Flywheel || Type==Kind::Crank || Type==Kind::Generator;
            return (Post || WheelPart) && Post==Pedestal &&
                Tilt==0. && Yaw==0. && std::abs(Pos.X)<=400100. &&
                std::abs(Pos.Y)<=400100. && std::abs(Pos.Z)<=400200.;
        }
        auto Reach=[&](double C){return std::abs(C)*Length*.5+Outside()*std::sqrt(std::max(0.,1.-C*C));};
        const auto A=Axis();
        if (Pedestal)
            return PlateDevice() && Yaw==0. && Tilt==0. && std::abs(Pos.X)<=205. &&
                std::abs(Pos.Y)+Reach(A.Y)<=245. && std::abs(Pos.Z-140.)+Reach(A.Z)<=137.;
        return Pos.X+Reach(A.X)<=40.0001 && Pos.X-Reach(A.X)>=-98. &&
            std::abs(Pos.Y)+Reach(A.Y)<=245. && std::abs(Pos.Z-140.)+Reach(A.Z)<=137.;
    }
};
inline Part Make(Kind Type,int Count=20)
{
    Part P;
    P.Type=Type;
    P.Teeth.Count=Count;
    if (Type==Kind::Shaft) P.Length=80.;
    if (Type==Kind::Bearing) P.Pos.X=35.;
    if (P.PlateDevice()) P.Pos.X=33.;
    if (Type==Kind::Drum || Type==Kind::Load) P.Pos.X=-15.;
    if (Type==Kind::Load) P.Pos.Z=35.;
    if (Type==Kind::Crank || Type==Kind::Brake || Type==Kind::Generator || Type==Kind::Motor) P.Pos.X=-27.;
    P.Size();
    return P;
}
// The guide's fairlead accepts a centimetre of lateral misalignment.
// A positive turn takes up the line at +Y, the other tangent reverses it.
inline bool RopeSeat(const Part& Drum,const Part& Load)
{
    return Drum.Type==Kind::Drum && Load.Type==Kind::Load && Drum.Axis().X>.999999 &&
        std::abs(Drum.Pos.X-Load.Pos.X)<=1. && Drum.Pos.Z-Load.Pos.Z>=65. &&
        std::abs(std::abs(Drum.Pos.Y-Load.Pos.Y)-Drum.BarrelCm)<=1.;
}
// Keyed lower mounting holes line up with the side lug on the shoe.
// Use the same NC part turned over, with its pins reversed in space.
inline bool BedSeat(const Part& Load,const Part& Limit)
{
    return Load.Type==Kind::Load && Limit.Type==Kind::Limit && Limit.Pos.X==33. &&
        std::abs(Limit.Pos.Y-Load.Pos.Y-22.)<=.5 && std::abs(Limit.Pos.Z-Load.Pos.Z)<=.01;
}
inline bool LimitSeat(const Part& Load,const Part& Limit)
{
    return Load.Type==Kind::Load && Limit.Type==Kind::Limit && Limit.Pos.X==33. &&
        !Limit.BedRoller() && std::abs(Load.Pos.Y-Limit.Pos.Y)<=2. && Limit.Pos.Z-Load.Pos.Z>=25.;
}
enum class State {None,Near,Good,Limited,Block};
struct Relation
{
    State Status=State::None;
    const char* Text="Clear";
    Mesh Contact{};
    double Ratio=0.;
    double Axial=0.,Radial=0.,Tilt=0.;
    bool Connected() const {return Status==State::Good || Status==State::Limited;}
};
inline double Phase(const Part& A,const Part& B)
{
    const Vec D=B.Pos-A.Pos;
    return std::remainder(((A.Azimuth(D)-A.Spin)*A.Teeth.Count+
        (B.Azimuth(D*(-1.))-B.Spin)*B.Teeth.Count)/Tau-.5,1.);
}
// Symmetric finite-cylinder separation, with conservative envelopes for
// tilted parts. Never infer a joint from a projected screen position.
inline Relation Compare(const Part& A,const Part& B)
{
    Relation R;
    const auto D=B.Pos-A.Pos;
    const double ReachA=std::hypot(A.Length*.5,A.Outside());
    const double ReachB=std::hypot(B.Length*.5,B.Outside());
    if (D.Norm()>ReachA+ReachB+15.) return R;
    Vec Axis=A.Axis();
    const double Cos=std::clamp(Axis.Dot(B.Axis()),-1.,1.);
    const auto Mid=Axis+B.Axis()*(Cos<0. ? -1. : 1.);
    Axis=Mid*(1./Mid.Norm());
    const double Shift=D.Dot(Axis);
    R.Axial=std::abs(Shift);
    R.Radial=(D-Axis*Shift).Norm();
    R.Tilt=std::acos(Cos)*360./Tau;
    const double End=R.Axial-(A.Length+B.Length)*.5;
    const double Edge=R.Radial-A.Outside()-B.Outside();
    const double Sweep=std::sqrt(std::max(0.,1.-Cos*Cos))*(ReachA+ReachB);
    if (End>12.+Sweep || Edge>12.+Sweep) return R;
    auto Set=[&](State S,const char* Why,double Ratio=0.)
    {
        R.Status=S; R.Text=Why; R.Ratio=Ratio; return R;
    };
    const bool ShaftA=A.Type==Kind::Shaft, ShaftB=B.Type==Kind::Shaft;
    if (ShaftA!=ShaftB && !A.PlateDevice() && !B.PlateDevice())
    {
        const auto& Axle=ShaftA ? A : B;
        const auto& Hub=ShaftA ? B : A;
        const double Ends=Axle.Length*.5-R.Axial-Hub.Length*.5;
        if (R.Radial<=.025 && R.Tilt<=.025 && Ends>=-.0001)
            return Set(State::Good,Hub.Type==Kind::Bearing ? "Bearing seated" : "Keyed fit",1.);
        if (R.Radial<=.025 && R.Tilt<=.025 && Ends<0.)
            return Set(State::Near,"Slide fully onto shaft");
        if (R.Radial<=3. && End>=0.) return Set(State::Near,"Bore in reach");
    }
    if (A.Type==Kind::Gear && B.Type==Kind::Gear)
    {
        R.Contact=Evaluate(A.Teeth,B.Teeth,R.Radial,R.Axial,R.Tilt,Phase(A,B));
        const auto& M=R.Contact;
        if (M.Engaged) return Set(M.Partial ? State::Limited : State::Good,M.Why,M.Ratio);
        if (M.Blocked) return Set(State::Block,M.Why);
        if (End<Sweep-.0001 && Edge<Sweep-.0001 && R.Tilt>.5) return Set(State::Block,"Skew envelope");
        if (M.Near || (End<10. && Edge<10.)) return Set(State::Near,M.Why);
        return R;
    }
    if (Edge<Sweep-.0001 && End<Sweep-.0001) return Set(State::Block,"Body interference");
    return R;
}

namespace RouteDetail
{
// A valid exterior route is the boundary of the convex hull of its wheel
// discs. Between consecutive tangent normals one wheel carries the wrap.
// Test this continuous boundary, including the spans between distant rims.
struct Sweep
{
    using Point=FlexibleDetail::Point;
    std::array<Sheave,6> Wheels{};
    std::array<Point,6> Normal{};
    int Count=0;
    double X=0.,HalfWidth=0.,Depth=0.;

    Point Centre(int I) const { return {Wheels[I].Y,Wheels[I].Z}; }

    void Trace(const Track& T)
    {
        Count=T.Count;
        X=Wheels[0].X;
        // Cover the belt tabs or both chain side plates and moving pins
        // drawn in ForgeLoopArt, with a small radial margin for the chords.
        HalfWidth=T.Links ? 4.8 : 2.1;
        Depth=T.Links ? 1.2 : .9;
        const Point First=T.At(0.)-Centre(0);
        double Angle=std::atan2(First.Z,First.Y);
        for (int I=0;I<Count;++I)
        {
            Normal[I]={std::cos(Angle),std::sin(Angle)};
            Angle+=T.Direction*T.Wrap[I];
        }
    }

    // Furthest point of the whole loop along a unit normal.
    double Support(Point N) const
    {
        double H=Dot(Centre(0),N)+Wheels[0].Radius;
        for (int I=1;I<Count;++I)
            H=std::max(H,Dot(Centre(I),N)+Wheels[I].Radius);
        return H;
    }

    // Signed distance, positive on the inside. The minimum supporting
    // plane distance occurs on a span normal or a radial line on an arc.
    double Clearance(Point P) const
    {
        double Best=1.e9;
        for (int I=0;I<Count;++I)
        {
            const Point D=P-Centre(I);
            Best=std::min(Best,Wheels[I].Radius-Dot(Normal[I],D));
            const double Sq=Dot(D,D);
            if (Sq>0.)
            {
                const Point N=D*(1./std::sqrt(Sq));
                Best=std::min(Best,Support(N)-Dot(P,N));
            }
        }
        return Best;
    }

    bool Hits(const Part& P) const
    {
        // Clip the finite axis to the loop's axial slab, widened by the
        // tilted end face. Bound sections of the projection by discs.
        // A centred shaft through the bore is clear of its surrounding rim.
        const Vec A=P.Axis();
        const double S=std::hypot(A.Y,A.Z), R=P.Outside();
        const double Width=HalfWidth+R*S, Offset=X-P.Pos.X;
        double Lo=-P.Length*.5, Hi=P.Length*.5;
        if (std::abs(Offset)>Width+Hi*std::abs(A.X)) return false;
        if (std::abs(A.X)>1.e-10)
        {
            const double Mid=Offset/A.X, Extent=Width/std::abs(A.X);
            Lo=std::max(Lo,Mid-Extent);
            Hi=std::min(Hi,Mid+Extent);
        }
        const int Pieces=1+int((Hi-Lo)*S/2.);
        const double Step=(Hi-Lo)/Pieces;
        for (int K=0;K<Pieces;++K)
        {
            const Vec At=P.Pos+A*(Lo+(K+.5)*Step);
            if (std::abs(Clearance({At.Y,At.Z}))<=Depth+R+.5*S*Step) return true;
        }
        return false;
    }

    bool Encloses(const Sweep& B) const
    {
        for (int I=0;I<B.Count;++I)
            if (Clearance(B.Centre(I))<=B.Wheels[I].Radius+Depth+B.Depth) return false;
        return true;
    }

    bool Hits(const Sweep& B) const
    {
        if (std::abs(X-B.X)>HalfWidth+B.HalfWidth) return false;
        // Two closed boundaries clear each other only if nested or
        // separated. For the latter, the closest features are a span
        // and its opposing support, or two arcs on a line of centres.
        auto Apart=[&](Point N) { return Support(N)+B.Support(N*(-1.))+Depth+B.Depth<0.; };
        for (int I=0;I<Count;++I) if (Apart(Normal[I])) return false;
        for (int J=0;J<B.Count;++J) if (Apart(B.Normal[J]*(-1.))) return false;
        for (int I=0;I<Count;++I) for (int J=0;J<B.Count;++J)
        {
            const Point D=B.Centre(J)-Centre(I);
            const double Sq=Dot(D,D);
            if (Sq>0. && Apart(D*(1./std::sqrt(Sq)))) return false;
        }
        return !Encloses(B) && !B.Encloses(*this);
    }
};

inline Track Reject(const char* Why) { Track T; T.Why=Why; return T; }
}

struct Loop
{
    std::uint32_t Id=0;
    int Count=0;
    std::array<std::uint32_t,6> Wheel{};
    double Rest=0.;
};
// Reserved field-only node addresses. A crimp is one conductor,
// never a device, a whole jacket or a common electrical ground.
inline constexpr std::uint32_t JointBase=0xfffff000u;
inline constexpr int JointSlots=96;
inline constexpr bool IsJoint(std::uint32_t Id)
{
    return Id>JointBase && Id<=JointBase+JointSlots;
}
struct Wire
{
    std::uint32_t Id=0,A=0,B=0;
    int From=0,To=0;
    // Physical cut, including both curved boots. Zero requests a new cut.
    // Changing the post spacing only redistributes the free portion.
    double CutCm=0.;
    Copper::Grade Stock=Copper::Grade::Standard;
    double Resistance() const {return Copper::OhmsPerM(Stock)*.01*CutCm;}
    bool operator==(const Wire&) const=default;
    bool Uses(std::uint32_t PartId,int Pin) const
    {
        return (A==PartId && From==Pin) || (B==PartId && To==Pin);
    }
};

namespace WireDetail
{
inline constexpr double Radius=.39, Plane=-60.; // minimum supported post depth, never a routing target

inline bool Accessible(const Part& P)
{
    return P.Fits() && P.Terminal() &&
        (!P.PlateDevice() || P.Pedestal || (std::abs(P.Pos.X-33.)<=1.e-6 && P.Axis().X>=1.-1.e-12));
}

// Clip segment parameter [0,1] to an axial slab.
inline bool Clip(double Start,double Delta,double Extent,double& Lo,double& Hi)
{
    if (std::abs(Delta)<1.e-12) return std::abs(Start)<=Extent;
    const double Mid=-Start/Delta, Span=Extent/std::abs(Delta);
    Lo=std::max(Lo,Mid-Span);
    Hi=std::min(Hi,Mid+Span);
    return Lo<=Hi;
}

struct Lead
{
    // P holds the mounting faces, posts and free-span anchors. Use the
    // same rounded exits and seeded strand for preview, clearance and cut length.
    static constexpr int BendSteps=5, Links=12, First=1+BendSteps, Last=First+Links;
    static constexpr int Tip=Last+BendSteps;
    Vec P[6]{},Path[Tip+2]{};
    double FreeCm=0.;
    double JacketCm=Radius;
    double BootCm(int I) const
    {
        const int Seat=std::min(I-1,Tip-I);
        return JacketCm*(Seat==0 ? 1.85 : Seat==1 ? 1.65 : Seat==2 ? 1.32 : 1.);
    }
    bool TooShort=false;
    double LengthCm() const
    {
        double Total=FreeCm;
        for (int I=1;I<First;++I)
            Total+=(Path[I+1]-Path[I]).Norm()+(Path[Tip-I]-Path[Tip-I+1]).Norm();
        return Total;
    }
    bool SetEnds(const Part& A,const Part& B,const Wire& W)
    {
        TooShort=false;
        JacketCm=Copper::StockFor(W.Stock).RadiusCm();
        if (!(JacketCm>0.) || !FlexibleDetail::Finite(W.CutCm) || W.CutCm<0. || W.CutCm>1000. ||
            (W.Id && !W.CutCm) || W.From<0 || W.From>1 || W.To<0 || W.To>1 ||
            (A.Id==B.Id && W.From==W.To) || !Accessible(A) || !Accessible(B)) return false;
        P[1]=A.Post(W.From);
        P[4]=B.Post(W.To);
        if (!((A.OnStand || A.Pedestal || P[1].X>=Plane) && (B.OnStand || B.Pedestal || P[4].X>=Plane))) return false;
        Path[0]=P[0]=P[1]+A.Axis()*(9.-.5*A.Length);
        Path[Tip+1]=P[5]=P[4]+B.Axis()*(9.-.5*B.Length);
        const Vec Across{0.,P[4].Y-P[1].Y,P[4].Z-P[1].Z};
        const double Span=Across.Norm();
        const Vec Along=Across*(1./std::max(.001,Span));
        // Curve away from each lug into the direction of travel. On a
        // projecting generator, clear the housing rim before turning back
        // towards a recessed switch or lamp. Never extend both ends to a
        // common depth just because one component sits further forward.
        // Two projecting machines have a live axle tip at X=-40 cm.
        // Take the insulated return in front of both tips before crossing
        // the hub. Preserve clearance tests and the existing plate boots.
        const bool AcrossDrive=!A.PlateDevice() && !B.PlateDevice() &&
            (A.Type==Kind::Motor || B.Type==Kind::Motor);
        auto Exit=[&](const Part& Body,Vec Post,Vec Direction,double Back,int Index,int Step)
        {
            const bool Raised=(Body.Type==Kind::Generator || Body.Type==Kind::Motor) && Back>8.;
            const double Run=std::min(.42*Span,Raised ? 24. : 3.2);
            const Vec Nose=Post-Body.Axis()*(Raised || AcrossDrive ? 9. : 3.6);
            const Vec Anchor=Nose+Direction*Run;
            for (int I=0;I<=BendSteps;++I)
            {
                const double T=double(I)/BendSteps,U=1.-T;
                Path[Index+Step*I]=Post*(U*U)+Nose*(2.*U*T)+Anchor*(T*T);
            }
            return Anchor;
        };
        P[2]=Exit(A,P[1],Along,P[4].X-P[1].X,1,1);
        P[3]=Exit(B,P[4],Along*(-1.),P[1].X-P[4].X,Tip,-1);
        const double Chord=(P[3]-P[2]).Norm();
        if (!(Chord>.1)) return false;
        FreeCm=0.;
        if (W.CutCm>0.)
        {
            FreeCm=W.CutCm-LengthCm();
            TooShort=FreeCm+1.e-7<Chord;
            if (TooShort) return false;
            FreeCm=std::max(FreeCm,Chord);
        }
        else FreeCm=Chord+std::min(3.5,.025*Chord);
        return true;
    }
    bool Set(const Part& A,const Part& B,const Wire& W)
    {
        if (!SetEnds(A,B,W)) return false;
        Flex::Span<Links> Rest;
        auto Point=[](Vec V){return Flex::Point{V.X,V.Y,V.Z};};
        if (!Rest.Advance(0.,Point(P[2]),Point(P[3]),FreeCm)) return false;
        for (int I=0;I<=Links;++I)
        {
            const auto V=Rest.Nodes[I];
            Path[First+I]={V.X,V.Y,V.Z};
        }
        return true;
    }
    bool Hits(const Part& Body,const Wire& W) const
    {
        // A finite swept cylinder expanded by the insulation. Only the
        // mounting stub on its own housing is allowed to enter that body.
        const Vec Axis=Body.Axis();
        const double Reach=Body.Outside()+JacketCm;
        for (int I=0;I<=Tip;++I)
        {
            if ((I==0 && Body.Id==W.A) || (I==Tip && Body.Id==W.B)) continue;
            const Vec Start=Path[I]-Body.Pos, Delta=Path[I+1]-Path[I];
            const double X=Start.Dot(Axis), DX=Delta.Dot(Axis);
            double Lo=0.,Hi=1.;
            if (!Clip(X,DX,.5*Body.Length+JacketCm,Lo,Hi)) continue;
            const Vec Offset=Start-Axis*X, Travel=Delta-Axis*DX;
            const double Sq=Travel.Dot(Travel);
            const double T=Sq>0. ? std::clamp(-Offset.Dot(Travel)/Sq,Lo,Hi) : Lo;
            const Vec Gap=Offset+Travel*T;
            if (Gap.Dot(Gap)<=Reach*Reach) return true;
        }
        return false;
    }
    bool Hits(const RouteDetail::Sweep& Band) const
    {
        for (int I=0;I<=Tip;++I)
        {
            const Vec D=Path[I+1]-Path[I];
            double Lo=0.,Hi=1.;
            if (!Clip(Path[I].X-Band.X,D.X,Band.HalfWidth+JacketCm,Lo,Hi)) continue;
            const Vec A=Path[I]+D*Lo, B=Path[I]+D*Hi;
            const double Span=std::hypot(B.Y-A.Y,B.Z-A.Z);
            if (Span<1.e-10)
            {
                if (std::abs(Band.Clearance({A.Y,A.Z}))<=Band.Depth+JacketCm) return true;
                continue;
            }
            // A straight projected run is the hull of two zero-radius
            // discs. Reuse the loop separation and nesting tests so a
            // cable can pass through clear space inside a large loop.
            RouteDetail::Sweep Line;
            Line.X=Band.X;
            Line.Count=2;
            Line.Depth=JacketCm;
            Line.Wheels[0]={A.Y,A.Z};
            Line.Wheels[1]={B.Y,B.Z};
            Line.Normal[0]={(B.Z-A.Z)/Span,(A.Y-B.Y)/Span};
            Line.Normal[1]=Line.Normal[0]*(-1.);
            if (Band.Hits(Line)) return true;
        }
        return false;
    }
};
}

struct Layout
{
    std::array<Part,MaxParts> Parts{};
    std::array<Loop,MaxRoutes> Paths{};
    std::array<Wire,MaxWires> Cables{};
    int Count=0,Routes=0,Wires=0;
    std::uint32_t Next=1;
    int Index(std::uint32_t Id) const
    {
        for(int I=0;I<Count;++I) if(Parts[I].Id==Id) return I;
        return -1;
    }
private:
    bool LeadFor(const Wire& W,WireDetail::Lead& G) const
    {
        if (!W.A || !W.B || Count<0 || Count>MaxParts) return false;
        const int A=Index(W.A), B=Index(W.B);
        return A>=0 && B>=0 && G.Set(Parts[A],Parts[B],W);
    }
public:
    double LengthM(const Wire& W) const
    {
        WireDetail::Lead G;
        if (!W.A || !W.B || Count<0 || Count>MaxParts) return 0.;
        const int A=Index(W.A),B=Index(W.B);
        if (A<0 || B<0 || !G.SetEnds(Parts[A],Parts[B],W)) return 0.;
        return .01*(W.CutCm>0. ? W.CutCm : G.LengthCm());
    }
    bool WireClear(const Wire& W) const
    {
        if (Wires<0 || Wires>MaxWires || (!W.Id && Wires==MaxWires) ||
            Routes<0 || Routes>MaxRoutes) return false;
        WireDetail::Lead G;
        if (!LeadFor(W,G) || (W.Id && (W.Id>=Next || W.A>=W.Id || W.B>=W.Id || Index(W.Id)>=0))) return false;
        bool Found=false;
        for (int I=0;I<Wires;++I)
        {
            const auto& Other=Cables[I];
            if (!Other.Id || Other.Id>=Next) return false;
            if (Other.Id==W.Id)
            {
                if (Found || Other!=W) return false;
                Found=true;
                continue;
            }
            // Crossings are insulated. Only a shared post is a junction.
            const bool One=Other.Uses(W.A,W.From), Two=Other.Uses(W.B,W.To);
            if (One && Two) return false;
        }
        if (W.Id && !Found) return false;
        for (int I=0;I<Count;++I)
            if (!Parts[I].Fits() || G.Hits(Parts[I],W)) return false;
        for (int I=0;I<Routes;++I)
        {
            RouteDetail::Sweep Band;
            if (!Paths[I].Id || Paths[I].Id==W.Id || !TracePath(Paths[I],Band).Valid || G.Hits(Band)) return false;
        }
        return true;
    }
    bool Connect(Wire W)
    {
        if (W.Id || !Next || Next>=0xfffffffeu || !WireClear(W)) return false;
        if (W.CutCm==0.) W.CutCm=100.*LengthM(W);
        if (!(W.CutCm>0.)) return false;
        W.Id=Next++;
        Cables[Wires++]=W;
        return true;
    }
    void Unplug(int Slot)
    {
        if (Slot<0 || Slot>=Wires || Wires>MaxWires) return;
        for (int I=Slot+1;I<Wires;++I) Cables[I-1]=Cables[I];
        Cables[--Wires]={};
    }
    // Test the projected edit without changing installed lengths, part
    // identifiers or the caller's undo state. Used by previews and Put.
    bool RoutesClear(Part P) const
    {
        if (!Routes && !Wires) return true;
        if (Wires<0 || Wires>MaxWires) return false;
        if (Routes<0 || Routes>MaxRoutes || Count<0 || Count>MaxParts) return false;
        Layout Copy=*this;
        if (!P.Id || P.Id==Next)
        {
            if (Count==MaxParts) return false;
            P.Id=Next;
            Copy.Parts[Copy.Count++]=P;
        }
        else
        {
            const int I=Index(P.Id);
            if (I<0 || P.Type!=Parts[I].Type) return false;
            Copy.Parts[I]=P;
        }
        if (!P.Fits()) return false;
        for (int I=0;I<Routes;++I)
            if (!Copy.EvaluatePath(Copy.Paths[I]).Valid) return false;
        for (int I=0;I<Wires;++I)
            if (!Copy.WireClear(Copy.Cables[I])) return false;
        return true;
    }
    bool Put(Part P)
    {
        if (!P.Id)
        {
            if (Count>=MaxParts || Next>=0xfffffffeu) return false;
            P.Id=Next;
        }
        else if (Index(P.Id)<0) return false;
        if (!P.Fits() || !RoutesClear(P)) return false;
        for (int I=0;I<Count;++I)
            if (Parts[I].Id!=P.Id && Compare(P,Parts[I]).Status==State::Block) return false;
        if (P.Id==Next) { Parts[Count++]=P; ++Next; }
        else
        {
            const int I=Index(P.Id);
            if (I<0) return false;
            Parts[I]=P;
        }
        return true;
    }
    void Unroute(int R)
    {
        if (R<0 || R>=Routes) return;
        for (int I=R+1;I<Routes;++I) Paths[I-1]=Paths[I];
        Paths[--Routes]={};
    }
    bool Remove(std::uint32_t Id)
    {
        const int At=Index(Id);
        if (At<0) return false;
        for (int I=Wires-1;I>=0;--I)
            if (Cables[I].A==Id || Cables[I].B==Id) Unplug(I);
        for (int R=Routes-1;R>=0;--R)
            for (int K=0;K<Paths[R].Count;++K)
                if (Paths[R].Wheel[K]==Id) {Unroute(R);break;}
        for (int I=At+1;I<Count;++I) Parts[I-1]=Parts[I];
        Parts[--Count]={};
        return true;
    }
private:
    Track TracePath(const Loop& L,RouteDetail::Sweep& Band) const
    {
        using RouteDetail::Reject;
        if (L.Count<2 || L.Count>6 || (L.Id && !(L.Rest>0.))) return Reject("Invalid loop");
        bool Chain=false;
        for (int I=0;I<L.Count;++I)
        {
            const int Slot=Index(L.Wheel[I]);
            if (Slot<0 || (L.Id && L.Wheel[I]>=L.Id)) return Reject("Missing wheel");
            const auto& P=Parts[Slot];
            if (!P.Wheel() || !P.Fits() || !(P.Axis().X>=.999999)) return Reject("Align wheel axes");
            if (!I) Chain=P.Type==Kind::Sprocket;
            if (Chain!=(P.Type==Kind::Sprocket)) return Reject("Different rim types");
            Band.Wheels[I]={P.Pos.Y,P.Pos.Z,P.Radius,P.Pos.X,Chain ? P.Teeth.Count : 0,Chain ? 4. : 0.};
        }
        auto T=Route(std::span<const Sheave>(Band.Wheels.data(),L.Count),Chain,L.Rest);
        if (!T.Valid) return T;
        // Keep slack installations inert and repairable. A move cannot
        // lengthen a chain or stretch a belt beyond its rated range.
        if (L.Id && (T.Rest!=L.Rest || (!T.Engaged && T.Required>T.Rest+1.e-8)))
            return Reject("Release the loop before moving the rim");
        Band.Trace(T);
        return T;
    }

public:
    Track EvaluatePath(const Loop& L) const
    {
        using RouteDetail::Reject;
        if (Routes<0 || Routes>MaxRoutes || Count<0 || Count>MaxParts) return Reject("Invalid layout");
        RouteDetail::Sweep Band;
        const auto T=TracePath(L,Band);
        if (!T.Valid) return T;
        if (Wires<0 || Wires>MaxWires) return Reject("Invalid cables");
        for (int I=0;I<Wires;++I)
        {
            WireDetail::Lead G;
            if (!LeadFor(Cables[I],G) || G.Hits(Band)) return Reject("Loop obstructed by a cable");
        }
        for (int I=0;I<Count;++I)
        {
            const auto& P=Parts[I];
            if (std::find(L.Wheel.begin(),L.Wheel.begin()+L.Count,P.Id)!=L.Wheel.begin()+L.Count) continue;
            if (!P.Fits() || Band.Hits(P)) return Reject("Loop obstructed by a component");
        }
        bool Found=false;
        for (int I=0;I<Routes;++I)
        {
            const auto& Other=Paths[I];
            if (!Other.Id || Other.Id>=Next || Other.Count<2 || Other.Count>6) return Reject("Invalid route");
            if (Other.Id==L.Id)
            {
                if (Found || Other.Count!=L.Count || Other.Rest!=L.Rest || Other.Wheel!=L.Wheel)
                    return Reject("Stale loop");
                Found=true;
                continue;
            }
            for (int J=0;J<Other.Count;++J) for (int K=0;K<L.Count;++K)
                if (Other.Wheel[J]==L.Wheel[K]) return Reject("Wheel already in use");
            RouteDetail::Sweep Installed;
            if (!TracePath(Other,Installed).Valid || Band.Hits(Installed))
                return Reject("Check other loops");
        }
        if (L.Id && !Found) return Reject("Loop removed");
        return T;
    }
    bool Fit(Loop L)
    {
        if (L.Id || Routes>=MaxRoutes || Next>=0xfffffffeu) return false;
        auto T=EvaluatePath(L);
        if (!T.Valid || !T.Engaged) return false;
        L.Rest=T.Rest;
        L.Id=Next++;
        Paths[Routes++]=L;
        return true;
    }
};
}
