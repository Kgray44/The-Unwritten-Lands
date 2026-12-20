#pragma once
#include "ProvinceFlow.h"
#include "ProvinceDrops.h"
#include "ProvinceBar.h"
#include "ProvincePlucking.h"
#include <atomic>

namespace Terra::Province
{
// One immutable terrain for a fresh chart. All mesh vertices, contacts,
// fields and river sections use island metres. Build off the frame path.
// Movement, edits, collision admission, live stages and saves stay with Core.
namespace Flush { class Hydro; }
class Ground
{
    friend class Flush::Hydro;
    Detail::Grid Terrain;
    Detail::Network Water;
    Budget Cost{};
    std::uint32_t Number=0;
    std::uint64_t Id=0,Layout=0;
    bool Ready=false;

    static bool Same(const Detail::Chart& a,const Detail::Chart& b)
    {
        if (a.Seed!=b.Seed || a.Main!=b.Main || a.Left!=b.Left || a.Right!=b.Right ||
            a.Start!=b.Start) return false;
        for (size_t i=0;i<a.Peaks.size();++i)
        {
            const auto& u=a.Peaks[i];const auto& v=b.Peaks[i];
            if (u.Centre!=v.Centre || u.HeightM!=v.HeightM || u.RadiusM!=v.RadiusM ||
                u.PlateauM!=v.PlateauM) return false;
        }
        for (size_t i=0;i<a.Districts.size();++i)
        {
            const auto& u=a.Districts[i];const auto& v=b.Districts[i];
            if (u.Centre!=v.Centre || u.RadiusM!=v.RadiusM || u.Family!=v.Family) return false;
        }
        return true;
    }
    void Sign()
    {
        Id=Layout;
        const auto add=[&](std::uint64_t v){Id=(Id^v)*1099511628211ull;};
        add(Producer);
        if (Water.Form.Revision) add(Water.Form.Revision);
        if (Water.FallsRevision)
        {
            add(0x46414c4cu);add(Water.FallsRevision);
            for (int r=0;r<3;++r)
            {
                const auto& f=Water.Drops[r];
                add(f.Upper);add(f.Lower);add(f.Pool);add(f.Tail);
                add(Water.Springs[r].Centre);add(Water.Springs[r].Exit);
            }
        }
        if (!Water.Line[3].empty())
        {
            add(0x42415232u);add(Water.Bar.Split);add(Water.Bar.Rejoin);add(Water.Bar.Hand>0);
        }
        for (int i=0;i<Width*Width;++i)
        {
            const auto& n=Terrain[i];
            add(std::uint32_t(n.Mm)|(std::uint64_t(n.Area)<<32));
            add(std::uint16_t(n.CoastDm)|(std::uint64_t(n.LooseMm)<<16)|
                (std::uint64_t(n.TalusMm)<<32)|(std::uint64_t(n.Hard)<<48)|(std::uint64_t(n.To)<<56));
            add(n.Soil|(unsigned(n.Rock)<<8)|(unsigned(n.Damp)<<16)|(unsigned(n.Exposure)<<24));
        }
        const auto mm=[&](double z){add(std::uint64_t(std::llround(z*1000.)));};
        for (const auto& arm:Water.Line)
        {
            if (arm.empty()) continue;
            add(arm.size());
            for (const auto& p:arm)
            {
                mm(p.X);mm(p.Y);mm(p.StageM);mm(p.HalfWidthM);mm(p.DepthM);mm(p.AlongM);
                if (Water.Form.Revision) {mm(p.LeftM);mm(p.RightM);}
                add(p.AreaM2);
            }
        }
    }
public:
    Ground()=default;
    Ground(const Ground&)=delete;
    Ground& operator=(const Ground&)=delete;
    Ground(Ground&&)=default;
    Ground& operator=(Ground&&)=default;
    bool Valid() const {return Ready && Id && !Water.Bins.empty();}
    std::uint32_t Seed() const {return Number;}
    std::uint64_t ChartSignature() const {return Layout;}
    std::uint64_t Digest() const {return Id;}
    const Budget& Stats() const {return Cost;}
    std::span<const Station> Course(int r) const
    {
        if (!Valid() || r<0 || r>3) return {};
        return Water.Line[r];
    }
    std::optional<GravelBar> Bar() const
    {
        if (!Valid() || Water.Line[3].empty()) return {};
        return Water.Bar;
    }
    std::optional<Fall> Drop(int r) const
    {
        if (!Valid() || !Water.FallsRevision || r<0 || r>2) return {};
        return Water.Drops[r];
    }
    std::optional<Spring> Headwater(int r) const
    {
        if (!Valid() || !Water.FallsRevision || r<0 || r>2) return {};
        return Water.Springs[r];
    }
    int Junction(int arm) const {return Valid() && arm>=1 && arm<=2 ? Water.Join[arm]:-1;}
    const MouthForm& Estuary() const {return Water.Form;}
    int Mouth() const {return Valid()?Water.Mouth:-1;}
    std::optional<Triangle> Face(double x,double y) const
    {
        if (!Valid() || !Detail::Inside(x,y)) return {};
        return Terrain.Face(x,y);
    }
    std::optional<Support> Footprint(double x,double y,double r) const
    {
        if (!Valid()) return {};
        auto disc=Terrain.Disc(x,y,r);
        if (disc) disc->MinBankM=Water.Clearance(x,y,r);
        return disc;
    }
    // Channel terminal only. AreaM2 is this terminal's contribution,
    // including its own square metre, before any station accumulation.
    // Sample().Reach remains the nearest geometric axis for all sites.
    struct Inlet {int Reach,Index;std::uint32_t AreaM2;};
    std::optional<Inlet> Terminal(int x,int y) const
    {
        if (!Valid() || !Detail::Inside(x,y)) return {};
        const auto& v=Terrain[Detail::Key(x,y)];
        if (v.To!=Detail::Channel) return {};
        const auto a=Water.Project(x,y).Receiving();
        return Inlet{a.Reach,a.StationIndex,v.Area};
    }
    // Receiving signed 1 m edge. Terminals and outside samples have no
    // outgoing dry edge. Follow Course for channel stations, not this path.
    std::optional<std::array<int,2>> Receiver(int x,int y) const
    {
        if (!Valid() || !Detail::Inside(x,y)) return {};
        const int k=Detail::Key(x,y);
        const int to=Terrain[k].To;
        if (to<1 || to>6) return {};
        const int next=k+Detail::Edges[to-1];
        return std::array<int,2>{next%Width-Half,next/Width-Half};
    }
    std::optional<Site> Sample(double x,double y) const
    {
        const auto face=Face(x,y);
        if (!face) return {};
        const auto& t=*face;
        const int k=Detail::Key(t.X,t.Y);
        const int ids[]={k,k+t.Step,k+t.Step*Width};
        const double u=t.Step*(x-t.X),v=t.Step*(y-t.Y);
        const double weights[]={1.-u-v,u,v};
        const double east=(t.B-t.A)*t.Step,north=(t.C-t.A)*t.Step;
        const double length=std::sqrt(1.+east*east+north*north);
        Site s{};
        s.X=x;s.Y=y;s.ElevationM=t.Height(x,y);
        s.Grade=std::sqrt(east*east+north*north);
        s.NormalX=-east/length;s.NormalY=-north/length;s.NormalZ=1./length;
        double dx=0.,dy=0.;
        for (int i=0;i<3;++i)
        {
            const double w=weights[i];
            if (w<=0.) continue;
            const int h=ids[i];
            const auto& n=Terrain[h];
            const auto z=[&](int d){return Terrain.Z(h+d);};
            const double l=z(h%Width?-1:0),r=z(h%Width<Width-1?1:0);
            const double b=z(h>=Width?-Width:0),a=z(h<Width*(Width-1)?Width:0);
            dx+=.5*w*(r-l);dy+=.5*w*(a-b);
            s.CurvaturePerM+=w*(l+r+b+a-4.*z(0));
            s.LandscapeGrade+=.5*w*std::sqrt((r-l)*(r-l)+(a-b)*(a-b));
            s.AreaM2+=w*n.Area;
            s.Drainage+=w*Detail::Convergence(n.Area);
            s.SedimentM+=w*.001*n.LooseMm;
            s.TalusM+=w*.001*n.TalusMm;
            s.CoastM+=w*.1*n.CoastDm;
            s.Hardness+=w*Detail::Unit(n.Hard);
            s.Bedrock+=w*Detail::Unit(n.Rock);
            s.Soil+=w*Detail::Unit(n.Soil);
            s.Exposure+=w*Detail::Unit(n.Exposure);
            s.Moisture+=w*Detail::Unit(n.Damp);
        }
        s.SmoothZ=1./std::sqrt(1.+dx*dx+dy*dy);
        s.SmoothX=-dx*s.SmoothZ;s.SmoothY=-dy*s.SmoothZ;
        s.Solar=std::clamp(.83*s.SmoothZ-.55*s.SmoothY,0.,1.);
        const auto network=Water.Project(x,y);
        const auto& p=network.Nearest();
        s.Reach=p.Reach;s.ChannelM=p.Distance;s.BankM=network.Margin();
        s.AlongM=p.Along;s.CrossM=p.Side;s.HalfWidthM=p.Radius;s.StageM=p.Stage;
        return s;
    }
    std::optional<Site> At(int x,int y) const {return Sample(x,y);}

private:
    template<unsigned Glacial=0,bool Tide=false>
    static Ground Generate(std::uint32_t seed,const Verdant::Province::Chart& chart,bool variable,bool falls=false,bool bar=false,
                           const std::atomic_bool* cancel=nullptr,Plucking::Ledger* scars=nullptr)
    {
        const auto stopped=[cancel]{return cancel && cancel->load(std::memory_order_relaxed);};
        Ground g;
        if (stopped() || seed!=chart.Seed || !Same(chart,Verdant::Province::Make(seed)) || !g.Water.Build(chart,variable,Tide)) return {};
        g.Number=seed;
        g.Layout=chart.Signature();
        Detail::Relief relief{chart,g.Water,{seed,Half,175.}};
        if (variable && !Detail::Estuary(g.Water,relief)) return {};
        if (falls && !Detail::Headwaters(g.Water,relief)) return {};
        relief.Landing=relief.StartLevel();
        relief.Glacial=Glacial;
        g.Terrain.Allocate();
        for (int y=-Half;y<=Half;++y)
        {
            if (stopped()) return {};
            for (int x=-Half;x<=Half;++x)
                if (!relief.Sample(x,y,g.Terrain[Detail::Key(x,y)])) return {};
        }
        Detail::Routing flow;
        if (!flow.Drain(g.Terrain,g.Cost)) return {};
        if (stopped()) return {};
        flow.Erode(g.Terrain,chart,g.Cost);
        if (stopped() || !flow.Drain(g.Terrain,g.Cost)) return {};
        if (bar && (!Detail::InciseBar(g.Water,chart,g.Terrain) ||
                    !flow.Drain(g.Terrain,g.Cost))) return {};
        if (scars && (!cancel || !Plucking::Develop(g.Terrain,g.Water,chart,*scars,*cancel))) return {};
        if (stopped() || !Detail::Fields(g.Terrain,g.Water,g.Cost) || stopped()) return {};
        g.Cost.ResidentBytes=g.Terrain.Bytes()+g.Water.Bytes();
        g.Sign();
        if constexpr (Glacial) g.Id=(g.Id^(Glacial==2?Stoss::SpurRevision:Stoss::Revision))*1099511628211ull;
        if constexpr (Tide) g.Id=(g.Id^0x54494431u)*1099511628211ull;
        if (scars) g.Id=(g.Id^Plucking::Revision)*1099511628211ull;
        g.Ready=true;
        const auto start=g.Footprint(chart.Start.X,chart.Start.Y,8.);
        if (!start || start->MaxGrade>.25 || start->ElevationM-start->DropM<2. ||
            start->MinBankM<=0. || start->MinCoastM<=0.) return {};
        return g;
    }
public:
    static Ground Build(std::uint32_t seed,const Verdant::Province::Chart& chart)
    {
        return Generate(seed,chart,false);
    }
    static Ground BuildBar(std::uint32_t seed,const Verdant::Province::Chart& chart)
    {
        return Generate(seed,chart,true,true,true);
    }
    // Explicit fresh worlds only. A failed bar is not a request to
    // regenerate as a single channel or to change an older recipe.
    static Ground BuildStoss(std::uint32_t seed,const Verdant::Province::Chart& chart,bool bar)
    {
        return Generate<1>(seed,chart,true,true,bar);
    }
    static Ground BuildTide(std::uint32_t seed,const Verdant::Province::Chart& chart,bool bar,bool glacial)
    {
        return glacial?Generate<1,true>(seed,chart,true,true,bar)
                      :Generate<0,true>(seed,chart,true,true,bar);
    }
    static Ground BuildSpur(std::uint32_t seed,const Verdant::Province::Chart& chart,bool bar,bool tide)
    {
        return tide?Generate<2,true>(seed,chart,true,true,bar)
                   :Generate<2,false>(seed,chart,true,true,bar);
    }
    static Ground SurveySpur(std::uint32_t seed,const Verdant::Province::Chart& chart,const std::atomic_bool& cancel)
    {
        return Generate<2,true>(seed,chart,true,true,false,&cancel);
    }
    static Ground SurveyPluck(std::uint32_t seed,const Verdant::Province::Chart& chart,
                              const std::atomic_bool& cancel,Plucking::Ledger& receipts)
    {
        Plucking::Ledger draft{};
        auto g=Generate<2,true>(seed,chart,true,true,false,&cancel,&draft);
        receipts=g.Valid()?draft:Plucking::Ledger{};
        return g;
    }
    static Ground BuildFalls(std::uint32_t seed,const Verdant::Province::Chart& chart)
    {
        return Generate(seed,chart,true,true);
    }
    static Ground BuildEstuary(std::uint32_t seed,const Verdant::Province::Chart& chart)
    {
        return Generate(seed,chart,true);
    }
};
}
