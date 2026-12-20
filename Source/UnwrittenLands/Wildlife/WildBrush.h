#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WildShapes.h"

namespace Wilds::Brush
{
// Pine squirrel, body cm. +X to nose, +Z away from trunk. A single rig
// follows the delivered pose, including head-first descent and both endpoints
// of the ground run. No integration step or dependence on prior visibility.
inline constexpr int Bones=12,Sides=12;
inline constexpr double Step=1.30;
struct Frame
{
    FVector Center,Right,Across;
};
struct Profile
{
    double HalfWidth,HalfDepth;
};
inline constexpr Profile Fur[Bones+1]={
    {1.18,1.02},{1.44,1.17},{1.89,1.37},{2.35,1.54},{2.76,1.72},
    {3.06,1.85},{3.23,1.94},{3.28,1.96},{3.17,1.87},{2.97,1.65},
    {2.51,1.32},{1.80,.93},{.79,.46}
};

inline void Bend(Frame (&Rig)[Bones+1],const Pose& A,double Time)
{
    Rig[0].Center=FVector(-10.8,0.,1.9);
    const double Drive=FMath::Clamp(A.Effort,0.,1.);
    const double Rest=(1.-Drive)*FMath::Clamp(A.Rest,0.,1.);
    const double Swing=FMath::Sin(A.Beat)*Drive;
    for (int I=1;I<=Bones;++I)
    {
        const double U=(I-.5)/Bones;
        // A running animal trails its tail. Distal joints follow the root
        // with a phase delay. Keep first and last contacts repeatable.
        const double Pitch=.29-.23*Drive+(.06*Rest)+U*(2.50+.32*Rest-1.76*Drive)
            +.09*Swing+.10*U*Drive*FMath::Sin(A.Beat-2.1*U);
        const double Lateral=.16*FMath::Clamp(A.Look,-1.,1.)*U+.085*U*FMath::Sin(3.5*Time-2.62*U)
            -.115*Swing;
        double S,C;
        FMath::SinCos(&S,&C,Pitch);
        const double Planar=FMath::Sqrt(1.-Lateral*Lateral);
        Rig[I].Center=Rig[I-1].Center+Step*FVector(-C*Planar,Lateral,S*Planar);
    }
    for (int I=0;I<=Bones;++I)
    {
        const FVector Along=(Rig[FMath::Min(Bones,I+1)].Center-
                             Rig[FMath::Max(0,I-1)].Center).GetSafeNormal();
        Rig[I].Across=(Along^FVector::RightVector).GetSafeNormal();
        Rig[I].Right=Rig[I].Across^Along;
    }
}

inline void Coat(Skin& Shape,const Pose& A,double Time)
{
    Frame Rig[Bones+1];
    Bend(Rig,A,Time);
    const FColor Rust=Pigment(0xa6532a),Dark=Pigment(0x4a251d),Silver=Pigment(0xdcb994);
    const FColor Hazel=Pigment(0x79402b),Ginger=Pigment(0xb16d3c);
    // Longitudinal dark stripe, ochre guard hairs and a pale outer rim.
    // Keep the same section and indices for every draw and pose.
    static constexpr double Circle[Sides]={1.,.8660254037844386,.5,0.,-.5,-.8660254037844386,
        -1.,-.8660254037844386,-.5,0.,.5,.8660254037844386};
    FVector Surface[Bones+1][Sides];
    for (int I=0;I<=Bones;++I)
        for (int J=0;J<Sides;++J)
            Surface[I][J]=Rig[I].Center+Rig[I].Right*(Fur[I].HalfWidth*Circle[J])
                +Rig[I].Across*(Fur[I].HalfDepth*Circle[(J+9)%Sides]);
    const auto Point=[&](int I,int J) -> const FVector& { return Surface[I][J]; };
    const int Start=Shape.P.Num();
    for (int I=0;I<=Bones;++I)
    {
        for (int J=0;J<Sides;++J)
        {
            const int K=Start+I*Sides+J,L=Start+I*Sides+(J+1)%Sides;
            const FVector Along=Point(FMath::Min(Bones,I+1),J)-Point(FMath::Max(0,I-1),J);
            const FVector Around=Point(I,(J+1)%Sides)-Point(I,(J+Sides-1)%Sides);
            const auto Normal=(Around^Along).GetSafeNormal();
            const int Band=J%6;
            const FColor Color=I==Bones?Silver:I<2?Rust:Band==0?Ginger:
                (Band==1 || Band==5)?Dark:Band==3?Rust:Hazel;
            Shape.Vertex(Point(I,J),Normal,Color);
            if (I) Shape.Quad(K-Sides,K,L,L-Sides);
        }
    }
    const int Cap=Shape.P.Num();
    Shape.Vertex(Rig[0].Center,(Rig[0].Center-Rig[1].Center).GetSafeNormal(),Rust);
    Shape.Vertex(Rig[Bones].Center,(Rig[Bones].Center-Rig[Bones-1].Center).GetSafeNormal(),Silver);
    if (Shape.First)
    {
        for (int J=0;J<Sides;++J)
        {
            const int K=Start+J,L=Start+(J+1)%Sides;
            Shape.Tri.Append({Cap,K,L,Cap+1,L+Bones*Sides,K+Bones*Sides});
        }
    }
    // Overlap the skin by a fraction of a centimetre. Coarse tapered locks
    // follow the section surface, with varying reach independent of time.
    for (int I=2;I<Bones;++I)
    {
        for (int J=I%2;J<Sides;J+=2)
        {
            const FVector Root=Point(I,J);
            const FVector Radial=(Root-Rig[I].Center).GetSafeNormal();
            const FVector Width=(Point(I,(J+1)%Sides)-Point(I,(J+Sides-1)%Sides)).GetSafeNormal();
            const FVector End=Point(I+1,J);
            const double Length=.38+.075*((I*7+J*3)%5);
            const FVector Tip=End+Length*(End-Rig[I+1].Center).GetSafeNormal()
                +(I+1==Bones?.82:.22)*(Rig[I+1].Center-Rig[I].Center);
            const FVector Base=Root-.12*Radial;
            const FVector Normal=(Width^(Tip-Base)).GetSafeNormal();
            const FColor Under=J%3?Hazel:Rust;
            const int K=Shape.P.Num();
            Shape.Vertex(Base-.46*Width,Normal,Under);
            Shape.Vertex(Tip,Normal,J%6==0 || I>9?Silver:Ginger);
            Shape.Vertex(Base+.46*Width,Normal,Under);
            if (Shape.First) Shape.Tri.Append({K,K+1,K+2});
        }
    }
}
}
#endif
