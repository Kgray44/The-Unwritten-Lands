#pragma once
#include "Verdant/Terra/ProvinceTransfer.h"
#include <cstdio>
#include <tuple>

namespace Terra::Province::Proof
{
// Read-only adapter to Core MakeTile. Process each interior vertex only
// once. The receiving tile re-reads its own external one-metre ring,
// including diagonal corners. No retained second drainage grid.
class Ledger
{
    using Crossing=std::tuple<int,int,std::uint32_t>;
    const Ground& Land;
    struct Row
    {
        std::uint64_t Local=0,In=0,Out=0,Sea=0,Channel=0;
        unsigned Nodes=0;
    };
    std::vector<Row> Rows;
    std::vector<Crossing> Departures,Arrivals;
    std::array<std::vector<std::uint64_t>,4> Stations;
    int Owner=-1,Last=-1;
    unsigned Corners=0;
    bool Good=true;
    static int Address(int x,int y)
    {
        const auto tile=[](int p){return std::min(Across-1,(p+Half)/Span);};
        return tile(x)+Across*tile(y);
    }
    static bool Area(double value)
    {
        return value>=0. && value<=Width*Width && value==std::floor(value);
    }
    bool Read(int x,int y,const Site& s)
    {
        if (Owner<0 || s.X!=x || s.Y!=y || !Area(s.AreaM2)) return false;
        if (Address(x,y)!=Owner) return true;
        const int k=Detail::Key(x,y);
        // MakeTile is row-major within each owner.
        if (k<=Last) return false;
        Last=k;
        auto& row=Rows[Owner];
        ++row.Nodes;
        const auto area=std::uint32_t(s.AreaM2);
        const auto next=Land.Receiver(x,y);
        if (next)
        {
            ++row.Local;
            const auto [i,j]=*next;
            const int dx=i-x,dy=j-y;
            if (!area || !Detail::Inside(i,j) || std::max(std::abs(dx),std::abs(dy))!=1 ||
                dx*dy>0) return false;
            const auto dest=Land.Face(i,j);
            if (!dest || !(s.ElevationM>dest->Height(i,j))) return false;
            const int owner=Address(i,j);
            if (owner!=Owner)
            {
                row.Out+=area;
                Corners+=unsigned(owner%Across!=Owner%Across && owner/Across!=Owner/Across);
                Departures.emplace_back(k,Detail::Key(i,j),area);
            }
            return true;
        }
        const auto end=Land.Terminal(x,y);
        if (!end)
        {
            row.Sea+=area;
            return s.ElevationM<=0.;
        }
        if (!area || end->AreaM2!=area || end->Reach<0 || end->Reach>3 ||
            end->Index<0 || end->Index>=int(Stations[end->Reach].size())) return false;
        ++row.Local;
        row.Channel+=area;
        Stations[end->Reach][end->Index]+=area;
        return true;
    }

public:
    explicit Ledger(const Ground& g):Land(g),Rows(Across*Across)
    {
        for (int r=0;r<4;++r) Stations[r].resize(g.Course(r).size());
    }

    struct View
    {
        Ledger& L;
        auto ChartSignature() const {return L.Land.ChartSignature();}
        auto Seed() const {return L.Land.Seed();}
        auto Digest() const {return L.Land.Digest();}
        bool Valid() const {return L.Land.Valid();}
        std::optional<Site> At(int x,int y) const
        {
            const auto s=L.Land.At(x,y);
            if (!s || !L.Read(x,y,*s)) L.Good=false;
            return s;
        }
    };

    View Open(int u,int v)
    {
        const int x0=u*Span,y0=v*Span;
        const int x1=x0+Span-1+(x0+Span==Half),y1=y0+Span-1+(y0+Span==Half);
        Owner=Address(x0,y0);
        Last=-1;
        const auto admit=[&](int x,int y){
            if (!Detail::Inside(x,y)) return;
            const auto dest=Land.Receiver(x,y);
            if (!dest || Address((*dest)[0],(*dest)[1])!=Owner) return;
            const auto s=Land.At(x,y);
            if (!s || !Area(s->AreaM2) || !s->AreaM2) {Good=false;return;}
            const auto area=std::uint32_t(s->AreaM2);
            Rows[Owner].In+=area;
            Arrivals.emplace_back(Detail::Key(x,y),Detail::Key((*dest)[0],(*dest)[1]),area);
        };
        for (int x=x0-1;x<=x1+1;++x) {admit(x,y0-1);admit(x,y1+1);}
        for (int y=y0;y<=y1;++y) {admit(x0-1,y);admit(x1+1,y);}
        return {*this};
    }

    bool Finish()
    {
        std::sort(Departures.begin(),Departures.end());
        std::sort(Arrivals.begin(),Arrivals.end());
        const bool match=Departures==Arrivals;
        unsigned broken=0,land=0;
        std::uint64_t river=0,sea=0;
        for (int i=0;i<Across*Across;++i)
        {
            const auto& r=Rows[i];
            const int w=Span+(i%Across==Across-1),h=Span+(i/Across==Across-1);
            if (r.Nodes!=unsigned(w*h) || r.Local+r.In!=r.Out+r.Channel+r.Sea)
            {
                if (broken<8) std::printf("DRAIN_FAIL u=%d v=%d nodes=%u delta=%lld\n",
                    i%Across-Across/2,i/Across-Across/2,r.Nodes,
                    static_cast<long long>(r.Local+r.In)-static_cast<long long>(r.Out+r.Channel+r.Sea));
                ++broken;
            }
            land+=unsigned(r.Local);river+=r.Channel;sea+=r.Sea;
        }
        const auto budget=Transfer::Route(Land,[](int,int,unsigned){return 0.;});
        const auto bar=Land.Bar();
        unsigned bad=0;
        if (budget) for (int r=0;r<3;++r)
        for (int j=0;j<int(Stations[r].size());++j)
        {
            const auto local=budget->Line[r][j].LocalM2;
            if (!r && bar && j>=bar->Split && j<=bar->Rejoin)
            {
                const int i=j-bar->Split;
                const auto pair=Transfer::Catchment(Land,i);
                if (!pair || pair->MainM2!=Stations[0][j] || pair->SideM2!=Stations[3][i] ||
                    pair->MainM2+pair->SideM2!=local) ++bad;
            }
            else if (local!=Stations[r][j]) ++bad;
        }
        std::printf("DRAIN owners=%zu broken=%u sent=%zu received=%zu same=%d diagonal=%u "
            "route=%d stationsFailed=%u reads=%d\n",Rows.size(),broken,Departures.size(),Arrivals.size(),
            int(match),Corners,int(bool(budget)),bad,int(Good));
        const auto& stats=Land.Stats();
        return Good && match && !broken && budget && !bad && land==stats.LandM2 &&
            river==stats.RiverM2 && sea==stats.SeaOutletM2;
    }
};
}
