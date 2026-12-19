#pragma once
#include "AdvanceGrowth.h"

namespace Verdant::Biosphere::Woodland
{
// Optional dry forest floor for a fresh, unedited 4 m stand. Resolve after
// the immutable regrowth, shrub and juvenile plans. Never evict, resample,
// or append to those plans. The owner still performs the full live Fit.
class DryShade
{
public:
    static constexpr unsigned Groups=8,Siblings=5,PerParent=8;
    static constexpr std::size_t MaxRows=Regeneration::MaxParents*PerParent;
    static constexpr double Gap=.035;
private:
    static_assert(MaxRows<2147483647 && Groups*Siblings<=64 && Wildwood::Limit*2<512);
    const AdvanceGrowth* Source=nullptr;
    std::uint64_t Token{};
    std::size_t Cursor{},Count{};
    bool Failed=false;
    static constexpr int Side=128;
    std::vector<Colonies::Link> Heads,Next;
    std::vector<Bud> Rows;

    friend class Brakes;
    // After Resolve only. The earlier plans keep even owner-vetoed sites.
    bool ClearFloor(const Regeneration& prior,const Thicket& brush,const AdvanceGrowth& young,
                    double x,double y,double edge) const
    {
        return Ready() && Source==&young && young.ClearFloor(prior,brush,x,y,edge) &&
               !Crowded(x,y,edge);
    }
    bool Stop(){Failed=true;return false;}
    static double Snap(double v){return .001*std::round(v*1000.);}
    static int Bin(double v){return int((v+512.)*.125);}
    bool Crowded(double x,double y,double r) const
    {
        const int u=Bin(x),v=Bin(y);
        for (int j=std::max(0,v-1);j<=std::min(Side-1,v+1);++j)
        for (int i=std::max(0,u-1);i<=std::min(Side-1,u+1);++i)
        for (int k=Heads[j*Side+i];k>=0;k=Next[k])
        {
            const auto& other=Rows[k];
            const double dx=x-other.X,dy=y-other.Y,d=r+other.RadiusM+Gap;
            if (dx*dx+dy*dy<=d*d) return true;
        }
        return false;
    }

    bool Family(const Canopy& trees,const World& w,const Regeneration& prior,const Thicket& brush,
                const AdvanceGrowth& young,const Stem& tree)
    {
        using Coast::Ramp;
        if (tree.Form/100!=1) return true;
        const auto soil=w.At(tree.X,tree.Y);
        if (!soil || !Usable(*soil)) return Stop();
        if (soil->Moisture>.57 || soil->ElevationM>86. || soil->Bedrock>.71) return true;
        const int u=int(tree.Id&65535u),v=int((tree.Id>>16)&65535u);
        const auto draw=[&](int k){return Coast::Unit(w.Field.Seed,u,v,23700+k);};
        const auto floor=trees.At(w,tree.X,tree.Y);
        if (!floor) return Stop();
        const double stand=w.Field.Noise(tree.X,tree.Y,26.,24100);
        const double bend=w.Field.Noise(tree.X,tree.Y,6.7,24101);
        const double aspect=soil->AspectRad.value_or(6.283185307*draw(0));
        const double axis=aspect+1.57+1.9*bend;
        const double pad=TreeArt::Find(tree.Form)->RootM*tree.Scale;
        // Offset short drifts along broken contours. Missing families leave
        // continuous duff. Recruitment is stronger near old canopy breaks.
        // Concentrate new growth where overlapping crowns have left a
        // continuous needle bed. Isolated edge trees get few or no drifts.
        const double nursery=Ramp(.29,.63,floor->Needles)*Ramp(.29,.64,floor->Duff)*
            Ramp(.115,.2,soil->Moisture)*(1.-Ramp(.30,.45,soil->Moisture));
        const double active=Unit(.63*nursery+.43*floor->Shade+.25*stand+.12*(tree.Form==103));
        const auto limit=Rows.size()+PerParent;
        for (unsigned g=0;g<Groups && Rows.size()<limit;++g)
        {
            const int n=8+int(g)*48;
            const double supply=Unit(.08+.82*nursery+.18*active+.11*bend-.024*g);
            if (draw(n)>supply) continue;
            const double bearing=axis+2.39996323*g+1.59*(draw(n+1)-.5);
            const double angle=axis+1.02*(draw(n+2)-.5);
            const double a=std::cos(angle),b=std::sin(angle);
            const double reach=pad+.43+draw(n+3)*1.59;
            const double cx=tree.X+reach*std::cos(bearing),cy=tree.Y+reach*std::sin(bearing);
            const double drift=draw(n+4),vigor=draw(n+5);
            unsigned recruits=0;
            for (unsigned k=0;k<Siblings && Rows.size()<limit;++k)
            {
                const int j=n+8+int(k)*8;
                const double t=(int(k)-2+.71*(draw(j)-.5))*.68;
                const double h=.19*t*t*bend+1.03*(draw(j+1)-.5);
                const double x=Snap(cx+t*a-h*b),y=Snap(cy+t*b+h*a);
                if (std::abs(x)>=477. || std::abs(y)>=477.) continue;
                const auto p=w.At(x,y);
                if (!p || !Usable(*p)) return Stop();
                if (p->ElevationM<3. || p->ElevationM>81. || p->CoastM<8. || p->ChannelM<18. ||
                    p->NormalZ<.91 || p->Moisture<.105 || p->Moisture>.44 || p->Bedrock>.58 ||
                    p->Soil<.28 || p->Exposure>.64 || p->Substrate==Terra::Cover::Scree ||
                    p->Substrate==Terra::Cover::Strand) continue;
                const double dry=Ramp(.105,.205,p->Moisture)*(1.-Ramp(.29,.44,p->Moisture));
                const double roll=draw(j+2);
                // Upper bound before the more expensive canopy read.
                if (roll>=dry) continue;
                const auto f=trees.At(w,x,y);
                if (!f) return Stop();
                if (f->Needles<=.24 || f->Duff<=.27 || f->Shade<=.10 || f->Sun<=.018) continue;
                const double humus=Ramp(.24,.49,f->Needles)*Ramp(.27,.54,f->Duff);
                const double light=Ramp(.018,.115,f->Sun)*Ramp(.10,.43,f->Shade);
                const double roots=Unit(.38+p->Soil-.36*p->Bedrock-.35*p->Exposure);
                const double pocket=w.Field.Noise(x,y,3.6,24102);
                const double patch=Unit(.98+.55*pocket+.20*stand-.27*f->Disturbance);
                if (roll>=dry*humus*light*roots*patch) continue;

                // The shade fern forms the main clonal drift. In lighter
                // pockets small conifers recruit, with tufted grass on the
                // thinner edge. Reserve the fan fern for local damp hollows.
                const double pick=.58*drift+.42*draw(j+3);
                const double size=.62*vigor+.38*draw(j+4);
                const double seed=Unit(.10+.31*f->Needles+.26*f->Regrowth+.17*f->Breakage);
                // Only the first pair of successful recruits can overtop a
                // drift. Later slots retain their own ID and low habit.
                const bool spruce=recruits<2 && f->Sun>.10 && pick<seed && p->Moisture>.17;
                const unsigned code=spruce?414u:f->Sun>.37 && pick>.73?518u:
                    p->Moisture>.34 && f->Drainage<.36 && f->Shade>.48?504u:503u;
                const auto cell=std::uint64_t(v)*512u+unsigned(u);
                const auto id=(tree.Id&0xffffffff00000000ull)|0xb7000000ull|(cell<<6)|(g*Siblings+k);
                Bud row{id,tree.Id,code,0,x,y,Snap(360.*draw(j+5)),0.,0.,0.,0.,0.};
                if (spruce)
                {
                    const auto& form=*Arbor::Nursery::Find(code);
                    row.Size=Snap(.84+.28*size);
                    row.StemClass=form.StemClass;
                    row.SupportM=form.RootM*row.Size;
                    row.MaxGrade=form.MaxGrade;
                    row.ReliefM=form.ReliefM*row.Size;
                    row.RadiusM=(form.RadiusM+form.HeightM*form.MaxGrade/
                        std::sqrt(1.+form.MaxGrade*form.MaxGrade))*row.Size;
                }
                else
                {
                    const auto& form=*Vale::Find(code);
                    row.Size=Snap(.75+.25*size);
                    row.StemClass=form.StemClass;
                    row.SupportM=form.SupportM*row.Size;
                    row.MaxGrade=.61;
                    row.ReliefM=.18*form.BuriedM*row.Size;
                    row.RadiusM=form.TiltedRadiusM*row.Size;
                }
                const double r=row.RadiusM+Gap;
                if (!young.ClearFloor(prior,brush,x,y,r) || Crowded(x,y,r) ||
                    !DryContact(w,row,p->ElevationM,true)) continue;
                auto& head=Heads[Bin(y)*Side+Bin(x)];
                Next.push_back(head);
                head=Colonies::Link(Rows.size());
                Rows.push_back(row);
                recruits+=unsigned(spruce);
            }
        }
        return true;
    }
public:
    bool Begin(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,
               const Thicket& brush,const AdvanceGrowth& young)
    {
        if (Source || Failed || !young.Resolve(c,w,token,prior,brush)) return Stop();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (w.TrialFloor) return Stop();
#endif
        Source=&young;
        Token=token;
        Count=c.Count();
        Heads.assign(Side*Side,-1);
        Next.reserve(Count*PerParent);
        Rows.reserve(Count*PerParent);
        return true;
    }
    bool Current(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,
                 const Thicket& brush,const AdvanceGrowth& young) const
    {
        return !Failed && Source==&young && Token==token && Count==c.Count() &&
               young.Ready() && young.Current(c,w,token,prior,brush);
    }
    bool Ready() const {return Source && !Failed && Cursor==Count;}
    bool Step(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,
              const Thicket& brush,const AdvanceGrowth& young,unsigned budget)
    {
        if (!budget || !Current(c,w,token,prior,brush,young)) return Stop();
        while (budget && Cursor<Count)
        {
            const auto tree=c.Parent(Cursor);
            if (!tree || !Family(c,w,prior,brush,young,*tree)) return Stop();
            ++Cursor;
            --budget;
        }
        return true;
    }
    std::optional<std::span<const Bud>> Resolve(const Canopy& c,const World& w,std::uint64_t token,
        const Regeneration& prior,const Thicket& brush,const AdvanceGrowth& young) const
    {
        if (!Ready() || !Current(c,w,token,prior,brush,young)) return {};
        return std::span<const Bud>(Rows);
    }
    std::size_t Bytes() const
    {
        return sizeof(*this)+Rows.capacity()*sizeof(Bud)+(Heads.capacity()+Next.capacity())*sizeof(Colonies::Link);
    }
};
}
