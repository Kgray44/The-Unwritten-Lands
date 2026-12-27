#pragma once
#include "Architect/MillSeats.h"
#include "Continuum/Repair.h"
#include <cstdio>

// Dry reference bank only. A conservative straight exit corridor, plus
// sight segments against owner-provided kit boxes. No pawn, physics scene,
// rendering, terrain clearance, or camera rig is simulated by this probe.
namespace Approach
{
using namespace Architect;
struct Box { Point Centre,Half; };
using Solids=std::vector<Box>;

inline Solids Project(const Echoes::Room& Room,const Survey& S,const std::vector<Continuum::Piece>& Homes)
{
    Solids Out;
    for (const auto& M : Room.Pieces) if (M.Solid)
        Out.push_back({S.Datum.Local(M.Centre.X*1000.,M.Centre.Y*1000.,M.Centre.Z*1000.),
            {50.*M.Size.X,50.*M.Size.Y,50.*M.Size.Z}});
    // The pinned room is axis-aligned. Only the floor, four posts, repair
    // and patch occupy this bay. The old fire and tent are over 12 m away.
    for (const auto& P : Homes)
    {
        if (P.Base!=S.Masonry) continue;
        const Point At{P.At[0],P.At[1],P.At[2]};
        if (P.Kind==15)
            Out.push_back({{At.X,At.Y,At.Z+130.},{9.,9.,130.}});
        if (P.Kind==16)
            Out.push_back({{At.X,At.Y,At.Z+.05*S.Stock.Depth},
                           {.05*S.Stock.Width,.05*S.Stock.Length,.05*S.Stock.Depth}});
        if (P.Kind==10) for (const auto& Q : Patch(S.Stock.Depth+S.Seats.Left.Top-BearingHeight))
            Out.push_back({{At.X+Q.X,At.Y+Q.Y,At.Z+Q.Z},{Q.Width*.5,Q.HalfY(),Q.HalfZ()}});
    }
    return Out;
}

inline bool Visible(const Solids& Pieces,Point From,Point To,bool Diagnose=true)
{
    for (const auto& [C,H] : Pieces)
    {
        double Near=0.,Far=1.;
        const auto Clip=[&](double Start,double End,double Centre,double Radius)
        {
            if (std::abs(End-Start)<1.e-9) return std::abs(Start-Centre)<Radius;
            const double A=(Centre-Radius-Start)/(End-Start);
            const double B=(Centre+Radius-Start)/(End-Start);
            Near=std::max(Near,std::min(A,B));
            Far=std::min(Far,std::max(A,B));
            return Near<=Far;
        };
        if (Clip(From.X,To.X,C.X,H.X) && Clip(From.Y,To.Y,C.Y,H.Y) &&
            Clip(From.Z,To.Z,C.Z,H.Z) && Near<1.-1.e-7 && Far>1.e-7)
        {
            if (Diagnose) std::fprintf(stderr,"Sight from %.1f %.1f %.1f to %.1f %.1f %.1f blocked by %.1f %.1f %.1f\n",
                From.X,From.Y,From.Z,To.X,To.Y,To.Z,C.X,C.Y,C.Z);
            return false;
        }
    }
    return true;
}

// Standing footprint, 42 cm radius and 196 cm height as in Echoes.
// Sweep one axis-aligned segment through the level room, in centimetres.
inline bool Lane(const Solids& Pieces,double Floor,double X0,double Y0,double X1,double Y1)
{
    for (const auto& [C,H] : Pieces)
    {
        if (C.Z+H.Z<=Floor+1. || C.Z-H.Z>=Floor+196.) continue;
        const double X=std::clamp(C.X,X0,X1),Y=std::clamp(C.Y,Y0,Y1);
        if (std::hypot(std::max(0.,std::abs(C.X-X)-H.X),
                       std::max(0.,std::abs(Y-C.Y)-H.Y))<42.) return false;
    }
    return true;
}

inline bool CheckRoute(const Echoes::Room& Room,const Survey& S,const std::vector<Continuum::Piece>& Homes)
{
    if (S.Datum.Turn!=0 || S.Datum.Base!=Point{0.,0.,500.}) return false;
    auto Pieces=Project(Room,S,Homes);
    const auto Exit=[&](double Y){return Lane(Pieces,500.,-350.,Y,-30.,Y);};
    if (!Exit(0.) || Exit(110.) || !Lane(Pieces,500.,-30.,0.,-30.,90.) ||
        !Lane(Pieces,500.,-30.,90.,109.,90.)) return false;
    const Point Body{-65.,0.,660.},Shoulder{-124.,16.,682.},BehindLintel{-290.,0.,723.};
    const auto View=Inspect({S,{S.Stock}},S,9,[](Pose){return Block::Clear;});
    for (int Side : {-1,1})
    {
        const auto End=Side>0 ? View.Fit.Left : View.Fit.Right;
        const auto SeatFace=Side>0 ? S.Seats.Left : S.Seats.Right;
        // The original lean-to timber hides the far seat from the door.
        // Walk north of the gear to look under it. Never mark through it.
        if (Side<0 && Visible(Pieces,Body,S.Datum.Lip(Body,SeatFace,Side,End),false)) return false;
        const auto Walker=Side>0 ? Body : Point{109.,90.,660.};
        const auto Trailing=Side>0 ? Shoulder : Point{116.,130.,682.};
        for (Point Eye : {Walker,Trailing})
        {
            const auto Lip=S.Datum.Lip(Eye,SeatFace,Side,End);
            if (!Same(Lip,{163.,150.*Side,756.}) ||
                !Visible(Pieces,Eye,Lip) || !Visible(Pieces,Walker,Lip) ||
                Visible(Pieces,BehindLintel,Lip,false)) return false;
        }
    }
    Pieces.push_back({{-145.,0.,565.},{5.,12.,65.}});
    return !Exit(0.);
}
}
