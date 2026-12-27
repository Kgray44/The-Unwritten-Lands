#pragma once
#include "ArtisanRecords.h"
#include "PhysicalCraftHistory.h"
#include "../Driftwood/Hydrostatics.h"

namespace Artisan
{
// Resolve once on the authority at equip/transfer, invalidate on custody or
// seat change. A receipt alone is never permission to row.
struct PaddleGrip
{
    Quartermaster::ItemRef Member{};
    std::uint64_t World=0,GraphRevision=0,Rider=0,Canoe=0,Hands=0;
    bool operator==(const PaddleGrip&) const = default;
};

inline PaddleGrip FitPaddle(const PaddlePlan& P,const Quartermaster::ItemHistory& Blank,
    const Quartermaster::ItemHistory& Made,const Quartermaster::PackGraph& G,
    const PaddleGrip& Equipped,bool Authorized)
{
    using namespace Quartermaster;
    const auto& B=P.Source;
    const auto& R=P.Request;
    const auto& A=P.Geometry;
    if (!Authorized || !Equipped.Rider || !Equipped.Canoe || !Equipped.Hands ||
        Equipped.World!=G.World || Equipped.GraphRevision!=G.Revision || B.World!=G.World ||
        Equipped.Member!=ItemRef{Made.Item,Made.History} || !ValidPaddleRecord(P) ||
        !ValidItemHistory(Blank) || Blank.World!=G.World || Blank.Item!=B.Id ||
        ((Blank.Facts.Known&KnownLength) && Blank.Facts.LengthMm!=std::uint64_t(B.LengthMm)) ||
        ((Blank.Facts.Known&KnownMass) && Blank.Facts.MassGrams!=std::uint64_t(B.DryGrams+WaterGrams(B))) ||
        !ValidItemHistory(Made) || Made.World!=G.World || Made.Kind!=HistoryKind::Crafted ||
        Made.Item!=R.PaddleId || !Made.Context || Made.Count!=1 || Made.Sequence<=Blank.Sequence ||
        Made.Parents[0]!=ItemRef{Blank.Item,Blank.History} ||
        Equipped.Canoe==Equipped.Hands || Equipped.Canoe==Made.Item || Equipped.Canoe==R.OffcutId ||
        ((Made.Facts.Known&KnownLength) && Made.Facts.LengthMm!=std::uint64_t(B.LengthMm)) ||
        Made.Facts.MassGrams!=std::uint64_t(A.DryOutput+A.WaterOutput) ||
        ValidateGraph(G)!=PackResult::Ready || FindPack(G,B.Id)!=MaxPackNodes) return {};
    // Only the stock reach is currently supported: 200 mm below the blade
    // centre and 1200 mm to the top hand. Driftwood owns its blade proxy.
    if (B.LengthMm!=1400 || R.Shape!=DefaultPaddle(B)) return {};
    const auto Hull=FindPack(G,Equipped.Canoe);
    if (Hull==MaxPackNodes || G.Nodes[Hull].Container) return {};
    const auto N=FindPack(G,Made.Item);
    if (N==MaxPackNodes || G.Nodes[N].Parent!=Equipped.Hands || G.Nodes[N].Pinned ||
        G.Nodes[N].Container || SealedAncestor(G,Equipped.Hands)) return {};
    std::int64_t VolumeMm3=0;
    for (std::size_t I=0; I<R.Shape.Count; ++I)
    {
        const auto Part=R.Shape.Parts[I];
        VolumeMm3+=std::int64_t(Part.LengthMm)*Part.WidthMm*Part.DepthMm;
    }
    const auto Expected=Artisan::Detail::Physical(Made.Item,Equipped.Hands,A.DryOutput+A.WaterOutput,
        VolumeMm3,{B.LengthMm,R.Shape.Parts[0].WidthMm,25});
    return G.Nodes[N]==Expected ? Equipped : PaddleGrip{};
}

// Only for a seat selecting the crafted instance. Keep ordinary spare and
// other seats on their existing paths. Keep rider weight and lean when idle.
inline Driftwood::Stroke EquippedStroke(const PaddleGrip& Grip,const PaddleGrip& Current,
    Driftwood::Stroke Input)
{
    if (!Grip.Member.Item || Grip!=Current || !Input.riding)
        Input.age=-1.;
    return Input;
}
}
