#pragma once
#include "Woodland.h"
#include <span>

namespace Verdant::Biosphere::Woodland
{
// Fresh, unmodified 4 m worlds only. The owner must grant this population
// recipe before placement, include it in identity, and supply its complete
// carved channel, stone and external clearance predicate. No runtime fallback
// may remove a signed body. Slope trunks require the separate deep root mesh.
class Belt
{
    friend class CanopyLayer;
    friend class Interlock;
    friend class GapSaplings; // reuse exact grade and terrain controls
public:
    struct Row
    {
        Stem Tree;
        Wildwood::DisplayGrowth Growth;
        bool Original, Slope;
    };
    struct Counts
    {
        unsigned Original{}, Added{}, Physical{}, Slopes{}, MaskVeto{}, SupportVeto{},
                 ProxyVeto{}, RootVeto{}, CrownVeto{}, SiteVeto{}, OpeningVeto{};
    };
    struct District
    {
        double Cover, Grove, Wet, Shelter, Pioneer;
        double Evergreen{}, Mature{}, Fallen{};
    };
    static constexpr unsigned MaxRows=12288;
    static constexpr double SlopeLimit=.52;

    // Long-term habitat potential. Distinct drainage and age fields even
    // on the two worlds with the same scatter seed. Never a wet contact.
    template<bool Independent=false>
    static District Habitat(const World& w,double x,double y,const Site& p)
    {
        using Coast::Ramp;
        const bool corrie=w.Producer==Corrie, ridge=w.Producer==Ridge;
        const int k=corrie ? 24620 : ridge ? 24640 : 24600;
        const auto f=Independent ? Lineage::EcologyField(w) : w.Field;
        const double lean=f.Noise(x,y,43.,k);
        const double folds=f.Noise(x+16.*lean,y-11.*lean,81.,k+1);
        const double pocket=f.Noise(x+6.*folds,y+3.*lean,17.,k+2);
        const double gully=Ramp(-.026,.044,p.CurvaturePerM);
        const double lee=Unit(.98-1.07*p.Exposure+.16*p.NormalY+.18*(gully-.5));
        const double bank=1.-Ramp(14.,corrie ? 68. : 38.,p.ChannelM);
        const double wet=Unit(.62*Ramp(.18,.53,p.Moisture)+.24*bank+.14*Ramp(.015,.25,p.SedimentM));
        const double pioneer=Ramp(-.56,.64,.60*f.Noise(x,y,28.,k+3)+.35*pocket+
                                      .38*p.Exposure+.22*p.Bedrock-.17);
        const double old=Wildwood::Habitat(f,x,y,p.ElevationM,std::tan(p.SlopeRad),p.Moisture).Woods;
        // Broad interlocking woodland, stream-fed groves sheltered by the
        // corrie walls, or leaner bands tracing drainage around open crests.
        const double bench=Ramp(.025,.13,p.SedimentM)*Ramp(.45,.73,p.Soil);
        const double mosaic=.57*folds+.26*lean+.32*pocket;
        const double grove=corrie ? Ramp(-.24,.29,mosaic+.67*lee+.83*wet+.27*bank+.17*Ramp(12.,44.,p.ElevationM)-.53) :
                           ridge ? Ramp(-.36,.24,.63*mosaic+.58*gully+.41*lee+.27*wet+.25*bench-.53) :
                           Ramp(-.41,.27,mosaic+.56*old+.21*lee+.14*wet-.15);
        const double treeLine=1.-Ramp(ridge ? 62. : 69.,89.,p.ElevationM);
        const double fringe=Ramp(2.9,5.6,p.ElevationM)*Ramp(5.,10.,p.CoastM);
        const double soil=Ramp(.12,.40,p.Soil)*(1.-Ramp(.55,.87,p.Bedrock));
        const double saturation=1.-Ramp(.77,.94,p.Moisture);
        const double cover=fringe*treeLine*soil*saturation*
            Unit((corrie ? .19 : ridge ? .29 : .38)+.87*grove+.27*old+.24*wet+.11*pocket);
        if constexpr (Independent)
        {
            const auto region=Lineage::Pressure(w,x,y,p);
            const double live=fringe*treeLine*soil*saturation;
            return {std::min(live,Lineage::Edge(cover,region)),.55*grove+.45*region.Enclosure,wet,
                    .52*lee+.48*region.Lee,.48*pioneer+.52*region.Pioneer,
                    region.Evergreen,region.Mature,region.Fallen};
        }
        else return {cover,grove,wet,lee,pioneer};
    }

    std::span<const Row> Rows() const {return Complete ? std::span<const Row>(Stand) : std::span<const Row>{};}
    const Counts& Stats() const {return Tally;}

    template<bool Independent=false,class Mask>
    bool Build(const World& w,double density,const Mask& clear,bool slope=false)
    {
        if (Started) return false;
        Started=true;
        if constexpr (Independent) if (!slope || !Lineage::Eligible(w)) return false;
        const auto expected=Independent ? MaxRows : Control(w);
        const auto domain=Independent ? Lineage::EcologyField(w).Seed : w.Field.Seed;
        constexpr double guard=Independent ? Lineage::GuardM : 0.;
        if (!expected || density!=double(.64f)) return false;
        Stand.reserve(MaxRows);
        std::vector<unsigned> index(Cells);
        // Preserve every Grow grant, including nonphysical saplings and
        // exactly the original display inputs, before considering any gap.
        for (int j=-N;j<N;++j)
        for (int i=-N;i<N;++i)
        {
            Wildwood::DisplayGrowth g;
            const auto p=Wildwood::Grow<Independent>(w,i,j,density,clear,&g);
            if (!p) continue;
            if (Stand.size()>=expected) return false;
            Put(index,Cell(i,j),{*p,g,true,false});
        }
        // The fresh dry run has no stock prefix quota. The exact receipt,
        // including this count, is required before physical registration.
        if (!Tally.Original || (!Independent && Tally.Original!=expected)) return false;

        // A fixed permutation of the entire signed lattice. Independent
        // of which cells passed, tile scheduling, observers or quality.
        std::vector<unsigned> order(Cells);
        const auto salt=Coast::Scramble(domain^w.Producer^0xd124725bu);
        for (unsigned k=0;k<Cells;++k)
        {
            const unsigned b=Coast::Scramble(salt^k)%(k+1u);
            order[k]=order[b];
            order[b]=k;
        }
        // Compact deferred cells in place. The second pass never competes
        // away a first-pass grant, including on the two sides of a seam.
        // Keep the first pass's exact row for delayed slope competition.
        // This scratch is local to one immutable world. MaxRows bounds
        // storage, never the number of candidates or clearance tests.
        std::vector<Row> deferred;
        if (slope) deferred.reserve(MaxRows);
        unsigned pending=0;
        for (unsigned k=0;k<Cells;++k)
        {
            const auto cell=order[k];
            if (index[cell]) continue;
            const int i=int(cell%Side)-N,j=int(cell/Side)-N;
            const auto [x,y,rank]=Wildwood::Scatter(domain,i,j);
            const auto site=w.At(x,y);
            if (!site || !Usable(*site)) return false;
            const auto& s=*site;
            if (s.ElevationM<2.9 || s.ElevationM>=89. || s.ChannelM<13. || s.CoastM<5. ||
                s.NormalZ<.887 || s.Soil<=.12 || s.Moisture>=.94 || s.Bedrock>=.87 ||
                s.Substrate==Terra::Cover::Strand)
            {
                ++Tally.SiteVeto;
                continue;
            }
            const auto h=Habitat<Independent>(w,x,y,s);
            if (Coast::Unit(salt,i,j,24670)>=h.Cover)
            {
                ++Tally.OpeningVeto;
                continue;
            }
            Row r=Recruit<Independent>(w,s,h,i,j,x,y,rank,salt);
            const auto& form=*TreeArt::Find(r.Tree.Form);
            const double grade=Grade(w,x,y,form.RootM*r.Tree.Scale+guard);
            if (grade>form.ReliefM/form.RootM)
            {
                // Some shoulders are too steep for the broad hardwood base
                // but inside the original red spruce envelope.
                const auto& fir=*TreeArt::Find(101);
                const double firGrade=form.RootM==fir.RootM ? grade : Grade(w,x,y,fir.RootM*r.Tree.Scale+guard);
                if (firGrade<=fir.ReliefM/fir.RootM) r.Tree.Form=101;
                else
                {
                    if (slope && firGrade<=SlopeLimit)
                    {
                        order[pending++]=cell;
                        if (deferred.size()<MaxRows) deferred.push_back(r);
                    }
                    else ++Tally.SupportVeto;
                    continue;
                }
            }
            if (!Offer(index,cell,i,j,r,clear,guard)) return false;
        }
        for (unsigned k=0;k<pending;++k)
        {
            const auto cell=order[k];
            const int i=int(cell%Side)-N,j=int(cell/Side)-N;
            Row r;
            if (k<deferred.size()) r=deferred[k];
            else
            {
                // Overflow retains the original recomputation and order.
                const auto [x,y,rank]=Wildwood::Scatter(domain,i,j);
                const auto p=w.At(x,y);
                if (!p) return false;
                r=Recruit<Independent>(w,*p,Habitat<Independent>(w,x,y,*p),i,j,x,y,rank,salt);
            }
            r.Tree.Form=101;
            r.Slope=true;
            if (!Offer(index,cell,i,j,r,clear,guard)) return false;
        }
        std::sort(Stand.begin(),Stand.end(),[](const Row& a,const Row& b){return a.Tree.Id<b.Tree.Id;});
        Complete=true;
        return true;
    }

private:
    static constexpr unsigned Corrie=0x54530110u,Ridge=0x54530116u;
    static constexpr int N=Wildwood::Limit,Side=2*N;
    static constexpr unsigned Cells=Side*Side;
    std::vector<Row> Stand;
    Counts Tally{};
    bool Started=false,Complete=false;

    static unsigned Control(const World& w)
    {
        if (!w.Valid() || w.Field.Radius!=512. || w.Field.Relief!=84.) return 0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (w.TrialFloor) return 0;
#endif
        if (w.Producer==0x54530107u && w.Field.Seed==204 && w.Digest==0x845b1ddbu) return 1608;
        if (w.Producer==Corrie && w.Field.Seed==232 && w.Digest==0x996ef6ceu) return 1008;
        if (w.Producer==Ridge && w.Field.Seed==204 && w.Digest==0xcdc194a5u) return 1446;
        return 0;
    }
    static unsigned Cell(int i,int j) {return unsigned((j+N)*Side+i+N);}
    static bool Physical(const TreeArt::Profile& p) {return p.Intent==TreeArt::Collision::ExistingProxy;}

    template<bool Independent>
    static Row Recruit(const World& w,const Site& s,const District& h,int i,int j,double x,double y,
                       double rank,unsigned salt)
    {
        const auto draw=[&](int n){return Coast::Unit(salt,i,j,24671+n);};
        const bool ridge=w.Producer==Ridge,corrie=w.Producer==Corrie;
        const double age=Independent ?
            Unit(.55+.48*Lineage::EcologyField(w).Noise(x,y,32.,24656)
                 +.17*h.Grove-.36*h.Pioneer+.25*(h.Mature-.35)+.26*(rank-.5)) :
            Unit(.55+.48*w.Field.Noise(x,y,32.,ridge ? 24656 : corrie ? 24636 : 24616)
                 +.23*h.Grove-.36*h.Pioneer+.26*(rank-.5));
        const double cold=Coast::Ramp(15.,74.,s.ElevationM);
        const double deposit=Coast::Ramp(.025,.13,s.SedimentM)*Coast::Ramp(.5,.72,s.Soil);
        const double hollow=Coast::Ramp(.31,.49,s.Moisture)*h.Shelter;
        const double fir=Unit((ridge ? .62-.34*deposit : corrie ? .12+.25*cold : .10)+
                              .37*cold+.36*s.Exposure-.21*h.Wet-.12*h.Pioneer);
        const bool small=draw(0)<.045+.21*(1.-age)+.06*h.Pioneer;
        const double fringe=corrie ? .42-.14*cold : ridge ? .17+.42*deposit : .25-.48*hollow;
        const bool birch=draw(1)<fringe+.48*h.Pioneer+.27*h.Wet;
        unsigned code;
        if (small) code=birch ? 301 : 201;
        else if (draw(2)<(Independent ? .54*fir+.46*h.Evergreen : fir))
            code=draw(3)<(Independent ? .025+.085*s.Exposure+.12*h.Fallen : .036+.10*s.Exposure) ? 103 :
                s.Exposure+.31*draw(4)>(ridge ? .46 : .66) ? 102 : 101;
        else code=birch ? 302 : h.Shelter+.25*age>.66 ? 202 : 203;
        const double size=.90+.16*(.61*draw(5)+.39*age);
        const auto id=(std::uint64_t(w.Field.Seed)<<32)|(std::uint64_t(j+N+1)<<16)|std::uint64_t(i+N+1);
        return {{id,code,x,y,s.ElevationM,size,360.*draw(6)},{s.Exposure,age},false,false};
    }

    // Exact disk versus either half of a 4 m square. Reflect the far
    // triangle about its right angle. The steepest touched face bounds
    // relief on every radial segment from the centre, including seams.
    static double Grade(const World& w,double x,double y,double r)
    {
        auto meets=[&](double a,double b){
            double u=std::max(0.,a),v=std::max(0.,b);
            if (u+v>4.)
            {
                u=std::clamp(.5*(a-b+4.),0.,4.);
                v=4.-u;
            }
            return (u-a)*(u-a)+(v-b)*(v-b)<=r*r+1.e-10;
        };
        double worst=0.;
        for (int j=int(std::floor((y-r)/4.));j<=int(std::floor((y+r)/4.));++j)
        for (int i=int(std::floor((x-r)/4.));i<=int(std::floor((x+r)/4.));++i)
        {
            const int k=Terra::Valley::Index(i+128,j+128);
            const double a=x-4.*i,b=y-4.*j;
            const double e=w.HeightCm(k+1),n=w.HeightCm(k+257);
            auto SampleGrade=[&](double z){worst=std::max(worst,(e-z)*(e-z)+(n-z)*(n-z));};
            if (meets(a,b)) SampleGrade(w.HeightCm(k));
            if (meets(4.-a,4.-b)) SampleGrade(w.HeightCm(k+258));
        }
        return std::sqrt(worst)/400.;
    }

    void Put(std::vector<unsigned>& index,unsigned cell,const Row& r)
    {
        Stand.push_back(r);
        index[cell]=unsigned(Stand.size());
        if (r.Original) ++Tally.Original; else ++Tally.Added;
        if (r.Slope) ++Tally.Slopes;
        if (Physical(*TreeArt::Find(r.Tree.Form))) ++Tally.Physical;
    }
    template<class Mask>
    bool Offer(std::vector<unsigned>& index,unsigned cell,int i,int j,const Row& r,const Mask& clear,double guard)
    {
        const auto& p=r.Tree;
        const auto& a=*TreeArt::Find(p.Form);
        const double foot=p.Scale*a.RootM+guard;
        if ((p.X*p.X+p.Y*p.Y)<(6.71+foot)*(6.71+foot) ||
            (p.X> -foot && p.X<68.+foot && std::abs(p.Y)<3.55+foot) ||
            (p.X>43.-foot && p.X<61.+foot && p.Y> -foot && p.Y<7.+foot) ||
            !clear(p.X,p.Y,foot))
        {
            ++Tally.MaskVeto;
            return true;
        }
        // At offsets >=3 the closest possible distance is 6.4064 m.
        // Root, proxy and crown thresholds are all smaller, including
        // 4.40 m Reach at maximum scale. Check previously signed rows too.
        for (int v=std::max(-N,j-2);v<=std::min(N-1,j+2);++v)
        for (int u=std::max(-N,i-2);u<=std::min(N-1,i+2);++u)
        {
            const unsigned at=index[Cell(u,v)];
            if (!at) continue;
            const auto& q=Stand[at-1].Tree;
            const auto& b=*TreeArt::Find(q.Form);
            const double d2=(p.X-q.X)*(p.X-q.X)+(p.Y-q.Y)*(p.Y-q.Y);
            const auto inside=[&](double distance){return d2<distance*distance;};
            const bool both=Physical(a) && Physical(b);
            // Keep 1.80 m clear between the two vertical capsules even
            // if both (.04,-.02) offsets rotate towards one another.
            if (both && inside(1.8+.205*(p.Scale+q.Scale)+guard)) {++Tally.ProxyVeto;return true;}
            if (inside(foot+b.RootM*q.Scale+.14)) {++Tally.RootVeto;return true;}
            // Crown interlock in mixed forest, light wells for juveniles.
            if (inside(std::max(both ? 2.46 : 1.63,
                              (both ? .46 : .36)*(a.CrownM*p.Scale+b.CrownM*q.Scale))))
            {
                ++Tally.CrownVeto;
                return true;
            }
        }
        if (Stand.size()>=MaxRows) return false;
        Put(index,cell,r);
        return true;
    }
};
}
