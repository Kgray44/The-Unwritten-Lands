#include "WildRabbit.h"
#include "RabbitFlight.h"
#include "WildCoveUE.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Landscape/LivingLandscape.h"
#include "../Verdant/WoodlandDisplay.h"
#include "WildShelter.h"
#endif

FVector FWildSite::RabbitPoint(double Time,double* Lift,double* Phase) const
{
    if (RabbitLeg.IsEmpty()) return Origin;
    const auto& Leg=RabbitLeg[0];
    const auto Pose=Wilds::Hare::Bound(Time-Leg.Start,Leg.Duration,Leg.InitialLift);
    if (Lift) *Lift=FVector::DistSquared2D(Leg.From,Leg.To)<.001 ?
        Leg.InitialLift*(1.-Pose.Travel) : Leg.bLow ?
        Wilds::Warren::LowLift(Time-Leg.Start,Leg.Duration,Leg.InitialLift) : Pose.Lift;
    if (Phase) *Phase=Pose.Travel;
    return FMath::Lerp(Leg.From,Leg.To,Pose.Travel);
}

double FWildSite::RabbitYaw(double Time) const
{
    if (RabbitLeg.IsEmpty()) return Forward.Rotation().Yaw;
    const auto& Leg=RabbitLeg[0];
    if (FVector::DistSquared2D(Leg.From,Leg.To)<.001) return Leg.StartYaw;
    const double End=(Leg.To-Leg.From).Rotation().Yaw;
    return Leg.StartYaw+FMath::FindDeltaAngleDegrees(double(Leg.StartYaw),End)*
        Wilds::Warren::Facing(Time-Leg.Start,Leg.PivotLead());
}

namespace Wilds
{
// Query the existing island, including the landing and both edges of the
// animal. No vegetation changes, navigation bake, water fallback or new IDs.
template<bool CheckPawn=false,class Contact>
static bool BoundLane(UWorld& World,FVector From,FVector& To,Contact Dry)
{
    const auto Axis=(To-From).GetSafeNormal2D();
    const FVector Cross(-Axis.Y,Axis.X,0.);
    const int Steps=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(From,To)/20.));
    FVector Previous=From;
    for (int I=1;I<=Steps;++I)
    {
        FVector Point=FMath::Lerp(From,To,double(I)/Steps);
        if (!Dry(Point,Point.Z) || FMath::Abs(Point.Z-Previous.Z)>5.1) return false;
        for (const auto Edge:{Cross*14.,Cross*(-14.),Axis*18.,Axis*(-18.)})
        {
            double Z;
            if (!Dry(Point+Edge,Z) || FMath::Abs(Z-Point.Z)>6.) return false;
        }
        const FVector Up(0.,0.,19.);
        if (World.SweepTestByObjectType(Previous+Up,Point+Up,FQuat::Identity,
            FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(15.f))) return false;
        // A carried or placed obstacle may block walkers without being
        // WorldStatic. Retain the static sweep, including the actual den.
        if constexpr (CheckPawn)
            if (World.SweepTestByChannel(Previous+Up,Point+Up,FQuat::Identity,ECC_Pawn,
                                         FCollisionShape::MakeSphere(15.f))) return false;
        Previous=Point;
    }
    To=Previous;
    return true;
}

template<bool CheckPawn=false>
static bool DryLeg(UWorld& World,const AIsland& Land,FVector From,FVector& To)
{
    const auto Dry=[&](FVector P,double& Z)
    {
        const auto Soil=Confluence::At(Land,P);
        Z=Soil.BedM*100.;
        return Soil.Body==Confluence::EBody::Dry && Soil.World==Land.WorldId;
    };
    return BoundLane<CheckPawn>(World,From,To,Dry);
}

bool RefugeFit(UWorld& World,const AIsland& Land,FVector From,FVector To,double Now)
{
    // Same carved floor and water as GladeFit. Avoid sampling an entire
    // weather report at each of five contacts per step during admission.
    const auto Dry=[&](FVector P,double& Z)
    {
        double Height;
        if (!Land.FloorAt(P,Height) || Land.WaterAt(P,Now).Valid) return false;
        auto Local=Land.GetActorTransform().InverseTransformPosition(P);
        Local.Z=Height;
        Z=Land.GetActorTransform().TransformPosition(Local).Z;
        return FMath::IsFinite(Z);
    };
    const auto Axis=(To-From).GetSafeNormal2D();
    const FVector Side(-Axis.Y,Axis.X,0.);
    // Include both resting contacts used by Motion before the first step.
    for (const auto Offset:{Axis*17.,Axis*(-17.),Side*12.,Side*(-12.)})
    {
        double Z;
        if (!Dry(From+Offset,Z) || FMath::Abs(Z-From.Z)>6.) return false;
    }
    return BoundLane(World,From,To,Dry);
}

static Hare::XY Metres(FVector Point)
{
    return {Point.X*.01,Point.Y*.01};
}

// Prefer forage over open path. Never change the census to move an animal.
static double BrowseScore(const AIsland& Land,FVector P)
{
    const auto& R=Land.Recipe;
    if (R.Version==8) return Cove::Browse(Land,P);
    const auto Local=Land.GetActorTransform().InverseTransformPosition(P)*.01;
    const auto H=Coast::HabitatAt(Coast::Field{uint32(R.Seed),R.Radius,R.Relief},
                                  Local.X,Local.Y,Local.Z,0.);
    return (.35*H.Meadow+.65*H.Cover)*Land.GrassCover*Coast::PathCover(Local.X,Local.Y);
}

// Freeze an interrupted shelter leg at its actual position before V6
// removes the body. Ordinary detection resumes on the next sense.
void ReleaseRabbit(FWildSite& Site,double Now)
{
    Site.ShelterGeneration=0;
    if (Site.Den.Phase==Warren::Step::Free) return;
    Warren::Revoke(Site.Den);
    Site.bHold=false;
    Site.FeedAt=Now+.2;
    Site.RetryAt=0.;
    double Lift=0.;
    Site.FeedingCenter=Site.RabbitPoint(Now,&Lift);
    if (Site.RabbitLeg.IsEmpty()) return;
    const auto Yaw=Site.RabbitYaw(Now);
    auto& Leg=Site.RabbitLeg[0];
    Leg.InitialDuck=float(Leg.Crouch(Now));
    Leg.From=Leg.To=Site.FeedingCenter;
    Leg.Start=Now;
    Leg.InitialLift=float(Lift);
    Leg.StartYaw=float(Yaw);
    Leg.Duration=.12f;
    Leg.bLow=Leg.bLeaving=false;
    Leg.bFeeding=true; // an alarm can interrupt the settle immediately
    ++Site.Serial;
}

static void EntranceFrame(const AIsland& Land,const Warren::Mouth& M,FVector Body,
                          Hare::XY& At,Hare::XY& Axis)
{
    const auto& Map=Land.GetActorTransform();
    const auto Lip=Map.TransformPosition(100.*FVector(M.X,M.Y,M.Z));
    const auto Out=Map.TransformVectorNoScale(FVector(M.OutX,M.OutY,0.)).GetSafeNormal2D();
    At=Metres(Body-Lip);
    Axis={Out.X,Out.Y};
}

// In addition to the round route probe, reserve a transverse band
// for turning the torso. Keep it aligned with the lane even at rest.
// Never ignore the host or replace the original centre / floor checks.
static bool TorsoClear(UWorld& World,const AIsland& Land,const Warren::Mouth& M,FVector A,FVector B)
{
    // Use the fitted axis, even for a stationary pivot, the final few
    // millimetres or a short retry from just outside the turning pocket.
    const auto Axis=Land.GetActorTransform().TransformVectorNoScale(FVector(M.OutX,M.OutY,0.));
    if (!M.Id || Axis.ContainsNaN() || Axis.SizeSquared2D()<.99) return false;
    const FVector Up(0.,0.,19.);
    const auto Rot=FVector(Axis.X,Axis.Y,0.).Rotation().Quaternion();
    const double R=Warren::TorsoRadiusCm;
    const auto Shape=FCollisionShape::MakeBox(FVector(R,R,7.));
    const FCollisionObjectQueryParams Static(ECC_WorldStatic);
    if (A==B)
        return !World.OverlapAnyTestByObjectType(A+Up,Rot,Static,Shape) &&
            !World.OverlapBlockingTestByChannel(A+Up,Rot,ECC_Pawn,Shape);
    return !World.SweepTestByObjectType(A+Up,B+Up,Rot,Static,Shape) &&
        !World.SweepTestByChannel(A+Up,B+Up,Rot,ECC_Pawn,Shape);
}

// Commit a planted settle at the last accepted pose. The normal sensor
// may stop a future leg at Now. A new blocker on this frame's travelled
// segment must stop it at Before, including its lift, heading and fold.
static void SettleWarren(FWildSite& Site,double Sample,double Now)
{
    double Lift=0.;
    const auto Body=Site.RabbitPoint(Sample,&Lift);
    const auto Yaw=Site.RabbitYaw(Sample);
    auto& Leg=Site.RabbitLeg[0];
    Leg.InitialDuck=float(Leg.Crouch(Sample));
    Leg.To=Leg.From=Body;
    Leg.InitialLift=float(Lift);
    Leg.Start=Now;
    Leg.StartYaw=float(Yaw);
    Leg.Duration=.12f;
    Leg.bLeaving=false;
    Site.Den.Phase=Leg.bLow?Warren::Step::Retry:Warren::Step::Free;
    Site.Den.RetryAt=Now+.35;
    Site.Den.QuietUntil=Now+Warren::Rest(Site.Key,Site.Serial);
    Site.bHold=true;
    ++Site.Serial;
}

bool CheckRabbitStep(UWorld& World,const AIsland& Land,FWildSite& Site,double Before,double Now,
                     TConstArrayView<FVector> Feet,bool Audit)
{
    using Warren::Step;
    const auto Phase=Site.Den.Phase;
    if (!Site.ShelterGeneration || Site.RabbitLeg.Num()!=1 ||
        (Phase!=Step::Leave && Phase!=Step::Enter && Phase!=Step::Approach)) return false;
    const auto& Leg=Site.RabbitLeg[0];
    // Include the frame crossing the end, even if the sensor would now
    // consider the hop complete. Check the pivot, skip a quiet pause.
    if (!(Now>Before && Before<Leg.Start+Leg.Duration)) return false;
    if (Now<=Leg.Start && (!Leg.bLow || Now<=Leg.Start-Leg.PivotLead())) return false;
    const FVector Up(0.,0.,19.);
    const FVector From=Site.RabbitPoint(Before),To=Site.RabbitPoint(Now);
    if (Phase==Step::Leave)
    {
        // Sense can miss the last frame of a hop. Test from the last
        // accepted pose, including the frame that would complete it.
        Hare::XY At,Axis;
        EntranceFrame(Land,Site.Den.Home,From,At,Axis);
        const auto Remaining=Metres(Leg.To-From);
        for (const FVector& Foot:Feet)
        {
            if (FMath::Abs(Foot.Z-From.Z)>400.) continue;
            const auto Offset=Metres(Foot-From);
            if (Warren::ExitSafe(At.Dot(Axis),Offset,Remaining)) continue;
            SettleWarren(Site,Before,Now);
            if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_EXIT_HOLD key=%u generation=%llu previous=%.6f clock=%.6f along=%.5f gap=%.5f next=%.5f held_cm=%.5f visitors=%d"),
                Site.Key,Site.ShelterGeneration,Before,Now,At.Dot(Axis),FMath::Sqrt(Offset.Size2()),
                FMath::Sqrt(Warren::ExitGap2(Offset,Remaining)),FVector::Dist(From,Site.RabbitPoint(Now)),Feet.Num());
            return true;
        }
    }
    const auto Shape=FCollisionShape::MakeSphere(15.f);
    if ((!Leg.bLow || TorsoClear(World,Land,Site.Den.Home,From,To)) &&
        (From==To || (!World.SweepTestByObjectType(From+Up,To+Up,FQuat::Identity,
            FCollisionObjectQueryParams(ECC_WorldStatic),Shape) &&
        !World.SweepTestByChannel(From+Up,To+Up,FQuat::Identity,ECC_Pawn,Shape)))) return false;
    SettleWarren(Site,Before,Now);
    if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_STEP_STOP key=%u generation=%llu phase=%d previous=%.6f clock=%.6f segment_cm=%.4f"),
        Site.Key,Site.ShelterGeneration,int(Phase),Before,Now,FVector::Dist(From,To));
    return true;
}

// The cover owner never drives the animal. Only this host can choose,
// interrupt or reject a leg. No provider, no refuge diversion.
static TOptional<bool> GuideWarren(UWorld& World,const AIsland& Land,FWildSite& Site,
    double Now,FVector Body,double Lift,TConstArrayView<Walker> Players,bool Near,bool Moving,bool Audit)
{
    using Warren::Step;
    auto& Den=Site.Den;
    if (!Den.Home.Id || (!Near && Den.Phase==Step::Free)) return {};
    const auto Reset=[&]() -> TOptional<bool>
    {
        Warren::Revoke(Den);
        return {};
    };
    // Interrupt a feeding bound at the exact current pose, with its
    // existing lift. Never retarget an ordinary flight already underway.
    const bool Grazing=Moving && Den.Phase==Step::Free && Site.RabbitLeg[0].bFeeding;
    if (Moving && Den.Phase==Step::Free && !Grazing) return {};
    const auto Halt=[&]() -> TOptional<bool>
    {
        SettleWarren(Site,Now,Now);
        return true;
    };
    const auto& M=Den.Home;
    Hare::XY At,Axis;
    EntranceFrame(Land,M,Body,At,Axis);
    TArray<Hare::XY,TInlineAllocator<4>> Local;
    bool Guarded=false,Rush=false;
    for (const auto& Person:Players)
    {
        if (FMath::Abs(Person.Feet.Z-Body.Z)>400.) continue;
        const auto Offset=Metres(Person.Feet-Body);
        if (Offset.Size2()>12.*12.) continue;
        Local.Add(Offset);
        Rush|=Person.Speed>3.5;
        Guarded|=Offset.Size2()<Warren::QuietRadius*Warren::QuietRadius;
    }

    if (Moving && !Grazing)
    {
        const auto Remaining=Metres(Site.RabbitLeg[0].To-Body);
        const double Along=At.Dot(Axis);
        if (Warren::MayAdvance(Den.Phase,Along,Near,Guarded,Local,Remaining))
        {
            // Recheck the unfinished leg, including the planted .26 s
            // turn. Never adjust an in-flight endpoint to fit a new floor.
            const auto Clear=[&]()
            {
                auto Goal=Site.RabbitLeg[0].To;
                return DryLeg<true>(World,Land,Body,Goal) &&
                    FMath::Abs(Goal.Z-Site.RabbitLeg[0].To.Z)<=1. &&
                    (!Site.RabbitLeg[0].bLow || TorsoClear(World,Land,M,Body,Site.RabbitLeg[0].To));
            };
            if (Warren::Recheck(Den.Phase,Remaining,Clear)) return false;
            if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_REBLOCK key=%u generation=%llu phase=%d clock=%.3f along=%.4f"),
                Site.Key,Site.ShelterGeneration,int(Den.Phase),Now,Along);
            return Halt();
        }
        // A blocked outward hop cannot pivot on airborne feet. Settle
        // here, then retry from this point with a fresh two-sided check.
        return Halt();
    }
    else if (Den.Phase==Step::Leave)
    {
        Site.FeedingCenter=Body;
        if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_EXIT key=%u generation=%llu clock=%.3f along=%.4f"),
            Site.Key,Site.ShelterGeneration,Now,At.Dot(Axis));
        Site.FeedAt=Now+1.8+2.*Unit(Site.Key^Site.Serial);
        return Reset();
    }
    if (Den.Phase==Step::Enter || Den.Phase==Step::Wait || Den.Phase==Step::Retry)
    {
        if (Guarded || Near) Den.QuietUntil=Now+Warren::Rest(Site.Key,Site.Serial);
        if (Now<Den.RetryAt) return false;
    }
    const auto Plan=Warren::Route(Den.Phase,At,Axis,Near,Local,Now,Den.QuietUntil);
    if (Plan.Action==Step::Free) return Moving && !Grazing ? Halt() : Reset();
    // The low entry starts with paws planted at the lip. A feeding
    // rabbit already airborne too close to it takes ordinary flight.
    if (Grazing && Plan.Action!=Step::Approach) return Reset();
    if (Plan.Action==Step::Retry)
    {
        if (Moving) return Halt();
        Den.RetryAt=Now+.35;
        return false;
    }
    if (Plan.Action==Step::Wait)
    {
        if (Audit && Den.Phase!=Step::Wait)
            UE_LOG(LogTemp,Display,TEXT("WILDS_HIDE key=%u generation=%llu clock=%.3f along=%.4f"),
                Site.Key,Site.ShelterGeneration,Now,At.Dot(Axis));
        Den.Phase=Step::Wait;
        return false;
    }
    FVector Goal=Body+100.*FVector(Plan.Delta.X,Plan.Delta.Y,0.);
    const bool Low=Plan.Action==Step::Enter || Plan.Action==Step::Leave;
    if (!DryLeg<true>(World,Land,Body,Goal) || (Low && !TorsoClear(World,Land,M,Body,Goal)))
    {
        const auto Response=Warren::Blocked(Den.Phase,Plan.Action,Moving);
        if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_OBSTRUCTION key=%u generation=%llu phase=%d plan=%d response=%d"),
            Site.Key,Site.ShelterGeneration,int(Den.Phase),int(Plan.Action),int(Response));
        if (Response==Warren::Obstruction::Escape) return Reset();
        if (Response==Warren::Obstruction::Stop) return Halt();
        // A flooded, occupied or obstructed exit is never a teleport.
        Den.RetryAt=Now+.75;
        return false;
    }
    const auto Yaw=Site.RabbitYaw(Now);
    auto& Leg=Site.RabbitLeg.IsEmpty()?Site.RabbitLeg.AddDefaulted_GetRef():Site.RabbitLeg[0];
    Leg.InitialDuck=float(Leg.Crouch(Now));
    Leg.From=Body;
    Leg.To=Goal;
    const double Listen=Warren::ListenBeforeFlight(Site.Key,
        Den.Phase==Step::Free && !Moving && Plan.Action==Step::Approach,Rush,Local);
    Leg.Duration=Low?.43f:.26f;
    Leg.StartYaw=float(Yaw);
    Leg.InitialLift=float(Lift);
    Leg.bFeeding=false;
    Leg.bLow=Low;
    Leg.bLeaving=Plan.Action==Step::Leave;
    Leg.Start=Now+Listen+Leg.FoldLead()+Leg.PivotLead();
    Site.bHold=false;
    Den.Phase=Plan.Action;
    Den.RetryAt=0.;
    ++Site.Serial;
    if (Plan.Action==Step::Enter)
        Den.QuietUntil=Leg.Start+Leg.Duration+Warren::Rest(Site.Key,Site.Serial);
    if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_WARREN key=%u id=%llu phase=%d clock=%.3f from=%s to=%s listen=%.3f grazing=%d"),
        Site.Key,uint64(M.Id),int(Den.Phase),Now,*Body.ToString(),*Goal.ToString(),Listen,int(Grazing));
    return true;
}

bool GuideRabbit(UWorld& World,const AIsland& Land,FWildSite& Site,double Now,
                 TConstArrayView<Walker> Players,SenseWork& Work,bool Audit)
{
    double Lift=0.;
    FVector Body=Site.RabbitPoint(Now,&Lift);
    ++Work.Positions;
    const FVector Eye=Body+FVector(0.,0.,17.+Lift);
    const auto Detect=[&](const Walker& Person,FVector At,bool Wary)
    {
        const Encounter Query{FVector::DistSquared2D(Person.Feet,At)*.0001,
                              (Person.Feet.Z-At.Z)*.01,Person.Speed,Person.StillFor};
        const Cue Signal=Notice(Rabbit,Query,Wary);
        if (Signal!=Cue::Sight) return Signal;
        ++Work.Traces;
        return World.LineTraceTestByObjectType(At,Person.Feet+FVector(0.,0.,148.),
            FCollisionObjectQueryParams(ECC_WorldStatic)) ? Cue::None : Signal;
    };
    TArray<Hare::XY,TInlineAllocator<4>> People;
    Cue Response=Cue::None;
    double Nearest=1.e20;
    for (const auto& Person:Players)
    {
        const Cue Signal=Detect(Person,Eye,Site.bAlarm);
        if (Signal==Cue::None) continue;
        const FVector Delta=(Person.Feet-Body)*.01;
        People.Add(Hare::XY{Delta.X,Delta.Y});
        if (Delta.SizeSquared2D()<Nearest) { Nearest=Delta.SizeSquared2D(); Response=Signal; }
    }
    const bool Near=!People.IsEmpty();
    const bool Changed=Near!=Site.bAlarm;
    const FWildBound* Old=Site.RabbitLeg.IsEmpty()?nullptr:&Site.RabbitLeg[0];
    const bool Moving=Old && Now<Old->Start+Old->Duration;
    if (Site.FeedAt<0.)
    {
        Site.FeedingCenter=Site.Origin;
        Site.FeedAt=Now+8.+7.*Unit(Site.Key);
    }
    if (Changed)
    {
        Site.Initial=float(Site.Alarm(Now));
        Site.AlarmEpoch=Now;
        Site.bAlarm=Near;
        Site.RetryAt=0.;
        if (!Near)
        {
            Site.FeedingCenter=Moving ? Old->To : Body;
            Site.FeedAt=Now+4.8+2.*Unit(Site.Key^Site.Serial);
        }
        Site.bHold=false;
        ++Site.Serial;
        if (Audit)
            UE_LOG(LogTemp,Display,TEXT("WILDS_ALARM kind=5 clock=%.3f target=%d from=%.3f cue=%d x=%.1f y=%.1f players=%d"),
                   Now,int32(Near),Site.Initial,int32(Response),Site.Origin.X,Site.Origin.Y,Players.Num());
    }
    if (Site.ShelterGeneration && Site.Den.Home.Id)
    {
        const auto Decision=GuideWarren(World,Land,Site,Now,Body,Lift,Players,Near,Moving,Audit);
        if (Decision.IsSet()) return Changed || *Decision;
    }
    if (Moving)
    {
        const auto Remaining=(Old->To-Body).GetSafeNormal2D();
        // Interrupt at the actual current pose if a person steps into the
        // path. A completed hop never pins the animal to its first stop.
        if (!Near || (!Old->bFeeding && Hare::Away(People,{Remaining.X,Remaining.Y})))
            return Changed;
    }
    if (!Near && Now<Site.FeedAt) return Changed;
    if (Now<Site.RetryAt) return Changed;
    if (!Moving && Old) Body=Old->To;

    const double Yaw=Site.RabbitYaw(Now);
    const auto Facing=FRotator(0.,Yaw,0.).Vector();
    FVector End=Body;
    int Attempts=0,Clear=0;
    if (Near)
    {
        const auto Variant=Site.Key^Coast::Scramble(Site.Serial);
        const auto Stride=Hare::Jink(Unit(Variant),Unit(Variant+1u));
        const auto Pick=Hare::Escape(People,{Facing.X,Facing.Y},[&](Hare::XY Step)
        {
            FVector Candidate=Body+FVector(Step.X*100.,Step.Y*100.,0.);
            if (!DryLeg(World,Land,Body,Candidate)) return false;
            if (End==Body) End=Candidate;
            return true;
        },Stride);
        Attempts=Pick.Attempts;
        Clear=Pick.Clear;
    }
    else
    {
        // Advance even on rejected ground so a fenced or wet direction
        // is not retried forever. This counter never changes identity.
        const auto Key=Coast::Scramble(Site.Key^Coast::Scramble(++Site.BrowseAttempt));
        const auto Climate=Land.ClimateAt(Now);
        const double Active=Activity(Rabbit,Climate.Elevation,Land.RainAt(Body,Now),
            Land.WindAt(Now).Size()+Land.GustAt(Body,Now),Site.Shelter);
        Site.FeedAt=Now+5.+6.*Unit(Key+7u)+5.*(1.-Active);
        if (Active<.12) return Changed;
        double Best=-1.;
        const FVector Prior=Old ? Old->From : Site.Origin;
        const auto& Home=Site.Den.Home;
        bool Resident=Home.Id && Site.ShelterGeneration!=0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // Keep voluntary grazing clear of the reserved root arch during
        // first growth. Do not interrupt a hop, alter escape or grant shelter.
        bool Reserved=false;
        if (Home.Id && !Resident && Verdant::Wildwood::ReviewLayer(TEXT("WarrenReserve")))
            if (const auto* Landscape=World.GetSubsystem<ULivingLandscape>())
                Reserved=Landscape->PendingArch(Land,Home.Id,Home.TreeId,Site.Key);
        if (Reserved)
        {
            Resident=true;
            if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_RESERVE key=%u event=%llu"),Site.Key,uint64(Home.Id));
        }
#endif
        Warren::Choices Options;
        if (Resident)
        {
            Hare::XY At,Axis;
            EntranceFrame(Land,Home,Body,At,Axis);
            Options=Warren::Graze(Key,At,Axis);
        }
        const int CountOptions=Resident?Options.Count:8;
        for (int I=0;I<CountOptions && Clear<2;++I)
        {
            const auto Step=Resident?Options.Hops[I]:Warren::Bite(Key,I);
            FVector Option=Body+FVector(Step.X*100.,Step.Y*100.,0.);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Reserved)
            {
                Hare::XY A,B,Axis;
                EntranceFrame(Land,Home,Body,A,Axis);
                EntranceFrame(Land,Home,Option,B,Axis);
                if (!Warren::ClearInstallation(A,B,Axis)) continue;
            }
#endif
            if (!Hare::FreshPatch(Metres(Option),Metres(Site.FeedingCenter),
                                  Metres(Site.Origin),Metres(Prior))) continue;
            if (Players.ContainsByPredicate([&](const Walker& Person)
                {return Detect(Person,Option+FVector(0.,0.,17.),false)!=Cue::None;})) continue;
            ++Attempts;
            if (!DryLeg(World,Land,Body,Option)) continue;
            const double Score=BrowseScore(Land,Option);
            if (Score<0.) continue;
            ++Clear;
            if (Score>Best) { End=Option; Best=Score; }
        }
        if (!Clear) return Changed;
    }

    if (!Clear && !Moving)
    {
        Site.RetryAt=Now+.18;
        if (Site.bHold) return Changed;
        Site.bHold=true;
        ++Site.Serial;
        if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_BLOCKED key=%u attempts=%d"),Site.Key,Attempts);
        return true;
    }
    Site.bHold=!Clear;
    const bool Listen=Near && Changed && !Moving && Nearest>6.25;
    auto& Next=Site.RabbitLeg.Num() ? Site.RabbitLeg[0] : Site.RabbitLeg.AddDefaulted_GetRef();
    Next.InitialDuck=float(Next.Crouch(Now));
    Next.From=Body;
    Next.To=End;
    Next.Start=Now+(Listen?.22:0.);
    Next.InitialLift=float(Lift);
    Next.Duration=Near ? .24f : .46f;
    Next.StartYaw=float(Yaw);
    Next.bFeeding=!Near;
    Next.bLow=false;
    Next.bLeaving=false;
    ++Site.Serial;
    if (Audit)
        UE_LOG(LogTemp,Display,TEXT("WILDS_BOUND key=%u serial=%u clock=%.3f escape=%d x=%.2f y=%.2f ax=%.2f ay=%.2f bx=%.2f by=%.2f choices=%d attempts=%d visitors=%d nearest=%.3f"),
            Site.Key,Site.Serial,Now,int32(Near),Site.Origin.X,Site.Origin.Y,
            Body.X,Body.Y,End.X,End.Y,Clear,Attempts,People.Num(),Near?FMath::Sqrt(Nearest):0.);
    return true;
}
}
