#pragma once

#include "Home.h"
#include "../Horizon.h"
#include "../Homestead/HomeRules.h"
#include "../Homestead/HomeFrame.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"

namespace Hearth
{
// Optional guide for the existing builder ghost, one side per deliberate
// selection. Neither a reservation nor a placement. Recompute after each
// accepted piece. Leave free placement and manual rotation available.
inline bool SuggestChair(const AHorizonController& PC,const UHomestead& H,FGuid TableId,
                         FGuid FireId,unsigned Side,FHomePiece& Ghost)
{
    if (!IsInGameThread() || Side>=2 || !PC.IsLocalController() || PC.GetWorld()!=H.GetWorld() ||
        !H.CollisionReady() || !UHomeBuilder::Offers(EHomeKind::Chair)) return false;
    const auto* Builder=PC.FindComponentByClass<UHomeBuilder>();
    if (!Builder || Builder->CatalogAccess()!=EHomeBlock::None) return false;
    const auto& L=H.State();
    const auto* Table=L.Find(TableId);
    const auto* Fire=L.Find(FireId);
    if (!Table || Table->Kind!=EHomeKind::Table || !Fire || Fire->Kind!=EHomeKind::Fire) return false;
    auto Foot=[](const FHomePiece& P)
    {
        const auto B=HomeRules::Bounds(P.Kind);
        const auto F=P.Facing().Vector();
        return Box{P.At.X,P.At.Y,B.X,B.Y,F.X,F.Y};
    };
    PairPreview Pair;
    const auto Size=HomeRules::Bounds(EHomeKind::Chair);
    if (!ByTheFire(Foot(*Table),Foot(*Fire),Table->Turn,Size.X,Size.Y,Pair)) return false;
    FHomeRequest R;
    R.World=L.World;
    R.Serial=L.Serial;
    R.Kind=EHomeKind::Chair;
    R.Turn=uint8(Pair.Turns[Side]);
    R.Aim=FVector(Pair.Chairs[Side].X,Pair.Chairs[Side].Y,Table->At.Z);
    FHomePiece Fit;
    if (!H.Propose(PC,R,Fit).IsEmpty() || FMath::Abs(Fit.At.Z-Table->At.Z)>4.) return false;
    Ghost=Fit;
    return true;
}

// Game thread only. Borrow the host and live Traverse/Embodiment probes
// for this call. Walk must exclude the moved piece's OLD collider and the
// two tested walkers, retain every other blocker and verify the landing.
// Hand tests the proposed pose, using HomeRules::Height for the real table.
template<class Probes>
struct RoomChecks
{
    const UHomestead& Homes;
    Probes& Live;
    Access CheckSeat(const Links<FGuid>& Room,const FHomeTarget& T)
    {
        return Approach<EHomeKind>(Homes,Room,T,Homes.Island().GetActorLocation(),HomeRules::Bounds,Live);
    }
};

template<class Probes>
FHomePreview PreviewChair(UHomeBuilder& Builder,const UHomestead& Homes,const Links<FGuid>& Room,Probes& Live)
{
    auto D=Builder.Placement();
    if (D.Block==EHomeBlock::None && D.Kind==EHomeKind::Chair && Room.Seat(D.Moving)>=0)
    {
        const auto Plan=Moving<EHomeKind>(Homes,Room,D,Homes.Island().GetActorLocation(),HomeRules::Bounds,Live);
        if (!Plan.Ready())
        {
            D.Block=EHomeBlock::InvalidPlacement;
            D.Reason=UTF8_TO_TCHAR(Guidance(Plan.Why));
        }
    }
    return D;
}

template<class Probes>
Obstacle ConfirmChair(UHomeBuilder& Builder,const UHomestead& Homes,const Links<FGuid>& Room,
                      const FHomePreview& Painted,Probes& Live)
{
    return Confirm<EHomeKind>(Builder,Homes,Room,Painted,Homes.Island().GetActorLocation(),HomeRules::Bounds,Live);
}

// Main exposes the fire as Homestead Use but HomeIntent has no Fire verb.
// Never treat Unsupported as general permission. Only expose this exact
// standalone light switch after the shared input owner wins a fresh edge.
// Homestead owns LightLimit, collision, state, crackle and illumination.
inline bool CanLight(AHorizonController& PC,UHomestead& Homes,const Links<FGuid>& Room,
                     const FHomeTarget& Seen)
{
    if (!IsInGameThread() || !Room.Valid() || PC.GetNetMode()!=NM_Standalone ||
        !PC.HasAuthority() || !PC.IsLocalController() || !PC.GetCharacter() ||
        PC.GetViewTarget()!=PC.GetPawn() || Homes.GetWorld()!=PC.GetWorld() ||
        !Homes.CollisionReady() || Room.World!=Homes.State().World ||
        !UHomeBuilder::Offers(EHomeKind::Fire)) return false;
    const auto* Builder=PC.FindComponentByClass<UHomeBuilder>();
    if (!Builder || Builder->View().Open || Builder->CatalogAccess()!=EHomeBlock::None) return false;
    const auto T=Builder->Inspect();
    if (!HomeIntent::SameTarget(Seen,T) || T.Id!=Room.Fire || T.World!=Room.World ||
        T.Serial!=Homes.State().Serial || T.Kind!=EHomeKind::Fire || T.Active ||
        T.UseBlock!=EHomeBlock::Unsupported || T.Verb!=EHomeVerb::None ||
        T.Walker.Get()!=PC.GetCharacter() || HomeIntent::Reach(T.DistanceCm,true,false)!=EHomeBlock::None)
        return false;
    FVector Aim;
    const auto* Hit=HomeFrame::Trace(PC,Aim);
    const auto* Piece=Homes.State().Find(T.Id);
    if (!IsValid(Hit) || !Piece || Hit->Piece!=*Piece || Aim.ContainsNaN()) return false;
    FHitResult Sight;
    const auto Eye=PC.GetCharacter()->GetPawnViewLocation();
    return !Eye.ContainsNaN() && HomeIntent::Reach(FVector::Distance(Eye,Aim),true,false)==EHomeBlock::None &&
        (!PC.GetWorld()->LineTraceSingleByChannel(Sight,Eye,Aim,ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(HearthLight),false,PC.GetPawn())) || Sight.GetActor()==Hit);
}

inline FHomeReply Light(AHorizonController& PC,UHomestead& Homes,const Links<FGuid>& Room,
                        const FHomeTarget& Seen)
{
    if (!CanLight(PC,Homes,Room,Seen)) return {};
    FHomeRequest R;
    R.World=Seen.World;
    R.Serial=Seen.Serial;
    R.Target=Seen.Id;
    R.Kind=EHomeKind::Fire;
    R.Action=EHomeAction::Use;
    const auto Why=Homes.Apply(PC,R,UHomestead::Host());
    if (!Why.IsEmpty()) return {EHomeOutcome::Rejected,EHomeBlock::HostRejected,Why};
    return {EHomeOutcome::Accepted,EHomeBlock::None,{}};
}
}
