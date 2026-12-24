#if UE_BUILD_DEVELOPMENT
#include "WayfinderHUD.h"
#include "WayfinderMenu.h"
#include "../Verdant/Biosphere/Woodland.h"
#include "../Verdant/LanternRules.h"
#include "../Verdant/LanternPalette.h"
#include "../Verdant/Zephyr/GroundContactWitness.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "PrimitiveSceneProxy.h"
#if WITH_EDITOR
#include "MeshCardBuild.h"
#include "RenderingThread.h"
#endif
#include "Animation/TransformProviderData.h"
#include "Engine/SkeletalMesh.h"
#include "DynamicWindSkeletalData.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "HAL/IConsoleManager.h"

bool AWayfinderHUD::ProbeLanternCommand(const FString& Command)
{
    const TCHAR* Cmd=FCommandLine::Get();
    FString Dir;
    if (!FApp::IsUnattended() || !FParse::Param(Cmd,TEXT("GenesisPackageSmoke")) ||
        !FParse::Param(Cmd,TEXT("LanternTwinSmoke")) || !FParse::Param(Cmd,TEXT("RenderOffscreen")) ||
        !FParse::Param(Cmd,TEXT("SaveToUserDir")) || !FParse::Value(Cmd,TEXT("UserDir="),Dir) ||
        !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("BookRoute-Lantern")) ||
        !Session || !Session->PC.IsValid() || GetNetMode()!=NM_Standalone) return false;
    auto* PC=Session->PC.Get();
    if (Command==TEXT("LanternOpen")) { if (!Menu) OpenFieldMenu(); return Menu.IsValid(); }
    const bool Motion=Command.StartsWith(TEXT("LanternMotion"));
    const bool WindProbe=Command.StartsWith(TEXT("LanternWind"));
    const bool SkyProbe=Command.StartsWith(TEXT("LanternSkyCapture"));
    const bool GroundWeather=Command==TEXT("LanternGroundDry") || Command==TEXT("LanternGroundWet");
    const bool GroundStart=Command==TEXT("LanternGroundStartLeaf") || Command==TEXT("LanternGroundStartTwig") ||
        Command==TEXT("LanternGroundStartLeafNear") || Command==TEXT("LanternGroundStartTwigNear") || Command==TEXT("LanternGroundStartTwigFar");
    const bool GroundAim=GroundStart || Command==TEXT("LanternGroundAimLeaf") || Command==TEXT("LanternGroundAimTwig");
    const bool GroundInventory=Command==TEXT("LanternGroundInventory");
    if (!Command.StartsWith(TEXT("LanternSite")) && !Motion && !WindProbe && !GroundWeather && !GroundAim && !GroundInventory && !SkyProbe)
    {
        const TCHAR* Label=Command==TEXT("LanternValleys") ? TEXT("Explore Verdant Valleys") :
            Command==TEXT("LanternTwin") ? TEXT("Wildwood \u2014 Lantern Hollow") : Command==TEXT("LanternControl") ? TEXT("Wildwood") :
            Command==TEXT("LanternResume") ? TEXT("Return to the world") : Command==TEXT("LanternReturn") ? TEXT("Return to Windward") :
            Command==TEXT("LanternLeave") ? TEXT("Leave Wildwood") : nullptr;
        if (!Label || !Menu) return false;
        const int32 Index=Menu->Rows.IndexOfByPredicate([&](const FFieldRow& Row){return Row.Label==Label && !!Row.Execute;});
        if (Index==INDEX_NONE) return false;
        Menu->FocusRow(Index); Menu->Choose(Index); return true;
    }
    auto* Island=Session->Island(); auto* Walker=PC->GetCharacter();
    if (!Island || !Walker || Menu || !Island->Ready || !Verdant::Lantern::Rules::Control(Island->Recipe.Seed,Island->Digest,Island->Recipe.ForestVersion,Island->Recipe.BankEdition)) return false;
    const auto* Grid=Island->ReadyValley(); const auto* Stand=Island->ReadyCanopy();
    if (!Grid || !Stand || !Verdant::Lantern::Rules::Control(Island->Recipe.Seed,Island->Digest,Island->Recipe.ForestVersion,Island->Recipe.BankEdition,Grid->Producer)) return false;
#if WITH_EDITOR
    if(SkyProbe)
    {
        if(!Island->LanternComparison || !FParse::Param(Cmd,TEXT("LanternCacheVisualiser")) ||
            !FParse::Param(Cmd,TEXT("LanternLightingReadback")) || !FParse::Param(Cmd,TEXT("LanternSkySnapshotTrial")))return false;
        TArray<USkyLightComponent*> Skies;
        for(TActorIterator<ASkyLight> It(Island->GetWorld());It;++It)
            if(auto* Sky=It->FindComponentByClass<USkyLightComponent>();Sky && Sky->IsRegistered() && Sky->IsVisible())Skies.Add(Sky);
        if(Skies.Num()!=1)return false;
        auto* Sky=Skies[0];
        if(Command==TEXT("LanternSkyCaptureStart"))
        {
            if(!Sky->IsRealTimeCaptureEnabled())return false;
            Sky->SetRealTimeCapture(false);Sky->RecaptureSky();
            UE_LOG(LogTemp,Display,TEXT("LANTERN_SKY_SNAPSHOT start realtime=%d source=%d"),int32(Sky->IsRealTimeCaptureEnabled()),int32(Sky->SourceType));
            return !Sky->IsRealTimeCaptureEnabled();
        }
        if(Command==TEXT("LanternSkyCaptureRead"))
        {
            if(Sky->IsRealTimeCaptureEnabled() || !Sky->GetProcessedSkyTexture())return false;
            // Native non-realtime capture coefficients belong to the render
            // thread. Read the engine's actual completed CPU-synchronized SH
            // there, never confuse this with real-time GPU irradiance data.
            ENQUEUE_RENDER_COMMAND(LanternReadSkySnapshot)([Sky](FRHICommandListImmediate&)
            {
                const auto SH=Sky->GetIrradianceEnvironmentMap();
                UE_LOG(LogTemp,Display,TEXT("LANTERN_SKY_SNAPSHOT sampled_dc=%.8g,%.8g,%.8g processed=1"),SH.R.V[0],SH.G.V[0],SH.B.V[0]);
            });
            FlushRenderingCommands();
            return true;
        }
        if(Command==TEXT("LanternSkyCaptureRestore"))
        {
            Sky->SetRealTimeCapture(true);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_SKY_SNAPSHOT restored=%d"),int32(Sky->IsRealTimeCaptureEnabled()));
            return Sky->IsRealTimeCaptureEnabled();
        }
        return false;
    }
#endif
    if (GroundWeather)
    {
        if (!Verdant::Zephyr::Witness::Enabled(GetWorld())) return false;
        // The existing actual rain transition drives the entire world,
        // including surface water. Never set a sole or dust test result.
        return Island->SetRainIntensity(Command==TEXT("LanternGroundWet") ? 1.f : 0.f);
    }
    if (GroundInventory)
    {
        if (!Verdant::Zephyr::Witness::Enabled(GetWorld())) return false;
        TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Groups(Island);
        uint32 Codes=0; int Live=0,Leaf=0,Twig=0;
        for (auto* Group:Groups)
        {
            if (!IsValid(Group) || !Group->ComponentHasTag(TEXT("GroundContactLitter"))) continue;
            unsigned Code=0;
            for (const FName Tag:Group->ComponentTags)
            {
                const auto Text=Tag.ToString();
                if (Text.StartsWith(TEXT("GroundContactCode"))) Code=FCString::Atoi(*Text.RightChop(17));
            }
            const bool Ready=Group->IsRegistered() && Group->IsVisible() && !Group->bHiddenInGame &&
                !Group->IsAsyncBuilding() && Group->IsTreeFullyBuilt() && !Group->IsQueryCollisionEnabled();
            const auto Bounds=Group->Bounds.GetBox();
            const int Count=Group->GetInstanceCount();
            const auto Asset=Group->GetStaticMesh() ? Group->GetStaticMesh()->GetPathName() : FString(TEXT("none"));
            UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_GROUP code=%u mesh=%s count=%d registered=%d visible=%d hidden=%d async=%d tree=%d collision=%d min_x=%.2f min_y=%.2f max_x=%.2f max_y=%.2f"),
                Code,*Asset,Count,int(Group->IsRegistered()),int(Group->IsVisible()),int(Group->bHiddenInGame),
                int(Group->IsAsyncBuilding()),int(Group->IsTreeFullyBuilt()),int(Group->IsQueryCollisionEnabled()),
                Bounds.Min.X,Bounds.Min.Y,Bounds.Max.X,Bounds.Max.Y);
            if (Ready && Count>0 && Code>=401 && Code<=410 && Group->GetStaticMesh())
            {
                Codes|=1u<<(Code-401); Live+=Count;
                if (Code<=406) Leaf+=Count;
                if ((Code==407 || Code==408) && Asset.Contains(TEXT("/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_"))) Twig+=Count;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_INVENTORY codes=%u live=%d leaves=%d stock_twigs=%d"),Codes,Live,Leaf,Twig);
        return Codes==1023u && Leaf>0 && Twig>0;
    }
    if (GroundAim)
    {
        if (!Verdant::Zephyr::Witness::Enabled(GetWorld()) || !Walker->GetCharacterMovement()->IsMovingOnGround() ||
            Walker->GetVelocity().Size2D()>10.) return false;
        const bool Twig=Command.Contains(TEXT("Twig"));
        const double StandOff=Command.EndsWith(TEXT("Near")) ? 105. : Command.EndsWith(TEXT("Far")) ? 185. : 140.;
        const FVector Start=Walker->GetActorLocation();
        const auto* Capsule=Walker->GetCapsuleComponent();
        if (!Capsule) return false;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(GroundWitnessAim),false,Walker);
        const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight());
        TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Groups(Island);
        struct Target {unsigned Code; int32 Index; FString Asset; FVector Point,Axis; double Distance;};
        TArray<Target> Candidates;
        int Reads=0,LocalHits=0;
        constexpr int MaxPrivateReads=24000;
        for (auto* Group:Groups)
        {
            if (!IsValid(Group) || !Group->IsRegistered() || !Group->IsVisible() || Group->bHiddenInGame || Group->IsAsyncBuilding() || !Group->IsTreeFullyBuilt() ||
                !Group->ComponentHasTag(TEXT("GroundContactLitter")) || Group->IsQueryCollisionEnabled() || !Group->GetStaticMesh()) continue;
            unsigned Code=0;
            for (const FName Tag:Group->ComponentTags)
            {
                const auto Text=Tag.ToString();
                if (Text.StartsWith(TEXT("GroundContactCode"))) Code=FCString::Atoi(*Text.RightChop(17));
            }
            if (Twig ? Code!=407 && Code!=408 : Code<401 || Code>406) continue;
            const auto Asset=Group->GetStaticMesh()->GetPathName();
            if (Twig && !Asset.EndsWith(Code==407 ? TEXT("SM_Litter_ForkedTwig.SM_Litter_ForkedTwig") : TEXT("SM_Litter_StormStick.SM_Litter_StormStick"))) continue;
            const auto Near=Group->GetInstancesOverlappingSphere(Start,GroundStart ? 5200.f : 2000.f,true);
            LocalHits+=Near.Num();
            // Survey-start is a private one-shot readback, with a hard cap.
            // The production step path remains a strictly local spatial query.
            const int N=GroundStart ? Group->GetInstanceCount() : Near.Num();
            for (int I=0;I<N && Reads<MaxPrivateReads;++I)
            {
                ++Reads;
                const int32 Index=GroundStart ? I : Near[I];
                FTransform Pose;
                if (!Group->GetInstanceTransform(Index,Pose,true) || Pose.GetScale3D().IsNearlyZero()) continue;
                // Aim at the existing actual stock fracture section, not its
                // far branch/trunk tip. Nothing is placed or moved by the test.
                const FVector Point=Twig ? Pose.TransformPosition(FVector(Code==407 ? -8.305:-12.265,0.,0.)) : Pose.GetLocation();
                const double Distance=FVector::Dist2D(Start,Point);
                if (GroundStart || (Distance>=150. && Distance<=1850.))
                    Candidates.Add({Code,Index,Asset,Point,Pose.GetRotation().GetAxisX().GetSafeNormal2D(),Distance});
            }
        }
        Candidates.Sort([](const Target& A,const Target& B)
        {
            if (A.Distance!=B.Distance) return A.Distance<B.Distance;
            if (A.Code!=B.Code) return A.Code<B.Code;
            return A.Index<B.Index;
        });
        UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_CANDIDATES twig=%d survey_start=%d direct_reads=%d local_hits=%d eligible=%d"),int(Twig),int(GroundStart),Reads,LocalHits,Candidates.Num());
        int Tried=0;
        for (const auto& Target:Candidates)
        {
            if (++Tried>32) break;
            for (int Heading=0;Heading<(GroundStart ? 8:1);++Heading)
            {
            const FVector Direction=GroundStart ? FRotator(0.,45.*Heading,0.).RotateVector(Target.Axis.IsNearlyZero() ? FVector::ForwardVector : Target.Axis) : (Target.Point-Start).GetSafeNormal2D();
            if (Direction.IsNearlyZero()) continue;
            FVector Approach=GroundStart ? Target.Point-Direction*StandOff : Start;
            const double Distance=GroundStart ? StandOff : Target.Distance;
            if (GroundStart)
            {
                double Ground;
                if (!Island->FloorAt(Approach,Ground)) continue;
                Approach.Z=Ground+Capsule->GetScaledCapsuleHalfHeight()+4.;
                const auto E=Island->SampleEnvironment(Approach);
                if (!E.bValid || E.Water.Valid || GetWorld()->OverlapBlockingTestByChannel(Approach,FQuat::Identity,ECC_Pawn,Shape,Params)) continue;
            }
            FVector Last=Approach; bool Clear=true;
            // Check a real navigable corridor beyond the item. These read-only
            // queries do not teleport the walker or call the sole machinery.
            const int Steps=FMath::CeilToInt((Distance+90.)/40.);
            for (int I=1;I<=Steps;++I)
            {
                FVector Step=Approach+Direction*40.*I; double Ground;
                if (!Island->FloorAt(Step,Ground)) {Clear=false;break;}
                Step.Z=Ground+Capsule->GetScaledCapsuleHalfHeight()+4.;
                const auto E=Island->SampleEnvironment(Step);
                FHitResult Hit;
                if (!E.bValid || E.Water.Valid || FMath::Abs(Step.Z-Last.Z)>21. ||
                    GetWorld()->OverlapBlockingTestByChannel(Step,FQuat::Identity,ECC_Pawn,Shape,Params) ||
                    GetWorld()->SweepSingleByChannel(Hit,Last,Step,FQuat::Identity,ECC_Pawn,Shape,Params))
                {Clear=false;break;}
                Last=Step;
            }
            if (!Clear) continue;
            const double Yaw=Direction.Rotation().Yaw;
            // Survey-start placement is the existing private station mechanism,
            // not movement through the item. All contact comes after held W.
            if (GroundStart)
            {
                if (!Walker->TeleportTo(Approach,FRotator(0.,Yaw,0.))) continue;
                Walker->GetCharacterMovement()->StopMovementImmediately();
                Approach=Walker->GetActorLocation();
            }
            PC->SetControlRotation(FRotator(-18.,Yaw,0.));
            UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_AIM code=%u index=%d mesh=%s distance_cm=%.3f start_x=%.3f start_y=%.3f start_z=%.3f target_x=%.3f target_y=%.3f target_z=%.3f yaw=%.3f natural=1 survey_start=%d synthetic_contact=0"),
                Target.Code,Target.Index,*Target.Asset,Distance,Approach.X,Approach.Y,Approach.Z,Target.Point.X,Target.Point.Y,Target.Point.Z,Yaw,int(GroundStart));
            return true;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("GROUND_WITNESS_AIM_MISS twig=%d candidates=%d checked=%d"),int(Twig),Candidates.Num(),Tried);
        return false;
    }
    if (Motion)
    {
        const FString Phase=Command.RightChop(13);
        if (Phase!=TEXT("Start") && Phase!=TEXT("Walk") && Phase!=TEXT("Run") && Phase!=TEXT("Look")) return false;
        if (Phase==TEXT("Look")) PC->SetControlRotation(PC->GetControlRotation()+FRotator(-8.,45.,0.));
        const FVector P=Walker->GetActorLocation();
        UE_LOG(LogTemp,Display,TEXT("LANTERN_MOTION phase=%s xyz=%.3f,%.3f,%.3f speed=%.3f yaw=%.3f"),*Phase,P.X,P.Y,P.Z,Walker->GetVelocity().Size2D(),PC->GetControlRotation().Yaw);
        return true;
    }
    if (WindProbe)
    {
        if (!Island->LanternComparison || !Island->HasAuthority()) return false;
        if (Command.StartsWith(TEXT("LanternWindSpecies_")))
        {
            // Actual registered private source specimen, never an editor
            // placeholder or test-instantiated replacement. Walking-space
            // camera witness only; no production world or instance changes.
            const FString Wanted=Command.RightChop(19);
            const auto* Capsule=Walker->GetCapsuleComponent();
            if (Wanted.IsEmpty() || !Capsule || LanternWindSpeciesCamera.IsValid() || !LanternWindCameraHiddenActors.IsEmpty()) return false;
            FCollisionQueryParams Query; Query.AddIgnoredActor(Walker);
            const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight());
            // Noncollision visual trees are invisible to physics traces.
            // Build a spatial index of their actual registered world AA
            // bounds and rank fixed views by conservative visual sightlines.
            struct FVisualWitnessBox { const UPrimitiveComponent* Group; int32 Index; FBox Box; };
            TArray<FVisualWitnessBox> VisualBoxes;
            TMap<FIntPoint,TArray<int32>> VisualCells;
            constexpr double VisualCell=1000.;
            auto AddVisual=[&](const UPrimitiveComponent* Group,int32 Index,const FBox& Local,const FTransform& Pose)
            {
                if (!Local.IsValid || !Pose.IsValid()) return;
                const FBox Bounds=Local.TransformBy(Pose);
                if (!Bounds.IsValid) return;
                const int32 MinX=FMath::FloorToInt(Bounds.Min.X/VisualCell),MaxX=FMath::FloorToInt(Bounds.Max.X/VisualCell);
                const int32 MinY=FMath::FloorToInt(Bounds.Min.Y/VisualCell),MaxY=FMath::FloorToInt(Bounds.Max.Y/VisualCell);
                if (MaxX-MinX>32 || MaxY-MinY>32) return;
                const int32 Id=VisualBoxes.Add(FVisualWitnessBox{Group,Index,Bounds});
                for (int32 X=MinX;X<=MaxX;++X) for (int32 Y=MinY;Y<=MaxY;++Y)
                    VisualCells.FindOrAdd(FIntPoint(X,Y)).Add(Id);
            };
            TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> StaticGroups(Island);
            for (auto* Group:StaticGroups)
            {
                if (!Group || !Group->IsRegistered() || !Group->IsVisible() || Group->bHiddenInGame || !Group->GetStaticMesh()) continue;
                const auto* Mesh=Group->GetStaticMesh().Get();
                const FString Path=Mesh->GetPathName();
                // Native 267 seedling witness was visibly occluded by a
                // foreground grass blade. Include actual noncollision
                // source grass, rock, groundcover and litter silhouettes,
                // not just the tree and shrub cohort.
                if (!Path.StartsWith(TEXT("/Game/BlackAlder/")) &&
                    !Path.StartsWith(TEXT("/Game/Foundry/Scans/")) &&
                    !Path.StartsWith(TEXT("/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_"))) continue;
                for (int32 Index=0;Index<Group->GetInstanceCount();++Index)
                {
                    FTransform Pose;if (Group->GetInstanceTransform(Index,Pose,true)) AddVisual(Group,Index,Mesh->GetBoundingBox(),Pose);
                }
            }
            TInlineComponentArray<UInstancedSkinnedMeshComponent*> SkinnedGroups(Island);
            for (auto* Group:SkinnedGroups)
            {
                if (!Group || !Group->IsRegistered() || !Group->IsVisible() || Group->bHiddenInGame) continue;
                const auto* Mesh=Group->GetSkinnedAsset();
                if (!Mesh || (!Mesh->GetPathName().StartsWith(TEXT("/Game/Megaplant_Library/")) && Mesh->GetPathName()!=TEXT("/Game/Foundry/NativeWindStudy/SK_Forest04.SK_Forest04"))) continue;
                for (int32 Index=0;Index<Group->GetInstanceCount();++Index)
                {
                    FTransform Pose;if (Group->GetInstanceTransform(Group->GetInstanceId(Index),Pose,true)) AddVisual(Group,Index,Mesh->GetBounds().GetBox(),Pose);
                }
            }
            auto VisualBlocked=[&](const FVector& Eye,const FVector& Target,const UPrimitiveComponent* OwnGroup,int32 OwnIndex)
            {
                const int32 MinX=FMath::FloorToInt(FMath::Min(Eye.X,Target.X)/VisualCell),MaxX=FMath::FloorToInt(FMath::Max(Eye.X,Target.X)/VisualCell);
                const int32 MinY=FMath::FloorToInt(FMath::Min(Eye.Y,Target.Y)/VisualCell),MaxY=FMath::FloorToInt(FMath::Max(Eye.Y,Target.Y)/VisualCell);
                for (int32 X=MinX;X<=MaxX;++X) for (int32 Y=MinY;Y<=MaxY;++Y)
                    if (const auto* Cell=VisualCells.Find(FIntPoint(X,Y))) for (int32 Id:*Cell)
                    {
                        const auto& Other=VisualBoxes[Id];
                        if (Other.Group==OwnGroup && Other.Index==OwnIndex) continue;
                        if (FMath::LineBoxIntersection(Other.Box,Eye,Target,Target-Eye)) return true;
                    }
                return false;
            };
            if (VisualBoxes.IsEmpty()) return false;
            struct SpeciesView { FString Asset,Material,Pipeline; FVector Root,Location,Eye; double Height=0.,Radius=0.,Score=1.e30; int32 VisualHits=8; };
            SpeciesView Chosen; int32 SeenInstances=0,InvalidPose=0,TooSmall=0,OffGround=0,NoView=0;
            // Previous valid motion witnesses are reproducible camera
            // stations, not cached passes. Re-find an actual registered
            // specimen, and recheck every current obstruction/pixel.
            bool RepeatReference=false;
            FVector ReferenceRoot=FVector::ZeroVector,ReferenceEye=FVector::ZeroVector;
            if (Wanted==TEXT("Tree_European_Aspen_01_D")) { ReferenceRoot=FVector(8909.800,-3287.000,309.760);ReferenceEye=FVector(9316.284,-3693.484,412.565);RepeatReference=true; }
            if (Wanted==TEXT("SM_BlackAlder_Sapling_01")) { ReferenceRoot=FVector(9752.121,-2526.065,308.026);ReferenceEye=FVector(9639.490,-2526.065,391.276);RepeatReference=true; }
            if (Wanted==TEXT("SM_BlackAlder_Sapling_04")) { ReferenceRoot=FVector(19183.292,1568.498,506.952);ReferenceEye=FVector(19242.450,1391.026,645.222);RepeatReference=true; }
            if (Wanted==TEXT("Tree_Norway_Spruce_01_A")) { ReferenceRoot=FVector(-6976.509,37364.910,375.400);ReferenceEye=FVector(-4630.902,35019.303,172.090);RepeatReference=true; }
            if (Wanted==TEXT("Tree_Norway_Spruce_01_B")) { ReferenceRoot=FVector(-10225.710,28582.033,3470.352);ReferenceEye=FVector(-8341.629,26697.953,3356.013);RepeatReference=true; }
            if (Wanted==TEXT("Tree_Norway_Spruce_01_C")) { ReferenceRoot=FVector(-23494.854,3025.958,8462.414);ReferenceEye=FVector(-23494.854,945.991,9101.069);RepeatReference=true; }
            if (Wanted==TEXT("Tree_Norway_Spruce_01_D")) { ReferenceRoot=FVector(-36009.000,18406.400,308.327);ReferenceEye=FVector(-36009.000,19292.676,335.336);RepeatReference=true; }
            if (Wanted==TEXT("SM_BlackAlder_Sapling_05")) { ReferenceRoot=FVector(-2318.410,-7221.131,2455.549);ReferenceEye=FVector(-2436.001,-7221.131,2496.663);RepeatReference=true; }
            auto Select=[&](const UPrimitiveComponent* OwnGroup,int32 OwnIndex,const FString& Asset,const FString& Material,const FString& Pipeline,const FBox& Local,const FTransform& Pose)
            {
                ++SeenInstances;
                if (!Local.IsValid || !Pose.IsValid()) { ++InvalidPose;return; }
                const FVector Root=Pose.TransformPosition(FVector(0.,0.,Local.Min.Z));
                const double Height=Local.GetSize().Z*Pose.GetScale3D().Z;
                double Floor;
                if (Height<=5.) { ++TooSmall;return; }
                if (!Island->FloorAt(Root,Floor) || FMath::Abs(Floor-Root.Z)>70.) { ++OffGround;return; }
                const double Score=FVector::DistSquared(Root,RepeatReference?ReferenceRoot:Walker->GetActorLocation());
                if (Chosen.VisualHits==0 && Score>=Chosen.Score) return;
                const double Radius=FMath::Max(Local.GetSize().X,Local.GetSize().Y)*Pose.GetScale3D().X*.5;
                // Prefer a transverse view of the actual fixed 6,2 m/s
                // breeze. A straight downwind camera masks genuine branch
                // motion in depth; this changes only the private witness.
                const FVector Crosswind=FVector(-2.,6.,0.).GetSafeNormal();
                TArray<FVector> Directions={Crosswind,-Crosswind,FVector(0,1,0),FVector(0,-1,0),FVector(-.7071,.7071,0),FVector(.7071,-.7071,0),FVector(.7071,.7071,0),FVector(-.7071,-.7071,0),FVector(1,0,0),FVector(-1,0,0)};
                const bool ExactRepeat=RepeatReference && FVector::DistSquared(Root,ReferenceRoot)<1.;
                if (ExactRepeat) Directions.Insert((ReferenceEye-Root).GetSafeNormal2D(),0);
                // Dense native replacement canopy can occlude most old
                // walking viewpoints even when branches really move. Keep
                // the exact seven conservative visibility rays, and extend
                // camera candidates only in this private roster witness.
                const bool Extended=FParse::Param(FCommandLine::Get(),TEXT("LanternQualifiedWindTrial"));
                if (Extended)
                    for (int32 I=0;I<12;++I)
                    {
                        const double Angle=FMath::DegreesToRadians(15.+30.*I);
                        Directions.Add(FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.));
                    }
                const TArray<double> Elevations=Extended?TArray<double>{0.,.18,.36}:TArray<double>{0.};
                for (const double Elevation:Elevations)
                {
                int32 DirectionIndex=-1;
                for (const FVector& Direction:Directions)
                {
                    ++DirectionIndex;
                    FVector Location=Root+Direction*FMath::Max(260.,Height*1.15);
                    double Ground;
                    if (!Island->FloorAt(Location,Ground)) continue;
                    Location.Z=Ground+Capsule->GetScaledCapsuleHalfHeight()+4.;
                    const auto E=Island->SampleEnvironment(Location);
                    if (!E.bValid || E.Water.Valid || GetWorld()->OverlapBlockingTestByChannel(Location,FQuat::Identity,ECC_Pawn,Shape,Query)) continue;
                    FVector WitnessEye=Location+FVector(0.,0.,45.);
                    // Tiny genuine seedlings use a close low camera, not a
                    // gameplay-scaled model or a distant pawn eye. Their real
                    // rendered projection must still meet the pixel gate.
                    if (Height<220.)
                    {
                        WitnessEye=Root+Direction*FMath::Max(8.,Height*1.15);
                        double EyeGround; if (!Island->FloorAt(WitnessEye,EyeGround)) continue;
                        // Watch from above the moving meadow blades. The
                        // target is still the actual unchanged specimen;
                        // only the private witness camera elevation changes.
                        WitnessEye.Z=FMath::Max(EyeGround+FMath::Max(3.,Height*.65),Root.Z+Height*.85);
                    }
                    if (Elevation>0.) WitnessEye.Z=FMath::Max(WitnessEye.Z,Root.Z+Height*Elevation);
                    if (ExactRepeat && DirectionIndex==0 && Elevation==0.)
                    {
                        // Prior camera is not a gameplay position. Geometry,
                        // collision checks and runtime image gate remain live.
                        double RepeatFloor;
                        if (!Island->FloorAt(ReferenceEye,RepeatFloor) || ReferenceEye.Z<=RepeatFloor) continue;
                        WitnessEye=ReferenceEye;
                    }
                    // Sample actual visible root/trunk/crown approach. A hit
                    // at the intended tree's physical stem is permitted;
                    // an unrelated obstruction en route is not.
                    bool Clear=true;
                    for (const double Band:{.18,.48,.72})
                    {
                        const FVector Target=Root+FVector(0.,0.,Height*Band);
                        FHitResult Occluder;
                        const double NearTarget=FMath::Min(100.,FVector::Dist(WitnessEye,Target)*.14);
                        if (GetWorld()->LineTraceSingleByChannel(Occluder,WitnessEye,Target,ECC_Visibility,Query) &&
                            FVector::Dist(Occluder.ImpactPoint,Target)>NearTarget) { Clear=false;break; }
                    }
                    if (!Clear) continue;
                    const FVector Side=FVector(-Direction.Y,Direction.X,0)*Radius*.65;
                    const FVector Crown=Root+FVector(0,0,Height*.72);
                    int32 Hits=0;
                    for (const FVector& Target:{Root+FVector(0,0,Height*.03),Root+FVector(0,0,Height*.18),Root+FVector(0,0,Height*.48),Crown,Crown-Side,Crown+Side,Root+FVector(0,0,Height*.92)})
                        Hits+=int32(VisualBlocked(WitnessEye,Target,OwnGroup,OwnIndex));
                    if (Hits<Chosen.VisualHits || (Hits==Chosen.VisualHits && Score<Chosen.Score))
                        Chosen={Asset,Material,Pipeline,Root,Location,WitnessEye,Height,Radius,Score,Hits};
                    if (Hits==0) return;
                }
                } // alternative private witness elevations
                ++NoView;
            };
            for (auto* Group:StaticGroups)
            {
                if (!Group || !Group->IsRegistered() || !Group->IsVisible() || Group->bHiddenInGame || !Group->GetStaticMesh()) continue;
                const auto* Mesh=Group->GetStaticMesh().Get();
                if (Mesh->GetName()!=Wanted || !Mesh->GetPathName().StartsWith(TEXT("/Game/BlackAlder/"))) continue;
                const auto* Material=Group->GetMaterial(0);
                if (!Material) continue;
                for (int32 Index=0;Index<Group->GetInstanceCount();++Index)
                {
                    FTransform Pose; if (Group->GetInstanceTransform(Index,Pose,true))
                        Select(Group,Index,Mesh->GetPathName(),Material->GetPathName(),TEXT("actual_static_material"),Mesh->GetBoundingBox(),Pose);
                }
            }
            for (auto* Group:SkinnedGroups)
            {
                if (!Group || !Group->IsRegistered() || !Group->IsVisible() || Group->bHiddenInGame) continue;
                const auto* Mesh=Group->GetSkinnedAsset(); const auto* Provider=Group->GetTransformProvider();
                if (!Mesh || Mesh->GetName()!=Wanted || (!Mesh->GetPathName().StartsWith(TEXT("/Game/Megaplant_Library/")) && Mesh->GetPathName()!=TEXT("/Game/Foundry/NativeWindStudy/SK_Forest04.SK_Forest04")) ||
                    !Provider || Provider->GetClass()->GetPathName()!=TEXT("/Script/DynamicWind.DynamicWindData") || !Provider->IsGpuOnly()) continue;
                const auto* Material=Group->GetMaterial(0);
                if (!Material) continue;
                for (int32 Index=0;Index<Group->GetInstanceCount();++Index)
                {
                    FTransform Pose; if (Group->GetInstanceTransform(Group->GetInstanceId(Index),Pose,true))
                        Select(Group,Index,Mesh->GetPathName(),Material->GetPathName(),TEXT("actual_gpu_dynamic_wind"),Mesh->GetBounds().GetBox(),Pose);
                }
            }
            if (Chosen.Asset.IsEmpty())
            {
                UE_LOG(LogTemp,Warning,TEXT("LANTERN_WIND_SPECIMEN_REJECT asset=%s instances=%d invalid_pose=%d too_small=%d off_ground=%d no_view=%d"),*Wanted,SeenInstances,InvalidPose,TooSmall,OffGround,NoView);
                return false;
            }
            if (Verdant::Lantern::AspenTrialRequested() && Chosen.Pipeline==TEXT("actual_gpu_dynamic_wind"))
            {
                auto* Actual=FindObject<USkeletalMesh>(nullptr,*Chosen.Asset);
                const auto* Data=Actual ? Cast<UDynamicWindSkeletalData>(Actual->GetAssetUserDataOfClass(UDynamicWindSkeletalData::StaticClass())) : nullptr;
                if (!Data || !Data->bIsEnabled || Data->SimulationGroups.IsEmpty() || Data->SimulationGroupBones.IsEmpty() ||
                    Data->BoneChains.IsEmpty() || Actual->GetRefSkeleton().GetNum()<=1) return false;
                UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_NATIVE_DATA asset=%s groups=%d group_bones=%d chains=%d authored_structure=%d ref_bones=%d enabled=1"),
                    *Chosen.Asset,Data->SimulationGroups.Num(),Data->SimulationGroupBones.Num(),Data->BoneChains.Num(),
                    Data->AuthoredBoneStructure.Num(),Actual->GetRefSkeleton().GetNum());
            }
            const FRotator View=(Chosen.Root+FVector(0.,0.,Chosen.Height*.46)-Chosen.Eye).Rotation();
            if (!Walker->TeleportTo(Chosen.Location,FRotator(0.,View.Yaw,0.))) return false;
            Walker->GetCharacterMovement()->StopMovementImmediately(); PC->SetControlRotation(View);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_SPECIES asset=%s material=%s pipeline=%s root=%.3f,%.3f,%.3f height_cm=%.3f camera=%.3f,%.3f,%.3f rotation=%.3f,%.3f"),
                *Chosen.Asset,*Chosen.Material,*Chosen.Pipeline,Chosen.Root.X,Chosen.Root.Y,Chosen.Root.Z,Chosen.Height,Chosen.Eye.X,Chosen.Eye.Y,Chosen.Eye.Z,View.Pitch,View.Yaw);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_VISUAL_BOUNDS asset=%s blocked=%d checks=7 occluders=%d"),*Chosen.Asset,Chosen.VisualHits,VisualBoxes.Num());
            LanternWindSpeciesRoot=Chosen.Root; LanternWindSpeciesHeight=Chosen.Height;
            LanternWindSpeciesRadius=Chosen.Radius; LanternWindSpeciesAsset=Chosen.Asset;
            // Exact fixed native camera, not idle pawn/boom motion. It views
            // the real procedurally placed source specimen and is transient.
            FActorSpawnParameters Params; Params.ObjectFlags=RF_Transient;
            auto* Fixed=GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(),Chosen.Location,View,Params);
            if (!Fixed || !Fixed->GetCameraComponent()) return false;
            const FVector Eye=Chosen.Eye;
            const FRotator FixedAim=(Chosen.Root+FVector(0.,0.,Chosen.Height*.46)-Eye).Rotation();
            Fixed->SetActorLocationAndRotation(Eye,FixedAim); Fixed->GetCameraComponent()->SetFieldOfView(90.f);
            // The fixed camera is near the teleported test pawn's head.
            // A genuine native capture revealed body/hood occlusion. Hide
            // only that pawn and its own attached actors in this local view,
            // leaving other scenery and existing hidden state unchanged.
            TArray<AActor*> OwnActors; Walker->GetAttachedActors(OwnActors,true,true);OwnActors.AddUnique(Walker);
            for (auto* OwnActor:OwnActors)
            {
                if (!IsValid(OwnActor)) continue;
                const TObjectPtr<AActor> OwnPtr(OwnActor);
                if (!PC->HiddenActors.Contains(OwnPtr))
                {
                    PC->HiddenActors.Add(OwnPtr);LanternWindCameraHiddenActors.Add(OwnActor);
                }
            }
            LanternWindSpeciesCamera=Fixed; PC->SetViewTarget(Fixed);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_CAMERA_VISIBILITY pawn_hidden=%d attached=%d newly_hidden=%d sightline=3"),
                int(PC->HiddenActors.Contains(TObjectPtr<AActor>(Walker))),OwnActors.Num()-1,LanternWindCameraHiddenActors.Num());

            return true;
        }
        if (Command==TEXT("LanternWindTree"))
        {
            LanternWindSpeciesRoot.Reset();
            int32 Known=0,Skinned=0;
            for (unsigned I=0;I<Stand->Count();++I)
            {
                const auto Parent=Stand->Parent(I);
                if (!Parent) return false;
                const FTransform Expected(FRotator(0.,Parent->Yaw,0.),FVector(Parent->X,Parent->Y,Parent->Z)*100.,FVector(Parent->Scale));
                AIsland::FLanternStemVisual Read;
                if (!Island->ReadLanternStemVisual(Parent->Id,Parent->Form,Expected,Read)) return false;
                if (Island->ReadLanternStemVisual(Parent->Id,Parent->Form+99999u,Expected,Read)) return false;
                auto Wrong=Expected; Wrong.AddToTranslation(FVector(1.,0.,0.));
                if (Island->ReadLanternStemVisual(Parent->Id,Parent->Form,Wrong,Read)) return false;
                ++Known; Skinned+=Read.Skinned?1:0;
            }
            if (Known!=Island->LanternStemVisuals.Num() || Known==0 || Skinned==0) return false;
            UE_LOG(LogTemp,Display,TEXT("LANTERN_STEM_ATTEST members=%d skinned=%d rejected_wrong_form=%d rejected_wrong_root=%d"),Known,Skinned,Known,Known);
            TArray<UInstancedSkinnedMeshComponent*> Groups; Island->GetComponents(Groups);
            const auto* Capsule=Walker->GetCapsuleComponent(); FCollisionQueryParams Q; Q.AddIgnoredActor(Walker);
            const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight());
            struct FWitness { FString Asset; FVector Root, View; double Height=0.,Scale=0.,Floor=0.,Score=1.e30; };
            FWitness Native,Giant; int32 WholeCount=0;
            for (auto* Group:Groups)
            {
                if (!Group || !Group->ComponentHasTag(TEXT("LanternVisual")) || !Group->IsRegistered() || !Group->IsVisible()) continue;
                const auto* Mesh=Group->GetSkinnedAsset(); const auto* Provider=Group->GetTransformProvider();
                if (!Mesh || !Provider || Provider->GetClass()->GetPathName()!=TEXT("/Script/DynamicWind.DynamicWindData") || !Provider->IsGpuOnly()) continue;
                if (!Mesh->GetPathName().Contains(TEXT("Tree_Norway_Spruce_01_")) || Mesh->GetPathName().Contains(TEXT("_D."))) continue;
                WholeCount+=Group->GetInstanceCount();
                for (int32 I=0;I<Group->GetInstanceCount();++I)
                {
                    FTransform T; if (!Group->GetInstanceTransform(Group->GetInstanceId(I),T,true)) return false;
                    const FVector Root=T.GetLocation(), Scale=T.GetScale3D();
                    if (!Scale.Equals(FVector(Scale.X),.0001)) return false;
                    const double Height=Mesh->GetBounds().GetBox().GetSize().Z*Scale.Z;
                    const bool Default=FMath::Abs(Scale.Z-1.)<.0001;
                    if (!Default && (Height<2899. || Height>3301.)) continue;
                    double Floor; if (!Island->FloorAt(Root,Floor) || FMath::Abs(Floor-Root.Z)>50.) continue;
                    auto& W=Default?Native:Giant;
                    const double Score=FVector::DistSquared(Root,Walker->GetActorLocation());
                    if (Score>=W.Score) continue;
                    for (const FVector& WitnessDirection:{FVector(1,0,0),FVector(-1,0,0),FVector(0,1,0),FVector(0,-1,0)})
                    {
                        FVector View=Root+WitnessDirection*1300.; double Foot;
                        if (!Island->FloorAt(View,Foot)) continue;
                        View.Z=Foot+Capsule->GetScaledCapsuleHalfHeight()+4.;
                        const auto E=Island->SampleEnvironment(View);
                        if (!E.bValid || E.Water.Valid || GetWorld()->OverlapBlockingTestByChannel(View,FQuat::Identity,ECC_Pawn,Shape,Q)) continue;
                        W={Mesh->GetPathName(),Root,View,Height,Scale.Z,Floor,Score};break;
                    }
                }
            }
            if (!WholeCount || Native.Asset.IsEmpty() || Giant.Asset.IsEmpty()) return false;
            for (const auto* W:{&Native,&Giant})
                UE_LOG(LogTemp,Display,TEXT("LANTERN_TREE_WITNESS kind=%s asset=%s root=%.3f,%.3f,%.3f ground=%.3f scale=%.5f height_m=%.4f provider=DynamicWindData"),W==&Native?TEXT("native"):TEXT("giant"),*W->Asset,W->Root.X,W->Root.Y,W->Root.Z,W->Floor,W->Scale,W->Height*.01);
            const FRotator View=(Native.Root+FVector(0,0,Native.Height*.45)-Native.View).Rotation();
            if (!Walker->TeleportTo(Native.View,FRotator(0,View.Yaw,0))) return false;
            Walker->GetCharacterMovement()->StopMovementImmediately(); PC->SetControlRotation(View);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_PROVIDER mature_spruce=%d gpu_only=1"),WholeCount);
            return true;
        }
        if (Command==TEXT("LanternWindCalmSet"))
        {
            if (LanternProbePreviousWind.IsSet()) return false;
            LanternProbePreviousWind=Island->WindVelocity;
            Island->ApplyLocalWindEdit([&]{Island->WindVelocity=FVector2D::ZeroVector;}); return true;
        }
        if (!LanternProbePreviousWind.IsSet()) return false;
        if (Command==TEXT("LanternWindBreezeSet")) { Island->ApplyLocalWindEdit([&]{Island->WindVelocity=FVector2D(6.,2.);}); return true; }
        if (Command==TEXT("LanternWindRestore"))
        {
            Island->ApplyLocalWindEdit([&]{Island->WindVelocity=LanternProbePreviousWind.GetValue();}); LanternProbePreviousWind.Reset();
            if (auto* Fixed=LanternWindSpeciesCamera.Get())
            {
                PC->SetViewTarget(Walker); Fixed->Destroy(); LanternWindSpeciesCamera.Reset(); LanternWindSpeciesRoot.Reset();
                int32 Restored=0;
                for (const auto& Hidden:LanternWindCameraHiddenActors)
                {
                    if (auto* HiddenActor=Hidden.Get()) Restored+=PC->HiddenActors.Remove(TObjectPtr<AActor>(HiddenActor));
                }
                LanternWindCameraHiddenActors.Reset();
                UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_CAMERA_RESTORE restored=%d remaining=%d"),Restored,LanternWindCameraHiddenActors.Num());
            }
            return true;
        }
        const bool Calm=Command==TEXT("LanternWindCalmRead");
        if (!Calm && Command!=TEXT("LanternWindBreezeRead")) return false;
        const double Speed=Island->WindAt(GetWorld()->GetTimeSeconds()).Size(), Amp=Verdant::Lantern::DynamicWindAmplitude(GetWorld());
        const FVector P=Walker->GetActorLocation(); const FRotator R=PC->GetControlRotation();
        UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND state=%s speed=%.5f amplitude=%.5f camera=%.3f,%.3f,%.3f,%.3f,%.3f"),Calm?TEXT("calm"):TEXT("breeze"),Speed,Amp,P.X,P.Y,P.Z,R.Pitch,R.Yaw);
        if (LanternWindSpeciesRoot.IsSet())
        {
            const auto* Camera=PC->PlayerCameraManager.Get();
            if (!Camera || LanternWindSpeciesHeight<=5. || LanternWindSpeciesRadius<=1.) return false;
            const FVector Root=LanternWindSpeciesRoot.GetValue(), Top=Root+FVector(0.,0.,LanternWindSpeciesHeight);
            const FVector Side=FRotationMatrix(Camera->GetCameraRotation()).GetUnitAxis(EAxis::Y)*LanternWindSpeciesRadius*.75;
            const FVector Crown=Root+FVector(0.,0.,LanternWindSpeciesHeight*.72);
            FVector2D A,B,L,Right;
            if (!PC->ProjectWorldLocationToScreen(Root,A) || !PC->ProjectWorldLocationToScreen(Top,B) ||
                !PC->ProjectWorldLocationToScreen(Crown-Side,L) || !PC->ProjectWorldLocationToScreen(Crown+Side,Right)) return false;
            int32 Width=0,Height=0; PC->GetViewportSize(Width,Height);
            const FVector Actual=Camera->GetCameraLocation(); const FRotator Aim=Camera->GetCameraRotation();
            UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_PROJECT asset=%s state=%s root=%.2f,%.2f top=%.2f,%.2f left=%.2f,%.2f right=%.2f,%.2f viewport=%d,%d camera=%.3f,%.3f,%.3f,%.3f,%.3f fov=%.3f"),
                *LanternWindSpeciesAsset,Calm?TEXT("calm"):TEXT("breeze"),A.X,A.Y,B.X,B.Y,L.X,L.Y,Right.X,Right.Y,Width,Height,Actual.X,Actual.Y,Actual.Z,Aim.Pitch,Aim.Yaw,Camera->GetFOVAngle());
        }
        return Amp>=0. && (Calm?Speed<.01:Speed>1.);
    }
    const FString Name=Command.RightChop(11);
    FVector Best=Walker->GetActorLocation(); double BestScore=-1.e30; bool Found=Name==TEXT("Spawn") || Name==TEXT("Ground");
    double Yaw=Name==TEXT("High") ? 145. : Name==TEXT("Bank") ? 30. : -23.;
    const double Pitch=Name==TEXT("Ground") ? -57. : Name==TEXT("High") ? -9. : 0.;
    if (!Found)
    {
        const auto* Capsule=Walker->GetCapsuleComponent(); FCollisionQueryParams Params; Params.AddIgnoredActor(Walker);
        const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight());
        const auto Origin=Island->GetActorTransform();
        const bool RockPair=Name==TEXT("RockLow") || Name==TEXT("RockHigh");
        if (RockPair)
        {
            TArray<UHierarchicalInstancedStaticMeshComponent*> Groups; Island->GetComponents(Groups);
            FVector WinningLow,WinningHigh,WinningCenter; FHitResult WinningHit; bool Safe=false;
            for (auto* B:Groups)
            {
                if (!B || B->GetStaticMesh()!=Island->Boulder || !B->IsQueryCollisionEnabled() || B->ComponentHasTag(TEXT("LanternVisual"))) continue;
                const auto Bounds=B->GetStaticMesh()->GetBoundingBox();
                for (int K=0;K<B->GetInstanceCount();++K)
                {
                    FTransform Pose; if (!B->GetInstanceTransform(K,Pose,true)) continue;
                    const FVector Center=Pose.TransformPosition(Bounds.GetCenter());
                    const FVector Local=Origin.InverseTransformPosition(Center);
                    const auto Site=Grid->At(Local.X*.01,Local.Y*.01);
                    if (!Site || Site->ElevationM<4. || Site->SlopeRad<.08 || Site->SlopeRad>.42) continue;
                    const double Score=Site->Bedrock+Site->SlopeRad;
                    if (Score<=BestScore) continue;
                    const FVector Direction=Origin.TransformVectorNoScale(FVector(Site->NormalX,Site->NormalY,0.)).GetSafeNormal();
                    if (Direction.IsNearlyZero()) continue;
                    const double Radius=Bounds.GetExtent().Size2D()*Pose.GetMaximumAxisScale()+160.;
                    auto Foot=[&](FVector P,FVector& Out){
                        double Z; if (!Island->FloorAt(P,Z)) return false;
                        P.Z=Z+Capsule->GetScaledCapsuleHalfHeight()+4.;
                        const auto E=Island->SampleEnvironment(P);
                        if (!E.bValid || E.Water.Valid || GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,Shape,Params)) return false;
                        Out=P; return true;
                    };
                    FVector A,Z; if (!Foot(Center+Direction*Radius,A) || !Foot(Center-Direction*Radius,Z)) continue;
                    if (A.Z>Z.Z) Swap(A,Z);
                    FHitResult Hit;
                    if (Z.Z-A.Z<35. || !B->LineTraceComponent(Hit,A+FVector(0,0,35),Center,Params) || Hit.Item!=K) continue;
                    WinningLow=A; WinningHigh=Z; WinningCenter=Center; WinningHit=Hit; BestScore=Score; Safe=true;
                }
            }
            if (!Safe) return false;
            Best=Name==TEXT("RockLow") ? WinningLow : WinningHigh;
            Yaw=(WinningCenter-Best).Rotation().Yaw; Found=true;
            UE_LOG(LogTemp,Display,TEXT("LANTERN_ROCK_CONTACT name=%s item=%d low=%.3f,%.3f,%.3f high=%.3f,%.3f,%.3f hit=%.3f,%.3f,%.3f normal=%.6f,%.6f,%.6f"),
                *Name,WinningHit.Item,WinningLow.X,WinningLow.Y,WinningLow.Z,WinningHigh.X,WinningHigh.Y,WinningHigh.Z,
                WinningHit.ImpactPoint.X,WinningHit.ImpactPoint.Y,WinningHit.ImpactPoint.Z,WinningHit.ImpactNormal.X,WinningHit.ImpactNormal.Y,WinningHit.ImpactNormal.Z);
        }
        if (!RockPair) for (int X=-456;X<=456;X+=8) for (int Y=-456;Y<=456;Y+=8)
        {
            if (X*X+Y*Y>456*456 || X*X+Y*Y<2500) continue;
            const auto Site=Grid->At(X,Y); const auto Shade=Stand->At(*Grid,X,Y);
            if (!Site || !Shade || Site->SlopeRad>.50 || Site->ElevationM<3.) continue;
            double Score=-1.e30;
            if (Name==TEXT("Dense")) Score=Shade->Shade*5.+Site->Moisture-.001*(FMath::Abs(X-96)+FMath::Abs(Y-64));
            else if (Name==TEXT("Edge")) Score=1.-FMath::Abs(Shade->Shade-.36)-.0006*(FMath::Abs(X-128)+FMath::Abs(Y+64));
            else if (Name==TEXT("Clearing")) Score=1.-Shade->Shade+.30*Site->Soil-.0007*(FMath::Abs(X+96)+FMath::Abs(Y-96));
            else if (Name==TEXT("Rock")) Score=Site->Bedrock+Site->SlopeRad-.0005*(FMath::Abs(X-160)+FMath::Abs(Y+96));
            else if (Name==TEXT("Bank") || Name==TEXT("Bend")) Score=-(FMath::Abs(Site->ChannelM-6.)+.005*(FMath::Abs(X-(Name==TEXT("Bend") ? 52 : -160))+FMath::Abs(Y-64)));
            else if (Name==TEXT("High")) Score=Site->ElevationM+.1*Site->Exposure;
            else if (Name==TEXT("Offtrail")) Score=-(FMath::Abs(X+280)+FMath::Abs(Y+232));
            else return false;
            if (Score<=BestScore) continue;
            FVector Candidate=Origin.TransformPosition(FVector(X*100.,Y*100.,0.)); double Z;
            if (!Island->FloorAt(Candidate,Z)) continue;
            Candidate.Z=Z+Capsule->GetScaledCapsuleHalfHeight()+4.;
            const auto Environment=Island->SampleEnvironment(Candidate);
            if (!Environment.bValid || Environment.Water.Valid || GetWorld()->OverlapBlockingTestByChannel(Candidate,FQuat::Identity,ECC_Pawn,Shape,Params)) continue;
            if (Name==TEXT("Offtrail"))
            {
                bool Clear=true;
                for (int M=1;M<=24;++M)
                {
                    FVector Step=Candidate+FRotator(0,Yaw,0).Vector()*(M*100.); double Floor;
                    if (!Island->FloorAt(Step,Floor)) { Clear=false; break; }
                    Step.Z=Floor+Capsule->GetScaledCapsuleHalfHeight()+4.;
                    const auto E=Island->SampleEnvironment(Step);
                    if (!E.bValid || E.Water.Valid || FMath::Abs(Step.Z-Candidate.Z)>1000. || GetWorld()->OverlapBlockingTestByChannel(Step,FQuat::Identity,ECC_Pawn,Shape,Params)) { Clear=false; break; }
                }
                if (!Clear) continue;
            }
            Best=Candidate; BestScore=Score; Found=true;
        }
        if (!Found || !Walker->TeleportTo(Best,FRotator(0,Yaw,0))) return false;
        Walker->GetCharacterMovement()->StopMovementImmediately();
        Best=Walker->GetActorLocation();
    }
    PC->SetControlRotation(FRotator(Pitch,Yaw,0));
    const auto* MaxFPS=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
    const auto* VSync=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"));
    UE_LOG(LogTemp,Display,TEXT("LANTERN_CLOCK name=%s cap=%.4f vsync=%d fixed=%d benchmark=%d"),*Name,MaxFPS?MaxFPS->GetFloat():-1.f,VSync?VSync->GetInt():-1,int(FApp::UseFixedTimeStep()),int(FApp::IsBenchmarking()));
#if WITH_EDITOR
    if (Island->LanternComparison && FParse::Param(Cmd,TEXT("LanternRTRegularSkinTrial")) && FParse::Param(Cmd,TEXT("LanternLightingReadback")))
    {
        TArray<UInstancedSkinnedMeshComponent*> Groups; Island->GetComponents(Groups);
        int32 Total=0,Regular=0,Nanite=0,Missing=0;
        for (auto* Group:Groups)
        {
            if (!Group || !Group->ComponentHasTag(TEXT("LanternVisual")) || !Group->IsRegistered() || !Group->IsVisible()) continue;
            const auto* Mesh=Group->GetSkinnedAsset();
            if (!Mesh) continue;
            const FString Path=Mesh->GetPathName();
            if (!Path.StartsWith(TEXT("/Game/Megaplant_Library/Tree_Norway_Spruce/")) && !Path.StartsWith(TEXT("/Game/Megaplant_Library/Tree_European_Aspen/"))) continue;
            const int32 N=Group->GetInstanceCount();Total+=N;
            const auto* Proxy=Group->GetSceneProxy();
            if (!Proxy) Missing+=N;
            else if (Proxy->IsNaniteMesh()) Nanite+=N;
            else Regular+=N;
        }
        UE_LOG(LogTemp,Display,TEXT("LANTERN_RT_REGULAR_SITE name=%s total=%d regular=%d nanite=%d missing=%d"),*Name,Total,Regular,Nanite,Missing);
    }
#endif
#if WITH_EDITOR
    if (Island->LanternComparison && FParse::Param(Cmd,TEXT("LanternLightingReadback")) &&
        (FParse::Param(Cmd,TEXT("LanternRTIsolateYoung"))!=FParse::Param(Cmd,TEXT("LanternRTIsolateMature"))))
    {
        TArray<UInstancedSkinnedMeshComponent*> Groups;Island->GetComponents(Groups);
        int32 Mature=0,Young=0,Nanite=0,Missing=0,RTMature=0,RTYoung=0,HiddenMature=0;
        for (auto* Group:Groups)
        {
            if (!Group || !Group->ComponentHasTag(TEXT("LanternVisual")) || !Group->IsRegistered() || !Group->IsVisible()) continue;
            const bool IsMature=Group->ComponentHasTag(TEXT("LanternRTCohortMature"));
            const bool IsYoung=Group->ComponentHasTag(TEXT("LanternRTCohortYoung"));
            if (IsMature==IsYoung) continue;
            const int32 N=Group->GetInstanceCount();if (IsMature) Mature+=N;else Young+=N;
            const auto* Proxy=Group->GetSceneProxy();if (!Proxy) { Missing+=N;continue; }
            if (Proxy->IsNaniteMesh()) Nanite+=N;
            if (IsMature && !Proxy->ShouldRenderInMainPass() && !Proxy->ShouldRenderInDepthPass())HiddenMature+=N;
            if (Proxy->IsVisibleInRayTracing()) {if (IsMature) RTMature+=N;else RTYoung+=N;}
        }
        if (FParse::Param(Cmd,TEXT("LanternRTExactStaticProxy")))
        {
            TArray<UHierarchicalInstancedStaticMeshComponent*> Statics;Island->GetComponents(Statics);
            int32 Total=0,Ray=0,HiddenRaster=0,Indirect=0,MissingStatics=0,LumenScene=0,Representation=0,CardMainPass=0,HiddenIndirect=0;
            for (auto* Group:Statics)
            {
                if (!Group || !Group->ComponentHasTag(TEXT("LanternRTExactStaticProxy"))) continue;
                const int32 N=Group->GetInstanceCount();Total+=N;
                const auto* Proxy=Group->GetSceneProxy();
                if (!Proxy) {MissingStatics+=N;continue;}
                if (Proxy->IsVisibleInRayTracing()) Ray+=N;
                if (!Proxy->IsDrawnInGame() || (!Proxy->ShouldRenderInMainPass() && !Proxy->ShouldRenderInDepthPass())) HiddenRaster+=N;
                if (Proxy->ShouldRenderInMainPass())CardMainPass+=N;
                if (Proxy->AffectsIndirectLightingWhileHidden())HiddenIndirect+=N;
                if (Proxy->AffectsDynamicIndirectLighting()) Indirect+=N;
                if (Proxy->IsVisibleInLumenScene()) LumenScene+=N;
                if (Proxy->HasRayTracingRepresentation())Representation+=N;
            }
            UE_LOG(LogTemp,Display,TEXT("LANTERN_RT_EXACT_PROXY_SITE name=%s count=%d ray=%d no_raster=%d indirect=%d missing=%d lumen_scene=%d representation=%d hidden_mature=%d card_main=%d hidden_indirect=%d"),*Name,Total,Ray,HiddenRaster,Indirect,MissingStatics,LumenScene,Representation,HiddenMature,CardMainPass,HiddenIndirect);
        }
        const auto* GlobalRT=IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing.Geometry.InstancedSkeletalMeshes"));
        UE_LOG(LogTemp,Display,TEXT("LANTERN_RT_COHORT_SITE name=%s mature=%d young=%d nanite=%d missing=%d rt_mature=%d rt_young=%d global_rt=%d"),*Name,Mature,Young,Nanite,Missing,RTMature,RTYoung,GlobalRT?GlobalRT->GetInt():-1);
    }
#endif
#if WITH_EDITOR
    if (Island->LanternComparison && FParse::Param(Cmd,TEXT("LanternLightingReadback")) && FParse::Param(Cmd,TEXT("LanternRTSplitModes")))
    {
        int32 Lights=0,RaySun=0;
        for(TActorIterator<ADirectionalLight> It(Island->GetWorld());It;++It)
            if(auto* Light=It->FindComponentByClass<UDirectionalLightComponent>();Light && Light->IsUsedAsAtmosphereSunLight() && Light->Mobility==EComponentMobility::Movable && Light->CastShadows && Light->CastDynamicShadows)
            {
                ++Lights;RaySun|=int32(Light->GetCastRaytracedShadow()==ECastRayTracedShadow::Enabled);
            }
        auto Read=[](const TCHAR* Key){const auto* V=IConsoleManager::Get().FindConsoleVariable(Key);return V?V->GetInt():-1;};
        UE_LOG(LogTemp,Display,TEXT("LANTERN_RT_SPLIT_SITE name=%s master=%d lumen=%d sun=%d lights=%d fog=%d"),*Name,Read(TEXT("r.RayTracing.Enable")),Read(TEXT("r.Lumen.HardwareRayTracing")),RaySun,Lights,Read(TEXT("r.VolumetricFog.InjectRaytracedLights")));
        // Read only in the isolated developer-editor diagnostic; actual
        // player fog and all four independently selectable modes are untouched.
        if (FParse::Param(Cmd,TEXT("LanternSurfaceDiagnostic")))
            UE_LOG(LogTemp,Display,TEXT("LANTERN_RT_SURFACE_SITE name=%s fog=%d volume=%d injection=%d hit=%d allowed=%d force_opaque=%d"),*Name,
                Read(TEXT("r.Fog")),Read(TEXT("r.VolumetricFog")),Read(TEXT("r.VolumetricFog.InjectRaytracedLights")),
                Read(TEXT("r.Lumen.HardwareRayTracing.LightingMode")),Read(TEXT("r.Lumen.HardwareRayTracing.HitLighting.Allowed")),Read(TEXT("r.Lumen.HardwareRayTracing.HitLighting.ForceOpaque")));
    }
#endif
#if WITH_EDITOR
    if(Island->LanternComparison && FParse::Param(Cmd,TEXT("LanternCacheVisualiser")) &&
       FParse::Param(Cmd,TEXT("LanternLightingReadback")))
    {
        auto Read=[](const TCHAR* Key){const auto* V=IConsoleManager::Get().FindConsoleVariable(Key);return V?V->GetInt():-1;};
        int32 Visual=0,VisualDF=0,VisualLumen=0,VisualDirect=0,VisualRT=0,Missing=0;
        TInlineComponentArray<UInstancedSkinnedMeshComponent*> Moving(Island);
        for(const auto* Group:Moving)
        {
            if(!Group || !Group->ComponentHasTag(TEXT("LanternVisual")) || !Group->IsRegistered() ||
               !Group->IsVisible() || Group->bHiddenInGame)continue;
            const int32 Count=Group->GetInstanceCount();
            Visual+=Count;
            const auto* Proxy=Group->GetSceneProxy();
            if(!Proxy){Missing+=Count;continue;}
            if(Proxy->SupportsDistanceFieldRepresentation() && Proxy->HasDistanceFieldRepresentation())VisualDF+=Count;
            if(Proxy->IsVisibleInLumenScene())VisualLumen+=Count;
            if(Proxy->IsDrawnInGame() && Proxy->CastsDynamicShadow())VisualDirect+=Count;
            if(Proxy->IsVisibleInRayTracing())VisualRT+=Count;
        }
        TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Batches(Island);
        int32 Exact=0,ExactDF=0,ExactLumen=0,ExactHidden=0,ExactNoDepth=0,ExactNoRT=0,ExactCard=0,ExactHiddenIndirect=0,ExactNoHiddenShadow=0,ExactNoCollision=0,ExactDepthCapability=0,ExactExplicitDepthOff=0,ExactNoCustomDepth=0,ExactActualCards=0;
        int64 CardInstances=0;
        for(const auto* Group:Batches)
        {
            if(!Group || !Group->ComponentHasTag(TEXT("LanternSWIndirectCarrier")))continue;
            const int32 Count=Group->GetInstanceCount();Exact+=Count;
            const auto* Proxy=Group->GetSceneProxy();
            if(!Proxy){Missing+=Count;continue;}
            if(Proxy->SupportsDistanceFieldRepresentation() && Proxy->HasDistanceFieldRepresentation())ExactDF+=Count;
            if(Proxy->IsVisibleInLumenScene())ExactLumen+=Count;
            if(!Proxy->IsDrawnInGame())ExactHidden+=Count;
            // UE5.9 ShouldRenderInDepthPass is main-pass capability OR
            // explicit depth-only pass. Lumen card capture needs main-pass
            // capability; actual game draw relevance still rejects hidden.
            if(!Proxy->IsDrawnInGame() && Group->bHiddenInGame && !Group->bRenderInDepthPass &&
                !Proxy->ShouldRenderCustomDepth())ExactNoDepth+=Count;
            if(Proxy->ShouldRenderInDepthPass())ExactDepthCapability+=Count;
            if(!Group->bRenderInDepthPass)ExactExplicitDepthOff+=Count;
            if(!Proxy->ShouldRenderCustomDepth())ExactNoCustomDepth+=Count;
            if(const auto* Cards=Proxy->GetMeshCardRepresentation();Cards && Cards->MeshCardsBuildData.CardBuildData.Num()>0)
            {
                ExactActualCards+=Count;
                CardInstances+=int64(Count)*Cards->MeshCardsBuildData.CardBuildData.Num();
            }
            if(!Proxy->IsVisibleInRayTracing())ExactNoRT+=Count;
            if(Proxy->ShouldRenderInMainPass())ExactCard+=Count;
            if(Proxy->AffectsDynamicIndirectLighting() && Proxy->AffectsIndirectLightingWhileHidden())ExactHiddenIndirect+=Count;
            if(!Proxy->CastsHiddenShadow())ExactNoHiddenShadow+=Count;
            if(Group->GetCollisionEnabled()==ECollisionEnabled::NoCollision)ExactNoCollision+=Count;
        }
        UE_LOG(LogTemp,Display,TEXT("LANTERN_CACHE_SITE name=%s master=%d hw=%d visible=%d visible_df=%d visible_lumen=%d visible_direct=%d visible_rt=%d exact=%d exact_df=%d exact_lumen=%d exact_hidden=%d exact_no_depth=%d exact_no_rt=%d exact_card=%d exact_indirect_hidden=%d exact_no_hidden_shadow=%d exact_no_collision=%d missing=%d"),
            *Name,Read(TEXT("r.RayTracing.Enable")),Read(TEXT("r.Lumen.HardwareRayTracing")),Visual,VisualDF,VisualLumen,VisualDirect,VisualRT,
            Exact,ExactDF,ExactLumen,ExactHidden,ExactNoDepth,ExactNoRT,ExactCard,ExactHiddenIndirect,ExactNoHiddenShadow,ExactNoCollision,Missing);
        UE_LOG(LogTemp,Display,TEXT("LANTERN_CACHE_EXPLICIT name=%s depth_capability=%d explicit_depth_off=%d no_custom_depth=%d actual_cards=%d card_instances=%lld"),
            *Name,ExactDepthCapability,ExactExplicitDepthOff,ExactNoCustomDepth,ExactActualCards,CardInstances);
        // Actual game-world lighting continuously driven by climate. Observe
        // without imposing a new exposure, palette, key, cloud or fog setting.
        for(TActorIterator<ADirectionalLight> It(Island->GetWorld());It;++It)
            if(auto* Light=It->FindComponentByClass<UDirectionalLightComponent>();Light && Light->IsUsedAsAtmosphereSunLight())
                UE_LOG(LogTemp,Display,TEXT("LANTERN_CACHE_KEY name=%s lux=%.6f kelvin=%.2f pitch=%.4f yaw=%.4f dynamic_shadow=%d scattering=%.4f"),
                    *Name,Light->Intensity,Light->Temperature,Light->GetComponentRotation().Pitch,Light->GetComponentRotation().Yaw,int32(Light->CastDynamicShadows),Light->VolumetricScatteringIntensity);
        for(TActorIterator<ASkyLight> It(Island->GetWorld());It;++It)
            if(auto* Sky=It->FindComponentByClass<USkyLightComponent>())
                UE_LOG(LogTemp,Display,TEXT("LANTERN_CACHE_SKY name=%s intensity=%.6f indirect=%.5f realtime=%d shadow=%d effective_realtime=%d processed_texture=%d"),
                    *Name,Sky->Intensity,Sky->IndirectLightingIntensity,int32(Sky->bRealTimeCapture),int32(Sky->CastShadows),int32(Sky->IsRealTimeCaptureEnabled()),int32(Sky->GetProcessedSkyTexture()!=nullptr));
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("LANTERN_SITE name=%s twin=%d xyz=%.3f,%.3f,%.3f camera=%.3f,%.3f FOV=%.3f"),*Name,int(Island->LanternComparison),Best.X,Best.Y,Best.Z,Pitch,Yaw,PC->PlayerCameraManager ? PC->PlayerCameraManager->GetFOVAngle() : 0.f);
    return true;
}
#endif
