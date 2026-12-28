#pragma once
#include "Profiles.h"
#include "../Homestead/HomePhysics.h"

namespace Architect::Panel
{
template<class Kind>
constexpr bool Board(Kind K) {return K==Kind::Wall || K==Kind::Window || K==Kind::Door;}

template<class Kind>
constexpr bool Exchange(Kind From,Kind To)
{
    return From!=To && Board(From) && Board(To);
}

// One existing camp panel. Reuse the same board set in the same socket.
// The opening's boards remain with the leaf or shutter. No new inventory,
// salvage or claim, including on removal. Never convert an installed member.
template<class Piece,class Kind>
bool Refit(Piece& Part,Kind To,unsigned Socket)
{
    if (!Exchange(Part.Kind,To) || Socket>=4 || Socket!=Part.Socket || Part.Finish>2 ||
        Part.Active || Part.Fitted() || !Part.Base.IsValid()) return false;
    Part.Kind=To;
    return true;
}

// Low segmented arch on the interior lintel. Use the same sweep as the
// freeform tool. Keep the moving rail and the full jamb opening untouched.
template<class Add>
void DoorArch(Add&& Emit)
{
    const auto Ring=Profiles::Draw({Profiles::Profile::Arch,690,770,20,13});
    if (!Ring) return;
    for (const auto& Piece : *Ring)
    {
        const auto& A=Piece.Vertices[0];
        const auto& B=Piece.Vertices[3];
        const double DY=(B.X-A.X)*.1,DZ=(B.Z-A.Z)*.036;
        Emit(Piece.Index,(A.X+B.X)*.05,227.+(A.Z+B.Z)*.018,
             std::hypot(DY,DZ),-std::atan2(DZ,DY));
    }
}

// Continuous header is the query-only closure above the board infill.
// Its local envelope must not encroach into the door/window opening.
struct Header { double CentreZ,Depth,Width,Height; };
inline constexpr Header TopHeader{253.,18.,322.,14.};

// Local millimetres. Cut the real infill between the returns, retaining
// the original full-height lintel and the 246 cm side boards. The sliding
// leaves and glass still have their own active collision in HomeAssembly.
template<class Kind,class Add>
void Boards(Kind K,Add&& Emit)
{
    if (!Board(K)) return;
    if (K==Kind::Wall) { Emit(0.,322.,0.,246.); return; }
    constexpr int OpeningTop=int(HomePhysics::DoorTop*10.);
    const int Half=K==Kind::Door ? int(HomePhysics::DoorHalf*10.) : 1020;
    const int Sill=K==Kind::Door ? 0 : 940;
    Formwork::Geometry Left;
    Left.reserve(4);
    const Formwork::Solid Aperture{{-70,-Half,Sill},{70,Half,OpeningTop}};
    const Formwork::Solid Frame{{-70,-1610,0},{70,1610,2600}};
    Formwork::Difference({{},Frame},Aperture,Left);
    for (const auto& Part : Left)
    {
        const auto& S=Part.Shape;
        const auto Top=std::min(2460,S.Hi[2]);
        Emit((S.Lo[1]+S.Hi[1])*.05,(S.Hi[1]-S.Lo[1])*.1,S.Lo[2]*.1,(Top-S.Lo[2])*.1);
    }
}
}
