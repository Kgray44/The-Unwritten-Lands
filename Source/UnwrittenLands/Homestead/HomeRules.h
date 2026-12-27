#pragma once
#include "Homestead.h"
#include "HomePhysics.h"
#include "HomeSpan.h"

namespace HomeRules
{
using K=EHomeKind;
// The small private Core trial has no raised chair, camera or machinery
// dependency. This only limits actions. Never filter the serialized ledger.
constexpr bool InCamp(K Kind)
{
    return Kind<=K::Roof || Kind==K::Chest;
}
constexpr K Cycle(K Current,bool Next,bool Camp)
{
    const int Count=int(K::Count);
    for (int I=0;I<Count;++I)
    {
        Current=K((int(Current)+Count+(Next ? 1 : -1))%Count);
        if (!Camp || InCamp(Current)) return Current;
    }
    return K::Lantern;
}
static_assert(Cycle(K::Roof,true,true)==K::Chest && Cycle(K::Lantern,false,true)==K::Chest &&
    Cycle(K::Chest,true,true)==K::Lantern && Cycle(K::Roof,true,false)==K::Floor);
inline bool Light(K V) { return V==K::Lantern || V==K::Fire; }
inline bool Panel(K V) { return V==K::Door || V==K::Wall || V==K::Window; }
inline bool Deck(K V)
{
    return V==K::Foundation || V==K::Floor || V==K::Deck || V==K::Bridge || V==K::Dock || V==K::Platform;
}
inline bool Extension(K V) { return V==K::Deck || V==K::Floor || V==K::Bridge || V==K::Dock; }
inline bool Edge(K V) { return Panel(V) || V==K::Rail || V==K::Stairs || Extension(V); }
inline bool Snap(K V) { return Edge(V) || V==K::Roof || V==K::Beam || V==K::Column; }
inline bool Top(K V) { return V==K::Lantern || V==K::Kettle || V==K::Vase || V==K::Frame; }
inline bool Packable(K V) { return Top(V) || V==K::Mat; }
inline bool Packed(const FHomePiece& P) { return Packable(P.Kind) && P.Socket==3 && P.Base.IsValid(); }
inline const FHomePiece* NearbyRest(const FHomeLedger& L,FVector Local,FVector Forward)
{
    for (const auto& Seat : L.Pieces)
    {
        if (Seat.Kind!=K::Chair && Seat.Kind!=K::Mat) continue;
        if (!UHomeBuilder::Offers(Seat.Kind) || Packed(Seat)) continue;
        const auto D=Seat.Local(Local);
        if ((Seat.Kind==K::Mat && HomePhysics::AtMat(D.X,D.Y,D.Z)) ||
            (Seat.Kind==K::Chair && HomePhysics::AtSeat(D.X,D.Y,D.Z,Forward|Seat.Facing().Vector())))
            return &Seat;
    }
    return nullptr;
}
inline bool Table(K V) { return V==K::Table || V==K::Bench; }
inline bool Post(K V) { return V==K::Platform || V==K::Dock || V==K::Deck || V==K::Foundation; }
inline double Height(K V) { return V==K::Bench ? 88. : 72.; }

// Half width/depth, lower face, upper face. One envelope serves foundation
// sampling, broad occupancy, placement keepouts and surface containment.
struct FBounds { double X,Y,Low,High; };
inline FBounds Bounds(K V)
{
    if (Deck(V)) return {180,180,-16,0};
    if (Panel(V)) return {9,161,0,260};
    switch(V)
    {
    case K::Tent: return {135,130,0,HomePhysics::TentRidge+5.};
    case K::Fire: return {58,58,0,52};
    case K::Mat: return {88,65,0,5};
    case K::Table: return {62,40,0,72};
    case K::Kettle: return {16,14,0,30};
    case K::Rail: return {7,161,0,98};
    case K::Stairs: return {90,76,-120,0};
    case K::Column: return {9,9,0,260};
    case K::Beam: return {9,162,0,20};
    case K::Roof: return {187,187,0,82};
    case K::Chair: return {27,27,0,94};
    case K::Bed: return {104,54,0,53};
    case K::Shelf: return {22,60,0,158};
    case K::Chest: return {30,53,0,55};
    case K::Vase: return {12,12,0,44};
    case K::Frame: return {10,26,0,40};
    case K::Bench: return {84,42,0,88};
    default: return {14,14,0,50};
    }
}
inline FBounds Bounds(const FHomePiece& P)
{
    if (P.Fitted()) return {P.MemberMm.X*.05,P.MemberMm.Y*.05,0.,P.MemberMm.Z*.1};
    auto Box=Bounds(P.Kind);
    if (P.Kind==K::Roof) Box.High+=P.CurbMm*.1;
    return Box;
}

inline int32 Curb(const FHomeLedger& L,FGuid Base)
{
    int32 Height=0;
    for (const auto& Other : L.Pieces)
        if (Other.Base==Base && Other.Fitted()) Height=FMath::Max(Height,Other.MemberMm.Z-Other.SeatDropMm);
    return Height;
}
// Deliberately coarse material classes. One unsupported floor can carry
// furnishings, but a second full storey needs an independently bearing bay.
inline HomePhysics::FBearing Bearing(K Kind)
{
    using HomePhysics::FBearing;
    if (Post(Kind)) return FBearing{-1,30,Kind==K::Foundation ? 240 : 155,true};
    if (Deck(Kind)) return FBearing{-1,25,60,false};
    if (Panel(Kind)) return FBearing{-1,15,0,false};
    if (Table(Kind)) return FBearing{-1,5,Kind==K::Bench ? 16 : 5,false};
    if (Kind==K::Chest) return FBearing{-1,5,4,false};
    if (Kind==K::Roof) return FBearing{-1,24,0,false};
    if (Kind==K::Beam || Kind==K::Column || Kind==K::Rail || Kind==K::Stairs)
        return FBearing{-1,7,0,false};
    return FBearing{-1,Packable(Kind) ? 1 : 4,0,false};
}

inline bool Supported(const FHomeLedger& L,const FHomePiece* Proposal=nullptr)
{
    if (L.Pieces.Num()>HomePhysics::MaxPieces) return false;
    std::array<HomePhysics::FBearing,HomePhysics::MaxPieces> Plan;
    int Count=L.Pieces.Num();
    int Slot=INDEX_NONE;
    TMap<FGuid,int32> Index;
    Index.Reserve(Count);
    for (int I=0;I<Count;++I) Index.Add(L.Pieces[I].Id,I);
    if (Proposal)
    {
        if (const auto* Existing=Index.Find(Proposal->Id)) Slot=*Existing;
        else Slot=Count++;
    }
    if (Count>HomePhysics::MaxPieces) return false;
    for (int I=0;I<Count;++I)
    {
        const auto& P=I==Slot ? *Proposal : L.Pieces[I];
        Plan[I]=Bearing(P.Kind);
        if (!P.Base.IsValid()) continue;
        const auto* Parent=Index.Find(P.Base);
        if (!Parent) return false;
        Plan[I].Parent=*Parent;
    }
    return HomePhysics::HoldsLoad(Plan,Count);
}

inline bool Holds(const FHomePiece& Support,const FHomePiece& Item)
{
    const auto A=Bounds(Support.Kind),B=Bounds(Item.Kind);
    for (double X : {-B.X,B.X}) for (double Y : {-B.Y,B.Y})
    {
        const auto V=Support.Local(Item.Point(X,Y,0.));
        if (FMath::Abs(V.X)>A.X-.25 || FMath::Abs(V.Y)>A.Y-.25) return false;
    }
    return true;
}

inline bool Braced(const FHomeLedger& L,const FHomePiece& P,FGuid Ignore={})
{
    if (P.Kind!=K::Roof && P.Kind!=K::Beam) return true;
    uint32 Panels=0,Posts=0;
    for (const auto& Other : L.Pieces)
    {
        if (Other.Id==Ignore || Other.Base!=P.Base) continue;
        if (Panel(Other.Kind)) Panels|=1u<<Other.Socket;
        if (Other.Kind==K::Column) Posts|=1u<<Other.Socket;
    }
    if (P.Kind==K::Roof) return HomeSpan::RoofHolds(Panels,Posts,P.CurbMm);
    return HomePhysics::BeamBearing(Posts,P.Socket);
}

inline void Attach(FHomePiece& P,const FHomePiece& Base)
{
    const K V=P.Kind;
    P.Turn=(Base.Turn+P.Socket*6)%24;
    const double D=Extension(V) ? 360. : V==K::Stairs ? 270. : V==K::Roof ? 0. : HomeSpan::Edge*.1;
    const double Z=V==K::Roof || V==K::Beam ? (HomeSpan::BearingHeight-P.SeatDropMm)*.1 : 0.;
    P.At=Base.At+P.Facing().RotateVector({D+P.AcrossMm*.1,V==K::Column ? HomeSpan::Edge*.1 : 0.,Z});
    if (V==K::Floor || V==K::Deck) P.Turn=Base.Turn; // common grain and equipment datum
}

// One two-bay installation. Its owner keeps both post IDs in the removal
// guard until disassembly. The reservation includes non-colliding equipment.
inline bool IntersectsRig(const FHomePiece& P,const FHomePiece& A,const FHomePiece& B)
{
    if (P.Id==A.Id || P.Id==B.Id || Packed(P)) return false;
    const auto Centre=(A.At+B.At)*.5;
    const auto D=Bounds(P);
    const double Bottom=Post(P.Kind) ? -235. : D.Low;
    if (P.At.Z+Bottom>=Centre.Z+HomePhysics::RigHeight || P.At.Z+D.High<=Centre.Z) return false;
    const auto X=A.Facing().Vector(),Y=P.Facing().Vector();
    return HomePhysics::Intersect({Centre.X,Centre.Y,HomePhysics::RigHalfX,HomePhysics::RigHalfY,X.X,X.Y},
        {P.At.X,P.At.Y,D.X,D.Y,Y.X,Y.Y});
}

inline bool Conflict(const FHomePiece& P,const FHomePiece& Other)
{
    if (P.Id.IsValid() && P.Id==Other.Id) return false;
    if (Packed(P) || Packed(Other)) return false;
    if (P.Base.IsValid() && P.Base==Other.Base)
    {
        if (P.Kind==K::Roof && Other.Kind==K::Roof) return true;
        // The four corner pads stop at the post edges. Only the surveyed
        // member in this bay can occupy the recess below this roof.
        if ((P.Kind==K::Roof && Other.Fitted() && P.CurbMm>=Other.MemberMm.Z-Other.SeatDropMm) ||
            (Other.Kind==K::Roof && P.Fitted() && Other.CurbMm>=P.MemberMm.Z-P.SeatDropMm)) return false;
        if (P.Socket==Other.Socket && ((Edge(P.Kind) && Edge(Other.Kind)) || (P.Kind==K::Column && Other.Kind==K::Column) ||
            (P.Kind==K::Beam && Other.Kind==K::Beam))) return true;
    }
    // Reserve the full door travel and stairwell even while open.
    auto A=Bounds(P), B=Bounds(Other);
    // Pier volume below a platform is reserved. Never bury a camp or another
    // structure even where a visual post is narrower than the deck.
    if (Post(P.Kind)) A.Low=(P.Kind==K::Dock || P.Kind==K::Deck) ? -235. : P.Kind==K::Platform ? -180. : -80.;
    if (Post(Other.Kind)) B.Low=(Other.Kind==K::Dock || Other.Kind==K::Deck) ? -235. : Other.Kind==K::Platform ? -180. : -80.;
    if (P.At.Z+A.Low>=Other.At.Z+B.High-.1 || Other.At.Z+B.Low>=P.At.Z+A.High-.1) return false;
    if (P.Kind==K::Roof && Other.Kind==K::Roof) A.X=A.Y=B.X=B.Y=180.;
    const auto AX=P.Facing().Vector(),BX=Other.Facing().Vector();
    return HomePhysics::Intersect({P.At.X,P.At.Y,A.X,A.Y,AX.X,AX.Y},
        {Other.At.X,Other.At.Y,B.X,B.Y,BX.X,BX.Y});
}
}
