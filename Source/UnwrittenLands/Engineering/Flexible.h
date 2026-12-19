#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <span>

namespace Ingenuity::Forge
{
// Centimetres. Axes are parallel to +X, positive rotation takes +Y to +Z.
// The first wheel drives. Select each remaining wheel once in perimeter order,
// including any outward idler. All wheels contact the inside of the loop.
struct Sheave
{
    double Y=0., Z=0., Radius=0., X=0.;
    int Teeth=0;
    double PitchCm=0.;
};

namespace FlexibleDetail
{
inline constexpr double Tau=2.*std::numbers::pi;
inline bool Finite(double X)
{
    // Also reject NaN and infinity in game builds using fast floating point.
    constexpr std::uint64_t Exponent=0x7ff0000000000000ull;
    return (std::bit_cast<std::uint64_t>(X)&Exponent)!=Exponent;
}
struct Point
{
    double Y=0., Z=0.;
    Point operator+(Point B) const { return {Y+B.Y,Z+B.Z}; }
    Point operator-(Point B) const { return {Y-B.Y,Z-B.Z}; }
    Point operator*(double S) const { return {Y*S,Z*S}; }
};
inline double Dot(Point A,Point B) { return A.Y*B.Y+A.Z*B.Z; }
inline double Cross(Point A,Point B) { return A.Y*B.Z-A.Z*B.Y; }
struct Leg
{
    Point Centre, Normal, Start, End;
    double Radius=0., Rolling=0., Angle=0., Arc=0., Span=0.;
};
}

// Adjacent pins are a chord one pitch long on the sprocket pitch circle.
inline double SprocketRadius(int Teeth,double PitchCm)
{
    if (Teeth<6 || Teeth>512 || !FlexibleDetail::Finite(PitchCm) ||
        PitchCm<.1 || PitchCm>20.) return 0.;
    return .5*PitchCm/std::sin(std::numbers::pi/Teeth);
}

struct Track
{
    bool Valid=false, Engaged=false;
    double Length=0., ForceN=0., Efficiency=0.;
    const char* Why="";
    int Count=0, Direction=0, Links=0;
    double Rest=0., SlackCm=0., PitchCm=0., Required=0., Strain=0.;
    std::array<double,6> Wrap{}, Ratio{}; // radians, angular velocity / driver velocity
    const FlexibleDetail::Leg& Leg(int I) const {return Path[I];}

    // Taut centreline, starting at the driver's incoming contact. A loose or
    // overstretched fit still exposes the proposed path for a repair preview.
    FlexibleDetail::Point At(double DistanceCm) const
    {
        if (!Valid || !FlexibleDetail::Finite(DistanceCm)) return {};
        double S=std::fmod(DistanceCm,Length);
        if (S<0.) S+=Length;
        for (int I=0;I<Count;++I)
        {
            const auto& L=Path[I];
            if (S<L.Arc)
            {
                const double A=L.Angle+Direction*S/L.Radius;
                return {L.Centre.Y+L.Radius*std::cos(A),L.Centre.Z+L.Radius*std::sin(A)};
            }
            S-=L.Arc;
            if (S<L.Span) return L.Start+(L.End-L.Start)*(S/L.Span);
            S-=L.Span;
        }
        return Path[Count-1].End;
    }

    // Signed sample displacement along At(). Draw chain pins at
    // At(Travel(driverAngle)+k*Length/Links). One tooth advances one pin.
    // Smooth pitch circles omit polygonal ripple and free-span sag.
    double Travel(double DriverRadians) const
    {
        if (!Engaged || !FlexibleDetail::Finite(DriverRadians)) return 0.;
        const double Scale=Links ? Length/Rest : 1.;
        return Direction*DriverRadians*Path[0].Rolling*Scale;
    }

    // Mean rolling radius follows pitch advance for chains. ForceN is one
    // shared tension difference, never an independent source at each wheel.
    double TorqueNm(int Index=0) const
    {
        return Engaged && Index>=0 && Index<Count ? ForceN*Path[Index].Rolling*.01 : 0.;
    }

private:
    std::array<FlexibleDetail::Leg,6> Path{};
    friend Track Route(std::span<const Sheave>,bool,double);
};

// Bounded installation-time solve. Rebuild when wheels or fit change.
// A zero free length requests a fresh fit. Pass Rest back after moving a
// wheel to keep the same installed belt or the same whole chain.
inline Track Route(std::span<const Sheave> Wheels,bool Chain,double FreeLengthCm=0.)
{
    using namespace FlexibleDetail;
    auto Reject=[](const char* Why) { Track Bad; Bad.Why=Why; return Bad; };
    if (Wheels.size()<2 || Wheels.size()>6) return Reject("Select two to six wheels");
    if (!Finite(FreeLengthCm) || FreeLengthCm<0. || FreeLengthCm>200000.)
        return Reject("Invalid free length");
    Track T;
    const int N=T.Count=int(Wheels.size());
    const double Pitch=T.PitchCm=Chain ? Wheels[0].PitchCm : 0.;
    constexpr double Clearance=1.e-6; // numerical tolerance in cm
    double Area=0.;
    for (int I=0;I<N;++I)
    {
        const auto& W=Wheels[I];
        if (!Finite(W.X) || !Finite(W.Y) || !Finite(W.Z) || !Finite(W.Radius) ||
            std::abs(W.X)>10000. || std::abs(W.Y)>10000. || std::abs(W.Z)>10000. ||
            W.Radius<.05 || W.Radius>2000.) return Reject("Invalid wheel size or position");
        if (std::abs(W.X-Wheels[0].X)>.01) return Reject("Align wheels in one plane");
        auto& L=T.Path[I];
        L.Centre={W.Y,W.Z};
        L.Radius=L.Rolling=W.Radius;
        if (Chain)
        {
            const double Expected=SprocketRadius(W.Teeth,W.PitchCm);
            if (Expected==0. || std::abs(W.PitchCm-Pitch)>1.e-8)
                return Reject("Match chain pitch and sprockets");
            if (std::abs(Expected-W.Radius)>1.e-6)
                return Reject("Sprocket pitch radius mismatch");
            L.Rolling=W.Teeth*Pitch/Tau;
        }
        else if (W.Teeth!=0 || W.PitchCm!=0. || !Finite(W.PitchCm))
            return Reject("Use smooth pulleys for a belt");
        T.Ratio[I]=T.Path[0].Rolling/L.Rolling;
        if (I>=2) Area+=Cross(T.Path[I-1].Centre-T.Path[0].Centre,L.Centre-T.Path[0].Centre);
        for (int J=0;J<I;++J)
        {
            const auto D=L.Centre-T.Path[J].Centre;
            const double Gap=L.Radius+T.Path[J].Radius+Clearance;
            if (Dot(D,D)<=Gap*Gap) return Reject("Wheels touch or overlap");
        }
    }
    if (N>2 && std::abs(Area)<Clearance*Clearance)
        return Reject("Crossed order or collinear idler");
    T.Direction=Area<0. ? -1 : 1;
    for (int I=0;I<N;++I)
    {
        auto& A=T.Path[I];
        const int Next=(I+1)%N;
        const auto& B=T.Path[Next];
        const auto D=B.Centre-A.Centre;
        const double Delta=A.Radius-B.Radius;
        const double Square=Dot(D,D);
        A.Span=std::sqrt(Square-Delta*Delta);
        // Exterior common tangent. Its outward unit normal satisfies
        // dot(D,normal)=rA-rB, with the side chosen by the path winding.
        A.Normal=(D*Delta+Point{D.Z,-D.Y}*(T.Direction*A.Span))*(1./Square);
        A.Start=A.Centre+A.Normal*A.Radius;
        A.End=B.Centre+A.Normal*B.Radius;
        // Every run must support the entire convex envelope of the discs.
        // This excludes crossing spans, hidden idlers and third-wheel grazes.
        for (int K=0;K<N;++K)
        {
            if (K==I || K==Next) continue;
            const auto& C=T.Path[K];
            if (Dot(C.Centre-A.Centre,A.Normal)+C.Radius>=A.Radius-Clearance)
                return Reject("Crossed run or idler inside loop");
        }
    }

    double Sum=0., Smallest=Tau, ContactTeeth=512.;
    for (int I=0;I<N;++I)
    {
        auto& L=T.Path[I];
        const Point Before=T.Path[(I+N-1)%N].Normal;
        L.Angle=std::atan2(Before.Z,Before.Y);
        double Turn=std::atan2(T.Direction*Cross(Before,L.Normal),Dot(Before,L.Normal));
        if (Turn<0.) Turn+=Tau;
        if (Turn<1.e-8) return Reject("Wheel has no wrap");
        T.Wrap[I]=Turn;
        L.Arc=Turn*L.Radius;
        T.Length+=L.Arc+L.Span;
        // A wrapped roller chain consumes one chord per tooth. Use mean
        // engagement at the two fractional end contacts on each sprocket.
        T.Required+=Turn*L.Rolling+L.Span;
        Sum+=Turn;
        Smallest=std::min(Smallest,Turn);
        ContactTeeth=std::min(ContactTeeth,Turn*Wheels[I].Teeth/Tau);
    }
    if (std::abs(Sum-Tau)>1.e-7) return Reject("Loop winds more than once");
    auto Park=[&](const char* Why) { T.Valid=true; T.Why=Why; return T; };
    if (Chain)
    {
        const double Demand=T.Required/Pitch;
        const double LinkCount=FreeLengthCm==0. ? std::ceil(Demand-1.e-9) : std::round(FreeLengthCm/Pitch);
        if (LinkCount<1. || LinkCount>4096. || Demand>4096.+1.e-9)
            return Reject("Chain exceeds link range");
        T.Links=int(LinkCount);
        T.Rest=LinkCount*Pitch;
        if (FreeLengthCm>0. && std::abs(T.Rest-FreeLengthCm)>1.e-7)
            return Reject("Chain requires whole links");
        T.SlackCm=std::max(0.,T.Rest-T.Required);
        if (LinkCount+1.e-9<Demand) return Park("Chain too short");
        if (T.SlackCm>std::min(1.5*Pitch,.03*T.Required)) return Park("Chain loose: move idler");
        if (ContactTeeth+1.e-9<2.) return Park("Wrap at least two teeth");
        // Fixture rating: 250 N per fully seated tooth up to a 1 kN pull.
        T.ForceN=std::min(1000.,250.*std::floor(ContactTeeth+1.e-9));
    }
    else
    {
        // Fixture belt: 32 kN axial stiffness, nominal 1.25% stretch,
        // 1 kN tight-side rating. Capstan friction with fixed mean tension.
        T.Rest=FreeLengthCm>0. ? FreeLengthCm : T.Required/1.0125;
        T.SlackCm=std::max(0.,T.Rest-T.Required);
        if (T.Rest<T.Required/1.03) return Park("Belt too short");
        T.Strain=(T.Required-T.Rest)/T.Rest;
        if (T.Strain<=1.e-9) return Park("Belt loose: move idler");
        const double Pretension=32000.*T.Strain;
        T.ForceN=2.*std::min(Pretension*std::tanh(.38*Smallest*.5),1000.-Pretension);
    }
    T.Efficiency=1.;
    for (int I=0;I<N;++I) T.Efficiency*=Chain ? .99 : .98;
    T.Valid=T.Engaged=true;
    return T;
}
}
