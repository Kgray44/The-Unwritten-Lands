#pragma once

#include "Fittings.h"
#include "Millwright.h"

namespace Ingenuity::Fittings
{
namespace PipeArt
{
using namespace Millwright;
inline const FLinearColor Packing(.032f,.044f,.048f,.84f);
inline const FLinearColor Lining(.043f,.079f,.085f,.53f);
inline const FLinearColor Turquoise(.064f,.64f,.53f,.46f);
inline const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
inline constexpr int Sides=16;

// An axial profile along a local Y or Z port. Increasing axial distance
// faces the outside of the casing. Run the opposite way for the bore.
struct FTube
{
    FJoinery& Out;
    FVector Axis;
    void Band(double A,double Ra,double B,double Rb,FLinearColor Finish) const
    {
        const FVector Cross=Axis^X;
        FVector U=X;
        for (int I=1;I<=Sides;++I)
        {
            const double Angle=I*(2.*UE_DOUBLE_PI/Sides);
            const FVector V=X*FMath::Cos(Angle)+Cross*FMath::Sin(Angle);
            const FVector Normal=(U+V)*(B-A)+Axis*(2.*(Ra-Rb));
            Out.Quad(Axis*A+U*Ra,Axis*A+V*Ra,Axis*B+V*Rb,Axis*B+U*Rb,Normal,Finish);
            U=V;
        }
    }
    // The last 6 cm belong to the threaded socket. Each face carries
    // its own dark compression seal around an unobstructed 80 mm bore.
    void Socket(double End) const
    {
        Band(End-6.,5.,End-5.5,5.47,Gunmetal);
        Band(End-5.5,5.47,End-4.31,5.47,Gunmetal);
        Band(End-4.31,5.47,End-3.87,6.,Bronze);
        Band(End-3.87,6.,End-1.24,6.,Bronze);
        Band(End-1.24,6.,End-.82,5.58,Bronze);
        Band(End-.82,5.58,End-.14,5.58,Packing);
        Band(End-.14,5.58,End,5.41,Packing);
        Band(End,5.41,End,4.54,Packing);
        Band(End,4.54,End,4.,Millwright::Copper);
    }
};

inline void Elbow(FJoinery& Out)
{
    FTube{Out,-Y}.Socket(20.);
    FTube{Out,-Z}.Socket(20.);
    // Both cuts meet on Y=Z, including the four-centimetre inner wall.
    // A solder seam runs across the two mitred ends without an open gap.
    for (double Radius : {5.,4.})
    {
        const bool Inside=Radius<5.;
        const auto Metal=Inside ? Lining : Millwright::Copper;
        const auto Seam=Inside ? Lining : Bronze;
        const double Sign=Inside ? -1. : 1.;
        auto Cut=[&](int I)
        {
            const double Angle=I*(2.*UE_DOUBLE_PI/Sides);
            return (X*FMath::Cos(Angle)+(Y+Z)*FMath::Sin(Angle))*Radius;
        };
        FVector A=Cut(0);
        for (int I=1;I<=Sides;++I)
        {
            const auto B=Cut(I);
            for (const auto& Along : {Y,Z})
            {
                const FVector U=A-Along*(A|Along),V=B-Along*(B|Along);
                const FVector Normal=(U+V)*Sign;
                const FVector C=A-Along*1.02,D=B-Along*1.02;
                Out.Quad(U-Along*(Inside ? 20. : 14.),V-Along*(Inside ? 20. : 14.),D,C,Normal,Metal);
                Out.Quad(C,D,B,A,Normal,Seam);
            }
            A=B;
        }
    }
}

inline void Check(FJoinery& Out)
{
    // Cast arrow and stop bar on a dark porcelain insert. Port 0 to 1.
    const FVector Face=-X*5.08;
    Out.Rail(Face-Y*11.8,Face+Y*11.8,.82,8.2,Gunmetal);
    const FVector Mark=Face-X*.59;
    Out.Rail(Mark-Y*8.15,Mark+Y*5.37,.63,1.38,Cream);
    for (double Side : {-1.,1.})
        Out.Rail(Mark+Y*.48+Z*(Side*3.13),Mark+Y*5.74,.72,1.33,Cream);
    Out.Rail(Mark+Y*7.71-Z*3.31,Mark+Y*7.71+Z*3.31,.73,1.30,Bronze);
    for (double Side : {-1.,1.})
        Out.Rim(Mark+Y*(Side*10.36),.21,.66,.56,Bronze,8);
}

inline void Gate(FJoinery& Out,int Opening)
{
    // The spindle rises toward the operator. The marked spoke moves
    // from the bottom to the top over the four opening increments.
    const double Steps=double(FMath::Clamp(Opening,0,4));
    const FVector Hub=-X*(8.22+.85*Steps);
    Out.Rim(-X*5.08,.94,4.58,2.62,Gunmetal,20);
    Out.Rim(-X*6.42,.86,2.57,1.11,Bronze,16);
    Out.Rail(-X*5.28,Hub-X*1.15,1.61,1.61,Millwright::Copper,Y);
    Out.Rim(Hub,.77,1.65,1.79,Bronze,16);
    Out.Rim(Hub,3.88,4.91,1.28,Vermilion,24);
    Out.Rim(Hub-X*.66,4.12,4.60,.17,Bronze,24);
    for (int I=0;I<3;++I)
    {
        const double Angle=(Steps-2.)*(UE_DOUBLE_PI*.25)+I*(2.*UE_DOUBLE_PI/3.);
        const FVector Arm=Y*FMath::Cos(Angle)+Z*FMath::Sin(Angle);
        Out.Rail(Hub+Arm*1.42,Hub+Arm*4.17,1.04,1.12,I ? Vermilion : Cream);
        if (!I) Out.Rim(Hub+Arm*3.54-X*.94,.16,.81,1.08,Cream,8);
    }
    const FVector Scale=-X*5.07+Y*9.62;
    Out.Rail(Scale-Y*4.06,Scale+Y*4.06,.83,6.85,Packing);
    for (int I=0;I<4;++I)
    {
        const FVector Mark=Scale+Y*((I-1.5)*1.93)-X*.54;
        Out.Rail(Mark-Z*2.48,Mark+Z*2.48,.39,1.44,
            I<Opening ? Turquoise : Opening ? Gunmetal : Vermilion);
    }
}

inline void Tank(FJoinery& Out,const Piece& P)
{
    // The liquid occupies X +/-24, Y +/-29, from the floor to Z=80.
    // Keep the front sight glass open and the inner back plate shaded.
    const double Side=P.Turn==2 ? -1. : 1.;
    const auto Trim=P.Type==Kind::TankA ? Millwright::Copper : Enamel;
    Out.Quad({24.08,-29.,0.},{24.08,29.,0.},{24.08,29.,80.},{24.08,-29.,80.},-X,Lining);
    for (int I=0;I<10;++I)
    {
        const FVector Base(24.56,-26.1+I*5.8,0.);
        Out.Rail(Base,Base+Z*80.,.82,5.73,Grain(Oak,I));
    }
    for (double S : {-1.,1.})
    {
        const FVector Wall=Y*(S*29.5);
        for (int I=0;I<8;++I)
        {
            const FVector Board=Wall+X*(-21.875+I*6.25);
            Out.Rail(Board+Z*(S==Side ? 6. : 0.),Board+Z*80.,.88,6.2,Grain(Oak,I+5),Y);
        }
        for (double Level : {6.98,39.97,76.14})
        {
            const FVector Strap=Y*(S*29.88)+Z*Level;
            Out.Rail(Strap-X*25.,Strap+X*25.,.23,1.91,Gunmetal,Y);
        }
        const FVector Post(-24.40,S*26.23,0.);
        Out.Rail(Post,Post+Z*80.,.73,7.47,Heart);
        Out.Rail(Post-X*.36,Post-X*.36+Z*80.,.25,5.84,Trim);
        for (double Level : {3.,77.})
            Out.Rim(Post-X*.46+Z*Level,.25,1.54,.26,Bronze,8);
        const FVector Rail(-24.40,S*22.41,0.);
        Out.Rail(Rail,Rail+Z*80.,.95,1.22,Bronze);
    }
    for (double Level : {1.87,78.13})
    {
        const FVector Cross(-24.51,0.,Level);
        Out.Rail(Cross-Y*22.51,Cross+Y*22.51,.93,3.74,Gunmetal);
    }
    // Engraved scale every 5 cm, with major marks every 20 cm.
    for (int I=1;I<16;++I)
    {
        const FVector Tick(-24.91,-23.58,I*5.);
        Out.Rail(Tick,Tick-Y*(I%4 ? 2.83 : 5.24),.17,I%4 ? .71 : 1.37,Cream);
    }

    // The drain is centred at the floor. Leave its upper semicircle open
    // through the sill, with a formed brass shoulder around the bore.
    const FVector Outlet=Y*Side;
    const FVector Sill=Outlet*29.5;
    for (double S : {-1.,1.})
    {
        const FVector Foot=Sill+X*(S*15.5);
        Out.Rail(Foot,Foot+Z*6.,.86,19.,Gunmetal,Y);
    }
    FVector U=X;
    for (int I=1;I<=Sides/2;++I)
    {
        const double Angle=I*(2.*UE_DOUBLE_PI/Sides);
        const auto V=X*FMath::Cos(Angle)+Z*FMath::Sin(Angle);
        auto Edge=[](FVector D){return D*(6./FMath::Max(FMath::Abs(D.X),D.Z));};
        const auto Face=Outlet*29.96;
        Out.Quad(Face+U*5.,Face+V*5.,Face+Edge(V),Face+Edge(U),Outlet,Bronze);
        U=V;
    }
    FTube Spout{Out,Outlet};
    Spout.Band(29.91,4.,29.91,5.,Bronze);
    Spout.Band(29.91,5.,34.,5.,Millwright::Copper);
    Spout.Band(40.,4.,29.91,4.,Lining);
    Spout.Socket(40.);
}
}

// Geometry is local. The station rotates in-line fittings about X.
// Reservoirs remain upright, so only their drain changes sides.
inline void DrawFitting(Millwright::FJoinery& Out,const Piece& P)
{
    if (P.Type==Kind::TankA || P.Type==Kind::TankB) return PipeArt::Tank(Out,P);
    if (P.Type==Kind::Elbow) return PipeArt::Elbow(Out);
    const double Half=P.Type==Kind::Pipe ? .5*P.Length : 20.;
    if (!(Half>6.)) return;
    const PipeArt::FTube Body{Out,PipeArt::Y};
    Body.Socket(Half);
    PipeArt::FTube{Out,-PipeArt::Y}.Socket(Half);
    Body.Band(Half,4.,-Half,4.,PipeArt::Lining);
    Body.Band(6.-Half,5.,Half-6.,5.,P.Type==Kind::Pipe ? Millwright::Copper : Millwright::Bronze);
    if (P.Type==Kind::Valve) PipeArt::Gate(Out,P.Opening);
    if (P.Type==Kind::Check) PipeArt::Check(Out);
}

// Centreline coordinates in the rig's YZ plane. Entry is the upstream
// port. For a tank, 0 enters via its port and 1 leaves via that port.
inline Point FlowPoint(const Piece& P,int Entry,double Fraction)
{
    const double T=FMath::Clamp(Fraction,0.,1.);
    const double F=Entry==1 ? 1.-T : T;
    auto Between=[](Point A,Point B,double U) -> Point
    {
        return {A.Y+(B.Y-A.Y)*U,A.Z+(B.Z-A.Z)*U};
    };
    const Point A=P.Port(0);
    if (P.Type==Kind::TankA || P.Type==Kind::TankB) return Between(A,P.Pos,F);
    const Point B=P.Port(1);
    if (P.Type!=Kind::Elbow) return Between(A,B,F);
    return F<=.5 ? Between(A,P.Pos,F*2.) : Between(P.Pos,B,F*2.-1.);
}
}
