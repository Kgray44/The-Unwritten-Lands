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
    bool Failed=false,Wood=false;
    std::size_t End() const {return (Wood ? 3u : 2u)*Count;}
    std::vector<Colonies::Link> Heads,Next;
    std::vector<Bud> Rows;
    struct Patch
    {
        std::uint8_t Plants{},Occupied{};
    };
    std::vector<Patch> Patches;
    static_assert(DryShade::PerParent<=8);

    friend class GapSaplings;
    friend struct Rights;
    // Read-only after the mixed pass. The guard on the enlarged query
    // leaves all earlier (including unpublished) plant rights intact.
    bool OpenFloor(const Regeneration& prior,const Thicket& brush,const AdvanceGrowth& young,
                        const DryShade& shade,double x,double y,double edge) const
    {
        return Ready() && Wood && Source==&shade && std::abs(x)<500. && std::abs(y)<500. &&
               edge>0. && edge<=4.5 && !Crowded(x,y,edge) && shade.ClearFloor(prior,brush,young,x,y,edge);
    }
    bool Stop(){Failed=true;return false;}
    static double Snap(double v){return .001*std::round(v*1000.);}
    static int Bin(double v){return int((v+512.)*.125);}
    static bool Hits(double x,double y,double edge,const Bud& other)
    {
        const double pad=(other.Id&0xff000000u)==0xc0000000u ? Thicket::GapM : Gap;
        const double dx=x-other.X,dy=y-other.Y,r=edge+other.RadiusM+pad;
        return dx*dx+dy*dy<=r*r;
    }
    bool Crowded(double x,double y,double edge) const
    {
        // Held discs < 1.5 m and queries <= 4.5 m fit an 8 m halo.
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
        if (code>=441 && code<=444)
        {
            const auto& a=*Arbor::Juvenile::Find(code);
            b.StemClass=a.StemClass;
            b.RadiusM=b.Size*a.TiltedRadiusM;
            b.SupportM=b.Size*a.RootM;
            b.MaxGrade=a.MaxGrade;
            b.ReliefM=b.Size*a.ReliefM;
        }
        else if (code>=521 && code<=524)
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
    // Fresh mixed-canopy option. Use one shared seed source per glade.
    // Berry canes need brighter edges, fans and hemlock take the lee.
    // Suppression follows the light left by the actual accepted crowns.
    static unsigned Companion(const Site& p,const Floor& f,double stock,double light,double style)
    {
        using Coast::Ramp;
        const double damp=Ramp(.23,.55,p.Moisture);
        const double broad=Ramp(.025,.38,f.Leaves);
        const double bright=Ramp(.18,.44,f.Sun);
        const bool gentle=p.NormalZ>=.95243; // .32 rise/run, followed by DryContact on every face
        const double shrub=Unit(.35+.35*broad+.39*bright+.18*damp-.27*f.Needles);
        if (gentle && stock<shrub && f.Sun>.123)
        {
            if (f.Sun>.27 && p.Moisture<.46 && style>.40*damp+.28*broad) return 521;
            if (f.Sun>.23 && p.Moisture>.30)
            {
                if (p.Moisture>.39 && (f.Birch>.09 || p.SedimentM>.065) && style<.51) return 523;
                if (style>.21+.28*broad) return 522;
            }
            if (p.Soil>.40 && p.Moisture>.20 && p.Exposure<.51) return 524;
        }
        if (p.Moisture<.18 || f.Sun>.80 || p.TemperatureC>15.) return 0;
        const double cool=1.-Ramp(8.,14.,p.TemperatureC);
        const bool fir=style<Unit(.41+.45*f.Needles+.28*cool-.47*damp);
        const bool low=f.Sun<.11+.15*light;
        return (fir ? 441u : 443u)+unsigned(low);
    }

    // An interrupted colony follows a contour at the edge of a mature
    // crown. The shared, winding breaks leave space between neighbouring
    // colonies. No observer or route camera participates in selection.
    template<class Stand>
    bool Coppice(const Stand& fixed,const Canopy& canopy,const World& w,const Regeneration& prior,
                 const Thicket& brush,const AdvanceGrowth& young,const DryShade& shade,const Stem& tree)
    {
        using Coast::Ramp;
        const auto& art=*TreeArt::Find(tree.Form);
        auto& patch=Patches[Cursor%Count];
        if (art.Class==TreeArt::Age::Sapling || patch.Plants+2u>PerParent) return true;
        const auto base=w.At(tree.X,tree.Y);
        if (!base || !Usable(*base)) return Stop();
        if (base->ElevationM>84. || base->Soil<.14 || base->Exposure>.74) return true;
        const int u=int(tree.Id&65535u),v=int((tree.Id>>16)&65535u);
        const auto cell=std::uint64_t(v-1)*Cells+unsigned(u-1);
        const auto seed=w.Field.Seed^Coast::Scramble(w.Producer);
        const auto draw=[&](int k){return Coast::Unit(seed,u,v,28900+k);};
        const auto drift=[&](double x,double y){return w.Field.Noise(x,y,18.,seed^29021u);};
        const double glade=drift(tree.X,tree.Y);
        const double richness=Unit(.61+.53*base->Soil+.33*glade-.39*base->Exposure);
        if (draw(0)>richness || glade<-.53) return true;
        const double history=w.Field.Noise(tree.X,tree.Y,37.,seed^29022u);
        const double axis=base->AspectRad.value_or(6.283185307*draw(1))+2.77*(draw(2)-.5);
        constexpr unsigned Shoots=24,Arcs=2,Cluster=5;
        static_assert(Arcs*Shoots<=128 && Cells*Cells<(1u<<17));
        for (unsigned arc=0;arc<Arcs && patch.Plants+2u<=PerParent;++arc)
        {
            const int n=10+int(arc)*224;
            const double angle=axis+arc*(2.21+1.57*draw(n));
            const double a=std::cos(angle),b=std::sin(angle);
            const double reach=art.CrownM*tree.Scale*(.77+.46*draw(n+1))+.52;
            const double stock=Unit(draw(n+2)+.28*history);
            const double vigor=draw(n+3),style=draw(n+4);
            std::array<Bud,Cluster> group{};
            unsigned count=0;
            for (unsigned k=0;k<Shoots && count<Cluster && patch.Plants+count<PerParent;++k)
            {
                // Keep every unthinned station fixed, even if the first
                // shoot cannot root. Lower, younger growth rims the fan.
                const int j=n+6+int(k)*9;
                const double theta=k*2.39996323+.64*(draw(j)-.5);
                const double radius=std::sqrt((k+.8*draw(j+1))/Shoots);
                const double along=2.99*radius*std::cos(theta);
                const double out=reach+1.85*radius*std::sin(theta)-.092*along*along;
                const double x=Snap(tree.X+a*out-b*along),y=Snap(tree.Y+b*out+a*along);
                if (std::abs(x)>=477. || std::abs(y)>=477. || drift(x,y)<-.26) continue;
                if (Crowded(x,y,.54) || !shade.ClearFloor(prior,brush,young,x,y,.54)) continue;
                const auto p=w.At(x,y);
                if (!p || !Usable(*p)) return Stop();
                if (p->ChannelM<18. || p->CoastM<8. || p->ElevationM<3. || p->ElevationM>80. ||
                    p->NormalZ<.9015 || p->Bedrock>.67 || p->Soil<.25 || p->Exposure>.65 ||
                    p->Moisture<.15 || p->Moisture>.77 || p->Substrate==Terra::Cover::Scree ||
                    p->Substrate==Terra::Cover::Strand) continue;
                const auto f=canopy.At(w,x,y);
                if (!f) return Stop();
                const double edgeLight=Ramp(.04,.23,f->Sun);
                if (f->Sun<.055 || f->Shade<.085 || f->Duff<.115 || f->Disturbance>.64 ||
                    draw(j+2)>Unit(.48+.56*p->Soil+.29*f->Duff+.18*edgeLight-.48*p->Bedrock)) continue;
                const unsigned code=Companion(*p,*f,.69*stock+.31*draw(j+3),draw(j+4),
                                              .68*style+.32*draw(j+5));
                if (!code) continue;
                const double size=.37*vigor+.22*edgeLight+.22*(1.-radius)+.19*draw(j+6);
                const auto id=(tree.Id&0xffffffff00000000ull)|0xc0000000ull|(cell<<7)|(arc*Shoots+k);
                Bud row{id,tree.Id,0,0,x,y,Snap(360.*draw(j+7)),0.,0.,0.,0.,0.};
                FitForm(row,code,(code<500 ? .84 : .80)+.28*size);
                const double edge=row.RadiusM+Thicket::GapM;
                if (!(edge>.54 && edge<1.5)) return Stop();
                bool connected=!count,taken=false;
                for (unsigned q=0;q<count;++q)
                {
                    const auto& sib=group[q];
                    const double dx=x-sib.X,dy=y-sib.Y;
                    connected|=dx*dx+dy*dy<=2.66*2.66;
                    taken|=Hits(x,y,edge,sib);
                }
                if (!connected || taken || Crowded(x,y,edge) || !shade.ClearFloor(prior,brush,young,x,y,edge) ||
                    fixed.OnStone(x,y,row.RadiusM) || !DryContact(w,row,p->ElevationM,true)) continue;
                group[count++]=row;
            }
            if (count<2) continue;
            patch.Plants+=std::uint8_t(count);
            for (unsigned k=0;k<count;++k) Append(group[k]);
        }
        return true;
    }
    void Append(const Bud& row)
    {
        auto& head=Heads[Bin(row.Y)*Side+Bin(row.X)];
        Next.push_back(head);
        head=Colonies::Link(Rows.size());
        Rows.push_back(row);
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
            for (unsigned k=0;k<count;++k) Append(group[k]);
        }
        return true;
    }
public:
    // With wood=true the owner must grant a fresh mixed recipe and
    // expose all 441..444 and 521..524 in the final section. The first
    // two passes and their ordered proposal prefix stay unchanged.
    bool Begin(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,
               const Thicket& brush,const AdvanceGrowth& young,const DryShade& shade,bool wood=false)
    {
        if (Source || Failed || !shade.Resolve(c,w,token,prior,brush,young)) return Stop();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (w.TrialFloor) return Stop();
#endif
        Wood=wood;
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
    bool Ready() const {return Source && !Failed && Cursor==End();}
    template<class Stand>
    bool Step(const Canopy& c,const World& w,std::uint64_t token,const Regeneration& prior,
              const Thicket& brush,const AdvanceGrowth& young,const DryShade& shade,const Stand& fixed,unsigned budget)
    {
        if (!budget || !Current(c,w,token,prior,brush,young,shade)) return Stop();
        // RockCells is frozen for this ticket. The owner must also renew
        // the token for any in-place change to the footprints.
        if (Footprint && Footprint!=&fixed) return Stop();
        Footprint=&fixed;
        while (budget && Cursor<End())
        {
            const auto tree=c.Parent(Cursor%Count);
            if (!tree) return Stop();
            if (Cursor<2*Count)
            {
                if (!Family(fixed,c,w,prior,brush,young,shade,*tree)) return Stop();
            }
            else if (!Coppice(fixed,c,w,prior,brush,young,shade,*tree)) return Stop();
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
