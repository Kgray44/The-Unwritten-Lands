#include "WildExcursion.h"

#include "WildClimb.h"
#include "WildSenses.h"
#include "../Horizon.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "PhysicsEngine/BodyInstance.h"

namespace Wilds::Excursion
{
using Carrier=UHierarchicalInstancedStaticMeshComponent;

static bool Live(Carrier& Trees,int32 Index,const FTransform& Expected)
{
    FTransform Actual;
    if (Index<0 || Index>=Trees.GetInstanceCount() ||
        !Trees.GetInstanceTransform(Index,Actual,true) || !Expected.Equals(Actual,.001)) return false;
    const auto* Body=Trees.GetBodyInstance(NAME_None,false,Index);
    return Body && Body->IsValidBodyInstance();
}

static FVector Radial(const FTransform& Tree,double Angle)
{
    return Tree.TransformVectorNoScale({FMath::Cos(Angle),FMath::Sin(Angle),0.}).GetSafeNormal2D();
}

static FWildFoothold Grasp(const FWildClimb& Leg,Bark::Hold Hold,double Facing)
{
    FWildFoothold Contact;
    const auto Up=Leg.Tree.GetUnitAxis(EAxis::Z);
    const auto Out=Radial(Leg.Tree,Hold.Angle);
    const auto Nose=Up*FMath::Cos(Facing)+(Up^Out)*FMath::Sin(Facing);
    Contact.Body=BarkAt(Leg,Hold)+Out*6.4;
    Contact.Facing=FRotationMatrix::MakeFromZX(Out,Nose).ToQuat();
    for (int I=0;I<4;++I) Contact.Paws.Add(GripToe(Leg,Hold,Facing,I)+Out*.55);
    return Contact;
}

struct Trail
{
    UWorld& World;
    const AIsland& Land;
    double Now;
    SenseWork* Audit;

    bool Dry(FVector& P) const
    {
        double H;
        if (Audit) ++Audit->SquirrelProbes;
        if (!Land.FloorAt(P,H) || !FMath::IsFinite(H)) return false;
        auto Local=Land.GetActorTransform().InverseTransformPosition(P);
        Local.Z=H;
        P.Z=Land.GetActorTransform().TransformPosition(Local).Z;
        return !Land.WaterAt(P,Now).Valid;
    }

    bool PlantFeet(FVector P,FVector Direction,FWildFoothold& Out) const
    {
        const auto Front=Direction.GetSafeNormal2D();
        const FVector Side(-Front.Y,Front.X,0.);
        if (Front.IsNearlyZero() || !Dry(P)) return false;
        Out.Paws.Reset(4);
        for (int I=0;I<4;++I)
        {
            auto Foot=P+Front*(I>=2?-5.1:8.2)+Side*(I%2?3.38:-3.38);
            if (!Dry(Foot)) return false;
            Out.Paws.Add(Foot);
        }
        const auto& Feet=Out.Paws;
        const auto Along=(Feet[0]+Feet[1])-(Feet[2]+Feet[3]);
        const auto Across=(Feet[1]+Feet[3])-(Feet[0]+Feet[2]);
        const auto Normal=(Along^Across).GetSafeNormal();
        if (Normal.Z<.935) return false;
        Out.Facing=FRotationMatrix::MakeFromZX(Normal,Front).ToQuat();
        Out.Body=P+FVector(0.,0.,6.4/Normal.Z);
        for (auto& Foot:Out.Paws)
        {
            if (FMath::Abs((Foot-P)|Normal)>.8) return false;
            Foot+=Normal*.61;
        }
        return true;
    }

    // The full arc, including the hidden collision carrier. Never mask a
    // tree to get past its roots. Reverse travel uses the same chords.
    bool ClearArc(FVector From,FVector To,double Height,int Segments) const
    {
        auto Previous=From;
        for (int I=1;I<=Segments;++I)
        {
            const auto A=At(double(I),double(Segments),Height);
            auto Point=FMath::Lerp(From,To,A.Travel)+FVector(0.,0.,A.Lift);
            if (Audit) ++Audit->SquirrelSweeps;
            if (World.SweepTestByObjectType(Previous,Point,FQuat::Identity,
                FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(5.f))) return false;
            if (I<Segments)
            {
                auto Soil=Point;
                if (!Dry(Soil) || Point.Z-Soil.Z<5.1) return false;
            }
            Previous=Point;
        }
        return true;
    }

    bool CanRise(const FWildClimb& Leg,Bark::Hold Low) const
    {
        const auto High=Recovery(Low);
        if (!High) return false;
        auto Previous=Grasp(Leg,Low,0.).Body;
        for (int I=1;I<=3;++I)
        {
            const auto GripAt=Bark::Between(Low,*High,I/3.);
            const auto P=BarkAt(Leg,GripAt)+6.4*Radial(Leg.Tree,GripAt.Angle);
            if (!ClearArc(Previous,P,0.,1)) return false;
            Previous=P;
        }
        return true;
    }

    bool Pass(FVector First,FVector Last) const
    {
        const int N=FMath::CeilToInt(FVector::Dist2D(First,Last)/24.);
        auto Previous=First;
        for (int I=1;I<=N;++I)
        {
            auto P=FMath::Lerp(First,Last,double(I)/N);
            if (!Dry(P) || FMath::Abs(P.Z-Previous.Z)>.36*FVector::Dist2D(Previous,P)) return false;
            const FVector Lift(0.,0.,7.);
            if (Audit) ++Audit->SquirrelSweeps;
            if (World.SweepTestByObjectType(Previous+Lift,P+Lift,FQuat::Identity,
                FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(5.2f))) return false;
            Previous=P;
        }
        return N>=2 && N<=44;
    }
};

static double Bearing(const FTransform& Tree,FVector Axis)
{
    const auto Local=Tree.InverseTransformVectorNoScale(Axis);
    return FMath::Atan2(Local.Y,Local.X);
}

static Hare::XY Flat(FVector P) {return {P.X,P.Y};}

static FVector OnBark(const FWildClimb& Leg,Bark::Hold At)
{
    return BarkAt(Leg,At)+6.4*Radial(Leg.Tree,At.Angle);
}

static bool ClearDescent(const Trail& Path,const FWildClimb& Leg,Bark::Hold From,Bark::Hold To)
{
    auto Previous=OnBark(Leg,From);
    for (int I=1;I<=8;++I)
    {
        const auto P=OnBark(Leg,Bark::Between(From,To,I*.125));
        if (!Path.ClearArc(Previous,P,0.,1)) return false;
        Previous=P;
    }
    return true;
}

static bool SafeExit(FVector Here,FVector Low,FVector First,FVector Last,FVector Away,
                     TConstArrayView<Walker> Players)
{
    // Include the wrap around the trunk in the net gain, then check the
    // actual two ground displacements starting at the low grip.
    if (((First-Here)|Away)<65. || ((Last-Here)|Away)<150.) return false;
    TArray<Hare::XY,TInlineAllocator<4>> People;
    for (const auto& Player:Players)
    {
        const auto D=Player.Feet-Low;
        if ((FMath::Abs(D.Z)<=400. && D.SizeSquared2D()<=625.*625.) ||
            FMath::PointDistToSegment(Player.Feet,First,Last)<145.) People.Add(Flat(D));
    }
    return EscapeLane(Flat(First-Low),Flat(Last-Low),Flat(Away),People);
}

static void StartGrip(FWildClimb& Leg,const Bark::Course& Here,Bark::Hold To,double Now,bool Escape)
{
    const auto Size=Leg.Tree.GetScale3D();
    const auto Stretch=Bark::Measure(Here.At,To,Size.X,Size.Y,Size.Z,true);
    Leg.From={Here.At.Angle,Here.At.Height};
    Leg.To={To.Angle,To.Height};
    Leg.Facing=float(Here.Facing);
    Leg.Heading=float(Stretch.Travel<.01?Here.Facing:Stretch.Heading);
    Leg.TravelCm=float(Stretch.Travel);
    Leg.Start=Now;
    Leg.Duration=float(Escape?.15+Stretch.Travel/231.:.35+Stretch.Travel/116.);
}

static bool Plan(const Trail& Path,Carrier& Trees,FWildSite& Site,bool Escape,FVector Away,
                 TConstArrayView<Walker> Players)
{
    auto& Leg=Site.Climb[0];
    const FVector Base=Leg.Tree.GetLocation();
    const auto Here=ClimbAt(Leg,Path.Now);
    struct Option { int32 Index; FTransform Tree; double Rank; };
    TArray<Option,TInlineAllocator<12>> Options;
    int32 Source=INDEX_NONE;
    const double Bias=PathUnit(Site.Key,Site.ClimbAttempt,371u)*Bark::Circle;
    const auto Aim=Escape?Away.GetSafeNormal2D():FVector(FMath::Cos(Bias),FMath::Sin(Bias),0.);
    for (int32 I:Trees.GetInstancesOverlappingSphere(Base,760.f,true))
    {
        FTransform Tree;
        if (!Trees.GetInstanceTransform(I,Tree,true)) continue;
        if (Tree.Equals(Leg.Tree,.001)) {Source=I;continue;}
        auto P=Tree.GetLocation();
        const double Gap=FVector::Dist2D(P,Base);
        if (!Pair(Gap,FVector::Dist2D(P,Site.Origin)) || FMath::Abs(P.Z-Base.Z)>.36*Gap ||
            Tree.GetScale3D().GetMin()<.8 || Tree.GetScale3D().GetMax()>1.85) continue;
        if (Escape && ((P-Base)|Aim)<FMath::Max(225.,.7*Gap)) continue;
        const double Rank=Gap-136.*(Aim|(P-Base).GetSafeNormal2D())+
            (P.Equals(Site.PreviousTree,1.)?900.:0.);
        Options.Add(Option{I,Tree,Rank});
    }
    if (!Live(Trees,Source,Leg.Tree)) return false;
    Options.Sort([](const Option& A,const Option& B)
    {
        const auto X=A.Tree.GetLocation(),Y=B.Tree.GetLocation();
        return A.Rank!=B.Rank?A.Rank<B.Rank:X.X!=Y.X?X.X<Y.X:X.Y<Y.Y;
    });
    // If the adjacent trees are unusable, offer a shorter run to forage
    // and return to this same certified grip. No phantom second tree.
    Options.Add(Option{Source,Leg.Tree,0.});
    // A second, oblique lane can clear a root or a companion on the
    // direct line. Bound this separately from the two tree probes.
    if (Escape) Options.Add(Option{Source,Leg.Tree,0.});
    int Checked=0,Loops=0;
    for (const auto& To:Options)
    {
        const bool Loop=To.Index==Source;
        if (!Loop && Checked>=2) continue;
        if (Escape && !Loop) ++Checked;
        auto Axis=Loop?Radial(Leg.Tree,Here.At.Angle):(To.Tree.GetLocation()-Base).GetSafeNormal2D();
        if (Escape && Loop)
        {
            Axis=Aim;
            if (Loops++) Axis=Aim.RotateAngleAxis((Site.ClimbAttempt&1u)?32.:-32.,FVector::UpVector);
        }
        const double Front=Bearing(Leg.Tree,Axis);
        std::optional<Bark::Hold> A,Bend;
        if (Escape)
        {
            const auto Exit=EscapePortal(Front,Here.At);
            if (!Exit) continue;
            A=Exit->Low;
            Bend=Exit->Bend;
        }
        else A=Portal(Front,Here.At);
        const auto B=Loop?A:Portal(Bearing(To.Tree,-Axis));
        if (!A || !B || !Live(Trees,To.Index,To.Tree)) continue;
        if (!Escape) ++Checked;
        const auto FirstDir=Radial(Leg.Tree,A->Angle);
        const auto Low=OnBark(Leg,*A);
        // A tangential leap from a clear face can avoid a stub on the
        // preferred face. Sweep the actual arc, including the source tree.
        auto First=Escape ? Low+Axis*(106.*Leg.Tree.GetScale3D().X) :
            Base+FirstDir*(126.*Leg.Tree.GetScale3D().X);
        auto Last=Loop ? First+(Escape?Axis*160.:FirstDir*(85.+98.*Unit(Site.Key^Site.ClimbAttempt))) :
            To.Tree.GetLocation()+Radial(To.Tree,B->Angle)*(126.*To.Tree.GetScale3D().X);
        if (FVector::Dist2D(First,Last)<50. || FVector::Dist2D(Last,Site.Origin)>HomeRadius+145.) continue;
        const auto Line=(Last-First).GetSafeNormal2D();
        const auto FitEnd=[&](FVector& End,double Sign,FWildFoothold& Forward)
        {
            FWildFoothold Reverse;
            const auto Shift=Pad([&](double Cm,bool Back)
            {
                return Path.PlantFeet(End+Line*(Sign*Cm),Back?-Line:Line,Back?Reverse:Forward);
            });
            if (!Shift) return false;
            End+=Line*(Sign*(*Shift));
            return Path.Dry(End);
        };
        FWildFoothold F,L;
        if (!FitEnd(First,1.,F) || !FitEnd(Last,-1.,L) || FVector::Dist2D(First,Last)<50.) continue;
        if (Escape && (FVector::Dist2D(First,Site.Origin)>HomeRadius+145. ||
            FVector::Dist2D(Last,Site.Origin)>HomeRadius+145. ||
            !SafeExit(OnBark(Leg,Here.At),Low,First,Last,Aim,Players))) continue;
        if (!Path.Pass(First,Last)) continue;
        if (Escape && (!ClearDescent(Path,Leg,Here.At,Bend.value_or(*A)) ||
            (Bend && !ClearDescent(Path,Leg,*Bend,*A)))) continue;
        auto Arrival=Leg;
        Arrival.Tree=To.Tree;
        if (!Path.ClearArc(Low,F.Body,14.,8) ||
            (!Loop && !Path.ClearArc(L.Body,Grasp(Arrival,*B,0.).Body,14.,8)) ||
            !Path.CanRise(Leg,*A) || (!Loop && !Path.CanRise(Arrival,*B))) continue;
        auto& Route=Site.Crossing;
        Route={};
        Route.Source=Source;
        Route.Target=To.Index;
        Route.Other=To.Tree;
        Route.OtherGrip={B->Angle,B->Height};
        Route.First=First;
        Route.Last=Last;
        Route.ExitGrip={A->Angle,A->Height};
        Route.bBend=Bend.has_value();
        if (Escape) Route.EscapeAxis=Aim;
        StartGrip(Leg,Here,Bend.value_or(*A),Path.Now,Escape);
        Site.bHold=false;
        Site.NextForage=Path.Now+Leg.Duration;
        Site.Excursion.AddDefaulted_GetRef().Phase=Descend;
        ++Site.ClimbAttempt;
        return true;
    }
    return false;
}

static bool Travel(const Trail& Path,Carrier& Trees,FWildSite& Site,bool Threat,FVector Away,
                   TConstArrayView<Walker> Players,bool Audit)
{
    const double Now=Path.Now;
    auto& Leg=Site.Climb[0];
    auto& Route=Site.Crossing;
    auto& Run=Site.Excursion[0];
    const bool Loop=Route.Source==Route.Target;
    const bool Early=Run.Phase==Descend;
    const bool Escape=!Route.EscapeAxis.IsNearlyZero();
    if (!Early && Now<Run.Start+Run.Duration) return false;
    if (!Threat && Now<Site.NextForage && Route.RetryAfter<=0.) return false;
    const bool Home=Live(Trees,Route.Source,Leg.Tree);
    const bool Other=!Loop && Live(Trees,Route.Target,Route.Other);
    const auto Send=[&](Phase Stage,FWildFoothold To,double Duration,double Lift,double Pause)
    {
        Route.RetryAfter=0.;
        if (Stage!=Drop) Run.From=MoveTemp(Run.To);
        Run.To=MoveTemp(To);
        Run.Phase=Stage;
        Run.Duration=float(Duration);
        Run.Start=Now;
        Run.Height=float(Lift);
        Site.NextForage=Now+Run.Duration+Pause;
        if (Audit)
            UE_LOG(LogTemp,Display,TEXT("WILDS_CROSS key=%u t=%.3f phase=%d threat=%d back=%d from=%s to=%s seconds=%.3f"),
                Site.Key,Now,int32(Stage),int32(Threat),int32(Route.bReturn),*Run.From.Body.ToString(),
                *Run.To.Body.ToString(),Duration);
        return true;
    };
    if (Early)
    {
        FWildFoothold Feet;
        const auto GripNow=ClimbAt(Leg,Now);
        const auto Low=Grip(Route.ExitGrip);
        const auto Axis=Threat && !Away.IsNearlyZero()?Away.GetSafeNormal2D():Route.EscapeAxis;
        const bool Safe=Home && (Loop || Other) && (!Escape ||
            SafeExit(OnBark(Leg,GripNow.At),OnBark(Leg,Low),Route.First,Route.Last,Axis,Players));
        const auto Decision=Depart(Threat,Escape,Safe,Now>=Leg.Start+Leg.Duration);
        if (Decision==Departure::FinishGrip) return false;
        if (Decision==Departure::Launch)
        {
            if (Route.bBend)
            {
                Route.bBend=false;
                StartGrip(Leg,GripNow,Low,Now,true);
                Site.NextForage=Now+Leg.Duration;
                return true;
            }
            Run.From=Grasp(Leg,GripNow.At,GripNow.Facing);
            if (Path.PlantFeet(Route.First,Route.Last-Route.First,Feet) &&
                Path.ClearArc(Run.From.Body,Feet.Body,14.,8))
                return Send(Drop,MoveTemp(Feet),Escape?.29:.38,14.,Escape?0.:.28);
        }
        // Still on bark. Cut directly into the normal alarm response at
        // the current grip. Never continue a descent towards the player.
        Leg.From={GripNow.At.Angle,GripNow.At.Height};
        Leg.To=Leg.From;
        Leg.Start=Now;
        Leg.Duration=Leg.TravelCm=0.f;
        Leg.Facing=Leg.Heading=float(GripNow.Facing);
        Site.Excursion.Reset();
        Site.NextForage=Now;
        if (Threat && Home) GuideClimber(Site,Now,true,Away,1.,true);
        return true;
    }
    if (Run.Phase==Ascend)
    {
        if (Route.bReturn?!Home:!Other) return false;
        if (!Route.bReturn)
        {
            Site.PreviousTree=Leg.Tree.GetLocation();
            Leg.Tree=Route.Other;
            Leg.To=Route.OtherGrip;
        }
        Leg.From=Leg.To;
        Leg.Start=Now;
        Leg.Duration=Leg.Facing=Leg.Heading=Leg.TravelCm=0.f;
        Site.Excursion.Reset();
        Site.NextForage=Now;
        Site.NextCrossing=Now+8.+9.*PathUnit(Site.Key,Site.ClimbAttempt,455u);
        if (Audit)
            UE_LOG(LogTemp,Display,TEXT("WILDS_CROSS key=%u t=%.3f landed=%d changed=%d tree=%s steps=%u"),
                Site.Key,Now,Route.bReturn?Route.Source:Route.Target,int32(!Route.bReturn),
                *Leg.Tree.GetLocation().ToString(),Route.Bounds);
        const auto Low=Grip(Leg.From);
        const auto High=Recovery(Low);
        if (High && Path.CanRise(Leg,Low))
        {
            const auto Size=Leg.Tree.GetScale3D();
            const auto M=Bark::Measure(Low,*High,Size.X,Size.Y,Size.Z,true);
            Leg.To={High->Angle,High->Height};
            Leg.Heading=float(M.Heading);
            Leg.TravelCm=float(M.Travel);
            Leg.Duration=float((Threat?.19:.31)+M.Travel/(Threat?231.:157.));
            Site.NextForage=Now+Leg.Duration+(Threat?.12:.72);
        }
        else Site.NextForage=Now+.24;
        // Give the measured recovery grip time to complete under pursuit.
        if (Escape) Site.NextEscape=Now+Leg.Duration+.12;
        return true;
    }

    const FVector P=Run.To.Body;
    const bool AtFirst=FVector::DistSquared2D(P,Route.First)<1.;
    const bool AtLast=FVector::DistSquared2D(P,Route.Last)<1.;
    auto Arrival=Leg;
    Arrival.Tree=Route.Other;
    const auto ToHome=(AtFirst?OnBark(Leg,Grip(Leg.To)):Route.First)-P;
    const auto ToNext=(AtLast?OnBark(Arrival,Grip(Route.OtherGrip)):Route.Last)-P;
    TArray<Hare::XY,TInlineAllocator<4>> People;
    for (const auto& Player:Players)
    {
        const auto D=Player.Feet-P;
        if (FMath::Abs(D.Z)<=290. && D.SizeSquared2D()<=FMath::Square(Threat?625.:Escape?145.:95.))
            People.Add(Flat(D));
    }
    const bool Danger=Threat || People.Num()>0;
    // An audible walker can be beyond the immediate collision set.
    if (Threat && !Away.IsNearlyZero()) People.Add(Flat(-Away));
    const auto Axis=Away.IsNearlyZero()?(Route.Last-Route.First).GetSafeNormal2D():Away.GetSafeNormal2D();
    const FVector Side(-Axis.Y,Axis.X,0.);
    const double Seed=PathUnit(Site.Key^Scramble(Site.ClimbAttempt),Route.Bounds,233u);
    const double Sign=Seed>.5?1.:-1.;
    const FVector Dodge[]={Axis,Side*Sign,-Side*Sign,(Axis+Side*Sign).GetSafeNormal2D(),(Axis-Side*Sign).GetSafeNormal2D()};
    // Reconsider both trees and the lateral exits cheaply before repeating
    // terrain sampling and world sweeps. Player enumeration is immaterial.
    uint32 Options=0;
    if (Home && Merit(Flat(ToHome),People)>=0.) Options|=1u;
    const bool Outbound=Escape && Loop && !Route.bReturn && !AtLast;
    if ((Other || Outbound) && Merit(Flat(ToNext),People)>=0.) Options|=2u;
    if (Danger)
        for (int I=0;I<5;++I)
            if (Merit(Flat(52.*Dodge[I]),People)>=0.) Options|=4u<<I;
    if (!RetryDue(Now,Route.RetryAfter,Threat && !Site.bAlarm,Route.BlockedOptions,Options)) return false;
    if (Loop && AtLast) Route.bReturn=true;
    if (!Other && !Loop) Route.bReturn=true;
    if (!Home && Other) Route.bReturn=false;
    const int Choice=Danger?Flight(Flat(ToHome),Flat(ToNext),People,Route.bReturn,Loop,Outbound):(Route.bReturn?-1:1);
    if (Choice) Route.bReturn=Choice<0;
    const auto TryBound=[&](FVector Goal,bool Evade)
    {
        FWildFoothold Feet;
        const auto D=Goal-P;
        auto Facing=D;
        if (FVector::DistSquared2D(Goal,Route.First)<1.) Facing=Route.First-Route.Last;
        if (FVector::DistSquared2D(Goal,Route.Last)<1.) Facing=Route.Last-Route.First;
        if (D.SizeSquared2D()<1. || (Danger && Merit(Flat(D),People)<0.) ||
            !Path.PlantFeet(Goal,Facing,Feet) || FMath::Abs(Feet.Body.Z-P.Z)>.38*D.Size2D() ||
            !Path.ClearArc(P,Feet.Body,Evade?8.:5.5,4)) return false;
        ++Route.Bounds;
        const bool Feed=!Evade && ((Loop && FVector::DistSquared2D(Goal,Route.Last)<1.) ||
            (Route.Bounds%3==1 && Seed>.31));
        const bool Pause=Outbound && FVector::DistSquared2D(Goal,Route.Last)<1.;
        return Send(Bound,MoveTemp(Feet),Evade?.16:.21+.05*Seed,Evade?8.:5.5,Pause?2.:Feed?.65+1.55*Seed:0.);
    };
    for (int I=0;Choice && I<2;++I)
    {
        if (I && Route.bReturn && Loop) break; // no second tree beyond the feeding patch
        const bool Back=I?!Route.bReturn:Route.bReturn;
        if ((Back && !Home) || (!Back && (Loop?AtLast:!Other))) continue;
        auto D=Back?ToHome:ToNext;
        if (Danger && Merit(Flat(D),People)<0.) continue;
        const bool WasBack=Route.bReturn;
        Route.bReturn=Back;
        if (Back?AtFirst:AtLast)
        {
            const auto Target=Back?Grasp(Leg,Grip(Leg.To),0.):Grasp(Arrival,Grip(Route.OtherGrip),0.);
            if (Path.ClearArc(P,Target.Body,14.,8)) return Send(Ascend,Target,Danger?.29:.39,14.,0.);
        }
        else
        {
            const bool Evade=Danger || (Escape && !Back);
            const double Length=Step(D.Size2D(),Evade,Seed);
            const auto Direction=D.GetSafeNormal2D();
            if (TryBound(P+Direction*Length,Evade) ||
                (Length>26. && TryBound(P+Direction*(Length*.61),Evade))) return true;
        }
        Route.bReturn=WasBack;
    }
    // A visitor can stand across the line to both trunks. Try an outward
    // hop or a tangent, then reconsider both grips from the new position.
    if (Danger)
    {
        for (const auto& D:Dodge)
        {
            auto Goal=P+52.*D;
            if (FMath::PointDistToSegment(Goal,Route.First,Route.Last)<158. &&
                TryBound(Goal,true)) return true;
        }
    }
    // Both endpoints blocked. Stay on the measured paw contacts and
    // retry from there, including if a different observer takes over.
    Route.BlockedOptions=Options;
    Route.RetryAfter=Now+.32;
    Site.NextForage=Route.RetryAfter;
    return false;
}
}

namespace Wilds
{
bool GuideSquirrel(UWorld& World,const AIsland& Land,FWildSite& Site,double Now,bool Threat,
                   FVector Away,double Active,bool Dense,bool Mixed,TConstArrayView<Walker> Players,bool Audit,SenseWork& Work)
{
    if (!Land.HasAuthority() || Site.Climb.Num()!=1) return false;
    const auto& Leg=Site.Climb[0];
    const bool Crossing=Site.Excursion.Num()!=0;
    const bool Eligible=Dense && Mixed && Leg.bSharedTrunk && Land.Recipe.ForestVersion==2;
    const bool Escape=Eligible && Excursion::EscapeDue(Threat,Crossing,Now,Site.NextEscape);
    if (Escape && Away.IsNearlyZero())
        Away=Excursion::Radial(Leg.Tree,ClimbAt(Leg,Now).At.Angle);
    const bool Seek=Eligible &&
        Now>=Site.NextForage && Now>=Site.NextCrossing && Now>=Leg.Start+Leg.Duration &&
        Excursion::SurveyDue(Site.Key,Site.ClimbAttempt,Active,Threat,Site.bHold);
    // Distance only schedules new fine motion. A look direction, local
    // rendering or a departing viewer cannot create or cancel a trip.
    bool Nearby=Escape;
    if (Seek)
        for (const auto& Player:Players)
            if (FVector::DistSquared2D(Player.Feet,Leg.Tree.GetLocation())<=7500.*7500.)
                {Nearby=true;break;}
    if (Crossing || Nearby)
    {
        auto* Trees=Land.WildwoodCarrier();
        if (IsValid(Trees) && Trees->IsRegistered() && Trees->IsQueryCollisionEnabled() &&
            Trees->IsPhysicsStateCreated() && Land.ReadyCanopy())
        {
            const Excursion::Trail Path{World,Land,Now,Audit ? &Work : nullptr};
            if (Crossing)
            {
                const bool Moved=Excursion::Travel(Path,*Trees,Site,Threat,Away,Players,Audit);
                if (Moved) ++Site.Serial;
                return Moved;
            }
            if (Escape) Site.NextEscape=Now+1.;
            else Site.NextCrossing=Now+6.+4.*PathUnit(Site.Key,Site.ClimbAttempt,456u);
            if (Audit) ++Work.SquirrelPlans;
            if (Excursion::Plan(Path,*Trees,Site,Escape,Away,Players))
            {
                ++Site.Serial;
                if (Audit)
                    UE_LOG(LogTemp,Display,TEXT("WILDS_CROSS key=%u t=%.3f source=%d target=%d first=%s last=%s escape=%d bend=%d away=%.5f,%.5f"),
                        Site.Key,Now,Site.Crossing.Source,Site.Crossing.Target,
                        *Site.Crossing.First.ToString(),*Site.Crossing.Last.ToString(),int32(Escape),
                        int32(Site.Crossing.bBend),Site.Crossing.EscapeAxis.X,Site.Crossing.EscapeAxis.Y);
                return true;
            }
        }
        if (Crossing) return false;
    }
    return GuideClimber(Site,Now,Threat,Away,Active,Dense);
}
}

#if WITH_EDITOR
#include "WildPineWindfall.inl"
#endif
