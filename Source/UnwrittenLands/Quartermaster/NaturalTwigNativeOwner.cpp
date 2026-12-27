#include "NaturalTwigNativeOwner.h"

#include "../Camera/GazeInteraction.h"
#include "../Equipment/FieldAccess.h"
#include "../Horizon.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace Quartermaster {
namespace {
constexpr double ReachCm=185.;
struct FBusyGuard {
    explicit FBusyGuard(bool& In):Value(In){Value=true;}
    ~FBusyGuard(){Value=false;}
    bool& Value;
};
bool ValidPose(const FTransform& Pose)
{
    const FVector Scale=Pose.GetScale3D();
    return !Pose.ContainsNaN()&&Pose.GetRotation().IsNormalized()&&
        Scale.X>0.&&Scale.X<=100.&&FMath::IsNearlyEqual(Scale.X,Scale.Y,1.e-8)&&FMath::IsNearlyEqual(Scale.X,Scale.Z,1.e-8);
}
bool ExactComponentHit(UWorld& World,ACharacter& Pawn,const FVector& Start,const FVector& End,FHitResult& Hit)
{
    if(Start.ContainsNaN()||End.ContainsNaN()||Start.Equals(End,1.e-6))return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(NaturalTwigOwnerVisibility),true,&Pawn);
    return World.LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params)&&Hit.bBlockingHit;
}
}

FNaturalTwigNativeOwner::~FNaturalTwigNativeOwner()
{
    // Real owner must Close before destruction, on the game thread.
    // In an actor teardown weak component references may already be invalid.
    if(IsInGameThread())Close();
    else ensureMsgf(Entries.IsEmpty(),TEXT("Natural twig owner destroyed away from game-thread teardown"));
}

bool FNaturalTwigNativeOwner::Ready()const
{
    const auto* A=Host.Get();
    return IsInGameThread()&&IsValid(A)&&A->HasAuthority()&&A->GetWorld()&&A->GetWorld()->IsGameWorld()&&
        A->GetWorld()->GetNetMode()==NM_Standalone&&ValidNaturalSourceRegistry(Registry);
}

bool FNaturalTwigNativeOwner::Open(AActor& A,const NaturalSourceRegistry& R,bool Authorized)
{
    if(Busy||!IsInGameThread()||!Authorized||Host.IsValid()||!Entries.IsEmpty()||!IsValid(&A)||!A.HasAuthority()||
        !A.GetWorld()||!A.GetWorld()->IsGameWorld()||A.GetWorld()->GetNetMode()!=NM_Standalone||!ValidNaturalSourceRegistry(R))return false;
    Host=&A;Registry=R;return true;
}

void FNaturalTwigNativeOwner::Destroy(FEntry& E)
{
    if(auto* C=E.Component.Get()){
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(auto* A=C->GetOwner())A->RemoveInstanceComponent(C);
        C->DestroyComponent();
    }
    E.Component.Reset();
}

bool FNaturalTwigNativeOwner::Close()
{
    if(Busy||!IsInGameThread())return false;
    FBusyGuard Guard(Busy);
    for(auto& E:Entries)Destroy(E);
    Entries.Reset();Host.Reset();Registry=NaturalSourceRegistry{};
    // Binding IDs are never recycled within the same owner object's lifetime.
    return true;
}

bool FNaturalTwigNativeOwner::Live(const FEntry& E)const
{
    const auto* C=E.Component.Get();
    const UStaticMesh* Mesh=C?C->GetStaticMesh().Get():nullptr;
    return Ready()&&E.Binding&&IsValid(C)&&IsValid(Mesh)&&C->GetOwner()==Host.Get()&&
        C->GetWorld()==Host->GetWorld()&&C->IsRegistered()&&Mesh==E.Source.Mesh&&
        Mesh->GetPathName()==E.Source.QualifiedMeshPath&&C->GetComponentTransform().Equals(E.Source.Pose,.001)&&
        C->GetCollisionEnabled()==ECollisionEnabled::QueryOnly&&C->GetCollisionObjectType()==ECC_WorldDynamic&&
        C->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block&&C->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Ignore&&
        !C->GetGenerateOverlapEvents()&&C->IsVisible();
}

ENaturalTwigRegister FNaturalTwigNativeOwner::Register(const FNaturalTwigNativeSource& S,const MoistureState& M,
    const TwigMaterialExpectation& Expected,const WorldGatherInventory& Current)
{
    using T=ENaturalTwigRegister;
    if(Busy||!Ready()||!S.SourceOwnerApproved||!S.AssetPoseContactApproved)return T::Denied;
    if(Current.World!=Registry.Context.DomainWorld||!S.Place||!IsValid(S.Mesh)||S.QualifiedMeshPath.IsEmpty()||
        S.Mesh->GetPathName()!=S.QualifiedMeshPath||!S.Mesh->GetBodySetup()||!ValidPose(S.Pose))return T::Invalid;
    const auto Facts=ReadNaturalTwigMaterial(Registry,S.Material,S.Geometry,M,Expected,true);
    if(Facts.Status!=TwigMaterialStatus::Ready||NaturalGrantContains(Registry.Grant,S.Place)||S.Place==Registry.Grant.Reservation)return T::Invalid;
    const auto D=ReadWorldGatherSource(Current,Facts.SourceId);
    if(D==WorldGatherSourceDisposition::Retired)return T::Retired;
    if(D!=WorldGatherSourceDisposition::NotRetired)return T::Invalid;
    for(const auto& E:Entries)if(E.Source.Geometry.Key==Facts.Key){
        return Live(E)&&E.Source.Material==S.Material&&E.Source.Geometry==S.Geometry&&E.Source.Mesh==S.Mesh&&
            E.Source.QualifiedMeshPath==S.QualifiedMeshPath&&E.Source.Pose.Equals(S.Pose,.001)&&E.Source.Place==S.Place&&
            E.Source.FallenOakApproved==S.FallenOakApproved&&E.Source.WetHabitatVerified==S.WetHabitatVerified?
            T::AlreadyRegistered:T::Invalid;
    }
    if(Entries.Num()>=int32(Registry.Count)||LastBinding==MAX_uint64)return T::Invalid;
    FBusyGuard Guard(Busy);
    auto* A=Host.Get();auto* C=NewObject<UStaticMeshComponent>(A,NAME_None,RF_Transient);
    if(!IsValid(C))return T::Invalid;
    A->AddInstanceComponent(C);
    C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(S.Mesh);
    C->SetWorldTransform(S.Pose);C->SetCanEverAffectNavigation(false);C->SetGenerateOverlapEvents(false);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);
    C->SetCollisionObjectType(ECC_WorldDynamic);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    C->RegisterComponent();
    C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    FEntry E{S,TWeakObjectPtr<UStaticMeshComponent>(C),++LastBinding};
    if(!Live(E)){Destroy(E);return T::Invalid;}
    Entries.Add(MoveTemp(E));return T::Registered;
}

bool FNaturalTwigNativeOwner::Unregister(const NaturalSourceKey& Key)
{
    if(Busy||!Ready())return false;
    FBusyGuard Guard(Busy);
    for(int32 I=0;I<Entries.Num();++I)if(Entries[I].Source.Geometry.Key==Key){
        Destroy(Entries[I]);Entries.RemoveAt(I);return true;
    }
    return false;
}

ENaturalTwigUse FNaturalTwigNativeOwner::TryPrepare(AHorizonController& PC,const WorldGatherInventory& Current,
    TFunctionRef<bool(const TwigGeometry&,uint64,FNaturalTwigNativeRequest&)> Resolve,
    WorldGatherInventory& Candidate,NaturalTwigPickupPrepared& Prepared)
{
    using T=ENaturalTwigUse;
    if(Busy||!Ready()||!IsValid(&PC)||!PC.HasAuthority()||PC.GetWorld()!=Host->GetWorld())return T::Unavailable;
    auto* Pawn=PC.GetCharacter();auto* World=PC.GetWorld();
    FVector Camera,Dir;
    if(!IsValid(Pawn)||!GazeInteraction::Centre(PC,Camera,Dir)||!Dir.IsNormalized())return T::Unavailable;
    const auto Eye=Pawn->GetPawnViewLocation();
    const double CameraGap=FVector::Dist(Camera,Eye);
    if(Eye.ContainsNaN()||!FMath::IsFinite(CameraGap)||CameraGap>1000.)return T::Unavailable;
    FHitResult H;
    if(!ExactComponentHit(*World,*Pawn,Camera,Camera+Dir*(CameraGap+ReachCm),H))return T::Unrecognized;
    const FEntry* Entry=nullptr;
    for(const auto& E:Entries)if(E.Component.Get()==H.GetComponent()){Entry=&E;break;}
    if(!Entry)return T::Unrecognized;
    // Recognized target is consumed on every refusal, not forwarded to build.
    if(!Live(*Entry)||H.bStartPenetrating||H.ImpactPoint.ContainsNaN()||FVector::Dist(Eye,H.ImpactPoint)>ReachCm)return T::RecognizedRefused;
    const auto Field=FFieldAccess::Read(PC);
    if(!Field.InputAllowed||Field.BlocksNewInteraction()||PC.GrappleInHand()||PC.IsRefittingReel())return T::RecognizedRefused;
    const FVector PawnRay=(H.ImpactPoint-Eye).GetSafeNormal();
    FHitResult FromPawn;
    if(PawnRay.IsNearlyZero()||!ExactComponentHit(*World,*Pawn,Eye,H.ImpactPoint+PawnRay,FromPawn)||
        FromPawn.bStartPenetrating||FromPawn.GetComponent()!=Entry->Component.Get())return T::RecognizedRefused;
    const auto& S=Entry->Source;
    const uint64 Frame=GFrameCounter;
    FBusyGuard Guard(Busy);
    FNaturalTwigNativeRequest Request;
    if(!Resolve(S.Geometry,S.Place,Request)||Frame!=GFrameCounter||!Live(*Entry)||
        !IsValid(&PC)||!IsValid(Pawn)||!IsValid(World)||PC.GetCharacter()!=Pawn||!PC.HasAuthority()||!Request.InteractionAuthorized||!Request.SourceOwnerAuthorized||
        !Request.InventoryOwnerAuthorized||!Request.ContactCurrentlyVerified)return T::RecognizedRefused;
    const auto Recheck=FFieldAccess::Read(PC);
    FVector CurrentCamera,CurrentDir;
    if(!Recheck.InputAllowed||Recheck.BlocksNewInteraction()||PC.GrappleInHand()||PC.IsRefittingReel()||
        !GazeInteraction::Centre(PC,CurrentCamera,CurrentDir)||!CurrentCamera.Equals(Camera,.001)||
        !CurrentDir.Equals(Dir,1.e-6)||!Pawn->GetPawnViewLocation().Equals(Eye,.001))return T::RecognizedRefused;
    FHitResult Again,AgainPawn;
    if(!ExactComponentHit(*World,*Pawn,CurrentCamera,CurrentCamera+CurrentDir*(CameraGap+ReachCm),Again)||
        Again.bStartPenetrating||Again.GetComponent()!=Entry->Component.Get()||!Again.ImpactPoint.Equals(H.ImpactPoint,.001)||
        !ExactComponentHit(*World,*Pawn,Eye,H.ImpactPoint+PawnRay,AgainPawn)||AgainPawn.bStartPenetrating||
        AgainPawn.GetComponent()!=Entry->Component.Get())return T::RecognizedRefused;
    const auto& Intent=Request.Intent;
    const NaturalTwigTarget Target{S.Geometry.Key,S.Geometry.SourceId,S.Geometry.ItemId,S.Geometry.SourceRevision,
        S.Geometry.ShapeRevision,Entry->Binding,S.Place,Intent.WorldRevision};
    const NaturalTwigHit Hit{Target,Request.AcceptedActor,Frame,true,true,true};
    const NaturalTwigAdmission Admission{Request.SourceOwnerAuthorized&&S.SourceOwnerApproved,Request.InventoryOwnerAuthorized,
        Request.InteractionAuthorized,true,Request.ContactCurrentlyVerified&&S.AssetPoseContactApproved,S.FallenOakApproved,S.WetHabitatVerified};
    return PrepareNaturalTwigPickup(Current,Registry,S.Material,S.Geometry,Request.Moisture,Request.Expected,Target,Hit,
        Request.AcceptedActor,Frame,Intent,Admission,Candidate,Prepared)==NaturalTwigPickupStatus::Prepared?T::Prepared:T::RecognizedRefused;
}

bool FNaturalTwigNativeOwner::PublishRetirement(const NaturalTwigPickupPrepared& P,const WorldGatherInventory& Committed,
    TFunctionRef<bool(const NaturalTwigPickupPrepared&)> VerifyAggregateCommit)
{
    if(Busy||!Ready()||Committed.World!=Registry.Context.DomainWorld||P.Material.Status!=TwigMaterialStatus::Ready||
        P.Material.Key!=P.Target.Key||P.Hit.Target!=P.Target||P.Hit.Actor!=P.Intent.Actor||
        P.Intent.Source!=P.Target.SourceId||P.Intent.Item!=P.Target.ItemId)return false;
    FBusyGuard Guard(Busy);
    for(int32 I=0;I<Entries.Num();++I){
        auto& E=Entries[I];
        if(E.Binding!=P.Target.Binding||E.Source.Geometry.Key!=P.Target.Key)continue;
        if(!Live(E)||E.Source.Geometry!=P.Material.Geometry||E.Source.Material!=P.Material.Material||E.Source.Place!=P.Target.Place||
            !VerifyAggregateCommit(P))return false;
        // Re-read exact authoritative committed numeric receipt AFTER the
        // independent full-evidence owner proof, before physical retirement.
        const auto& N=P.Intent;
        const auto V=ReadWorldGatherCommittedEvidence(Committed,{N.World,N.Stack,N.Actor,N.Transaction,N.Source},true);
        if(V.Status!=WorldGatherEvidenceStatus::Ready||!V.DomainSourceRetired||V.Ref!=ItemRef{N.Item,N.History}||
            V.WorldBefore!=N.WorldRevision||V.StackBefore!=N.StackRevision||V.History.Material!=P.Material.Material.Material||
            V.History.NaturalSource!=P.Target.Key.Identity.Parent||V.History.Place!=P.Target.Place||V.DryMilligrams!=P.Material.DryMilligrams||
            V.WaterMilligrams!=P.Material.WaterMilligrams||V.LengthMillimetres!=P.Material.Geometry.LengthMm||
            V.ConditionPpm!=P.Material.Geometry.ConditionPpm||!Live(E))return false;
        Destroy(E);Entries.RemoveAt(I);return true;
    }
    return false;
}
}
