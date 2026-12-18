#include "LivingWilds.h"
#include "WildMotion.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Materials/MaterialInterface.h"

struct FWildPatch
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TWeakObjectPtr<UAudioComponent> Voice;
    Wilds::Skin Skin;
    uint32 Key=0;
    FName SpeciesName;
    TArray<FWildSubject> Last;
    double Next=0.;
    int LastCall=INDEX_NONE;
};

struct FWildPresentation
{
    TArray<FWildPatch> Patches;
    double Report=0.;
    int Frames=0,Calls=0,PeakVertices=0,PeakGroups=0;
    double PeakMs=0.;
    int PeakCreated=0;
    int FishChecks=0,InvalidFish=0;
    double MinClearance=1.e10,MinImmersion=1.e10;
    uint32 Digest=0;
    int Revision=0,Recipe=0;
    double DrawSeconds=0.;
};

bool ALivingWilds::ReadRegions(TArray<FWildRegion>& Out) const
{
    Out.Reset();
    const auto* Clock=GetWorld()->GetGameState();
    if (!HasAuthority() || !Clock || !IsValid(Island) || !Island->Ready || !Census.World.IsValid() ||
        Census.World!=Island->WorldId || Census.Terrain!=Island->Digest ||
        Census.Revision!=Island->AuthoredRevision || Census.Recipe!=Island->Recipe.Version) return false;
    // Conservative reach of each trajectory incl. body radius and wind drift.
    constexpr double Radius[]={5300.,1200.,600.,600.,85.,350.};
    for (int32 I=0;I<Census.Sites.Num();++I)
    {
        const auto& Site=Census.Sites[I];
        if (Site.Kind>Wilds::Rabbit) continue;
        const auto& Info=Wilds::Catalogue[Site.Kind];
        auto& R=Out.AddDefaulted_GetRef();
        R.Id=FGuid(Wilds::HabitatVersion,uint32(Census.Recipe),uint32(Site.Kind),Site.Key);
        R.World=Census.World;
        R.Terrain=Census.Terrain;
        R.Serial=Site.Serial;
        R.Center=Site.Origin;
        R.RadiusCm=Radius[Site.Kind];
        R.Clock=Clock->GetServerWorldTimeSeconds();
        R.HearingCm=Info.HearRange*100.;
        R.bAlarm=Site.bAlarm;
        R.Members=Info.Group;
        if (Presentation && DisplayWorld==Census.World && Presentation->Patches.IsValidIndex(I))
        {
            const auto& Group=Presentation->Patches[I];
            // A resident proxy is not evidence of rendering or GPU readiness.
            R.bCovered=Group.Key==Site.Key && Group.Mesh.IsValid() && Group.Mesh->IsVisible() &&
                Group.Last.Num()==R.Members;
        }
    }
    return true;
}

void ALivingWilds::Release()
{
    if (auto* View=GetWorld()->GetSubsystem<UWildlifeWorld>())
    {
        View->Source.Reset();
        View->Presented.Reset();
    }
    if (Presentation)
    {
        for (auto& Patch:Presentation->Patches)
        {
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
    const double Start=FPlatformTime::Seconds();
    auto* View=GetWorld()->GetSubsystem<UWildlifeWorld>();
    if (!View || !Palette || !Palette->Surface) return;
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
    const auto Sky=Island->ClimateAt(Now);
    const FVector Wind=FVector(Island->WindAt(Now),0.).GetClampedToMaxSize(40.);
    int Submitted=0,Vertices=0,Voices=0,Created=0;
    double PoseSeconds=0.,SurfaceSeconds=0.,VoiceSeconds=0.;
    for (int I=0;I<Census.Sites.Num();++I)
    {
        const auto& S=Census.Sites[I];
        if (S.Kind>Rabbit) continue;
        const auto Type=Species(S.Kind);
        const auto& Info=Catalogue[Type];
        auto& Patch=Cache.Patches[I];
        Patch.Key=S.Key;
        double Distance=1.e10;
        for (const auto& Ear:Ears) Distance=FMath::Min(Distance,FVector::Distance(Ear,S.Origin)*.01);
        const double Margin=Type==Gull?46.:8.;
        const bool Audible=Info.HearRange>0. && Distance<Info.HearRange+Margin &&
            GetWorld()->AllowAudioPlayback() && Island->Ambience>0.f;
        auto* Voice=Patch.Voice.Get();
        if (Voice && !Audible && Voice->IsPlaying()) Voice->Stop();
        auto* Mesh=Patch.Mesh.Get();
        if (Distance>Info.DrawRange && !Audible)
        {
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
            const double Gust=Island->GustAt(S.Origin,Now);
            const double Rain=Island->RainAt(S.Origin,Now);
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
            if (Tail>0. && !Mesh && Distance>12. && !Audible && Created>=4)
                continue;

            if (Tail>0. && !Mesh)
            {
                Mesh=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
                Mesh->SetCanEverAffectNavigation(false);
                Mesh->SetMobility(EComponentMobility::Movable);
#if WITH_EDITOR
                if (Audit) Mesh->ComponentTags.Add(Patch.SpeciesName);
#endif
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Mesh->SetGenerateOverlapEvents(false);
                Mesh->SetCastShadow(Type==Gull || Type==Thrush || Type==Rabbit);
                Mesh->SetMaterial(0,Palette->Surface);
                Mesh->SetupAttachment(GetRootComponent());
                Mesh->SetWorldLocation(S.Origin);
                Mesh->RegisterComponent();
                Patch.Mesh=Mesh;
                ++Created;
            }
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
                auto& P=Animals.Add_GetRef(Motion(*Island,S,J,Now,ActivityLevel,Gust,Wind));
                Root+=P.Position;
            }
            const double EndPose=Audit ? FPlatformTime::Seconds() : 0.;
            PoseSeconds+=EndPose-BeginPose;
            Root/=double(Info.Group);
            const FQuat Axis=Type==Gull ? FQuat(FVector::UpVector,Now*GullOrbitRate) : FQuat::Identity;
            if (Mesh && Tail>0.)
                Mesh->SetWorldLocationAndRotation(Root,Axis);
            const FQuat Inverse=Axis.Inverse();
            for (int J=0;J<Info.Group;++J)
            {
                const uint32 Id=Member(S.Key,J);
                auto& A=Animals[J];
                if (Type!=Rabbit) A.Beat*=FMath::Clamp(Style.BeatRate,.8f,1.2f);
                if (!J) Speaker=A.Position;
                if (Audit && Type==Trout)
                {
                    const auto Test=Confluence::At(*Island,A.Position);
                    ++Cache.FishChecks;
                    if (!A.Valid || !Test.SurfaceM || Test.Body!=Confluence::EBody::Channel)
                        ++Cache.InvalidFish;
                    else
                    {
                        Cache.MinClearance=FMath::Min(Cache.MinClearance,A.Position.Z-100.*Test.BedM);
                        Cache.MinImmersion=FMath::Min(Cache.MinImmersion,100.*Test.SurfaceM.GetValue()-A.Position.Z);
                    }
                }
                if (!Mesh || Tail<=0.) continue;
                Shape.Center=Inverse.RotateVector(A.Position-Root);
                Shape.Q=Inverse*A.Facing.Quaternion();
                Shape.Scale=Tail*(A.Valid?1.:0.)*(.94+.12*Unit(Id))*(Type==Thrush?.452:1.);
                switch (Type)
                {
                case Gull: case Thrush: Shape.Bird(Type==Gull,A); break;
                case Lantern: case Copper: Shape.Insect(Type==Lantern,A); break;
                case Trout: Shape.Fish(A); break;
                case Rabbit: Shape.Hare(A); break;
                default: break;
                }
                if (A.Valid && Tail>.5 && (Type!=Lantern || A.Glow>.12))
                    Patch.Last.Add({Census.World,Id,Patch.SpeciesName,A.Position,
                                    float(Info.Length*31.)});
            }
            if (Mesh && Tail>0.)
            {
                if (Style.Tint!=FLinearColor::White)
                    for (auto& C:Shape.Colors)
                    {
                        C.R=uint8(FMath::Clamp(C.R*Style.Tint.R,0.f,255.f));
                        C.G=uint8(FMath::Clamp(C.G*Style.Tint.G,0.f,255.f));
                        C.B=uint8(FMath::Clamp(C.B*Style.Tint.B,0.f,255.f));
                    }
                if (Shape.First) Mesh->CreateMeshSection(0,Shape.P,Shape.Tri,Shape.N,{},Shape.Colors,{},false);
                else Mesh->UpdateMeshSection(0,Shape.P,Shape.N,{},Shape.Colors,{});
                if (!Mesh->IsVisible()) Mesh->SetVisibility(true);
                ++Submitted;
                Vertices+=Shape.P.Num();
            }
            const double EndSurface=Audit ? FPlatformTime::Seconds() : 0.;
            SurfaceSeconds+=EndSurface-EndPose;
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
        if (Mesh && Mesh->IsVisible()) View->Presented.Append(Patch.Last);
    }
    const double Elapsed=FPlatformTime::Seconds()-Start;
    if (Audit && Elapsed>.003)
        UE_LOG(LogTemp,Display,TEXT("WILDS_PULSE clock=%.3f total_ms=%.3f pose_ms=%.3f surface_ms=%.3f voice_ms=%.3f created=%d groups=%d"),
            Now,Elapsed*1000.,PoseSeconds*1000.,SurfaceSeconds*1000.,VoiceSeconds*1000.,Created,Submitted);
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
        Cache.Frames=0; Cache.DrawSeconds=0.; Cache.Report=Now+1.;
    }
}
