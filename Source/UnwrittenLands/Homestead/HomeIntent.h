#pragma once

#include <cstdint>

// Private native adapter. Never serialize these choices or use labels as verbs.
enum class EHomeVerb : std::uint8_t { None, Sit, Stand, Open, Close, TurnOn, TurnOff };
enum class EHomeAlignment : std::uint8_t { Auto, Free, Socket };
enum class EHomeBlock : std::uint8_t
{
    None, Unavailable, Remote, Busy, NoTarget, TooFar, Obstructed, Occupied,
    AlignSeat, LightLimit, Protected, Stale, Unsupported, InvalidPlacement, HostRejected
};
enum class EHomeOutcome : std::uint8_t { Rejected, ConfirmRemoval, Accepted };

namespace HomeIntent
{
constexpr double UseCm=220.;
constexpr double EditCm=520.;

constexpr EHomeBlock Reach(double DistanceCm,bool Clear,bool Edit)
{
    if (!(DistanceCm>=0. && DistanceCm<=(Edit ? EditCm : UseCm))) return EHomeBlock::TooFar;
    return Clear ? EHomeBlock::None : EHomeBlock::Obstructed;
}

constexpr EHomeBlock Permission(bool Authority,bool Host,bool Shared)
{
    if (!Authority || !Host) return Shared ? EHomeBlock::Remote : EHomeBlock::Protected;
    return EHomeBlock::None;
}

template<class T> constexpr bool ChairProvider=requires(const T& Layer)
{
    Layer.SeatedWeight();
    &T::OccupiedChair;
};

template<class Kind> constexpr EHomeVerb Verb(Kind K,bool Active,bool ChairReady,bool Seated)
{
    if (K==Kind::Door) return Active ? EHomeVerb::Close : EHomeVerb::Open;
    if (K==Kind::Lantern) return Active ? EHomeVerb::TurnOff : EHomeVerb::TurnOn;
    if (K==Kind::Chair && ChairReady) return Seated ? EHomeVerb::Stand : EHomeVerb::Sit;
    return EHomeVerb::None;
}

template<class T> constexpr bool SameTarget(const T& Seen,const T& Now)
{
    return Seen.World.IsValid() && Seen.Id.IsValid() && Seen.Builder.IsValid() && Seen.Serial>0 &&
        Seen.World==Now.World && Seen.Serial==Now.Serial && Seen.Id==Now.Id && Seen.Kind==Now.Kind &&
        Seen.Shared==Now.Shared && Seen.Builder==Now.Builder && Seen.Active==Now.Active && Seen.Session==Now.Session &&
        Seen.Verb==Now.Verb && Seen.SeatStart==Now.SeatStart && Seen.Walker==Now.Walker;
}

template<class T> constexpr bool OwnSeat(const T& Use,const auto& Player,const auto& Id,double Start)
{
    return Player && Use.Action==1 && Use.Player==Player && Use.Id==Id && Use.Start==Start;
}

// A freestanding deck may also extend a footing. Other structural pieces
// retain their existing socket requirements, even in a free placement UI.
constexpr bool Allows(bool SnapKind,bool Deck,EHomeAlignment Mode)
{
    return Mode==EHomeAlignment::Auto || (Mode==EHomeAlignment::Socket && SnapKind) ||
        (Mode==EHomeAlignment::Free && (!SnapKind || Deck));
}

// Structural sockets belong to the parent bay, not the finished piece's
// facing. Floors and decks inherit the parent grain even on sideways joins.
template<class T> constexpr bool CanMarkSupport(const T& P)
{
    return P.Block==EHomeBlock::None && P.HasGhost && P.Snapped && P.Socket<4 &&
        P.Support.IsValid() && P.Support!=P.Moving;
}

struct FEdgePoint { double X,Y; };
constexpr FEdgePoint BayEdge(unsigned Side,double HalfX,double HalfY)
{
    switch (Side)
    {
    case 0: return {HalfX,0.};
    case 1: return {0.,HalfY};
    case 2: return {-HalfX,0.};
    default: return {0.,-HalfY}; // side 3, validated by CanMarkSupport
    }
}

// A roof can rest on either opposed wall pair or four columns. Prefer the
// eave side, then the next opposed pair. Never point at an isolated wall.
template<class T> constexpr const T* RoofSupport(unsigned Side,const T* const (&Walls)[4],
                                                const T* const (&Posts)[4])
{
    if (Side>=4) return nullptr;
    for (unsigned Offset=1;Offset<=2;++Offset)
    {
        const unsigned I=(Side+Offset)%4;
        if (Walls[I] && Walls[(I+2)%4]) return Walls[I];
    }
    return Posts[0] && Posts[1] && Posts[2] && Posts[3] ? Posts[Side] : nullptr;
}

template<class T> constexpr bool SameDraft(const T& Seen,const T& Now)
{
    return Seen.World.IsValid() && Seen.Serial>0 && Seen.World==Now.World &&
        Seen.Walker==Now.Walker && Seen.Session==Now.Session && Seen.Serial==Now.Serial &&
        Seen.Kind==Now.Kind && Seen.Moving==Now.Moving && Seen.Alignment==Now.Alignment &&
        Seen.Turn==Now.Turn;
}

template<class T> constexpr bool SamePreview(const T& Seen,const T& Now)
{
    return SameDraft(Seen,Now) && Seen.Snapped==Now.Snapped && Seen.Socket==Now.Socket &&
        Seen.Support==Now.Support && Seen.HasGhost && Now.HasGhost &&
        Seen.Block==EHomeBlock::None && Now.Block==EHomeBlock::None &&
        Seen.Transform.GetLocation().Equals(Now.Transform.GetLocation(),1.) &&
        Seen.Transform.GetRotation().Equals(Now.Transform.GetRotation(),.0001);
}

template<class T> constexpr bool Armed(const T& Pending,const T& Now,double Seconds,double Until)
{
    return Seconds<Until && Pending.EditBlock==EHomeBlock::None && Now.EditBlock==EHomeBlock::None &&
        SameTarget(Pending,Now);
}
}
