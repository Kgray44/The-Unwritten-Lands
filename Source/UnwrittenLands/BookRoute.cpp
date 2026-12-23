// The CSV controller injector cannot navigate a Slate-only menu. Exercise
// its existing focus path in a private offscreen Development process.
#include "CoreMinimal.h"
#if UE_BUILD_DEVELOPMENT
#include "UI/WayfinderHUD.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "Horizon.h"
#include "AudioMixerBlueprintLibrary.h"
#include "EngineUtils.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Verdant/Biosphere/Woodland.h"
#include "Verdant/WoodlandDisplay.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraComponent.h"
#include "Verdant/Wildwood.h"
#include "Verdant/Journey.h"
#include "Landscape/LivingLandscape.h"
#include "Hydrology/WaterQuery.h"
#include "GameFramework/Character.h"
#include "Verdant/Ecoregions/FieldWalk.h"
#include "Equipment/GrappleWalk.h"
#include "Character/Tests/ExplorerCrouchReview.h"
namespace WayfinderII {bool InspectSurvey(UWorld& World);}
#endif

namespace
{
#if WITH_EDITOR
// V15 uses the actual pawn. Static survey cameras leave the pawn on its original footing.
// Rank terrain samples independently of display settings or foliage visibility.
bool ReviewRegion(APlayerController& PC,AIsland& Island,const FString& Command)
{
    const auto* Grid=Island.ReadyValley();
    if (!Grid || !(Island.IsVerdantJourney() || Island.IsWildwood())) return false;
    auto* Camera=Cast<ACameraActor>(PC.GetViewTarget());
    const FName Tag(TEXT("VerdantSurvey"));
    if (Camera && !Camera->ActorHasTag(Tag)) return false;
    const auto Origin=Island.GetActorTransform();
    if (Command==TEXT("PineFoot") && Camera)
    {
        const auto* Forest=PC.GetWorld()->GetSubsystem<ULivingLandscape>();
        return Forest && Forest->PineFoot(Island,PC);
    }
    if (Command.StartsWith(TEXT("Sky")))
    {
        const TCHAR* Flags=FCommandLine::Get();
        if (!FParse::Param(Flags,TEXT("RadianceCloudEdit")) || !FParse::Param(Flags,TEXT("RadianceReview")) ||
            Camera || !Island.IsWildwood() || !Island.HasAuthority() || Island.HasFace()) return false;
        const bool Baseline=FParse::Param(Flags,TEXT("RadianceCloudBaseline"));
        const FVector2D Base(6.,2.);
        if (Command==TEXT("SkyAim"))
        {
            if (Island.WindVelocity!=Base || Island.CloudDrift!=1.f) return false;
            PC.SetControlRotation(FRotator(22.,0.,0.));
        }
        else
        {
            FVector2D Wind=Island.WindVelocity;
            float Drift=Island.CloudDrift;
            if (Command==TEXT("SkyDrift")) Drift+=.1f;
            else if (Command==TEXT("SkyTurn")) Wind=Wind.GetRotated(5.);
            else if (Command==TEXT("SkyStop")) Drift=0.f;
            else if (Command==TEXT("SkyRestore")) { Wind=Base; Drift=1.f; }
            else return false;
            auto Apply=[&]{ Island.WindVelocity=Wind; Island.CloudDrift=Drift; };
            if (Baseline) Apply();
            else Island.ApplyLocalWindEdit(Apply);
        }
        UE_LOG(LogTemp,Display,TEXT("RAD_SKY f=%llu command=%s baseline=%d"),GFrameCounter,*Command,int32(Baseline));
        return true;
    }
    if (Command.StartsWith(TEXT("Hook"))) return GrappleWalk::Run(PC,Island,Command);
    if (Command.StartsWith(TEXT("V15")))
        return Verdant::Ecoregions::FieldWalk::Begin(PC,Island,Command);
    if (Command==TEXT("ZephyrStorm") || Command==TEXT("ZephyrClear") ||
        Command==TEXT("ZephyrWind") || Command==TEXT("ZephyrStill") || Command==TEXT("StormReverse"))
    {
        if (!Island.IsWildwood() || Island.Recipe.Version!=8 || Island.Recipe.ForestVersion!=2 ||
            !Island.HasAuthority() || Island.GetNetMode()!=NM_Standalone ||
            !Verdant::Wildwood::ReviewLayer(TEXT("WoodlandSample")) ||
            !(Verdant::Wildwood::ReviewLayer(TEXT("ZephyrAudit")) ||
              Verdant::Wildwood::ReviewLayer(TEXT("ZephyrMeasure")))) return false;
        if (Command==TEXT("StormReverse"))
        {
            // One pre-survey reversal in an isolated run. Use the same wind for all consumers.
            if (Camera || Island.HasFace() || Island.WindVelocity.IsNearlyZero() ||
                !Verdant::Wildwood::ReviewLayer(TEXT("ZephyrStormWitness")) ||
                !Verdant::Wildwood::ReviewLayer(TEXT("ZephyrTrunkAir"))) return false;
            Island.WindVelocity=-Island.WindVelocity;
            UE_LOG(LogTemp,Display,TEXT("ZEPHYR_CONTROL reversed=1"));
            return true;
        }
        if (Command==TEXT("ZephyrWind"))
        {
            if (Island.HasFace() || Island.WindVelocity.IsNearlyZero()) return false;
            Island.TurnWind(); // False means the front is easing.
            return true;
        }
        if (Command==TEXT("ZephyrStill"))
        {
            if (Island.HasFace() || Camera) return false;
            // One disposable calm control per run. All consumers see the same wind.
            Island.WindVelocity=FVector2D::ZeroVector;
            UE_LOG(LogTemp,Display,TEXT("ZEPHYR_CONTROL calm=1"));
            return true;
        }
        return Island.SetRainIntensity(Command==TEXT("ZephyrStorm") ? 1.f : 0.f);
    }
    // The review profiles live only on this disposable editor actor. Exercise
    // the same transition, stars, cloud, lighting and wind path as a host.
    const bool LightCheck=FParse::Param(FCommandLine::Get(),TEXT("WoodlandLight"));
    if (LightCheck && (Command==TEXT("Noon") || Command==TEXT("Cloud")))
    {
        if (Camera || !Island.IsWildwood() || !Island.HasAuthority() || Island.HasFace()) return false;
        const bool Grey=Command==TEXT("Cloud");
        auto Profile=Island.ClimateAt(PC.GetWorld()->GetTimeSeconds());
        Profile.Title=Grey ? TEXT("Cloud") : TEXT("Noon");
        Profile.Elevation=61.f;
        Profile.Yaw=157.f;
        Profile.Light=Grey ? 2.f : 9.f;
        Profile.Kelvin=6500.f;
        Profile.Sky=Grey ? 1.35f : 1.15f;
        Profile.CloudCover=Grey ? .29f : -.35f;
        Profile.CloudDensity=Grey ? .031f : .005f;
        Profile.Moon=0.f;
        Profile.Rain=0.f;
        const float Duration=Island.TransitionSeconds;
        Island.TransitionSeconds=4.f;
        const bool Accepted=Island.SelectFace(Island.Faces.Add(Profile));
        Island.TransitionSeconds=Duration;
        return Accepted;
    }
    if (Command==TEXT("RidgeEye"))
    {
        if (!Island.IsWildwood() || !PC.PlayerCameraManager) return false;
        FVector Eye;
        FRotator Rot;
        PC.GetPlayerViewPoint(Eye,Rot);
        const auto Local=Origin.InverseTransformPosition(Eye);
        const auto Air=Island.ClimateAt(PC.GetWorld()->GetTimeSeconds());
        UE_LOG(LogTemp,Display,TEXT("RIDGE_EYE detached=%d xyz=%.2f,%.2f,%.2f direction=%.3f,%.3f fov=%.3f sun=%.3f,%.3f,%.3f cloud=%.3f rain=%.3f"),
            int(Camera!=nullptr),Local.X,Local.Y,Local.Z,Rot.Pitch,Rot.Yaw,PC.PlayerCameraManager->GetFOVAngle(),
            Air.Elevation,Air.Yaw,Air.Light,Air.CloudCover,Air.Rain);
        return true;
    }
    if (Command==TEXT("ReadEye"))
    {
        if (Island.IsWildwood() && Verdant::Wildwood::ReviewLayer(TEXT("ZephyrMeasure")) &&
            Verdant::Wildwood::ReviewLayer(TEXT("WoodlandSample")))
        {
            if (Island.MeasuringAir)
                UE_LOG(LogTemp,Display,TEXT("ZEPHYR_HOLD ticks=%d drawn=%d triangles=%lld"),
                    Island.AirTicks,Island.AirDrawTicks,static_cast<long long>(Island.AirTriangles));
            Island.MeasuringAir=!Island.MeasuringAir;
            Island.AirTicks=Island.AirDrawTicks=0;
            Island.AirTriangles=0;
        }
        if (LightCheck)
        {
            if (!Island.HasFace()) return false;
            const auto Air=Island.ClimateAt(PC.GetWorld()->GetTimeSeconds());
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_LIGHT elevation=%.1f kelvin=%.0f sun=%.1f cover=%.2f air=%.3f rain=%.3f"),
                Air.Elevation,Air.Kelvin,Air.Light,Air.CloudCover,Air.Wind,Air.Rain);
        }
        FVector Eye;
        FRotator Rot;
        PC.GetPlayerViewPoint(Eye,Rot);
        const auto Local=Origin.InverseTransformPosition(Eye);
        UE_LOG(LogTemp,Display,TEXT("REGION_EYE digest=%08x detached=%d xyz=%.2f,%.2f,%.2f direction=%.3f,%.3f fov=%.3f"),
            Island.Digest,int(Camera!=nullptr),Local.X,Local.Y,Local.Z,Rot.Pitch,Rot.Yaw,
            PC.PlayerCameraManager ? double(PC.PlayerCameraManager->GetFOVAngle()) : 0.);
        return true;
    }
    if (Command==TEXT("Zenith") && Camera && Island.IsWildwood() &&
        Verdant::Wildwood::ReviewLayer(TEXT("WoodlandSample")))
    {
        Camera->SetActorRotation(FRotator(90.,0.,0.));
        return true;
    }
    if (Command==TEXT("Overhead") && Camera && Island.IsWildwood() &&
        FParse::Param(FCommandLine::Get(),TEXT("WoodlandSample")))
    {
        auto Look=Camera->GetActorRotation();
        Look.Pitch=74.;
        Camera->SetActorRotation(Look);
        return true;
    }
    if (Command==TEXT("Resume"))
    {
        if (Camera) { PC.SetViewTarget(PC.GetPawn()); Camera->Destroy(); }
        return true;
    }
    // Standalone editor evidence only. Capture this game's mixer directly
    // in its isolated profile. Never use the desktop device or microphone.
    if ((Command==TEXT("ListenStart") || Command==TEXT("ListenEnd")) &&
        (Verdant::Wildwood::ReviewLayer(TEXT("UnderbrushWalk")) ||
         (Island.Recipe.BankEdition==1 && Verdant::Wildwood::ReviewLayer(TEXT("CreekWalk")))))
    {
        if (UAudioMixerBlueprintLibrary::GetAudioDeviceRenderMode(&PC)!=EAudioDeviceRenderMode::Deterministic)
            return false;
        if (Command==TEXT("ListenStart"))
            UAudioMixerBlueprintLibrary::StartRecordingOutput(&PC,5.f);
        else
            UAudioMixerBlueprintLibrary::StopRecordingOutput(&PC,EAudioRecordingExportType::WavFile,
                TEXT("ForestWalk"),TEXT(""));
        return true;
    }
    if (!Camera)
    {
        if (Command==TEXT("Creekward") && Island.IsWildwood() &&
            Verdant::Wildwood::ReviewLayer(TEXT("WoodlandWalkWitness")))
        {
            PC.SetControlRotation(FRotator(-8.,-90.,0.));
            return true;
        }
        if (Command==TEXT("Across")) { PC.SetControlRotation(FRotator(12.,90.,0.)); return true; }
        // On-foot cross-trail transects. Only turn the ordinary camera.
        // Preserve the player's route, collision and vegetation contacts.
        if (Command==TEXT("BrushWalk") && Island.IsWildwood() &&
            Verdant::Wildwood::ReviewLayer(TEXT("UnderbrushWalk")))
        {
            namespace J=Verdant::CoveSelection;
            const float Bearing=Island.Digest==J::Wildwood.Digest ? 40.f :
                Island.Digest==J::Corrie.Digest ? 83.f : Island.Digest==J::Ridge.Digest ? 139.f : 0.f;
            if (!Bearing) return false;
            PC.SetControlRotation(FRotator(-51.,Bearing,0.));
            return true;
        }
        if (Command==TEXT("Underfoot")) { PC.SetControlRotation(FRotator(-72.,12.,0.)); return true; }
        // On the ordinary Wildwood walk the first climbable trunk is
        // across the left shoulder. Only steer the existing player camera.
        if (Command==TEXT("BirchSward") && Island.IsWildwood())
        {
            PC.SetControlRotation(FRotator(-12.5,-33.,0.));
            return true;
        }
        if (Command==TEXT("BirchFoot") && Island.IsWildwood())
        {
            PC.SetControlRotation(FRotator(-12.8,-20.8,0.));
            return true;
        }
        if (Command==TEXT("ForestLight") && Island.IsWildwood() &&
            FParse::Param(FCommandLine::Get(),TEXT("RadianceField")))
        {
            PC.SetControlRotation(FRotator(9.,-23.,0.));
            return true;
        }
        if (Command==TEXT("SecondTrunk") && Island.IsWildwood())
        {
            PC.SetControlRotation(FRotator(-9.,-22.3,0.));
            return true;
        }
        if (Command==TEXT("Watch") && Island.IsWildwood())
        {
            PC.SetControlRotation(FRotator(-4.,-49.,0.));
            return true;
        }
        if (Island.IsWildwood() && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandWatch")))
        {
            const bool HighCorrie=Island.Digest==0x996ef6ceu;
            if (Command==TEXT("TrailTree"))
            {
                PC.SetControlRotation(HighCorrie ? FRotator(-5.,-99.,0.) : FRotator(-4.,-49.,0.));
                return true;
            }
            if (Command==TEXT("Glade"))
            {
                PC.SetControlRotation(HighCorrie ? FRotator(3.,-113.,0.) : FRotator(4.,-165.,0.));
                return true;
            }
        }
        if (Command==TEXT("Ahead")) { PC.SetControlRotation(FRotator(0.,0.,0.)); return true; }
    }
    FVector P=FVector::ZeroVector,Target=FVector::ZeroVector;
    const bool SampleSites=Island.IsWildwood() && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandSample"));
    const bool SeedGroup=SampleSites && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandNursery")) &&
        (Command==TEXT("FirGroup") || Command==TEXT("BirchGroup") ||
         Command==TEXT("PineGroup") || Command==TEXT("BeechGroup"));
    const bool YoungSite=Island.IsWildwood() && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandMidstory")) &&
        (Command==TEXT("YoungFir") || Command==TEXT("YoungBirch") || Command==TEXT("YoungHemlock"));
    const bool Drifts=SampleSites && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandShade")) &&
        (Command==TEXT("ShadeSpruce") || Command==TEXT("ShadeFern"));
    const bool Stream=Command==TEXT("Pool") || Command==TEXT("Bank") || Command==TEXT("Mouth");
    const bool Glide=Command.Len()==7 && Command.StartsWith(TEXT("Glide")) && Command.Right(2).IsNumeric()
        && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandRunCheck"));
    const bool Pool=Command==TEXT("Stillwater"),Shoal=Command==TEXT("Riffle") || Glide,Wake=Command==TEXT("Boil");
    const unsigned Family=Command==TEXT("SpruceBase") ? 1u : Command==TEXT("MapleBase") ? 2u :
        Command==TEXT("BirchBase") ? 3u : 0u;
    if (Command==TEXT("BrushSide") && Verdant::Wildwood::ReviewLayer(TEXT("UnderbrushWalk")))
    {
        // The v2 Ridge path grazes this signed blueberry. Do not move or
        // substitute the plant if occupancy, access or the support changed.
        if (Camera || Island.Digest!=Verdant::CoveSelection::Ridge.Digest || Island.Recipe.ForestVersion!=2) return false;
        TArray<UHierarchicalInstancedStaticMeshComponent*> Groups;
        Island.GetComponents(Groups);
        bool Found=false;
        for (const auto* Group:Groups)
        {
            if (!Group->IsVisible() || !Group->IsRegistered() || !Group->GetStaticMesh() ||
                (Group->GetStaticMesh()->GetFName()!=TEXT("SM_Copse_Bluehill") &&
                 Group->GetStaticMesh()->GetFName()!=TEXT("SM_Bower_Bluehill"))) continue;
            for (int Index=0;Index<Group->GetInstanceCount();++Index)
            {
                FTransform Transform;
                if (!Group->GetInstanceTransform(Index,Transform,true)) return false;
                const auto Here=Origin.InverseTransformPosition(Transform.GetLocation());
                if (FVector::Dist(Here,FVector(-720.8,625.7,1304.8655))>1.5) continue;
                if (Found) return false;
                Found=true;
                Target=Here+FVector(0.,0.,43.);
            }
        }
        if (!Found) return false;
        P=Target+FVector(-103.,-118.,45.);
        double Base;
        if (!Island.FloorAt(Origin.TransformPosition(P),Base)) return false;
        P.Z=FMath::Max(P.Z,Base+84.);
        if (PC.GetWorld()->SweepTestByChannel(Origin.TransformPosition(P),Origin.TransformPosition(Target),
            FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(7.f))) return false;
    }
    else if (SampleSites && (Command==TEXT("StormLeft") || Command==TEXT("StormRight")))
    {
        const auto* Forest=PC.GetWorld()->GetSubsystem<ULivingLandscape>();
        if (!Forest || !Forest->StormView(Island,Command==TEXT("StormRight"),P,Target)) return false;
    }
    else if (Family)
    {
        // Blind sample from the admitted population, never from a particular
        // mesh, LOD or camera. Reject obstructed sightlines before ranking.
        const auto* Stand=Island.ReadyCanopy();
        if (!Stand || (!SampleSites && !FParse::Param(FCommandLine::Get(),TEXT("WildwoodTransect")))) return false;
        uint64 Winner=0;
        uint32 Rank=0;
        for (size_t I=0;I<Stand->Count();++I)
        {
            const auto Tree=Stand->Parent(I);
            if (!Tree || Tree->Form/100!=Family || Tree->Form==201 || Tree->Form==301 ||
                Tree->X*Tree->X+Tree->Y*Tree->Y<10000.) continue;
            const uint32 Hash=Coast::Scramble(Island.Digest^uint32(Tree->Id)^(SampleSites ? 0x71fcb523u : 0xc71ba35fu));
            if (Winner && Hash<=Rank) continue;
            const FVector Root(Tree->X*100.,Tree->Y*100.,Tree->Z*100.+37.);
            const double Angle=double(Hash & 65535u)*UE_TWO_PI/65536.;
            FVector Eye=Root+FVector(FMath::Cos(Angle)*183.,FMath::Sin(Angle)*183.,0.);
            double FloorZ;
            if (!Island.FloorAt(Origin.TransformPosition(Eye),FloorZ)) continue;
            Eye.Z=FloorZ+124.;
            if (Eye.Z<Root.Z+35. || Eye.Z>Root.Z+178.) continue;
            bool Clear=true;
            for (int N=1;N<12;++N)
            {
                const FVector Sample=Eye+(Root-Eye)*(N/12.);
                if (!Island.FloorAt(Origin.TransformPosition(Sample),FloorZ) || FloorZ+16.>Sample.Z)
                { Clear=false; break; }
            }
            if (!Clear) continue;
            FHitResult Hit;
            const FVector From=Origin.TransformPosition(Eye);
            const FVector To=Origin.TransformPosition(Root);
            if (PC.GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeSphere(14.f)) && FVector::Dist(Hit.Location,To)>58.) continue;
            P=Eye;
            Target=Root;
            Winner=Tree->Id;
            Rank=Hash;
        }
        if (!Winner) return false;
        UE_LOG(LogTemp,Display,TEXT("REGION_ROOT family=%u id=%llu rank=%08x"),Family,Winner,Rank);
    }
    else if (Command==TEXT("Spring") || Command==TEXT("Catchment") || Command==TEXT("Fell"))
    {
        if (!Island.IsWildwood() || !FParse::Param(FCommandLine::Get(),TEXT("WildwoodHeadwaters"))) return false;
        if (Command==TEXT("Fell"))
        {
            // Use fixed 4 m anchors so the eye does not follow trial relief.
            const int X=Island.Recipe.Seed==232 ? -168 : -228;
            const int Y=Island.Recipe.Seed==232 ? -180 : 8;
            const auto Here=Grid->At(X,Y),Downhill=Grid->At(X+8,Y-8);
            if (!Here || !Downhill) return false;
            Target=FVector(X*100.,Y*100.,100.*Here->ElevationM);
            P=Target+FVector(800.,-800.,860.);
            P.Z=FMath::Max(P.Z,100.*Downhill->ElevationM+520.);
        }
        else
        {
            const auto Course=Island.TraceCreekCourse();
            if (Course.Num()<5) return false;
            const auto Spring=Confluence::AtReach(Island,Course[0]);
            if (!Spring.SurfaceM.IsSet() || !Spring.DischargeM3s.IsSet() || !Spring.Reach.IsSet() ||
                Spring.Body!=Confluence::EBody::Channel || *Spring.DischargeM3s<=0. || Spring.DepthM<=0.) return false;
            const FVector Along=Origin.InverseTransformVector(Course[2]-Course[0]).GetSafeNormal2D();
            if (Along.IsNearlyZero()) return false;
            const FVector Side(-Along.Y,Along.X,0.);
            Target=Origin.InverseTransformPosition(FVector(Course[0].X,Course[0].Y,*Spring.SurfaceM*100.));
            P=Target+(Command==TEXT("Spring") ? Along*310.+Side*119.+FVector(0.,0.,175.) :
                Along*920.-Side*630.+FVector(0.,0.,1440.));
            UE_LOG(LogTemp,Display,TEXT("REGION_SOURCE site=%s reach=%d depth_m=%.5f flow_m3_s=%.7f"),
                *Command,*Spring.Reach,Spring.DepthM,*Spring.DischargeM3s);
        }
    }
    else if (Pool || Shoal || Wake)
    {
        // Compare the same signed reaches under both films. Rank measured
        // channel samples, not vertex colours or assumed camera distances.
        if (!Island.IsWildwood() || !FParse::Param(FCommandLine::Get(),TEXT("WildwoodReachReview"))) return false;
        const auto Course=Island.TraceCreekCourse();
        double Best=-1.;
        // Keep the second surveyed rock in each catchment fixed across films.
        const FVector WakeRock=Island.Digest==0x996ef6ceu ? FVector(8987.458,-5362.094,0.) :
            FVector(1475.51,-4625.93,0.);
        Confluence::FWaterQuery BestHit;
        FVector Downstream=FVector::ZeroVector;
        for (int K=3;K+3<Course.Num();++K)
        {
            const FVector Along=(Course[K+1]-Course[K-1]).GetSafeNormal2D();
            if (Along.IsNearlyZero()) continue;
            const FVector Side(-Along.Y,Along.X,0.);
            for (int J=-2;J<=2;++J)
            {
                const auto Q=Course[K]+Side*(J*44.);
                const auto Water=Confluence::AtReach(Island,Q);
                if (Water.Body!=Confluence::EBody::Channel || !Water.SurfaceM.IsSet() ||
                    !Water.DepthMeanEstimateMps.IsSet() || !Water.DischargeM3s.IsSet() ||
                    !Water.Reach.IsSet() || *Water.DischargeM3s<=0. || Water.DepthM<.055) continue;
                const FVector Point(Q.X,Q.Y,*Water.SurfaceM*100.);
                const auto Local=Origin.InverseTransformPosition(Point);
                if (Local.Z<200.) continue;
                const double Speed=Water.DepthMeanEstimateMps->Size();
                const double Score=Pool ? Water.DepthM/(.35+Speed) :
                    Shoal ? Speed/(1.+8.*FMath::Abs(Water.DepthM-.14)) :
                    1./(1.+FVector::DistSquared2D(Local,WakeRock)*.0001);
                if (Score<=Best) continue;
                const FVector Eye=Point+Along*(Wake ? 260. : -145.)+Side*(Wake ? 98. : 124.)+FVector(0.,0.,Pool ? 171. : 132.);
                bool Clear=true;
                for (int N=0;N<16;++N)
                {
                    const auto Probe=Eye+(Point-Eye)*(N/16.);
                    double Z;
                    if (!Island.FloorAt(Probe,Z) || Z+(N==0 ? 85. : 4.)>Probe.Z)
                    { Clear=false; break; }
                }
                if (!Clear) continue;
                Target=Local;
                P=Origin.InverseTransformPosition(Eye);
                BestHit=Water;
                Downstream=Along;
                Best=Score;
            }
        }
        if (Best<=0. || (Wake && Best<.14)) return false;
        if (Glide)
        {
            // Sweep a temporary camera across the measured riffle. The pawn
            // remains on its registered floor and the flow query is unchanged.
            const int Step=FCString::Atoi(*Command.Right(2));
            if (Step<0 || Step>48) return false;
            const FVector Side(-Downstream.Y,Downstream.X,0.);
            P=Target+Origin.InverseTransformVector(-Downstream*330.+Side*(5.*Step-120.)+FVector(0.,0.,105.));
        }
        UE_LOG(LogTemp,Display,TEXT("REGION_WATER site=%s reach=%d depth_m=%.5f speed_m_s=%.5f flow_m3_s=%.7f wet=%.4f"),
            *Command,*BestHit.Reach,BestHit.DepthM,BestHit.DepthMeanEstimateMps->Size(),*BestHit.DischargeM3s,BestHit.Wetness);
    }
    else if (SampleSites && (Command==TEXT("Reach") || Command==TEXT("TurnBank") || Command==TEXT("ForestBank") ||
                             Command==TEXT("BankUp") || Command==TEXT("BankDown")))
    {
        // Separate halves of the real channel. Rank by identity, never by
        // whiteness, current speed, or the appearance of the bed.
        const auto Path=Island.TraceCreekCourse();
        const bool ForestBank=Command==TEXT("ForestBank");
        const bool AlongBank=Command==TEXT("BankUp") || Command==TEXT("BankDown");
        const bool BankSide=ForestBank || AlongBank || Command==TEXT("TurnBank");
        const int32 Mid=Path.Num()/2;
        uint32 Rank=0;
        int32 Chosen=INDEX_NONE;
        double Deflection=0.;
        Confluence::FWaterQuery Reading;
        for (int32 K=BankSide ? Mid : 4; K<(BankSide ? Path.Num()-6 : Mid); ++K)
        {
            const uint32 Key=Coast::Scramble(Island.Digest^uint32(K)^0x3ed1102bu);
            if (Chosen!=INDEX_NONE && Key<=Rank) continue;
            const FVector Q=Path[K];
            const FVector Incoming=(Q-Path[K-3]).GetSafeNormal2D();
            const FVector Outgoing=(Path[K+3]-Q).GetSafeNormal2D();
            if (Incoming.IsNearlyZero() || Outgoing.IsNearlyZero()) continue;
            const double Bend=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(
                FVector::DotProduct(Incoming,Outgoing),-1.,1.)));
            if (BankSide && Bend<12.) continue;
            const auto Hit=Confluence::AtReach(Island,Q);
            if (Hit.Body!=Confluence::EBody::Channel || !Hit.SurfaceM.IsSet() || !Hit.Reach.IsSet() ||
                !Hit.DischargeM3s.IsSet() || !Hit.DepthMeanEstimateMps.IsSet() ||
                *Hit.DischargeM3s<=0. || Hit.DepthM<.04) continue;
            const FVector SurfacePoint(Q.X,Q.Y,*Hit.SurfaceM*100.);
            const FVector Here=Origin.InverseTransformPosition(SurfacePoint);
            if (Here.Z<155. || FMath::Abs(Here.Y)<2000.) continue;
            const auto Along=(Path[K+1]-Path[K-1]).GetSafeNormal2D();
            if (Along.IsNearlyZero()) continue;
            const FVector Cross(-Along.Y,Along.X,0.);
            const double SideDistance=ForestBank ? 1520. : BankSide ? 385. : 95.;
            const auto ViewPoint=SurfacePoint-Along*215.+Cross*((Key&1u ? 1. : -1.)*SideDistance);
            double GroundZ;
            if (!Island.FloorAt(ViewPoint,GroundZ)) continue;
            const auto FloorPoint=Origin.InverseTransformPosition(ViewPoint);
            const FVector Pivot(FloorPoint.X,FloorPoint.Y,(ForestBank ? GroundZ : FMath::Max(GroundZ,Here.Z))+158.);
            if (ForestBank && PC.GetWorld()->OverlapBlockingTestByChannel(Origin.TransformPosition(Pivot),
                    FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(32.f))) continue;
            if (BankSide && Confluence::At(Island,Origin.TransformPosition(
                    FVector(Pivot.X,Pivot.Y,GroundZ))).Body!=Confluence::EBody::Dry) continue;
            if (PC.GetWorld()->SweepTestByChannel(Origin.TransformPosition(Pivot),SurfacePoint+FVector(0.,0.,12.),
                FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(7.f))) continue;
            Chosen=K;
            Deflection=Bend;
            Reading=Hit;
            Rank=Key;
            // Reuse TurnBank's dry eye in both directions, regardless of
            // vegetation. Aim along the fitted current with a slight downward pitch.
            Target=Here;
            if (AlongBank)
            {
                const auto Tangent=Origin.InverseTransformVectorNoScale(Along);
                Target=Pivot+Tangent*(Command==TEXT("BankUp") ? -1800. : 1800.)-FVector(0.,0.,140.);
            }
            P=Pivot;
        }
        if (Chosen==INDEX_NONE) return false;
        UE_LOG(LogTemp,Display,TEXT("REGION_SAMPLE site=%s index=%d rank=%08x reach=%d depth_m=%.5f speed_m_s=%.5f flow_m3_s=%.7f bend_deg=%.3f"),
            *Command,Chosen,Rank,*Reading.Reach,Reading.DepthM,Reading.DepthMeanEstimateMps->Size(),*Reading.DischargeM3s,Deflection);
    }
    else if (Stream)
    {
        const auto Path=Island.TraceCreekCourse();
        if (Path.Num()<12) return false;
        const int K=Command==TEXT("Mouth") ? Path.Num()-3 :
            Path.Num()*(Command==TEXT("Bank") ? 7 : 3)/10;
        Target=Origin.InverseTransformPosition(Path[K]);
        auto Tangent=Origin.InverseTransformVector(Path[K+1]-Path[K-1]).GetSafeNormal2D();
        P=Target-220.*Tangent+FVector(-Tangent.Y,Tangent.X,0.)*(Command==TEXT("Bank") ? 280. : 90.);
        P.Z+=Command==TEXT("Mouth") ? 350. : 156.;
    }
    else if (Command==TEXT("Bark") || Command==TEXT("Seedling") || Command==TEXT("Bedside"))
    {
        // Use the same bearings and reference ground even when the detail layer is disabled.
        if (!Island.IsWildwood() || Island.Digest!=0x845b1ddbu ||
            !FParse::Param(FCommandLine::Get(),TEXT("WildwoodCloseReview"))) return false;
        const bool Bark=Command==TEXT("Bark"), Young=Command==TEXT("Seedling");
        Target=Bark ? FVector(1302.,193.,0.) : Young ? FVector(2617.1,-1067.3,0.) : FVector(4770.,4.,0.);
        double GroundZ;
        if (!Island.FloorAt(Origin.TransformPosition(Target),GroundZ)) return false;
        Target.Z=GroundZ+(Young ? 19. : 4.);
        const FVector Base=Target+(Bark ? FVector(0.,-128.,0.) : Young ? FVector(-69.,85.,0.) : FVector(-146.,0.,0.));
        const auto* Cover=Island.ReadyCanopy();
        if (!Cover) return false;
        bool Clear=false;
        for (int I=0;I<8 && !Clear;++I)
        {
            P=Target+(Base-Target).RotateAngleAxis(I*45.,FVector::UpVector);
            double H;
            if (!Island.FloorAt(Origin.TransformPosition(P),H)) continue;
            P.Z=H+(Young ? 94. : 117.);
            Clear=true;
            for (size_t N=0;N<Cover->Count();++N)
            {
                const auto Tree=Cover->Parent(N);
                if (!Tree || FMath::Square(P.X*.01-Tree->X)+FMath::Square(P.Y*.01-Tree->Y)<.46)
                { Clear=false; break; }
            }
        }
        if (!Clear) return false;
    }
    else if (SeedGroup || YoungSite || Drifts || Command==TEXT("Fir") || Command==TEXT("Hemlock") ||
             Command==TEXT("ShadeFir") || Command==TEXT("LayerHemlock") ||
             Command==TEXT("Rush") || Command==TEXT("Bluejoint"))
    {
        const bool Secondary=Command==TEXT("ShadeFir") || Command==TEXT("LayerHemlock");
        const bool ForestSurvey=(Secondary || Command==TEXT("Fir") || Command==TEXT("Hemlock")) &&
            Verdant::Wildwood::YoungForest() && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandShoots"));
        const bool BankStudy=!Secondary && FParse::Param(FCommandLine::Get(),TEXT("WildwoodBotany")) &&
            FParse::Param(FCommandLine::Get(),TEXT("WildwoodStudy"));
        if (!Island.IsWildwood() || !(ForestSurvey || BankStudy || Drifts || YoungSite || SeedGroup)) return false;
        // Select a real, registered grant. Ranking by local centimetres
        // keeps the choice independent of instance reorder and view LOD.
        const bool Dense=ForestSurvey || FParse::Param(FCommandLine::Get(),TEXT("WildwoodUnderspray"));
        const TCHAR* Seedling=Verdant::Wildwood::ReviewLayer(TEXT("WoodlandBristle")) ?
            TEXT("SM_Bristle_SpruceSeedling") : TEXT("SM_Nursery_SpruceSeedling");
        const bool Low=ForestSurvey && Island.Recipe.ForestVersion==2 && Verdant::Wildwood::FullShoots();
        const bool Layered=YoungSite && Verdant::Wildwood::ReviewLayer(TEXT("WoodlandLayered"));
        const bool FullSeedling=SeedGroup && Verdant::Wildwood::BroadleafShoot(
            Command==TEXT("BirchGroup") ? 314u : Command==TEXT("BeechGroup") ? 315u :
            Command==TEXT("PineGroup") ? 114u : 113u);
        const TCHAR* Form=FullSeedling ? (Command==TEXT("FirGroup") ? TEXT("SM_Brushwood_SpindleFir") :
            Command==TEXT("BirchGroup") ? TEXT("SM_Brushwood_Goldstem") :
            Command==TEXT("PineGroup") ? TEXT("SM_Brushwood_FiveNeedle") : TEXT("SM_Brushwood_CopperBud")) :
            SeedGroup ? (Command==TEXT("FirGroup") ? TEXT("SM_Compact_SpindleFir") :
            Command==TEXT("BirchGroup") ? TEXT("SM_Compact_Goldstem") :
            Command==TEXT("PineGroup") ? TEXT("SM_Pocket_FiveNeedle") : TEXT("SM_Pocket_CopperBud")) :
            Layered ? (Command==TEXT("YoungFir") ? TEXT("SM_Layered_Steeple") :
            Command==TEXT("YoungBirch") ? TEXT("SM_Layered_Gilded") : TEXT("SM_Layered_Curtain")) :
            YoungSite ? (Command==TEXT("YoungFir") ? TEXT("SM_Midstory_Steeple") :
            Command==TEXT("YoungBirch") ? TEXT("SM_Midstory_Gilded") : TEXT("SM_Midstory_Curtain")) : Drifts ? (Command==TEXT("ShadeSpruce") ? Seedling :
            TEXT("SM_Vale_CopperCurl")) : Command==TEXT("Fir") ? (Low ? TEXT("SM_LowCrown_CandleFir") : Dense ? TEXT("SM_Underspray_CandleFir") : TEXT("SM_Juvenile_CandleFir")) :
            Command==TEXT("Hemlock") ? (Low ? TEXT("SM_LowCrown_BowHemlock") : Dense ? TEXT("SM_Underspray_BowHemlock") : TEXT("SM_Juvenile_BowHemlock")) :
            Command==TEXT("ShadeFir") ? TEXT("SM_Underspray_ShadeFir") :
            Command==TEXT("LayerHemlock") ? TEXT("SM_Underspray_LayerHemlock") :
            Command==TEXT("Rush") ? TEXT("SM_Wetland_SoftRush") : TEXT("SM_Wetland_Bluejoint");
        TArray<UHierarchicalInstancedStaticMeshComponent*> Groups;
        Island.GetComponents(Groups);
        uint32 Rank=0;
        int32 Seen=0;
        bool Found=false;
        for (auto* Batch:Groups)
        {
            if (!Batch || !Batch->IsRegistered() || !Batch->IsVisible() || !Batch->GetStaticMesh() ||
                Batch->GetStaticMesh()->GetName()!=Form ||
                (Drifts && !Batch->ComponentHasTag(TEXT("NeedleBedReview")))) continue;
            for (int32 I=0;I<Batch->GetInstanceCount();++I)
            {
                FTransform Pose;
                if (!Batch->GetInstanceTransform(I,Pose,true)) return false;
                const FVector Root=Origin.InverseTransformPosition(Pose.GetLocation());
                const uint32 H=Coast::Scramble(Island.Digest^uint32(FMath::RoundToInt(Root.X))^
                    Coast::Scramble(uint32(FMath::RoundToInt(Root.Y))));
                ++Seen;
                if (Found && H<=Rank) continue;
                double Z;
                if (!Island.FloorAt(Pose.GetLocation(),Z) || FMath::Abs(Z-Root.Z)>(Drifts ? .02 : 4.)) continue;
                const FVector Aim=Root+FVector(0.,0.,SeedGroup ? 132. : YoungSite ? 180. : Drifts ? 11. : Command==TEXT("Bluejoint") ? 43. : 26.);
                for (int A=0;A<6;++A)
                {
                    const double Bearing=double(H%360u)+60.*A;
                    auto Eye=Root+FRotator(0.,Bearing,0.).Vector()*(SeedGroup ? 550. : YoungSite ? 455. : Drifts ? 92. : 146.);
                    if (!Island.FloorAt(Origin.TransformPosition(Eye),Z)) continue;
                    const double View=(YoungSite || SeedGroup) ? 158. : 99.;
                    Eye.Z=Z+View;
                    if ((YoungSite || SeedGroup) ? FMath::Abs(Eye.Z-Aim.Z)>110. : (Eye.Z<Aim.Z+28. || Eye.Z>Aim.Z+123.)) continue;
                    const auto From=Origin.TransformPosition(Eye);
                    if (Confluence::At(Island,Origin.TransformPosition(Eye-FVector(0.,0.,View))).Body!=Confluence::EBody::Dry ||
                        PC.GetWorld()->SweepTestByChannel(From,Origin.TransformPosition(Aim),FQuat::Identity,
                            ECC_Visibility,FCollisionShape::MakeSphere(9.f))) continue;
                    P=Eye;
                    Target=Aim;
                    Found=true;
                    Rank=H;
                    break;
                }
            }
        }
        if (!Found) return false;
        UE_LOG(LogTemp,Display,TEXT("REGION_PLANT mesh=%s displayed=%d rank=%08x"),Form,Seen,Rank);
    }
    else if (Command==TEXT("Berm") || Command==TEXT("Bay"))
    {
        const auto* Cover=Island.ReadyCanopy();
        if (!Cover || !FParse::Param(FCommandLine::Get(),TEXT("WildwoodCoastReview"))) return false;
        // Fixed comparison eyes. A change in ground must not steer the lens.
        const bool Berm=Command==TEXT("Berm");
        P=Berm ? FVector(-30048.5281,28848.5281,460.5995) : FVector(-39200.,4400.,1711.);
        Target=Berm ? FVector(-29200.,28000.,455.) : FVector(-40400.,4400.,1090.);
        for (size_t N=0;N<Cover->Count();++N)
        {
            const auto Tree=Cover->Parent(N);
            if (!Tree || FMath::Square(P.X*.01-Tree->X)+FMath::Square(P.Y*.01-Tree->Y)<1.) return false;
        }
    }
    else if (Command==TEXT("Headwall") || Command==TEXT("Gravel"))
    {
        if (!Island.IsWildwood() || Island.Digest!=0x996ef6ceu ||
            !FParse::Param(FCommandLine::Get(),TEXT("WildwoodCorries"))) return false;
        const bool Bank=Command==TEXT("Gravel");
        P=Bank ? FVector(8977.6318,-4409.6169,642.1471) : FVector(4771.8,346.3,932.86);
        Target=Bank ? FVector(9270.314,-5063.618,370.774) : P+FRotator(20.55028,90.,0.).Vector()*6000.;
    }
    else if (Command==TEXT("Divide"))
    {
        P=FVector(16400.,-9700.,11800.);
        Target=FVector(4200.,0.,1300.);
    }
    else
    {
        // Traverse each axis in an odd stride. A fixed key makes the same
        // landscape repeatable even when the rendering layer is replaced.
        // The ordinary Grove is ranked by site potential. These independent
        // views require actual deposition from the accepted population.
        const bool Needles=Command==TEXT("NeedleFloor"), Leaves=Command==TEXT("LeafFloor");
        const bool Deposits=Needles || Leaves;
        if (Deposits && (!Island.IsWildwood() || !FParse::Param(FCommandLine::Get(),TEXT("WildwoodFloorSurvey"))))
            return false;
        // Blind stratified floor survey. Select by accepted neighbours only,
        // without filtering for shade, litter, richness or the displayed mesh.
        const bool Square=SampleSites && Command.Len()==7 && Command.StartsWith(TEXT("Square")) &&
            Command[6]>='0' && Command[6]<='3';
        const bool Community=SampleSites && Command==TEXT("Stand");
        const bool Hillside=SampleSites && Command==TEXT("Slope");
        const bool Forest=Command==TEXT("Grove") || Deposits || Community || Square, Rock=Command==TEXT("Crag");
        const bool High=Command==TEXT("Summit"), Beach=Command==TEXT("Shore");
        const bool Meadow=Command==TEXT("Margin");
        if (!(Forest || Rock || High || Beach || Meadow || Hillside)) return false;
        TArray<FVector> Exclusions;
        TArray<UHierarchicalInstancedStaticMeshComponent*> Groups;
        Island.GetComponents(Groups);
        for (auto* Group:Groups)
        {
            if (!Island.Boulder || Group->GetStaticMesh()!=Island.Boulder) continue;
            const auto Bounds=Island.Boulder->GetBoundingBox();
            for (int32 J=0;J<Group->GetInstanceCount();++J)
            {
                FTransform Pose;
                if (!Group->GetInstanceTransform(J,Pose,true)) return false;
                const auto Centre=Origin.InverseTransformPosition(Pose.TransformPosition(Bounds.GetCenter()));
                Exclusions.Emplace(Centre.X,Centre.Y,Bounds.GetExtent().Size()*Pose.GetMaximumAxisScale()+28.);
            }
        }
        const auto* Parents=Island.ReadyCanopy();
        bool Found=false;
        for (uint32 I=0;I<65536;++I)
        {
            const uint32 Salt=SampleSites ? (Community ? 0x1e47u : 0xc381u) : Needles ? 0xb721u : Leaves ? 0x387du : 0u;
            const uint32 Key=Square ? (I*27581u+Coast::Scramble(Island.Digest^0x8835d10bu))&65535u :
                (I*27581u+Island.Digest+Salt)&65535u;
            const double X=4.*(int(Key%256)-128),Y=4.*(int(Key/256)-128);
            if (FMath::Abs(X)>438. || FMath::Abs(Y)>438. || X*X+Y*Y<140.*140.) continue;
            if (Square && int(X>=0.)+2*int(Y>=0.)!=Command[6]-'0') continue;
            const auto S=Grid->At(X,Y);
            if (!S || S->ElevationM<1.4 || S->ChannelM<16.) continue;
            const double Grade=std::tan(S->SlopeRad);
            const auto H=Verdant::Wildwood::Habitat(Grid->Field,X,Y,S->ElevationM,Grade,S->Moisture);
            if (Deposits)
            {
                if (!Parents || Grade>=.35 || H.Woods<=.5) continue;
                const auto Mat=Parents->At(*Grid,X,Y);
                if (!Mat || (Needles ? Mat->Needles : Mat->Leaves)<.32) continue;
            }
            if (SampleSites && Meadow)
            {
                // A local transition, not the broad centre of a meadow.
                bool Edge=false;
                for (const int Offset:{-12,12})
                {
                    const auto Next=Grid->At(X+Offset,Y);
                    if (!Next || Next->ElevationM<1.4 || Next->ChannelM<16.) continue;
                    const auto Adjacent=Verdant::Wildwood::Habitat(Grid->Field,X+Offset,Y,
                        Next->ElevationM,std::tan(Next->SlopeRad),Next->Moisture);
                    Edge|=Adjacent.Meadow<.42;
                }
                if (!Edge) continue;
            }
            if (!(Hillside && Grade>.38 && Grade<.74 && S->ElevationM>12.) &&
                !(Forest && (Deposits || Square || (H.Woods>.84 && Grade<.28))) &&
                !(Meadow && H.Meadow>.58 && Grade<.22 && S->CoastM>30.) &&
                !(Rock && S->Bedrock>.8 && Grade>.8) &&
                !(High && S->ElevationM>67. && Grade<.51) &&
                !(Beach && S->ElevationM<3. && S->CoastM<14. && Grade<.32)) continue;
            Target=FVector(X*100., Y*100., S->ElevationM*100.);
            const auto Down=FVector(S->NormalX,S->NormalY,0.).GetSafeNormal();
            if (Square)
            {
                double LocalFloor;
                if (!Parents || !Island.FloorAt(Origin.TransformPosition(Target),LocalFloor)) continue;
                Target.Z=LocalFloor;
                P=Target+FVector(0.,0.,160.);
                if (PC.GetWorld()->OverlapBlockingTestByChannel(Origin.TransformPosition(P),
                    FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(12.f))) continue;
            }
            else if (Beach || High)
            {
                P=Target+FVector(0.,0.,180.);
                Target+=Down*2000.-FVector(0.,0.,High ? 600. : 230.);
            }
            else if (Community || Hillside)
            {
                if (Down.IsNearlyZero() || (Community && !Parents)) continue;
                P=Target+Down*(Hillside ? 1020. : 460.);
                double LocalFloor;
                if (!Island.FloorAt(Origin.TransformPosition(P),LocalFloor)) continue;
                P.Z=LocalFloor+158.;
                Target.Z+=24.;
                if (PC.GetWorld()->SweepTestByChannel(Origin.TransformPosition(P),Origin.TransformPosition(Target),
                    FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(7.f))) continue;
            }
            else P=Target+Down*(Rock ? 450. : 123.)+FVector(0.,0.,Rock ? 84. : 168.);
            if (Exclusions.ContainsByPredicate([&](const FVector& Disk)
                {return FVector::DistSquared2D(P,Disk)<FMath::Square(Disk.Z);})) continue;
            if (Forest && Parents)
            {
                int Neighbours=0;
                bool Inside=false;
                for (size_t N=0;N<Parents->Count();++N)
                {
                    const auto Tree=Parents->Parent(N);
                    if (!Tree) return false;
                    const double D=FMath::Square(P.X*.01-Tree->X)+FMath::Square(P.Y*.01-Tree->Y);
                    if (D<1.) { Inside=true; break; }
                    if (D<=144.) ++Neighbours;
                }
                if (Inside || Neighbours<4) continue;
            }
            // Do not aim the vista through a ridge or accept a buried eye.
            bool Clear=true;
            const int Steps=(High || Hillside || Community) ? 48 : 1;
            for (int J=0;J<Steps;++J)
            {
                const FVector Q=P+(Target-P)*(double(J)/Steps);
                double ProbeFloor;
                if (!Island.FloorAt(Origin.TransformPosition(Q),ProbeFloor) || ProbeFloor+(J==0 ? 84. : 5.)>Q.Z)
                { Clear=false; break; }
            }
            if (!Clear) continue;
            if (SampleSites)
            {
                UE_LOG(LogTemp,Display,TEXT("REGION_SAMPLE site=%s index=%u grid=%u grade=%.4f height=%.3f woods=%.4f meadow=%.4f rock=%.4f coast=%.3f"),
                    *Command,I,Key,Grade,S->ElevationM,H.Woods,H.Meadow,S->Bedrock,S->CoastM);
            }
            if (Deposits)
            {
                const auto Mat=Parents->At(*Grid,X,Y);
                if (!Mat) return false;
                UE_LOG(LogTemp,Display,TEXT("REGION_DUFF site=%s rank=%u radius_m=%.2f needles=%.6f leaves=%.6f moss=%.6f"),
                    *Command,I,FMath::Sqrt(X*X+Y*Y),Mat->Needles,Mat->Leaves,Mat->Moss);
            }
            Found=true;
            break;
        }
        if (!Found) return false;
    }
    double Surface;
    if (!Island.FloorAt(Origin.TransformPosition(P),Surface)) return false;
    P.Z=FMath::Max(P.Z,Surface+84.);
    if (SampleSites)
        UE_LOG(LogTemp,Display,TEXT("REGION_CLEARANCE site=%s eye_cm=%.3f"),*Command,P.Z-Surface);
    if (!Camera)
    {
        FActorSpawnParameters Spawn;
        Spawn.ObjectFlags|=RF_Transient;
        Camera=PC.GetWorld()->SpawnActor<ACameraActor>(Origin.TransformPosition(P),FRotator::ZeroRotator,Spawn);
        if (!Camera) return false;
        Camera->Tags.Add(Tag);
    }
    // Same surveyed eye. Look down the bend where the birches overhang
    // the stream. No tracking, no change to the point used by the wind.
    const bool Downbend=Wake && Island.Digest==0x845b1ddbu &&
        FParse::Param(FCommandLine::Get(),TEXT("ZephyrBranch")) &&
        FParse::Param(FCommandLine::Get(),TEXT("ZephyrDownbend"));
    if (Downbend) Target=FVector(1956.,-5013.,969.);
    Camera->GetCameraComponent()->SetFieldOfView(Downbend ? 24.f : 83.f);
    Camera->SetActorLocationAndRotation(Origin.TransformPosition(P),Origin.TransformVector(Target-P).Rotation());
    PC.SetViewTarget(Camera);
    UE_LOG(LogTemp,Display,TEXT("REGION_SITE name=%s digest=%08x xyz=%.2f,%.2f,%.2f target=%.2f,%.2f,%.2f"),
        *Command,Island.Digest,P.X,P.Y,P.Z,Target.X,Target.Y,Target.Z);
    return true;
}
#endif

void ReviewOpenBook(const TArray<FString>& Args,UWorld* World)
{
    const TCHAR* Cmd=FCommandLine::Get();
    if (!World || World->WorldType!=EWorldType::Game || World->GetNetMode()!=NM_Standalone ||
        Args.Num()!=1 || !FParse::Param(Cmd,TEXT("BookRoute")) ||
        !FParse::Param(Cmd,TEXT("WaymarkTest")) || !FParse::Param(Cmd,TEXT("SaveToUserDir")) ||
        !FParse::Param(Cmd,TEXT("RenderOffscreen")) || !FParse::Param(Cmd,TEXT("unattended")) ||
        !FSlateApplication::IsInitialized()) return;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
    FString Dir;
    if (Root.IsEmpty() || !FParse::Value(Cmd,TEXT("UserDir="),Dir) ||
        !FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests")) ||
        !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("BookRoute-")) ||
        !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir)) return;
    auto* PC=World->GetFirstPlayerController();
    auto* HUD=PC && PC->IsLocalController() ? Cast<AWayfinderHUD>(PC->GetHUD()) : nullptr;
    if (Args[0].StartsWith(TEXT("Radiance")) && HUD && FParse::Param(Cmd,TEXT("RadiancePackagedProof")))
    {
        const bool Ok=HUD->ProbeRadianceCommand(Args[0]);
        UE_LOG(LogTemp,Display,TEXT("RADIANCE_QUAL command=%s ok=%d"),*Args[0],int(Ok));
        return;
    }
    if (Args[0].StartsWith(TEXT("Lantern")) && HUD && FParse::Param(Cmd,TEXT("LanternTwinSmoke")))
    {
        const bool Ok=HUD->ProbeLanternCommand(Args[0]);
        UE_LOG(LogTemp,Display,TEXT("LANTERN_ROUTE command=%s ok=%d"),*Args[0],int(Ok));
        return;
    }
#if WITH_EDITOR
    if (Args[0].StartsWith(TEXT("ForestFace")) && Args[0].Len()==11 &&
        FChar::IsDigit(Args[0][10]) && HUD && !HUD->IsFieldMenuOpen() && PC->GetCharacter() &&
        FParse::Param(Cmd,TEXT("HeightStudy")) && FParse::Param(Cmd,TEXT("ForestClimate")) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        for (TActorIterator<AIsland> It(World);It;++It)
        {
            auto& Site=**It;
            if (!Site.IsWildwood() || !Site.HasAuthority()) continue;
            const int32 Face=Args[0][10]-TEXT('0');
            // Additional editor climates use the existing noon/cloud review
            // values and the stock island transition. Never edit a saved face.
            if (Face==5 && Site.Faces.Num()==5)
            {
                for (int32 Index=5;Index<=8;++Index)
                {
                    auto Profile=Site.Faces[1];
                    const bool Grey=Index==6;
                    Profile.Title=Grey ? TEXT("Overcast") : Index==5 ? TEXT("Noon") :
                        Index==7 ? TEXT("Afternoon") : TEXT("Sunset");
                    Profile.Elevation=Index==8 ? 1.f : Index==7 ? 32.f : 61.f;
                    Profile.Yaw=Index>=7 ? -23.f : 157.f;
                    Profile.Light=Grey ? 2.f : Index==8 ? 1.f : 9.f;
                    Profile.Kelvin=Index==8 ? 3600.f : Index==7 ? 5500.f : 6500.f;
                    Profile.Sky=Grey ? 1.35f : 1.15f;
                    Profile.CloudCover=Grey ? .29f : -.35f;
                    Profile.CloudDensity=Grey ? .031f : .005f;
                    Site.Faces.Add(Profile);
                }
            }
            if (Site.Faces.IsValidIndex(Face) && Site.SelectFace(Face))
                UE_LOG(LogTemp,Display,TEXT("WOOD_FACE f=%llu slot=%d title=%s"),GFrameCounter,Face,*Site.Faces[Face].Title);
            break;
        }
        return;
    }
    if (Args[0].StartsWith(TEXT("LiftAim")) && HUD && !HUD->IsFieldMenuOpen() && PC->GetCharacter() &&
        FParse::Param(Cmd,TEXT("TetherReview")) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        FString PitchText,YawText;
        if (!Args[0].Mid(7).Split(TEXT("_"),&PitchText,&YawText)) return;
        PC->SetControlRotation(FRotator(FMath::Clamp(FCString::Atof(*PitchText),-85.f,85.f),FCString::Atof(*YawText),0.));
        UE_LOG(LogTemp,Display,TEXT("LIFT_AIM pos=%s dir=%s"),*PC->GetCharacter()->GetActorLocation().ToString(),*PC->GetControlRotation().ToString());
        return;
    }
    if (Args[0].StartsWith(TEXT("Low")) && HUD && !HUD->IsFieldMenuOpen() &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        if (!ExplorerCrouchReview::Run(PC,Args[0]))
        {
            UE_LOG(LogTemp,Warning,TEXT("LOW_REJECT %s"),*Args[0]);
        }
        return;
    }
    if (Args[0]==TEXT("ProvinceCheck") && HUD && HUD->IsFieldMenuOpen() &&
        FParse::Param(Cmd,TEXT("ProvincePassage")) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        const bool Passed=WayfinderII::InspectSurvey(*World);
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_CHECK accepted=%d"),int(Passed));
        return;
    }
    if (FParse::Param(Cmd,TEXT("WorkshopReview")) && Args[0].StartsWith(TEXT("Bench")) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        const bool Accepted=HUD && HUD->ReviewWorkshop(Args[0]);
        UE_LOG(LogTemp,Display,TEXT("BENCH_REVIEW command=%s accepted=%d"),*Args[0],int32(Accepted));
        return;
    }
    if (HUD && !HUD->IsFieldMenuOpen() && PC->GetCharacter() &&
        FParse::Param(Cmd,TEXT("VerdantRoam")) && FParse::Param(Cmd,TEXT("CoveMenuReview")) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        for (TActorIterator<AIsland> It(World);It;++It)
        {
            AIsland* Site=*It;
            if (Site && ReviewRegion(*PC,*Site,Args[0])) return;
        }
        UE_LOG(LogTemp,Warning,TEXT("REGION_REJECT site=%s"),*Args[0]);
        return;
    }
    if (Args[0]==TEXT("CheckReturn") && HUD && !HUD->IsFieldMenuOpen() && PC->GetCharacter() &&
        FParse::Param(Cmd,TEXT("WildwoodRidge")) && FParse::Param(Cmd,TEXT("CheckRidgeRollback")) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        // Exercise the real failed-landing path without writing a damaged save.
        namespace J=Verdant::CoveSelection;
        for (TActorIterator<AIsland> It(World);It;++It)
        {
            auto& Site=**It;
            if (!Site.IsVerdantJourney() || Site.Digest!=J::Ridge.Digest) continue;
            auto* Walker=PC->GetCharacter();
            const FGuid Id=Site.WorldId;
            const auto Here=Walker->GetActorLocation();
            auto* Mark=NewObject<UWaymark>();
            Mark->Schema=Site.Recipe.WaymarkSchema();
            Mark->Region=FName(TEXT("L_Windward"));
            Mark->AuthoredRevision=Site.AuthoredRevision;
            Mark->WorldId=Id;
            Mark->Recipe=Site.Recipe;
            Mark->TerrainDigest=J::Wildwood.Digest;
            bool Fallback=false;
            const bool Conflict=!Site.Visit(*Mark,Walker,Fallback) && Site.Digest==J::Ridge.Digest;
            Mark->WorldId=FGuid::NewGuid();
            Mark->Schema=1;
            Mark->Recipe.ForestVersion=0;
            Mark->Recipe.BankEdition=0;
            Mark->Recipe.Version=7;
            Mark->TerrainDigest=AIsland::RecipeDigest(Mark->Recipe)^1u;
            const bool Refused=!Site.Visit(*Mark,Walker,Fallback);
            const bool Restored=Site.WorldId==Id && Site.Digest==J::Ridge.Digest && Site.IsVerdantJourney() &&
                Site.IsWildwood() && Walker->GetActorLocation().Equals(Here,.01);
            UE_LOG(LogTemp,Display,TEXT("RIDGE_RETURN conflict=%d refused=%d restored=%d id=%s"),
                int(Conflict),int(Refused),int(Restored),*Id.ToString(EGuidFormats::Digits));
            return;
        }
        return;
    }
    const bool UplandLook=FParse::Param(Cmd,TEXT("UplandLook")) &&
        FParse::Param(Cmd,TEXT("VerdantGenesis")) && FParse::Param(Cmd,TEXT("ValleyUplands")) &&
        FParse::Param(Cmd,TEXT("ValleyPilot")) && FParse::Param(Cmd,TEXT("ValleyForest")) &&
        !FParse::Param(Cmd,TEXT("LoadWaymark"));
    // Hold the same viewing directions in the two isolated west walks.
    // The normal camera, movement inputs and collision still move the pawn.
    if (HUD && !HUD->IsFieldMenuOpen() && PC->GetCharacter() &&
        (UplandLook || (FParse::Param(Cmd,TEXT("CoveMenuReview")) &&
            (FParse::Param(Cmd,TEXT("CoveWest")) != FParse::Param(Cmd,TEXT("CoveWestControl"))))) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        for (TActorIterator<AIsland> It(World);It;++It)
        {
            if (UplandLook ? (It->IsVerdantCove() || !It->ReadyValley() || It->Digest!=0x1d843395u)
                           : !It->IsVerdantCove()) continue;
            if (UplandLook && Args[0]==TEXT("Canopy")) PC->SetControlRotation(FRotator(5.,-135.,0.));
            else if (UplandLook && Args[0]==TEXT("ReturnUpland")) PC->SetControlRotation(FRotator(3.,45.,0.));
            else if (UplandLook && Args[0]==TEXT("Roots")) PC->SetControlRotation(FRotator(-12.,-135.,0.));
            else if (Args[0]==TEXT("West")) PC->SetControlRotation(FRotator(12.,180.,0.));
            else if (Args[0]==TEXT("Southwest")) PC->SetControlRotation(FRotator(3.,-130.,0.));
            else if (Args[0]==TEXT("Northeast")) PC->SetControlRotation(FRotator(3.,50.,0.));
            else if (Args[0]==TEXT("Observe"))
            {
                FVector Eye;
                FRotator View;
                PC->GetPlayerViewPoint(Eye,View);
                const auto Feet=It->GetActorTransform().InverseTransformPosition(PC->GetCharacter()->GetActorLocation());
                const auto Local=It->GetActorTransform().InverseTransformPosition(Eye);
                UE_LOG(LogTemp,Display,TEXT("COVE_WEST_VIEW pawn=%.3f,%.3f,%.3f eye=%.3f,%.3f,%.3f rot=%.4f,%.4f"),
                    Feet.X,Feet.Y,Feet.Z,Local.X,Local.Y,Local.Z,View.Pitch,View.Yaw);
            }
            return;
        }
    }
#endif
    if (!HUD || !HUD->IsFieldMenuOpen()) return;
    if (Args[0]==TEXT("Frame"))
    {
        FScreenshotRequest::RequestScreenshot(true);
        return;
    }
    if (FParse::Param(Cmd,TEXT("ProvincePassage")))
    {
        if (Args[0].StartsWith(TEXT("TypeSeed")))
        {
            const FString Digits=Args[0].Mid(8);
            if (Digits.IsEmpty() || Digits.Len()>10 || !Digits.IsNumeric()) return;
            for (const TCHAR C:Digits)
                FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(C,FModifierKeysState(),0,false));
            return;
        }
        for (const FKey& Key : {EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::SpaceBar,EKeys::F,EKeys::O,EKeys::T,EKeys::K,EKeys::E,EKeys::V})
        {
            const bool Down=Args[0]==TEXT("Hold")+Key.ToString();
            if (!Down && Args[0]!=TEXT("Lift")+Key.ToString()) continue;
            const FKeyEvent Event(Key,FModifierKeysState(),0,false,0,0);
            auto& Slate=FSlateApplication::Get();
            if (Down) Slate.ProcessKeyDownEvent(Event);
            else Slate.ProcessKeyUpEvent(Event);
            return;
        }
    }
    for (const FKey& Key : {EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::Enter,EKeys::Escape})
    {
        if (Args[0]!=Key.ToString()) continue;
        const FKeyEvent Event(Key,FModifierKeysState(),0,false,0,0);
        auto& Slate=FSlateApplication::Get();
        const bool Handled=Slate.ProcessKeyDownEvent(Event);
        Slate.ProcessKeyUpEvent(Event);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_BOOK key=%s handled=%d"),*Args[0],int32(Handled));
        return;
    }
}
FAutoConsoleCommandWithWorldAndArgs BookRouteCommand(
    TEXT("Genesis.BookRoute"),TEXT("Private offscreen book verification"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ReviewOpenBook),ECVF_Cheat);
}
#endif
