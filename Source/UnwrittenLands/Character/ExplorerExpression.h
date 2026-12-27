#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Animation/AnimInstance.h"
#include "Components/ActorComponent.h"
#include "ExplorerChairRise.h"
#include "ExplorerReading.h"
#include "ExplorerExpression.generated.h"

class ACharacter;
class UPrimitiveComponent;
class APlayerController;
class APawn;
class AController;
class UExplorerExpression;

UENUM(BlueprintType)
enum class EExplorerGesture : uint8
{
    Idle, Wave, Point, Look, Rest, Offered, Invited, Greeting, Portrait, HighFive, Handshake, Sit
};

UENUM(BlueprintType)
enum class EExplorerInvitation : uint8
{
    None, Greeting, SharedView, Portrait, HighFive, Handshake
};

// One transition, no per-frame inputs or hand transforms on the wire.
// A reply must quote this particular invitation, even for the same partner.
USTRUCT(BlueprintType)
struct FExplorerGestureState
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Expression")
    EExplorerGesture Gesture = EExplorerGesture::Idle;

    UPROPERTY(BlueprintReadOnly, Category="Expression")
    EExplorerInvitation Invitation = EExplorerInvitation::None;

    UPROPERTY(BlueprintReadOnly, Category="Expression")
    FVector FocusPoint = FVector::ZeroVector;

    // Authority samples the surface once on entering a seat. Observers
    // use the same plane even when movement floor sweeps differ slightly.
    UPROPERTY()
    FVector_NetQuantizeNormal SeatUp = FVector::UpVector;

    // Ground sit only. The server sends the fitted heel and palm heights
    // along the support normal, then the two heel-to-tread pitches.
    UPROPERTY()
    FVector_NetQuantize10 SeatLift = FVector::ZeroVector;

    UPROPERTY()
    FVector_NetQuantize10 SeatPitch = FVector::ZeroVector;

    // The person who offered leads the reach. Late observers receive the
    // same role even if they missed the invitation.
    UPROPERTY(BlueprintReadOnly, Category="Expression")
    bool bContactLead = false;

    // Locked on admission so observers never choose a hand from their own equipment.
    UPROPERTY(BlueprintReadOnly, Category="Expression")
    bool bWaveLeft = false;

    UPROPERTY(BlueprintReadOnly, Category="Expression")
    FGuid Ticket;

    UPROPERTY(BlueprintReadOnly, Category="Expression")
    TObjectPtr<ACharacter> Partner = nullptr;

    UPROPERTY(BlueprintReadOnly, Category="Expression")
    double StartSeconds = 0.;

    UPROPERTY(BlueprintReadOnly, Category="Expression")
    double EndSeconds = 0.;

    UPROPERTY(BlueprintReadOnly, Category="Expression")
    float AimYaw = 0.f;

    UPROPERTY(BlueprintReadOnly, Category="Expression")
    float AimPitch = 0.f;
};

// Local collision receipts. Never replicated, saved or provided by the caller.
struct FExplorerSeatContact
{
    TWeakObjectPtr<UPrimitiveComponent> Component;
    int32 Item=INDEX_NONE;
    FVector Point=FVector::ZeroVector, Normal=FVector::ZeroVector;
    FTransform Transform=FTransform::Identity;
};

struct FExplorerSeatWitness
{
    FGuid World;
    FVector Standing=FVector::ZeroVector;
    TWeakObjectPtr<UPrimitiveComponent> Floor;
    int32 FloorItem=INDEX_NONE;
    TArray<FExplorerSeatContact> Hits;
};

// Per-foot support history on a single evaluated mesh.
// The movement floor and the evaluated animation retain authority.
struct FExplorerSoleContact
{
    FVector Point=FVector::ZeroVector;
    FVector Normal=FVector::ZeroVector;
    FVector Sample=FVector::ZeroVector;
    FVector LastBall=FVector::ZeroVector;
    FVector LastVelocity=FVector::ZeroVector;
    FVector Anchor=FVector::ZeroVector;
    FVector Offset=FVector::ZeroVector;
    TWeakObjectPtr<UPrimitiveComponent> Base;
    TWeakObjectPtr<UPrimitiveComponent> Patch[2];
    FTransform PatchAt[2]={FTransform::Identity,FTransform::Identity};
    double Yaw=0., LastYaw=0., Next=0., Start=0., Lift=0.;
    bool Primed=false, Locked=false, Spent=false;
    FQuat Turn=FQuat::Identity;
};

// This instance receives the evaluated, writable pose on the game thread.
// It neither replaces the template animation graph nor requests root motion.
UCLASS(Transient, NotBlueprintable)
class UExplorerPoseLayer : public UAnimInstance
{
    GENERATED_BODY()

public:
    TWeakObjectPtr<UExplorerExpression> Source;
    virtual void NativePostEvaluateAnimation() override;
    double SeatDrop = 0.;
    double SeatFloorZ = 0.;
    FGuid GroundTicket;
    double ChairWeight=0.;
    FTransform ChairSurface=FTransform::Identity;
    bool bChairRelease=false;
    FVector2D IdleEyes = FVector2D::ZeroVector;

private:
    FExplorerSoleContact Soles[2];
    TWeakObjectPtr<class AActor> LastBoat;
    double LastStrokeTime=-1., LastBench=0.;
    FVector BenchElbow[2]{FVector::ZeroVector,FVector::ZeroVector};
    bool TrackElbow[2]{};
    FVector PreviousOrigin=FVector::ZeroVector;
    double PreviousFitTime=-1., PelvisDrop=0.;
    // Only populated for a quiet pose with a stationary movement base.
    TWeakObjectPtr<UPrimitiveComponent> IdleBase;
    FTransform IdleBaseAt=FTransform::Identity;
    int32 IdleItem=INDEX_NONE;
    double IdleYaw=0.;
    TWeakObjectPtr<class USkeletalMesh> FittedBody;
    FExplorerGestureState LastPose;
    double LastSample = 0.;
    double LastStrength = 0.;
    FVector LocalContact = FVector::ZeroVector;
    double ContactReturn = 0.;
    double ContactAlpha = 1.;
    ExplorerChair::FRise ChairRise;
    FTransform ChairRelative=FTransform::Identity;
    FVector ChairOrigin=FVector::ZeroVector;
    TWeakObjectPtr<class USkeletalMesh> ChairAsset;
    double ChairDrop=0., ChairStart=-1., NextChair=0., LastChairAge=0., LastChairRemaining=0.;
    double LastSit = 0.;
    double PreviousSeatPhase = 0.;
    double IdleSeconds = 0.;
    double LastAttention = -1.;
    FRotator ChestOffset = FRotator::ZeroRotator;
    FRotator NeckOffset = FRotator::ZeroRotator;
    FRotator HeadOffset = FRotator::ZeroRotator;
};

// Call through Core's validated controller actions. The functions below are
// authority entry points, never client RPCs. A missing component means off.
UCLASS(ClassGroup=(Character), meta=(BlueprintSpawnableComponent))
class UExplorerExpression : public UActorComponent
{
    GENERATED_BODY()

public:
    UExplorerExpression();
    static UExplorerExpression* Install(ACharacter* Walker, bool bRequests = true);
    bool HasSeatSupport() const;
    // Call on the game thread before recycling a support on authority.
    // This also invalidates same-transform replacements between probes.
    void InvalidateSeatSupport(const UPrimitiveComponent* Part,int32 Item=INDEX_NONE);
    UFUNCTION(BlueprintPure, Category="Expression")
    FVector SeatedNormal() const { return Expression.SeatUp; }
    bool HasSharedSightline(ACharacter* Companion, EExplorerInvitation Kind, FVector Focus) const;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

    UPROPERTY(ReplicatedUsing=OnRep_Expression, BlueprintReadOnly, Category="Expression")
    FExplorerGestureState Expression;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Expression", meta=(ClampMin="0",ClampMax="1"))
    float IdleAmount = 1.f;

    // Eyes and head share the last evaluated pose, including its blend.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Expression")
    bool bFollowAttention = true;
    FVector2D IdleGaze() const;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Expression", meta=(ClampMin="150",ClampMax="600",Units="cm"))
    float GreetingRange = 460.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Expression", meta=(ClampMin="2",ClampMax="20",Units="s"))
    float InvitationSeconds = 8.f;

    // Local presentation readbacks from the most recent evaluated pose.
    // No eye or cloak offsets are transmitted.
    UFUNCTION(BlueprintPure, Category="Expression")
    float SeatedAmount() const;
    float SeatedWeight() const;
    bool OccupiedChair(FTransform& Out) const;

    // Presentation only. Use the current Sit ticket, or an invalid GUID
    // and the exact Home use start for a chair. No text, account or page ID.
    bool PresentReading(FGuid Ticket,double SeatStart,const ExplorerReading::Cue& Cue);
    UFUNCTION(BlueprintCallable, Category="Expression", meta=(DevelopmentOnly))
    bool PreviewReading(bool CancelReach=false);
    UFUNCTION(BlueprintPure, Category="Expression")
    float ReadingTurn() const;
    double ReadingReach() const;
    bool SeatedFloor(double& OutZ) const;

    UFUNCTION(BlueprintPure, Category="Expression")
    bool CanExpress() const;

    // Local availability and authority both query the equipment owner. Bits 0/1
    // denote left/right. No grip data is accepted from the requesting client.
    TDelegate<uint8()> QueryOccupiedHands;
    uint8 OccupiedHands() const;
    bool CanWave(bool& OutLeft) const;

    UFUNCTION(BlueprintPure, Category="Expression")
    bool CanOfferGreeting(ACharacter* Companion) const;

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool PerformGesture(APlayerController* Requester, EExplorerGesture Gesture);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool OfferGreeting(APlayerController* Requester, ACharacter* Companion);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool AcceptGreeting(APlayerController* Requester, FGuid Ticket);

    // A shared world-space landmark. Each person has a separate sightline.
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool OfferView(APlayerController* Requester, ACharacter* Companion, FVector FocusPoint);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool AcceptView(APlayerController* Requester, FGuid Ticket);

    // A pose for an agreed location. Neither the camera nor the shutter
    // belongs to this component. A portrait invitation is its own consent.
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool OfferPortrait(APlayerController* Requester, ACharacter* Companion, FVector LensPoint);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool AcceptPortrait(APlayerController* Requester, FGuid Ticket);

    // Both players must already face one another at arm's reach. No snap,
    // movement lock, approach or controller adjustment is requested.
    UFUNCTION(BlueprintPure, Category="Expression")
    bool CanOfferHighFive(ACharacter* Companion) const;

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool OfferHighFive(APlayerController* Requester, ACharacter* Companion);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool AcceptHighFive(APlayerController* Requester, FGuid Ticket);

    // A distinct invitation, even if a high five was previously agreed.
    UFUNCTION(BlueprintPure, Category="Expression")
    bool CanOfferHandshake(ACharacter* Companion) const;

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool OfferHandshake(APlayerController* Requester, ACharacter* Companion);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool AcceptHandshake(APlayerController* Requester, FGuid Ticket);

    // Declining, withdrawing and stopping all use the same operation.
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Expression")
    bool CancelExpression(APlayerController* Requester, FGuid Ticket);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;

private:
    bool OwnsWalker(const APlayerController* Requester) const;
    bool WithinReach(const UExplorerExpression* Other) const;
    bool StillValid(bool bOnTick = false) const;
    bool Offer(APlayerController* Requester, ACharacter* Companion, EExplorerInvitation Invitation, FVector Focus);
    bool Accept(APlayerController* Requester, FGuid Ticket, EExplorerInvitation Invitation);
    friend class UExplorerPoseLayer;
    TSharedPtr<struct FExplorerBook> Reading;
#if UE_BUILD_DEVELOPMENT
    friend struct FExplorerCutterRig;
    TSharedPtr<struct FExplorerCutterRig> Cutter;
    friend struct FExplorerSpoolRig;
    TSharedPtr<struct FExplorerSpoolRig> Spool;
#endif
    UFUNCTION()
    void OnRep_Expression(const FExplorerGestureState& Previous);
    FGuid ReleasedSeat;
    double StandReceived=-1.;
    double StandTime(double ServerNow) const;
    void Commit(const FExplorerGestureState& Next);
    void ClearPair();

    UFUNCTION()
    void OnDriverChange(APawn* Walker, AController* Before, AController* After);

    // Only authority probes the floor. Never ask a peer to supply a
    // seat position, tilt or posture.
    mutable double HintTime=-1.;
    mutable FTransform HintAt=FTransform::Identity;
    mutable TWeakObjectPtr<UPrimitiveComponent> HintFloor;
    mutable int32 HintItem=INDEX_NONE;
    mutable bool bHint=false;
    FExplorerSeatWitness Support;
    mutable double NextSeatProbe = 0.;
    TWeakObjectPtr<APlayerController> OwnerAtStart;
    TWeakObjectPtr<UExplorerPoseLayer> Layer;
};
