#include "WildClimb.h"
#include "WildLimbs.h"

namespace Wilds
{
void DrawClimber(Skin& Shape,const Pose& A,const FWildClimb& Leg,double T)
{
    const auto C=ClimbAt(Leg,T);
    const auto BodyRotation=A.Facing.Quaternion();
    const FColor Rust=Pigment(0x9e4922),Chestnut=Pigment(0x6b311d),Honey=Pigment(0xc4793d);
    const FColor Bib=Pigment(0xedd8b7),Eye=Pigment(0x231713),Gold=Pigment(0xd79b62);
    const double Breath=.18*FMath::Sin(5.1*T);
    const double Stride=FMath::Sin(A.Beat)*A.Effort;
    const auto Segment=[&](FVector P,FVector Q,double Radius,FColor Color)
    {
        const auto Axis=(Q-P).Rotation();
        Shape.Oval((P+Q)*.5,{.5*(P-Q).Size()+.38*Radius,Radius,Radius},Color,Color,
                   Axis.Pitch,6,Axis.Yaw);
    };
    // Arched lower back, creamy throat and small, independently turning
    // muzzle. Dimensions and step targets are in body centimetres.
    Shape.Oval({-3.4,0.,.1},{9.7,4.55,4.96},Rust,Bib,-4.+6.*Stride,10);
    Shape.Oval({4.5,0.,.25+Breath},{7.4,3.91,4.1},Rust,Bib,11.+7.*A.Listen,10);
    const double Look=31.*A.Look;
    const double Tilt=13.*A.Listen-28.*A.Head-6.*A.Rest;
    const auto Face=FRotator(Tilt,Look,0.).Quaternion();
    const FVector Head(10.7-.7*A.Head,1.6*A.Look,2.7-1.12*A.Head+1.03*A.Listen+Breath);
    const auto At=[&](FVector P){return Head+Face.RotateVector(P);};
    Shape.Oval(Head,{4.4,3.87,3.93},Rust,Honey,Tilt,10,Look);
    Shape.Oval(At({3.11,0.,-.85}),{2.76,2.52,1.98},Honey,Bib,Tilt,8,Look);
    Shape.Oval(At({5.77,0.,-.65}),{.54,.78,.51},Eye,Eye);
    for (double S:{-1.,1.})
    {
        Shape.Oval(At({1.95,S*3.12,.62}),{1.35,.74,1.34},Bib,Honey,Tilt,8,Look);
        Shape.Oval(At({2.12,S*3.49,.7}),{.98,.72,.99},Eye,Eye,Tilt,8,Look);
        Shape.Oval(At({2.51,S*4.04,.98}),{.18,.13,.16},Bib,Bib,0.,4);
        const double Ear=63.+10.*A.Listen+6.*A.Look*S;
        Shape.Oval(At({-1.96,S*2.13,3.5}),{2.57,1.29,.75},Chestnut,Rust,-Ear,8,Look);
        Shape.Oval(At({-1.49,S*2.16,3.72}),{1.58,.86,.36},Honey,Honey,-Ear,6,Look);
        Shape.Blade(At({-2.1,S*2.24,4.5}),At({-3.91,S*2.4,7.69}),{.6,0.,0.},Rust,Chestnut);
        for (int I=0;I<3;++I)
            Shape.Blade(At({4.,S*1.8,-.8}),At({4.8-I,S*(5.4+.47*I),-.3-.54*I}),
                        {0.,0.,.037},Bib,Chestnut);
    }
    // Dense curved tail with a white fringe. Sweep it back during
    // a scramble, curl it over the back when resting on the trunk.
    FVector Prior(-10.8,0.,1.9);
    for (int I=1;I<=12;++I)
    {
        const double U=I/12.;
        const double Curve=FMath::Sin(U*UE_DOUBLE_PI);
        const double Trail=A.Effort*(4.+Stride);
        const FVector Next(-10.8-11.6*Curve+U*(6.4-Trail*2.65),
            U*(2.8*A.Look+1.66*FMath::Sin(3.5*T+2.62*U)+1.52*Stride),
            1.9+U*(17.6+3.*A.Rest-Trail)-3.1*FMath::Sin(U*2.*UE_DOUBLE_PI));
        const double Width=1.58+2.64*Curve-1.11*U*U*U;
        Segment(Prior,Next,Width,I<4?Rust:I<10?Chestnut:Honey);
        for (double S:{-1.,1.})
        {
            const auto Fringe=Next+FVector(0.,S*Width,.15);
            Shape.Blade(Prior,Fringe+.76*(Next-Prior),{.45,0.,.37},Honey,I<9?Gold:Bib);
        }
        Prior=Next;
    }

    // Each paw takes a turn gripping a fixed point. Sample the two bark
    // triangles at its own shoulder/hip offset, accounting for tree scale.
    const auto Start=Grip(Leg.From),End=Grip(Leg.To);
    const double Steps=Bark::Steps(Leg.TravelCm);
    const double Size=Leg.Tree.GetScale3D().Z;
    for (int I=0;I<4;++I)
    {
        const double Side=I%2?1.:-1.;
        const bool Hind=I>=2;
        const double Half=(I==0 || I==3)?.5:0.;
        const bool Pivot=C.Turn<1. && Leg.TravelCm>.01f;
        const double Cycle=(Pivot?C.Turn*3.:C.Step)+Half;
        const double Whole=FMath::FloorToDouble(Cycle);
        const double Phase=Cycle-Whole;
        const auto Contact=Bark::Between(Start,End,Bark::FootTime(C.Step,Steps,Half>.0));
        const double FootX=Hind?-5.1:8.2;
        const double FootY=Side*3.38;
        const double PawFacing=Leg.Facing+Bark::FootTime(3.*C.Turn,3.,Half>0.)*
            std::remainder(double(Leg.Heading)-Leg.Facing,Bark::Circle);
        const double Ca=FMath::Cos(PawFacing),Sa=FMath::Sin(PawFacing);
        const double Arc=Leg.Tree.TransformVector(FVector(-FMath::Sin(Contact.Angle),FMath::Cos(Contact.Angle),0.)).Size();
        const auto ToeWorld=BarkAt(Leg,{Contact.Angle+(FootX*Sa-FootY*Ca)/(16.*Arc),
                                            Contact.Height+(FootX*Ca+FootY*Sa)/Size});
        FVector Toe=BodyRotation.UnrotateVector(ToeWorld-A.Position);
        Toe.Z+=.55+1.45*(Pivot?1.:C.Effort)*Ramp(.2,.5,Phase)*(1.-Ramp(.5,.8,Phase));
        const FVector Socket(Hind?-7.1:6.1,Side*(Hind?3.:2.67),.16);
        const auto Proportions=Bones(Squirrel,Hind);
        Articulation Joint;
        const bool Solved=Plant(Squirrel,Hind,{Socket.X*.01,Socket.Z*.01},
            {Toe.X*.01,Toe.Z*.01},Proportions.RestAngle,Joint);
        const FVector Knee=Solved?FVector(Joint.Middle.X*100.,Side*3.25,Joint.Middle.Z*100.):
            .5*(Socket+Toe)+FVector(Hind?1.65:-1.65,0.,1.);
        const FVector Ankle=Solved?FVector(Joint.Ankle.X*100.,Toe.Y,Joint.Ankle.Z*100.):
            Toe+FVector(-1.3,0.,1.18);
        Segment(Socket,Knee,Hind?2.44:1.45,Rust);
        Segment(Knee,Ankle,Hind?1.63:1.04,Chestnut);
        Segment(Ankle,Toe,.78,Honey);
        Shape.Oval(Toe,{1.43,.78,.61},Honey,Chestnut,0.,6);
        for (int Claw=-1;Claw<=1;++Claw)
            Shape.Blade(Toe+FVector(.6,.34*Claw,.12),Toe+FVector(1.94,.46*Claw,-.61),
                       {0.,.16,0.},Honey,Eye);
    }
}
}
