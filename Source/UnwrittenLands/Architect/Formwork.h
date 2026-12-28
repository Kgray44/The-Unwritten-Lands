#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// Drafts only. Half-open solids in local millimetres. Each occupied region
// carries its source for an Artisan quote. No terrain, save, or stock writer.
namespace Architect::Formwork
{
using Key=std::uint64_t;
using Corner=std::array<int,3>;
struct Solid
{
    Corner Lo{},Hi{};
    bool operator==(const Solid&) const = default;
    bool Valid() const
    {
        for (int I=0;I<3;++I)
            if (Lo[I]<-500000 || Hi[I]>500000 || Lo[I]>=Hi[I]) return false;
        return true;
    }
    Key Volume() const
    {
        return Valid() ? Key(Hi[0]-Lo[0])*(Hi[1]-Lo[1])*(Hi[2]-Lo[2]) : 0;
    }
};
inline Solid Common(Solid A,const Solid& B)
{
    for (int I=0;I<3;++I)
    {
        A.Lo[I]=std::max(A.Lo[I],B.Lo[I]);
        A.Hi[I]=std::min(A.Hi[I],B.Hi[I]);
    }
    return A;
}
struct Layer
{
    Key Member=0,Revision=0,Material=0,Region=0;
    bool Pinned=false;
    bool operator==(const Layer&) const = default;
};
struct Fragment
{
    Layer From{};
    Solid Shape{};
    bool operator==(const Fragment&) const = default;
};
using Geometry=std::vector<Fragment>;
inline constexpr std::size_t Limit=512;
inline bool Valid(const Geometry& G)
{
    if (G.size()>Limit) return false;
    for (std::size_t I=0; I<G.size(); ++I)
    {
        const auto& L=G[I].From;
        if (!L.Member || !L.Revision || !L.Material || !L.Region || !G[I].Shape.Valid()) return false;
        for (std::size_t J=0; J<I; ++J)
        {
            if (G[J].From.Member==L.Member && G[J].From!=L) return false;
            if (Common(G[I].Shape,G[J].Shape).Valid()) return false;
        }
    }
    return true;
}
inline bool Clear(const Geometry& G,Solid Envelope)
{
    return Envelope.Valid() && std::none_of(G.begin(),G.end(),[&](const Fragment& F){
        return !F.Shape.Valid() || Common(F.Shape,Envelope).Valid();
    });
}
// Partition around the intersection into at most six disjoint slabs.
inline bool Difference(Fragment F,Solid Tool,Geometry& Into)
{
    const Solid Hit=Common(F.Shape,Tool);
    if (!Hit.Valid()) Into.push_back(F);
    else for (int I=0; I<3; ++I)
    {
        if (F.Shape.Lo[I]<Hit.Lo[I])
        {
            auto Slab=F;
            Slab.Shape.Hi[I]=Hit.Lo[I];
            Into.push_back(Slab);
            F.Shape.Lo[I]=Hit.Lo[I];
        }
        if (F.Shape.Hi[I]>Hit.Hi[I])
        {
            auto Slab=F;
            Slab.Shape.Lo[I]=Hit.Hi[I];
            Into.push_back(Slab);
            F.Shape.Hi[I]=Hit.Hi[I];
        }
    }
    return Into.size()<=Limit;
}
struct Edit
{
    Geometry Result,Changed;
    Key Volume() const
    {
        Key Sum=0;
        for (const auto& F : Changed) Sum+=F.Shape.Volume();
        return Sum;
    }
};
inline std::optional<Edit> Cut(const Geometry& G,Solid Tool,std::span<const Layer> Scope,
                               std::span<const Solid> KeepClear={})
{
    if (!Valid(G) || !Tool.Valid() || Scope.empty() || Scope.size()>Limit || KeepClear.size()>Limit) return {};
    for (const auto& Guard : KeepClear)
        if (!Guard.Valid() || Common(Guard,Tool).Valid()) return {};
    Edit E;
    for (const auto& F : G)
    {
        const Solid Hit=Common(F.Shape,Tool);
        if (Hit.Valid())
        {
            if (F.From.Pinned || std::find(Scope.begin(),Scope.end(),F.From)==Scope.end()) return {};
            E.Changed.push_back({F.From,Hit});
        }
        if (!Difference(F,Tool,E.Result)) return {};
    }
    return E;
}
inline std::optional<Edit> Add(const Geometry& G,Fragment New,std::span<const Solid> KeepClear={})
{
    if (!Valid(G) || !Valid({New}) || KeepClear.size()>Limit) return {};
    Edit E{G,{New}};
    for (const auto& F : G)
    {
        Geometry Remainder;
        for (auto Part : E.Changed)
            if (!Difference(Part,F.Shape,Remainder)) return {};
        E.Changed.swap(Remainder);
    }
    for (const auto& Guard : KeepClear) if (!Clear(E.Changed,Guard)) return {};
    if (G.size()+E.Changed.size()>Limit) return {};
    E.Result.insert(E.Result.end(),E.Changed.begin(),E.Changed.end());
    if (!Valid(E.Result)) return {};
    return E;
}

// Drag opposite exterior corners. A resize requires the intact previous
// wall shapes. Refuse to regenerate over a pinned joint or a hand-cut hole.
inline std::optional<Geometry> Room(Solid Outside,int Thickness,const std::array<Layer,4>& Edges,
                                    const Geometry& Previous={},const Geometry& Original={})
{
    if (!Outside.Valid() || Thickness<1 || Thickness>50000 || !Valid(Previous) || !Valid(Original) ||
        Previous.empty()!=Original.empty()) return {};
    const auto [X,Y,Z]=Outside.Lo;
    const auto [U,V,W]=Outside.Hi;
    const int T=Thickness;
    if (U-X<=2*T || V-Y<=2*T) return {};
    Geometry Next{
        {Edges[0],{{X,Y,Z},{U,Y+T,W}}},{Edges[1],{{U-T,Y+T,Z},{U,V-T,W}}},
        {Edges[2],{{X,V-T,Z},{U,V,W}}},{Edges[3],{{X,Y+T,Z},{X+T,V-T,W}}}
    };
    for (int I=0;I<4;++I)
    {
        for (int J=0;J<I;++J) if (Edges[I].Member==Edges[J].Member) return {};
        if (Previous.empty()) continue;
        if (Original.size()!=4 || Original[I].From!=Edges[I] ||
            std::find(Previous.begin(),Previous.end(),Original[I])==Previous.end() ||
            (Edges[I].Pinned && Next[I]!=Original[I])) return {};
    }
    for (const auto& F : Previous)
        if (std::find(Original.begin(),Original.end(),F)==Original.end()) Next.push_back(F);
    if (!Valid(Next)) return {};
    return Next;
}

// A rectangular tenon enters the near Y face of a single post.
inline std::optional<Edit> Mortise(const Geometry& G,Layer Post,Solid Tenon,int Play,int Cheek)
{
    if (!Tenon.Valid() || Play<0 || Play>1000 || Cheek<1 || Cheek>10000) return {};
    Solid Tool=Tenon;
    for (int I : {0,2}) {Tool.Lo[I]-=Play; Tool.Hi[I]+=Play;}
    for (const auto& P : G)
    {
        if (P.From!=Post || Tool.Lo[1]!=P.Shape.Lo[1] || Tool.Hi[1]>P.Shape.Hi[1]-Cheek) continue;
        for (int I : {0,2})
            if (Tool.Lo[I]<P.Shape.Lo[I]+Cheek || Tool.Hi[I]>P.Shape.Hi[I]-Cheek) return {};
        return Cut(G,Tool,{&Post,1});
    }
    return {};
}
}
