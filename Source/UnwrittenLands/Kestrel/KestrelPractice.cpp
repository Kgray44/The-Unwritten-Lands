#include "KestrelPractice.h"
#include "NativeCourseTransport.h"
#include "PrivateAirProbe.h"
#include "WingClearance.h"
#include "Engine/OverlapResult.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "../Horizon.h"
#include "../Atmosphere/LivingField.h"
#include "FlightReliability.h"
#include "../UI/WayfinderHUD.h"
#include "../UI/WayfinderPreferences.h"
#include "Engine/LocalPlayer.h"
#include "../Equipment/FieldCamera.h"
#include "../Equipment/BodyMount.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PhysicsVolume.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Engine/Engine.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace {
const FColor Finishes[]={FColor(218,191,133),FColor(113,128,91),FColor(80,59,37),FColor(118,78,42),FColor(66,76,77),FColor(179,134,59),FColor(68,42,31),FColor(184,155,97)};
static_assert(UE_ARRAY_COUNT(Finishes)==Kestrel::Mechanical::Sections);
FVector V(Kestrel::Vec P){return FVector(P.x,P.y,P.z);}
Kestrel::Vec P(FVector V){return {V.X,V.Y,V.Z};}
Kestrel::Mechanical::HarnessBody FitWebbing(const ACharacter& Walker,const FTransform& Mount)
{
    Kestrel::Mechanical::HarnessBody F;
    const FName Clavicle[]={TEXT("clavicle_l"),TEXT("clavicle_r")},UpperArm[]={TEXT("upperarm_l"),TEXT("upperarm_r")},Thigh[]={TEXT("thigh_l"),TEXT("thigh_r")},Calf[]={TEXT("calf_l"),TEXT("calf_r")};
    const auto Map=[&](Kestrel::Vec& Point,Kestrel::Vec& Out,FName Bone){
        FTransform Shift;if(!BodyMount::Delta(Walker,Bone,Shift))return;
        Point=P(Mount.InverseTransformPosition(Shift.TransformPosition(V(Point))));
        Out=P(Mount.InverseTransformVectorNoScale(Shift.TransformVectorNoScale(V(Out))));
    };
    for(std::size_t I=0;I<2;++I){
        // Hardware ends stay fixed to the mounted board; contact guides follow
        // the actual shoulder, ribs, pelvis and animated thigh independently.
        for(std::size_t J=1;J<=3;++J)Map(F.Shoulder[I][J],F.ShoulderOut[I][J],Clavicle[I]);
        for(std::size_t J=4;J<=6;++J)Map(F.Shoulder[I][J],F.ShoulderOut[I][J],J==4?FName(TEXT("spine_02")):FName(TEXT("pelvis")));
        Map(F.Leg[I][1],F.LegOut[I][1],TEXT("pelvis"));
        for(std::size_t J=2;J<=5;++J)Map(F.Leg[I][J],F.LegOut[I][J],Thigh[I]);
        for(std::size_t J=6;J<=7;++J)Map(F.Leg[I][J],F.LegOut[I][J],TEXT("pelvis"));
        const auto* Body=Walker.GetMesh();FTransform Shift;
        if(Body&&Body->GetBoneIndex(UpperArm[I])!=INDEX_NONE&&Body->GetBoneIndex(TEXT("spine_03"))!=INDEX_NONE&&Body->GetBoneIndex(TEXT("spine_02"))!=INDEX_NONE&&BodyMount::Delta(Walker,TEXT("spine_03"),Shift)){
            const auto Local=[&](FName Bone){return Mount.InverseTransformPosition(Walker.GetActorTransform().InverseTransformPosition(Body->GetSocketLocation(Bone)));};
            const auto Direction=[&](FVector V){return Mount.InverseTransformVectorNoScale(Shift.TransformVectorNoScale(V));};
            const FVector Front=Direction(FVector::ForwardVector),Outer=Direction(FVector::RightVector*(I?1.:-1.)),Chest=Local(TEXT("spine_03"));
            const double Width=FMath::Abs(FVector::DotProduct(Local(UpperArm[I])-Chest,Outer.GetSafeNormal()));
            Kestrel::Mechanical::SnugFrontGuide(F.Shoulder[I][3],P(Chest),P(Front),P(Outer),Width);
            Kestrel::Mechanical::SnugFrontGuide(F.Shoulder[I][4],P(Local(TEXT("spine_02"))),P(Front),P(Outer),Width*.90);
        }
        if(Body&&Body->GetBoneIndex(Thigh[I])!=INDEX_NONE&&Body->GetBoneIndex(Calf[I])!=INDEX_NONE&&BodyMount::Delta(Walker,Thigh[I],Shift)){
            const auto Local=[&](FName Bone){return Mount.InverseTransformPosition(Walker.GetActorTransform().InverseTransformPosition(Body->GetSocketLocation(Bone)));};
            const auto Direction=[&](FVector V){return Mount.InverseTransformVectorNoScale(Shift.TransformVectorNoScale(V));};
            Kestrel::Mechanical::FitLegRing(F,I,P(Local(Thigh[I])),P(Local(Calf[I])),P(Direction(FVector::ForwardVector)),P(Direction(FVector::RightVector*(I?1.:-1.))));
        }
    }
    return F;
}

void Draw(UProceduralMeshComponent& Mesh,const Kestrel::Mechanical::MeshSet& Sections,UMaterialInterface* Finish,UMaterialInterface* Canvas,bool Initial,double Wetness)
{
    for(std::size_t I=0;I<Sections.size();++I){
        const auto& S=Sections[I];if(S.Vertices.empty())continue;
        TArray<FVector> Positions,Normals;TArray<FVector2D> UV;TArray<FLinearColor> Colors;TArray<FProcMeshTangent> Tangents;
        Positions.Reserve(int32(S.Vertices.size()));Normals.Reserve(int32(S.Vertices.size()));UV.Reserve(int32(S.Vertices.size()));
        for(const auto& Vert:S.Vertices){Positions.Add(V(Vert.P));Normals.Add(V(Vert.N));UV.Add({Vert.U,Vert.V});const FVector Normal=V(Vert.N),Ref=FMath::Abs(Normal.Z)>.9?FVector::RightVector:FVector::UpVector;
            const FVector Tangent=Vert.Tangent.Length()>.5?V(Vert.Tangent):FVector::CrossProduct(Ref,Normal).GetSafeNormal();Tangents.Emplace(Tangent,false);}
        Colors.Init(FLinearColor::FromSRGBColor(Finishes[I]),Positions.Num());
        const bool IsCloth=I==std::size_t(Kestrel::Mechanical::Surface::Canvas)||I==std::size_t(Kestrel::Mechanical::Surface::CanvasDark)||I==std::size_t(Kestrel::Mechanical::Surface::Leather)||I==std::size_t(Kestrel::Mechanical::Surface::Cord);
        if(Initial){TArray<int32> Index;Index.Reserve(int32(S.Indices.size()));
            // UE uses clockwise front faces; the portable geometry convention
            // is cross(B-A,C-A). Keep the actual smooth normals and reverse indices.
            for(std::size_t J=0;J<S.Indices.size();J+=3){Index.Add(int32(S.Indices[J]));Index.Add(int32(S.Indices[J+2]));Index.Add(int32(S.Indices[J+1]));}
            Mesh.CreateMeshSection_LinearColor(int32(I),Positions,Index,Normals,UV,Colors,Tangents,false);
            if(UMaterialInterface* Source=IsCloth&&Canvas?Canvas:Finish){if(auto* Mat=UMaterialInstanceDynamic::Create(Source,&Mesh)){if(Source==Finish)Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Finishes[I]));Mesh.SetMaterial(int32(I),Mat);}}
        } else Mesh.UpdateMeshSection_LinearColor(int32(I),Positions,Normals,UV,Colors,Tangents,false);
        if(IsCloth&&Canvas)if(auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh.GetMaterial(int32(I))))Mat->SetScalarParameterValue(TEXT("FabricWetness"),float(Wetness));
    }
}
}


UKestrelPractice::UKestrelPractice()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.TickGroup=TG_PrePhysics;
    SetIsReplicatedByDefault(false);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Finish(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    FinishMaterial=Finish.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Canvas(TEXT("/Game/UnwrittenLands/Characters/M_TrailCanvas.M_TrailCanvas"));
    CanvasMaterial=Canvas.Object;
}
bool UKestrelPractice::Ready() const
{
    const ACharacter* C=Walker.Get();const auto* PC=C?Cast<AHorizonController>(C->GetController()):nullptr;
    return bArmed&&IsInGameThread()&&C&&PC&&PC->IsLocalController()&&C->HasAuthority()&&
        GetWorld()&&GetWorld()->GetNetMode()==NM_Standalone&&Island.IsValid()&&Island->Ready&&
        PC->GetViewTarget()==C&&!PC->IsPaused()&&!PC->IsMoveInputIgnored()&&Movement.IsValid();
}
Kestrel::Readout UKestrelPractice::FieldReadout() const
{
    if(!Walker.IsValid()||!Movement.IsValid()||!bArmed)return {};
    auto R=Kestrel::FlightReadout(bArmed,State.Equipment,VisualOpen,Movement->IsFalling(),LastSpeed,Movement->Velocity.Z*.01,LastLift,LaunchIntent.Armed());
    R.Flaring=SurfaceControl.Flaring&&R.Mode==Kestrel::ReadoutMode::Flying;
    R.FlareReady=R.Mode==Kestrel::ReadoutMode::Flying&&Kestrel::FlareApproachReady(LastHeightM,LastSpeed,LastClosingMs);
    R.FlapDegrees=LastFlapDegrees;
    if(R.Mode==Kestrel::ReadoutMode::Flying)R.Stall=Kestrel::StallMargin(Rig,LastSpeed,LastDensity,State.Wing.Bank,LastAlphaDegrees*Kestrel::Pi/180.,LastStalled);
    R.VarioValid=LastVario.Valid;R.AirVerticalAvailable=LastAirVerticalAvailable;R.SmoothedClimbMs=LastVario.ClimbMs;R.EnergyClimbMs=LastVario.EnergyMs;R.LocalAirVerticalMs=LastAirVerticalMs;R.ThermalId=LastThermalId;R.ThermalContributionMs=LastThermalContributionMs;R.ThermalCenterM=LastThermalCenterM;R.ThermalRadiusM=LastThermalRadiusM;
    return R;
}
bool UKestrelPractice::ToggleEquipment(ACharacter& Player,AIsland* Land)
{
    auto* PC=Cast<AHorizonController>(Player.GetController());auto* Movement=Player.GetCharacterMovement();
    if(!PC||!PC->IsLocalController()||!Player.HasAuthority()||Player.GetNetMode()!=NM_Standalone||!Movement||!Movement->IsMovingOnGround()||PC->GetViewTarget()!=&Player)return false;
    if(auto* Existing=Player.FindComponentByClass<UKestrelPractice>();Existing&&Existing->Armed()){
        if(Existing->OpenFraction()!=0.||Existing->VisualFraction()!=0.)return false;
        Existing->Stop();if(GEngine)GEngine->AddOnScreenDebugMessage(-1,2.f,FColor(226,193,130),TEXT("Glider stowed"));return true;
    }
    if(PC->GrappleInHand())return false;
    if(const auto* Camera=Player.FindComponentByClass<UFieldCamera>();Camera&&Camera->CameraPhase()!=0)return false;
    if(!Land)for(TActorIterator<AIsland> It(Player.GetWorld());It;++It)if(It->Ready&&It->SampleEnvironment(Player.GetActorLocation()).bValid){Land=*It;break;}
    if(!Land)return false;
    auto* Glider=Player.FindComponentByClass<UKestrelPractice>();
    if(!Glider){Glider=NewObject<UKestrelPractice>(&Player,NAME_None,RF_Transient);Player.AddInstanceComponent(Glider);Glider->RegisterComponent();}
    return Glider->Start(Land);
}
bool UKestrelPractice::Start(AIsland* Land)
{
    auto* C=Cast<ACharacter>(GetOwner());auto* PC=C?Cast<AHorizonController>(C->GetController()):nullptr;
    if(!C||!PC||!PC->IsLocalController()||!C->HasAuthority()||!Land||!Land->Ready||Land->GetWorld()!=GetWorld()||
       GetWorld()->GetNetMode()!=NM_Standalone||PC->GrappleInHand()||!C->GetCharacterMovement())return false;
    Stop();
    Island=Land;Walker=C;Movement=C->GetCharacterMovement();Rig=Kestrel::Derive(Kestrel::Example(Kestrel::Archetype::Sparrow)).R;
    Rig.OpenSeconds=.45;Rig.FoldSeconds=1.35;LaunchIntent.Cancel();SurfaceControl.Reset();BankResponse.Reset();HoldInput.Reset();LastFlapDegrees=LastHeightM=LastClosingMs=0;LandingContact={};FlightWork={};
    State={};State.Equipment=Kestrel::Equipped(static_cast<uint64>(Land->GetUniqueID()),static_cast<uint64>(C->GetUniqueID()),1);
    if(!Kestrel::ValidSession(State.Equipment))return false;
    bArmed=true;Sequence=0;Frame=0;PriorAirControl=Movement->AirControl;
    State.Wing.Yaw=Kestrel::Wrap(FMath::DegreesToRadians(C->GetActorRotation().Yaw));
    VisualOpen=0;VisualLoad={};WingCadence.Reset();HarnessCadence.Reset();LastRenderedOpen=-1;LastHarnessOpen=-1;LastPressure=0;LastLift=0;LastSpeed=0;VisualWetness=0;PreviousWind=FVector::ZeroVector;
    Movement->AddTickPrerequisiteComponent(this);
    C->LandedDelegate.AddUniqueDynamic(this,&UKestrelPractice::OnGliderLanded);
    C->OnCharacterMovementUpdated.AddUniqueDynamic(this,&UKestrelPractice::OnGliderMovementUpdated);
    if(auto* Capsule=C->GetCapsuleComponent())Capsule->OnComponentHit.AddUniqueDynamic(this,&UKestrelPractice::OnGliderBodyHit);
    bGliderBodyHit=false;bCourseTransportBlocked=false;GliderBodyHitActor.Reset();GliderBodyHitNormal=FVector::ZeroVector;
    SetComponentTickEnabled(true);
    ShowWing();
    if(GEngine)GEngine->AddOnScreenDebugMessage(-1,6.f,FColor(226,193,130),FString::Printf(TEXT("Glider equipped. %s or LMB arms, deploys or folds. Choose keyboard or mouse steering in Settings. Stow on ground."),*PC->KeyLabel(EKeys::F4)));
    UE_LOG(LogTemp,Display,TEXT("KESTREL_PRACTICE armed"));
    return true;
}
bool UKestrelPractice::ClearWing(const Kestrel::Attitude* Proposed,double TargetOpen,double TravelSeconds) const
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Kestrel_ArticulatedPanelClearance);
    if(!Walker.IsValid()||!GetWorld()||!FMath::IsFinite(TargetOpen)||TargetOpen<0.||TargetOpen>1.||TravelSeconds<0.||TravelSeconds>1.)return false;
    const auto* C=Walker.Get();const auto& Before=State.Wing;const auto& After=Proposed?*Proposed:Before;
    // Use actual articulated centre and panel skin bounds. The broad box
    // only accelerates rejection; a broad hit cannot fold the wing unless
    // one of the seven conservative panel hulls also blocks.
    FCollisionQueryParams Q(SCENE_QUERY_STAT(KestrelPracticeWing),false,C);
    const FVector Delta=Movement.IsValid()?Movement->Velocity*TravelSeconds:FVector::ZeroVector;
    const double Current=State.Equipment.Open;
    const int Steps=(!Proposed&&FMath::Abs(TargetOpen-Current)<1.e-6)?0:FMath::Clamp(3+FMath::CeilToInt(FMath::Abs(TargetOpen-Current)*6.),3,9);
    Kestrel::Mechanical::PanelClearance Previous{};FVector PreviousRoot{};FQuat PreviousRotation=FQuat::Identity;
    for(int i=0;i<=Steps;++i){
        const double t=Steps?double(i)/Steps:1.,Open=FMath::Lerp(Current,TargetOpen,t);
        auto Load=VisualLoad;Load.FlapRadians=FMath::Lerp(FMath::DegreesToRadians(LastFlapDegrees),VisualLoad.FlapRadians,t);
        const auto Shape=Kestrel::Mechanical::Pose(Rig,Open,Load);const auto Hull=Kestrel::Mechanical::PanelHull(Shape);
        if(!Hull.Valid)return false;
        const Kestrel::Attitude Att{Kestrel::Wrap(Before.Yaw+t*Kestrel::Wrap(After.Yaw-Before.Yaw)),FMath::Lerp(Before.Pitch,After.Pitch,t),FMath::Lerp(Before.Bank,After.Bank,t)};
        const auto Carrier=Kestrel::Carrier(Att,Open,Shape.Lift);if(!Carrier.Valid)return false;
        const FQuat Rotation=FRotator(FMath::RadiansToDegrees(Carrier.Visual.Pitch),FMath::RadiansToDegrees(Carrier.Visual.Yaw),FMath::RadiansToDegrees(Carrier.Visual.Bank)).Quaternion();
        const FVector Root=C->GetActorLocation()+Delta*t+V(Carrier.Root);
        const auto Broad=Kestrel::Mechanical::WholeHull(Hull);
        const auto Center=[&](const auto& B){return Root+Rotation.RotateVector(V(B.Center()));};
        const auto Overlap=[&](const auto& B){return GetWorld()->OverlapBlockingTestByChannel(Center(B),Rotation,ECC_Visibility,FCollisionShape::MakeBox(V(B.Half())),Q);};
        if(i>0){
            const double Angle=PreviousRotation.AngularDistance(Rotation);
            const auto Sweep=[&](const auto& A,const auto& B,FHitResult& Hit){
                const auto AC=PreviousRoot+PreviousRotation.RotateVector(V(A.Center())),BC=Center(B);
                const FVector HA=V(A.Half()),HB=V(B.Half());
                const double Radius=FMath::Max(HA.Size(),HB.Size());
                const FVector Half(FMath::Max(HA.X,HB.X),FMath::Max(HA.Y,HB.Y),FMath::Max(HA.Z,HB.Z));
                const double Margin=2.*Radius*FMath::Sin(Angle*.5)+1.;
                return GetWorld()->SweepSingleByChannel(Hit,AC,BC,Rotation,ECC_Visibility,FCollisionShape::MakeBox(Half+FVector(Margin)),Q);
            };
            FHitResult BroadHit;
            if(Sweep(Kestrel::Mechanical::WholeHull(Previous),Broad,BroadHit))for(std::size_t J=0;J<Hull.Panels.size();++J){
                FHitResult Hit;if(Sweep(Previous.Panels[J],Hull.Panels[J],Hit)){
                    UE_LOG(LogTemp,Display,TEXT("KESTREL_WING_CONTACT sweep panel=%d actor=%s component=%s open=%.3f impact=%s"),int32(J),*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),Open,*Hit.ImpactPoint.ToCompactString());return false;
                }
            }
        }
        if(Overlap(Broad))for(const auto& B:Hull.Panels)if(Overlap(B)){
            TArray<FOverlapResult> Hits;GetWorld()->OverlapMultiByChannel(Hits,Center(B),Rotation,ECC_Visibility,FCollisionShape::MakeBox(V(B.Half())),Q);
            for(const auto& H:Hits)if(H.bBlockingHit){UE_LOG(LogTemp,Display,TEXT("KESTREL_WING_CONTACT overlap actor=%s component=%s open=%.3f"),*GetNameSafe(H.GetActor()),*GetNameSafe(H.GetComponent()),Open);break;}
            return false;
        }
        Previous=Hull;PreviousRoot=Root;PreviousRotation=Rotation;
    }
    return true;
}
bool UKestrelPractice::ToggleWingFromPointer()
{
    if(!Ready())return false;
    const auto* PC=Cast<AHorizonController>(Walker->GetController());
    if(!PC||PC->GrappleInHand())return false;
    if(const auto* Camera=Walker->FindComponentByClass<UFieldCamera>();Camera&&Camera->CameraPhase()!=0)return false;
    if(const auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD());HUD&&(HUD->ConstructionActive()||HUD->DeviceActive()||HUD->IsGestureWheelOpen()))return false;
    return ToggleWing();
}
bool UKestrelPractice::ToggleWing()
{
    if(!Ready())return false;
    const auto* PC=Cast<AHorizonController>(Walker->GetController());
    const bool Open=State.Equipment.Mode==Kestrel::Phase::Opening||State.Equipment.Mode==Kestrel::Phase::Loaded;
    if(PC->GrappleInHand()){LaunchIntent.Cancel();return false;}
    if(const auto* Camera=Walker->FindComponentByClass<UFieldCamera>();Camera&&Camera->CameraPhase()!=0&&!Open)return false;
    if(State.Equipment.Mode==Kestrel::Phase::Folded&&!Movement->IsFalling()){
        LaunchIntent.Toggle();
        if(GEngine)GEngine->AddOnScreenDebugMessage(-1,2.f,FColor(226,193,130),LaunchIntent.Armed()?TEXT("Glider ready for your next jump"):TEXT("Jump deployment canceled"));
        return true;
    }
    LaunchIntent.Cancel();
    if(State.Equipment.Mode==Kestrel::Phase::Folded){
        const auto Speed=Movement->Velocity;const double Heading=Speed.Size2D()>100.?Speed.Rotation().Yaw:Walker->GetActorRotation().Yaw;
        State.Wing={Kestrel::Wrap(FMath::DegreesToRadians(Heading)),0,0};LaunchYaw=State.Wing.Yaw;FlightAge=0.;State.RecoveryRemaining=0.;FlightWork={};LandingContact={};
        bCourseTransportBlocked=false;bGliderBodyHit=false;GliderBodyHitActor.Reset();GliderBodyHitNormal=FVector::ZeroVector;
    }
    const Kestrel::Access Facts{true,true,Movement->IsFalling(),Open||ClearWing(),true,PC->GrappleInHand()};
    const auto Result=Kestrel::Apply(State.Equipment,{State.Equipment.World,State.Equipment.RigId,State.Equipment.RigRevision,++Sequence,
        Open?Kestrel::Command::Fold:Kestrel::Command::Deploy},Facts);
    if(GEngine)GEngine->AddOnScreenDebugMessage(-1,2.f,FColor(226,193,130),Result==Kestrel::IntentResult::Applied?
        (Open?TEXT("Folding glider"):TEXT("Deploying glider")):TEXT("Wing blocked. Jump into clear air first."));
    UE_LOG(LogTemp,Display,TEXT("KESTREL_PRACTICE intent result=%d"),int32(Result));
    return true;
}
bool UKestrelPractice::AcquirePilotOrientation()
{
    auto* C=Walker.Get();auto* M=Movement.Get();
    if(!C||!M||!C->GetMesh()||C->GetMesh()->GetAttachParent()!=C->GetRootComponent())return false;
    if(!bPilotOverride){
        PriorOrient=M->bOrientRotationToMovement;PriorDesired=M->bUseControllerDesiredRotation;
        PriorYaw=C->bUseControllerRotationYaw;PriorPitch=C->bUseControllerRotationPitch;PriorRoll=C->bUseControllerRotationRoll;
        PriorPilotMesh=C->GetMesh()->GetRelativeTransform();bPilotOverride=true;
    }
    // Control/view remains independent; ordinary walking input cannot turn the
    // body away from the flight heading. Never roll the native collision capsule.
    M->bOrientRotationToMovement=false;M->bUseControllerDesiredRotation=false;
    C->bUseControllerRotationYaw=false;C->bUseControllerRotationPitch=false;C->bUseControllerRotationRoll=false;
    return true;
}
void UKestrelPractice::ReleasePilotOrientation()
{
    if(!bPilotOverride)return;
    if(auto* M=Movement.Get()){M->bOrientRotationToMovement=PriorOrient;M->bUseControllerDesiredRotation=PriorDesired;}
    if(auto* C=Walker.Get()){
        C->bUseControllerRotationYaw=PriorYaw;C->bUseControllerRotationPitch=PriorPitch;C->bUseControllerRotationRoll=PriorRoll;
        if(C->GetMesh())C->GetMesh()->SetRelativeTransform(PriorPilotMesh);
    }
    if(HarnessMesh)HarnessMesh->SetRelativeRotation(FRotator::ZeroRotator);
    bPilotOverride=false;
}
void UKestrelPractice::PosePilot(const Kestrel::PilotCarrier& Carrier)
{
    if(!Carrier.Valid||!bPilotOverride||!Walker.IsValid())return;
    auto* C=Walker.Get();
    C->SetActorRotation(FRotator(0.,FMath::RadiansToDegrees(Carrier.Visual.Yaw),0.));
    const FQuat Lean=FRotator(FMath::RadiansToDegrees(Carrier.Visual.Pitch),0.,FMath::RadiansToDegrees(Carrier.Visual.Bank)).Quaternion();
    if(auto* Mesh=C->GetMesh()){
        auto Pose=PriorPilotMesh;
        Pose.SetRotation(Lean*PriorPilotMesh.GetRotation());
        Pose.SetLocation(Lean.RotateVector(PriorPilotMesh.GetLocation()));
        Mesh->SetRelativeTransform(Pose);
    }
    // Pitch and bank everything about one common pivot, not merely the sail. This keeps
    // shoulder straps and central collar attached throughout a turn.
    if(HarnessMesh)HarnessMesh->SetRelativeTransform(FTransform(Lean,FVector::ZeroVector,FVector::OneVector));
    if(WingMesh){
        WingMesh->SetRelativeLocation(Lean.RotateVector(FVector(-20,0,Carrier.Root.Dot(Carrier.Axes.Normal))));
        WingMesh->SetRelativeRotation(Lean);
    }
}
namespace {
double AngleBetween(const FVector& A,const FVector& B)
{
    return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A.GetSafeNormal(),B.GetSafeNormal()),-1.,1.)));
}
}
bool UKestrelPractice::ProbeStrapVertices(TArray<FVector>& Out) const
{
    Out.Reset();
    if(!HarnessMesh)return false;
    const auto* Section=HarnessMesh->GetProcMeshSection(int32(Kestrel::Mechanical::Surface::Leather));
    // The four real, thick sampled straps have 5,760 vertices in this fixed mesh.
    if(!Section||Section->ProcVertexBuffer.Num()!=5760)return false;
    for(const auto& Vertex:Section->ProcVertexBuffer){if(Vertex.Position.ContainsNaN())return false;Out.Add(Vertex.Position);}
    return true;
}
bool UKestrelPractice::ProbeWornMount(FTransform& Out) const
{
    if(!bArmed||bPilotOverride||!HarnessMesh||!Walker.IsValid())return false;
    Out=HarnessMesh->GetRelativeTransform();return Out.IsValid();
}
bool UKestrelPractice::ReadRenderedFlightHeadingDegrees(double& Out) const
{
    if(!bPilotOverride||!WingMesh||!Walker.IsValid())return false;
    const auto Forward=WingMesh->GetForwardVector();
    if(Forward.ContainsNaN()||Forward.SizeSquared2D()<.0001)return false;
    Out=Forward.Rotation().Yaw;return FMath::IsFinite(Out);
}
double UKestrelPractice::PilotHeadingErrorDegrees() const
{
    if(!bPilotOverride||!WingMesh||!Walker.IsValid()||!Walker->GetMesh())return 1.e9;
    const auto Body=Walker->GetMesh()->GetComponentQuat()*PriorPilotMesh.GetRotation().Inverse();
    return AngleBetween(Body.GetForwardVector(),WingMesh->GetForwardVector());
}
double UKestrelPractice::PilotNormalErrorDegrees() const
{
    if(!bPilotOverride||!WingMesh||!Walker.IsValid()||!Walker->GetMesh())return 1.e9;
    const auto Body=Walker->GetMesh()->GetComponentQuat()*PriorPilotMesh.GetRotation().Inverse();
    return AngleBetween(Body.GetUpVector(),WingMesh->GetUpVector());
}
double UKestrelPractice::PilotAnchorGapCm() const
{
    if(!bPilotOverride||!WingMesh||!HarnessMesh)return 1.e9;
    const auto P=Kestrel::Mechanical::Pose(Rig,VisualOpen,VisualLoad);
    return FVector::Dist(HarnessMesh->GetComponentTransform().TransformPosition(FVector(-20,0,60+P.Lift)),WingMesh->GetComponentLocation());
}
void UKestrelPractice::ReleaseFlightMovement()
{
    ReleasePilotOrientation();
    if(Movement.IsValid()&&bAirOverride){
        Movement->AirControl=PriorAirControl;
        Movement->FallingLateralFriction=PriorFallingFriction;
        Movement->BrakingDecelerationFalling=PriorFallingBrake;
        Movement->BrakingFrictionFactor=PriorBrakingFactor;
        Movement->MaxSimulationIterations=PriorSimulationIterations;
    }
    bAirOverride=false;
}
void UKestrelPractice::StopVarioAudio()
{
    if(VarioAudio&&VarioAudio->IsPlaying())VarioAudio->Stop();
    CueWait=CueLeft=0.;
}
void UKestrelPractice::UpdateVarioAudio(double Dt,int32 Strength)
{
    if(!GetWorld()||!GetWorld()->AllowAudioPlayback()||!LastVario.Valid){StopVarioAudio();return;}
    const auto Tone=Kestrel::VarioCue(LastVario.EnergyMs,Strength);
    if(!Tone.Active){StopVarioAudio();return;}
    CueWait=FMath::Max(0.,CueWait-Dt);CueLeft=FMath::Max(0.,CueLeft-Dt);
    if(VarioAudio&&VarioAudio->IsPlaying()&&CueLeft==0.)VarioAudio->Stop();
    if(CueWait>0.)return;
    if(!VarioWave){VarioWave=NewObject<USoundWaveProcedural>(this);VarioWave->SetSampleRate(22050);VarioWave->NumChannels=1;VarioWave->Duration=INDEFINITELY_LOOPING_DURATION;VarioWave->SampleByteSize=2;}
    if(!VarioAudio)VarioAudio=UGameplayStatics::CreateSound2D(this,VarioWave,float(Tone.Gain),1.f,0.f,nullptr,false,false);
    if(!VarioAudio)return;
    VarioAudio->Stop();VarioWave->ResetAudio();
    const int32 Count=FMath::RoundToInt(22050.*Tone.DurationS);TArray<int16> PCM;PCM.SetNumUninitialized(Count);
    for(int32 i=0;i<Count;++i){const double t=double(i)/22050.;const double envelope=FMath::Min3(1.,t/.012,(Tone.DurationS-t)/.018);PCM[i]=int16(12000.*FMath::Max(0.,envelope)*FMath::Sin(2.*Kestrel::Pi*Tone.Hz*t));}
    VarioWave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    VarioAudio->SetVolumeMultiplier(float(Tone.Gain));VarioAudio->Play();CueLeft=Tone.DurationS+.02;CueWait=Tone.IntervalS;
}
void UKestrelPractice::BeginFlightVolume()
{
    EndFlightVolume();
    if(!Movement.IsValid()||!Walker.IsValid()||!Movement->IsFalling()||!GetWorld())return;
    auto* Component=Movement->UpdatedComponent.Get();if(!Component)return;
    auto* Native=Component->GetPhysicsVolume();
    // Do not replace water or authored special volumes. Only the stock
    // dry volume's arbitrary engine terminal clamp is irrelevant to the
    // glider because gravity + measured aerodynamic drag already limit it.
    if(!Native||Native->bWaterVolume||Native!=GetWorld()->GetDefaultPhysicsVolume())return;
    if(!FlightVolume){
        FActorSpawnParameters Params;Params.ObjectFlags|=RF_Transient;Params.Owner=Walker.Get();
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        FlightVolume=GetWorld()->SpawnActor<APhysicsVolume>(APhysicsVolume::StaticClass(),FTransform::Identity,Params);
        if(!FlightVolume)return;
        FlightVolume->SetActorEnableCollision(false);FlightVolume->SetActorHiddenInGame(true);
        FlightVolume->bWaterVolume=false;FlightVolume->bPhysicsOnContact=false;
        // Numerical headroom only, far above any achievable game flight.
        // Nothing changes the existing aerodynamic solver's finite bounds.
        FlightVolume->TerminalVelocity=1000000.f;
    }
    FlightVolume->FluidFriction=Native->FluidFriction;
    ScopedVolumeComponent=Component;PriorVolume=Native;bPriorVolumeUpdates=Component->GetShouldUpdatePhysicsVolume();
    Component->SetShouldUpdatePhysicsVolume(false);Component->SetPhysicsVolume(FlightVolume,false);
    if(!bVolumeWitness){UE_LOG(LogTemp,Display,TEXT("KESTREL_LOCAL_DIVE_VOLUME base_terminal_cm=%.1f local_terminal_cm=%.1f global_unchanged=1"),Native->TerminalVelocity,FlightVolume->TerminalVelocity);bVolumeWitness=true;}
}
void UKestrelPractice::EndFlightVolume()
{
    if(auto* Component=ScopedVolumeComponent.Get()){
        if(Component->GetPhysicsVolume()==FlightVolume)Component->SetPhysicsVolume(PriorVolume.Get(),false);
        Component->SetShouldUpdatePhysicsVolume(bPriorVolumeUpdates);
        // Reconcile actual environment after the one movement update;
        // water and authored physics-volume notifications remain native.
        if(bPriorVolumeUpdates)Component->UpdatePhysicsVolume(true);
    }
    ScopedVolumeComponent.Reset();PriorVolume.Reset();
}
void UKestrelPractice::OnGliderBodyHit(UPrimitiveComponent* HitComponent,AActor* OtherActor,UPrimitiveComponent*,FVector,const FHitResult& Hit)
{
    // Observation only. Do not enable hit notifications or change native
    // collision settings. A missing notification never becomes a fabricated hit.
    if(!Walker.IsValid()||HitComponent!=Walker->GetCapsuleComponent()||OtherActor==Walker.Get()||
       !Movement.IsValid()||!Movement->IsFalling()||!bArmed||State.Equipment.Mode==Kestrel::Phase::Folded||
       !Hit.bBlockingHit||Hit.ImpactNormal.ContainsNaN())return;
    if(!bGliderBodyHit)UE_LOG(LogTemp,Display,TEXT("KESTREL_NATIVE_BODY_HIT actor=%s component=%s normal=%s point=%s penetration=%d"),
        *GetNameSafe(OtherActor),*GetNameSafe(Hit.GetComponent()),*Hit.ImpactNormal.ToCompactString(),
        *Hit.ImpactPoint.ToCompactString(),int(Hit.bStartPenetrating));
    bGliderBodyHit=true;GliderBodyHitActor=OtherActor;GliderBodyHitNormal=Hit.ImpactNormal;
}
void UKestrelPractice::OnGliderMovementUpdated(float DeltaSeconds,FVector,FVector OldVelocity)
{
    EndFlightVolume();
    const bool NativeHit=bGliderBodyHit;bGliderBodyHit=false;
    const auto NativeHitActor=GliderBodyHitActor;GliderBodyHitActor.Reset();
    const FVector NativeHitNormal=GliderBodyHitNormal;GliderBodyHitNormal=FVector::ZeroVector;
    // Movement is scheduled after the aerodynamic component. An accepted
    // native sweep/slide can redirect the ground trajectory after forces and
    // yaw have been proposed. Carry the existing yaw relation over a genuine
    // abrupt native velocity discontinuity; keep ordinary player turns under
    // the existing bounded aerodynamic alignment. Never rotate the velocity.
    if(bPilotOverride&&bArmed&&Movement.IsValid()&&Movement->IsFalling()&&State.Equipment.Mode!=Kestrel::Phase::Folded&&State.Equipment.Open>0.){
        const FVector AcceptedVelocity=Movement->Velocity;bool Transported=false;
        if(State.Equipment.Mode==Kestrel::Phase::Loaded&&State.Equipment.Open>=.99){
            const auto Transport=Kestrel::TransportNativeCourse(State.Wing,P(OldVelocity*.01),P(AcceptedVelocity*.01),DeltaSeconds,FlightAge,NativeHit);
            if(Transport.Applied){
                const bool Clear=ClearWing(&Transport.Wing,State.Equipment.Open,0.);
                UE_LOG(LogTemp,Display,TEXT("KESTREL_NATIVE_COURSE_TRANSPORT clear=%d body_hit=%d actor=%s normal=%s old_ms=%s new_ms=%s delta_deg=%.3f prior_error_deg=%.3f carried_error_deg=%.3f"),
                    int(Clear),int(NativeHit),*GetNameSafe(NativeHitActor.Get()),*NativeHitNormal.ToCompactString(),
                    *(OldVelocity*.01).ToCompactString(),*(AcceptedVelocity*.01).ToCompactString(),
                    FMath::RadiansToDegrees(Transport.DeltaYaw),FMath::RadiansToDegrees(Transport.PriorError),FMath::RadiansToDegrees(Transport.ResultError));
                // A transported wing cannot sweep through an obstacle: take
                // the normal clearance-safe fold, not an unchecked visual snap.
                // The native cruise gate treats this as an explicit blocker,
                // never a pass from skipping the failing loaded yaw sample.
                if(!Clear){
                    bCourseTransportBlocked=true;State.Equipment.Mode=Kestrel::Phase::Folded;State.Equipment.Open=0;Fold(0);return;
                }
                State.Wing=Transport.Wing;Transported=true;
            }
        }
        // The same pilot, wing and harness rotate as one physical carrier.
        // Do not reapply aerodynamic force or touch CharacterMovement velocity.
        const auto Pose=Kestrel::Mechanical::Pose(Rig,VisualOpen,VisualLoad);
        if(Pose.Valid)PosePilot(Kestrel::Carrier(State.Wing,Pose.Openness,Pose.Lift));
        if(Transported){
            double ActualHeading=0.;const bool Read=ReadRenderedFlightHeadingDegrees(ActualHeading);
            UE_LOG(LogTemp,Display,TEXT("KESTREL_NATIVE_COURSE_RENDER measured=%d state_yaw=%.3f rendered_yaw=%.3f course_yaw=%.3f carrier_error_deg=%.6f velocity_unchanged=%d"),
                int(Read),FlightHeadingDegrees(),ActualHeading,AcceptedVelocity.Rotation().Yaw,PilotHeadingErrorDegrees(),
                int(Movement->Velocity.Equals(AcceptedVelocity,.001)));
        }
    }
}
void UKestrelPractice::Fold(float Dt)
{
    EndFlightVolume();ReleaseFlightMovement();
    LastLift=0;LastAlphaDegrees=0.;LastStalled=false;State.RecoveryRemaining=0.;StopVarioAudio();Vario.Reset();LastVario={};LastAirVerticalAvailable=false;LastAirVerticalMs=0;LastThermalId=0;LastThermalContributionMs=0;LastThermalRadiusM=0;LastThermalCenterM={};SurfaceControl.Reset();BankResponse.Reset();HoldInput.Reset();VisualLoad.BankInput=0.;
    VisualLoad.FlapRadians*=FMath::Exp(-8.*FMath::Max(0.f,Dt));
    if(bArmed)ShowWing(Dt);
}
void UKestrelPractice::Stop()
{
#if UE_BUILD_DEVELOPMENT
    AirComparisonArm=-1;
#endif

    bArmed=false;LaunchIntent.Cancel();Fold();
    if(Walker.IsValid()){
        Walker->LandedDelegate.RemoveDynamic(this,&UKestrelPractice::OnGliderLanded);
        Walker->OnCharacterMovementUpdated.RemoveDynamic(this,&UKestrelPractice::OnGliderMovementUpdated);
        if(auto* Capsule=Walker->GetCapsuleComponent())Capsule->OnComponentHit.RemoveDynamic(this,&UKestrelPractice::OnGliderBodyHit);
    }
    if(FlightVolume){FlightVolume->Destroy();FlightVolume=nullptr;}bVolumeWitness=false;
    if(Movement.IsValid())Movement->RemoveTickPrerequisiteComponent(this);
    SetComponentTickEnabled(false);
    if(WingMesh){WingMesh->DestroyComponent();WingMesh=nullptr;}
    if(HarnessMesh){HarnessMesh->DestroyComponent();HarnessMesh=nullptr;}
    if(VarioAudio){VarioAudio->DestroyComponent();VarioAudio=nullptr;}VarioWave=nullptr;
    Walker.Reset();Island.Reset();Movement.Reset();
}
void UKestrelPractice::EndPlay(const EEndPlayReason::Type Reason){Stop();Super::EndPlay(Reason);}
double UKestrelPractice::SpinePitchDegrees() const{return WingMesh?WingMesh->GetComponentRotation().Pitch:0.;}
double UKestrelPractice::RearLinkGapCm() const
{
    if(!WingMesh)return 1.e9;
    const auto* Section=WingMesh->GetProcMeshSection(int32(Kestrel::Mechanical::Surface::Timber));if(!Section)return 1.e9;
    double Gap=1.e9;
    for(const auto& Vertex:Section->ProcVertexBuffer)Gap=FMath::Min(Gap,FVector::Distance(LastRearAnchor,Vertex.Position));
    return Gap;
}
void UKestrelPractice::ShowWing(float Dt)
{
    if(!Walker.IsValid()||!bArmed)return;
    // Physics folds immediately if clearance or authority is lost. The visible
    // mechanism returns to its backpack state smoothly without retaining lift.
    if(State.Equipment.Open>0)VisualOpen=State.Equipment.Open;
    else VisualOpen=FMath::Max(0.,VisualOpen-double(FMath::Max(0.f,Dt))/(Rig.FoldSeconds>0?Rig.FoldSeconds:.65));
    const auto Pose=Kestrel::Mechanical::Pose(Rig,VisualOpen,VisualLoad);
    if(!Pose.Valid)return;
    const auto Make=[&](){auto* Mesh=NewObject<UProceduralMeshComponent>(Walker.Get(),NAME_None,RF_Transient);
        Walker->AddInstanceComponent(Mesh);Mesh->SetupAttachment(Walker->GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(true);Mesh->RegisterComponent();return Mesh;};
    const bool NewWing=!WingMesh,NewHarness=!HarnessMesh;
    if(NewWing)WingMesh=Make();
    if(NewHarness)HarnessMesh=Make();
    if(bPilotOverride)PosePilot(Kestrel::Carrier(State.Wing,Pose.Openness,Pose.Lift));
    else{
        // Folded equipment is fitted to the moving torso, not the collision
        // capsule. Both the support rig and sail share exactly the same mount.
        FTransform Mount=FTransform::Identity;FTransform Live;
        if(BodyMount::Delta(*Walker.Get(),TEXT("spine_03"),Live))Mount=Live;
        HarnessMesh->SetRelativeTransform(Mount);
        WingMesh->SetRelativeTransform(FTransform(Mount.GetRotation(),Mount.TransformPosition(FVector(-20,0,60+Pose.Lift)),Mount.GetScale3D()));
    }
    const bool WingMotion=VisualOpen>0.||LastRenderedOpen!=VisualOpen;
    const bool FoldedEndpoint=VisualOpen==0.&&LastRenderedOpen!=0.;
    // Active sail and rig deformation update at the display's useful 60 Hz
    // budget rather than wall-clock 30 Hz. Carrier transforms remain per tick.
    // Do not redraw a completely folded static sail or burst after a hitch.
    if(WingCadence.Due(Dt,60.,WingMotion,NewWing||FoldedEndpoint)){
        Draw(*WingMesh,Kestrel::Mechanical::Wing(Pose),FinishMaterial,CanvasMaterial,NewWing,VisualWetness);LastRenderedOpen=VisualOpen;
        LastRearAnchor=V(Kestrel::Mechanical::RearAnchor(Pose));LastFlapDegrees=Pose.FlapRadians*180./Kestrel::Pi;
    }
    // The body-contact guides can move while the sail is folded. Use the
    // same bounded active cadence for walking, crouching and flight, and a
    // lower idle refresh for breathing. This only changes presentation.
    const bool BodyMoving=WingMotion||(Movement.IsValid()&&Movement->Velocity.SizeSquared()>400.)||Walker->bIsCrouched;
    if(HarnessCadence.Due(Dt,BodyMoving?60.:30.,true,NewHarness||(LastHarnessOpen!=0&&VisualOpen==0))){
        Draw(*HarnessMesh,Kestrel::Mechanical::Harness(Pose,FitWebbing(*Walker.Get(),HarnessMesh->GetRelativeTransform())),FinishMaterial,CanvasMaterial,NewHarness,VisualWetness);LastHarnessOpen=VisualOpen;
    }
}
// ACharacter::Landed broadcasts while still falling; movement owns the actual
// collision and supplies its pre-contact velocity and hit normal.
void UKestrelPractice::OnGliderLanded(const FHitResult& Hit)
{
    if(!bArmed||State.Equipment.Mode==Kestrel::Phase::Folded||!Movement.IsValid())return;
    const FVector Ground=Hit.GetComponent()?Hit.GetComponent()->GetComponentVelocity():FVector::ZeroVector;
    LandingContact=Kestrel::LandingResponse(P(Movement->Velocity*.01),P(Ground*.01),P(Hit.ImpactNormal));const auto& Contact=LandingContact;
    UE_LOG(LogTemp,Display,TEXT("LIVING_AIR_ENERGY estimated_aero_work wind_j=%.3f relative_j=%.3f net_j=%.3f accepted_s=%.3f residual_j=%.6f"),FlightWork.WindJ,FlightWork.RelativeJ,FlightWork.NetJ,FlightWork.AcceptedSeconds,FlightWork.NetJ-FlightWork.WindJ-FlightWork.RelativeJ);
    if(Contact.Valid)UE_LOG(LogTemp,Display,TEXT("LIVING_AIR_LANDING vertical_ms=%.3f normal_impact_ms=%.3f tangent_ms=%.3f slope_deg=%.2f gentle=%d flare=%d contact_airspeed_ms=%.3f"),Movement->Velocity.Z*.01,Contact.NormalImpactMs,Contact.TangentialMs,Contact.SlopeDeg,int(Contact.Gentle),int(SurfaceControl.Flaring),(Movement->Velocity*.01-PreviousWind).Size());
}
#if UE_BUILD_DEVELOPMENT
bool UKestrelPractice::ProbeThinObstaclePlacement(FVector& Point,FQuat& Rotation) const
{
    if(!Walker.IsValid()||!Movement.IsValid()||!bArmed||State.Equipment.Mode!=Kestrel::Phase::Loaded)return false;
    const auto Shape=Kestrel::Mechanical::Pose(Rig,State.Equipment.Open,VisualLoad);
    const auto Hull=Kestrel::Mechanical::PanelHull(Shape);
    const auto Carrier=Kestrel::Carrier(State.Wing,State.Equipment.Open,Shape.Lift);
    if(!Hull.Valid||!Carrier.Valid)return false;
    const auto Q=FRotator(FMath::RadiansToDegrees(Carrier.Visual.Pitch),FMath::RadiansToDegrees(Carrier.Visual.Yaw),FMath::RadiansToDegrees(Carrier.Visual.Bank)).Quaternion();
    const auto Root=Walker->GetActorLocation()+V(Carrier.Root);
    const auto Axis=Movement->Velocity.GetSafeNormal2D();if(Axis.IsNearlyZero())return false;
    const auto& Panel=Hull.Panels[3];const auto Half=V(Panel.Half());
    const double Support=FMath::Abs(FVector::DotProduct(Axis,Q.GetAxisX()))*Half.X+FMath::Abs(FVector::DotProduct(Axis,Q.GetAxisY()))*Half.Y+FMath::Abs(FVector::DotProduct(Axis,Q.GetAxisZ()))*Half.Z;
    // Place the two-cm obstacle outside the actual panel, ahead in the
    // measured flight direction, not a guessed rendered-mesh coordinate.
    Point=Root+Q.RotateVector(V(Panel.Center()))+Axis*(Support+55.);
    Rotation=Axis.Rotation().Quaternion();return true;
}
bool UKestrelPractice::ProbeAirComparison(int32 Arm,double WeatherEpoch)
{
    FString Mode,UserDir;const auto* Args=FCommandLine::Get();
    if(!Ready()||!FApp::IsUnattended()||!FParse::Param(Args,TEXT("GenesisPackageSmoke"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||
       !FParse::Value(Args,TEXT("GenesisKestrelProbe="),Mode)||!FParse::Value(Args,TEXT("UserDir="),UserDir)||
       !FPaths::GetCleanFilename(UserDir).StartsWith(TEXT("WayfinderTest-Kestrel-"))||Arm<0||Arm>7||!FMath::IsFinite(WeatherEpoch))return false;
    if(!Kestrel::PrivateAirArm(TCHAR_TO_UTF8(*Mode),Arm))return false;
    AirComparisonArm=Arm;AirComparisonEpoch=WeatherEpoch;AirComparisonStart=GetWorld()->GetTimeSeconds();return true;
}
#endif
void UKestrelPractice::TickComponent(float Dt,ELevelTick Tick,FActorComponentTickFunction* Function)
{
    Super::TickComponent(Dt,Tick,Function);
    if(!Ready()){LaunchIntent.Cancel();if(bArmed){State.Equipment.Mode=Kestrel::Phase::Folded;State.Equipment.Open=0;Fold(Dt);}return;}
    auto* PC=Cast<AHorizonController>(Walker->GetController());
    const auto Budget=Kestrel::FlightBudget(Dt);
    if(Budget.Paused)return;
    if(!Budget.Valid){UE_LOG(LogTemp,Display,TEXT("KESTREL_FOLD invalid time discontinuity dt=%.3f"),Dt);LaunchIntent.Cancel();State.Equipment.Mode=Kestrel::Phase::Folded;State.Equipment.Open=0;Fold(0);return;}
    if(Dt>.125f&&State.Equipment.Mode!=Kestrel::Phase::Folded)UE_LOG(LogTemp,Display,TEXT("LIVING_AIR_HITCH native_dt=%.3f accepted=%.3f impulse_scale=%.3f"),Dt,Budget.SimulationSeconds,Budget.ForceScale);
    Dt=float(Budget.SimulationSeconds);
    FVector GroundNormal=FVector::UpVector;const auto Sample=Island->SampleContact(Walker->GetActorLocation(),&GroundNormal);
    const bool Air=Movement->IsFalling();
    if(LaunchIntent.Armed()&&State.Equipment.Mode==Kestrel::Phase::Folded){
        if(Air){const auto Speed=Movement->Velocity;const double Heading=Speed.Size2D()>100.?Speed.Rotation().Yaw:Walker->GetActorRotation().Yaw;State.Wing={Kestrel::Wrap(FMath::DegreesToRadians(Heading)),0,0};}
        const bool WasWaiting=LaunchIntent.WaitingForClearance();
        const bool Allowed=Sample.bValid&&!PC->GrappleInHand();
        const bool Clear=!Air||ClearWing();
        if(LaunchIntent.Advance(Dt,Air,Allowed,Clear)){
            UE_LOG(LogTemp,Display,TEXT("KESTREL_LAUNCH clear waited=%d speed_cm_s=%.1f dt=%.3f"),int(WasWaiting),Movement->Velocity.Size2D(),Dt);
            ToggleWing();
        }else if(!WasWaiting&&LaunchIntent.WaitingForClearance()){
            UE_LOG(LogTemp,Display,TEXT("KESTREL_LAUNCH awaiting clearance speed_cm_s=%.1f dt=%.3f"),Movement->Velocity.Size2D(),Dt);
        }else if(!LaunchIntent.Armed()){
            UE_LOG(LogTemp,Display,TEXT("KESTREL_LAUNCH cancelled air=%d allowed=%d clear=%d waited=%d dt=%.3f"),int(Air),int(Allowed),int(Clear),int(WasWaiting),Dt);
        }
    }
    const bool Active=State.Equipment.Mode!=Kestrel::Phase::Folded;
    const Kestrel::Access Facts{true,true,Air,!Active||ClearWing(nullptr,State.Equipment.Open),true,PC->GrappleInHand()};
    if(!Sample.bValid||!Air||!Facts.Clear||Facts.LineActive){
        if(Active)UE_LOG(LogTemp,Display,TEXT("KESTREL_FOLD environment=%d airborne=%d clearance=%d line=%d"),int(Sample.bValid),int(Air),int(Facts.Clear),int(Facts.LineActive));
        State.Equipment.Mode=Kestrel::Phase::Folded;State.Equipment.Open=0;Fold(Dt);return;
    }
    if(!Active){Fold(Dt);return;}
    const FVector V=Movement->Velocity;
    const auto Key=[&](FKey K){return PC->IsInputKeyDown(PC->BoundKey(K))?1.:0.;};
    const double Half=Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    LastHeightM=(Walker->GetActorLocation().Z-Half-Sample.FloorZ)*.01;
    GroundNormal=Island->GetActorTransform().TransformVectorNoScale(GroundNormal);
    const double FloorRate=GroundNormal.Z>.3?-(GroundNormal.X*V.X+GroundNormal.Y*V.Y)/GroundNormal.Z:0.;
    LastClosingMs=(V.Z-FloorRate)*.01;
    // Sample the wing above the pilot on the same authoritative weather clock.
    // Relative velocity, flare, forces and fabric all consume this one sample.
    auto AirFacts=Sample;
#if UE_BUILD_DEVELOPMENT
    // Only the isolated controlled native comparison can freeze the same
    // weather phase and suppress heating. Ordinary players cannot enter it.
    if(AirComparisonArm>=0){
        AirFacts.ServerSeconds=AirComparisonEpoch+GetWorld()->GetTimeSeconds()-AirComparisonStart;
        AirFacts.Wind=Island->WindAt(AirFacts.ServerSeconds)*((AirComparisonArm==2||AirComparisonArm==3)?-1.:1.);
        AirFacts.Gust=Island->GustAt(Walker->GetActorLocation(),AirFacts.ServerSeconds);
        AirFacts.Climate.Elevation=(AirComparisonArm==5||AirComparisonArm==6)?90.f:-10.f;
        if(AirComparisonArm==7){AirFacts.Wind=FVector2D::ZeroVector;AirFacts.Gust=0.;}
        if(AirComparisonArm>=4){AirFacts.Climate.CloudCover=-1.f;AirFacts.Rain=0.;AirFacts.Wetness=0.;}
    }
#endif
    const auto Atmos=Island->SampleAtmosphere(Walker->GetActorLocation()+FVector(0,0,190.),AirFacts);
    FVector Wind=Atmos.Valid?FVector(Atmos.Wind.x,Atmos.Wind.y,Atmos.Wind.z):FVector(AirFacts.Wind.X,AirFacts.Wind.Y,0.);
#if UE_BUILD_DEVELOPMENT
    if(AirComparisonArm==0||AirComparisonArm==2)Wind.Z=0.;
#endif
    const double Density=Atmos.Valid?Atmos.Density:1.2;
    const double Speed=(V*.01-Wind).Size();
    LastVario=Vario.Step(Budget.SimulationSeconds/Budget.ForceScale,V.Z*.01,Speed);
    LastAirVerticalAvailable=Atmos.Valid&&Atmos.TerrainAvailable;LastAirVerticalMs=Wind.Z;LastThermalId=Atmos.PrimaryThermalId;LastThermalContributionMs=Atmos.PrimaryThermalContributionMs;LastThermalCenterM=Atmos.PrimaryThermalCenterM;LastThermalRadiusM=Atmos.PrimaryThermalRadiusM;
    const auto* Pref=PC->GetLocalPlayer()?PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>():nullptr;
    UpdateVarioAudio(Budget.SimulationSeconds/Budget.ForceScale,Pref?Pref->GliderVarioAudio:0);
    const auto View=PC->GetControlRotation().GetNormalized();
    const auto Input=Kestrel::FlightControls(Pref&&Pref->GliderMouseSteering,Key(EKeys::S)-Key(EKeys::W),Key(EKeys::D)-Key(EKeys::A),FMath::DegreesToRadians(View.Pitch),FMath::DegreesToRadians(View.Yaw),State.Wing.Yaw);
    const bool Folding=State.Equipment.Mode==Kestrel::Phase::Folding;
    const int Strength=Pref?Pref->GliderSmoothing:65;
    const auto Hold=HoldInput.Resolve(Pref&&Pref->GliderMouseSteering,Pref&&Pref->GliderAutoCenter,Folding,{SurfaceControl.PitchInputForHold(Input.Pitch),Input.Bank});
    const double Bank=BankResponse.Step(Folding?0.:Input.Bank,Dt,Strength,Hold.Bank,State.Wing.Bank);
    const double Trim=SurfaceControl.Step(Folding?0.:Input.Pitch,LastHeightM,Speed,LastClosingMs,Dt,State.Equipment.Mode==Kestrel::Phase::Loaded,&Rig,Density,Bank,Strength,Hold.Pitch,true,Pref&&Pref->GliderMouseSteering);
#if UE_BUILD_DEVELOPMENT
    FString ProbeMode;
    if(Frame%10==0&&SurfaceControl.LandingArmed&&FParse::Value(FCommandLine::Get(),TEXT("GenesisKestrelProbe="),ProbeMode))
        UE_LOG(LogTemp,Display,TEXT("LIVING_FLARE_CONTROL armed=%d recovery=%d remaining=%.3f closure_ms=%.3f height_m=%.3f airspeed_ms=%.3f trim=%.3f flap_deg=%.2f"),int(SurfaceControl.LandingArmed),int(SurfaceControl.RecoveryActive),SurfaceControl.RecoveryRemaining,LastClosingMs,LastHeightM,Speed,Trim,SurfaceControl.Deflection()*180./Kestrel::Pi);
#endif
    VisualLoad.FlapRadians=SurfaceControl.Deflection();
    VisualLoad.BankInput=Bank;
    Kestrel::FrameInput F{State.Equipment.World,State.Equipment.RigId,State.Equipment.RigRevision,++Frame,Atmos.Valid?Atmos.Id.WeatherRevision:1,
        State.NextSeconds,Dt,{V.X,V.Y,V.Z},{Wind.X,Wind.Y,Wind.Z},Density,Facts,
        {Trim,Bank,1,SurfaceControl.ExtraDrag(true),Kestrel::LaunchYawFollow(FlightAge),Hold.Pitch,true,false,0.,SurfaceControl.Flaring||(SurfaceControl.LandingArmed&&SurfaceControl.Spent),true,SurfaceControl.FlareRemaining<=0.,LastClosingMs}};
    FlightAge+=Dt;
    const auto Proposal=Kestrel::ProposeMovement(Rig,State,F);
    const bool bPoseClear=Proposal.Valid&&ClearWing(&Proposal.Next.Wing,Proposal.Next.Equipment.Open,Budget.SimulationSeconds/Budget.ForceScale);
    if(!Proposal.Valid||!bPoseClear){
        UE_LOG(LogTemp,Display,TEXT("KESTREL_FOLD proposal=%d pose_clear=%d"),int(Proposal.Valid),int(bPoseClear));
        State.Equipment.Mode=Kestrel::Phase::Folded;State.Equipment.Open=0;Fold(Dt);return;
    }
    State=Proposal.Next;LastLift=Proposal.Forces.LiftN;LastSpeed=Proposal.Forces.SpeedMs;LastAlphaDegrees=Proposal.Forces.AlphaRad*180./Kestrel::Pi;LastDensity=Density;LastStalled=Proposal.Forces.Stalled;
    // Commit the terminal fold atomically: do not reacquire flight orientation
    // or add a stale aerodynamic force on the first fully folded native frame.
    if(State.Equipment.Mode==Kestrel::Phase::Folded){Fold(Dt);return;}
    const double Gust=FMath::Clamp(FMath::Abs(Proposal.Forces.PressurePa-LastPressure)/120.+(Wind-PreviousWind).Size()*.12+FMath::Clamp(Atmos.Valid?Atmos.TurbulenceMs:0.,0.,1.),0.,2.);
    const double Blend=1.-FMath::Exp(-5.*Dt);
    VisualLoad.PressurePa=FMath::Lerp(VisualLoad.PressurePa,Proposal.Forces.PressurePa,Blend);
    VisualLoad.LoadFactor=FMath::Lerp(VisualLoad.LoadFactor,Proposal.Forces.LoadFactor,Blend);
    VisualWetness=FMath::Lerp(VisualWetness,FMath::Clamp(double(Sample.Wetness)*.5+double(Sample.Rain)*.5,0.,1.),Blend);
    VisualLoad.Gust=FMath::Lerp(VisualLoad.Gust,Gust,Blend);VisualLoad.Seconds+=Dt;
    LastPressure=Proposal.Forces.PressurePa;PreviousWind=Wind;
    if(!bAirOverride){
        PriorAirControl=Movement->AirControl;PriorFallingFriction=Movement->FallingLateralFriction;
        PriorFallingBrake=Movement->BrakingDecelerationFalling;PriorBrakingFactor=Movement->BrakingFrictionFactor;PriorSimulationIterations=Movement->MaxSimulationIterations;
        UE_LOG(LogTemp,Display,TEXT("KESTREL_COAST ordinary air=%.3f friction=%.3f braking=%.3f factor=%.3f"),PriorAirControl,PriorFallingFriction,PriorFallingBrake,PriorBrakingFactor);
        // PhysFalling normally brakes zero input and speeds over MaxWalkSpeed.
        // The wing already computes aerodynamic drag: never brake it twice.
        Movement->AirControl=0;Movement->FallingLateralFriction=0;
        Movement->BrakingDecelerationFalling=0;Movement->BrakingFrictionFactor=0;
        Movement->MaxSimulationIterations=FMath::Max(PriorSimulationIterations,12);
        bAirOverride=true;
    }
    if(!AcquirePilotOrientation()){
        State.Equipment.Mode=Kestrel::Phase::Folded;State.Equipment.Open=0;Fold(Dt);return;
    }
    bGliderBodyHit=false;GliderBodyHitActor.Reset();GliderBodyHitNormal=FVector::ZeroVector;
    BeginFlightVolume();
    const auto A=Proposal.AccelerationCmS2;
    Movement->AddForce(FVector(A.x,A.y,A.z)*(Movement->Mass*Budget.ForceScale));
    // Estimated work over the accepted single aerodynamic impulse, not a
    // duplicate movement integrator or a claim of total collision energy.
    const auto Work=Atmosphere::AirPower(Proposal.Forces.Total,P(V*.01),P(Wind));
    FlightWork.Add(Work,Budget.SimulationSeconds);
    ShowWing(Dt);
    if(Frame%10==0&&Atmos.PrimaryThermalId)UE_LOG(LogTemp,Display,TEXT("LIVING_THERMAL id=%llu center_m=(%.3f,%.3f,%.3f) radius_m=%.2f age_s=%.2f contribution_ms=%.3f"),static_cast<unsigned long long>(Atmos.PrimaryThermalId),Atmos.PrimaryThermalCenterM.x,Atmos.PrimaryThermalCenterM.y,Atmos.PrimaryThermalCenterM.z,Atmos.PrimaryThermalRadiusM,Atmos.PrimaryThermalAgeS,Atmos.PrimaryThermalContributionMs);
    if(Frame%10==0)UE_LOG(LogTemp,Display,TEXT("LIVING_AIR frame=%llu valid=%d terrain=%d canopy=%d time=%.3f wind=(%.3f,%.3f,%.3f) ridge=%.3f thermal=%.3f wake=%.3f exposure=%.3f density=%.3f air_work_w=%.3f channel=%.3f model=%u identity=(%llu,%llu,%llu,%llu) wind_work_w=%.3f relative_work_w=%.3f"),Frame,int(Atmos.Valid),int(Atmos.TerrainAvailable),int(Atmos.CanopyAvailable),Atmos.Seconds,Wind.X,Wind.Y,Wind.Z,Atmos.RidgeMs,Atmos.ThermalMs,Atmos.WakeMs,Atmos.Exposure,Density,Work.NetW,Atmos.ChannelFactor,Atmos.ModelVersion,
        static_cast<unsigned long long>(Atmos.Id.World),static_cast<unsigned long long>(Atmos.Id.TerrainRevision),static_cast<unsigned long long>(Atmos.Id.WeatherRevision),static_cast<unsigned long long>(Atmos.Id.CanopyRevision),Work.WindW,Work.RelativeW);
    if(Frame%10==0)UE_LOG(LogTemp,Display,TEXT("KESTREL_PRACTICE step=%llu open=%.3f speed=%.3f lift=%.3f ground=(%.2f,%.2f,%.2f) trim=%.1f spine=%.1f flap=%.1f bank=%.1f alpha=%.1f stall=%d flare=%d recovery_s=%.2f pilot_pitch=%.3f pilot_bank=%.3f command_trim=%.3f command_bank=%.3f hold_pitch=%d hold_bank=%d altitude_m=%.3f"),Frame,State.Equipment.Open,Proposal.Forces.SpeedMs,Proposal.Forces.LiftN,V.X*.01,V.Y*.01,V.Z*.01,WingPitchDegrees(),SpinePitchDegrees(),FlapDegrees(),WingBankDegrees(),Proposal.Forces.AlphaRad*180./Kestrel::Pi,int(Proposal.Forces.Stalled),int(SurfaceControl.Flaring),State.RecoveryRemaining,Input.Pitch,Input.Bank,Trim,Bank,int(Hold.Pitch),int(Hold.Bank),Walker->GetActorLocation().Z*.01);
}
