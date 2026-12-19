#include "InitialFloor.h"
#include "Verdant/Biosphere/Thicket.h"
#include <fstream>
#include <iomanip>
#include <numeric>
#include <set>

struct Terminal {int Form,Tier;double X,Y,Z;};
static constexpr Terminal Ends[]={
#include "CopseTips.inl"
};
struct Seat
{
    std::size_t Tests{};
    double Minimum=1.e5;
    void Check(const InitialFloor& stand,const W::Bud& b,const W::Fit& fit)
    {
        const auto up=FVector(-fit.East,-fit.North,1.).GetSafeNormal();
        const auto side=(up^FRotator(0.,b.Yaw,0.).Vector()).GetSafeNormal();
        const auto heading=side^up;
        const FVector origin(b.X,b.Y,fit.Z);
        const auto pivot=origin-up*(.08*b.Size);
        for (int k=0;k<=8;++k)
        {
            const double bearing=k*std::numbers::pi*.25;
            const auto lean=heading*std::cos(bearing)+side*std::sin(bearing);
            const auto tilted=(up+lean*(k ? .15 : 0.)).GetSafeNormal();
            const auto axis=up^tilted;
            const double cosA=up.X*tilted.X+up.Y*tilted.Y+up.Z*tilted.Z;
            for (const auto& tip:Ends)
            {
                if (unsigned(tip.Form)!=b.Code-521u) continue;
                const auto arm=(heading*tip.X+side*tip.Y+up*(tip.Z+8.))*(.01*b.Size);
                const auto cross=axis^arm;
                const auto p=pivot+arm+cross+(axis^cross)*(1./(1.+cosA));
                const double depth=stand.Ground(p.X,p.Y)-p.Z;
                assert(depth>0.);
                Minimum=std::min(Minimum,depth);
                ++Tests;
            }
        }
    }
};

static std::optional<W::Fit> Screen(const InitialFloor& s,const W::Bud& b)
{
    if (!s.Clear(b.X,b.Y,b.RadiusM)) return {};
    const double z=s.Ground(b.X,b.Y);
    if (z<=1.2+b.MaxGrade*b.SupportM*1.415+b.ReliefM || s.Floodplain(b.X,b.Y,z)) return {};
    return W::DryContact(*s.Land.Source,b,z,true);
}

static void Populate(const W::World& w,InitialFloor& s,W::Canopy& canopy,
                     W::Regeneration& work,std::uint64_t token)
{
    for (const auto& p:s.Parents) assert(canopy.Add(p));
    assert(canopy.Freeze(w) && work.Begin(canopy,w,token,s.Prior.size()));
    for (const auto& p:s.Prior) assert(work.Keep(p.X,p.Y,p.R));
    while (!work.Ready()) assert(work.Step(canopy,w,token,16));
}

// Terra's two dry eye-to-crest segments. Count conservative XY crossings.
// A crossing is a candidate for native occlusion review, not a blocked ray.
static void Transect(const InitialFloor& s,const std::vector<W::Bud>& under,
                     const std::vector<W::Bud>& shrubs,double x,double y,double endX,double endY)
{
    const double dx=endX-x,dy=endY-y;
    const auto distance=[&](double a,double b){
        const double t=std::clamp(((a-x)*dx+(b-y)*dy)/(dx*dx+dy*dy),0.,1.);
        return std::hypot(a-x-t*dx,b-y-t*dy);
    };
    int trees=0,canopies=0,herbs=0,extra=0,woody=0;
    double margin=1.e5;
    for (const auto& p:s.Parents)
    {
        const auto* form=Art::Find(p.Form);
        trees+=distance(p.X,p.Y)<=form->RootM*p.Scale;
        canopies+=distance(p.X,p.Y)<=form->CrownM*p.Scale;
        margin=std::min(margin,std::hypot(p.X-x,p.Y-y)-form->RootM*p.Scale);
    }
    for (const auto& p:s.Prior) herbs+=distance(p.X,p.Y)<=p.R;
    for (const auto& p:under) extra+=distance(p.X,p.Y)<=p.RadiusM;
    for (const auto& p:shrubs) woody+=distance(p.X,p.Y)<=p.RadiusM;
    std::printf("toward=%.0f,%.0f roots=%d crowns=%d prior=%d low=%d shrubs=%d eye_root_gap=%.3f\n",
        endX,endY,trees,canopies,herbs,extra,woody,margin);
}

static void Test(W::World w,const char* file)
{
    InitialFloor s(w,true);
    if (w.Producer==V::Drumlins::Producer)
    {
        for (const auto& p:s.Roots117)
            if (p.X>=43. && p.X<=50. && std::abs(p.Y)<1.06)
                std::printf("trail x=%.5f y=%.5f moss=%d cell=%d,%d,%d\n",p.X,p.Y,
                    int(p.Kind==Mosaic::Herb::Moss),p.I,p.J,p.K);
        std::ofstream vale("Walk118.csv");
        vale<<std::setprecision(17)<<"Code,X,Y,Z,Size,Tall,Nx,Ny,Nz,Hx,Hy\n";
        for (const auto& g:s.Captured)
            if (g.X>=20. && g.X<=96. && std::abs(g.Y)<=44.)
                vale<<g.Code<<','<<g.X<<','<<g.Y<<','<<g.Z<<','<<g.Size<<','<<g.Tall<<','
                    <<g.Up.X<<','<<g.Up.Y<<','<<g.Up.Z<<','<<g.Bearing.X<<','<<g.Bearing.Y<<'\n';
        vale.close();
        assert(vale);
    }
    constexpr std::uint64_t token=75;
    W::Canopy canopy,second;
    W::Regeneration work,other;
    W::Thicket plan,replay,stale,missing;
    assert(!missing.Begin(canopy,w,token,work));
    Populate(w,s,canopy,work,token);
    const auto ready=work.Resolve(canopy,w,token);
    assert(ready);
    const auto prefix=*ready;
    const std::vector<W::Bud> original(prefix.begin(),prefix.end());
    std::size_t passed=0;
    for (const auto& p:prefix) passed+=Screen(s,p).has_value();
    if (w.Producer==V::Till::Producer)
        assert(w.Digest==0x9d70615fu && s.Parents.size()==1498 && s.Prior.size()==15804 &&
               s.Captured.size()==12007 && passed==6845);
    if (w.Producer==V::Drumlins::Producer) assert(passed==7396 && s.Captured.size()==13100);
    const auto start=Clock::now();
    assert(plan.Begin(canopy,w,token,work));
    const double setup=Milliseconds(start);
    std::vector<double> steps;
    while (!plan.Ready())
    {
        assert(!plan.Resolve(canopy,w,token,work));
        const auto tick=Clock::now();
        assert(plan.Step(canopy,w,token,work,16));
        steps.push_back(Milliseconds(tick));
    }
    std::sort(steps.begin(),steps.end());
    const auto result=plan.Resolve(canopy,w,token,work);
    assert(result);
    const auto rows=*result;
    assert(!rows.empty() && rows.size()<=canopy.Count()*W::Thicket::PerParent);
    assert(std::ranges::equal(original,*work.Resolve(canopy,w,token)));
    assert(!plan.Resolve(canopy,w,token+1,work));
    ++w.Producer;
    assert(!plan.Resolve(canopy,w,token,work));
    --w.Producer;
    ++w.Digest;
    assert(!plan.Resolve(canopy,w,token,work));
    --w.Digest;
    assert(stale.Begin(canopy,w,token,work) && stale.Step(canopy,w,token,work,1) &&
           !stale.Step(canopy,w,token+1,work,1) && !stale.Resolve(canopy,w,token,work));
    std::mt19937 rng(88);
    std::shuffle(s.Parents.begin(),s.Parents.end(),rng);
    std::shuffle(s.Prior.begin(),s.Prior.end(),rng);
    Populate(w,s,second,other,token+1);
    assert(replay.Begin(second,w,token+1,other));
    while (!replay.Ready()) assert(replay.Step(second,w,token+1,other,1+rng()%41));
    const auto reordered=replay.Resolve(second,w,token+1,other);
    assert(reordered && std::ranges::equal(rows,*reordered));
    assert(!plan.Resolve(second,w,token+1,other));

    // An edit just across the *second* 4 m bin has a 3 m held radius.
    // It must veto a wide shrub even where a single-bin search would miss.
    bool challenged=false;
    for (const auto& b:rows)
    {
        const double across=b.RadiusM+W::Thicket::GapM+3.-.001;
        if (std::floor((b.X+across)/4.)-std::floor(b.X/4.)!=2.) continue;
        W::Regeneration edited;
        W::Canopy rebuilt;
        W::Thicket changed;
        s.Prior.push_back({b.X+across,b.Y,3.});
        Populate(w,s,rebuilt,edited,token+2);
        s.Prior.pop_back();
        assert(changed.Begin(rebuilt,w,token+2,edited));
        while (!changed.Ready()) assert(changed.Step(rebuilt,w,token+2,edited,13));
        const auto updated=changed.Resolve(rebuilt,w,token+2,edited);
        assert(updated && !std::ranges::any_of(*updated,[&](const auto& p){return p.Id==b.Id;}));
        assert(!plan.Resolve(rebuilt,w,token+2,edited));
        challenged=true;
        break;
    }
    assert(challenged);
    std::multimap<double,StockFixture::Rock> occupied;
    std::set<std::uint64_t> ids;
    for (const auto& p:s.Prior) occupied.emplace(p.X,p);
    for (const auto& p:s.Parents)
    {
        occupied.emplace(p.X,StockFixture::Rock{p.X,p.Y,std::max(.32,Art::Find(p.Form)->RootM*p.Scale)});
        ids.insert(p.Id);
    }
    for (const auto& p:prefix)
    {
        occupied.emplace(p.X,StockFixture::Rock{p.X,p.Y,p.RadiusM+.025});
        ids.insert(p.Id);
    }
    std::map<unsigned,int> counts;
    std::map<std::uint64_t,unsigned> group;
    std::vector<W::Bud> accepted;
    std::ofstream poses(file);
    poses<<std::setprecision(17)<<"Id,Parent,Code,X,Y,Z,Yaw,Size,East,North,Radius,Sun,Moisture,Shade\n";
    Seat seat;
    int seam=0,near=0,west=0;
    double road=1.e5,space=1.e5;
    std::uint64_t hash=14695981039346656037ull;
    for (const auto& b:rows)
    {
        const auto* art=Copse::Find(b.Code);
        assert(art && b.StemClass==1 && b.RadiusM==art->TiltedM*b.Size);
        assert(ids.contains(b.Parent) && ids.insert(b.Id).second);
        const double edge=b.RadiusM+W::Thicket::GapM;
        assert(std::hypot(b.X,b.Y)>std::sqrt(45.)+edge &&
               (b.X<43.-edge || b.X>61.+edge || b.Y< -edge || b.Y>7.+edge));
        if (b.X>=-edge && b.X<=68.+edge)
        {
            assert(std::abs(b.Y)>3.55+edge);
            road=std::min(road,std::abs(b.Y)-b.RadiusM);
        }
        for (auto it=occupied.lower_bound(b.X-5.);it!=occupied.end() && it->first<=b.X+5.;++it)
        {
            const auto& p=it->second;
            const double margin=std::hypot(b.X-p.X,b.Y-p.Y)-edge-p.R;
            assert(margin>=-1.e-10);
            space=std::min(space,margin);
        }
        occupied.emplace(b.X,StockFixture::Rock{b.X,b.Y,edge});
        const auto fit=Screen(s,b);
        if (!fit) continue;
        seat.Check(s,b,*fit);
        const auto site=w.At(b.X,b.Y);
        const auto f=canopy.At(w,b.X,b.Y);
        assert(site && f && f->Sun>=.16 && !W::DryContact(w,b,fit->Z,false) &&
               !W::DryContact(w,b,fit->Z+.04,true));
        accepted.push_back(b);
        hash=((hash^b.Id)*1099511628211ull^b.Code)*1099511628211ull;
        ++counts[b.Code];
        ++group[b.Parent];
        near+=b.X>=0. && b.X<68. && std::abs(b.Y)<12.;
        west+=b.X<0.;
        seam+=std::floor((b.X-edge)/12.)!=std::floor((b.X+edge)/12.) ||
              std::floor((b.Y-edge)/12.)!=std::floor((b.Y+edge)/12.);
        poses<<b.Id<<','<<b.Parent<<','<<b.Code<<','<<b.X<<','<<b.Y<<','<<fit->Z<<','<<b.Yaw<<','
             <<b.Size<<','<<fit->East<<','<<fit->North<<','<<b.RadiusM<<','<<f->Sun<<','
             <<site->Moisture<<','<<f->Shade<<'\n';
    }
    if (w.Producer==V::Till::Producer || w.Producer==0x5453010eu)
    {
        std::vector<W::Bud> under;
        for (const auto& p:prefix) if (Screen(s,p)) under.push_back(p);
        Transect(s,under,accepted,-300.485281,288.485281,-292.,280.);
        Transect(s,under,accepted,-392.,44.,-404.,44.);
    }
    poses.close();
    assert(poses && west && seam && counts.size()==4 && group.size()<accepted.size());
    if (w.Producer==V::Till::Producer) assert(hash==0xf2878cb5e90c3c69ull);
    if (w.Producer==V::Drumlins::Producer) assert(hash==0x83f1085767e76715ull);
    if (w.Producer==0x5453010eu) assert(hash==0x7603c2a07b914ea8ull);
    std::printf("prefix=%zu/%zu proposed=%zu accepted=%zu parents=%zu ids=%016llx near=%d west=%d "
                "seams=%d road=%.4f free=%.5f tips=%zu burial_cm=%.4f\n",
                passed,prefix.size(),rows.size(),accepted.size(),group.size(),hash,near,west,seam,
                road,space,seat.Tests,100.*seat.Minimum);
    for (const auto& [code,n]:counts) std::printf(" %u=%d",code,n);
    std::printf(" setup=%.4fms plan=%.4fms steps=%zu p95=%.4fms max=%.4fms bytes=%zu\n",
        setup,std::accumulate(steps.begin(),steps.end(),0.),steps.size(),steps[steps.size()*95/100],
        steps.back(),plan.Bytes());
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field field{204,512.,84.};
    Test(V::Till::Generate(field),"Till.csv");
    Test(V::Drumlins::Generate(field),"Drumlins.csv");
#if __has_include("Verdant/Terra/Storm.h")
    Test(V::Storm::Generate(field),"Storm.csv");
#endif
}
