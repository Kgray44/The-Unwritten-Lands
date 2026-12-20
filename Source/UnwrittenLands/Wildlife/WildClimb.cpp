#include "WildClimb.h"
#include "WildBrush.h"
#include "WildLimbs.h"

namespace Wilds
{
FVector GripToe(const FWildClimb& Leg,Bark::Hold Contact,double Facing,int I)
{
    const double X=I>=2?-5.1:8.2,Y=I%2?3.38:-3.38;
    const double Ca=FMath::Cos(Facing),Sa=FMath::Sin(Facing);
    const double Arc=Leg.Tree.TransformVector(FVector(-FMath::Sin(Contact.Angle),FMath::Cos(Contact.Angle),0.)).Size();
    return BarkAt(Leg,{Contact.Angle+(X*Sa-Y*Ca)/(16.*Arc),
                       Contact.Height+(X*Ca+Y*Sa)/Leg.Tree.GetScale3D().Z});
}

void ExcursionPose(Pose& A,const FWildExcursion& Run,double T,double Alert,double Active)
{
    if (Run.From.Paws.Num()!=4 || Run.To.Paws.Num()!=4) {A.Valid=false;return;}
    const auto Arc=Excursion::At(T-Run.Start,Run.Duration,Run.Height);
    A.Position=FMath::Lerp(Run.From.Body,Run.To.Body,Arc.Travel)+FVector(0.,0.,Arc.Lift);
    A.Facing=FQuat::Slerp(Run.From.Facing,Run.To.Facing,Arc.Travel).GetNormalized().Rotator();
    A.Beat=2.*UE_DOUBLE_PI*Arc.Travel;
    A.Effort=Arc.Effort;
    A.Listen=Alert;
    A.Head=Active*(1.-Alert)*(1.-Arc.Effort)*Ramp(.04,.28,T-Run.Start-Run.Duration)*
        Ramp(-.3,.6,FMath::Sin(6.3*T));
    A.Look*=1.-Arc.Effort;
}

FVector SquirrelPoint(const FWildSite& Site,double Time)
{
    Pose A;
    ClimbPose(A,Site,Time,0.,1.);
    return A.Valid?A.Position:Site.Origin;
}

void ClimberPaws(FVector (&Feet)[4],const Pose& A,const FWildSite& Site,double T)
{
    const auto& Leg=Site.Climb[0];
    const auto* Run=Site.Excursion.Num() && Site.Excursion[0].Phase!=Excursion::Descend ?
        &Site.Excursion[0] : nullptr;
    const auto C=ClimbAt(Leg,T);
    const auto BodyRotation=A.Facing.Quaternion();
    const double Stride=FMath::Sin(A.Beat)*A.Effort;
    // Each paw takes a turn gripping a fixed point. Sample the two bark
    // triangles at its own shoulder/hip offset, accounting for tree scale.
    const auto Start=Grip(Leg.From),End=Grip(Leg.To);
    const double Steps=Bark::Steps(Leg.TravelCm);
    for (int I=0;I<4;++I)
    {
        const bool Hind=I>=2;
        FVector Toe;
        if (Run)
        {
            // Transform measured contacts into each endpoint frame before
            // tucking the airborne paws. A held endpoint never slides.
            const auto Arc=Excursion::At(T-Run->Start,Run->Duration,Run->Height);
            const auto Local=[I](const FWildFoothold& P){return P.Facing.UnrotateVector(P.Paws[I]-P.Body);};
            Toe=FMath::Lerp(Local(Run->From),Local(Run->To),Arc.Travel);
            Toe.X+=Arc.Effort*((Hind?1.5:-1.)-1.8*Stride);
            Toe.Z+=Arc.Effort*(2.35+(Hind?-1.:1.)*Stride);
        }
        else
        {
            const double Half=(I==0 || I==3)?.5:0.;
            const bool Pivot=C.Turn<1. && Leg.TravelCm>.01f;
            const double Cycle=(Pivot?C.Turn*3.:C.Step)+Half;
            const double Whole=FMath::FloorToDouble(Cycle);
            const double Phase=Cycle-Whole;
            const auto Contact=Bark::Between(Start,End,Bark::FootTime(C.Step,Steps,Half>.0));
            const double PawFacing=Leg.Facing+Bark::FootTime(3.*C.Turn,3.,Half>0.)*
                std::remainder(double(Leg.Heading)-Leg.Facing,Bark::Circle);
            Toe=BodyRotation.UnrotateVector(GripToe(Leg,Contact,PawFacing,I)-A.Position);
            Toe.Z+=.55+1.45*(Pivot?1.:C.Effort)*Ramp(.2,.5,Phase)*(1.-Ramp(.5,.8,Phase));
        }
        Feet[I]=Toe;
    }
}

void DrawClimber(Skin& Shape,const Pose& A,const FWildSite& Site,double T)
{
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
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Static for the lifetime of cached procedural sections.
    static const bool BrushTrial=FParse::Param(FCommandLine::Get(),TEXT("WildBrushTail"));
    if (BrushTrial) Brush::Coat(Shape,A,T);
    else
#endif
    {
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
    }

    FVector Feet[4];
    ClimberPaws(Feet,A,Site,T);
    for (int I=0;I<4;++I)
    {
        const double Side=I%2?1.:-1.;
        const bool Hind=I>=2;
        const auto Toe=Feet[I];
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
