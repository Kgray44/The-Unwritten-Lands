#pragma once

#include "ForgeArt.h"

namespace Ingenuity::Forge
{
namespace WiringArt
{
inline const FLinearColor ReturnBlue(.045f,.35f,.74f,.56f);
inline const FLinearColor LiveRed(.89f,.068f,.024f,.57f);
inline const FLinearColor Guide(.085f,.84f,.76f,.48f);
inline const FLinearColor Signal(.44f,.032f,.016f,.84f), Return(.018f,.16f,.37f,.83f);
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

// Rotate the knife about the housing's Y axis, from -KnifeAngle (open)
// to +KnifeAngle (closed). Its grip swings out toward the operator.
inline const FVector KnifePivot(-7.03,0.,0.);
inline const double KnifeAngle=FMath::Atan2(6.68,1.19);

inline void DrawDevice(Millwright::FJoinery& Out,const Part& P)
{
    using namespace Millwright;
    if (!P.PlateDevice()) return;
    ForgeArt::FPattern Turn{Out,7.};
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;

    if (P.Type==Kind::Battery)
    {
        // Ribbed enamel accumulator, raised polarity badges on the posts.
        Turn.Pin(X*5.,15.,4.,Gunmetal,40);
        Turn.Pin(-X*1.3,13.7,8.6,Enamel,40);
        for (double Depth : {-5.46,-4.35,1.78})
            Out.Rim(X*Depth,13.3,14.3,.65,Bronze,40);
        for (double Side : {-1.,1.})
        {
            for (int I=-2;I<=2;++I)
            {
                const auto Tab=-X*5.8+Y*(I*2.65)+Z*(Side*10.1);
                Out.Rail(Tab-Y*.94,Tab+Y*.94,.47,.72,WiringArt::Rubber);
            }
            for (double Top : {-1.,1.})
                Turn.Pin(-X*5.78+Y*(Side*9.75)+Z*(Top*6.53),.72,.84,Bronze,8);
        }
        const FVector Dial=-X*5.77;
        Turn.Pin(Dial,5.5,.5,Cream,32);
        Out.Rim(Dial,5.38,5.94,.89,Millwright::Copper,32);
        // Lower sweep is a centre-zero current indicator. Raised + and
        // minus marks distinguish charge and draw without relying on hue.
        for (const double Side : {-1.,1.})
        {
            const auto Sign=Dial-X*.43-Z*2.1+Y*(Side*3.62);
            Out.Rail(Sign-Y*.71,Sign+Y*.71,.24,.33,Gunmetal);
            if (Side>0.) Out.Rail(Sign-Z*.71,Sign+Z*.71,.27,.33,Gunmetal);
        }
        Out.Rail(Dial-X*.39-Z*4.36,Dial-X*.39-Z*5.02,.31,.28,Gunmetal);
        for (int I=0;I<=8;++I)
        {
            const double A=(I-4)*.27;
            const auto Tick=Z*FMath::Cos(A)+Y*FMath::Sin(A);
            const auto Face=Dial-X*.37;
            Out.Rail(Face+Tick*(I%2 ? 4.38 : 3.87),Face+Tick*5.,.26,.27,
                I==0 ? Vermilion : I==8 ? WiringArt::Guide : Gunmetal);
        }
        return;
    }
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
    Turn.Pin(-X*6.57,2.31,1.89,Gunmetal,16);
    Out.Rail(KnifePivot-Y*2.89,KnifePivot+Y*2.89,1.49,1.52,Bronze);
    for (double Side : {-1.,1.})
    {
        const auto Ear=KnifePivot+Y*(Side*2.13);
        Turn.Pin(Ear+X*.32,1.,1.91,Millwright::Copper,10);
        Turn.Pin(Ear-X*.78,.61,.43,Bronze);
    }
}

inline void DrawChargeNeedle(Millwright::FJoinery& Out)
{
    const auto Pivot=-FVector::ForwardVector*6.48;
    Out.Rail(Pivot,Pivot+FVector::UpVector*4.12,.36,.29,Millwright::Vermilion);
    ForgeArt::FPattern Turn{Out,7.};
    Turn.Pin(Pivot,.82,.65,Millwright::Gunmetal,12);
}

inline void DrawKnife(Millwright::FJoinery& Out)
{
    using namespace Millwright;
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
    const FVector Tip=-X*FMath::Sqrt(6.68*6.68+1.19*1.19);
    Out.Rail(FVector::ZeroVector,Tip,2.12,1.05,Bronze,Y);
    for (double Side : {-1.,1.})
    {
        const FVector Inlay=Z*(Side*.53);
        Out.Rail(Inlay-X*1.3,Inlay-X*5.65,.95,.18,Millwright::Copper,Y);
        const FVector End=Tip+Y*(Side*3.21);
        Out.Rail(End-Y*.27,End+Y*.27,2.77,2.24,Bronze);
    }
    Out.Rail(Tip-Y*3.13,Tip+Y*3.13,2.63,2.08,Cream);
}

// Build both strain reliefs on the sampled route. The live span owns
// the middle twelve links. A preview uses their exact rest positions.
inline void DrawHarnessLead(Millwright::FJoinery& Out,const WireDetail::Lead& Route,bool Preview,bool Positive)
{
    using namespace WiringArt;
    const auto Finish=Preview ? Guide : Positive ? Signal : Return;
    const auto At=[&](int I){
        const auto& P=Route.Path[I];
        return FVector(P.X,P.Y,P.Z);
    };
    FVector Previous[8]{};
    FVector Radial=FVector::UpVector;
    for (int I=1;I<=Route.Tip;++I)
    {
        const bool Gap=!Preview && I>Route.First && I<=Route.Last;
        if (Gap && I<Route.Last) continue;
        const auto Centre=At(I);
        const auto In=I==1 ? FVector::ZeroVector : (Centre-At(I-1)).GetSafeNormal();
        const auto Next=I==Route.Tip ? FVector::ZeroVector : (At(I+1)-Centre).GetSafeNormal();
        const auto Axis=(In+Next).GetSafeNormal();
        Radial=(Radial-Axis*(Axis|Radial)).GetSafeNormal();
        if (Radial.IsNearlyZero()) Radial=Axis.GetSafeNormal2D().IsNearlyZero() ?
            FVector::RightVector : (Axis^FVector::UpVector).GetSafeNormal();
        const auto Cross=Axis^Radial;
        const double R=Route.BootCm(I);
        const int Segment=FMath::Min(I-2,Route.Tip-I);
        const auto Tint=Preview || Segment>=3 ? Finish : Segment==0 ? Millwright::Bronze : Rubber;
        FVector Ring[8];
        for (int J=0;J<8;++J)
        {
            const double Angle=J*Tau/8.;
            Ring[J]=Centre+(Radial*FMath::Cos(Angle)+Cross*FMath::Sin(Angle))*R;
        }
        if (I>1 && !Gap)
            for (int J=0;J<8;++J)
            {
                const int K=(J+1)%8;
                Out.Quad(Previous[J],Previous[K],Ring[K],Ring[J],Ring[K]+Ring[J]-Centre*2.,Tint);
            }
        for (int J=0;J<8;++J) Previous[J]=Ring[J];
    }
}
}
