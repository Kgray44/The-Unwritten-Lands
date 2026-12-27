#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Channel.h"
#include "FellowshipChannel.generated.h"

namespace Fellowship { class IVisitHost; class FControllerVisit; }

// Opt-in default subobject of AHorizonController. Never opens a listener,
// creates a player or touches an offline save. No multicast or tick.
UCLASS()
class UFellowshipChannel final : public UActorComponent
{
    GENERATED_BODY()
public:
    UFellowshipChannel();

    // Core supplies the principal and authenticated connection on authority.
    Fellowship::Admission BindVisit(Fellowship::Link Assigned,TSharedPtr<Fellowship::Visit> Principal,
                                    TSharedPtr<Fellowship::IVisitHost> Authority,uint64 Deadline);
    bool MaySpawn() const;
    void EndVisit();

    // Local controller only. Present after local terrain readiness and the
    // ordinary ServerReady call. Supply the local build and rules evidence.
    bool Present(const Fellowship::Descriptor& Seen);
    bool Send(Fellowship::Request Intent);
    void CancelVisit();
    Fellowship::Admission Status() const { return State; }
    const Fellowship::Answer& Latest() const { return Outbound.Latest(); }

protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    TSharedPtr<Fellowship::FControllerVisit> Endpoint;
    Fellowship::Stamp Current{};
    Fellowship::Admission State=Fellowship::Admission::Stale;
    Fellowship::Outbox Outbound;

    bool IsPrivateLocal() const;
    void ClearLocal();

    UFUNCTION(Client,Reliable)
    void ClientOpen(uint64 Epoch,uint64 Serial);
    UFUNCTION(Server,Reliable)
    void ServerPresent(uint64 Epoch,uint64 Serial,FGuid IslandId,int32 Authored,uint32 Terrain,
                       uint64 WorldKey,uint64 Protocol,uint64 Content,uint64 Rules,uint64 Generation);
    UFUNCTION(Client,Reliable)
    void ClientStatus(uint64 Epoch,uint64 Serial,uint8 AdmissionCode);
    UFUNCTION(Server,Reliable)
    void ServerCancel(uint64 Epoch,uint64 Serial);
    UFUNCTION(Server,Reliable)
    void ServerAction(uint64 Epoch,uint64 Serial,uint8 Verb,uint64 Sequence,uint64 Generation,
                      uint64 Site,uint64 Slot,uint64 Item,uint64 History,uint64 Operation);
    UFUNCTION(Client,Reliable)
    void ClientAnswer(uint64 Epoch,uint64 Serial,uint64 Sequence,uint8 ResultCode,uint64 Generation,
                      uint64 Site,uint64 Slot,uint64 Neighbor,uint64 Transfer,uint64 Operation,
                      uint64 Item,uint64 Origin,uint64 Shaped,uint64 Delivered,uint64 Installed,
                      uint64 StockRevision,uint64 AssemblyRevision,FGuid PieceId);
};
