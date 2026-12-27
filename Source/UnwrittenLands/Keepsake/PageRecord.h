#pragma once
#include "SpringPage.h"

namespace Keepsake
{
// Optional world fragment only. Authenticate the generation and resolve the
// original admission independently before accepting the restored reference.
using PageRecord = std::array<std::uint8_t, 4 + 26*8 + 3>;

inline PageRecord Encode(const Memory& M)
{
    QM::RecordDetail::Writer<PageRecord{}.size()> W;
    W.Put(0x32504b55,4);
    const auto& G = M.Origin;
    const auto& F = G.First;
    const auto& L = M.Last;
    for (Id V : {G.Book.World,G.Book.Owner,G.Book.Album,G.Book.Press,G.Root.Item,G.Root.History,
                 G.Natural,G.Material,G.Variation,F.Place,F.Visit,F.Year,F.Day,F.Tick,
                 M.Revision,M.Job,M.Tick,M.ReadyAt,L.Operation,L.Revision,L.Actor,L.Album,L.Item,L.Target,
                 M.Current.Item,M.Current.History})
        W.Put(V);
    W.Put(static_cast<unsigned>(F.When),1);
    W.Put(static_cast<unsigned>(M.State),1);
    W.Put(static_cast<unsigned>(L.Kind),1);
    return W.Finish();
}

inline bool Restore(std::span<const std::uint8_t> Data, const Flower& Gather, const Custody& View,
                    Memory& Out)
{
    if (Data.size() != PageRecord{}.size()) return false;
    QM::RecordDetail::Reader R{Data};
    if (R.Get(4) != 0x32504b55) return false;
    Memory M;
    auto& G = M.Origin;
    G.Book = {R.Get(),R.Get(),R.Get(),R.Get()};
    G.Root = {R.Get(),R.Get()};
    G.Natural = R.Get();
    G.Material = R.Get();
    G.Variation = R.Get();
    G.First = {R.Get(),R.Get(),R.Get(),R.Get(),R.Get()};
    M.Revision = R.Get();
    M.Job = R.Get();
    M.Tick = R.Get();
    M.ReadyAt = R.Get();
    M.Last = {R.Get(),R.Get(),R.Get(),R.Get(),R.Get(),R.Get()};
    M.Current = {R.Get(),R.Get()};
    G.First.When = static_cast<Season>(R.Get(1));
    M.State = static_cast<Stage>(R.Get(1));
    M.Last.Kind = static_cast<Action>(R.Get(1));
    if (!R.Finish() || !Locate(M,Gather,View).Event) return false;
    Out = M;
    return true;
}
}
