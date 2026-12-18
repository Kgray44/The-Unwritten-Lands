#pragma once

#include "ForgeArt.h"

namespace Ingenuity::Forge
{
namespace WiringArt
{
inline const FLinearColor ReturnBlue(.045f,.35f,.74f,.56f);
inline const FLinearColor LiveRed(.89f,.068f,.024f,.57f);
inline const FLinearColor Guide(.085f,.84f,.76f,.48f);
inline const FLinearColor Rubber(.025f,.041f,.053f,.82f);
}

// Local +X points into the board. Keep the posts separate so the same
// terminal assembly can stay fixed in front of a spinning armature.
inline void DrawPosts(Millwright::FJoinery& Out)
{
    using namespace Millwright;
    ForgeArt::FPattern Turn{Out,2.};
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
    for (double Side : {-1.,1.})
    {
        const auto Colour=Side<0. ? WiringArt::LiveRed : WiringArt::ReturnBlue;
        const FVector Base=Y*(Side*8.);
        // Glazed foot, insulated collar, brass nut and copper contact.
        Turn.Pin(Base-X*5.81,2.04,1.46,Cream,16);
        Turn.Pin(Base-X*7.09,1.89,1.26,Colour,16);
        Turn.Pin(Base-X*8.10,1.53,.92,Bronze);
        Turn.Pin(Base-X*8.75,.98,.50,Millwright::Copper,12);
        // Raised polarity symbols stay visible above either cable ferrule.
        const FVector Badge=Base-X*6.21;
        Out.Rail(Badge+Z*.95,Badge+Z*4.79,.76,3.11,Colour);
        const FVector Mark=Badge-X*.48+Z*3.28;
        Out.Rail(Mark-Y*1.07,Mark+Y*1.07,.26,.56,Cream);
        if (Side<0.) Out.Rail(Mark-Z*1.08,Mark+Z*1.08,.31,.56,Cream);
    }
}

// The generator's built-in load has a small pilot light on a stationary
// bridge above the shaft. Keep the centre bore clear all the way through.
inline const FVector PilotCentre(-8.95,0.,9.2);
inline void DrawPilotBridge(Millwright::FJoinery& Out)
{
    using namespace Millwright;
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector;
    ForgeArt::FPattern Turn{Out,1.};
    for (double Side : {-1.,1.})
    {
        const FVector Seat(-6.27,Side*8.,4.36);
        const FVector Top=PilotCentre+X*2.68+Y*(Side*2.53);
        Out.Rail(Seat,Top,.95,1.59,Enamel);
        Out.Rail(Seat-X*.48,Top-X*.48,.18,.65,Bronze);
    }
    Turn.Pin(PilotCentre+X*2.50,3.76,1.30,Gunmetal,20);
    Out.Rim(PilotCentre+X*1.15,2.68,3.56,1.46,Bronze,20);
}

inline void DrawDevice(Millwright::FJoinery& Out,const Part& P,bool On)
{
    using namespace Millwright;
    if (P.Type!=Kind::Lamp && P.Type!=Kind::Switch) return;
    ForgeArt::FPattern Turn{Out,7.};
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;

    // Both castings share a 24 cm mounting flange and a turned cover.
    Turn.Pin(X*4.4,12.,5.2,Gunmetal,32);
    Turn.Ring(-5.84,1.95,6.03,11.39,Enamel,32);
    Turn.Ring(-6.21,-5.76,10.49,11.49,Bronze,32);
    Out.Rim(-X*.11,11.31,11.60,.71,Millwright::Copper,32);
    for (int I=0;I<4;++I)
    {
        const FVector Screw=ForgeArt::Radial((I+.5)*Tau/4.)*9.13-X*6.08;
        Turn.Pin(Screw,.89,.69,Bronze,8);
        Out.Rail(Screw-X*.36-Y*.52,Screw-X*.36+Y*.52,.11,.21,Gunmetal);
    }
    if (P.Type==Kind::Lamp)
    {
        // The host supplies the luminous globe, centred at X=-4, R=5.5.
        // Recess the reflector and bow the guard clear of the glass.
        Turn.Skin(-2.2,6.10,1.84,3.45,Bronze,32);
        Out.Rim(-X*5.95,5.86,6.33,.48,Millwright::Copper,32);
        for (double Angle : {Tau/6.,Tau/3.,-Tau/6.,-Tau/3.})
        {
            const auto R=ForgeArt::Radial(Angle);
            const auto Foot=R*6.83-X*5.98, Elbow=R*6.06-X*8.39;
            Turn.Pin(Foot,.77,.64,Bronze,8);
            Out.Rail(Foot,Elbow,.58,.65,Bronze,X^R);
            Out.Rail(Elbow,R*4.25-X*9.97,.58,.65,Bronze,X^R);
        }
        Turn.Ring(-10.32,-9.64,3.83,4.62,Bronze,24);
        return;
    }

    // A brass knife with an insulated cross-grip throws between two
    // detents. The fixed bar and circle mark closed and open respectively.
    Turn.Pin(-X*1.96,6.15,7.62,WiringArt::Rubber,24);
    Out.Rim(-X*5.94,5.66,6.08,.51,Millwright::Copper,24);
    for (double Side : {-1.,1.})
    {
        const FVector Catch=Z*(Side*6.68)-X*6.26;
        Turn.Pin(Catch,1.79,1.16,Side>0. ? WiringArt::Guide : Vermilion,16);
        Turn.Pin(Catch-X*.72,1.07,.45,Millwright::Copper,12);
    }
    const FVector Legend=Y*3.10-X*6.04;
    Out.Rail(Legend+Z*6.26,Legend+Z*8.87,.54,.63,Cream);
    Out.Rim(Legend-Z*7.55,.69,1.33,.54,Cream,16);
    const FVector Pivot=-X*7.03,Tip=-X*8.22+Z*(On ? 6.68 : -6.68);
    Turn.Pin(-X*6.57,2.31,1.89,Gunmetal,16);
    Out.Rail(Pivot,Tip,2.12,1.05,Bronze,Y);
    Turn.Pin(Pivot-X*.74,1.48,1.23,Millwright::Copper,12);
    Turn.Pin(Pivot-X*1.47,.84,.45,Bronze);
    Out.Rail(Tip-Y*3.46,Tip+Y*3.46,2.08,2.63,On ? WiringArt::Guide : Vermilion);
    for (double Side : {-1.,1.})
    {
        const FVector End=Tip+Y*(Side*3.21);
        Out.Rail(End-Y*.27,End+Y*.27,2.24,2.77,Bronze);
    }
}

// Board-space terminal centres. Sweep one jacket through two quarter
// bends, keeping the span on the operator's side of the wheels at X=-60.
inline void DrawLead(Millwright::FJoinery& Out,Vec A,Vec B,bool Preview,bool Positive)
{
    using namespace Millwright;
    const auto Jacket=Preview ? WiringArt::Guide : Positive ? WiringArt::LiveRed : WiringArt::ReturnBlue;
    const FVector Start(A.X,A.Y,A.Z),End(B.X,B.Y,B.Z);
    const FVector X=FVector::ForwardVector,Delta(0.,B.Y-A.Y,B.Z-A.Z);
    const double Span=Delta.Size();
    constexpr double Front=WireDetail::Plane;
    if (Span<.01)
    {
        // Coincident projections share one visible axial run.
        const double Lo=FMath::Min(Front,FMath::Min(A.X,B.X));
        const double Hi=FMath::Max(Front,FMath::Max(A.X,B.X));
        constexpr double Diameter=2.*WireDetail::Radius;
        if (Hi-Lo>.01) Out.Rail({Lo,A.Y,A.Z},{Hi,A.Y,A.Z},Diameter,Diameter,Jacket);
        return;
    }
    const FVector Along=Delta/Span,Across=Along^X;
    const double Gauge=FMath::Min(WireDetail::Radius,.14*Span);
    const double ReachA=FMath::Abs(Front-A.X),ReachB=FMath::Abs(Front-B.X);
    const double Limit=FMath::Min(2.*Gauge,Span*.23);
    const double BendA=FMath::Min(Limit,ReachA*.42),BendB=FMath::Min(Limit,ReachB*.42);
    const FVector Leave=Front<A.X ? -X : X,Arrive=Front<B.X ? X : -X;
    const FVector CornerA(Front,A.Y,A.Z),CornerB(Front,B.Y,B.Z);
    FVector Previous[8];
    bool Started=false;
    auto Section=[&](FVector Centre,FVector Tangent)
    {
        const FVector Normal=Across^Tangent;
        FVector Next[8];
        for (int I=0;I<8;++I)
        {
            const double Angle=(I+.5)*Tau/8.;
            Next[I]=Centre+(Normal*FMath::Cos(Angle)+Across*FMath::Sin(Angle))*Gauge;
        }
        if (Started)
            for (int I=0;I<8;++I)
            {
                const int J=(I+1)%8;
                Out.Quad(Previous[I],Previous[J],Next[J],Next[I],Next[I]+Next[J]-Centre*2.,Jacket);
            }
        for (int I=0;I<8;++I) Previous[I]=Next[I];
        Started=true;
    };
    if (ReachA>.01)
    {
        Section(Start,Leave);
        for (int I=0;I<=4;++I)
        {
            const double C=FMath::Cos(I*Tau/16.),S=FMath::Sin(I*Tau/16.);
            Section(CornerA+(Along*(1.-C)+Leave*(S-1.))*BendA,Leave*C+Along*S);
        }
    }
    else Section(CornerA,Along);
    if (ReachB>.01)
    {
        for (int I=0;I<=4;++I)
        {
            const double C=FMath::Cos(I*Tau/16.),S=FMath::Sin(I*Tau/16.);
            Section(CornerB+(Along*(S-1.)+Arrive*(1.-C))*BendB,Along*C+Arrive*S);
        }
        Section(End,Arrive);
    }
    else Section(CornerB,Along);

    // Insulated boots with crimped collars visible at oblique angles.
    ForgeArt::FPattern Turn{Out,1.};
    auto Boot=[&](FVector Base,FVector Direction,double Reach)
    {
        if (Reach<11.) return;
        Turn.Pin(Base+Direction*3.42,1.42*Gauge,3.16,WiringArt::Rubber,12);
        Turn.Pin(Base+Direction*2.53,1.57*Gauge,1.47,Bronze,12);
        Turn.Pin(Base+Direction*4.72,1.49*Gauge,.63,Positive ? WiringArt::LiveRed : WiringArt::ReturnBlue,12);
    };
    Boot(Start,Leave,ReachA);
    Boot(End,-Arrive,ReachB);
}
}
