// Reconstruct the editor controls and measured local field transects.
// Inputs are the saved Windward map settings and the original 31 groups.
#include "PrecisionStand.h"
#include <cstdio>
#include <string_view>

static std::vector<Plant> Accepted(PrecisionStand& s,bool proof)
{
    WalkPlan plan(true,true);
    StockMasks masks;
    for (int n=0;n<160 && plan.State()!=WalkStage::Ready;++n)
        plan.Advance(s,masks,[](const Plant&){return true;});
    std::vector<Plant> all;
    Key ids=14695981039346656037ull,full=ids;
    assert(plan.OfferAll(s,masks,[&](const Plant& p){
        all.push_back(p);
        ids=(ids^p.Id)*1099511628211ull;
        full=PlacementDigest(full,p);
    }));
    assert(all.size()==296 && ids==0x8a792f54428d106eull && full==0x1dc77b6e7bd2fd0dull);
    if (proof)
    {
        for (const auto& p:all)
        {
            std::printf("VERDANT_ROOT %016llx %d",p.Id,int(p.Kind));
            for (double v:{p.X,p.Y,p.Z,p.East,p.North,p.YawDegrees,p.Scale,p.Height,p.Pad,p.Space,p.Suitability})
                std::printf(" %016llx",std::bit_cast<Key>(v));
            std::puts("");
        }
        std::printf("VERDANT_WALK phase=5 state=6 fixture=1 offered=%zu ids=%016llx full=%016llx\n",all.size(),ids,full);
        return all;
    }
    std::printf("accepted,%zu,%016llx,%016llx\n",all.size(),ids,full);
    for (size_t i=0;i<all.size();++i)
    {
        const auto& p=all[i];
        std::printf("root,%s,%016llx,%s,%.12f,%.12f,%.12f,%.12f,%.12f,%.12f,%.12f,%.12f,%.12f\n",
            i<216 ? "walk" : i<237 ? "bank" : "drift",p.Id,Library[int(p.Kind)].Name,
            p.X,p.Y,p.Z,p.East,p.North,p.YawDegrees,p.Scale,p.Height,p.Space);
    }
    return all;
}

static void Screening(const PrecisionStand& s,const std::vector<Plant>& all)
{
    StockMasks edits;
    WalkRoots roots(true);
    while (!roots.Ready()) assert(roots.Scan(s,101));
    int bank=0;
    for (int i=0;i<FordTiles;++i)
    {
        const auto r=FordTile(s.Field,i);
        Bank channel;
        assert(IndexBank(r,s,channel));
        WalkMasks<StockMasks> limits{roots,channel,edits};
        WalkFloor<PrecisionStand,StockMasks> land{{s,limits}};
        Tile tile;
        assert(Prepare(r,land,tile)==Status::Ready);
        int outside=0,shelf=0,space=0;
        for (const auto& p:tile.Plants())
        {
            const double d=channel.Distance(p.X,p.Y);
            if (d>1.85) ++outside;
            else if (!BankOpening(s,p,d)) ++shelf;
            else if (!Access(p.X,p.Y,p.Space) || !land.Clear(p.X,p.Y,p.Space).value()) ++space;
            else {assert(p==all.at(216+bank));++bank;}
        }
        std::printf("screen,%d,%d,post_competition=%d,outer=%d,opening=%d,space=%d,kept=%d\n",
                    r.X,r.Y,tile.Count,outside,shelf,space,tile.Count-outside-shelf-space);
    }
    assert(bank==21);
    std::vector<Prospect> proposals;
    const std::span<const Plant> prior{all.data(),237};
    for (int n=0;n<DriftCells;++n)
    {
        const int i=n%5+7,j=n/5-2;
        const auto r=WalkTile(s.Field,2*(i/2)+int(j>=0));
        Bank channel;
        assert(IndexBank(r,s,channel));
        WalkMasks<StockMasks> limits{roots,channel,edits};
        WalkFloor<PrecisionStand,StockMasks> land{{s,limits}};
        assert(SurveyDrift(i,j,s.Field,land,prior,{},proposals)==Status::Ready);
    }
    int thinned=0;
    for (auto& a:proposals)
        if (std::any_of(proposals.begin(),proposals.end(),[&](const auto& b){
            return Dominates(b,a) && Overlap(a.Value,b.Value);
        })) ++thinned;
    assert(proposals.size()-thinned==59);
    std::printf("screen,meadow,eligible=%zu,lost_competition=%d,kept=59\n",proposals.size(),thinned);
}

static void Transect(const PrecisionStand& s,const std::vector<Plant>& all)
{
    for (int start=60;start<96;start+=3)
    {
        // 3 m by 18 m sampling area across both shoulders, 216 half-metre samples.
        double z=0.,sand=0.,soil=0.,damp=0.,rock=0.,water=0.,canopy=0.,grass=0.,bank=100.;
        int n=0,stock=0,infill=0,strand=0;
        const auto inside=[&](double x,double y){
            return x>=start && x<start+3. && std::abs(y)>=3. && std::abs(y)<12.;
        };
        for (int i=0;i<6;++i)
        for (int j=-24;j<24;++j)
        {
            const double x=start+i*.5+.25,y=j*.5+.25;
            if (!inside(x,y)) continue;
            const double h=s.Ground(x,y);
            const double e=s.Ground(x+1.,y),w=s.Ground(x-1.,y),a=s.Ground(x,y+1.),b=s.Ground(x,y-1.);
            double gap;
            const auto crowns=s.Cover(x,y,gap);
            const auto distance=s.BankDistance(x,y);
            const auto site=Windward(s.Field,x,y,h,.5*(e-w),.5*(a-b),e+w+a+b-4.*h,crowns,distance-Bank::Radius);
            const auto f=Coast::FootSurfaceAt(s.Field,7,x,y,h,site.Patch.Grade);
            assert(site.Valid());
            z+=h;sand+=f.Sand;soil+=f.Soil;damp+=f.Damp;rock+=f.Rock;grass+=f.Grass;
            water+=site.Patch.Water;canopy+=site.Patch.Canopy;bank=std::min(bank,distance);
            ++n;
        }
        for (int g=5;g<31;++g)
        for (const auto& t:s.Plants[g])
            if (inside(t.Location.X*.01,t.Location.Y*.01))
                (g>=20 ? strand : stock)++;
        for (const auto& p:all)
            if (inside(p.X,p.Y)) ++infill;
        std::printf("belt,%d,%d,stock=%d,infill=%d,shore=%d,z=%.3f,sand=%.3f,soil=%.3f,grass=%.3f,damp=%.3f,rock=%.3f,water=%.3f,canopy=%.3f,river_m=%.2f\n",
            start,n,stock,infill,strand,z/n,sand/n,soil/n,grass/n,damp/n,rock/n,water/n,canopy/n,bank);
    }
}

int main(int argc,char** argv)
{
    PrecisionStand s;
    s.StockShade=s.SampleGround=true;
    const bool proof=argc==2 && std::string_view(argv[1])=="--proof";
    const auto all=Accepted(s,proof);
    if (proof) return 0;
    Screening(s,all);
    Transect(s,all);
}
