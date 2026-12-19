#include "WildGlade.h"
#include "WildSenses.h"
#include "WildLimbs.h"

namespace Wilds
{
static bool GroundDeer(const AIsland& Land,FVector& P)
{
    double H;
    if (!Land.FloorAt(P,H)) return false;
    auto Q=Land.GetActorTransform().InverseTransformPosition(P);
    Q.Z=H;
    P.Z=Land.GetActorTransform().TransformPosition(Q).Z;
    return FMath::IsFinite(P.Z);
}

// Commit only complete corridors for all three animals. Dry contact
// comes from the same carved terrain and water query as the walker.
bool GladeFit(UWorld& World,const AIsland& Land,FVector Source,FVector& To,double Now,FVector Facing,SenseWork* Work)
{
    const double Distance=FVector::Dist2D(Source,To);
    const int CountSteps=FMath::Max(1,FMath::CeilToInt(Distance/47.));
    const auto Axis=Distance>.1?(To-Source).GetSafeNormal2D():Facing;
    const FVector Side(-Axis.Y,Axis.X,0.);
    FVector Last=Source;
    if (!GroundDeer(Land,Last)) return false;
    for (int I=0;I<=CountSteps;++I)
    {
        auto P=FMath::Lerp(Source,To,double(I)/CountSteps);
        if (!GroundDeer(Land,P) || FMath::Abs(P.Z-Last.Z)>13. || Land.WaterAt(P,Now).Valid) return false;
        for (const auto Offset:{Side*32.,Side*(-32.),Axis*94.,Axis*(-66.)})
        {
            if (I>0 && I<CountSteps && FMath::Abs(Offset|Axis)>45.) continue;
            FVector Edge=P+Offset;
            if (!GroundDeer(Land,Edge) || FMath::Abs(Edge.Z-P.Z)>.28*Offset.Size() ||
                Land.WaterAt(Edge,Now).Valid) return false;
        }
        const FVector Rise(0.,0.,87.);
        if (Work) ++Work->DeerSweeps;
        if (World.SweepTestByObjectType(Last+Rise-(I==0?Axis*45.:FVector::ZeroVector),
            P+Rise+(I==CountSteps?Axis*66.:FVector::ZeroVector),FQuat::Identity,
            FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeCapsule(36.f,69.f))) return false;
        Last=P;
    }
    To=Last;
    return true;
}
static Herd::Vector GladeXY(FVector P) {return {P.X*.01,P.Y*.01};}

struct FDeerStride
{
    double Beat,Effort,Bob;
};
static FDeerStride GaitAt(const FWildSite& S,int I,double Now)
{
    const auto& D=S.Herd[I];
    const double Age=DeerAge(S,I,Now);
    const double Length=FVector::Dist2D(D.From,D.To);
    const double Beat=Length*Herd::Fraction(Age,S.HerdDuration)/(DeerScale(I)*(S.bRunning?176.:72.));
    const double Effort=Length<1.?0.:Ramp(0.,.17*S.HerdDuration,Age)*(1.-Ramp(.83*S.HerdDuration,S.HerdDuration,Age));
    const double Bob=Effort*(S.bRunning?4.4:1.6)*FMath::Sin(Tau*Beat);
    return {Beat,Effort,Coast::Mix(D.Bob,Bob,Ramp(0.,.18,Now-S.GatherAt))};
}

bool GuideDeer(UWorld& World,const AIsland& Land,FWildSite& S,double Now,
               TConstArrayView<Walker> People,SenseWork& Work,bool Audit,bool Dense)
{
    if (S.Herd.Num()!=Herd::Size) return false;
    const bool Moving=Now<S.HerdStart+S.HerdDuration+Herd::Lag(2,S.bRunning);
    Herd::Family At{},Previous{};
    FVector Feet[Herd::Size];
    for (int I=0;I<Herd::Size;++I)
    {
        Feet[I]=DeerAt(S,I,Now);
        At[I]=GladeXY(Feet[I]);
        Previous[I]=GladeXY(S.Herd[I].From);
    }
    const auto Center=HerdCenter(S,Now);
    TArray<Herd::Vector,TInlineAllocator<4>> Visitors;
    const double Radius=100.*AlertDistance(Deer,6.5,S.bAlarm)+600.;
    bool Unsafe=false;
    double Nearest=1.e9;
    Cue Trigger=Cue::None;
    for (const auto& Person:People)
    {
        if (FVector::DistSquared2D(Center,Person.Feet)>Radius*Radius) continue;
        bool Seen=false;
        for (int I=0;I<Herd::Size;++I)
        {
            ++Work.Positions;
            FVector Eye=Feet[I];
            if (!GroundDeer(Land,Eye)) continue;
            Eye.Z+=112.*DeerScale(I);
            const double D=.0001*FVector::DistSquared2D(Eye,Person.Feet);
            const auto Signal=Notice(Deer,{D,(Person.Feet.Z-Eye.Z)*.01,Person.Speed,Person.StillFor},S.bAlarm);
            if (Signal==Cue::None) continue;
            if (Signal==Cue::Sight)
            {
                ++Work.Traces;
                if (World.LineTraceTestByObjectType(Eye,Person.Feet+FVector(0.,0.,148.),
                    FCollisionObjectQueryParams(ECC_WorldStatic))) continue;
            }
            Seen=true;
            if (D<Nearest) {Nearest=D;Trigger=Signal;}
        }
        if (!Seen) continue;
        Visitors.Add(GladeXY(Person.Feet));
        for (int I=0;I<Herd::Size;++I)
            Unsafe|=FVector::DotProduct((Person.Feet-Feet[I]).GetSafeNormal2D(),S.Herd[I].To-Feet[I])>1.;
    }
    const bool Near=!Visitors.IsEmpty(),Changed=Near!=S.bAlarm;
    if (Changed)
    {
        S.Initial=float(S.Alarm(Now));
        S.bAlarm=Near;
        S.AlarmEpoch=Now;
        ++S.Serial;
        S.RetryAt=0.;
        if (!Near)
        {
            S.FeedingCenter=(S.Herd[0].To+S.Herd[1].To+S.Herd[2].To)/3.;
            S.NextForage=Now+5.+3.*Unit(S.Serial^S.Key);
        }
        if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_ALARM kind=8 clock=%.3f target=%d from=%.3f cue=%d x=%.1f y=%.1f players=%d"),
           Now,int(Near),S.Initial,int(Trigger),S.Origin.X,S.Origin.Y,People.Num());
    }
    if (Moving && (!Near || (S.bRunning && !Unsafe))) return Changed;
    if (Now<S.RetryAt || (!Near && Now<S.NextForage)) return Changed;
    const bool RetryEscape=Near && S.RetryAt>0.;
    S.RetryAt=0.;
    const uint32 Decision=++S.HerdDecision;
    if (!Near)
    {
        const double Food=Activity(Deer,Land.ClimateAt(Now).Elevation,Land.RainAt(Center,Now),
                                  Land.WindAt(Now).Size()+Land.GustAt(Center,Now),S.Shelter);
        S.NextForage=Now+4.+8.*PathUnit(S.Key,Decision,6u)+6.*(1.-Food);
        if (Food<.12) return Changed;
        for (const auto& Visitor:People) Visitors.Add(GladeXY(Visitor.Feet));
    }
    FVector Goals[Herd::Size];
    const auto Route=Herd::Choose(S.Key,Decision,At,GladeXY(S.FeedingCenter),Herd::Center(Previous),
        Visitors,Near,[&](int I,Herd::Vector Goal)
        {
            Goals[I]=FVector(100.*Goal.X,100.*Goal.Y,Feet[I].Z);
            return GladeFit(World,Land,Feet[I],Goals[I],Now,FVector::ForwardVector,&Work);
        },RetryEscape,Dense);
    if (Route.Seconds<=0.)
    {
        S.RetryAt=Now+.48;
        if (!Moving) return Changed;
    }
    // Interrupt at the same body coordinates if the leader spots a
    // second player on the route, including during an ordinary browse.
    for (int I=0;I<Herd::Size;++I)
    {
        auto& D=S.Herd[I];
        const auto Current=GaitAt(S,I,Now);
        for (int K=0;K<4;++K)
        {
            const auto Old=Herd::Contact(Current.Beat,Current.Effort,S.bRunning,K,
                                         {D.Reach[K],D.Lift[K]},Now-S.GatherAt);
            D.Reach[K]=Old.Reach;
            D.Lift[K]=Old.Lift;
        }
        D.Bob=float(Current.Bob);
        D.Yaw=float(DeerYaw(S,I,Now));
        D.From=Feet[I];
        D.To=Route.Seconds>0.?Goals[I]:Feet[I];
    }
    S.GatherAt=Now;
    S.HerdStart=Now+((Near && Changed && Nearest>100.)?.5:.18);
    S.HerdDuration=float(Route.Seconds);
    S.bRunning=Near;
    ++S.Serial;
    if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_HERD key=%u serial=%u escape=%d clock=%.3f duration=%.3f choices=%d x=%.1f y=%.1f"),
        S.Key,S.Serial,int(Near),Now,S.HerdDuration,Route.Probes,Center.X,Center.Y);
    return true;
}

void DeerPose(Pose& A,const AIsland& Land,const FWildSite& S,int I,double Now,double Active)
{
    if (S.Herd.Num()!=Herd::Size) {A.Valid=false;return;}
    A.Position=DeerAt(S,I,Now);
    A.Valid=GroundDeer(Land,A.Position);
    const auto Current=GaitAt(S,I,Now);
    const double Size=DeerScale(I);
    A.Effort=Current.Effort;
    A.Beat=Current.Beat;
    A.Listen=FMath::Max(S.Alarm(Now),S.bRunning?A.Effort:0.);
    A.Rest=(1.-Active)*(1.-A.Listen)*(1.-A.Effort);
    const double Seed=Unit(Member(S.Key,I));
    const double Browse=Ramp(-.44,.52,FMath::Sin(.82*Now+Seed*28.)+.29*FMath::Sin(.27*Now+Seed));
    A.Head=(1.-A.Listen)*(1.-A.Effort)*Browse*(.32+.68*Active);
    A.Look*=1.-.78*A.Effort;
    A.Facing=FRotator(0.,DeerYaw(S,I,Now),0.);
    const auto F=A.Facing.Vector();
    FVector Front=A.Position+F*(38.*Size),Back=A.Position-F*(38.*Size);
    if (GroundDeer(Land,Front) && GroundDeer(Land,Back))
        A.Facing.Pitch=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Front.Z-Back.Z,76.*Size)),-16.,16.);
    A.Position.Z+=Size*(74.+Current.Bob);
}

void DrawDeer(Skin& Skinning,const Pose& A,const AIsland& Land,int Index,const FWildSite& Site,double Time)
{
    if (Site.Herd.Num()!=Herd::Size) return;
    const auto& D=Site.Herd[Index];
    const double Size=DeerScale(Index);
    const FColor Coat=Pigment(Index==2?0xb77442:Index==1?0x906044:0x83553c);
    const FColor Back=Pigment(0x68452e),Pale=Pigment(0xd3aa79),White=Pigment(0xf5e4c9);
    const FColor Ink=Pigment(0x221b18),Tip=Pigment(0x4e3928);
    const auto Joint=[&](FVector P,FVector Q,double R,FColor Shade,FColor Light)
    {
        const auto Aim=(Q-P).Rotation();
        Skinning.Oval(.5*(P+Q),{(P-Q).Size()*.5+.4*R,R,R},Shade,Light,Aim.Pitch,7,Aim.Yaw);
    };
    Skinning.Oval({-4.,0.,0.},{53.,18.,21.5},Coat,Pale,1.,12);
    Skinning.Oval({-34.,0.,1.},{25.,19.,22.},Coat,Pale,6.,10);
    Skinning.Oval({33.,0.,1.},{24.,16.8,22.},Coat,Pale,-4.,10);
    Skinning.Oval({-53.,0.,4.},{8.,14.,16.},Pale,White,-8.,8);
    const double Flag=4.+24.*A.Listen+2.*A.Look;
    Joint({-52.,0.,14.},{-67.,4.*A.Look,Flag},5.3,Back,White);
    // Fold the neck towards the grass in two segments, leaving the
    // head high and ears forward during a stop before the first stride.
    const double Low=A.Head,Look=32.*A.Look;
    const FVector Withers(33.,0.,11.);
    const FVector Neck(50.+7.*Low,A.Look*5.,34.-55.*Low+4.*A.Listen);
    const FVector Skull(60.+13.*Low,A.Look*12.,55.-101.*Low+5.*A.Listen);
    Joint(Withers,Neck,12.,Coat,Pale);
    Joint(Neck,Skull,9.4,Coat,Pale);
    const double Pitch=-19.-34.*Low;
    const auto Face=FRotator(Pitch,Look,0.).Quaternion();
    const auto At=[&](FVector P){return Skull+Face.RotateVector(P);};
    Skinning.Oval(Skull,{13.8,8.9,10.7},Coat,Pale,Pitch,10,Look);
    Skinning.Oval(At({12.,0.,-2.1}),{12.4,6.7,6.2},Coat,White,Pitch,8,Look);
    Skinning.Oval(At({23.,0.,-.8}),{3.6,5.8,3.45},Ink,Tip,Pitch,8,Look);
    for (double Sign:{-1.,1.})
    {
        const FVector Ear=At({-4.,Sign*5.,6.});
        const FVector TipPosition=Ear+FVector(-5.+8.*A.Listen,Sign*(15.-6.*A.Listen),9.+8.*A.Listen+3.*Sign*A.Look);
        Joint(Ear,TipPosition,3.9,Coat,Pale);
        Joint(Ear+FVector(2.8,0.,0.),TipPosition+FVector(1.,0.,0.),1.91,Pale,White);
        Skinning.Oval(At({5.5,Sign*7.4,2.3}),{3.56,1.36,2.56},Pale,Pale,Pitch,7,Look);
        Skinning.Oval(At({5.6,Sign*8.2,2.3}),{2.45,1.18,1.86},Ink,Ink,Pitch,8,Look);
        Skinning.Oval(At({6.6,Sign*9.16,3.1}),{.41,.29,.38},White,White,0.,4);
        if (Index==2)
            for (int K=0;K<9;++K)
            {
                const double X=-30.+6.6*K,High=K%2?12.:7.;
                const double Y=18.*FMath::Sqrt(1.-FMath::Square((X+4.)/53.)-FMath::Square(High/21.5));
                Skinning.Oval({X,Sign*Y,High},{1.91,.72,1.5},White,Pale,0.,5);
            }
    }
    const auto Rotation=A.Facing.Quaternion();
    for (int I=0;I<4;++I)
    {
        const bool Hind=I>=2;
        const double Side=(I%2?1.:-1.)*13.7;
        const auto Step=Herd::Contact(A.Beat,A.Effort,Site.bRunning,I,{D.Reach[I],D.Lift[I]},Time-Site.GatherAt);
        const double X=(Hind?-32.5:40.)+Step.Reach;
        const double Lift=Step.Lift;
        auto P=A.Position+Rotation.RotateVector(FVector(X,Side,-74.)*Size);
        const bool Ground=GroundDeer(Land,P);
        const auto Foot=Rotation.UnrotateVector(P-A.Position)/Size;
        const double Z=Ground?Foot.Z:-74.;
        Articulation Joints;
        const double Height=.035+Lift*.01;
        const bool Valid=Herd::Leg(Hind,X*.01,Height,-.14-Z*.01,Joints);
        const auto Local=[&](Landmark J){return FVector(J.X*100.,Side,Z+J.Z*100.);};
        const FVector Root=Valid?Local(Joints.Root):FVector(Hind?-38.4:38.4,Side,-14.);
        const FVector Hock=Valid?Local(Joints.Middle):FVector(X+(Hind?6.:-6.),Side,-34.);
        const FVector Ankle=Valid?Local(Joints.Ankle):FVector(X-4.,Side,Z+23.+Lift);
        const FVector Toe(X,Side,Z+3.5+Lift);
        Joint(Root+FVector(0.,0.,18.),Root,Hind?10.:7.8,Coat,Coat);
        Joint(Root,Hock,Hind?6.3:4.8,Coat,Pale);
        Joint(Hock,Ankle,3.2,Coat,Pale);
        Joint(Ankle,Toe,2.36,Tip,Tip);
        Skinning.Oval(Toe,{5.36,3.4,3.53},Tip,Ink,0.,6);
    }
}
}
