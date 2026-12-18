#include "WildShapes.h"

namespace Wilds
{
void Skin::Oval(FVector O,FVector R,FColor Top,FColor Belly,double Tilt,int Sides,
                double Yaw,double Sweep)
{
    struct FSectionAngles
    {
        FVector2D Ring[13][12]{};
        FVector2D Arc[7]{};
        FSectionAngles()
        {
            for (int NumberSides=3;NumberSides<=12;++NumberSides)
                for (int K=0;K<NumberSides;++K)
                {
                    const double A=K*2.*UE_DOUBLE_PI/NumberSides;
                    Ring[NumberSides][K]={FMath::Cos(A),FMath::Sin(A)};
                }
            for (int K=0;K<=6;++K)
            {
                const double T=(K-3)*UE_DOUBLE_PI/6.;
                Arc[K]={FMath::Sin(T),FMath::Cos(T)};
            }
        }
    };
    static const FSectionAngles Angles;
    check(Sides>=3 && Sides<=12);
    const FQuat Axis=FRotator(Tilt,Yaw,0.).Quaternion();
    for (int I=0;I<=6;++I)
    {
        const double X=Angles.Arc[I].X,H=Angles.Arc[I].Y;
        const int Start=P.Num();
        for (int J=0;J<Sides;++J)
        {
            const double Y=H*Angles.Ring[Sides][J].X,Z=H*Angles.Ring[Sides][J].Y;
            const FVector Normal=FVector(X/R.X,Y/R.Y,Z/R.Z).GetSafeNormal();
            Vertex(O+Axis.RotateVector(FVector(X*R.X,Y*R.Y+Sweep*X*X,Z*R.Z)),
                   Axis.RotateVector(Normal),Z<-.12 ? Belly : Top);
            if (I && First)
            {
                const int K=Start+J,L=Start+(J+1)%Sides;
                Quad(K-Sides,K,L,L-Sides);
            }
        }
    }
}

void Skin::Blade(FVector Base,FVector Tip,FVector HalfWidth,FColor Root,FColor Edge)
{
    // Thin cambered vane, tapered outer end. Keep front normals above the vane.
    const FVector D=Tip-Base;
    FVector Up=(D^HalfWidth).GetSafeNormal();
    if (Up.Z<0.) { HalfWidth=-HalfWidth; Up=-Up; }
    for (int I=0;I<3;++I)
    {
        const double T=I*.5;
        const FVector M=Base+T*D+(I==1?.024:0.)*D.Size()*Up;
        const FVector W=(I==0?.69:I==1?1.:.24)*HalfWidth;
        const int K=P.Num();
        Vertex(M-W,Up,I==2?Edge:Root);
        Vertex(M+W,Up,I==2?Edge:Root);
        if (I) Quad(K-2,K,K+1,K-1);
    }
}

void Skin::Bird(bool Sea,const Pose& A)
{
    // Same skeletal landmarks in normalized gull centimetres. The thrush has
    // shorter rounder wings, ochre supercilium, breast band and a longer tail.
    const FColor Back=Pigment(Sea?0x8b9baa:0x43474a), Breast=Pigment(Sea?0xf1f0e8:0xe69544);
    const FColor Face=Sea?Breast:Back,Ink=Pigment(0x1a2127),Feet=Pigment(Sea?0xc58764:0x644839);
    const FColor Bill=Pigment(Sea?0xeaa939:0x433c33),White=Pigment(0xf8f7ef);
    const double Turn=A.Look*28., Lift=2.*A.Head;
    Oval({0,0,0},{16,5.3,6.3},Back,Breast,9.);
    Oval({10,0,4},{7,4.9,6},Face,Breast,38.);
    const FVector Skull(14.,.065*Turn,8.+Lift);
    const FQuat HeadAxis=FRotator(A.Head*9.,Turn,0.).Quaternion();
    Oval(Skull,{5.65,4.5,4.7},Face,Sea?Face:Breast,A.Head*9.,12,Turn);
    Oval(Skull+HeadAxis.RotateVector(FVector(7.,0.,-.6)),{Sea?5.3:3.9,1.23,1.18},Bill,Bill,-6.,6,Turn);
    for (int I=-3;I<=3;++I)
        Blade({-10.,I*.88,2.},{Sea?-26.:-29.,I*2.1,1.+A.Effort*1.7},
              {0,1.86,0},Back,Sea?White:Ink);
    for (double Side:{-1.,1.})
    {
        const FVector Eye=Skull+HeadAxis.RotateVector(FVector(2.1,3.89*Side,.7));
        Oval(Eye,{.87,.54,.87},Ink,Ink,0.,8,Turn);
        if (!Sea)
            Oval(Eye+HeadAxis.RotateVector({.22,Side*.46,.26}),{.19,.13,.19},White,White,0.,4,Turn);
        if (!Sea)
        {
            // Follow the head itself. A flat eyebrow slides off the skull
            // as the perched bird turns to look over its shoulder.
            for (int K=0;K<=8;++K)
            {
                const double U=K/8.,X=.66-1.39*U;
                const double Rise=FMath::Sin(UE_DOUBLE_PI*U);
                const int Pin=P.Num();
                for (double Edge:{-1.,1.})
                {
                    const double Z=.37+.11*Rise+.118*Rise*Edge;
                    const double Y=Side*FMath::Sqrt(1.-X*X-Z*Z);
                    const FVector BrowNormal=FVector(X/5.65,Y/4.5,Z/4.7).GetSafeNormal();
                    Vertex(Skull+HeadAxis.RotateVector({X*5.73,Y*4.58,Z*4.78}),
                        HeadAxis.RotateVector(BrowNormal),Breast);
                }
                if (K && Side<0.) Quad(Pin-2,Pin,Pin+1,Pin-1);
                if (K && Side>0.) Quad(Pin-1,Pin+1,Pin,Pin-2);
            }
            Blade({14.,0.,-1.2},{5.2,5.1*Side,2.},{1.8,0.,.39},Ink,Ink);
        }
        const double Fold=1.-A.Effort;
        if (!Sea)
        {
            const FColor Mantle=Pigment(0x53585c),Piping=Pigment(0xc89657);
            Oval({-3.,Side*4.25,1.65},{10.,1.61,.52+3.35*Fold},Mantle,Back,8.,10);
            for (int K=0;K<6;++K)
            {
                const double T=K/5.;
                const FVector Start(-.2-T*8.,Side*(5.8-.36*T),2.35+1.2*T);
                Blade(Start,Start+FVector(-3.7,Side*(.56-.95*T),-2.7*Fold-.41),
                    {.84,.13*Side,.16},K%2 ? Mantle : Back,K<4 ? Piping : Ink);
            }
        }
        const FVector Heel(-9.+11.*Fold,Side*2.6,-2.-9.*Fold);
        Blade({0,Side*2.2,-3},Heel,{.54,.24,0},Feet,Feet);
        Blade(Heel,Heel+FVector(3.,Side*.28,-.34),{0.,.7,0.},Feet,Feet);

        const double Angle=.09+FMath::Sin(A.Beat)*A.Head*.7;
        const double Bend=Angle-.15+.34*FMath::Sin(A.Beat-.93)*A.Head;
        const double Span=Sea?1.:.72;
        const FVector Shoulder(7.,Side*4.,2.8);
        const FVector Joint=FMath::Lerp(FVector(-3.,Side*5.8,3.),
            FVector(9.,Side*(4.+26.*Span*FMath::Cos(Angle)),3.+26.*Span*FMath::Sin(Angle)),A.Effort);
        const FVector Wrist=FMath::Lerp(FVector(-15.,Side*4.,2.),
            Joint+FVector(-7.,Side*18.*Span*FMath::Cos(Bend),18.*Span*FMath::Sin(Bend)),A.Effort);
        // Overlapping secondaries, coverts and splayed dark primaries.
        for (int I=0;I<9;++I)
        {
            const double U=I/8.;
            const FVector Root=FMath::Lerp(Shoulder,Joint,U);
            Blade(Root,Root+FVector(-9.-A.Effort*7.,Side*U*2.,-2.6),
                  {0.,Side*(1.35+A.Effort*1.95),.35},Back,Sea?White:Ink);
        }
        // A continuous leading edge and a shaded underside remain legible
        // against bright cloud when individual primaries are subpixel.
        const double Chord=Sea ? 8.6 : 5.8;
        Blade(Shoulder,Joint,{Chord,0.,.45},Back,Back);
        Blade(Joint,Wrist,{Chord,Side*3.,.2},Back,Sea?Back:Breast);
        if (Sea)
        {
            const FVector Keel(-1.,0.,-1.3);
            Blade(Shoulder+Keel,Joint+Keel,{8.2,0.,-.26},Breast,Breast);
            Blade(Joint+Keel,Wrist+Keel,{7.3,Side*2.7,.32},Breast,Back);
        }
        for (int I=0;I<8;++I)
        {
            const double U=I/7.;
            const FVector Root=FMath::Lerp(Joint,Wrist,U);
            const FVector Flight=Root+FVector(-17.+U*4.,Side*(1.+17.*U*Span*FMath::Cos(Bend)),
                                               -2.+17.*U*Span*FMath::Sin(Bend));
            const FVector End=FMath::Lerp(FVector(-14.-U*6.7,Side*(4.6-U*1.8),.74+U*1.4),Flight,A.Effort);
            Blade(Root,End,{1.6,Side*(.8+2.65*A.Effort),.15},I<5?Back:Ink,I<3 && Sea?White:Ink);
        }
    }
}

void Skin::Insect(bool Light,const Pose& A)
{
    const FColor Ink=Pigment(0x34241d);
    if (Light)
    {
        FColor Glow=Pigment(0xd9ff61);
        Glow.A=uint8(FMath::Clamp(A.Glow*255.,0.,255.));
        Oval({.3,0,0},{.67,.29,.29},Ink,Ink,0.,5);
        const double R=.23+.61*A.Glow;
        Oval({-.52,0,0},{R,R,R},Glow,Glow,0.,6);
        return;
    }
    Oval({0,0,0},{1.05,.135,.145},Ink,Ink,0.,5);
    const FColor CopperWing=Pigment(0xff9223),Spots=Pigment(0xffe4a2);
    const double Angle=.44+.92*FMath::Sin(A.Beat)*A.Effort+.58*A.Rest;
    for (double S:{-1.,1.})
    {
        const FVector Span(0.,S*FMath::Cos(Angle),FMath::Sin(Angle));
        const FVector X(1,0,0);
        for (int K=0;K<2;++K)
        {
            const FVector Tip=(K?2.02:2.68)*Span+(K?-1.23:1.55)*X;
            const FVector Width=K?.85*X+.36*Span : .92*X-.52*Span;
            Blade({},Tip,Width,Ink,Ink);
            Blade({0.,0.,.016},.87*Tip+FVector(0.,0.,.028),.84*Width,CopperWing,CopperWing);
            Blade(.5*Tip+FVector(0.,0.,.046),.67*Tip+FVector(0.,0.,.055),.125*Width,Ink,Ink);
            Blade(.85*Tip+FVector(0.,0.,.046),.93*Tip+FVector(0.,0.,.055),.11*Width,Spots,Spots);
        }
        Blade({.69,0.,0.},{1.62,S*.5,.54},{0.,.027,0.},Ink,Ink);
    }
}

void Skin::Fish(const Pose& A)
{
    const FColor Back=Pigment(0x496044),Belly=Pigment(0xced2b3),Fin=Pigment(0x86552e);
    const FColor Lateral=Pigment(0xc68c68),Spot=Pigment(0x242d21);
    const double Sweep=FMath::Sin(A.Beat)*A.Effort;
    const FVector Tail(-9.,Sweep*1.8,0.);
    const FVector Fork(-15.,4.*FMath::Sin(A.Beat-.82)*A.Effort,0.);
    Oval({1.,0.,0.},{10.9,2.23,3.03},Back,Belly,0.,10,0.,.36*Sweep);
    Oval({-7.,1.01*Sweep,0.},{4.7,1.02,1.5},Back,Belly,0.,6,-9.*Sweep);
    for (double S:{-1.,1.})
    {
        Blade(Tail,Fork+FVector(0.,0.,S*3.35),{0.,0.,1.67},Back,Fin);
        Blade({5.,1.8*S,-.86},{1.,S*4.65,-2.1},{1.1,0.,.67},Fin,Fin);
        Blade({6.,1.85*S,0.},{-7.,1.62*S+.15*Sweep,0.},{0.,0.,.56},Lateral,Lateral);
        Oval({8.9,1.36*S+.15*Sweep,.69},{.54,.32,.52},Spot,Spot,0.,5);
        for (int K=0;K<6;++K)
        {
            const double X=K*1.85-4.5;
            Oval({X,S*(1.92-.014*X*X)+.13*Sweep,1.17+(K%2)*.43},{.26,.21,.23},Spot,Spot,0.,4);
        }
    }
    Blade({0.,0.,2.4},{-3.,0.,5.3},{2.7,0.,0.},Back,Fin);
    Blade({-4.,0.,-1.7},{-7.,0.,-3.7},{1.51,0.,0.},Back,Fin);
}

void Skin::Hare(const Pose& A)
{
    const FColor Fur=Pigment(0x89664e),Ruff=Pigment(0xb99b79),Cream=Pigment(0xeadacc);
    const FColor Dark=Pigment(0x32271f),Ear=Pigment(0xbf8879);
    const double Stride=FMath::Sin(A.Beat)*A.Effort;
    const double Look=A.Look*27.;
    Oval({-3.,0.,0.},{14.,8.2,9.2},Fur,Ruff,-4.,10);
    Oval({-16.7,0.,1.5},{3.7,3.8,4.1},Ruff,Cream);
    Oval({6.,0.,1.2+1.5*A.Listen},{8.5,6.5,8.6},Fur,Cream,27.+10.*A.Listen);
    const FQuat Turn=FRotator(-36.*A.Head,Look,0.).Quaternion();
    const FVector Face(11.-1.1*A.Listen,A.Look*2.,8.5-8.*A.Head+3.3*A.Listen);
    Oval(Face,{7.2,5.7,6.5},Fur,Ruff,-25.*A.Head,10,Look);
    const FVector Nose=Face+Turn.RotateVector({6.,0.,-2.5});
    Oval(Nose,{3.2,3.1,2.87},Ruff,Cream);
    Oval(Nose+Turn.RotateVector({3.,0.,.9}),{.66,.92,.66},Dark,Dark);
    for (double S:{-1.,1.})
    {
        const FVector Eye=Face+Turn.RotateVector({3.6,S*4.65,1.4});
        Oval(Eye,{1.26,.8,1.38},Dark,Dark);
        Oval(Eye+FVector(.7,S*.56,.57),{.24,.21,.25},Cream,Cream,0.,4);
        const double Tilt=64.+16.*A.Listen-23.*A.Rest-28.*A.Effort+S*9.*A.Look;
        const FVector Tip=Face+Turn.RotateVector({-3.,S*2.3,4.})+
            FVector(-5.6*FMath::Cos(FMath::DegreesToRadians(Tilt)),S*1.38,5.6*FMath::Sin(FMath::DegreesToRadians(Tilt)));
        Oval(Tip,{6.35,1.77,1.07},Fur,Fur,-Tilt,8,Look);
        Oval(Tip+FVector(.79,0.,.15),{5.4,1.08,.58},Ear,Ear,-Tilt,6,Look);
        Oval({-7.,S*5.,-2.6},{7.,4.2,7.8},Fur,Ruff,-36.+Stride*18.);
        Oval({-4.-8.*Stride,S*5.,-10.+1.5*A.Effort},{7.,2.,1.65},Ruff,Cream,-17.*Stride);
        Oval({7.+Stride*3.,S*3.,-6.},{6.,1.9,1.83},Ruff,Ruff,79.-Stride*34.);
        Oval({9.+Stride*5.,S*3.,-10.7+1.7*A.Effort},{3.8,1.54,1.12},Ruff,Cream);
        for (int I=0;I<11;++I)
        {
            const double U=I/10.;
            Blade({4.-U*13.,S*(6.7+U*1.2),1.2+U*2.},
                  {.7-U*13.,S*(7.+U*1.12),-1.+U*2.},{.12,0.,.51},I%2?Fur:Ruff,Fur);
        }
    }
}
}
