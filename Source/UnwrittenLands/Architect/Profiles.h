#pragma once
#include "Formwork.h"
#include <numbers>
#include <cmath>

namespace Architect::Profiles
{
using namespace Formwork;
// Each block has two corresponding quadrilateral faces. Keep one address
// per bay on the curve so a drawing can pin or replace an individual part.
struct Vertex
{
    double X,Y,Z;
    bool operator==(const Vertex&) const = default;
};
struct BlockMesh
{
    unsigned Index;
    std::array<Vertex,8> Vertices;
};
enum class Profile { Tower, Arch, Spiral };
struct Sweep
{
    Profile Type;
    int Inner,Outer,Height;
    unsigned Count;
    int Rise=0;
    unsigned PerTurn=0;
};
inline std::optional<std::vector<BlockMesh>> Draw(Sweep P)
{
    if (P.Inner<=0 || P.Inner>=P.Outer || P.Outer>500000 || P.Height<=0 || P.Height>500000 ||
        P.Count<3 || P.Count>Limit || P.Type<Profile::Tower || P.Type>Profile::Spiral) return {};
    const bool Stair=P.Type==Profile::Spiral,Arch=P.Type==Profile::Arch;
    if (Stair && (P.PerTurn<4 || P.PerTurn>Limit || P.Rise<=0 || P.Rise>500000 ||
        P.Rise<int(P.Count) || (P.Count>P.PerTurn && P.Height>=P.Rise*int(P.PerTurn)/int(P.Count)))) return {};
    if (!Stair && (P.Rise || P.PerTurn)) return {};
    const unsigned Segments=Stair ? P.PerTurn : P.Count;
    const double Step=std::numbers::pi*(Arch ? 1. : 2.)/Segments;
    auto At=[&](unsigned I,int Radius,int Z)
    {
        const double Angle=Step*(Arch ? I : I%Segments);
        const double X=Radius*std::cos(Angle);
        const double Y=Arch && I==Segments ? 0. : Radius*std::sin(Angle);
        return Arch ? Vertex{X,double(Z),Y} : Vertex{X,Y,double(Z)};
    };
    std::vector<BlockMesh> Out;
    Out.reserve(P.Count);
    for (unsigned I=0;I<P.Count;++I)
    {
        const int Top=Stair ? int(std::lround(double(I+1)*P.Rise/P.Count)) : P.Height;
        const int Bottom=Top-P.Height;
        Out.push_back({I,{At(I,P.Inner,Bottom),At(I,P.Outer,Bottom),At(I+1,P.Outer,Bottom),At(I+1,P.Inner,Bottom),
                          At(I,P.Inner,Top),At(I,P.Outer,Top),At(I+1,P.Outer,Top),At(I+1,P.Inner,Top)}});
    }
    return Out;
}
struct Stairs
{
    double Going=0;
    int NarrowestRise=0,TallestRise=0,Headroom=0;
};
inline std::optional<Stairs> Walk(Sweep P,int WalkRadius,int Ceiling)
{
    if (P.Type!=Profile::Spiral || WalkRadius<P.Inner || WalkRadius>P.Outer ||
        Ceiling<=0 || Ceiling>500000) return {};
    const auto Shape=Draw(P);
    if (!Shape) return {};
    Stairs S{2.*WalkRadius*std::sin(std::numbers::pi/P.PerTurn),P.Rise,0,Ceiling};
    int Previous=0;
    for (const auto& B : *Shape)
    {
        const int Top=int(B.Vertices[4].Z);
        S.NarrowestRise=std::min(S.NarrowestRise,Top-Previous);
        S.TallestRise=std::max(S.TallestRise,Top-Previous);
        const unsigned Above=B.Index+P.PerTurn;
        const int Under=Above<P.Count ? int((*Shape)[Above].Vertices[0].Z) : Ceiling;
        S.Headroom=std::min(S.Headroom,std::min(Under,Ceiling)-Top);
        Previous=Top;
    }
    return S;
}

// Roof planes in the same local frame, clipped to the shared footprint.
// An unresolved coplanar or point contact is not presented as a valley.
struct Plane { double X,Y,Z; double At(double U,double V) const {return X*U+Y*V+Z;} };
struct Seam { Vertex High,Low; };
inline std::optional<Seam> Intersection(Plane A,Plane B,Solid Footprint)
{
    if (!Footprint.Valid()) return {};
    const double X=A.X-B.X,Y=A.Y-B.Y,C=A.Z-B.Z;
    if (!std::isfinite(X+Y+C) || std::hypot(X,Y)<1e-9) return {};
    std::array<Vertex,2> Ends{};
    unsigned Count=0;
    auto AddEnd=[&](double U,double V)
    {
        const double Z=A.At(U,V);
        if (!std::isfinite(U+V+Z) || U<Footprint.Lo[0] || U>Footprint.Hi[0] ||
            V<Footprint.Lo[1] || V>Footprint.Hi[1] || Z<Footprint.Lo[2] || Z>Footprint.Hi[2]) return;
        if (Count==2 || (Count && std::hypot(U-Ends[0].X,V-Ends[0].Y)<1e-6)) return;
        Ends[Count++]={U,V,Z};
    };
    if (std::abs(Y)>1e-9) for (double U : {Footprint.Lo[0],Footprint.Hi[0]}) AddEnd(U,-(C+X*U)/Y);
    if (std::abs(X)>1e-9) for (double V : {Footprint.Lo[1],Footprint.Hi[1]}) AddEnd(-(C+Y*V)/X,V);
    if (Count!=2) return {};
    if (Ends[0].Z<Ends[1].Z) std::swap(Ends[0],Ends[1]);
    return Seam{Ends[0],Ends[1]};
}

// A dimensioned drawing only. No inventory IDs or live connections are
// copied. Resolve the two endpoints, pier rights and clearance separately.
struct Crossing
{
    std::vector<int> Stations;
    std::vector<Solid> Deck;
    std::vector<Solid> Supports;
};
inline std::optional<Crossing> Span(int Length,int ClearWidth,int Preferred,int Depth,int Post,int Drop)
{
    if (Length<=0 || Length>400000 || ClearWidth<=0 || ClearWidth>400000 || Preferred<=0 ||
        Preferred>400000 || Depth<=0 || Depth>50000 || Post<=0 || Post>50000 || Drop<=0 || Drop>400000) return {};
    const int N=(Length+Preferred-1)/Preferred;
    if (N>128 || Length/N<Post) return {};
    Crossing Drawing;
    for (int I=0;I<=N;++I)
    {
        const int X=Length*I/N;
        if (I) Drawing.Deck.push_back({{Drawing.Stations.back(),-Post,-Depth},{X,ClearWidth+Post,0}});
        Drawing.Stations.push_back(X);
        for (int Y : {-Post,ClearWidth})
            Drawing.Supports.push_back({{X-Post/2,Y,-Depth-Drop},{X-Post/2+Post,Y+Post,-Depth}});
    }
    return Drawing;
}
}
