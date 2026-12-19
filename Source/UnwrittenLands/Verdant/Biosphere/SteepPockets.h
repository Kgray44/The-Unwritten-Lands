#pragma once
#include "BankStand.h"
#include "../Arbor/Escarpment.h"

namespace Verdant::Biosphere::Woodland
{
// A51 optical/physical feasibility only. Optional second frontier on a
// fresh forest, after the entire immutable bank solve. Keep the old edition
// and all other wooded slopes on their original geometry and grades.
// No use of the A31 vertical exception or ordinary shed seats here.
class SteepPockets
{
public:
    using Id=BankStand::Id;
    using Permit=BankStand::Permit;
    static constexpr unsigned Revision=1;
    static constexpr double Guard=BankStand::Reserve;
    struct Tree
    {
        Belt::Row Row;
        double Grade,Relief,Clearance;
    };
    struct Stats
    {
        unsigned Tested{},Suitable{},CrownVeto{},SoilVeto{},Clusters{},Singles{},Busy{};
    };

    // One possibility per occupied adult. Try an upslope seed shadow of
    // five consecutive cells, never a chain of previously admitted A51.
    // Borrow the exact parent and stream lifetimes. All prior discs stand.
    bool Begin(const Permit& key,const World& w,const BeltMix& deck,const BankStand& bank,
               Id artRevision,bool wholeSet)
    {
        if (Used || !wholeSet || !artRevision || !key.Fresh || !key.Complete ||
            !Terra::Woodland::Supported(w)) return Stop();
        const auto stream=bank.Resolve(key,w);
        if (!stream || BankStand::ParentStamp(deck.Rows())!=key.Parents) return Stop();
        Used=true;
        Key=key;ArtRevision=artRevision;Land=&w;Bank=&bank;
        Parents=deck.Rows();
        RootCount=Parents.size()+stream->size();
        if (RootCount>Belt::MaxRows) return Stop();
        Index.assign(Side*Side,0u);
        Grants.reserve(Belt::MaxRows);
        Poses.reserve(Belt::MaxRows-RootCount);
        for (const auto& p:Parents) if (!Hold(p.Tree)) return Stop();
        for (const auto& p:*stream) if (!Hold(p.Row.Tree)) return Stop();
        Seed=Coast::Scramble(key.Producer^key.Digest^key.ScatterSeed^0x1fe591e7u);
        return true;
    }
    // clear confirms completely uncut original faces over the entire
    // crown, dry geology and active gameplay reservations, or nullopt
    // on missing coverage. A 25 cm or stitched patch is never accepted.
    template<class Clear>
    bool Step(const Permit& key,const World& w,Id artRevision,unsigned budget,const Clear& clear)
    {
        if (!budget || !Current(key,w,artRevision)) return Stop();
        while (budget-- && Cursor<Parents.size())
        {
            const auto& a=Parents[Cursor++].Tree;
            if (TreeArt::Find(a.Form)->Intent!=TreeArt::Collision::ExistingProxy) continue;
            const int i=int(a.Id&65535u)-1-N,j=int((a.Id>>16)&65535u)-1-N;
            const auto src=w.At(a.X,a.Y);
            if (!src || !Usable(*src)) return Stop();
            if (src->ElevationM>74. || src->ChannelM<13. || src->CoastM<10.) continue;
            const double phase=w.Field.Noise(a.X,a.Y,31.,Seed^0xb52ea59fu);
            if (phase<-.25 || Coast::Unit(Seed,i,j,53400)>.43+.45*phase) continue;
            const double aim=std::atan2(-src->NormalY,-src->NormalX);
            const double theta=aim+1.5*(Coast::Unit(Seed,i,j,53401)-.5);
            const auto mark=Poses.size();
            // Disperse along the uphill contour and preserve view-independent
            // openings on exposed cliffs and at the upper tree line.
            for (int k=-2;k<=2;++k)
            {
                const double along=3.35+.90*Coast::Unit(Seed,i,j,53402+k+2);
                const double across=1.91*k;
                const int u=i+int(std::round(along*std::cos(theta)-across*std::sin(theta)));
                const int v=j+int(std::round(along*std::sin(theta)+across*std::cos(theta)));
                if (u< -N || v< -N || u>=N || v>=N || Index[Cell(u,v)]) continue;
                if (!Try(w,u,v,clear)) return Stop();
            }
            if (Poses.size()==mark+1)
            {
                const auto& p=Poses.back().Row.Tree;
                Index[Cell(int(p.Id&65535u)-1-N,int((p.Id>>16)&65535u)-1-N)]=0;
                Poses.pop_back();
                Grants.pop_back();
                ++Counts.Singles;
            }
            else if (Poses.size()>mark) ++Counts.Clusters;
        }
        return Current(key,w,artRevision);
    }
    const Stats& Tally() const {return Counts;}
    bool Ready() const {return Used && !Failed && Cursor==Parents.size();}
    std::optional<std::span<const Tree>> Resolve(const Permit& key,const World& w,Id artRevision) const
    {
        if (!Ready() || !Current(key,w,artRevision)) return {};
        return std::span<const Tree>(Poses);
    }
    // This list excludes the adults and bank trees. Require the matching
    // escrow for the three new A51 meshes and an explicit post-pack
    // certificate of the current full-disc, dry, soil and collision holds.
    template<class Proof>
    bool CheckPacked(const Permit& key,const World& w,Id revision,
                     std::span<const BankStand::Mounted> mounts,const Proof& confirmed) const
    {
        const auto rows=Resolve(key,w,revision);
        if (!rows || rows->size()!=mounts.size()) return false;
        for (std::size_t n=0;n<mounts.size();++n)
        {
            const auto& q=(*rows)[n];
            const auto& m=mounts[n];
            if (!BankStand::Aligned(q.Row.Tree,m)) return false;
            const std::optional<bool> vote=confirmed(q,m);
            if (!vote.value_or(false)) return false;
        }
        return Current(key,w,revision);
    }
private:
    static constexpr int N=Wildwood::Limit,Side=2*N;
    static unsigned Cell(int i,int j){return unsigned((j+N)*Side+i+N);}
    struct Disc {double X,Y,R;};
    std::vector<Disc> Grants;
    std::vector<unsigned> Index;
    std::vector<Tree> Poses;
    std::span<const Belt::Row> Parents;
    const World* Land=nullptr;
    const BankStand* Bank=nullptr;
    Permit Key{};
    Id ArtRevision=0;
    bool Used=false,Failed=false;
    std::size_t Cursor=0,RootCount=0;
    unsigned Seed=0;
    Stats Counts{};
    bool Stop(){Failed=true;return false;}
    bool Current(const Permit& key,const World& w,Id rev) const
    {
        return Used && !Failed && key==Key && &w==Land && ArtRevision==rev && Bank->Resolve(key,w) &&
            Grants.size()==RootCount+Poses.size();
    }
    bool Hold(const Stem& p)
    {
        auto& slot=Index[Cell(int(p.Id&65535u)-1-N,int((p.Id>>16)&65535u)-1-N)];
        if (slot || Grants.size()>=Belt::MaxRows) return false;
        Grants.push_back({p.X,p.Y,TreeArt::Find(p.Form)->CrownM*p.Scale});
        slot=unsigned(Grants.size());
        return true;
    }
    template<class Clear>
    bool Try(const World& w,int i,int j,const Clear& clear)
    {
        ++Counts.Tested;
        const auto [x,y,rank]=Wildwood::Scatter(Key.ScatterSeed,i,j);
        const auto& art=Arbor::Escarpment::Spire;
        const double size=.001*std::round(900.+160.*Coast::Unit(Seed,i,j,53420));
        const double crown=art.CrownM*size+Guard,root=art.RootM*size+Guard;
        const auto s=w.At(x,y);
        if (!s || !Usable(*s)) return false;
        if (s->ChannelM<18.+crown || s->CoastM<12.+crown || s->ElevationM<5. ||
            s->ElevationM>79. || s->Soil<.45 || s->Bedrock>.41 || s->Exposure>.70 ||
            s->Moisture<.19 || s->Moisture>.78 || s->Substrate!=Terra::Cover::Soil ||
            std::hypot(x,y)<=6.71+crown || (x>=-crown && x<=68.+crown && std::abs(y)<=3.55+crown) ||
            (x>=43.-crown && x<=61.+crown && y>=-crown && y<=7.+crown)) return true;
        const auto base=Terra::Woodland::Footprint(w,x,y,root);
        const auto upper=Terra::Woodland::Footprint(w,x,y,crown);
        if (!base || !upper || base->Grade<=Belt::SlopeLimit || upper->Grade>art.MaxGrade ||
            std::max(base->Above,base->Below)>art.ReliefM*size ||
            art.ClearanceM*size-upper->Above-Guard<1.92) return true;
        ++Counts.Suitable;
        // Even the maximum 4.4 + 2.91 m scaled pair plus reserve fits in
        // this neighbourhood. No tip, vertical or optical exemption.
        for (int v=std::max(-N,j-3);v<=std::min(N-1,j+3);++v)
        for (int u=std::max(-N,i-3);u<=std::min(N-1,i+3);++u)
        {
            const auto at=Index[Cell(u,v)];
            if (!at) continue;
            const auto& d=Grants[at-1];
            if (std::hypot(x-d.X,y-d.Y)<=d.R+crown+.075) {++Counts.CrownVeto;return true;}
        }
        const auto region=Ecoregions::Sample(w,x,y,*s);
        if (!region) return false;
        const auto p=Ecoregions::Regional::Pressure(w,x,y,*s,*region);
        if (!p) return false;
        if (p->Open>.60 || rank>.30+.42*p->Enclosure+.34*p->Evergreen+.15*p->Lee)
            {++Counts.SoilVeto;return true;}
        const std::optional<bool> ok=clear(x,y,root,crown);
        if (!ok) return false;
        if (!*ok) {++Counts.Busy;return true;}
        const Id id=(Id(Key.Seed)<<32)|(Id(j+N+1)<<16)|Id(i+N+1);
        const Stem tree{id,art.Code,x,y,base->Z,size,360.*Coast::Unit(Seed,i,j,53421)};
        if (!Hold(tree)) return false;
        Poses.push_back({{tree,{s->Exposure,Unit(.21+.62*p->Mature+.2*rank)},false,true},
                         upper->Grade,std::max(base->Above,base->Below),art.ClearanceM*size-upper->Above-Guard});
        return true;
    }
};
}
