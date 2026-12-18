#pragma once

#include "Millwright.h"
#include "Tackle.h"

namespace Ingenuity::Rigging
{
namespace TackleArt
{
using namespace Millwright;

// The operator looks along +X. Keep both cheeks clear of the 14 mm
// rope, which runs at radius 10 on the X=0 pitch circle.
struct FHoist
{
    FJoinery& Out;
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
    static constexpr double Circle=2.*UE_DOUBLE_PI;

    FVector Radial(double Angle) const
    {
        return Y*FMath::Cos(Angle)+Z*FMath::Sin(Angle);
    }

    // Turn a strip of the axial section. Its winding also handles the
    // inside of the rims, where the profile returns toward the operator.
    void Skin(double AxialA,double RadiusA,double AxialB,double RadiusB,FLinearColor Metal)
    {
        FVector U=Y;
        for (int I=1;I<=32;++I)
        {
            const auto V=Radial(I*Circle/32.);
            const auto Normal=X*(2.*(RadiusA-RadiusB))+(U+V)*(AxialB-AxialA);
            Out.Quad(X*AxialA+U*RadiusA,X*AxialA+V*RadiusA,
                X*AxialB+V*RadiusB,X*AxialB+U*RadiusB,Normal,Metal);
            U=V;
        }
    }

    // Solid axial pins, turned grips and hex heads. Use pairs of sectors
    // on the flat ends so a centre vertex never repeats in one quad.
    void Pin(FVector Centre,double Radius,double Length,FLinearColor Metal,int Sides=6)
    {
        const auto Half=X*(Length*.5);
        for (int I=0;I<Sides;I+=2)
        {
            const auto A=Radial(I*Circle/Sides)*Radius;
            const auto B=Radial((I+1)*Circle/Sides)*Radius;
            const auto C=Radial((I+2)*Circle/Sides)*Radius;
            Out.Quad(Centre+A-Half,Centre+B-Half,Centre+B+Half,Centre+A+Half,A+B,Metal);
            Out.Quad(Centre+B-Half,Centre+C-Half,Centre+C+Half,Centre+B+Half,B+C,Metal);
            for (double Sign : {-1.,1.})
            {
                const auto End=Centre+Half*Sign;
                Out.Quad(End,End+A,End+B,End+C,X*Sign,Metal);
            }
        }
    }

    void Wheel(Kind Type)
    {
        const bool Winch=Type==Kind::Drum;
        const auto Finish=Winch ? Millwright::Copper : Type==Kind::Block ? Bronze : Gunmetal;
        const double Face=Winch ? 4.1 : 2.15;
        const double Lip=Winch ? 12.35 : 11.25;
        const double Inside=Winch ? 6.57 : 7.38;
        const double Throat=Winch ? 2.61 : .73;
        Skin(-Face,Inside,-Face,Lip-.43,Finish);
        Skin(-Face,Lip-.43,.41-Face,Lip,Bronze);
        Skin(.41-Face,Lip,-Throat-.43,Lip,Finish);
        Skin(-Throat-.43,Lip,-Throat,9.30,Gunmetal);
        Skin(-Throat,9.30,Throat,9.30,Gunmetal);
        Skin(Throat,9.30,Throat+.43,Lip,Gunmetal);
        Skin(Throat+.43,Lip,Face-.41,Lip,Finish);
        Skin(Face-.41,Lip,Face,Lip-.43,Bronze);
        Skin(Face,Lip-.43,Face,Inside,Finish);
        Skin(Face,Inside,-Face,Inside,Gunmetal);
        Out.Rim(-X*Face,Inside+.35,Inside+.93,.39,Bronze,32);
        Out.Rim(FVector::ZeroVector,1.24,2.76,Face*2.+1.11,Gunmetal,20);
        Out.Rim(-X*(Face+.48),1.24,2.31,.68,Bronze,20);
        const int Spokes=Winch ? 6 : 5;
        for (int I=0;I<Spokes;++I)
        {
            const auto Direction=Radial(I*Circle/Spokes);
            Out.Rail(Direction*2.34,Direction*(Inside+.29),Face*1.54,Winch ? 3.47 : 1.92,
                Winch ? Heart : Enamel);
            const auto Strip=-X*(Face*.77);
            Out.Rail(Strip+Direction*2.75,Strip+Direction*(Inside-.19),.27,.77,I ? Bronze : Cream);
            // The one enamel fastener marks an actual wheel revolution.
            Pin(Direction*(Lip-1.79)-X*(Face+.15),.81,.52,I ? Gunmetal : Vermilion,8);
        }
        if (!Winch) return;

        // Counterweighted crank and a timber hand grip with brass ferrules.
        Pin(-X*5.42,2.48,1.77,Bronze,16);
        const FVector Arm=-X*7.06;
        Out.Rail(Arm-Y*7.31,Arm+Y*12.43,1.92,3.23,Enamel);
        Out.Rail(Arm-X*.97+Y*2.1,Arm-X*.97+Y*11.98,.27,1.08,Vermilion);
        Pin(Arm-Y*6.45,2.43,2.61,Gunmetal,12);
        Pin(Arm-Y*6.45-X*1.4,1.13,.51,Bronze);
        Pin(Arm-X*1.06,1.62,1.11,Bronze);
        const auto Handle=Arm+Y*12.38;
        Pin(Handle-X*5.45,1.04,11.45,Bronze,12);
        Out.Rim(Handle-X*6.31,1.,1.85,7.64,Oak,16);
        for (double Offset : {2.56,9.97})
            Out.Rim(Handle-X*Offset,1.,1.98,.81,Bronze,16);
        Pin(Handle-X*11.16,1.31,.64,Cream,10);
    }

    void FixedBearing(bool Winch)
    {
        // The base flange seats at X=40. The spindle ends below the
        // crank socket, or in an exposed captive nut on a guide wheel.
        const double Radius=Winch ? 13.58 : 10.71;
        Out.Rim(X*39.,1.03,Radius,2.,Enamel,24);
        Out.Rim(X*37.96,Radius-.96,Radius-.23,.48,Bronze,24);
        for (int I=0;I<4;++I)
        {
            const auto Ray=Radial((I+.5)*Circle/4.);
            Pin(X*37.61+Ray*(Radius-2.19),.93,1.16,Bronze);
            Out.Rail(X*37.96+Ray*(Radius-3.88),X*25.+Ray*2.47,1.28,2.04,Gunmetal,X^Ray);
        }
        Pin(X*22.,3.11,32.31,Gunmetal,16);
        Out.Rim(X*6.27,1.19,4.29,1.66,Bronze,20);
        Out.Rim(X*31.07,3.,3.64,1.43,Millwright::Copper,16);
        Pin(X*.82,1.19,10.92,Gunmetal,16);
        if (!Winch)
        {
            Out.Rim(-X*3.37,1.13,2.46,.68,Enamel,16);
            Pin(-X*4.22,1.79,1.29,Bronze);
        }
    }

    void MovingBlock()
    {
        // Both cheeks ride with the load. Only the sheave spins.
        Pin(FVector::ZeroVector,1.19,10.37,Gunmetal,16);
        for (double Side : {-1.,1.})
        {
            const auto Seat=X*(Side*4.01);
            Out.Rail(Seat+Z*1.97,Seat-Z*8.49,1.65,3.25,Enamel);
            Pin(Seat,2.78,1.57,Gunmetal,16);
            Pin(Seat+X*(Side*.94),1.57,1.03,Bronze);
            Out.Rail(Seat+X*(Side*.84)-Z*2.59,Seat+X*(Side*.84)-Z*7.65,.32,.74,Bronze);
        }
        // Hook throat at Z=-10. Its return and keeper sit in front of
        // the moving rim, outside the path of the supporting bight.
        const FVector Centre(-5.,0.,-10.);
        const auto Neck=Centre+Z*1.39;
        Pin(Neck+X*.58,1.22,1.98,Bronze,12);
        auto A=Neck;
        for (int I=1;I<=10;++I)
        {
            const auto B=Centre+Radial(Circle*(.25+I*.08125))*1.39;
            Out.Rail(A,B,1.25,1.04,Bronze);
            A=B;
        }
        Out.Rail(A,Neck,.71,.43,Vermilion);
    }

    void Anchor()
    {
        // A suspended eye with an open centre at the rope's fixed end.
        const auto Neck=Z*3.27;
        Out.Rim(X*39.,2.16,4.97,2.,Gunmetal,16);
        Pin(X*20.60+Neck,1.11,36.33,Gunmetal,12);
        Pin(X*3.37+Neck,1.44,2.32,Bronze,12);
        Out.Rim(X*1.72,2.51,4.36,1.97,Bronze,20);
        Out.Rim(X*.78,2.79,3.27,.37,Millwright::Copper,20);
        Out.Rail(X*1.57-Y*3.29,X*1.57+Y*3.29,1.21,1.31,Gunmetal);
        Pin(X*.95,1.08,1.9,Bronze,12);
    }

    void Cargo(bool Two)
    {
        // Six sawn boards between two iron bands. The eye is part of
        // the crate and its centre stays 20 cm above the load centre.
        for (int I=0;I<6;++I)
        {
            const auto Board=Z*((I+.5)*(32./6.)-16.);
            Out.Rail(Board-Y*11.91,Board+Y*11.91,13.92,5.27,Grain(Oak,I));
        }
        for (double Side : {-1.,1.})
        {
            const auto Belt=Y*(Side*8.69);
            for (double Face : {-1.,1.})
            {
                const auto Upright=Belt+X*(Face*7.29);
                Out.Rail(Upright-Z*16.,Upright+Z*16.,1.16,2.33,Gunmetal);
                for (double Level : {-13.7,0.,13.7})
                    Pin(Upright+Z*Level+X*(Face*.64),.70,.42,Bronze);
                const auto End=Belt+Z*(Face*15.65);
                Out.Rail(End-X*7.27,End+X*7.27,2.28,.70,Gunmetal,Y);
            }
            Out.Rail(Belt-X*6.77+Z*15.64,-X*6.77+Z*17.96,1.18,1.52,Bronze);
        }
        const auto Brace=-X*7.37;
        Out.Rail(Brace-Y*7.26-Z*13.53,Brace+Y*7.26+Z*13.53,1.08,2.75,Heart);
        const FVector Eye(-6.77,0.,20.);
        Out.Rim(Eye,2.49,4.10,1.51,Bronze,20);
        Out.Rail(Eye-Y*2.98,Eye+Y*2.98,1.11,1.31,Gunmetal);
        // In a two-fall purchase the pin seats in the moving hook,
        // leaving the groove behind it free for the return strand.
        const double Reach=Two ? 3.77 : 6.77;
        Pin(Eye+X*(Reach*.5),.83,Reach,Bronze,12);
        Pin(Eye-X*.75,1.12,.62,Millwright::Copper);
    }
};
}

inline void Hardware(Millwright::FJoinery& Out,Kind Type,bool Moving,bool Two=false)
{
    TackleArt::FHoist Model{Out};
    if (Moving)
    {
        if (Type==Kind::Drum || Type==Kind::Guide || Type==Kind::Block) Model.Wheel(Type);
        return;
    }
    switch (Type)
    {
    case Kind::Drum:   Model.FixedBearing(true); break;
    case Kind::Guide:  Model.FixedBearing(false); break;
    case Kind::Block:  Model.MovingBlock(); break;
    case Kind::Load:   Model.Cargo(Two); break;
    case Kind::Anchor: Model.Anchor(); break;
    }
}
}
