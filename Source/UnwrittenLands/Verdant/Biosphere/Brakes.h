#pragma once
#include "DryShade.h"

namespace Verdant::Biosphere::Woodland
{
// Optional colonies under established canopy. All earlier rows, including
// dry-shade vetoes, remain reserved. One step visits one immutable parent.
// Publish only through the owner's usual support, stone and water checks.
class Brakes
{
public:
    static constexpr unsigned Windows=DryShade::Groups*DryShade::Siblings;
    static constexpr unsigned Trials=24,PerPatch=6,PerParent=12;
    static constexpr std::size_t MaxRows=Regeneration::MaxParents*PerParent;
    static constexpr double Gap=.035;
private:
    static_assert(MaxRows<2147483647 && (Windows+1)*Trials<=1024 && Wildwood::Limit==154);
    // 27 bits for the 308 by 308 parent cells and ten original slot bits.
    // 0xb8..0xbf belongs to this optional layer, separate from 0xb7.
    static constexpr unsigned Cells=2*Wildwood::Limit;
    static_assert(Cells*Cells<(1u<<17));
    static constexpr int Side=128;
    const void* Footprint=nullptr;
    const DryShade* Source=nullptr;
    std::uint64_t Token{};
    std::size_t Cursor{},Count{};
    bool Failed=false;
    std::vector<Colonies::Link> Heads,Next;
    std::vector<Bud> Rows;
    struct Patch
    {
        std::uint8_t Plants{},Occupied{};
    };
    std::vector<Patch> Patches;
    static_assert(DryShade::PerParent<=8);

    bool Stop(){Failed=true;return false;}
    static double Snap(double v){return .001*std::round(v*1000.);}
    static int Bin(double v){return int((v+512.)*.125);}
    static bool Hits(double x,double y,double edge,const Bud& other)
    {
        const double dx=x-other.X,dy=y-other.Y,r=edge+other.RadiusM+Gap;
        return dx*dx+dy*dy<=r*r;
    }
    bool Crowded(double x,double y,double edge) const
    {
        // All centres are inland and every disc is <= .75 m including gap.
        const int u=Bin(x),v=Bin(y);
        for (int j=v-1;j<=v+1;++j)
        for (int i=u-1;i<=u+1;++i)
        for (int k=Heads[j*Side+i];k>=0;k=Next[k])
            if (Hits(x,y,edge,Rows[k])) return true;
        return false;
    }
    static bool Soil(const Site& p)
    {
        return p.ElevationM>=3. && p.ElevationM<=80. && p.ChannelM>=18. && p.CoastM>=8. &&
            p.NormalZ>.90 && p.Bedrock<.57 && p.Soil>.32 && p.Exposure<.64 &&
            p.Moisture>.148 && p.Moisture<.69 && p.Substrate!=Terra::Cover::Scree &&
            p.Substrate!=Terra::Cover::Strand;
    }
    static bool Shelter(const Floor& f)
    {
        return f.Shade>.18 && f.Sun>.038 && f.Sun<.69 && f.Duff>.28 && f.Disturbance<.61;
    }
    static void FitForm(Bud& b,unsigned code,double size)
    {
        b.Code=code;
        b.Size=Snap(size);
        if (code==441)
        {
            const auto& a=*Arbor::Juvenile::Find(code);
            b.StemClass=a.StemClass;
            b.RadiusM=b.Size*a.TiltedRadiusM;
            b.SupportM=b.Size*a.RootM;
            b.MaxGrade=a.MaxGrade;
            b.ReliefM=b.Size*a.ReliefM;
        }
        else if (code==521)
        {
            const auto& a=*Copse::Find(code);
            b.StemClass=a.StemClass;
            b.RadiusM=b.Size*a.TiltedM;
            b.SupportM=b.Size*a.SupportM;
            b.MaxGrade=Copse::MaxGrade;
            b.ReliefM=b.Size*Copse::ReliefM;
        }
        else
        {
            const auto& a=*Vale::Find(code);
            b.StemClass=a.StemClass;
            b.RadiusM=b.Size*a.TiltedRadiusM;
            b.SupportM=b.Size*a.SupportM;
            b.MaxGrade=.61;
            b.ReliefM=.18*b.Size*a.BuriedM;
        }
    }
    template<class Stand>
    bool Family(const Stand& fixed,const Canopy& canopy,const World& w,const Regeneration& prior,const Thicket& brush,
                const AdvanceGrowth& young,const DryShade& shade,const Stem& tree)
    {
        using Coast::Ramp;
        const auto& art=*TreeArt::Find(tree.Form);
        if (art.Class==TreeArt::Age::Sapling) return true;
        const auto base=w.At(tree.X,tree.Y);
        if (!base || !Usable(*base)) return Stop();
        if (base->Moisture<.10 || base->Moisture>.81 || base->ElevationM>84.) return true;
        const auto crown=canopy.At(w,tree.X,tree.Y);
        if (!crown) return Stop();
        const int u=int(tree.Id&65535u),v=int((tree.Id>>16)&65535u);
        const auto draw=[&](int k){return Coast::Unit(w.Field.Seed,u,v,25200+k);};
        // Flushes are shared across adjacent trees. Thin soil, large gaps
        // between crowns and deep closed shade remain unoccupied.
        const double stand=w.Field.Noise(tree.X,tree.Y,23.,25900);
        const double band=w.Field.Noise(tree.X,tree.Y,7.2,25901);
        const double richness=Ramp(.25,.64,crown->Duff)*Ramp(.24,.67,base->Soil);
        const double coppice=Ramp(.22,.65,crown->Needles)*(1.-Ramp(.30,.49,base->Moisture));
        const double supply=Unit(.04+.39*richness+.46*coppice+.22*stand+.18*band-.23*base->Exposure);
        // Use the frozen dry-bed footprint to locate habitat. A single
        // tree can shelter several disjoint drifts. Every draft retains
        // its original ordinal even when the owner vetoes an earlier site.
        const auto at=std::lower_bound(shade.Rows.begin(),shade.Rows.end(),tree.Id,
            [](const Bud& p,std::uint64_t id){return p.Parent<id;});
        const bool bed=at!=shade.Rows.end() && at->Parent==tree.Id;
        if (!bed && draw(0)>=supply) return true;
        const double aspect=base->AspectRad.value_or(6.283185307*draw(1));
        const double start=aspect+6.283185307*draw(2);
        const double pad=art.RootM*tree.Scale+.69;
        const double width=std::max(.66,art.CrownM*tree.Scale-pad);
        // Establish woody groups before the smaller ferns use the remaining
        // space. Both stages use the same globally sorted parents.
        const bool leaders=Cursor<Count;
        auto& patch=Patches[Cursor%Count];
        const auto limit=Rows.size()+PerParent-patch.Plants;
        // Probe potential nurse sites before spending a batch of fern
        // ordinals. Never move a rejected slot or use a survivor count as ID.
        for (unsigned window=0;window<(bed ? DryShade::PerParent : 1u) && Rows.size()+2<=limit;++window)
        {
            const auto flag=std::uint8_t(1u<<window);
            if (patch.Occupied&flag) continue;
            if (bed && (std::size_t(shade.Rows.end()-at)<=window || at[window].Parent!=tree.Id)) break;
            const auto* nurse=bed ? &at[window] : nullptr;
            if (nurse && fixed.OnStone(nurse->X,nurse->Y,nurse->RadiusM)) continue;
            const unsigned g=nurse ? unsigned(nurse->Id&63u) : Windows;
            const int n=1008+int(g)*224;
            const double axis=aspect+1.570796327+.57*band+1.33*(draw(n+1)-.5);
            const double a=std::cos(axis),b=std::sin(axis);
            const double curve=draw(n+2)-.5;
            const double vigor=draw(n+3);
            const double azimuth=start+2.39996323*g;
            std::array<Bud,PerPatch> group{};
            unsigned count=0;
            bool wet=false;
            for (unsigned k=0;k<Trials && count<PerPatch && Rows.size()+count<limit;++k)
            {
                const int j=n+8+int(k)*9;
                double x,y;
                const bool centre=k<10;
                const bool woody=centre && (nurse || k<7);
                if (centre && woody!=leaders) continue;
                if (!centre && leaders && !count) break;
                if (centre)
                {
                    if (count) continue;
                    const double angle=azimuth+k*2.39996323+.41*(draw(j)-.5);
                    const double reach=nurse ? nurse->RadiusM+.68+.44*draw(j+1) : pad+width*draw(j+1);
                    x=(nurse ? nurse->X : tree.X)+reach*std::cos(angle);
                    y=(nurse ? nurse->Y : tree.Y)+reach*std::sin(angle);
                }
                else
                {
                    if (!count && !nurse) break;
                    // Curved lateral spread along the contour. The outer
                    // fronds are smaller. Short spurs fill the inner flanks.
                    const double angle=k*2.39996323+.78*(draw(j+1)-.5);
                    const auto& origin=nurse && (!count || k%2) ? *nurse : group[0];
                    const double spread=nurse ? .17 : .38;
                    const double span=leaders ? origin.RadiusM+.28+.15*((k-10)/4)+.27*draw(j) :
                        origin.RadiusM+.30+spread*draw(j)+(k>=19 ? .31 : .09);
                    const double t=(leaders ? 1.22 : 1.13)*span*std::cos(angle);
                    const double h=(leaders ? .30 : .23)*curve*t*t+(leaders ? .89 : .94)*span*std::sin(angle);
                    x=origin.X+a*t-b*h;
                    y=origin.Y+b*t+a*h;
                }
                x=Snap(x); y=Snap(y);
                if (std::abs(x)>=477. || std::abs(y)>=477.) continue;
                const double lower=woody ? .55 : .20;
                if (Crowded(x,y,lower) || !shade.ClearFloor(prior,brush,young,x,y,lower)) continue;
                const auto p=w.At(x,y);
                if (!p || !Usable(*p)) return Stop();
                if (!Soil(*p)) continue;
                const auto f=canopy.At(w,x,y);
                if (!f) return Stop();
                if (!Shelter(*f)) continue;
                const auto cell=std::uint64_t(v-1)*Cells+unsigned(u-1);
                const auto id=(tree.Id&0xffffffff00000000ull)|0xb8000000ull|(cell<<10)|(g*Trials+k);
                Bud row{id,tree.Id,0,0,x,y,Snap(360.*draw(j+2)),0.,0.,0.,0.,0.};
                const double size=.39*vigor+.61*draw(j+3);
                const bool damp=p->Moisture>.32 && f->Drainage<.63;
                if (centre)
                {
                    const double sun=Ramp(.038,.18,f->Sun);
                    const double quality=Unit(.35+.51*f->Duff+.46*p->Soil-.45*f->Disturbance+.21*band);
                    if (draw(j+4)>quality*sun) continue;
                    const bool fir=f->Needles>.24 && p->Moisture>=.18 && f->Sun>.14 &&
                        p->TemperatureC<14. && (f->Sun<.29 || draw(j+5)<.61);
                    const bool berry=f->Sun>.24 && f->Drainage>.26 && p->Moisture<.50;
                    if (woody && fir) FitForm(row,441,.84+.19*size);
                    else if (woody && berry) FitForm(row,521,.80+.15*size);
                    else if (woody) continue;
                    else if (damp) FitForm(row,504,1.10+.32*size);
                    else FitForm(row,503,1.12+.30*size);
                }
                else
                {
                    const bool fan=damp && (wet || draw(j+4)>.53);
                    const double growth=leaders ? (k<15 ? .96+.44*size : .55+.45*size) :
                        ((k%3)==0 ? 1.06+.34*size : .60+.41*size);
                    FitForm(row,fan ? 504u : 503u,growth);
                }
                const double edge=row.RadiusM+Gap;
                if (edge>.75) return Stop();
                if (Crowded(x,y,edge) || !shade.ClearFloor(prior,brush,young,x,y,edge)) continue;
                bool taken=false;
                for (unsigned q=0;q<count;++q) taken|=Hits(x,y,edge,group[q]);
                if (taken || fixed.OnStone(x,y,row.RadiusM) || !DryContact(w,row,p->ElevationM,true)) continue;
                if (centre) wet=damp;
                group[count++]=row;
            }
            // Keep groups together during planning. Real live exclusions
            // may still remove individual rows at publication.
            if (count<(nurse ? 2u : 3u)) continue;
            patch.Occupied|=flag;
            patch.Plants+=std::uint8_t(count);
            for (unsigned k=0;k<count;++k)
            {
                const auto& row=group[k];
                auto& head=Heads[Bin(row.Y)*Side+Bin(row.X)];
                Next.push_back(head);
                head=Colonies::Link(Rows.size());
                Rows.push_back(row);
            }
        }
        return true;
    }
public:
    bool Begin(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,
               const Thicket& brush,const AdvanceGrowth& young,const DryShade& shade)
    {
        if (Source || Failed || !shade.Resolve(c,w,token,prior,brush,young)) return Stop();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (w.TrialFloor) return Stop();
#endif
        Source=&shade;
        Token=token;
        Count=c.Count();
        Heads.assign(Side*Side,-1);
        Patches.resize(Count);
        Next.reserve(Count*PerParent);
        Rows.reserve(Count*PerParent);
        return true;
    }
    bool Current(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,
                 const Thicket& brush,const AdvanceGrowth& young,const DryShade& shade) const
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (w.TrialFloor) return false;
#endif
        return !Failed && Source==&shade && Token==token && Count==c.Count() &&
               shade.Ready() && shade.Current(c,w,token,prior,brush,young);
    }
    bool Ready() const {return Source && !Failed && Cursor==2*Count;}
    template<class Stand>
    bool Step(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,
              const Thicket& brush,const AdvanceGrowth& young,const DryShade& shade,const Stand& fixed,unsigned budget)
    {
        if (!budget || !Current(c,w,token,prior,brush,young,shade)) return Stop();
        // RockCells is frozen for this ticket. The owner must also renew
        // the token for any in-place change to the footprints.
        if (Footprint && Footprint!=&fixed) return Stop();
        Footprint=&fixed;
        while (budget && Cursor<2*Count)
        {
            const auto tree=c.Parent(Cursor%Count);
            if (!tree || !Family(fixed,c,w,prior,brush,young,shade,*tree)) return Stop();
            ++Cursor;
            --budget;
        }
        return true;
    }
    std::optional<std::span<const Bud>> Resolve(const Canopy& c,const World& w,std::uint64_t token,
        const Regeneration& prior,const Thicket& brush,const AdvanceGrowth& young,const DryShade& shade) const
    {
        if (!Ready() || !Current(c,w,token,prior,brush,young,shade)) return {};
        return std::span<const Bud>(Rows);
    }
    std::size_t Bytes() const
    {
        return sizeof(*this)+Patches.capacity()*sizeof(Patch)+Rows.capacity()*sizeof(Bud)+
            (Heads.capacity()+Next.capacity())*sizeof(Colonies::Link);
    }
};
}
