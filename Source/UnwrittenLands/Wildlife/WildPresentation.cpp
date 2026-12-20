#include "LivingWilds.h"
#include "WildStag.h"
#include "WildPine.h"
#include "WildFooting.h"
#include "Engine/SkeletalMesh.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WildTracksUE.h"
#include "WildBrushWalk.h"
#endif
#include "WildMotion.h"
#include "WildAwareness.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Materials/MaterialInterface.h"

struct FWildPatch
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TWeakObjectPtr<UAudioComponent> Voice;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Wilds::Tracks::LocalSign Sign;
#endif
    Wilds::Skin Skin;
    FResidentPine Pine;
    FResidentRabbit Bunny;
    uint32 Key=0;
    FName SpeciesName;
    TArray<FWildSubject> Last;
    double Next=0.;
    int LastCall=INDEX_NONE;
#if WITH_EDITOR
    uint32 Reviewed=0;
#endif
#if !UE_SERVER
    bool bStag=false;
#endif
};

struct FWildPresentation
{
    TArray<FWildPatch> Patches;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FWildBrushWalk Brush;
#endif
#if !UE_SERVER
    FWildStagTrial Stag;
#endif
    double Report=0.;
    int Frames=0,Calls=0,PeakVertices=0,PeakGroups=0;
    double PeakMs=0.;
    int PeakCreated=0;
    int FishChecks=0,InvalidFish=0;
    double MinClearance=1.e10,MinImmersion=1.e10;
    uint32 Digest=0;
    int Revision=0,Recipe=0;
    double DrawSeconds=0.;
    double ShapeSeconds=0.,CreateSeconds=0.,UpdateSeconds=0.,OtherSurfaceSeconds=0.;
    double ComponentSeconds=0.,ValidationSeconds=0.;
    int SectionsNew=0,SectionsUpdated=0;
};

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
void ALivingWilds::ClearFeeding(uint64 Generation)
{
    if (Presentation && Generation==Presentation->Brush.Generation) Presentation->Brush.Clear();
    if (Presentation && Generation)
        for (auto& Patch:Presentation->Patches)
            if (Patch.Sign.Generation==Generation) Patch.Sign.Clear();
}

bool ALivingWilds::InspectFeeding(int32 Index,const APlayerController& PC,const FVector& Eye)
{
    if (!Presentation || DisplayWorld!=Census.World || !Census.Sites.IsValidIndex(Index) ||
        !Presentation->Patches.IsValidIndex(Index) || !SheltersCurrent()) return false;
    const auto& Patch=Presentation->Patches[Index];
    const auto& S=Census.Sites[Index];
    return Patch.Key==S.Key && Wilds::Tracks::AtEye(Patch.Sign,S,*this,PC,Eye);
}
#endif

bool ALivingWilds::ReadRegions(TArray<FWildRegion>& Out) const
{
    Out.Reset();
    const auto* Clock=GetWorld()->GetGameState();
    if (!HasAuthority() || !Clock || !IsValid(Island) || !Island->Ready || !Census.World.IsValid() ||
        Census.World!=Island->WorldId || Census.Terrain!=Island->Digest ||
        Census.Revision!=Island->AuthoredRevision || Census.Recipe!=Island->Recipe.Version) return false;
    for (int32 I=0;I<Census.Sites.Num();++I)
    {
        const auto& Site=Census.Sites[I];
        if (!Wilds::LiveSpecies(Site.Kind)) continue;
        const auto& Info=Wilds::Catalogue[Site.Kind];
        auto& R=Out.AddDefaulted_GetRef();
        R.Id=FGuid(Wilds::HabitatVersion,uint32(Census.Recipe),uint32(Site.Kind),Site.Key);
        R.World=Census.World;
        R.Terrain=Census.Terrain;
        R.Serial=Site.Serial;
        R.Center=Site.Kind==Wilds::Rabbit ? Site.RabbitPoint(Clock->GetServerWorldTimeSeconds()) : Site.Origin;
        if (Site.Kind==Wilds::Squirrel) R.Center=Wilds::SquirrelPoint(Site,Clock->GetServerWorldTimeSeconds());
        if (Site.Kind==Wilds::Deer) R.Center=Wilds::HerdCenter(Site,Clock->GetServerWorldTimeSeconds());
        R.RadiusCm=Wilds::ReachCm[Site.Kind];
        R.Clock=Clock->GetServerWorldTimeSeconds();
        R.HearingCm=Info.HearRange*100.;
        R.bAlarm=Site.bAlarm;
        R.Members=Info.Group;
        if (Presentation && DisplayWorld==Census.World && Presentation->Patches.IsValidIndex(I))
        {
            const auto& Group=Presentation->Patches[I];
            // A resident proxy is not evidence of rendering or GPU readiness.
            bool Drawn=(Group.Mesh.IsValid() && Group.Mesh->IsVisible()) || Group.Pine.Visible() || Group.Bunny.Visible();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            Drawn|=Presentation->Brush.Draws(Group.Mesh.Get());
#endif
            R.bCovered=Group.Key==Site.Key && Drawn && Group.Last.Num()==R.Members;
        }
    }
    return true;
}

void ALivingWilds::Release()
{
    if (auto* View=GetWorld()->GetSubsystem<UWildlifeWorld>())
    {
        ++View->PresentationSerial;
        View->Source.Reset();
        View->Presented.Reset();
    }
    if (Presentation)
    {
#if !UE_SERVER
        Presentation->Stag.Clear();
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Presentation->Brush.Clear();
#endif
        for (auto& Patch:Presentation->Patches)
        {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            Patch.Sign.Clear();
#endif
            Patch.Pine.Clear();
            Patch.Bunny.Clear();
            if (auto* V=Patch.Voice.Get()) V->DestroyComponent();
            if (auto* M=Patch.Mesh.Get()) M->DestroyComponent();
        }
        Presentation.Reset();
    }
    DisplayWorld.Invalidate();
}

void ALivingWilds::Draw(double Now)
{
    using namespace Wilds;
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("WildsAudit"));
    TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Wilds_Present,Audit);
    const double Start=FPlatformTime::Seconds();
    auto* View=GetWorld()->GetSubsystem<UWildlifeWorld>();
    if (!View || !Palette || !Palette->Surface)
    {
        if (Presentation) for (auto& Patch:Presentation->Patches)
        {
            Patch.Pine.Clear();
            Patch.Bunny.Clear();
        }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Presentation)
        {
            Presentation->Brush.Clear();
            for (auto& Patch:Presentation->Patches) Patch.Sign.Clear();
        }
#endif
#if !UE_SERVER
        if (Presentation)
        {
            auto& StagCache=Presentation->Stag;
            if (Presentation->Patches.IsValidIndex(StagCache.Slot))
                Presentation->Patches[StagCache.Slot].Next=0.;
            StagCache.Clear();
        }
#endif
        return;
    }
    if (Presentation && (Presentation->Digest!=Census.Terrain || Presentation->Revision!=Census.Revision ||
        Presentation->Recipe!=Census.Recipe || Presentation->Patches.Num()!=Census.Sites.Num() ||
        Presentation->Patches.ContainsByPredicate([&](const FWildPatch& Group)
        {
            const auto Index=&Group-Presentation->Patches.GetData();
            return Group.Key!=Census.Sites[Index].Key;
        })))
    {
        Release();
        DisplayWorld=Census.World;
    }
    if (View->Source.Get()!=Island.Get()) ++View->PresentationSerial;
    View->Source=Island;
    View->Presented.Reset();
    TArray<FVector,TInlineAllocator<4>> Ears;
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if (const auto* PC=It->Get(); PC && PC->IsLocalController() && PC->PlayerCameraManager)
            Ears.Add(PC->PlayerCameraManager->GetCameraLocation());
    if (!Presentation) Presentation=MakeShared<FWildPresentation>();
    auto& Cache=*Presentation;
    Cache.Digest=Census.Terrain;
    Cache.Revision=Census.Revision;
    Cache.Recipe=Census.Recipe;
    Cache.Patches.SetNum(Census.Sites.Num());
#if !UE_SERVER
    const int32 Previous=Cache.Stag.Slot;
    Cache.Stag.Select(*this,Census,Ears,Now,Palette->CoastalLeader.ToSoftObjectPath());
    if (Previous!=Cache.Stag.Slot)
    {
        // Rebuild both affected sections on this pulse, even at far cadence.
        if (Cache.Patches.IsValidIndex(Previous)) Cache.Patches[Previous].Next=0.;
        if (Cache.Patches.IsValidIndex(Cache.Stag.Slot)) Cache.Patches[Cache.Stag.Slot].Next=0.;
    }
#endif
    const auto Sky=Island->ClimateAt(Now);
    const FVector Wind=FVector(Island->WindAt(Now),0.).GetClampedToMaxSize(40.);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    bool PlacedSign=false;
    const int32 Fit=WalkCase && BrushIndex!=INDEX_NONE && Ears.Num()==1 && SheltersCurrent()
        ? BrushIndex : INDEX_NONE;
    if (Cache.Brush.Generation && Fit==INDEX_NONE) Cache.Brush.Clear();
#endif
    int Submitted=0,Vertices=0,Voices=0,Created=0;
    double PoseSeconds=0.,SurfaceSeconds=0.,VoiceSeconds=0.;
    double BuildShapes=0.,CreateSections=0.,UpdateSections=0.;
    int NewSections=0,Updates=0;
    double RegisterSeconds=0.,CheckSeconds=0.;
    int SlowKind=INDEX_NONE,SlowVertices=0;
    double SlowSurface=0.;
    for (int I=0;I<Census.Sites.Num();++I)
    {
        const auto& S=Census.Sites[I];
        if (!LiveSpecies(S.Kind)) continue;
        const auto Type=Species(S.Kind);
        const auto& Info=Catalogue[Type];
        auto& Patch=Cache.Patches[I];
        Patch.Key=S.Key;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (S.FeedingSite || Patch.Sign.Generation)
        {
            double RangeSq=UE_DOUBLE_BIG_NUMBER;
            for (const FVector& Eye:Ears)
                RangeSq=FMath::Min(RangeSq,FVector::DistSquared(Eye,S.Origin));
            if (Patch.Sign.Due(S,RangeSq,Now) && !PlacedSign)
            {
                // At most one new nine-point survey per frame. One cached
                // section per admitted den. Never a subject or collider.
                TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Wilds_FeedingSign,Audit);
                const double Begin=Audit ? FPlatformTime::Seconds() : 0.;
                PlacedSign=true;
                if (Patch.Sign.Create(*this,*Island,S,Palette->Surface.Get(),Now,Audit)) ++Created;
                if (Audit) RegisterSeconds+=FPlatformTime::Seconds()-Begin;
            }
        }
#endif
        double Distance=1.e10;
        FVector Interest=Type==Rabbit ? S.RabbitPoint(Now) : Type==Deer ? HerdCenter(S,Now) : S.Origin;
        if (Type==Squirrel) Interest=SquirrelPoint(S,Now);
        if (Type==Thrush && S.FlightTime>0.f)
            Interest=Motion(*Island,S,0,Now,1.,0.,Wind).Position;
        // Use the travelling flock for close/distant update cadence.
        // A central bird is within the group's draw and hearing margin.
        if (Type==Gull)
        {
            const auto Lead=Seabird(S.Key,2,Now);
            Interest+=S.Forward*Lead.Along+FVector(-S.Forward.Y,S.Forward.X,0.)*Lead.Across;
        }
        for (const auto& Ear:Ears) Distance=FMath::Min(Distance,FVector::Distance(Ear,Interest)*.01);
        // A feeding site can lie beyond the draw boundary even while a
        // shoal member swims toward the observer. Use the nearest live
        // horizontal position for fade and cadence. No extra water probes.
        TArray<Drift,TInlineAllocator<4>> Trips;
        if (Type==Trout && Distance<=Info.DrawRange+.01*ReachCm[Trout])
        {
            const FVector Right(-S.Forward.Y,S.Forward.X,0.);
            Distance=1.e10;
            for (int Fish=0;Fish<Info.Group;++Fish)
            {
                const auto& Trip=Trips.Add_GetRef(TroutTrip(S,Fish,Now));
                const FVector AtFish=S.Origin+S.Forward*Trip.Along+Right*Trip.Across;
                for (const auto& Ear:Ears)
                    Distance=FMath::Min(Distance,FVector::Distance(Ear,AtFish)*.01);
            }
        }
        const double Margin=Type==Gull ? 35. : .01*ReachCm[Type];
        const bool Audible=Info.HearRange>0. && Distance<Info.HearRange+Margin &&
            GetWorld()->AllowAudioPlayback() && Island->Ambience>0.f;
        auto* Voice=Patch.Voice.Get();
        if (Voice && !Audible && Voice->IsPlaying()) Voice->Stop();
        auto* Mesh=Patch.Mesh.Get();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Fit==I)
        {
            Patch.Next=0.;
            if (!(Distance<=12.)) Cache.Brush.Clear();
        }
#endif
        if (Distance>Info.DrawRange && !Audible)
        {
            if (Type==Squirrel) Patch.Pine.Clear();
            if (Type==Rabbit) Patch.Bunny.Clear();
            if (Mesh && Mesh->IsVisible()) Mesh->SetVisibility(false);
            Patch.Next=0.;
            continue;
        }
        if (Now>=Patch.Next)
        {
            if (Patch.SpeciesName.IsNone()) Patch.SpeciesName=FName(UTF8_TO_TCHAR(Info.Name));
            const FWildMarkings Default;
            auto* Markings=Palette->Species.Find(Patch.SpeciesName);
            const auto& Style=Markings ? *Markings : Default;
            const float Gain=Island->Ambience*FMath::Clamp(Style.CallGain,0.f,1.f);
            const FVector WeatherPoint=(Type==Deer || Type==Squirrel) ? Interest : S.Origin;
            const double Gust=Island->GustAt(WeatherPoint,Now);
            const double Rain=Island->RainAt(WeatherPoint,Now);
            const double ActivityLevel=Activity(Type,Sky.Elevation,Rain,Wind.Size()+Gust,S.Shelter);
            // A resting lantern under daylight has no visible signal or call.
            // Keep its habitat and alarm. Wake before the first glimmer.
            if (Type==Lantern && Sky.Elevation>=4.5f)
            {
                if (Mesh && Mesh->IsVisible()) Mesh->SetVisibility(false);
                Patch.Last.Reset();
                Patch.Next=Now+.085+.05*Unit(S.Key);
                continue;
            }
            const double Tail=1.-Ramp(Info.DrawRange*.81,Info.DrawRange,Distance);
            // Let distant silent groups arrive over several frames. A nearby
            // walker, an audible group and an existing patch always take priority.
            if (Tail>0. && !Mesh && !Patch.Pine.Visible() && !Patch.Bunny.Visible() && Distance>12. && !Audible && Created>=4)
                continue;

            const auto NeedSection=[&]()
            {
                if (Mesh) return;
                TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Wilds_Register,Audit);
                const double Creation=Audit ? FPlatformTime::Seconds() : 0.;
                Mesh=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
                Mesh->SetCanEverAffectNavigation(false);
                Mesh->SetMobility(EComponentMobility::Movable);
#if WITH_EDITOR
                if (Audit)
                {
                    Mesh->ComponentTags.Add(Patch.SpeciesName);
                    // Nearby shoals can now swim past one another. A review
                    // must follow one original shoal even when its centroid moves.
                    if (Type==Trout)
                        Mesh->ComponentTags.Add(FName(*FString::Printf(TEXT("Pool_%lld_%lld"),
                            FMath::RoundToInt(S.Origin.X),FMath::RoundToInt(S.Origin.Y))));
                }
#endif
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Mesh->SetGenerateOverlapEvents(false);
                Mesh->SetCastShadow(Type==Gull || Type==Thrush || Type==Rabbit || Type==Deer || Type==Squirrel);
                Mesh->SetMaterial(0,Palette->Surface);
                Mesh->SetupAttachment(GetRootComponent());
                Mesh->SetWorldLocation(S.Origin);
                Mesh->RegisterComponent();
                Patch.Mesh=Mesh;
                ++Created;
                if (Audit) RegisterSeconds+=FPlatformTime::Seconds()-Creation;
            };
            const bool SoloBody=Type==Squirrel || Type==Rabbit;
            if (Tail>0. && !SoloBody) NeedSection();
            TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Wilds_Group,Audit);
            auto& Shape=Patch.Skin;
            Shape.Begin();
            Patch.Last.Reset();
            FVector Speaker=S.Origin;
            // PMC only supplies velocity for motion of the component. Carry
            // the shared path on its transform, then flex wings and tails in
            // that moving frame. Keep all optical and physical points in world cm.
            const double BeginPose=Audit ? FPlatformTime::Seconds() : 0.;
            TArray<Pose,TInlineAllocator<12>> Animals;
            FVector Root=FVector::ZeroVector;
            for (int J=0;J<Info.Group;++J)
            {
                auto& P=Animals.Add_GetRef(Motion(*Island,S,J,Now,ActivityLevel,Gust,Wind,
                    Trips.IsValidIndex(J) ? &Trips[J] : nullptr));
                Root+=P.Position;
            }
#if WITH_EDITOR
            if (Audit && FParse::Param(FCommandLine::Get(),TEXT("WildTravel")) &&
                (Type==Thrush || Type==Trout || Type==Gull || Type==Deer || Type==Squirrel ||
                 (Type==Rabbit && (SurveyForestVersion==1 || SurveyForestVersion==2))) && Tail>.5)
            {
                for (int J=0;J<Animals.Num();++J)
                {
                    const auto& Sample=Animals[J];
                    UE_LOG(LogTemp,Display,TEXT("WILDS_PATH kind=%d id=%u time=%.5f xyz=%.2f,%.2f,%.2f valid=%d effort=%.3f"),
                        int32(Type),Member(S.Key,J),Now,Sample.Position.X,Sample.Position.Y,Sample.Position.Z,int(Sample.Valid),Sample.Effort);
                }
            }
#endif
            const double EndPose=Audit ? FPlatformTime::Seconds() : 0.;
            PoseSeconds+=EndPose-BeginPose;
            Root/=double(Info.Group);
            const FQuat Axis=Type==Gull ? FQuat(FVector::UpVector,
                FMath::DegreesToRadians(Animals[0].Facing.Yaw)) : FQuat::Identity;
            if (Mesh && Tail>0. && !SoloBody)
                Mesh->SetWorldLocationAndRotation(Root,Axis);
            const FQuat Inverse=Axis.Inverse();
            const double BeginShapes=Audit ? FPlatformTime::Seconds() : 0.;
            double ValidationSeconds=0.;
            bool Stag=false,Native=false;
#if !UE_SERVER
            if (Cache.Stag.Slot==I)
            {
                Stag=Mesh && Tail>=1. && Type==Deer && Animals.Num()==Herd::Size &&
                    Cache.Stag.Present(*this,*Island,S,Animals[0],Now);
                if (!Stag) Cache.Stag.Reject(Now);
            }
            if (Stag!=Patch.bStag)
            {
                // One member changes representation. UpdateMeshSection cannot
                // change the number of vertices or retain the old indices.
                Patch.bStag=Stag;
                Shape.Tri.Reset();
                Shape.Begin();
                if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_STAG member=%u active=%d time=%.4f"),
                    Member(S.Key,0),int32(Stag),Now);
            }
#endif
            for (int J=0;J<Info.Group;++J)
            {
                const uint32 Id=Member(S.Key,J);
                auto& A=Animals[J];
                if (Type!=Rabbit && Type!=Deer && Type!=Squirrel) A.Beat*=FMath::Clamp(Style.BeatRate,.8f,1.2f);
                if (!J) Speaker=A.Position;
                if (Audit && Type==Trout)
                {
                    const double ValidationStart=FPlatformTime::Seconds();
                    const auto Test=Confluence::At(*Island,A.Position);
                    ++Cache.FishChecks;
                    if (!A.Valid || !Test.SurfaceM || Test.Body!=Confluence::EBody::Channel)
                        ++Cache.InvalidFish;
                    else
                    {
                        Cache.MinClearance=FMath::Min(Cache.MinClearance,A.Position.Z-100.*Test.BedM);
                        Cache.MinImmersion=FMath::Min(Cache.MinImmersion,100.*Test.SurfaceM.GetValue()-A.Position.Z);
                    }
                    ValidationSeconds+=FPlatformTime::Seconds()-ValidationStart;
                }
                if ((!Mesh && !SoloBody) || Tail<=0.) continue;
                TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Wilds_BuildShape,Audit);
                Shape.Center=Inverse.RotateVector(A.Position-Root);
                // Anchor distance scaling at hoof or bark contact. Shrinking
                // around a torso instead makes the animal float at range.
                if (Tail<1. && Type==Deer)
                    Shape.Center.Z-=(1.-Tail)*74.*DeerScale(J);
                if (Tail<1. && Type==Squirrel && A.Valid)
                {
                    if (S.Excursion.Num() && S.Excursion[0].Phase!=Excursion::Descend)
                        Shape.Center-=(1.-Tail)*6.4*A.Facing.Quaternion().GetUpVector();
                    else Shape.Center+=(1.-Tail)*(BarkAt(S.Climb[0],ClimbAt(S.Climb[0],Now).At)-A.Position);
                }
                Shape.Q=Inverse*A.Facing.Quaternion();
                Shape.Scale=Tail*(A.Valid?1.:0.)*(Type==Deer?DeerScale(J):Type==Squirrel?1.:(.94+.12*Unit(Id)))*(Type==Thrush?.452:1.);
                // Capture the submitted transform before posing individual limbs.
                // Both the observer ray and camera must follow the same shrinking
                // animal. A native trial lead replaces its procedural vertices.
                FVector PresentedCenter=Shape.Center;
                const int32 StartVertices=Shape.P.Num();
                switch (Type)
                {
                case Gull: case Thrush: Shape.Bird(Type==Gull,A); break;
                case Lantern: case Copper: Shape.Insect(Type==Lantern,A); break;
                case Trout: Shape.Fish(A); break;
                case Rabbit:
                {
                    static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("NoBrushRabbit"));
                    // A sheltered resident has its own pose and clearance contract.
                    if (!Original && A.Valid && !S.FeedingSite && !S.ShelterGeneration &&
                        Style.Tint==FLinearColor::White && Animals.Num()==1)
                    {
                        const bool Existing=Patch.Bunny.Visible();
                        Native=Patch.Bunny.Present(*this,*Island,Palette->BrushRabbit.Get(),S,A,Shape.Scale,Now,Distance,Audit);
                        if (Native)
                            PresentedCenter+=A.Ground.GetUpVector()*(11.82*Shape.Scale)-
                                FVector(0.,0.,11.82*(.94+.12*Unit(Id)));
                        if (Native && !Existing) ++Created;
                    }
                    if (!Native)
                    {
                        NeedSection();
                        Mesh->SetWorldLocationAndRotation(Root,Axis);
                        Shape.Hare(A);
                    }
                }
                    break;
                case Deer:
                    if (!Stag || J!=0) DrawDeer(Shape,A,*Island,J,S,Now);
                    break;
                case Squirrel:
                {
                    static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("NoPineClimber"));
                    if (!Original && Style.Tint==FLinearColor::White && Animals.Num()==1)
                    {
                        const bool Existing=Patch.Pine.Visible();
                        Native=Patch.Pine.Present(*this,Palette->PineClimber.Get(),S,A,
                            Root+Axis.RotateVector(PresentedCenter),Shape.Scale,Now,Audit);
                        if (Native && !Existing) ++Created;
                    }
                    if (!Native && A.Valid)
                    {
                        NeedSection();
                        Mesh->SetWorldLocationAndRotation(Root,Axis);
                        DrawClimber(Shape,A,S,Now);
                    }
                }
                    break;
                default: break;
                }
                const bool Drawn=Native || Shape.P.Num()>StartVertices || (Type==Deer && Stag && J==0);
                if (Drawn && A.Valid && Tail>.5 && (Type!=Lantern || A.Glow>.12))
                {
                    const FVector Center=Root+Axis.RotateVector(PresentedCenter);
                    const float Radius=float(Tail*Info.Length*31.*(Type==Deer?DeerScale(J):1.));
                    Patch.Last.Add({Census.World,Id,Patch.SpeciesName,Center,Radius});
                }
            }
            if (Type==Squirrel && !Native) Patch.Pine.Clear();
            if (Type==Rabbit && !Native) Patch.Bunny.Clear();
            if (Native)
            {
                if (Mesh && Mesh->IsVisible()) Mesh->SetVisibility(false);
                if (Audit) BuildShapes+=FPlatformTime::Seconds()-BeginShapes;
                ++Submitted;
            }
            else if (Mesh && Tail>0.)
            {
                if (Style.Tint!=FLinearColor::White)
                    for (auto& C:Shape.Colors)
                    {
                        C.R=uint8(FMath::Clamp(C.R*Style.Tint.R,0.f,255.f));
                        C.G=uint8(FMath::Clamp(C.G*Style.Tint.G,0.f,255.f));
                        C.B=uint8(FMath::Clamp(C.B*Style.Tint.B,0.f,255.f));
                    }
                const double BeginSubmit=Audit ? FPlatformTime::Seconds() : 0.;
                if (Shape.First)
                {
                    TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Wilds_CreateSection,Audit);
                    Mesh->CreateMeshSection(0,Shape.P,Shape.Tri,Shape.N,{},Shape.Colors,{},false);
                    if (Audit)
                    {
                        CreateSections+=FPlatformTime::Seconds()-BeginSubmit;
                        ++NewSections;
                    }
                }
                else
                {
                    TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Wilds_UpdateSection,Audit);
                    Mesh->UpdateMeshSection(0,Shape.P,Shape.N,{},Shape.Colors,{});
                    if (Audit)
                    {
                        UpdateSections+=FPlatformTime::Seconds()-BeginSubmit;
                        ++Updates;
                    }
                }
                BuildShapes+=BeginSubmit-BeginShapes-ValidationSeconds;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (!Cache.Brush.Draws(Mesh))
#endif
                {
                    if (!Mesh->IsVisible()) Mesh->SetVisibility(true);
                }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                // Keep the current procedural section and subject. Only swap
                // draw visibility once the entire posed native body has fit.
                if (Fit==I && Distance<=12. && Type==Rabbit && Animals.Num()==1)
                    Cache.Brush.Present(*this,*Island,S,Animals[0],Now,*Mesh,WalkCase.Get());
#endif
                ++Submitted;
                Vertices+=Shape.P.Num();
            }
#if WITH_EDITOR
            // Only in a disposable approach trial. Compare an actual submitted
            // motion to the calm trajectory at identical weather and time.
            static const bool CheckMotion=Audit && FParse::Param(FCommandLine::Get(),TEXT("WildsApproach")) &&
                FParse::Param(FCommandLine::Get(),TEXT("unattended"));
            if (CheckMotion && (Mesh || Native) && Tail>.5 && Type==Rabbit && S.bAlarm &&
                Animals[0].Listen>.99 && Now-S.AlarmEpoch<.26)
                UE_LOG(LogTemp,Display,TEXT("WILDS_LISTEN x=%.1f y=%.1f age=%.3f moved=%.4f head=%.3f"),
                       S.Origin.X,S.Origin.Y,Now-S.AlarmEpoch,FVector::Dist2D(Animals[0].Position,S.Origin),Animals[0].Head);
            if (CheckMotion && (Mesh || Native) && Tail>.5 && S.Serial>1 && Patch.Reviewed!=S.Serial &&
                Now-S.AlarmEpoch>=(S.bAlarm?(Type==Rabbit?.48:ReactionTime(Type)):4.6))
            {
                const double StartTest=FPlatformTime::Seconds();
                auto Calm=S;
                if (Type==Rabbit) Calm.RabbitLeg.Reset();
                if (Type==Trout) Calm.TroutLeg.Reset();
                Calm.Initial=0.f;
                Calm.bAlarm=false;
                Calm.AlarmEpoch=-60.;
                double Dz=0.,Planar=0.,Light=0.;
                int Samples=0,Behind=0;
                const auto* Local=GetWorld()->GetFirstPlayerController();
                const auto* Eye=Local ? Local->PlayerCameraManager.Get() : nullptr;
                for (int J=0;J<Info.Group;++J)
                {
                    const auto Reference=Motion(*Island,Calm,J,Now,ActivityLevel,Gust,Wind);
                    const auto& Live=Animals[J];
                    if (!Reference.Valid || !Live.Valid) continue;
                    Dz+=Live.Position.Z-Reference.Position.Z;
                    Planar+=FVector::Dist2D(Live.Position,Reference.Position);
                    Light+=Live.Glow-Reference.Glow;
                    if (Eye && FVector::DotProduct(Live.Position-Eye->GetCameraLocation(),
                        Eye->GetCameraRotation().Vector())<0.) ++Behind;
                    ++Samples;
                }
                if (Samples && (Type!=Lantern || !S.bAlarm || Light<-.001))
                {
                    Patch.Reviewed=S.Serial;
                    UE_LOG(LogTemp,Display,TEXT("WILDS_MOTION kind=%d x=%.1f y=%.1f target=%d count=%d z=%.3f planar=%.3f light=%.4f behind=%d"),
                        int32(Type),S.Origin.X,S.Origin.Y,int32(S.bAlarm),Samples,
                        Dz/Samples,Planar/Samples,Light/Samples,Behind);
                }
                ValidationSeconds+=FPlatformTime::Seconds()-StartTest;
            }
#endif
            const double EndSurface=Audit ? FPlatformTime::Seconds() : 0.;
            CheckSeconds+=ValidationSeconds;
            SurfaceSeconds+=EndSurface-EndPose;
            if (Audit && EndSurface-EndPose>SlowSurface)
            {
                SlowSurface=EndSurface-EndPose;
                SlowKind=int(Type);
                SlowVertices=Shape.P.Num();
            }
            if (Audible)
            {
                USoundBase* Sound=Style.Song.Get();
                double EarDistance=1.e10;
                for (const auto& Ear:Ears) EarDistance=FMath::Min(EarDistance,FVector::Distance(Ear,Speaker)*.01);
                const double Interval=10.+Unit(S.Key^823u)*12.;
                const int Window=FMath::FloorToInt(Now/Interval);
                const double Offset=Now-Interval*Window-.7-Unit(S.Key+uint32(Window))*(Window?6.:3.);
                if (Window!=Patch.LastCall && Offset>=0. && Offset<1.25 && EarDistance<Info.HearRange &&
                    ActivityLevel>.25 && Sound && S.Alarm(Now)<.05)
                {
                    if (!Voice)
                    {
                        Voice=NewObject<UAudioComponent>(this,NAME_None,RF_Transient);
                        Voice->bAutoActivate=false;
                        Voice->bAllowSpatialization=true;
                        Voice->bStopWhenOwnerDestroyed=true;
                        FSoundAttenuationSettings Pan;
                        Pan.bAttenuate=true;
                        Pan.bSpatialize=true;
                        Pan.AttenuationShapeExtents=FVector(240.,0.,0.);
                        Pan.FalloffDistance=float(Info.HearRange*100.-240.);
                        Voice->SetAttenuationOverrides(Pan);
                        Voice->SetOverrideAttenuation(true);
                        Voice->SetSound(Sound);
                        Voice->RegisterComponent();
                        Patch.Voice=Voice;
                    }
                    Voice->SetWorldLocation(Speaker);
                    Voice->SetPitchMultiplier(float(.91+.17*Unit(S.Key+uint32(Window))));
                    Voice->SetVolumeMultiplier(Gain*float(ActivityLevel));
                    Voice->Play(float(Offset));
                    if (FParse::Param(FCommandLine::Get(),TEXT("WildsAudit")))
                        UE_LOG(LogTemp,Display,TEXT("WILDS_CALL kind=%d range_m=%.1f window=%d"),int32(Type),EarDistance,Window);
                    ++Cache.Calls;
                    Patch.LastCall=Window;
                }
                if (Voice && Voice->IsPlaying())
                {
                    Voice->SetWorldLocation(Speaker);
                    Voice->SetVolumeMultiplier(Gain*float(ActivityLevel));
                    ++Voices;
                }
            }
            if (Audit) VoiceSeconds+=FPlatformTime::Seconds()-EndSurface;
            const double Cadence=Type==Gull && Distance<115. ? 0. : Distance>Info.DrawRange*.67 ? .05 : Distance>32. ? .025 : 0.;
            Patch.Next=Now+Cadence*(.88+.24*Unit(S.Key));
        }
        bool Displayed=(Mesh && Mesh->IsVisible()) || Patch.Pine.Visible() || Patch.Bunny.Visible();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Displayed|=Cache.Brush.Draws(Mesh);
#endif
        if (Displayed) View->Presented.Append(Patch.Last);
    }
    const double Elapsed=FPlatformTime::Seconds()-Start;
    // Non-overlapping GT times within surface. Other includes movement of
    // the patch, visibility and bookkeeping. Submission can include a wait.
    const double Other=SurfaceSeconds-BuildShapes-CreateSections-UpdateSections-CheckSeconds;
    if (Audit)
    {
        Cache.ComponentSeconds+=RegisterSeconds;
        Cache.ValidationSeconds+=CheckSeconds;
        Cache.ShapeSeconds+=BuildShapes;
        Cache.CreateSeconds+=CreateSections;
        Cache.UpdateSeconds+=UpdateSections;
        Cache.OtherSurfaceSeconds+=Other;
        Cache.SectionsNew+=NewSections;
        Cache.SectionsUpdated+=Updates;
    }
    if (Audit && Elapsed>.003)
        UE_LOG(LogTemp,Display,TEXT("WILDS_PULSE clock=%.3f total_ms=%.3f pose_ms=%.3f surface_ms=%.3f voice_ms=%.3f created=%d groups=%d shape_ms=%.3f create_ms=%.3f update_ms=%.3f other_ms=%.3f newSections=%d updates=%d component_ms=%.4f check_ms=%.4f slowKind=%d slowVertices=%d slow_ms=%.3f"),
            Now,Elapsed*1000.,PoseSeconds*1000.,SurfaceSeconds*1000.,VoiceSeconds*1000.,Created,Submitted,
            BuildShapes*1000.,CreateSections*1000.,UpdateSections*1000.,Other*1000.,NewSections,Updates,RegisterSeconds*1000.,CheckSeconds*1000.,SlowKind,SlowVertices,SlowSurface*1000.);
    Cache.DrawSeconds+=Elapsed;
    Cache.PeakMs=FMath::Max(Cache.PeakMs,Elapsed*1000.);
    Cache.PeakVertices=FMath::Max(Cache.PeakVertices,Vertices);
    Cache.PeakGroups=FMath::Max(Cache.PeakGroups,Submitted);
    Cache.PeakCreated=FMath::Max(Cache.PeakCreated,Created);
    ++Cache.Frames;
    if (Now>=Cache.Report && Audit)
    {
        UE_LOG(LogTemp,Display,TEXT("WILDS_VIEW clock=%.2f sun=%.2f wind=%.1f groups=%d submitted=%d updatedVertices=%d subjects=%d calls=%d voices=%d frames=%d avgDrawMs=%.4f peakMs=%.4f peakVertices=%d peakGroups=%d peakCreated=%d"),
               Now,Sky.Elevation,Wind.Size(),Cache.Patches.Num(),Submitted,Vertices,
               View->Presented.Num(),Cache.Calls,Voices,Cache.Frames,1000.*Cache.DrawSeconds/Cache.Frames,Cache.PeakMs,Cache.PeakVertices,Cache.PeakGroups,Cache.PeakCreated);
        if (Cache.FishChecks)
            UE_LOG(LogTemp,Display,TEXT("WILDS_POOL checks=%d invalid=%d minBedCm=%.3f minSurfaceCm=%.3f"),
                Cache.FishChecks,Cache.InvalidFish,Cache.MinClearance,Cache.MinImmersion);
        if (HasAuthority())
        {
            TArray<FWildRegion> Regions;
            if (ReadRegions(Regions))
            {
                int32 Population=0,Covered=0,Alarmed=0;
                for (const auto& R:Regions)
                {
                    Population+=R.Members;
                    Covered+=int32(R.bCovered);
                    Alarmed+=int32(R.bAlarm);
                }
                UE_LOG(LogTemp,Display,TEXT("WILDS_REGIONS census=%d groups=%d fullProxy=%d alert=%d"),
                       Population,Regions.Num(),Covered,Alarmed);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("WILDS_SECTIONS clock=%.3f frames=%d shape_ms=%.4f create_ms=%.4f update_ms=%.4f other_ms=%.4f newSections=%d updates=%d component_ms=%.4f check_ms=%.4f"),
               Now,Cache.Frames,Cache.ShapeSeconds*1000.,Cache.CreateSeconds*1000.,
               Cache.UpdateSeconds*1000.,Cache.OtherSurfaceSeconds*1000.,Cache.SectionsNew,Cache.SectionsUpdated,Cache.ComponentSeconds*1000.,Cache.ValidationSeconds*1000.);
        Cache.ComponentSeconds=Cache.ValidationSeconds=0.;
        Cache.ShapeSeconds=Cache.CreateSeconds=Cache.UpdateSeconds=Cache.OtherSurfaceSeconds=0.;
        Cache.SectionsNew=Cache.SectionsUpdated=0;
        Cache.Frames=0; Cache.DrawSeconds=0.; Cache.Report=Now+1.;
    }
}
