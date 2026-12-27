#pragma once

#include "Homestead.h"
#include "../Architect/Repair.h"

// A short-lived projection. Core owns the operation identity, current owner
// approvals, terrain, stock, Echoes' two measured seats and their revision.
struct FHomeOffer
{
    FGuid World,Piece,Builder;
    uint64 Operation=0;
    Architect::Survey Site{};
    Architect::Provenance Origin=Architect::Provenance::Unknown;
    int32 AcrossMm=0; // bind this to the operation and admitted HomeData on publish
    bool operator==(const FHomeOffer&) const = default;
};

class IHomeRepair
{
public:
    virtual ~IHomeRepair()=default;
    // Pick by aim once. With a selection, recheck that same member including
    // rights, Keystone shape, equipment, navigation and both physical seats.
    // No claim or new operation on refresh. Exclude studio worlds and stock.
    virtual bool Inspect(const AHorizonController& PC,const FVector& Aim,const FHomeOffer* Selection,
                         FHomeOffer& Out,FString& Reason) const=0;
    // Synchronous host barrier. Compare serial and all pins, run Review and
    // Appended against these bytes, and publish the ONE matching receipt
    // and HomeData together. Never call Apply, Replace or another live writer.
    virtual bool Publish(const AHorizonController& PC,const FHomeOffer& Offer,
                         TConstArrayView<uint8> Before,TConstArrayView<uint8> After,FString& Reason)=0;
    // Later saves need the accepted operation and survey for this world,
    // even when subsequent construction changed the ledger serial and bytes.
    // Read only from the current admitted generation. Never issue a new offer.
    virtual bool CurrentBinding(FGuid World,FHomeOffer& Out) const=0;
    // Verify against the actual incoming Continuum generation, including the
    // world, accepted intent, raw HomeData and immutable stock dimensions.
    virtual bool MatchesReceipt(const FHomeOffer& Binding,TConstArrayView<uint8> HomeData) const=0;
};

struct FHomeRepairTool
{
    FHomeOffer Offer;
    Architect::Fieldbook Book;
    Architect::Preview View;
    FHomePiece Candidate;
    FString Message;
    TOptional<FVector> Obstruction; // island-local point supplied by Homestead
    FVector Origin=FVector::ZeroVector;
    bool Manual=false;
    bool LeftVisible=false,RightVisible=false;
    TWeakPtr<IHomeRepair> Source;
    TSharedPtr<class SMillFieldbook> Page;
    TWeakObjectPtr<class UGameViewportClient> Viewport;
    TWeakObjectPtr<class ULocalPlayer> Player;
    void Close();
};

namespace HomeRepair
{
inline FGuid Guid(const Architect::Id& Id) { return FGuid(Id[0],Id[1],Id[2],Id[3]); }
inline FVector Vector(HomeSpan::Point P) { return {P.X,P.Y,P.Z}; }
inline FIntVector Size(HomeSpan::Timber S) { return {S.Width,S.Length,S.Depth}; }
inline Architect::Id Words(FGuid Id) {return {Id.A,Id.B,Id.C,Id.D};}
enum class EPhase { Preview, BeforeFit, IncomingV1, Installed };
inline bool Check(const FHomeLedger& L,const FHomeOffer& Offer,EPhase Phase)
{
    const bool Preview=Phase==EPhase::Preview;
    const bool Installed=Phase==EPhase::IncomingV1 || Phase==EPhase::Installed;
    const auto& S=Offer.Site;
    if (Offer.Origin!=Architect::Provenance::Delivered || !Offer.Operation || !Offer.Piece.IsValid() || !Offer.Builder.IsValid() ||
        L.World!=Offer.World || !L.World.IsValid() || L.Pieces.Num()>HomePhysics::MaxPieces ||
        S.Stock.Length>HomeSpan::ClearLength || S.Socket>=4 || S.Stock.Length<=4 ||
        S.Stock.Width<=4 || S.Stock.Width>180 || S.Stock.Depth<=4 || S.Stock.Depth>200 ||
        !HomeSpan::Same(S.Datum.Base,S.Datum.Base) || S.Datum.Turn<0 || S.Datum.Turn>=24 ||
        (!Preview && !Architect::Inspect({S,{S.Stock,Offer.AcrossMm}},S,15,[](auto){return HomeSpan::Block::Clear;}).Fit.Ready()))
        return false;
    if (Preview) return true; // display an authorized diagnostic even if the socket is blocked
    TArray<Architect::MeasuredPiece,TInlineAllocator<HomePhysics::MaxPieces>> Parts;
    for (const FHomePiece& P : L.Pieces)
    {
        if (P.Fitted() && (P.Id!=Offer.Piece || !Installed)) return false;
        if (P.Id==Offer.Piece && (!Installed || P.Builder!=Offer.Builder)) return false;
        Parts.Add(Architect::MeasuredPiece{Words(P.Id),Words(P.Base),{P.At.X,P.At.Y,P.At.Z},int(P.Kind),P.Turn,
            P.Socket,P.Active,{P.MemberMm.Y,P.MemberMm.X,P.MemberMm.Z},P.AcrossMm,P.SeatDropMm,P.CurbMm});
    }
    if (Phase==EPhase::Installed) return Architect::MatchesInstalled(S,Parts,Words(Offer.Piece),Offer.AcrossMm);
    return Architect::Anchors(S,Parts,Installed ? Words(Offer.Piece) : Architect::Id{},Offer.AcrossMm)==HomeSpan::Block::Clear;
}
}
