// Isolate the evaluation order and storage precision used by Water.cpp,
// Creek.cpp and FWindwardStand. Keep the original fixture masks frozen.
// This never reads or alters native data. Compare native evidence separately.
#include "WalkStand.h"
#include <cstdio>
#include <set>
#if __has_include("Verdant/Biosphere/Ford.h")
#include "BankDepth.h"
#include "CoastDischarge.h"
#include "Hydrology/Section.h"
#endif

using namespace Verdant::Biosphere;

struct StockMasks
{
    bool Current() const {return true;}
    bool Covers(const Request&) const {return true;}
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key) const {return false;}
};

struct PrecisionStand:WalkStand
{
    // Build just the local set of coarse patches that store creek nodes.
    std::set<std::pair<int,int>> Patches;
    mutable std::map<std::pair<int,int>,double> Heights;
    bool SampleGround=false,StockShade=false;
    PrecisionStand()
    {
        const auto& r=River;
        for (int i=1;i<r.Count;++i)
        {
            const auto& a=r.Path[i-1];
            const auto& b=r.Path[i];
            const double half=std::max(r.Width[i-1],r.Width[i]);
            const double apron=std::max(r.Apron[i-1],r.Apron[i]);
            const double pad=half+.09+std::min(3.,1.54*apron+.11)+1.36+r.Pitch;
            for (int y=int(std::floor((std::min(a.Y,b.Y)-pad)/r.Cell));y<=std::floor((std::max(a.Y,b.Y)+pad)/r.Cell);++y)
            for (int x=int(std::floor((std::min(a.X,b.X)-pad)/r.Cell));x<=std::floor((std::max(a.X,b.X)+pad)/r.Cell);++x)
                Patches.emplace(x,y);
        }
    }
    std::optional<double> Node(int i,int j) const
    {
        const int d=River.Divisions;
        const auto f=Coast::RillFace(double(i)/d,double(j)/d);
        const int x=int(std::floor(double(i)/d)),y=int(std::floor(double(j)/d));
        if (!Patches.contains({x,y}) && (i%d || !Patches.contains({x-1,y})) &&
            (j%d || !Patches.contains({x,y-1})) && (i%d || j%d || !Patches.contains({x-1,y-1}))) return {};
        auto [it,added]=Heights.try_emplace({i,j},0.);
        if (added)
        {
            const int k=(f.Y+128)*257+128+f.X;
            const auto h=f.At(Grid[k],Grid[k+f.Step],Grid[k+257*f.Step]);
            const auto v=River.Vertex(Field,i*River.Pitch,j*River.Pitch,h*.01);
            // BedAt subtracts two FVector4f components before widening.
            it->second=float(100.*(v.Bed+v.Depth))-float(v.Depth*100.);
        }
        return it->second;
    }
    double Ground(double x,double y) const
    {
        if (!SampleGround) return WalkStand::Ground(x,y);
        const double px=x*100.,py=y*100.,pitch=River.Pitch*100.;
        const auto f=Coast::RillFace(px/pitch,py/pitch);
        const auto a=Node(f.X,f.Y),b=Node(f.X+f.Step,f.Y),c=Node(f.X,f.Y+f.Step);
        if (a && b && c) return f.At(*a,*b,*c)*.01;
        const double u=px/400.+128.,v=py/400.+128.;
        const int k=int(v)*257+int(u);
        const double s=u-int(u),t=v-int(v);
        return .01*(s+t<=1. ? Grid[k]*(1.-s-t)+Grid[k+1]*s+Grid[k+257]*t :
            Grid[k+258]*(s+t-1.)+Grid[k+1]*(1.-t)+Grid[k+257]*(1.-s));
    }
    double Cover(double x,double y,double& nearRoot) const
    {
        if (!StockShade) return WalkStand::Cover(x,y,nearRoot);
        nearRoot=1000.;
        double shade=0.;
        const int i=int(std::floor(x/3.65)),j=int(std::floor(y/3.65));
        for (auto& t:Trees)
        {
            if (std::abs(i-t.I)>2 || std::abs(j-t.J)>2) continue;
            const double dx=t.X*100.*.01-x,dy=t.Y*100.*.01-y;
            const double d=std::sqrt(dx*dx+dy*dy);
            shade+=.56*(1.-Coast::Ramp(1.,6.6,d));
            nearRoot=std::min(nearRoot,d);
        }
        return Mosaic::Sat(shade);
    }
};

using Group=std::vector<Plant>;
static Group Run(PrecisionStand& s,bool banks=false)
{
#if __has_include("Verdant/Biosphere/Ford.h")
    WalkPlan plan(banks);
#else
    // This test also applies to Core 0fe3720f without the ford trial.
    assert(!banks);
    WalkPlan plan;
#endif
    StockMasks edits;
    for (int i=0;i<100 && plan.State()!=WalkStage::Ready;++i)
        plan.Advance(s,edits,[](const Plant&){return true;});
    Group result;
    assert(plan.OfferAll(s,edits,[&](const Plant& p){result.push_back(p);}));
    assert(plan.Indexed()==(banks ? 980 : 809) && result.size()==(banks ? 237 : 216));
    return result;
}

static Key Compare(const Group& prior,const Group& points)
{
    Key ids=14695981039346656037ull,full=ids;
    int changed=0;
    double z=0.,tilt=0.,height=0.,score=0.;
    for (size_t i=0;i<points.size();++i)
    {
        const auto& a=prior[i];
        const auto& p=points[i];
        ids=(ids^p.Id)*1099511628211ull;
        full=PlacementDigest(full,p);
        assert(a.Id==p.Id && a.Kind==p.Kind && a.X==p.X && a.Y==p.Y &&
            a.YawDegrees==p.YawDegrees && a.Scale==p.Scale && a.Pad==p.Pad && a.Space==p.Space);
        if (a==p) continue;
        ++changed;
        z=std::max(z,std::abs(p.Z-a.Z));
        tilt=std::max(tilt,std::hypot(p.East-a.East,p.North-a.North));
        height=std::max(height,std::abs(p.Height-a.Height));
        score=std::max(score,std::abs(p.Suitability-a.Suitability));
    }
    assert(ids==(points.size()==216 ? 0xd4249be093f4ba08ull : 0x2cd7db2742090b2full));
    std::printf("ids=%016llx full=%016llx different=%d max_z_mm=%.9g tilt=%.9g scale_z=%.9g score=%.9g\n",
        ids,full,changed,z*1000.,tilt,height,score);
    assert(z<.00001 && tilt<.0001 && height<.0001 && score<.0001);
    return full;
}

#if __has_include("Verdant/Biosphere/Ford.h")
// Mirror the existing ReachFields fixture. This is the rock-free reference
// fit, not a substitute for native Confluence::AtReach on the loaded island.
static void CheckReach(const PrecisionStand& s,const Group& proposed)
{
    const auto cm=[&](int k){return s.Grid.at(k);};
    const auto route=Coast::TraceCreek(s.Field,7,true,cm);
    Coast::Catchment basin;
    basin.Gather(route,cm);
    Coast::Rill river=s.River;
    river.FocusRapids();
    Coast::Discharge fit;
    fit.Build(s.Field,river,[&](double x,double y){return s.Base(x,y);},true,&route,&basin);
    assert(fit.Spring>0. && fit.Rate>fit.Spring);
    std::printf("reference spring=%.6f mouth=%.6f\n",fit.Spring,fit.Rate);
    const auto rate=[&](double x,double y,double wet){
        return Confluence::ProjectSection<FVector>(s.Course,fit.Supply,
            Coast::Discharge::Subdivisions,x*100.,y*100.,wet);
    };
    WalkRoots roots(true);
    while (!roots.Ready()) assert(roots.Scan(s));
    StockMasks edits;
    int grass=0,duff=0;
    double grassSun=0.,duffSun=0.,minGap=100.;
    for (double wet:{0.,.25,.50,.75,1.})
    {
        std::set<int> sections;
        double lo=100.,hi=0.;
        int channels=0,rims=0;
        for (const auto& p:proposed)
        {
            if (p.X>=0.) continue;
            assert(!Submerged(s,p.X,p.Y,wet));
            assert(CheckBankContacts(s,p,[&](double x,double y,bool channel){
                if (Submerged(s,x,y,wet)!=channel) return false;
                if (!channel) {++rims;return true;}
                const auto q=rate(x,y,wet);
                assert(q.Segment>=0 && q.RateM3s>0. && std::isfinite(q.RateM3s));
                assert(std::abs(q.RateM3s-fit.Target(double(q.Segment)+q.Fraction)*Coast::Supply(wet))<1.e-10);
                sections.insert(q.Segment);
                lo=std::min(lo,q.RateM3s);
                hi=std::max(hi,q.RateM3s);
                ++channels;
                return true;
            }));
            if (wet!=0.) continue;
            const Request r{s.Field,7,int(std::floor(p.X/12.)),int(std::floor(p.Y/12.)),1,1};
            Bank channel;
            for (int k=1;k<s.Course.Num();++k)
            {
                const auto a=s.Course[k-1]*.01,b=s.Course[k]*.01;
                assert(channel.Include(r,a.X,a.Y,b.X,b.Y));
            }
            WalkMasks<StockMasks> masks{roots,channel,edits};
            WalkFloor<PrecisionStand,StockMasks> land{{s,masks}};
            const auto site=land.Read(p.X,p.Y);
            assert(site.Valid() && land.Clear(p.X,p.Y,p.Space).value_or(false));
            if (p.Kind==Herb::Sedge || p.Kind==Herb::Reed) {++grass;grassSun+=site.Sun;}
            else {++duff;duffSun+=site.Sun;}
            List<RetainedRoot> kept;
            assert(IndexRetained(r,5,s,kept));
            for (const auto& other:kept)
                minGap=std::min(minGap,std::hypot(p.X-other.X,p.Y-other.Y)-p.Space-other.Radius);
        }
        assert(channels==21 && rims==8*channels && sections.size()>1);
        std::printf("wet=%.2f channels=%d rims=%d reaches=%zu fitted_m3s=%.6f..%.6f\n",
            wet,channels,rims,sections.size(),lo,hi);
    }
    assert(minGap>=0. && grass==12 && duff==9);
    // The lighter drain margin and shaded duff should remain distinct.
    // This is Mosaic's long-term proxy, independent of current shadows.
    assert(grassSun/grass>duffSun/duff);
    std::printf("min_retained_gap_m=%.6f grass=%d proxy_sun=%.4f duff=%d proxy_sun=%.4f\n",
        minGap,grass,grassSun/grass,duff,duffSun/duff);
    fit.Supply.clear();
    assert(rate(-5.84,-16.98,0.).Segment<0);
}
#endif

int main()
{
    PrecisionStand s;
    const auto base=Run(s);
    std::printf("fixture ");
    assert(Compare(base,base)==0xb1cdd5e5680f276full);
    s.SampleGround=true;
    std::printf("cm_floor ");
    Compare(base,Run(s));
    s.StockShade=true;
    std::printf("cm_floor_and_stock_shade ");
    const auto full=Compare(base,Run(s));
    // Exact native receipt for the recorded x64 MSVC /fp:precise inputs.
    assert(full==0x9df34a0a4d031e5cull);
    std::puts("PASS matches 107-ValleyLiveC");
#if __has_include("Verdant/Biosphere/Ford.h")
    const auto trial=Run(s,true);
    CheckReach(s,trial);
    s.SampleGround=false;
    s.StockShade=false;
    std::printf("projected_ford_before_live_contacts ");
    assert(Compare(Run(s,true),trial)==0xcca16c112f5ccec7ull);
#endif
}
