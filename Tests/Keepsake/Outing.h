#pragma once
#include "Keepsake/FirstVisit.h"
#include "Keepsake/PageRecord.h"
#include "Keepsake/Reading.h"
#include "Landscape/Glade.h"
#include <cstdio>
#include <cstdlib>

#define EXPECT(...) do { if (!(__VA_ARGS__)) { std::fprintf(stderr,"line %d failed %s\n",__LINE__,#__VA_ARGS__); std::exit(1); } } while (false)

namespace Outing
{
using namespace Keepsake;
using Bytes = std::vector<std::uint8_t>;
constexpr Binding Book{91,7,2601,600};
constexpr std::array<Id,4> Leaves{610,620,630,640};
constexpr FirstVisit DayOne{500,701,1,1,600,Season::Spring};

// Real landscape sampler. Fixture registers a permitted loose bloom from
// this variant at site 500. It does not turn arbitrary scenery into loot.
inline Id Yarrow()
{
    const Coast::Field Field{31,512.,84.};
    for (int I = 0; I < 384; ++I)
    {
        const auto Site = Mosaic::TurfSite(Field.Seed,I,[&](double X,double Y)
        {
            return Coast::TerrainHeight(Field,7,X,Y);
        });
        for (int K : {2,3})
        {
            const auto Roll = [&](int J){return Coast::Unit(Field.Seed,I,0,990+J);};
            const auto Stem = Mosaic::GladeEdge(Field,Site.X,Site.Y,Site.H,.1,K,Roll(5+5*K),Roll(24+K));
            if (Stem.Tall && Stem.Kind == Mosaic::Herb::Yarrow) return 1 + 4*Id(I) + Id(K);
        }
    }
    return 0;
}

struct Host
{
    QM::MemberStack Stock{91,2060,1,85};
    QM::InstalledSet Album{91,2601,1};
    std::vector<QM::ItemHistory> Log;
    Memory Saved{};
    Flower Receipt{};

    Custody View() const { return {Stock,Album,Log,Leaves}; }
    Located Find() const { return Locate(Saved,Receipt,View()); }

    void Gather()
    {
        const auto Variant = Yarrow();
        EXPECT(Variant);
        // Synthetic registration and discovery. Real Quartermaster pickup,
        // then the selected pack's member projection for the book transaction.
        const QM::PackLimits Limit{1000,2000,{400,400,400},{400,400,400}};
        QM::PackGraph Ground{91,1,4};
        Ground.Nodes[0] = {500,0,{100,200,{100,100,100}},Limit,true};
        Ground.Nodes[1] = {2060,0,{100,200,{100,100,100}},Limit,true};
        Ground.Nodes[2] = {2301,500,{2,6,{80,40,8}}};
        Ground.Nodes[3] = {2302,500,{2,6,{80,40,8}}};
        for (Id Item : {2301,2302})
        {
            const auto Move = QM::MovePack(Ground,{91,Ground.Revision,Item,2060,true,true,true});
            EXPECT(Move.Status == QM::PackResult::Ready);
            Ground = Move.Graph;
            EXPECT(Ground.Nodes[QM::FindPack(Ground,Item)].Parent == 2060);
            Log.push_back({91,Item+1000,Item,85,Item-2290,500,Item+4000,7,QM::HistoryKind::Gathered});
            Stock.Members[Stock.Count++] = {{Item,Item+1000}};
        }
        Stock.Revision = Ground.Revision;
        Gathering Gathered{91,7,6301,85,Variant,{2301,3301},DayOne,true,true,true,true};
        auto Wrong = Gathered;
        Wrong.Member = {2302,3302};
        EXPECT(!RememberFlower(Wrong,Book,View(),Saved));
        Wrong = Gathered;
        Wrong.FirstEncounter = false;
        EXPECT(!RememberFlower(Wrong,Book,View(),Saved));
        Wrong = Gathered;
        Wrong.Permitted = false;
        EXPECT(!RememberFlower(Wrong,Book,View(),Saved));
        EXPECT(RememberFlower(Gathered,Book,View(),Saved));
        Receipt = Saved.Origin;
    }

    Request Ask(Id Op, Action Kind, Id Target=0) const
    {
        return {Op,Saved.Revision,7,2601,2301,Target,Kind};
    }

    // Fixture for Artisan's time and completion decision. A paused press
    // has no progress until resumed. No wall-clock dependency.
    Admission Admit(const Request& R, Id Tick) const
    {
        const Id Ready = R.Kind == Action::Resume ? Tick + 20 :
                         R.Kind == Action::Start ? Tick + 30 : Saved.ReadyAt;
        return {{true,true,true,true},500,1400+Log.size(),20+Log.size(),
                {R,91,801,Tick,Ready,true,R.Kind == Action::Mount && Tick >= Ready}};
    }

    Result Apply(const Request& R, const Admission& A, bool Fail=false)
    {
        return Propose(Saved,Receipt,View(),R,A,[&](const Proposal& P)
        {
            if (Fail) return false;
            Stock = P.Loose;
            Album = P.Book;
            Log.insert(Log.end(),P.Events.begin(),P.Events.begin()+P.Count);
            Saved = P.Next;
            return true;
        });
    }

    void Step(Id Op, Action Kind, Id Tick, Id Target=0)
    {
        const auto R = Ask(Op,Kind,Target);
        const auto A = Admit(R,Tick);
        EXPECT(Apply(R,A) == Result::Ready);
        const auto Before = Image();
        EXPECT(Apply(R,A) == Result::Replay && Before == Image());
        EXPECT(Find().Event && Find().Event->Item == 2301);
    }

    // Test-only framing around the existing authoritative records. No page
    // contents, picture IDs, clock override, peer or audience in this image.
    Bytes Image() const
    {
        Bytes Data;
        const auto Add = [&](const auto& Block){Data.insert(Data.end(),Block.begin(),Block.end());};
        Add(Encode(Saved));
        Add(QM::EncodeMemberStack(Stock));
        Add(QM::EncodeInstalledSet(Album));
        for (const auto& H : Log) Add(QM::EncodeItemHistory(H));
        return Data;
    }

    bool Load(std::span<const std::uint8_t> Data)
    {
        Host Temp;
        Temp.Receipt = Receipt;
        const auto Take = [&](std::size_t N)
        {
            if (Data.size() < N) return std::span<const std::uint8_t>{};
            auto Part = Data.first(N);
            Data = Data.subspan(N);
            return Part;
        };
        const auto Fragment = Take(PageRecord{}.size());
        if (!QM::DecodeMemberStack(Take(QM::MemberStackBytes),91,Temp.Stock) ||
            !QM::DecodeInstalledSet(Take(QM::InstalledSetBytes),91,Temp.Album)) return false;
        while (!Data.empty())
        {
            QM::ItemHistory H;
            if (Temp.Log.size() >= 512 || !QM::DecodeItemHistory(Take(QM::ItemHistoryBytes),91,H)) return false;
            Temp.Log.push_back(H);
        }
        if (!Restore(Fragment,Receipt,Temp.View(),Temp.Saved)) return false;
        *this = std::move(Temp);
        return true;
    }
};
}
