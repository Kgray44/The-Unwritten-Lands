#include "FellowshipChannel.h"
#include "ControllerVisit.h"

UFellowshipChannel::UFellowshipChannel()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick=false;
}

bool UFellowshipChannel::IsPrivateLocal() const
{
    const auto* PC=Cast<AHorizonController>(GetOwner());
    return PC && PC->IsLocalController() && (PC->GetNetMode()==NM_Client || PC->GetNetMode()==NM_ListenServer);
}

Fellowship::Admission UFellowshipChannel::BindVisit(Fellowship::Link Assigned,TSharedPtr<Fellowship::Visit> Principal,
    TSharedPtr<Fellowship::IVisitHost> Authority,uint64 Deadline)
{
    using namespace Fellowship;
    auto* PC=Cast<AHorizonController>(GetOwner());
    if (!PC || Endpoint) return Admission::Denied;
    auto Next=MakeShared<FControllerVisit>();
    const auto Code=Next->Start(*PC,Assigned,MoveTemp(Principal),MoveTemp(Authority),Deadline);
    if (Code==Admission::Waiting)
    {
        Endpoint=MoveTemp(Next);
        ClientOpen(Assigned.Incarnation,Assigned.Serial);
    }
    return Code;
}

bool UFellowshipChannel::MaySpawn() const
{
    return Endpoint && Endpoint->MaySpawn();
}

void UFellowshipChannel::ClearLocal()
{
    Current={};
    State=Fellowship::Admission::Stale;
    Outbound={};
}

void UFellowshipChannel::EndVisit()
{
    if (!Endpoint) return;
    const auto Id=Endpoint->Id();
    auto Closing=MoveTemp(Endpoint);
    Closing->Close();
    ClientStatus(Id.Incarnation,Id.Serial,uint8(Fellowship::Admission::Stale));
}

void UFellowshipChannel::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Endpoint) Endpoint->Close();
    Endpoint.Reset();
    ClearLocal();
    Super::EndPlay(Reason);
}

void UFellowshipChannel::ClientOpen_Implementation(uint64 Epoch,uint64 Serial)
{
    if (!IsPrivateLocal() || !Epoch || !Serial) return;
    ClearLocal();
    Current={Epoch,Serial};
    State=Fellowship::Admission::Waiting;
}

bool UFellowshipChannel::Present(const Fellowship::Descriptor& Seen)
{
    if (!IsPrivateLocal() || State!=Fellowship::Admission::Waiting || !Current.Serial) return false;
    const auto& G=Seen.Land.Id;
    ServerPresent(Current.Incarnation,Current.Serial,FGuid(G[0],G[1],G[2],G[3]),Seen.Land.Authored,
                  Seen.Land.Terrain,Seen.World,Seen.Protocol,Seen.Content,Seen.Rules,Seen.Generation);
    return true;
}

void UFellowshipChannel::ServerPresent_Implementation(uint64 Epoch,uint64 Serial,FGuid IslandId,
    int32 Authored,uint32 Terrain,uint64 WorldKey,uint64 Protocol,uint64 Content,uint64 Rules,uint64 Generation)
{
    using namespace Fellowship;
    const Stamp Source{Epoch,Serial};
    auto Active=Endpoint;
    if (!Active || Source!=Active->Id() || Active->MaySpawn()) return;
    const Descriptor Seen{{{IslandId.A,IslandId.B,IslandId.C,IslandId.D},Authored,Terrain},
                          WorldKey,Protocol,Content,Rules,Generation};
    const auto Code=Active->Present(Source,Seen);
    if (Endpoint!=Active) return;
    ClientStatus(Epoch,Serial,uint8(Code));
    if (Code==Admission::Ready) Active->Admit();
    else if (Code!=Admission::Waiting)
    {
        Endpoint.Reset();
        Active->Close();
    }
}

void UFellowshipChannel::ClientStatus_Implementation(uint64 Epoch,uint64 Serial,uint8 AdmissionCode)
{
    using namespace Fellowship;
    if (Current!=Stamp{Epoch,Serial}) return;
    const auto Code=Admission(AdmissionCode);
    if (Code!=Admission::Ready && Code!=Admission::Waiting) ClearLocal();
    State=Code;
}

void UFellowshipChannel::CancelVisit()
{
    if (!IsPrivateLocal() || !Current.Serial) return;
    const auto Id=Current;
    ClearLocal();
    ServerCancel(Id.Incarnation,Id.Serial);
}

void UFellowshipChannel::ServerCancel_Implementation(uint64 Epoch,uint64 Serial)
{
    if (Endpoint && Endpoint->Id()==Fellowship::Stamp{Epoch,Serial}) EndVisit();
}

bool UFellowshipChannel::Send(Fellowship::Request Intent)
{
    if (!IsPrivateLocal() || State!=Fellowship::Admission::Ready || !Current.Serial ||
        !Outbound.Prepare(Intent)) return false;
    ServerAction(Current.Incarnation,Current.Serial,uint8(Intent.What),Intent.Sequence,Intent.Generation,
                 Intent.Site,Intent.Slot,Intent.Item,Intent.History,Intent.Operation);
    return true;
}

void UFellowshipChannel::ServerAction_Implementation(uint64 Epoch,uint64 Serial,uint8 Verb,
    uint64 Sequence,uint64 Generation,uint64 Site,uint64 Slot,uint64 Item,uint64 History,uint64 Operation)
{
    using namespace Fellowship;
    const Stamp Source{Epoch,Serial};
    const auto Active=Endpoint;
    if (!Active || Source!=Active->Id()) return;
    if (!Active->MaySpawn())
    {
        EndVisit();
        return;
    }
    const auto Result=Active->Submit(Source,{Action(Verb),Sequence,Generation,Site,Slot,Item,History,Operation});
    if (Endpoint!=Active || Active->Id()!=Source) return;
    const auto& V=Result.View;
    ClientAnswer(Epoch,Serial,Sequence,uint8(Result.Status),V.Generation,V.Site,V.Slot,V.Neighbor,
                 V.Transfer,V.Operation,V.Item,V.Origin,V.Shaped,V.Delivered,V.Installed,V.StockRevision,
                 V.AssemblyRevision,FGuid(V.Piece[0],V.Piece[1],V.Piece[2],V.Piece[3]));
}

void UFellowshipChannel::ClientAnswer_Implementation(uint64 Epoch,uint64 Serial,uint64 Sequence,
    uint8 ResultCode,uint64 Generation,uint64 Site,uint64 Slot,uint64 Neighbor,uint64 Transfer,
    uint64 Operation,uint64 Item,uint64 Origin,uint64 Shaped,uint64 Delivered,uint64 Installed,
    uint64 StockRevision,uint64 AssemblyRevision,FGuid PieceId)
{
    using namespace Fellowship;
    if (Current!=Stamp{Epoch,Serial} || State!=Admission::Ready) return;
    const Observation Public{Generation,Site,Slot,Neighbor,Transfer,Operation,Item,Origin,Shaped,Delivered,
                             Installed,StockRevision,AssemblyRevision,{PieceId.A,PieceId.B,PieceId.C,PieceId.D}};
    Outbound.Receive(Sequence,{Outcome(ResultCode),Public});
}
