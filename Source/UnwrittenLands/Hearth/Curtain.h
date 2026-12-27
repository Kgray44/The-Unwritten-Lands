#pragma once

#include "Arrangement.h"

namespace Hearth
{
template<class Id>
Guid ToGuid(const Id& G) { return {G.A,G.B,G.C,G.D}; }

template<class Id>
Links<Guid> RecordLinks(const Links<Id>& L)
{
    return {ToGuid(L.World),ToGuid(L.Site),ToGuid(L.Door),ToGuid(L.Table),ToGuid(L.Window),
            ToGuid(L.Fire),{ToGuid(L.Chairs[0]),ToGuid(L.Chairs[1])}};
}

// Use an admitted Tailor::Hang result for this exact tag, rail and ledger.
// The measured rod supplies the parked width and available fold depth.
// Include the full permitted wind displacement in the owner's clearance.
template<class Drape>
Shape CurtainSize(const Drape& Cloth,double HalfDepthCm,double ParkedWidthCm)
{
    return {HalfDepthCm,Cloth.Rail.SpanMm/20.,Cloth.Shape.Length/10.,ParkedWidthCm*.5,false,true};
}

struct Thread
{
    double X{},Y{},Z{},U{},V{};
};
constexpr int Across=48, Down=6;
using Panel=std::array<Thread,(Across+1)*(Down+1)>;

// Evaluate Tailor's actual local folds, hem and breeze. Draw compresses
// width towards the right stay, without stretching the approved UVs.
// Local positions can be used directly by the window assembly.
template<class Drape,class Tag,class Piece>
bool Weave(const Drape& Cloth,const Tag& Label,const Piece& Window,
           const Setting& P,const Placed& Fitment,Panel& Out)
{
    const auto& B=Fitment.Foot;
    const auto& Rail=Cloth.Rail;
    if (!P.Item || Label.Made.Item!=P.Item || P.How!=Mount::Rod ||
        ToGuid(Window.Id)!=P.Base || ToGuid(Label.Hung.Window)!=P.Base ||
        Label.Hung.Rod!=Rail.Anchor || Cloth.Shape!=Label.Shape ||
        Label.Hung.ReverseFace!=Cloth.ReverseFace || !Valid(B) ||
        !(std::abs(Fitment.Top-Window.At.Z-Rail.HeightCm)<.001 &&
          std::abs(Fitment.Top-Fitment.Bottom-Cloth.Shape.Length/10.)<.001)) return false;
    Panel Next;
    for (int Row=0;Row<=Down;++Row)
    for (int Column=0;Column<=Across;++Column)
    {
        const double U=double(Column)/Across,V=double(Row)/Down;
        const auto Sample=Window.Local(Cloth.Point(Window,U,V));
        const double Fold=Sample.X-Rail.OutCm;
        if (!(std::abs(Fold)<=B.HalfX && std::isfinite(Sample.Z))) return false;
        const auto World=Offset(B,Fold,(2.*U-1.)*B.HalfY);
        const auto Axis=Window.Facing().Vector();
        const auto Here=Local({Window.At.X,Window.At.Y,1.,1.,Axis.X,Axis.Y},World);
        if (!Valid(Here)) return false;
        Next[Row*(Across+1)+Column]={Here.X,Here.Y,Sample.Z,Cloth.ReverseFace ? 1.-U : U,V};
    }
    Out=Next;
    return true;
}
}
