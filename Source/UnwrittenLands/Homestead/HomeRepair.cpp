#include "HomeRepair.h"
#include "HomeRules.h"
#include "../Horizon.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

FString UHomestead::CheckRepair(const AHorizonController& PC,const FHomeOffer& Offer,FHomePiece& Out,TOptional<FVector>* Obstruction) const
{
    if (!IsInGameThread() || !Repair || !GetOwner()->HasAuthority() || PC.GetWorld()!=GetWorld() ||
        !PC.GetCharacter() || !PC.GetCharacter()->GetCharacterMovement()->IsMovingOnGround() ||
        !CollisionReady() || Island().IsShowcase() || !PC.IsLocalController() || GetWorld()->GetNetMode()!=NM_Standalone ||
        Ledger.Serial<=0 || uint64(Ledger.Serial)!=Offer.Site.HomeSerial || !HomeRepair::Check(Ledger,Offer,HomeRepair::EPhase::BeforeFit))
        return TEXT("Inspect the bay and both supports again");
    if (Ledger.Pieces.Num()>=FMath::Min(Capacity,HomePhysics::MaxPieces)) return TEXT("This island is full");
    Out={};
    Out.Id=Offer.Piece;
    Out.Builder=Offer.Builder;
    Out.Kind=EHomeKind::Beam;
    Out.Base=HomeRepair::Guid(Offer.Site.Masonry);
    Out.MemberMm=HomeRepair::Size(Offer.Site.Stock);
    Out.Socket=uint8(Offer.Site.Socket);
    Out.AcrossMm=Offer.AcrossMm;
    Out.SeatDropMm=HomeSpan::BearingHeight-Offer.Site.Seats.Left.Top;
    return CheckPlacement(PC,Out,Obstruction);
}

FString UHomestead::FitRepair(const AHorizonController& PC,const FHomeOffer& Offer,const FHomePiece& Seen)
{
    FHomePiece P;
    if (auto Why=CheckRepair(PC,Offer,P); !Why.IsEmpty()) return Why;
    if (P!=Seen) return TEXT("The seat moved. Check both ends");
    FHomeLedger Next=Ledger;
    Next.Pieces.Add(P);
    TArray<uint8> Before,After;
    if (!HomeRepair::Check(Next,Offer,HomeRepair::EPhase::Installed) || !EncodeHome(Ledger,Before) || !EncodeHome(Next,After))
        return TEXT("Keep the timber loose until the home can be saved");
    FString Why;
    const auto Host=Repair;
    if (!Host->Publish(PC,Offer,Before,After,Why))
        return Why.IsEmpty() ? FString(TEXT("Repair pending. Check the delivery receipt")) : Why;
    // Already durable. A missing actor is a recovery case, never another
    // spend. Refresh retries the missing realization on Homestead's tick.
    Replace(MoveTemp(Next));
    if (!CollisionReady())
    {
        Dirty=true;
        return TEXT("Saved. Waiting for the fitted beam to appear");
    }
    Dirty=false;
    return {};
}
