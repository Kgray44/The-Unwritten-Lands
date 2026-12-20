#pragma once

#include "Forge.h"
#include "Millwright.h"

namespace Ingenuity::Forge
{
namespace ForgeArt
{
using namespace Millwright;

// Machine coordinates in cm. The operator sees the negative X face.
// All angular detail shares the solver's zero on +Y, increasing toward +Z.
inline FVector Radial(double Angle)
{
    return FVector(0.,FMath::Cos(Angle),FMath::Sin(Angle));
}

struct FPattern
{
    FJoinery& Out;
    double H; // axial half width
    const FVector X=FVector::ForwardVector;
    static constexpr double Turn=2.*UE_DOUBLE_PI;

    // Revolve a profile in the axial/radial plane. A front face runs
    // from the bore outwards. Reversing the profile turns the normal in.
    void Skin(double A,double Ra,double B,double Rb,FLinearColor Metal,int Count=40,bool Mark=false)
    {
        FVector U=Radial(-.5*Turn/Count);
        for (int I=0;I<Count;++I)
        {
            const FVector V=Radial((I+.5)*Turn/Count);
            const FVector Normal=X*(Ra-Rb)+(U+V)*(.5*(B-A));
            Out.Quad(X*A+U*Ra,X*A+V*Ra,X*B+V*Rb,X*B+U*Rb,Normal,
                Mark && !I ? Vermilion : Metal);
            U=V;
        }
    }

    // Turned ring with two cut shoulders and an open axial bore.
    void Ring(double A,double B,double Inner,double Outer,FLinearColor Metal,
              int Count=40,bool Mark=false)
    {
        const double Cut=FMath::Min(.45,.23*FMath::Min(B-A,Outer-Inner));
        Skin(A,Inner,A,Outer-Cut,Metal,Count,Mark);
        Skin(A,Outer-Cut,A+Cut,Outer,Metal,Count,Mark);
        Skin(A+Cut,Outer,B-Cut,Outer,Metal,Count,Mark);
        Skin(B-Cut,Outer,B,Outer-Cut,Metal,Count);
        Skin(B,Outer-Cut,B,Inner,Metal,Count);
        Skin(B,Inner,A,Inner,Metal,Count);
    }

    // Solid shafts, pins and hexagonal fasteners. Pair adjacent cap
    // triangles into planar quads to avoid zero-length edges at the axis.
    void Pin(FVector Centre,double Radius,double Width,FLinearColor Metal,int Count=6,bool Mark=false)
    {
        const FVector D=X*(.5*Width);
        for (int I=0;I<Count;I+=2)
        {
            const FVector A=Radial((I-.5)*Turn/Count)*Radius;
            const FVector B=Radial((I+.5)*Turn/Count)*Radius;
            const FVector C=Radial((I+1.5)*Turn/Count)*Radius;
            Out.Quad(Centre+A-D,Centre+B-D,Centre+B+D,Centre+A+D,A+B,Mark && !I ? Bronze : Metal);
            Out.Quad(Centre+B-D,Centre+C-D,Centre+C+D,Centre+B+D,B+C,Metal);
            for (double Sign : {-1.,1.})
            {
                const auto End=Centre+D*Sign;
                Out.Quad(End,End+A,End+B,End+C,D*Sign,Mark && !I ? Vermilion : Metal);
            }
        }
    }

    void Hub()
    {
        Ring(-H*.83,H,3.,5.35,Gunmetal,32);
        Ring(-H,-H*.83,3.,4.95,Bronze,32,true);
    }

    // Recessed web with raised ribs, an index arm and hexagonal bosses.
    void Web(double Reach,int Arms,double Bend,FLinearColor Metal)
    {
        for (int I=0;I<Arms;++I)
        {
            const double Angle=I*Turn/Arms;
            const FVector A=Radial(Angle)*4.7;
            const FVector B=Radial(Angle+Bend)*(Reach+.55);
            const FVector E=(B-A).GetSafeNormal();
            const double Width=FMath::Clamp(Reach*.18,1.9,3.7);
            Out.Rail(A,B,H*.92,Width,Metal);
            const FVector Offset=-X*(H*.46);
            Out.Rail(A+E*.65+Offset,B-E*1.45+Offset,.34,.31*Width,I ? Bronze : Vermilion);
            Pin(B-E*1.37+Offset-X*.19,.48,.44,Bronze);
        }
    }

    void Teeth(const Part& P)
    {
        const bool Spur=P.Type==Kind::Gear;
        const auto& T=P.Teeth;
        const double R=Spur ? Pitch(T) : P.Radius;
        const double Root=R-(Spur ? 1.25*T.Module : 1.);
        const double Inner=Root-FMath::Clamp(.17*Root,2.25,5.);
        const double Step=Turn/T.Count;
        // One polar half-profile shared by all teeth. Preserve the base
        // circle transition and sample both sides of the pitch circle.
        double Radius[6]{},Half[6]{};
        int Samples=0;
        auto Flank=[&](double At)
        {
            Radius[Samples]=At;
            Half[Samples++]=HalfTooth(T,At);
        };
        if (Spur)
        {
            const double Base=R*FMath::Cos(T.Pressure*Turn/360.);
            Flank(Root);
            if (Base>Root+.0001) Flank(Base);
            Flank(FMath::Lerp(FMath::Max(Base,Root),R,.42));
            Flank(R);
            Flank(R+.48*T.Module);
            Flank(R+T.Module);
        }
        else
        {
            // Four-centimetre chain pitch, deep roller gaps and clipped tips.
            Radius[0]=Root; Radius[1]=R+.76; Radius[2]=R+1.05;
            Half[0]=.76/R; Half[1]=.68/R; Half[2]=.46/R;
            Samples=3;
        }
        const FVector D=X*H;
        auto Faces=[&](FVector A,FVector B,FVector C,FVector E,FLinearColor Metal)
        {
            Out.Quad(A-D,B-D,C-D,E-D,-X,Metal);
            Out.Quad(A+D,B+D,C+D,E+D,X,Metal);
        };
        // Perimeter travels counterclockwise on the outside, clockwise in
        // the opening. The flank shares its root edge with the blank.
        auto Edge=[&](FVector A,FVector B,FLinearColor Metal)
        {
            Out.Quad(A-D,B-D,B+D,A+D,(B-A)^X,Metal);
        };
        auto Blank=[&](FVector A,FVector B,FLinearColor Metal)
        {
            Faces(A*Inner,B*Inner,B*Root,A*Root,Metal);
            Edge(B*Inner,A*Inner,Gunmetal);
        };
        for (int I=0;I<T.Count;++I)
        {
            const double Angle=Step*I;
            const auto Metal=Spur ? Bronze : Gunmetal;
            const FVector L=Radial(Angle-Half[0]),RimEnd=Radial(Angle+Half[0]);
            Blank(L,RimEnd,I ? Metal : Vermilion);
            if (Step>Half[0]*2.+1.e-8)
            {
                const FVector Next=Radial(Angle+Step-Half[0]);
                Blank(RimEnd,Next,Metal);
                Edge(RimEnd*Root,Next*Root,Gunmetal);
            }
            FVector A=L*Root,B=RimEnd*Root;
            for (int J=1;J<Samples;++J)
            {
                const FVector C=Radial(Angle-Half[J])*Radius[J];
                const FVector E=Radial(Angle+Half[J])*Radius[J];
                Faces(A,B,E,C,I ? Metal : Vermilion);
                Edge(A,C,Spur ? Bronze : Millwright::Copper);
                Edge(E,B,Spur ? Bronze : Millwright::Copper);
                A=C;
                B=E;
            }
            Edge(A,B,I ? Metal : Cream);
        }
        Web(Inner,Spur ? 6 : 5,Spur ? .12 : 0.,Spur ? Gunmetal : Enamel);
    }

    void Shaft()
    {
        Pin(FVector::ZeroVector,3.,2.*H-.5,Gunmetal,32,true);
        for (double S : {-1.,1.})
            Pin(X*(S*(H-.125)),2.72,.25,Bronze,32,true);
    }

    void Bearing()
    {
        // Double bush with the broad mounting flange against the tooling
        // plate at X=+5. Four recessed fasteners stay fixed with the body.
        Ring(2.85,H,3.,10.,Gunmetal,32);
        Ring(-4.,2.85,3.,6.95,Enamel,32);
        Ring(-H,-4.,3.,4.4,Bronze,32);
        Ring(-4.8,-4.,4.55,6.35,Gunmetal,32);
        Out.Rim(X*(-4.8),5.1,5.52,.25,Millwright::Copper,32);
        for (int I=0;I<4;++I)
        {
            const auto At=Radial((I+.5)*Turn/4.)*8.36;
            Out.Rim(At+X*2.7,.45,1.12,.3,Bronze,12);
            Pin(At+X*2.24,.82,.72,Gunmetal);
        }
    }

    void Crank(double R)
    {
        const FVector Arm=X*(H*.43),Grip=FVector::RightVector*(R-2.3);
        Out.Rail(Arm-FVector::RightVector*9.,Arm+Grip,H*.67,4.,Enamel);
        Out.Rail(Arm+Grip-X*(H*.33),FVector::RightVector*5.1+X*(H*.10),.35,.92,Vermilion);
        Pin(-FVector::RightVector*8.1+Arm,3.28,H*.85,Gunmetal,16);
        Pin(-FVector::RightVector*8.1,1.2,.72,Bronze);
        // Turned hardwood sleeve on the projecting hand pin.
        Pin(Grip-X*(H*.075),1.28,1.85*H,Bronze,16);
        Out.Rim(Grip-X*(H*.42),1.18,2.12,H*.83,Heart,20);
        for (double S : {-.85,-.1}) Out.Rim(Grip+X*(S*H),1.28,2.19,.48,Bronze,20);
    }

    void Brake(double R)
    {
        // Vented brake disc. The swept friction track is concentric with
        // the shaft. Open slots separate the nine short cooling vanes.
        Ring(-.71*H,.71*H,7.85,R,Gunmetal,48);
        Ring(-.84*H,-.71*H,8.5,R-.75,Millwright::Copper,48,true);
        for (int I=0;I<9;++I)
        {
            const auto D=Radial(I*Turn/9.);
            Out.Rail(D*4.95,D*8.4,H*1.18,2.14,Gunmetal);
            Pin(D*6.5-X*(.61*H),.57,.48,I ? Bronze : Vermilion);
        }
    }

    void Flywheel(double R)
    {
        const double Inner=.69*R;
        Ring(-H,H,Inner+.95,R,Gunmetal,56,true);
        Ring(-H*.83,H*.83,Inner,Inner+.95,Bronze,56);
        Web(Inner,7,.29,Enamel);
    }

    void Pulley(double R)
    {
        // A continuous turned belt seat with raised rounded lips.
        const double Inside=R-2.85;
        Skin(-H,Inside,-H,R-.5,Bronze,48,true);
        Skin(-H,R-.5,-H+.5,R,Bronze,48,true);
        Skin(-H+.5,R,-H+1.,R,Bronze,48);
        Skin(-H+1.,R,-H+1.95,R-.84,Gunmetal,48);
        Skin(-H+1.95,R-.84,H-1.95,R-.84,Heart,48);
        Skin(H-1.95,R-.84,H-1.,R,Gunmetal,48);
        Skin(H-1.,R,H-.5,R,Bronze,48);
        Skin(H-.5,R,H,R-.5,Bronze,48);
        Skin(H,R-.5,H,Inside,Bronze,48);
        Skin(H,Inside,-H,Inside,Gunmetal,48);
        Web(Inside,4,0.,Heart);
    }

    // Open end bell. The copper returns and the single pale index turn
    // with the keyed hub inside the fixed enamel and brass frame.
    void Motor()
    {
        Ring(-3.25,4.4,5.3,8.83,Gunmetal,40);
        Ring(-4.3,-3.25,5.3,6.24,Millwright::Copper,32);
        for (int I=0;I<10;++I)
        {
            const FVector D=Radial(Turn*I/10.);
            Out.Rail(D*9.18-X*3.6,D*9.18+X*4.12,1.36,3.1,Millwright::Copper,D);
            Out.Rail(D*6.1-X*3.7,D*9.44-X*3.7,1.01,2.52,Millwright::Copper);
            Out.Rail(D*6.34-X*4.27,D*9.3-X*4.27,.26,I ? .68 : 1.8,I ? Bronze : Cream);
        }
    }

    void MotorShell()
    {
        Ring(-4.95,4.85,10.36,12.67,Enamel,48);
        for (double Side:{-1.,1.})
        {
            const double Face=Side*5.38;
            Ring(Face-.56,Face+.56,10.22,13.9,Bronze,48);
            const FVector D=FVector::RightVector*Side;
            Out.Rail(D*5.91-X*5.03,D*11.57-X*5.03,.96,4.23,Enamel);
        }
        for (int I=0;I<20;++I)
        {
            const FVector D=Radial(Turn*I/20.);
            Out.Rail(D*13.08-X*4.87,D*13.08+X*4.87,1.15,.69,Enamel,D);
            if (I%5==0) Pin(D*12.07-X*5.96,.61,.46,Gunmetal,6,true);
        }
    }

    void Generator(double R)
    {
        // Radial copper windings wrap over both ends of the iron core.
        // The twelve pole shoes rotate with it. The host owns the lamp.
        Ring(-H*.68,H*.68,5.,8.35,Gunmetal,40);
        Ring(-H*.92,-H*.68,5.42,7.32,Bronze,40,true);
        for (int I=0;I<12;++I)
        {
            const FVector D=Radial(I*Turn/12.);
            const FVector A=D*(R-2.35), B=D*(R-1.);
            Out.Rail(A-X*(H*.73),A+X*(H*.73),2.2,2.76,Millwright::Copper,D);
            Out.Rail(B-X*(H*.67),B+X*(H*.67),1.42,3.7,Gunmetal,D);
            for (double S : {-1.,1.})
            {
                const auto E=X*(S*H*.73);
                Out.Rail(D*7.57+E,D*(R-1.37)+E,1.2,2.61,Millwright::Copper);
                Out.Rail(D*8.03+E+X*(S*.58),D*12.29+E+X*(S*.58),.22,.82,I ? Bronze : Vermilion);
            }
        }
    }
};
}

inline void DrawPart(Millwright::FJoinery& Out,const Part& P)
{
    if ((P.Type>Kind::Generator && P.Type!=Kind::Motor) || !(P.Length>0. && P.Radius>0.)) return;
    if ((P.Type==Kind::Gear || P.Type==Kind::Sprocket) && P.Teeth.Count<=0) return;
    ForgeArt::FPattern Mold{Out,P.Length*.5};
    if (P.Type!=Kind::Shaft && P.Type!=Kind::Bearing) Mold.Hub();
    switch (P.Type)
    {
    case Kind::Gear:
    case Kind::Sprocket:  Mold.Teeth(P); break;
    case Kind::Shaft:     Mold.Shaft(); break;
    case Kind::Bearing:   Mold.Bearing(); break;
    case Kind::Crank:     Mold.Crank(P.Radius); break;
    case Kind::Brake:     Mold.Brake(P.Radius); break;
    case Kind::Flywheel:  Mold.Flywheel(P.Radius); break;
    case Kind::Pulley:    Mold.Pulley(P.Radius); break;
    case Kind::Generator: Mold.Generator(P.Radius); break;
    case Kind::Motor:     Mold.Motor(); break;
    case Kind::Lamp:
    case Kind::Switch:    break; // Stationary plate fittings use DrawDevice.
    }
}
}
