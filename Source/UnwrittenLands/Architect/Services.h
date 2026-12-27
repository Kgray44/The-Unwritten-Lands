#pragma once

#include "Formwork.h"
#include "../Engineering/FieldRig.h"

namespace Architect::Services
{
using namespace Formwork;
namespace Forge=Ingenuity::Forge;
namespace Field=Forge::Field;

// One level, identified structural surface in the drawing frame. Homestead
// still requires its live FRequest::Structure permit and contact survey.
// Reserve a straight withdrawal path from the -X service face. No mounting,
// wire changes or implicit permit, even when Ingenuity accepts the proposal.
struct StandSpace
{
    Solid Body,Withdrawal;
    Layer Bed;
};
inline std::optional<StandSpace> StandOn(const Geometry& G,Layer Bed,Corner Contact,
    int DrawOut,const Field::Rig& Rig,Field::Stamp Seen,Forge::Kind Type)
{
    if (DrawOut<1 || DrawOut>500000 || !Valid(G) ||
        std::find(Field::Stock.begin(),Field::Stock.end(),Type)==Field::Stock.end()) return {};
    for (int V : Contact) if (V < -500000 || V>500000) return {};
    const auto [X,Y,Z]=Contact;
    const auto H=Field::Half(Type);
    const int A=int(std::ceil(10.*H.X)),B=int(std::ceil(10.*H.Y));
    // HomeField::FResult::Sole sits 5 cm above the highest support.
    const int Top=Z+50+int(std::ceil(20.*H.Z));
    const Solid Body{{X-A,Y-B,Z},{X+A,Y+B,Top}};
    const Solid Path{{X-A-DrawOut,Y-B,Z},{X-A,Y+B,Top}};
    if (!Clear(G,Body) || !Clear(G,Path)) return {};
    const Solid Pad{{X-A,Y-B,Z-1},{X+A,Y+B,Z}};
    Key Supported=0;
    for (const auto& Part : G)
        if (Part.From==Bed && Part.Shape.Hi[2]==Z) Supported+=Common(Pad,Part.Shape).Volume();
    if (!Pad.Valid() || Supported!=Pad.Volume()) return {};
    Field::Plan Draft;
    const auto Reply=Rig.Prepare(Draft,Seen,Type,{X*.1,Y*.1,Z*.1+5.},0.,0);
    if (Reply.Status!=Field::Result::Available) return {};
    return StandSpace{Body,Path,Bed};
}

// Check a proposed basement against an externally surveyed clear volume,
// protected supports and water. Cut only the two nominated opposing walls.
// The exit envelope is caller-sized and must cross the *entire* room along Y.
// Earthworks supplies the void. There is no terrain mutation or spoil credit.
inline std::optional<Edit> ThroughCellar(const Geometry& Shell,Layer Front,Layer Back,
    Solid Void,Solid Route,std::span<const Solid> Protected)
{
    if (!Valid(Shell) || Front.Member==Back.Member || !Void.Valid() ||
        Common(Void,Route)!=Route || !Route.Valid() || Protected.size()>Limit) return {};
    for (const auto& Keep : Protected)
        if (!Keep.Valid() || Common(Keep,Void).Valid()) return {};
    const Solid* Near=nullptr;
    const Solid* Far=nullptr;
    for (const auto& F : Shell)
    {
        if (Common(F.Shape,Void)!=F.Shape) return {};
        const auto& Wall=F.Shape;
        if (F.From!=Front && F.From!=Back)
        {
            if (Common(Wall,Route).Valid()) return {};
            continue;
        }
        auto& Face=F.From==Front ? Near : Far;
        if (Face || Wall.Lo[2]!=Route.Lo[2] || Route.Hi[2]>=Wall.Hi[2] ||
            Route.Lo[0]<=Wall.Lo[0] || Route.Hi[0]>=Wall.Hi[0] ||
            Route.Lo[1]>=Wall.Lo[1] || Route.Hi[1]<=Wall.Hi[1]) return {};
        Face=&Wall;
    }
    if (!Near || !Far || Near->Hi[1]>=Far->Lo[1]) return {};
    const std::array Ends{Front,Back};
    return Cut(Shell,Route,Ends,Protected);
}
}
