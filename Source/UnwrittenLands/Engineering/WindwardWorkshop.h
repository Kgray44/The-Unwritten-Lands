#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Spatial.h"
#include "Probes.h"
#include "WindwardWorkshop.generated.h"

namespace Aether {struct WorkshopTap;struct Session;struct RigImage;}
class AIsland;
class APlayerController;
struct FWindwardRig;
namespace WayfinderII { struct FDeviceView; }

// One session-local installation. Construction is inert until an explicit
// local Begin. The owner of the overlay owns focus, cursor and input.
UCLASS()
class UWindwardWorkshop final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
    using FReply=Ingenuity::Forge::Spatial::Reply;
    using FSeen=Ingenuity::Forge::Spatial::Stamp;
    using FToken=Ingenuity::Forge::Spatial::Token;
    using FKeyId=Ingenuity::Forge::Spatial::Id;
    using FPointCm=Ingenuity::Forge::Vec;
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual bool IsTickable() const override;
    virtual bool IsTickableWhenPaused() const override;
    virtual TStatId GetStatId() const override;
    virtual void Tick(float Seconds) override;
    virtual void Deinitialize() override;
    virtual void OnWorldEndPlay(UWorld& InWorld) override;

    FReply CanBegin(APlayerController& PC) const;
    FReply Begin(APlayerController& PC);
    bool Active(const APlayerController& PC) const;
    // View identity only. Does not grant interaction or run placement tests.
    bool OwnsView(const APlayerController& PC) const;
    void Leave();
    void RecheckSite();
    uint64 WireBinding(const APlayerController& PC) const;
    bool CaptureCharged(const AIsland& Land,uint64 WorldKey,uint64 HostKey,Aether::RigImage& Image);
    void RetireCharged();
    FSeen MillPost(APlayerController& PC,AIsland& Land,FVector Intake) const;
    bool DriveMill(APlayerController& PC,AIsland& Land,FVector Intake,FSeen Seen,uint64 Revision,Aether::Session& Trip);
    const char* ChargeStaff(APlayerController& PC,AIsland& Land,Aether::WorkshopTap& Tap,Aether::Session& Trip);
    bool CancelWire(APlayerController& PC,uint64 Binding);
    bool OfferControl(APlayerController& PC,WayfinderII::FDeviceView& Offer);
    FReply UseControl(APlayerController& PC,const WayfinderII::FDeviceView& Seen);
    FTransform Frame() const;
    bool AdjustView(uint64 Binding,FVector2D Turn,FVector2D Pan,double Zoom,FPointCm Anchor,bool Reset);
    USceneComponent* RefitRoot(const APlayerController& PC,uint64 Binding) const;
    const Ingenuity::Forge::Spatial::Snapshot& Read() const;
    bool Visible(FKeyId Part) const;
    bool Clear(FPointCm LocalPoint) const;
    bool Clear(FPointCm LocalPoint,FKeyId Moving) const;
    void ClearRejected(FSeen Seen);
    FKeyId Hit(FPointCm Eye,FPointCm Direction,int& Pin) const;
    FKeyId LeadHit(FPointCm Eye,FPointCm Direction,int Cycle=0,int* Overlaps=nullptr) const;
    Ingenuity::Forge::Spatial::Conductor TraceLead(FSeen Seen,FKeyId Item) const;
    FReply CanAdjustLead(FSeen Seen,FKeyId Item,int Steps) const;
    FReply AdjustLead(FSeen Seen,FKeyId Item,int Steps);
    FReply CanGauge(FSeen Seen,FKeyId Item,int Steps) const;
    FReply Gauge(FSeen Seen,FKeyId Item,int Steps);
    Ingenuity::Forge::Spatial::Proposal Preview(FSeen Seen,const Ingenuity::Forge::Spatial::Request& Request);
    FReply Submit(FToken Token);
    FReply Cancel(FToken Token);
    FReply CanStarter(FSeen Seen) const;
    FReply Starter(FSeen Seen);
    // Display only. Input still validates reach again at activation.
    void ReadRail(FSeen Seen,FReply& DriveGate,FReply& UndoGate) const;
    FReply CanUndo(FSeen Seen) const;
    FReply Undo(FSeen Seen);
    FReply CanRedo(FSeen Seen) const;
    FReply Redo(FSeen Seen);
    FReply CanRemove(FSeen Seen,FKeyId Item) const;
    FReply Remove(FSeen Seen,FKeyId Item);
    FReply CanCrank(FSeen Seen) const;
    FReply Crank(FSeen Seen);
    FReply CanSwitch(FSeen Seen,FKeyId Item) const;
    FReply Switch(FSeen Seen,FKeyId Item);
    FReply PlaceProbe(FSeen Seen,Ingenuity::Forge::Spatial::ProbeSide Side,FKeyId Item,int Pin);
    void LiftProbe(Ingenuity::Forge::Spatial::ProbeSide Side);
    void ClearProbes();
    Ingenuity::Forge::Spatial::ProbeSample ReadProbes(FSeen Seen);
private:
    TSharedPtr<FWindwardRig> Rig;
    bool BoardAvailable() const;
    bool ClearAfterAccess(FPointCm LocalPoint,FKeyId Moving) const;
    void Retire();
};
