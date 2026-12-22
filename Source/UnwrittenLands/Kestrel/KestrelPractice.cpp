#include "KestrelPractice.h"
#include "../Horizon.h"
#include "../UI/WayfinderHUD.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "ProceduralMeshComponent.h"

UKestrelPractice::UKestrelPractice()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.TickGroup=TG_PrePhysics;
    SetIsReplicatedByDefault(false);
}
bool UKestrelPractice::Ready() const
{
    const ACharacter* C=Walker.Get();const auto* PC=C?Cast<AHorizonController>(C->GetController()):nullptr;
    return bArmed&&IsInGameThread()&&C&&PC&&PC->IsLocalController()&&C->HasAuthority()&&
        GetWorld()&&GetWorld()->GetNetMode()==NM_Standalone&&Island.IsValid()&&Island->Ready&&
        PC->GetViewTarget()==C&&!PC->IsPaused()&&!PC->IsMoveInputIgnored()&&Movement.IsValid();
}
bool UKestrelPractice::Start(AIsland* Land)
{
    auto* C=Cast<ACharacter>(GetOwner());auto* PC=C?Cast<AHorizonController>(C->GetController()):nullptr;
    if(!C||!PC||!PC->IsLocalController()||!C->HasAuthority()||!Land||!Land->Ready||Land->GetWorld()!=GetWorld()||
       GetWorld()->GetNetMode()!=NM_Standalone||PC->GrappleInHand()||!C->GetCharacterMovement())return false;
    Stop();
    Island=Land;Walker=C;Movement=C->GetCharacterMovement();Rig=Kestrel::Derive(Kestrel::Example(Kestrel::Archetype::Sparrow)).R;
    State={};State.Equipment=Kestrel::Equipped(static_cast<uint64>(Land->GetUniqueID()),static_cast<uint64>(C->GetUniqueID()),1);
    if(!Kestrel::ValidSession(State.Equipment))return false;
    bArmed=true;Sequence=0;Frame=0;PriorAirControl=Movement->AirControl;
    Movement->AddTickPrerequisiteComponent(this);
    SetComponentTickEnabled(true);
    if(GEngine)GEngine->AddOnScreenDebugMessage(-1,6.f,FColor(226,193,130),TEXT("Glider practice armed. Jump from high ground, F11 deploys/folds. W/S pitch, A/D bank."));
    UE_LOG(LogTemp,Display,TEXT("KESTREL_PRACTICE armed"));
    return true;
}
bool UKestrelPractice::ClearWing() const
{
    if(!Walker.IsValid()||!GetWorld())return false;
    const auto* C=Walker.Get();
    const FRotator Yaw(0,C->GetActorRotation().Yaw,0);
    const FVector Center=C->GetActorLocation()+FVector(0,0,160);
    FCollisionQueryParams Q(SCENE_QUERY_STAT(KestrelPracticeWing),false,C);
    const FCollisionShape Bounds=FCollisionShape::MakeBox(FVector(Rig.AreaM2/Rig.SpanM*60.,Rig.SpanM*50.,30.));
    return !GetWorld()->OverlapBlockingTestByChannel(Center,Yaw.Quaternion(),ECC_Visibility,Bounds,Q);
}
bool UKestrelPractice::ToggleWing()
{
    if(!Ready())return false;
    const auto* PC=Cast<AHorizonController>(Walker->GetController());
    const bool Open=State.Equipment.Mode==Kestrel::Phase::Opening||State.Equipment.Mode==Kestrel::Phase::Loaded;
    const Kestrel::Access Facts{true,true,Movement->IsFalling(),Open||ClearWing(),true,PC->GrappleInHand()};
    const auto Result=Kestrel::Apply(State.Equipment,{State.Equipment.World,State.Equipment.RigId,State.Equipment.RigRevision,++Sequence,
        Open?Kestrel::Command::Fold:Kestrel::Command::Deploy},Facts);
    if(GEngine)GEngine->AddOnScreenDebugMessage(-1,2.f,FColor(226,193,130),Result==Kestrel::IntentResult::Applied?
        (Open?TEXT("Folding glider"):TEXT("Deploying glider")):TEXT("Wing blocked. Jump into clear air first."));
    UE_LOG(LogTemp,Display,TEXT("KESTREL_PRACTICE intent result=%d"),int32(Result));
    return true;
}
void UKestrelPractice::Fold()
{
    if(Movement.IsValid()&&bAirOverride)Movement->AirControl=PriorAirControl;
    bAirOverride=false;
    if(WingMesh)WingMesh->SetVisibility(false);
}
void UKestrelPractice::Stop()
{
    Fold();
    if(Movement.IsValid())Movement->RemoveTickPrerequisiteComponent(this);
    bArmed=false;SetComponentTickEnabled(false);
    if(WingMesh){WingMesh->DestroyComponent();WingMesh=nullptr;}
    Walker.Reset();Island.Reset();Movement.Reset();
}
void UKestrelPractice::EndPlay(const EEndPlayReason::Type Reason){Stop();Super::EndPlay(Reason);}
void UKestrelPractice::ShowWing()
{
    if(!Walker.IsValid()||State.Equipment.Open<=0){if(WingMesh)WingMesh->SetVisibility(false);return;}
    if(!WingMesh){
        WingMesh=NewObject<UProceduralMeshComponent>(Walker.Get(),NAME_None,RF_Transient);
        Walker->AddInstanceComponent(WingMesh);WingMesh->SetupAttachment(Walker->GetRootComponent());
        WingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);WingMesh->SetCastShadow(false);WingMesh->RegisterComponent();
        TArray<FVector> V{{0,0,0},{-150,-360,0},{-30,-360,0},{-90,0,30},{-30,360,0},{-150,360,0}};
        TArray<int32> T{0,1,2,0,2,3,0,3,4,0,4,5,2,1,0,3,2,0,4,3,0,5,4,0};
        TArray<FVector> N;N.Init(FVector::UpVector,V.Num());TArray<FVector2D> UV;UV.Init(FVector2D::ZeroVector,V.Num());
        TArray<FLinearColor> Colors;Colors.Init(FLinearColor(.66f,.45f,.20f,1.f),V.Num());
        TArray<FProcMeshTangent> Tangents;Tangents.Init(FProcMeshTangent(1,0,0),V.Num());
        WingMesh->CreateMeshSection_LinearColor(0,V,T,N,UV,Colors,Tangents,false);
    }
    WingMesh->SetRelativeLocation(FVector(0,0,160));
    const double O=Kestrel::Smooth01(State.Equipment.Open);
    WingMesh->SetRelativeScale3D(FVector(O,.06+.94*O,1));
    WingMesh->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(State.Wing.Pitch),0,FMath::RadiansToDegrees(State.Wing.Bank)));
    WingMesh->SetVisibility(true);
}
void UKestrelPractice::TickComponent(float Dt,ELevelTick Tick,FActorComponentTickFunction* Function)
{
    Super::TickComponent(Dt,Tick,Function);
    if(!Ready()){if(bArmed){State.Equipment.Mode=Kestrel::Phase::Folded;State.Equipment.Open=0;Fold();}return;}
    auto* PC=Cast<AHorizonController>(Walker->GetController());
    if(Dt<=0||Dt>.25f){State.Equipment.Mode=Kestrel::Phase::Folded;State.Equipment.Open=0;Fold();return;}
    const auto Sample=Island->SampleEnvironment(Walker->GetActorLocation());
    const bool Air=Movement->IsFalling();const bool Active=State.Equipment.Mode!=Kestrel::Phase::Folded;
    const Kestrel::Access Facts{true,true,Air,!Active||ClearWing(),true,PC->GrappleInHand()};
    if(!Sample.bValid||!Air||!Facts.Clear||Facts.LineActive){State.Equipment.Mode=Kestrel::Phase::Folded;State.Equipment.Open=0;Fold();return;}
    if(!Active){Fold();return;}
    const FVector V=Movement->Velocity;
    const auto Key=[&](FKey K){return PC->IsInputKeyDown(PC->BoundKey(K))?1.:0.;};
    Kestrel::FrameInput F{State.Equipment.World,State.Equipment.RigId,State.Equipment.RigRevision,++Frame,1,
        State.NextSeconds,Dt,{V.X,V.Y,V.Z},{Sample.Wind.X,Sample.Wind.Y,0.},1.2,Facts,
        {Key(EKeys::S)-Key(EKeys::W),Key(EKeys::D)-Key(EKeys::A),1}};
    const auto Proposal=Kestrel::ProposeMovement(Rig,State,F);
    if(!Proposal.Valid){State.Equipment.Mode=Kestrel::Phase::Folded;State.Equipment.Open=0;Fold();return;}
    State=Proposal.Next;
    if(!bAirOverride){PriorAirControl=Movement->AirControl;Movement->AirControl=0;bAirOverride=true;}
    const auto A=Proposal.AccelerationCmS2;
    Movement->AddForce(FVector(A.x,A.y,A.z)*Movement->Mass);
    ShowWing();
    if(Frame%30==0)UE_LOG(LogTemp,Display,TEXT("KESTREL_PRACTICE step=%llu open=%.3f speed=%.3f lift=%.3f"),Frame,State.Equipment.Open,Proposal.Forces.SpeedMs,Proposal.Forces.LiftN);
}
