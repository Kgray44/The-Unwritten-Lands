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
struct Panel
{
    Links<Guid> Room{};
    int Serial{};
    Setting Placement{};
    std::array<Thread,(Across+1)*(Down+1)> Samples{};

    template<class Id,class Ledger>
    bool Current(const Links<Id>& Live,const Ledger& H,const Setting& Accepted) const
    {
        return Live.Valid() && H.World==Live.World && H.Serial>0 && H.Serial==Serial &&
            Room==RecordLinks(Live) && Placement==Accepted && H.Find(Live.Window);
    }
};

// Evaluate Tailor's actual local folds, hem and breeze. Draw compresses
// width towards the right stay, without stretching the approved UVs.
// Local positions can be used directly by the window assembly.
template<class Drape,class Tag,class Id,class Ledger>
bool Weave(const Drape& Cloth,const Tag& Label,const Links<Id>& Room,const Ledger& H,
           const Setting& P,const Placed& Fitment,Panel& Out)
{
    if (!Room.Valid() || Room.World!=H.World || H.Serial<=0 || !H.Find(Room.Window) ||
        ToGuid(Room.Site)!=ToGuid(Label.Hung.Site) || ToGuid(Room.Window)!=P.Base) return false;
    const auto& Window=*H.Find(Room.Window);
    const auto& B=Fitment.Foot;
    const auto& Rail=Cloth.Rail;
    if (!P.Item || Label.Made.Item!=P.Item || P.How!=Mount::Rod ||
        ToGuid(Window.Id)!=P.Base || ToGuid(Label.Hung.Window)!=P.Base ||
        Label.Hung.Rod!=Rail.Anchor || Cloth.Shape!=Label.Shape ||
        Label.Hung.ReverseFace!=Cloth.ReverseFace || !Valid(B) ||
        !(std::abs(Fitment.Top-Window.At.Z-Rail.HeightCm)<.001 &&
          std::abs(Fitment.Top-Fitment.Bottom-Cloth.Shape.Length/10.)<.001)) return false;
    // A correct ID can still describe a previous transform. Recover the
    // fixed end from the proposed footprint and compare it with this rod.
    const auto Axis=Window.Facing().Vector();
    const double Angle=P.Angle*std::numbers::pi/180.;
    const double C=std::cos(Angle), Sn=std::sin(Angle);
    const double Span=Rail.SpanMm/20.;
    const auto FixedEnd=Window.Point(Rail.OutCm+P.At.X-Sn*Span,
        Rail.CenterCm+P.At.Y+C*Span,Rail.HeightCm);
    if (!(std::abs(B.Cos-(Axis.X*C-Axis.Y*Sn))<1.e-6 &&
          std::abs(B.Sin-(Axis.Y*C+Axis.X*Sn))<1.e-6 &&
          Distance(Offset(B,0.,B.HalfY),{FixedEnd.X,FixedEnd.Y})<.001)) return false;
    Panel Next{RecordLinks(Room),H.Serial,P};
    for (int Row=0;Row<=Down;++Row)
    for (int Column=0;Column<=Across;++Column)
    {
        const double U=double(Column)/Across,V=double(Row)/Down;
        const auto Sample=Window.Local(Cloth.Point(Window,U,V));
        const double Fold=Sample.X-Rail.OutCm;
        if (!(std::abs(Fold)<=B.HalfX && std::isfinite(Sample.Z))) return false;
        const auto World=Offset(B,Fold,(2.*U-1.)*B.HalfY);
        const auto Here=Local({Window.At.X,Window.At.Y,1.,1.,Axis.X,Axis.Y},World);
        if (!Valid(Here)) return false;
        Next.Samples[Row*(Across+1)+Column]={Here.X,Here.Y,Sample.Z,Cloth.ReverseFace ? 1.-U : U,V};
    }
    Out=Next;
    return true;
}
}
