#if UE_BUILD_DEVELOPMENT
#include "WayfinderHUD.h"
#include "WayfinderMenu.h"
#include "../Verdant/Biosphere/Woodland.h"
#include "../Verdant/LanternRules.h"
#include "../Verdant/LanternPalette.h"
#include "../Verdant/Zephyr/GroundContactWitness.h"
#include "../Verdant/Zephyr/FernWitnessGeometry.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Animation/TransformProviderData.h"
#include "Engine/SkeletalMesh.h"
#include "DynamicWindSkeletalData.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "StaticMeshResources.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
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
    const bool BufferProbe=Command.StartsWith(TEXT("LanternBufferRead_"));
    const bool GroundWeather=Command==TEXT("LanternGroundDry") || Command==TEXT("LanternGroundWet");
    const bool GroundStart=Command==TEXT("LanternGroundStartLeaf") || Command==TEXT("LanternGroundStartTwig") ||
        Command==TEXT("LanternGroundStartLeafNear") || Command==TEXT("LanternGroundStartTwigNear") || Command==TEXT("LanternGroundStartTwigFar");
    const bool GroundAim=GroundStart || Command==TEXT("LanternGroundAimLeaf") || Command==TEXT("LanternGroundAimTwig");
    const bool GroundInventory=Command==TEXT("LanternGroundInventory");
    if (!Command.StartsWith(TEXT("LanternSite")) && !Motion && !WindProbe && !BufferProbe && !GroundWeather && !GroundAim && !GroundInventory)
    {
        const TCHAR* Label=Command==TEXT("LanternValleys") ? TEXT("Explore Verdant Valleys") :
            Command==TEXT("LanternTwin") ? TEXT("Wildwood \u2014 Lantern Hollow") : Command==TEXT("LanternControl") ? TEXT("Wildwood") :
            Command==TEXT("LanternResume") ? TEXT("Return to the world") : Command==TEXT("LanternReturn") ? TEXT("Return to Windward") :
            Command==TEXT("LanternLeave") ? TEXT("Leave Wildwood") : nullptr;
        if (!Label || !Menu) return false;
        const int32 Index=Menu->Rows.IndexOfByPredicate([&](const FFieldRow& Row){return Row.Label==Label && !!Row.Execute;});
        if (Index==INDEX_NONE) return false;
        if(Command==TEXT("LanternTwin") || Command==TEXT("LanternControl") || Command==TEXT("LanternLeave"))
        {
            LanternCoverageGroundAnchor.Reset(); LanternCoverageGroundIsland.Reset();
        }
        Menu->FocusRow(Index); Menu->Choose(Index); return true;
    }
    auto* Island=Session->Island(); auto* Walker=PC->GetCharacter();
    if (!Island || !Walker || Menu || !Island->Ready || !Verdant::Lantern::Rules::Control(Island->Recipe.Seed,Island->Digest,Island->Recipe.ForestVersion,Island->Recipe.BankEdition)) return false;
    const auto* Grid=Island->ReadyValley(); const auto* Stand=Island->ReadyCanopy();
    if (!Grid || !Stand || !Verdant::Lantern::Rules::Control(Island->Recipe.Seed,Island->Digest,Island->Recipe.ForestVersion,Island->Recipe.BankEdition,Grid->Producer)) return false;
    if (BufferProbe)
    {
        // Read the actual native GameViewportClient after a separate private
        // renderer mode command; this probe does not mutate view flags or CVars.
        if(!FParse::Param(Cmd,TEXT("LanternSurfaceBufferWitness")))return false;
        const FString Requested=Command.RightChop(18);
        const bool Lit=Requested==TEXT("Lit");
        if(!Lit && Requested!=TEXT("BaseColor") && Requested!=TEXT("Roughness") &&
           Requested!=TEXT("WorldNormal") && Requested!=TEXT("MaterialAO"))return false;
        auto* LocalPlayer=PC->GetLocalPlayer();
        auto* MaterialViewportClient=LocalPlayer?LocalPlayer->ViewportClient.Get():nullptr;
        auto* ViewCamera=PC->PlayerCameraManager;
        if(!MaterialViewportClient || !ViewCamera)return false;
        const bool Visualize=MaterialViewportClient->EngineShowFlags.VisualizeBuffer;
        const auto MaterialMode=MaterialViewportClient->GetCurrentBufferVisualizationMode();
        const int32 ActualViewMode=MaterialViewportClient->ViewModeIndex;
        const bool Exact=Lit?(!Visualize && ActualViewMode==int32(VMI_Lit)):
            (Visualize && ActualViewMode==int32(VMI_VisualizeBuffer) && MaterialMode==FName(*Requested));
        const FVector Eye=ViewCamera->GetCameraLocation(),Pawn=Walker->GetActorLocation();
        const FRotator Aim=ViewCamera->GetCameraRotation();
        UE_LOG(LogTemp,Display,TEXT("LANTERN_BUFFER_READ requested=%s actual=%s visualize=%d viewmode=%d complete=%d twin=%d digest=%08x pawn=%.3f,%.3f,%.3f camera=%.3f,%.3f,%.3f rotation=%.3f,%.3f,%.3f fov=%.3f"),
            *Requested,*MaterialMode.ToString(),int32(Visualize),ActualViewMode,int32(Exact),int32(Island->LanternComparison),Island->Digest,
            Pawn.X,Pawn.Y,Pawn.Z,Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,ViewCamera->GetFOVAngle());
        return Exact;
    }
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
            struct SpeciesView { FString Asset,Material,Pipeline; FVector Root,Location,Eye; double Height=0.,Radius=0.,Score=1.e30; int32 VisualHits=8; int32 FernBasalPatches=0; FTransform SourcePose; FBox SourceBounds{ForceInit}; FVector SourceRootLocal=FVector::ZeroVector; UPrimitiveComponent* SourceGroup=nullptr; int32 SourceIndex=INDEX_NONE; };
            SpeciesView Chosen; int32 SeenInstances=0,InvalidPose=0,TooSmall=0,OffGround=0,NoView=0;
            using FFernTriangle=Verdant::Zephyr::FernWitness::Triangle;
            using FFernPoint=Verdant::Zephyr::FernWitness::Point;
            TArray<FFernTriangle> FernTriangles;
            TArray<FVector> FernBasalLocal,FernFrondLocal;
            bool FernSourceRead=false;
            const auto ReadFern=[&](const UStaticMesh* Mesh)
            {
                if(FernSourceRead)return;FernSourceRead=true;
                if(!Mesh||Mesh->GetName()!=TEXT("fern_02_a"))return;
                const auto* Data=Mesh->GetRenderData();
                if(!Data||!Data->LODResources.Num())return;
                const auto& Lod=Data->LODResources[0];const auto& Positions=Lod.VertexBuffers.PositionVertexBuffer;
                if(!Positions.GetVertexData()||!Lod.IndexBuffer.GetIndexDataSize())return;
                const auto Indices=Lod.IndexBuffer.GetArrayView();
                if(Indices.Num()<3||Indices.Num()%3||Indices.Num()/3>25000)return;
                const auto Bounds=Mesh->GetBoundingBox();const auto Center=Bounds.GetCenter();
                const double Height=Bounds.GetSize().Z,Width=FMath::Max(Bounds.GetSize().X,Bounds.GetSize().Y);
                if(!Bounds.IsValid||Height<=0.||Width<=0.)return;
                auto AddUnique=[](TArray<FVector>& Out,const FFernPoint& P){
                    const FVector Pt(P.X,P.Y,P.Z);
                    // This is only source sample de-duplication. Rendered
                    // evidence still requires independent >14-pixel patches.
                    if(!Out.ContainsByPredicate([&](const FVector& Q){return Q.Equals(Pt,.02);}))Out.Add(Pt);
                };
                for(int32 I=0;I<Indices.Num();I+=3)
                {
                    FFernTriangle T;
                    for(int32 J=0;J<3;++J)
                    {
                        if(Indices[I+J]>=Positions.GetNumVertices()){FernTriangles.Reset();FernBasalLocal.Reset();FernFrondLocal.Reset();return;}
                        const FVector P(Positions.VertexPosition(Indices[I+J]));T[J]={P.X,P.Y,P.Z};
                    }
                    FernTriangles.Add(T);
                    for(const auto P:Verdant::Zephyr::FernWitness::Basal(T,Bounds.Min.Z,Height))
                        if(FernBasalLocal.Num()<256)AddUnique(FernBasalLocal,P);
                    for(const auto P:Verdant::Zephyr::FernWitness::Frond(T,{Center.X,Center.Y,Center.Z},Width,Bounds.Min.Z,Height))
                        FernFrondLocal.Add(FVector(P.X,P.Y,P.Z));
                }
                // Evenly distribute retained candidates across the actual
                // source triangle sequence, never the first leaf alone.
                if(FernFrondLocal.Num()>256){
                    TArray<FVector> Spread;for(int32 I=0;I<256;++I)Spread.Add(FernFrondLocal[int32(int64(I)*FernFrondLocal.Num()/256)]);
                    FernFrondLocal=MoveTemp(Spread);
                }
                UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_FERN_SOURCE asset=%s lod=0 triangles=%d basal_surface=%d frond_surface=%d"),
                    *Mesh->GetPathName(),FernTriangles.Num(),FernBasalLocal.Num(),FernFrondLocal.Num());
            };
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
            // This new private qualification must not return to the exact
            // previously failing camera merely because its conservative
            // bounds overlap score was zero. Re-select a visible specimen,
            // using a higher, closer transverse full-root/crown view first.
            const bool Coverage=FParse::Param(Cmd,TEXT("LanternCoverageRefinement"));
            if(Coverage) RepeatReference=false;
            auto Select=[&](UPrimitiveComponent* OwnGroup,int32 OwnIndex,const FString& Asset,const FString& Material,const FString& Pipeline,const FBox& Local,const FTransform& Pose)
            {
                ++SeenInstances;
                if (!Local.IsValid || !Pose.IsValid()) { ++InvalidPose;return; }
                // Living-ground WPO actually anchors at the source bounds
                // centre XY (CPD 22-23), not necessarily the mesh origin.
                const auto RootXY=Pipeline==TEXT("actual_living_ground_wpo")?Local.GetCenter():FVector::ZeroVector;
                const FVector RootLocal(RootXY.X,RootXY.Y,Local.Min.Z);
                const FVector Root=Pose.TransformPosition(RootLocal);
                const double Height=Local.GetSize().Z*Pose.GetScale3D().Z;
                const FVector Axis=Coverage?Pose.TransformVector(FVector(0.,0.,Local.GetSize().Z)):FVector(0.,0.,Height);
                const FVector AimPoint=Coverage?Pose.TransformPosition(Local.GetCenter()):Root+Axis*.46;
                double Floor;
                if (Height<=5.) { ++TooSmall;return; }
                if (!Island->FloorAt(Root,Floor) || FMath::Abs(Floor-Root.Z)>70.) { ++OffGround;return; }
                const double Score=FVector::DistSquared(Root,RepeatReference?ReferenceRoot:Walker->GetActorLocation());
                if (Chosen.VisualHits==0 && Score>=Chosen.Score && (!Asset.EndsWith(TEXT(".fern_02_a"))||Chosen.FernBasalPatches>=4||SeenInstances>192)) return;
                const double Radius=FMath::Max(Local.GetSize().X,Local.GetSize().Y)*Pose.GetScale3D().X*.5;
                const bool Lateral=Coverage&&Pipeline==TEXT("actual_living_ground_wpo")&&Asset.EndsWith(TEXT(".fern_02_a"));
                TArray<FVector> BasalWorld;
                if(Lateral)for(const auto& P:FernBasalLocal)
                {
                    const FVector Contact=Pose.TransformPosition(P);double LocalFloor;
                    if(Island->FloorAt(Contact,LocalFloor)&&FMath::Abs(Contact.Z-LocalFloor)<=3.)BasalWorld.Add(Contact);
                }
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
                const bool Extended=Coverage || FParse::Param(FCommandLine::Get(),TEXT("LanternQualifiedWindTrial"));
                if (Extended)
                    for (int32 I=0;I<12;++I)
                    {
                        const double Angle=FMath::DegreesToRadians(15.+30.*I);
                        Directions.Add(FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.));
                    }
                const TArray<double> Elevations=Lateral?TArray<double>{1.30,.95,.65,1.65}:Coverage?TArray<double>{.36,.48,.18,0.}:Extended?TArray<double>{0.,.18,.36}:TArray<double>{0.};
                const TArray<double> Distances=Lateral?TArray<double>{1.12,1.30,1.65}:Coverage?TArray<double>{1.30,1.65,2.0}:TArray<double>{1.15};
                for (const double DistanceScale:Distances)
                for (const double Elevation:Elevations)
                {
                int32 DirectionIndex=-1;
                for (const FVector& Direction:Directions)
                {
                    ++DirectionIndex;
                    FVector Location=Root+Direction*FMath::Max(260.,Height*DistanceScale);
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
                        WitnessEye=Root+Direction*FMath::Max(8.,Coverage?FMath::Max(Height,Radius*2.)*DistanceScale:Height*DistanceScale);
                        double EyeGround; if (!Island->FloorAt(WitnessEye,EyeGround)) continue;
                        // Watch from above the moving meadow blades. The
                        // target is still the actual unchanged specimen;
                        // only the private witness camera elevation changes.
                        WitnessEye.Z=FMath::Max(EyeGround+FMath::Max(3.,Height*.65),Root.Z+Height*.85);
                    }
                    if (Elevation>0.) WitnessEye.Z=FMath::Max(WitnessEye.Z,Root.Z+Height*Elevation);
                    if(Coverage)
                    {
                        // The actual oriented source box must fit the fixed
                        // 1600x900, 90-degree-horizontal-FOV projection.
                        const FRotationMatrix Camera((AimPoint-WitnessEye).Rotation());
                        const FVector Forward=Camera.GetUnitAxis(EAxis::X),Right=Camera.GetUnitAxis(EAxis::Y),Up=Camera.GetUnitAxis(EAxis::Z);
                        bool Fits=true;
                        for(int32 Corner=0;Corner<8;++Corner)
                        {
                            const FVector P=Pose.TransformPosition(FVector(Corner&1?Local.Max.X:Local.Min.X,
                                Corner&2?Local.Max.Y:Local.Min.Y,Corner&4?Local.Max.Z:Local.Min.Z))-WitnessEye;
                            const double Depth=FVector::DotProduct(P,Forward);
                            if(Depth<=1. || FMath::Abs(FVector::DotProduct(P,Right))>.90*Depth ||
                                FMath::Abs(FVector::DotProduct(P,Up))>.90*Depth*900./1600.) {Fits=false;break;}
                        }
                        if(!Fits)continue;
                    }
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
                        const FVector Target=Root+Axis*Band;
                        FHitResult Occluder;
                        const double NearTarget=FMath::Min(100.,FVector::Dist(WitnessEye,Target)*.14);
                        if (GetWorld()->LineTraceSingleByChannel(Occluder,WitnessEye,Target,ECC_Visibility,Query) &&
                            FVector::Dist(Occluder.ImpactPoint,Target)>NearTarget) { Clear=false;break; }
                    }
                    if (!Clear) continue;
                    const FVector Side=FVector(-Direction.Y,Direction.X,0)*Radius*.65;
                    const FVector Crown=Root+Axis*.72;
                    int32 Hits=0;
                    for (const FVector& Target:{Root+Axis*.03,Root+Axis*.18,Root+Axis*.48,Crown,Crown-Side,Crown+Side,Root+Axis*.92})
                        Hits+=int32(VisualBlocked(WitnessEye,Target,OwnGroup,OwnIndex));
                    int32 BasalPatches=0;
                    if(Lateral)
                    {
                        const FRotationMatrix Camera((AimPoint-WitnessEye).Rotation());
                        const FVector Forward=Camera.GetUnitAxis(EAxis::X),Right=Camera.GetUnitAxis(EAxis::Y),Up=Camera.GetUnitAxis(EAxis::Z);
                        TArray<FVector2D> ScreenPoints;
                        for(const auto& P:BasalWorld)
                        {
                            const FVector Delta=P-WitnessEye;const double Depth=FVector::DotProduct(Delta,Forward);
                            if(Depth<=1.)continue;
                            const FVector2D Screen(800.+800.*FVector::DotProduct(Delta,Right)/Depth,450.-800.*FVector::DotProduct(Delta,Up)/Depth);
                            if(Screen.X<24.||Screen.X>1576.||Screen.Y<24.||Screen.Y>876.||VisualBlocked(WitnessEye,P,OwnGroup,OwnIndex))continue;
                            if(!ScreenPoints.ContainsByPredicate([&](const FVector2D& Q){return FVector2D::DistSquared(Screen,Q)<=14.*14.;}))ScreenPoints.Add(Screen);
                            if(ScreenPoints.Num()>=4)break;
                        }
                        BasalPatches=ScreenPoints.Num();
                    }
                    if (Hits<Chosen.VisualHits || (Hits==Chosen.VisualHits &&
                        ((Lateral && BasalPatches>Chosen.FernBasalPatches)||(BasalPatches==Chosen.FernBasalPatches&&Score<Chosen.Score))))
                        Chosen={Asset,Material,Pipeline,Root,Location,WitnessEye,Height,Radius,Score,Hits,BasalPatches,Pose,Local,RootLocal,OwnGroup,OwnIndex};
                    if (Hits==0 && (!Lateral||BasalPatches>=4)) return;
                }
                } // alternative private witness elevations/distances
                ++NoView;
            };
            for (auto* Group:StaticGroups)
            {
                if (!Group || !Group->IsRegistered() || !Group->IsVisible() || Group->bHiddenInGame || !Group->GetStaticMesh()) continue;
                const auto* Mesh=Group->GetStaticMesh().Get();
                                if (Mesh->GetName()!=Wanted)continue;
                const bool Living=FParse::Param(Cmd,TEXT("LanternLivingGroundTrial")) && Verdant::Lantern::LivingGroundWind(*Group);
                if (!Mesh->GetPathName().StartsWith(TEXT("/Game/BlackAlder/")) && !Living)continue;
                if(Living)
                {
                    if(Coverage&&Mesh->GetName()==TEXT("fern_02_a"))ReadFern(Mesh);
                    const auto* Scene=Group->GetSceneProxy();
                    if(!Scene || !Scene->EvaluateWorldPositionOffset() || !Scene->AnyMaterialHasWorldPositionOffset())continue;
                    UE_LOG(LogTemp,Display,TEXT("LANTERN_LIVING_WIND_PROXY asset=%s actual_wpo=1 material_wpo=1"),*Mesh->GetPathName());
                }
                const auto* Material=Group->GetMaterial(0);
                if (!Material) continue;
                for (int32 Index=0;Index<Group->GetInstanceCount();++Index)
                {
                    FTransform Pose; if (Group->GetInstanceTransform(Index,Pose,true))
                        Select(Group,Index,Mesh->GetPathName(),Material->GetPathName(),Living?TEXT("actual_living_ground_wpo"):TEXT("actual_static_material"),Mesh->GetBoundingBox(),Pose);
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
            const FVector AimPoint=Coverage?Chosen.SourcePose.TransformPosition(Chosen.SourceBounds.GetCenter()):Chosen.Root+FVector(0.,0.,Chosen.Height*.46);
            const FRotator View=(AimPoint-Chosen.Eye).Rotation();
            if (!Walker->TeleportTo(Chosen.Location,FRotator(0.,View.Yaw,0.))) return false;
            Walker->GetCharacterMovement()->StopMovementImmediately(); PC->SetControlRotation(View);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_SPECIES asset=%s material=%s pipeline=%s root=%.3f,%.3f,%.3f height_cm=%.3f camera=%.3f,%.3f,%.3f rotation=%.3f,%.3f"),
                *Chosen.Asset,*Chosen.Material,*Chosen.Pipeline,Chosen.Root.X,Chosen.Root.Y,Chosen.Root.Z,Chosen.Height,Chosen.Eye.X,Chosen.Eye.Y,Chosen.Eye.Z,View.Pitch,View.Yaw);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_VISUAL_BOUNDS asset=%s blocked=%d checks=7 occluders=%d"),*Chosen.Asset,Chosen.VisualHits,VisualBoxes.Num());
            LanternWindSpeciesRoot=Chosen.Root; LanternWindSpeciesHeight=Chosen.Height;
            LanternWindSpeciesRadius=Chosen.Radius; LanternWindSpeciesAsset=Chosen.Asset;
            LanternWindSourcePose.Reset();LanternWindContactWorld.Reset();LanternWindFernFrondWorld.Reset();LanternWindFernTriangles=0;
            if(Coverage)
            {
                LanternWindSourcePose=Chosen.SourcePose;LanternWindSourceBounds=Chosen.SourceBounds;
                LanternWindSourceGroup=Chosen.SourceGroup;LanternWindSourceIndex=Chosen.SourceIndex;
                LanternWindSourceRootLocal=Chosen.SourceRootLocal;
                // Use real rendered static-mesh LOD contact vertices, not
                // the lower third of a projected plant. Exact source bound
                // minimum and actual ground proximity are both required.
                if(Chosen.Pipeline==TEXT("actual_living_ground_wpo"))
                {
                    const auto* Group=Cast<UHierarchicalInstancedStaticMeshComponent>(Chosen.SourceGroup);
                    const auto* Mesh=Group?Group->GetStaticMesh().Get():nullptr;
                    const auto* Data=Mesh?Mesh->GetRenderData():nullptr;
                    if(Data && Data->LODResources.Num())
                    {
                        const auto& Positions=Data->LODResources[0].VertexBuffers.PositionVertexBuffer;
                        if(Positions.GetVertexData())
                        for(uint32 I=0;I<Positions.GetNumVertices() && LanternWindContactWorld.Num()<96;++I)
                        {
                            const FVector Local(Positions.VertexPosition(I));
                            if(Local.Z>Chosen.SourceBounds.Min.Z+Chosen.SourceBounds.GetSize().Z*.04)continue;
                            const FVector Contact=Chosen.SourcePose.TransformPosition(Local);
                            double Floor;
                            if(!Island->FloorAt(Contact,Floor) || FMath::Abs(Contact.Z-Floor)>3.)continue;
                            if(!LanternWindContactWorld.ContainsByPredicate([&](const FVector& P){return P.Equals(Contact,.2);}))
                                LanternWindContactWorld.Add(Contact);
                        }
                    }
                }
                if(Chosen.Asset.EndsWith(TEXT(".fern_02_a"))&&Chosen.Pipeline==TEXT("actual_living_ground_wpo"))
                {
                    LanternWindFernTriangles=FernTriangles.Num();LanternWindContactWorld.Reset();
                    const FVector EyeLocal=Chosen.SourcePose.InverseTransformPosition(Chosen.Eye);
                    const auto VisibleSurface=[&](const FVector& Local)
                    {
                        const FVector World=Chosen.SourcePose.TransformPosition(Local);
                        if(VisualBlocked(Chosen.Eye,World,Chosen.SourceGroup,Chosen.SourceIndex))return false;
                        // Conservative actual source LOD occlusion (masked
                        // cards are treated as opaque blockers, never proof).
                        const FVector Before=Local-(Local-EyeLocal).GetSafeNormal()*.05;
                        for(const auto& T:FernTriangles)
                        {
                            const FVector A(T[0].X,T[0].Y,T[0].Z),B(T[1].X,T[1].Y,T[1].Z),C(T[2].X,T[2].Y,T[2].Z);
                            FVector Hit,Normal;
                            if(FMath::SegmentTriangleIntersection(EyeLocal,Before,A,B,C,Hit,Normal)||
                                FMath::SegmentTriangleIntersection(EyeLocal,Before,C,B,A,Hit,Normal))return false;
                        }
                        return true;
                    };
                    for(const auto& Local:FernBasalLocal)
                    {
                        const FVector Contact=Chosen.SourcePose.TransformPosition(Local);double Soil;
                        if(!Island->FloorAt(Contact,Soil)||FMath::Abs(Contact.Z-Soil)>3.||!VisibleSurface(Local))continue;
                        if(LanternWindContactWorld.Num()<128)LanternWindContactWorld.Add(Contact);
                    }
                    for(const auto& Local:FernFrondLocal)
                    {
                        if(VisibleSurface(Local)&&LanternWindFernFrondWorld.Num()<128)
                            LanternWindFernFrondWorld.Add(Chosen.SourcePose.TransformPosition(Local));
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_SOURCE_POSE asset=%s axis=%s contacts=%d"),
                    *Chosen.Asset,*Chosen.SourcePose.TransformVector(FVector(0,0,Chosen.SourceBounds.GetSize().Z)).ToString(),LanternWindContactWorld.Num());
            }
            // Exact fixed native camera, not idle pawn/boom motion. It views
            // the real procedurally placed source specimen and is transient.
            FActorSpawnParameters Params; Params.ObjectFlags=RF_Transient;
            auto* Fixed=GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(),Chosen.Location,View,Params);
            if (!Fixed || !Fixed->GetCameraComponent()) return false;
            const FVector Eye=Chosen.Eye;
            const FRotator FixedAim=(AimPoint-Eye).Rotation();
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
            if(Coverage && FParse::Param(Cmd,TEXT("LanternWindPoseWitness")))
            {
                auto* Local=PC->GetLocalPlayer();auto* WindViewportClient=Local?Local->ViewportClient.Get():nullptr;
                if(!WindViewportClient || LanternWindPreviousDynamicShadows.IsSet())return false;
                LanternWindPreviousDynamicShadows=bool(WindViewportClient->EngineShowFlags.DynamicShadows);
                WindViewportClient->EngineShowFlags.SetDynamicShadows(false);
            }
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
                PC->SetViewTarget(Walker); Fixed->Destroy(); LanternWindSpeciesCamera.Reset(); LanternWindSpeciesRoot.Reset(); LanternWindSourcePose.Reset(); LanternWindContactWorld.Reset(); LanternWindFernFrondWorld.Reset(); LanternWindFernTriangles=0; LanternWindSourceGroup.Reset(); LanternWindSourceIndex=INDEX_NONE;
                if(LanternWindPreviousDynamicShadows.IsSet())
                {
                    auto* Local=PC->GetLocalPlayer();auto* WindViewportClient=Local?Local->ViewportClient.Get():nullptr;
                    if(!WindViewportClient)return false;
                    WindViewportClient->EngineShowFlags.SetDynamicShadows(LanternWindPreviousDynamicShadows.GetValue());
                    UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_SHADOW_RESTORE dynamic=%d"),int32(WindViewportClient->EngineShowFlags.DynamicShadows));
                    LanternWindPreviousDynamicShadows.Reset();
                }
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
        if(FParse::Param(Cmd,TEXT("LanternLivingGroundTrial")))
        {
            auto* Collection=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));
            auto* Runtime=Collection?GetWorld()->GetParameterCollectionInstance(Collection):nullptr;
            FLinearColor Value;
            if(!Runtime || !Runtime->GetVectorParameterValue(TEXT("WindVelocity"),Value))return false;
            UE_LOG(LogTemp,Display,TEXT("LANTERN_LIVING_WIND_FIELD state=%s x=%.5f y=%.5f"),Calm?TEXT("calm"):TEXT("breeze"),Value.R,Value.G);
        }
        if (LanternWindSpeciesRoot.IsSet())
        {
            const auto* Camera=PC->PlayerCameraManager.Get();
            if (!Camera || LanternWindSpeciesHeight<=5. || LanternWindSpeciesRadius<=1.) return false;
            const FVector Root=LanternWindSpeciesRoot.GetValue();
            const FVector Axis=LanternWindSourcePose.IsSet()?LanternWindSourcePose.GetValue().TransformVector(FVector(0.,0.,LanternWindSourceBounds.GetSize().Z)):FVector(0.,0.,LanternWindSpeciesHeight);
            const FVector Top=Root+Axis;
            const FVector Side=FRotationMatrix(Camera->GetCameraRotation()).GetUnitAxis(EAxis::Y)*LanternWindSpeciesRadius*.75;
            const FVector Crown=Root+Axis*.72;
            FVector2D A,B,L,Right;
            if (!PC->ProjectWorldLocationToScreen(Root,A) || !PC->ProjectWorldLocationToScreen(Top,B) ||
                !PC->ProjectWorldLocationToScreen(Crown-Side,L) || !PC->ProjectWorldLocationToScreen(Crown+Side,Right)) return false;
            if(LanternWindSourcePose.IsSet())
            {
                bool First=true;
                const auto& Pose=LanternWindSourcePose.GetValue();const auto& LocalBounds=LanternWindSourceBounds;
                for(int32 Corner=0;Corner<4;++Corner)
                {
                    FVector2D Screen;
                    if(!PC->ProjectWorldLocationToScreen(Pose.TransformPosition(FVector(Corner&1?LocalBounds.Max.X:LocalBounds.Min.X,
                        Corner&2?LocalBounds.Max.Y:LocalBounds.Min.Y,LocalBounds.Min.Z+.72*LocalBounds.GetSize().Z)),Screen))return false;
                    if(First || Screen.X<L.X)L=Screen;
                    if(First || Screen.X>Right.X)Right=Screen;
                    First=false;
                }
            }
            int32 Width=0,Height=0; PC->GetViewportSize(Width,Height);
            const FVector Actual=Camera->GetCameraLocation(); const FRotator Aim=Camera->GetCameraRotation();
            if(LanternWindSourcePose.IsSet())
            {
                const auto& Pose=LanternWindSourcePose.GetValue();const auto& Bounds=LanternWindSourceBounds;
                FTransform ActualPose;const auto* Source=LanternWindSourceGroup.Get();
                if(!Source || !Source->IsRegistered() || Source->bHiddenInGame || LanternWindSourceIndex<0)return false;
                bool PoseRead=false;
                if(const auto* HISM=Cast<UHierarchicalInstancedStaticMeshComponent>(Source);HISM && LanternWindSourceIndex<HISM->GetInstanceCount())
                    PoseRead=HISM->GetInstanceTransform(LanternWindSourceIndex,ActualPose,true);
                else if(const auto* Skin=Cast<UInstancedSkinnedMeshComponent>(Source);Skin && LanternWindSourceIndex<Skin->GetInstanceCount())
                    PoseRead=Skin->GetInstanceTransform(Skin->GetInstanceId(LanternWindSourceIndex),ActualPose,true);
                if(!PoseRead || !ActualPose.Equals(Pose,.005))return false;
                if(FParse::Param(Cmd,TEXT("LanternWindPoseWitness")))
                {
                    auto* Local=PC->GetLocalPlayer();auto* WindViewportClient=Local?Local->ViewportClient.Get():nullptr;
                    if(!WindViewportClient || !LanternWindPreviousDynamicShadows.IsSet() || WindViewportClient->EngineShowFlags.DynamicShadows)return false;
                    UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_SHADOW_ISOLATION asset=%s state=%s dynamic=0 same_source_pose=1"),
                        *LanternWindSpeciesAsset,Calm?TEXT("calm"):TEXT("breeze"));
                }
                else
                {
                    auto* Local=PC->GetLocalPlayer();auto* WindViewportClient=Local?Local->ViewportClient.Get():nullptr;
                    if(!WindViewportClient || !WindViewportClient->EngineShowFlags.DynamicShadows || LanternWindPreviousDynamicShadows.IsSet())return false;
                    UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_NORMAL_CONTEXT asset=%s state=%s dynamic=1 same_source_pose=1"),
                        *LanternWindSpeciesAsset,Calm?TEXT("calm"):TEXT("breeze"));
                }
                double MinX=Width,MinY=Height,MaxX=0.,MaxY=0.;
                for(int32 Corner=0;Corner<8;++Corner)
                {
                    FVector2D Screen;
                    if(!PC->ProjectWorldLocationToScreen(Pose.TransformPosition(FVector(Corner&1?Bounds.Max.X:Bounds.Min.X,
                        Corner&2?Bounds.Max.Y:Bounds.Min.Y,Corner&4?Bounds.Max.Z:Bounds.Min.Z)),Screen))return false;
                    MinX=FMath::Min(MinX,Screen.X);MinY=FMath::Min(MinY,Screen.Y);MaxX=FMath::Max(MaxX,Screen.X);MaxY=FMath::Max(MaxY,Screen.Y);
                }
                const bool Full=MinX>=24. && MinY>=24. && MaxX<=Width-24. && MaxY<=Height-24.;
                UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_FRAME_BOUNDS asset=%s state=%s box=%.2f,%.2f,%.2f,%.2f full=%d"),
                    *LanternWindSpeciesAsset,Calm?TEXT("calm"):TEXT("breeze"),MinX,MinY,MaxX,MaxY,int32(Full));
                FString Contacts;
                for(const auto& ContactPoint:LanternWindContactWorld)
                {
                    FVector2D Screen;if(!PC->ProjectWorldLocationToScreen(ContactPoint,Screen))continue;
                    if(Screen.X<24. || Screen.Y<24. || Screen.X>Width-24. || Screen.Y>Height-24.)continue;
                    if(!Contacts.IsEmpty())Contacts+=TEXT(";");
                    Contacts+=FString::Printf(TEXT("%.2f,%.2f"),Screen.X,Screen.Y);
                }
                UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_CONTACT_POINTS asset=%s state=%s points=%s"),
                    *LanternWindSpeciesAsset,Calm?TEXT("calm"):TEXT("breeze"),Contacts.IsEmpty()?TEXT("none"):*Contacts);
                if(LanternWindSpeciesAsset.EndsWith(TEXT(".fern_02_a")))
                {
                    FString Fronds;
                    for(const auto& Frond:LanternWindFernFrondWorld)
                    {
                        FVector2D Screen;if(!PC->ProjectWorldLocationToScreen(Frond,Screen))continue;
                        if(Screen.X<24.||Screen.Y<24.||Screen.X>Width-24.||Screen.Y>Height-24.)continue;
                        if(!Fronds.IsEmpty())Fronds+=TEXT(";");
                        Fronds+=FString::Printf(TEXT("%.2f,%.2f"),Screen.X,Screen.Y);
                    }
                    UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_FERN_PROJECTION asset=%s state=%s lod=0 triangles=%d contact=%s fronds=%s"),
                        *LanternWindSpeciesAsset,Calm?TEXT("calm"):TEXT("breeze"),LanternWindFernTriangles,
                        Contacts.IsEmpty()?TEXT("none"):*Contacts,Fronds.IsEmpty()?TEXT("none"):*Fronds);
                }
                if(!Full)return false;
            }
            UE_LOG(LogTemp,Display,TEXT("LANTERN_WIND_PROJECT asset=%s state=%s root=%.2f,%.2f top=%.2f,%.2f left=%.2f,%.2f right=%.2f,%.2f viewport=%d,%d camera=%.3f,%.3f,%.3f,%.3f,%.3f fov=%.3f"),
                *LanternWindSpeciesAsset,Calm?TEXT("calm"):TEXT("breeze"),A.X,A.Y,B.X,B.Y,L.X,L.Y,Right.X,Right.Y,Width,Height,Actual.X,Actual.Y,Actual.Z,Aim.Pitch,Aim.Yaw,Camera->GetFOVAngle());
        }
        return Amp>=0. && (Calm?Speed<.01:Speed>1.);
    }
    const FString Name=Command.RightChop(11);
    FVector Best=Walker->GetActorLocation(); double BestScore=-1.e30; bool Found=Name==TEXT("Spawn") || Name==TEXT("Ground");
    if(Name==TEXT("Ground") && FParse::Param(Cmd,TEXT("LanternCoverageRefinement")))
    {
        if(!LanternCoverageGroundAnchor.IsSet())
        {
            LanternCoverageGroundAnchor=Best; LanternCoverageGroundIsland=Island;
            UE_LOG(LogTemp,Display,TEXT("LANTERN_GROUND_ANCHOR state=record xyz=%.3f,%.3f,%.3f"),Best.X,Best.Y,Best.Z);
        }
        else
        {
            if(LanternCoverageGroundIsland.Get()!=Island)return false;
            const FVector Target=LanternCoverageGroundAnchor.GetValue();
            const auto* Cap=Walker->GetCapsuleComponent();
            FCollisionQueryParams Query;Query.AddIgnoredActor(Walker);
            double Ground;
            if(!Cap || !Island->FloorAt(Target,Ground) || FMath::Abs(Target.Z-Ground-Cap->GetScaledCapsuleHalfHeight())>6.)return false;
            const auto Environment=Island->SampleEnvironment(Target);
            if(!Environment.bValid || Environment.Water.Valid || GetWorld()->OverlapBlockingTestByChannel(Target,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()),Query))return false;
            if(!Walker->TeleportTo(Target,FRotator(0,-23.,0.)))return false;
            Walker->GetCharacterMovement()->StopMovementImmediately();
            Best=Walker->GetActorLocation();
            if(!Best.Equals(Target,.05))return false;
            UE_LOG(LogTemp,Display,TEXT("LANTERN_GROUND_ANCHOR state=return xyz=%.3f,%.3f,%.3f delta_cm=%.6f"),Best.X,Best.Y,Best.Z,FVector::Dist(Best,Target));
        }
    }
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
    UE_LOG(LogTemp,Display,TEXT("LANTERN_SITE name=%s twin=%d xyz=%.3f,%.3f,%.3f camera=%.3f,%.3f FOV=%.3f"),*Name,int(Island->LanternComparison),Best.X,Best.Y,Best.Z,Pitch,Yaw,PC->PlayerCameraManager ? PC->PlayerCameraManager->GetFOVAngle() : 0.f);
    return true;
}
#endif
