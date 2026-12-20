// Included only by WildExcursion.cpp to reuse the host's actual Trail,
// descent and carrier checks. This diagnostic never calls Add or Plan.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WildUnderstory.h"
#include "WildCoveUE.h"
#include "GameFramework/GameStateBase.h"
#include "../Hydrology/WaterQuery.h"
#include "../Verdant/Relics/BarkPathUE.h"
#endif

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// Sample this candidate through the same visitor anchors, clock, visibility
// and hearing rules as a foraging climber. No census or camera mutation.
bool UWildlifeWorld::WindfallCue(const AIsland& Land,uint64 Generation,FVector Body,
    bool Wary,int32& CueCode,double& Range,double& Speed,double& Now) const
{
    const auto* Animals=Host.Get();
    auto* World=GetWorld();
    if (!IsInGameThread() || !Animals || !Animals->HasAuthority() || Animals->Island!=&Land ||
        !World || Land.GetWorld()!=World || !World->GetGameState() || Land.GetNetMode()!=NM_Standalone ||
        !Generation || Generation!=ShelterLease.Active || !Animals->SheltersCurrent() ||
        Animals->Census.World!=Land.WorldId || Body.ContainsNaN()) return false;
    Now=World->GetGameState()->GetServerWorldTimeSeconds();
    auto* PC=World->GetFirstPlayerController();
    APawn* Pawn=PC ? PC->GetPawn() : nullptr;
    if (!IsValid(Pawn) || Animals->Visitors.Num()!=1) return false;
    const auto& Visitor=Animals->Visitors[0];
    if (Visitor.Pawn.Get()!=Pawn || Now<Visitor.Since) return false;
    const auto Feet=Pawn->GetNavAgentLocation();
    Speed=Pawn->GetVelocity().Size2D()*.01;
    Range=FVector::Dist2D(Feet,Body)*.01;
    if (Feet.ContainsNaN() || !FMath::IsFinite(Speed) || !FMath::IsFinite(Range)) return false;
    const bool Still=Wilds::StillAtAnchor(Speed,.0001*FVector::DistSquared(Visitor.Anchor,Feet));
    const Wilds::Encounter Sample{Range*Range,(Feet.Z-Body.Z)*.01,Speed,Still?Now-Visitor.Since:0.};
    const auto Cue=Wilds::Notice(Wilds::Squirrel,Sample,Wary);
    const bool Blocked=Cue==Wilds::Cue::Sight && World->LineTraceTestByObjectType(
        Body,Feet+FVector(0.,0.,148.),FCollisionObjectQueryParams(ECC_WorldStatic));
    CueCode=Wilds::Perceived(Cue,Blocked)?int32(Cue):0;
    return true;
}
#endif

#if WITH_EDITOR
bool UWildlifeWorld::InspectWindfall(const AIsland& Land,
    const Verdant::Relics::FirstGrowth::Candidates& Sites,const Verdant::Relics::Bodies::FHost& Stage,
    uint64 Ticket,TFunctionRef<bool(double,double,double)> Ground,TFunctionRef<bool()> Rights,
    TFunctionRef<void(const Verdant::Relics::Survivor::Pair&,int32,const FTransform&)> Observe) const
{
#if UE_BUILD_DEVELOPMENT
    namespace R=Verdant::Relics;
    namespace S=Verdant::Relics::Survivor;
    namespace Wood=Verdant::Relics::BarkPath;
    namespace E=Wilds::Excursion;
    namespace US=Wilds::Understory;
    if (!IsInGameThread() || !FParse::Param(FCommandLine::Get(),TEXT("WildsAudit")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("PineWindfall"))) return false;
    const auto Refuse=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Display,TEXT("WILDS_WINDFALL pass=0 stage=%s ticket=%llu"),Reason,Ticket);
        return false;
    };
    auto* Scene=GetWorld();
    const auto* Animals=Host.Get();
    const auto* Valley=Land.ReadyValley();
    const auto* Stand=Land.ReadyCanopy();
    auto* Trees=Land.WildwoodCarrier();
    const auto Map=Land.GetActorTransform();
    const auto WorldId=Land.WorldId;
    const auto FrameCurrent=[&]()
    {
        return IsValid(Scene) && Scene==Land.GetWorld() && Land.GetNetMode()==NM_Standalone &&
            Land.HasAuthority() && Land.Ready && Land.WorldId==WorldId && WorldId.IsValid() &&
            Land.Recipe.Version==8 && Land.Recipe.ForestVersion==2 && Land.Recipe.Seed==204 &&
            Land.Digest==0x845b1ddbu && Land.GetActorTransform().Equals(Map,.00001) &&
            Map.GetScale3D().Equals(FVector::OneVector,.00001) && Map.GetUnitAxis(EAxis::Z).Z>.999999 &&
            Valley && Valley==Land.ReadyValley() && Stand && Stand==Land.ReadyCanopy() &&
            IsValid(Trees) && Land.WildwoodCarrier()==Trees && Trees->GetOwner()==&Land &&
            Trees->IsRegistered() && Trees->IsQueryCollisionEnabled() && Trees->GetStaticMesh()==Land.Spruce &&
            IsValid(Animals) && Host.Get()==Animals && Animals->HasAuthority() && Animals->Island.Get()==&Land &&
            Animals->bUnderstory && Animals->SurveyForestVersion==2 && Animals->Shelters.IsValid() &&
            Animals->Census.World==WorldId && Animals->Census.Revision==Land.AuthoredRevision &&
            Animals->Census.Terrain==Land.Digest && Animals->Census.Recipe==Land.Recipe.Version &&
            Ticket && ShelterLease.Active==Ticket && Ticket>Sites.Token && Stage.HostIsland.Get()==&Land &&
            Stage.Generation==Ticket && Stage.Receipt==S::Receipt && R::Bodies::Trial3303::Selected && Rights();
    };
    if (!FrameCurrent() || !Scene->GetGameState() || !Stage.Current(Ticket)) return Refuse(TEXT("frame"));
    const E::Trail Path{*Scene,Land,Scene->GetGameState()->GetServerWorldTimeSeconds(),nullptr};
    int32 Index=INDEX_NONE;
    FTransform Actual;
    const auto LivePair=[&](const S::Pair& P,const R::FirstGrowth::Candidates& Packet)
    {
        if (&Packet!=&Sites || !FrameCurrent() || Ticket!=P.Generation || P.Fallen.Id!=S::SpruceLog ||
            P.Fallen.Code!=R::Uprooted || P.Fallen.Neighbour!=P.Standing.Id || P.Standing.Form!=101 ||
            P.Standing.Id!=876185976927ull || P.Fallen.Token!=Sites.Token) return false;
        const auto Body=R::NurseLog::Locate(Stage,P.Fallen.Id,R::Uprooted);
        if (!Body || Body->Pose!=P.Fallen.Bed.Pose ||
            !R::Bodies::Installed(Body->Component,Body->Instance,R::Uprooted,Body->Pose)) return false;
        const auto& Root=P.Standing;
        const FTransform Expected=FTransform(FRotator(0.,Root.Yaw,0.),
            FVector(Root.X,Root.Y,Root.Z)*100.,FVector(Root.Scale))*Map;
        // Match exactly one registered root, including yaw. A reused
        // item number or a decorative tree with the same XY is insufficient.
        int32 Found=INDEX_NONE;
        FTransform Pose;
        for (int32 I:Trees->GetInstancesOverlappingSphere(Expected.GetLocation(),150.f,true))
        {
            FTransform Item;
            if (!Trees->GetInstanceTransform(I,Item,true) || !Item.IsValid()) return false;
            if (!Item.GetLocation().Equals(Expected.GetLocation(),.1)) continue;
            if (Found!=INDEX_NONE || !Item.GetRotation().Equals(Expected.GetRotation(),.0001) ||
                !Item.GetScale3D().Equals(Expected.GetScale3D(),.0001)) return false;
            Found=I;
            Pose=Item;
        }
        if (Found==INDEX_NONE || !E::Live(*Trees,Found,Pose)) return false;
        if (Index==INDEX_NONE) {Index=Found;Actual=Pose;}
        return Found==Index && Actual.Equals(Pose,.001);
    };
    const auto Pair=S::Resolve(*Valley,*Stand,Sites,S::SpruceLog,Ticket,Ground,LivePair);
    if (!Pair) return Refuse(TEXT("pair"));
    const auto Current=[&](const S::Pair& P){
        return FrameCurrent() && P==*Pair && S::Current(*Valley,*Stand,Sites,P,Ground,LivePair);
    };
    const auto& Stem=Pair->Standing;
    const FVector Base=Actual.GetLocation();
    const uint32 Salt=Wilds::Scramble(Land.Digest^uint32(Land.Recipe.Seed)^0x72a5b8d1u);
    const uint32 Key=Wilds::Site(Salt,Land.Recipe.Version,Wilds::Squirrel,
        int(Stem.Id&65535),int((Stem.Id>>16)&65535));
    const uint32 MemberId=Wilds::Member(Key,0);
    if (Key!=4065573845u || MemberId!=2624965040u) return Refuse(TEXT("identity"));
    int32 Population=0;
    for (const auto& Resident:Animals->Census.Sites)
    {
        if (Resident.Kind>=Wilds::Count || Resident.Key==Key ||
            !US::Spaced(Wilds::Squirrel,US::Balance(Land.Digest)[2].SpacingM,Wilds::Species(Resident.Kind),
                       FVector::DistSquared2D(Base,Resident.Origin)*.0001)) return Refuse(TEXT("spacing"));
        if (Resident.Kind==Wilds::Squirrel) ++Population;
        for (int32 I=0;I<Wilds::Catalogue[Resident.Kind].Group;++I)
            if (Wilds::Member(Resident.Key,I)==MemberId) return Refuse(TEXT("member"));
    }
    const auto Soil=Confluence::At(Land,Base);
    const auto Conditions=Wilds::Cove::Habitat(Land,Base,Trees);
    if (Population!=38 || Soil.World!=WorldId || Soil.Body!=Confluence::EBody::Dry ||
        FMath::Abs(Soil.BedM*100.-Base.Z)>12. || !Conditions || !US::Fits(Wilds::Squirrel,*Conditions))
        return Refuse(TEXT("survey"));
    bool Neighbour=false;
    for (int32 I:Trees->GetInstancesOverlappingSphere(Base,760.f,true))
    {
        if (I==Index) continue;
        FTransform Other;
        if (!Trees->GetInstanceTransform(I,Other,true)) return Refuse(TEXT("stand"));
        const double D=FVector::Dist2D(Base,Other.GetLocation());
        if (D<150.) return Refuse(TEXT("crowded"));
        if (D<=760. && E::Live(*Trees,I,Other)) Neighbour=true;
    }
    // The same broad lower-bole check used at survey time. The carrier
    // is included again in EVERY motion sweep below, even at the grip.
    FCollisionQueryParams SurveyParams;
    SurveyParams.AddIgnoredComponent(Trees);
    if (!Neighbour || Scene->SweepTestByObjectType(Actual.TransformPosition({4.,-2.,66.}),
        Actual.TransformPosition({4.,-2.,128.}),FQuat::Identity,
        FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(39.f),SurveyParams))
        return Refuse(TEXT("bole"));
    Wood::FReport Proof;
    if (!Wood::Check(Stage,*Pair,Current,Proof)) return Refuse(TEXT("bark"));
    // Catch over the measured upper bark, never the contact keel.
    const auto& Pose=Pair->Fallen.Bed.Pose;
    const auto Location=[&](R::Point Q){return Map.TransformPosition(100.*FVector(Q.X,Q.Y,Q.Z));};
    constexpr double X=322.5;
    const auto Pad=Location(Wood::Datum(Pose,X,Wood::Middle));
    const auto Along=Location(Wood::Datum(Pose,X+1.,Wood::Middle))-Pad;
    const auto Side=Location(Wood::Datum(Pose,X,Wood::Middle+1.))-Pad;
    const auto Normal=(Along^Side).GetSafeNormal();
    const double RangeCm=FVector::Dist2D(Base,Pad);
    if (Normal.Z<.935 || !E::Pair(RangeCm,RangeCm))
        return Refuse(TEXT("range"));
    // Preserve the actual branch-aware first grip, including alarm
    // escapes around it. Do not rotate either tree to aid the approach.
    const double Heading=US::Turn*Wilds::Unit(Key);
    const auto Aim=Map.TransformVectorNoScale(FVector(FMath::Cos(Heading),FMath::Sin(Heading),0.));
    const auto Grip=US::FirstGrip(Key,E::Bearing(Actual,Aim),true);
    const auto Lane=[&](bool Far)
    {
        FVector End=Location(Pose.At(.01*(X+(Far?74.:-74.)),-.82));
        if (!Grip || !Path.Dry(End)) return Refuse(TEXT("grip"));
        const auto Low=E::Portal(E::Bearing(Actual,End-Base),*Grip);
        if (!Low) return Refuse(TEXT("portal"));
        FWildClimb Leg;
        Leg.Tree=Actual;
        Leg.bSharedTrunk=true;
        FVector First=Base+E::Radial(Actual,Low->Angle)*(126.*Actual.GetScale3D().X);
        if (!Path.Dry(First) || !E::ClearDescent(Path,Leg,*Grip,*Low) ||
            !E::ClearDescent(Path,Leg,*Low,*Grip) || !Path.CanRise(Leg,*Low) ||
            !Path.Pass(First,End) || !Path.Pass(End,First)) return Refuse(TEXT("approach"));
        const int32 Steps=FMath::CeilToInt(FVector::Dist2D(First,End)/24.);
        if (Steps<2 || Steps>44) return Refuse(TEXT("steps"));
        const auto Dir=(End-First).GetSafeNormal2D();
        const auto LiftOff=(Pad-End).GetSafeNormal2D();
        FCollisionObjectQueryParams Query;
        Query.AddObjectTypesToQuery(ECC_WorldStatic);
        Query.AddObjectTypesToQuery(ECC_Pawn);
        int32 Sweeps=0;
        const auto ClearBody=[&](FVector A,FVector B,double Radius)
        {
            ++Sweeps;
            return !Scene->SweepTestByObjectType(A,B,FQuat::Identity,Query,FCollisionShape::MakeSphere(float(Radius)));
        };
        // A union of enclosing discs covers each entire 24 cm floor chord.
        // It ends at the takeoff. No installed rights are subtracted.
        FWildFoothold Begin,ReturnFoot,Launch,Previous,PreviousBack;
        double MinGapM=TNumericLimits<double>::Max();
        const double Span=.5*FVector::Dist2D(First,End)/Steps;
        for (int32 J=0;J<=Steps;++J)
        {
            const auto Point=FMath::Lerp(First,End,double(J)/Steps);
            FWildFoothold Next,Reverse;
            if (!Path.PlantFeet(Point,Dir,Next) || !Path.PlantFeet(Point,-Dir,Reverse))
                return Refuse(TEXT("pads"));
            if (!J) {Begin=Next;ReturnFoot=Reverse;}
            else
            {
                const auto Mid=Map.InverseTransformPosition(FMath::Lerp(First,End,(J-.5)/Steps))*.01;
                const double Radius=.12+.01*Span;
                const auto Gap=S::Margin(Sites,*Pair,Mid.X,Mid.Y,Radius);
                if (!Gap || *Gap<=0. || !Ground(Mid.X,Mid.Y,Radius) ||
                    !ClearBody(Previous.Body,Next.Body,5.)) return Refuse(TEXT("floor"));
                if (!ClearBody(Reverse.Body,PreviousBack.Body,5.)) return Refuse(TEXT("floor_return"));
                MinGapM=FMath::Min(MinGapM,*Gap);
            }
            Previous=Next;
            PreviousBack=Reverse;
        }
        FWildFoothold Back;
        if (!Path.PlantFeet(End,LiftOff,Launch) || !Path.PlantFeet(End,-LiftOff,Back) ||
            !ClearBody(Previous.Body,Launch.Body,5.) || !ClearBody(Back.Body,PreviousBack.Body,5.) ||
            !Path.ClearArc(E::OnBark(Leg,*Low),Begin.Body,14.,8) ||
            !Path.ClearArc(ReturnFoot.Body,E::OnBark(Leg,*Low),14.,8)) return Refuse(TEXT("launch"));
        // Add actual Pawn checks to both directions of the dry grip path.
        auto Last=E::OnBark(Leg,*Grip);
        for (int32 I=1;I<=8;++I)
        {
            const auto P=E::OnBark(Leg,Wilds::Bark::Between(*Grip,*Low,I*.125));
            if (!ClearBody(Last,P,5.)) return Refuse(TEXT("descent"));
            Last=P;
        }
        const FVector Exit=Last;
        for (int32 I=1;I<=8;++I)
        {
            const auto A=E::At(double(I),8.,14.);
            const auto P=FMath::Lerp(Exit,Begin.Body,A.Travel)+FVector(0.,0.,A.Lift);
            if (!ClearBody(Last,P,5.)) return Refuse(TEXT("drop"));
            Last=P;
        }
        // The hind toes are 5.1 cm behind the centre, the fore toes 8.2 cm
        // ahead. On a terrain seam the opposite stance can fit another plane.
        Last=ReturnFoot.Body;
        for (int32 I=1;I<=8;++I)
        {
            const auto A=E::At(double(I),8.,14.);
            const auto P=FMath::Lerp(ReturnFoot.Body,Exit,A.Travel)+FVector(0.,0.,A.Lift);
            if (!ClearBody(Last,P,5.)) return Refuse(TEXT("rise"));
            Last=P;
        }
        for (int32 I=1;I<=8;++I)
        {
            const auto P=E::OnBark(Leg,Wilds::Bark::Between(*Low,*Grip,I*.125));
            if (!ClearBody(Last,P,5.)) return Refuse(TEXT("ascent"));
            Last=P;
        }
        for (double Sign:{-1.,1.})
        for (double Depth:{-5.1,8.2})
        for (double Width:{-3.38,3.38})
        {
            const auto Toe=Location(Wood::Datum(Pose,X+Sign*Depth,Wood::Middle+Sign*Width));
            if (FMath::Abs((Toe-Pad)|Normal)>.001 || !ClearBody(Toe+Normal*1.6,Toe+Normal*3.,.5))
                return Refuse(TEXT("toe"));
        }
        // Enclose each ballistic arc in world Z with its exact chord sag.
        constexpr int32 Segments=16;
        constexpr double H=14., RadiusCm=5.+H/(Segments*Segments);
        const FVector Catch=Pad+FVector(0.,0.,6.4/Normal.Z);
        const auto Jump=[&](FVector From,FVector To)
        {
            FVector A=From;
            for (int32 I=1;I<=Segments;++I)
            {
                const double T=double(I)/Segments;
                const auto P=FMath::Lerp(From,To,T)+FVector(0.,0.,4.*H*T*(1.-T));
                if (!ClearBody(A,P,RadiusCm+.0001)) return false;
                A=P;
            }
            return true;
        };
        if (!Jump(Launch.Body,Catch)) return Refuse(TEXT("flight"));
        if (!Jump(Catch,Back.Body)) return Refuse(TEXT("flight_return"));
        // The authored push starts and ends at rest on different planes.
        // Keep this additional read separate from the symmetric escape checks.
        if (Far)
        {
            const auto FloorPoint=Location(Pose.At(3.965,-.82));
            const auto BedUp=(Location(Pose.At(3.965,-.82,1.))-FloorPoint).GetSafeNormal();
            if (BedUp.Z<.99999) return Refuse(TEXT("far_tilt"));
            for (double Dx:{-.36,0.,.36})
            for (double Dy:{-.36,0.,.36})
            {
                const auto Nominal=Location(Pose.At(3.965+Dx,-.82+Dy));
                auto ActualFloor=Nominal;
                if (!Path.Dry(ActualFloor) || !ActualFloor.Equals(Nominal,.01))
                    return Refuse(TEXT("far_bed"));
            }
            // In log axes the last 1/16 of push and first 1/16 of landing
            // are constant-acceleration ramps. Only horizontal braking ends
            // here. The compression then recovers perpendicular to the bed.
            constexpr double AirTime=.40, RunUp=.224/16., Brake=.128/16.;
            const FVector Gravity(0.,0.,-981.);
            const auto Finish=FloorPoint+FVector(0.,0.,6.4/BedUp.Z);
            const auto Delta=Finish-Catch;
            const auto Solve=[&](double Cushion)
            {
                return (Delta-Gravity*(.5*AirTime*(AirTime+Cushion)))/(AirTime+.5*(RunUp+Cushion));
            };
            const auto Vxy=Solve(Brake);
            const auto Velocity=Vxy+BedUp*((Solve(0.)-Vxy)|BedUp);
            const auto Air=Catch+Velocity*(.5*RunUp);
            const auto Touch=Air+Velocity*AirTime+Gravity*(.5*AirTime*AirTime);
            const auto Compressed=Touch+(Velocity+Gravity*AirTime)*(.5*Brake);
            const auto Brace=Catch+Along.GetSafeNormal()*1.04-Normal*1.15;
            const auto Coil=Catch-Normal*1.13;
            if (!ClearBody(Catch,Brace,5.) || !ClearBody(Brace,Catch,5.) ||
                !ClearBody(Catch,Coil,5.) || !ClearBody(Coil,Catch,5.) ||
                !ClearBody(Catch,Air,5.)) return Refuse(TEXT("brace"));
            auto ArcStart=Air;
            constexpr double Dt=AirTime/Segments;
            for (int32 I=1;I<=Segments;++I)
            {
                const double T=I*Dt;
                const auto ArcEnd=Air+Velocity*T+Gravity*(.5*T*T);
                if (!ClearBody(ArcStart,ArcEnd,5.0001+981.*Dt*Dt/8.)) return Refuse(TEXT("spring"));
                ArcStart=ArcEnd;
            }
            if (!ClearBody(Touch,Compressed,5.) || !ClearBody(Compressed,Finish,5.) ||
                !ClearBody(Finish,Back.Body,5.)) return Refuse(TEXT("touchdown"));
        }
        if (!Current(*Pair) || !E::Live(*Trees,Index,Actual)) return Refuse(TEXT("changed"));
        if (Far)
        {
            UE_LOG(LogTemp,Display,TEXT("WILDS_SPRING pass=1 ticket=%llu log=%llu low=%.6f steps=%d gap_m=%.6f extra_sweeps=%d"),
                Ticket,uint64(Pair->Fallen.Id),Low->Angle,Steps,MinGapM,Sweeps);
            return true;
        }
        UE_LOG(LogTemp,Display,TEXT("WILDS_WINDFALL pass=1 diagnostic=1 ticket=%llu tree=%llu log=%llu candidate=%u member=%u existing=%d low=%.6f range_cm=%.4f steps=%d gap_m=%.6f levels=%d error_cm=%.5f normal=%.6f extra_sweeps=%d"),
            Ticket,uint64(Stem.Id),uint64(Pair->Fallen.Id),Key,MemberId,Population,Low->Angle,
            RangeCm,Steps,MinGapM,Proof.Levels,Proof.ErrorCm,Proof.NormalZ,Sweeps);
        return true;
    };
    if (!Lane(false)) return false;
    if (!FParse::Param(FCommandLine::Get(),TEXT("PineSpring"))) return true;
    if (!Lane(true)) return false;
    Observe(*Pair,Index,Actual);
    return true;
#else
    return false;
#endif
}
#endif
