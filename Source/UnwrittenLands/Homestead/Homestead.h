#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "HomeIntent.h"
#include "HomePhysics.h"
#include "HearthSound.h"
#include "Homestead.generated.h"

class AHorizonController;
class AIsland;
class UPointLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UBoxComponent;
class AWaymarkHUD;
class IHomeRepair;
struct FHomeRepairTool;
struct FHomeOffer;

// Serialized ordinals. Append, never reorder or reuse a retired number.
UENUM(BlueprintType)
enum class EHomeKind : uint8
{
    Lantern, Fire, Tent, Mat, Table, Kettle,
    Foundation, Door, Wall, Window, Roof, Floor, Deck, Rail, Stairs, Column,
    Beam, Platform, Bridge, Dock, Chair, Bed, Shelf, Chest, Vase, Frame, Bench,
    Count UMETA(Hidden)
};

USTRUCT()
struct FHomePiece
{
    GENERATED_BODY()
    UPROPERTY() FGuid Id;
    UPROPERTY() FGuid Builder;
    UPROPERTY() FGuid Base;
    UPROPERTY() FVector At = FVector::ZeroVector; // island-local cm, walking plane for decks
    UPROPERTY() EHomeKind Kind = EHomeKind::Lantern;
    UPROPERTY() uint8 Turn = 0; // 15 degree increments
    UPROPERTY() uint8 Socket = 0;
    UPROPERTY() bool Active = false;
    UPROPERTY() uint8 Finish = 0;
    // Derived from the matching durable repair, never a new stock source.
    UPROPERTY() FIntVector MemberMm = FIntVector::ZeroValue; // width, length, depth
    UPROPERTY() int32 AcrossMm = 0;
    UPROPERTY() int32 SeatDropMm = 0; // surveyed distance below the post tops
    UPROPERTY() int32 CurbMm = 0; // integral roof bearing pads
    bool Fitted() const { return Kind==EHomeKind::Beam && MemberMm.Y>0; }
    FRotator Facing() const { return FRotator(0.,15.*Turn,0.); }
    FVector Point(double X,double Y,double Z) const { return At+Facing().RotateVector({X,Y,Z}); }
    FVector Local(FVector P) const { return Facing().UnrotateVector(P-At); }
    bool operator==(const FHomePiece&) const = default;
};

USTRUCT()
struct FHomeLedger
{
    GENERATED_BODY()
    UPROPERTY() FGuid World;
    UPROPERTY() int32 Serial = 0;
    UPROPERTY() bool Shared = false;
    UPROPERTY() TArray<FHomePiece> Pieces;
    const FHomePiece* Find(FGuid Id) const
    {
        return Pieces.FindByPredicate([Id](const FHomePiece& P){ return P.Id==Id; });
    }
};

UENUM()
enum class EHomeAction : uint8 { Place, Move, Remove, Use, Share };

USTRUCT()
struct FHomeRequest
{
    GENERATED_BODY()
    UPROPERTY() FGuid World;
    UPROPERTY() int32 Serial = 0;
    UPROPERTY() EHomeAction Action = EHomeAction::Place;
    UPROPERTY() EHomeKind Kind = EHomeKind::Lantern;
    UPROPERTY() uint8 Turn = 0;
    UPROPERTY() FGuid Target;
    UPROPERTY() FGuid Container;
    UPROPERTY() FVector Aim = FVector::ZeroVector;
};

UENUM(BlueprintType)
enum class EHomePort : uint8 { Mount, Fluid, Shaft, Conductor };

USTRUCT(BlueprintType)
struct FHomeConnection
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly,Category="Homestead") FGuid Entity;
    UPROPERTY(BlueprintReadOnly,Category="Homestead") int32 Socket = 0;
    UPROPERTY(BlueprintReadOnly,Category="Homestead") EHomePort Type = EHomePort::Mount;
    UPROPERTY(BlueprintReadOnly,Category="Homestead") FTransform WorldTransform;
};

// Immutable while borrowed. Copy by value before another ledger change.
struct FHomeGroundPad
{
    FGuid Id;
    FVector At;
    uint8 Turn;
    bool Tent;
    FBox Bounds;
    explicit FHomeGroundPad(const FHomePiece& Piece);
    bool Covers(const FBox& IslandLocalBoundsCm,double ExtraClearance=0.) const;
    bool operator==(const FHomeGroundPad& Other) const
    {
        return Id==Other.Id && At==Other.At && Turn==Other.Turn && Tent==Other.Tent;
    }
private:
    HomePhysics::FGroundPad Shape;
};

// An offer is local and temporary. The host must check it again on install.
struct FHomeMount
{
    FGuid World,Left,Right;
    int32 Serial=INDEX_NONE;
};

class UHomestead;

UCLASS(Transient)
class AHomeAssembly : public AActor
{
    GENERATED_BODY()
public:
    AHomeAssembly();
    FHomePiece Piece;
    void Make(UHomestead& Homes,const FHomePiece& P,bool Preview=false,bool Valid=true);
    bool SwitchLantern(UHomestead& Homes,const FHomePiece& Next);
    void Weather(const AIsland& Island,float Cover);
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Glow;
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> Crackle;
    FHearthSound Synth;
    void Sound(const AIsland& Island,float Rain);
    UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> Print;
private:
    void AddLight();
    void Kindle(UHomestead& Homes);
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Flames;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Globe;
};

USTRUCT()
struct FHomeUse
{
    GENERATED_BODY()
    UPROPERTY() FGuid Id;
    UPROPERTY() TObjectPtr<class APlayerState> Player;
    UPROPERTY() FTransform Anchor;
    UPROPERTY() FVector StartPosition=FVector::ZeroVector;
    UPROPERTY() FVector StartForward=FVector::ForwardVector;
    UPROPERTY() int32 Action=0;
    UPROPERTY() double Start=0.;
    UPROPERTY() double Duration=0.;
};

UCLASS(ClassGroup=World)
class UHomestead : public UActorComponent
{
    GENERATED_BODY()
public:
    UHomestead();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void TickComponent(float Dt,ELevelTick Tick,FActorComponentTickFunction* Fn) override;

    UPROPERTY(EditDefaultsOnly,Category="Homestead") TObjectPtr<UStaticMesh> Timber;
    UPROPERTY(EditDefaultsOnly,Category="Homestead") TObjectPtr<UStaticMesh> Round;
    UPROPERTY(EditDefaultsOnly,Category="Homestead") TObjectPtr<UMaterialInterface> FinishMaterial;
    UPROPERTY(EditDefaultsOnly,Category="Homestead") TObjectPtr<UMaterialInterface> Paper;
    // Wayfinder owns private selection and request cancellation. Pixels arrive from FieldAtlas.
    bool DisplayPrint(const AHorizonController& Viewer,FGuid World,FGuid Frame,int32 Serial,
                      FIntPoint Size,TConstArrayView64<uint8> BGRA);
    void ClearPrint(FGuid Frame);
    bool NeedsSave() const { return Dirty; }
    void MarkSaved() { Dirty=false; }
    UPROPERTY(EditDefaultsOnly,Category="Homestead",meta=(ClampMin="1",ClampMax="96"))
    int32 Capacity = 96;
    UPROPERTY(EditDefaultsOnly,Category="Homestead",meta=(ClampMin="0",ClampMax="12"))
    int32 LightLimit = 8;
    TSharedPtr<struct FHomeMeadow> Yard;
    bool HasShelter() const {return !ShelterCells.IsEmpty();}
    UFUNCTION(BlueprintPure,Category="Homestead") float CoverAt(FVector WorldPoint) const;
    UFUNCTION(BlueprintPure,Category="Homestead") TArray<FHomeConnection> Connections(FGuid Entity) const;
    UMaterialInterface* LanternGlass();
    UMaterialInterface* Finish(FColor Colour);
    bool CollisionReady() const;
    // Game thread. Committed horizontal supports only. These queries never
    // touch an instance buffer, a seed, the player's camera or a save.
    TConstArrayView<FHomeGroundPad> GroundPads() const;
    bool CoversGroundHerb(const FBox& IslandLocalBoundsCm) const;
    const FHomeLedger& State() const { return Ledger; }
    AIsland& Island() const;
    FString Propose(const AHorizonController& PC,const FHomeRequest& R,FHomePiece& Out,
                    EHomeAlignment Mode=EHomeAlignment::Auto) const;
    FString Apply(AHorizonController& PC,const FHomeRequest& R,FGuid Author,
                  EHomeAlignment Mode=EHomeAlignment::Auto);
    // Core supplies this per-island bridge only for a co-restored site.
    TSharedPtr<IHomeRepair> Repair;
    bool Store(TArray<uint8>& Data) const;
    bool StoreWithRepair(TArray<uint8>& Data) const;
    bool RestoreWithRepair(FGuid World,const TArray<uint8>& Data,const FHomeOffer& Binding);
    bool Restore(FGuid World,const TArray<uint8>& Data);
    // A mounted device must first store its state and retire its own guard.
    bool ClearForTravel();
    DECLARE_DELEGATE_RetVal_OneParam(bool,FRemovalGuard,FGuid);
    FRemovalGuard InUse;
    TOptional<FHomeMount> FindMount(const AHorizonController& Builder,FGuid Focus) const;
    bool ClearMount(const AHorizonController& Builder,FGuid World,int32 Serial,FGuid Left,FGuid Right) const;
    bool Mooring(FGuid World,int32 Serial,FGuid Dock,FTransform& Launch) const;
    UPROPERTY(Replicated) TArray<FHomeUse> Uses;
    bool Floor(const UPrimitiveComponent* Hit) const;
    static const TCHAR* NameOf(EHomeKind Kind);
    static FGuid Host() { return FGuid(1,0,0,1); }
private:
    friend class UHomeBuilder;
    bool ReadHome(FGuid World,const TArray<uint8>& Data,const FHomeOffer* Binding);
    bool EncodeHome(const FHomeLedger& From,TArray<uint8>& Data) const;
    FString CheckPlacement(const AHorizonController& PC,FHomePiece& Out,TOptional<FVector>* Obstruction=nullptr) const;
    FString CheckRepair(const AHorizonController& PC,const FHomeOffer& Offer,FHomePiece& Out,TOptional<FVector>* Obstruction=nullptr) const;
    FString FitRepair(const AHorizonController& PC,const FHomeOffer& Offer,const FHomePiece& Seen);
    friend class AIsland;
    void Replace(FHomeLedger State);
    void RetireParts();
    UPROPERTY(ReplicatedUsing=Refresh) FHomeLedger Ledger;
    UPROPERTY(Transient) TMap<FGuid,TObjectPtr<AHomeAssembly>> Parts;
    UPROPERTY(Transient) TMap<FColor,TObjectPtr<UMaterialInstanceDynamic>> Palette;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Luminous;
    UFUNCTION() void Refresh();
    FString Fit(FHomePiece& P,bool Loading,TOptional<FVector>* Obstruction=nullptr) const;
    bool CanChange(const FHomePiece& P) const;
    bool ClearMachineSpace(const FHomePiece& LeftBay) const;
    bool Clear(const FHomePiece& P,bool Loading,TOptional<FVector>* Obstruction=nullptr) const;
    bool Illuminate(bool IncludeLanterns);
    TArray<FGuid> Lamps;
    TArray<FHomeGroundPad> Pads;
    struct FShade
    {
        FVector Origin,Axis;
        bool Tent,Patched;
    };
    TMap<FIntPoint,TArray<FShade>> ShelterCells;
    void IndexCover(const FHomePiece& P);
    bool Dirty=false;
    int32 PrintCount=0;
    int32 PackedCount=0;
};

// Snapshots are short-lived, game-thread values. Dispatch only the snapshot
// the player chose. Rejection must never be retried against a new selection.
struct FHomeTarget
{
    FGuid World,Id,Builder;
    TWeakObjectPtr<class ACharacter> Walker;
    int32 Serial=0;
    uint64 Session=0;
    EHomeKind Kind=EHomeKind::Count;
    EHomeVerb Verb=EHomeVerb::None;
    EHomeBlock UseBlock=EHomeBlock::Unavailable;
    EHomeBlock EditBlock=EHomeBlock::Unavailable;
    bool Active=false,Shared=false,HostBuilt=false,RemovalArmed=false;
    FVector Anchor=FVector::ZeroVector; // visible hit or seat surface, world cm
    double DistanceCm=0.,SeatStart=0.;
};

// The transform is the actual ghost in world cm. A tabletop is a support,
// but not a numbered socket. Only a host reply can accept a placement.
struct FHomePreview
{
    FGuid World,Moving,Support;
    TWeakObjectPtr<class ACharacter> Walker;
    int32 Serial=0;
    uint64 Session=0;
    EHomeKind Kind=EHomeKind::Count;
    EHomeAlignment Alignment=EHomeAlignment::Auto;
    EHomeBlock Block=EHomeBlock::Unavailable;
    bool HasGhost=false,Snapped=false;
    uint8 Turn=0,Socket=0;
    FTransform Transform=FTransform::Identity;
    FString Reason;
    // One validated structural bearing in world cm. Display only.
    TOptional<FVector> SupportPoint;
};

struct FHomeReply
{
    EHomeOutcome Outcome=EHomeOutcome::Rejected;
    EHomeBlock Block=EHomeBlock::Unavailable;
    FString Reason;
};


enum class EHomeInput : uint8 { Toggle, Next, Previous, Rotate, Commit, Use, Move, Remove, Share };
struct FHomeView
{
    bool Open=false,Valid=false,Shared=false,ConfirmRemoval=false;
    EHomeKind Kind=EHomeKind::Lantern;
    FGuid Focus,Moving;
    FString Hint;
    bool SeatOnly=false; // proximity permits use, never a blind edit
};

UCLASS()
class UHomeBuilder : public UActorComponent
{
    GENERATED_BODY()
public:
    UHomeBuilder();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
    virtual void TickComponent(float Dt,ELevelTick Tick,FActorComponentTickFunction* Fn) override;
    void Draw(AWaymarkHUD& Hud,float Width,float Height);
    void Cancel();
    void Bind(UInputComponent& Input);
    void Press(FKey Key);
    static bool ControlsEnabled();
    static bool Offers(EHomeKind Kind);
    static bool DeliveredOnly();
    bool CanBegin(FString& Reason) const;
    bool Begin(EHomeKind Kind);
    void Command(EHomeInput Action);
    FHomeView View() const;
    // Private local host only. No effects until Interact is called.
    FHomeTarget Inspect() const;
    FHomeReply Interact(const FHomeTarget& Seen);
    // Read-only while browsing. Close the modal before BeginPlacement.
    EHomeBlock CatalogAccess() const;
    static bool Allows(EHomeKind Kind,EHomeAlignment Mode);
    EHomeBlock BeginPlacement(EHomeKind Kind);
    FHomePreview Placement() const;
    // Delta is -1, 0 or +1. Success here means preview only.
    EHomeBlock Adjust(const FHomePreview& Seen,EHomeAlignment Mode,int32 Delta);
    EHomeBlock BeginMove(const FHomeTarget& Seen);
    FHomeReply ConfirmPlacement(const FHomePreview& Seen);
    // Additional semantic actions for the shared remapping owner.
    bool AdjustBeam(const FHomePreview& Seen,int32 LengthDeltaMm,int32 UndoDirection,bool BypassHeld);
    // Arm with false. Require another deliberate action on a fresh armed target.
    FHomeReply Remove(const FHomeTarget& Seen,bool Confirmed);
private:
    UFUNCTION(Server,Reliable) void Submit(FHomeRequest Request);
    UFUNCTION(Client,Reliable) void Result(FGuid World,int32 Serial,FGuid Moved,const FString& Message,bool Success);
    EHomeBlock LocalAccess(bool Browsing=false) const;
    FHomeReply CommitLocal(const FHomeRequest& Request,EHomeAlignment Mode=EHomeAlignment::Auto);
    EHomeBlock CheckEdit(const FHomeTarget& Seen,FHomeTarget& Current) const;
    FHomeTarget PendingRemoval;
    double RemovalDeadline=0.;
    FGuid PreviewSupport;
    uint8 PreviewSocket=0;
    EHomeAlignment Alignment=EHomeAlignment::Auto;
    TWeakObjectPtr<class ACharacter> PreviewWalker;
    uint64 Session=1;
    UHomestead* Homes() const;
    bool Available() const;
    void UpdatePreview();
    void PreviewRepair();
    TSharedPtr<FHomeRepairTool> Mill;
    void SelectMove(const FHomePiece& Piece);
    bool RemovalPending(const FHomeLedger& State,double Now) const;
    void HideGhost();
    TWeakObjectPtr<AHomeAssembly> Ghost;
    TWeakObjectPtr<UHomestead> Domain;
    FGuid Author,Moving,Selected,Confirm,LastWorld;
    FHomeRequest Draft;
    FString Guidance,Feedback;
    bool Open=false,Good=false,WasGood=false,SeatOnly=false;
    double NotifyUntil=0.,ConfirmUntil=0.,NextRequest=0.;
    EHomeKind Choice=EHomeKind::Lantern;
    int32 ConfirmSerial=INDEX_NONE,MovingSerial=INDEX_NONE;
    uint8 Angle=0;
#if WITH_EDITOR
    void Exercise();
    void ExercisePair();
    int32 Step=0;
    double NextStep=0.;
    FHomeLedger Expected;
    FVector TrialSpot=FVector::ZeroVector,Approach=FVector::ZeroVector;
    int32 Frames=0,FilmIndex=0;
    FVector StandingHip=FVector::ZeroVector;
    double StandingEyeZ=0.,ChairEnd=0.,NextRestFrame=0.;
    double EyeBaseline=0.,ChairYaw=0.,ControlYaw=0.;
    FString TrialSlot;
#endif
};
