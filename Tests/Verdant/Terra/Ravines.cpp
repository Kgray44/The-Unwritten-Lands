#include "UplandsFixture.h"
#include "Verdant/Terra/RavinesStudy.h"

namespace R=Terra::Valley::Ravines;

static void Compare(const V::World& original,const V::World& changed)
{
    assert(changed.Nodes.size()==V::Count && changed.FillM3==original.FillM3);
    assert(changed.Course.Count==original.Course.Count);
    for (int i=0;i<original.Course.Count;++i)
    {
        const auto& a=original.Course.Points[i];
        const auto& b=changed.Course.Points[i];
        assert(a.Index==b.Index && a.DistanceM==b.DistanceM && a.Fraction==b.Fraction);
    }
    int lower=0,higher=0,minDelta=0,maxDelta=0,halo=0,reroute=0,area=0,volume=0,mass=0;
    int strip=0,fan=0,bench=0,rock=0,chute=0,samples=0;
    double maxGrade=0.,mean=0.;
    auto outlet=[](const V::World& w,int k){
        while (R::Wall::Inside(k)) k=w.Nodes[k].Receiver;
        return k;
    };
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=original.Nodes[k];
        const auto& b=changed.Nodes[k];
        assert(a.CoastM==b.CoastM && a.ChannelM==b.ChannelM);
        const int x=V::X(k),y=V::Y(k);
        if (!R::Wall::Inside(k))
        {
            if (a==b) continue;
            // The cardinal derivative ring may change curvature, slope,
            // exposure and the fields derived from those. Nothing else.
            assert(R::Wall::Inside(k-1) || R::Wall::Inside(k+1) ||
                   R::Wall::Inside(k-V::Width) || R::Wall::Inside(k+V::Width));
            auto expected=a;
            expected.Curvature=b.Curvature; expected.Exposure=b.Exposure;
            expected.Moisture=b.Moisture; expected.Soil=b.Soil;
            expected.Bedrock=b.Bedrock; expected.Substrate=b.Substrate;
            assert(b==expected);
            ++halo;
            continue;
        }
        assert(outlet(original,k)==outlet(changed,k));
        assert(b.Cm>1200 && b.TalusM>=0. && b.TalusM<=b.SedimentM);
        const int d=b.Cm-a.Cm;
        assert(std::abs(.01*d-(b.SedimentM-a.SedimentM-b.ScourM+a.ScourM))<.000002);
        lower+=d<0; higher+=d>0; mass+=d; volume+=std::max(d,0);
        minDelta=std::min(minDelta,d); maxDelta=std::max(maxDelta,d);
        reroute+=a.Receiver!=b.Receiver; area+=a.AreaM2!=b.AreaM2;
        strip+=b.ScourM>a.ScourM+.5;
        fan+=b.TalusM>a.TalusM+.5 && b.Substrate==Terra::Cover::Scree;
        for (int sign:{1,-1})
        {
            const double gx=(b.Cm-changed.HeightCm(k+sign))*.0025;
            const double gy=(b.Cm-changed.HeightCm(k+sign*V::Width))*.0025;
            maxGrade=std::max(maxGrade,std::hypot(gx,gy));
        }
        if (x<48 || x>96 || y>40) continue;
        const auto first=*original.At(x,y),second=*changed.At(x,y);
        const double angle=std::acos(std::clamp(first.NormalX*second.NormalX+
            first.NormalY*second.NormalY+first.NormalZ*second.NormalZ,-1.,1.))*180./std::numbers::pi;
        mean+=angle; ++samples;
        bench+=first.NormalZ<.75 && second.NormalZ>.8;
        rock+=first.NormalZ>.5 && second.NormalZ<.48;
        chute+=b.Cm+100<changed.HeightCm(k-1) && b.Cm+100<changed.HeightCm(k+1);
    }
    std::printf("lower=%d raised=%d cm=%d:%d halo=%d reroute=%d area=%d net_cm=%d net_shift_m3=%.2f "
        "deep_scour=%d talus=%d max_grade=%.4f face_n=%d mean_turn=%.3f bench=%d steep=%d draws=%d\n",
        lower,higher,minDelta,maxDelta,halo,reroute,area,mass,.16*volume,
        strip,fan,maxGrade,samples,mean/samples,bench,rock,chute);
    std::fflush(stdout);
    assert(mass==0 && std::abs(changed.Cost.BalanceErrorM3)<1.e-6);
    assert(lower==168 && higher==151 && minDelta==-329 && maxDelta==353);
    assert(reroute>0 && area>0 && maxGrade<3.4 && mean/samples>10.);
    assert(strip>=80 && fan>=90 && bench>=6 && rock>=12 && chute>=3);
}

static Coast::Discharge Fit(const V::World& w)
{
    const bool fresh=w.Producer==R::Producer;
    const auto f=w.Field;
    const auto grid=Verdant::FValleyGrid::Prepare(f,w);
    assert(grid && grid->Digest()==w.Digest);
    const auto z=[&](int k){return grid->HeightCm(k);};
    const auto ground=[&](double x,double y){return *grid->UncutMetres(x,y);};
    Coast::Rill r;
    r.Build(f,w.Course,z,true,true,true);
    r.FocusRapids();
    std::vector<Coast::StoneSite> sites;
    const auto obstacles=Obstacles(w,r,&sites);
    assert(sites.size()==1);
    r.Rocks=obstacles;
    Coast::Catchment basin;
    basin.Gather(w.Course,z);
    Coast::Discharge q;
    auto start=Clock::now();
    q.Build(f,r,ground,true,&w.Course,&basin);
    const double fit=Elapsed(start);
    start=Clock::now();
    const auto result=fresh?R::Inspect(f,8,w,r,q):U::Inspect(f,8,w,r,q);
    const double checkMs=Elapsed(start);
    assert(result && !A::Matches(f,8,w.Producer,w.Digest));
    const auto& p=result->Route;
    const auto walk=Approach(w,r,p,grid);
    const auto keep=[](const auto& s,const auto& h){return V::BoulderSupported(8,s,h);};
    const StockFixture stand(w,keep);
    const auto burial=Seated(w,r,sites[0]);
    std::printf("id=%08x origin=%.2f end=%.2f grade=%.6f starts=%d margins=%.4f/%.4f/%.4f "
        "local_stock=%zu/%zu length=%.2f sections=%zu q=%.9f basin=%.0f bank=%.4f rock_burial=%.6f "
        "flux_err=%.8g fit_ms=%.3f gate_ms=%.3f waterline=%.2f\n",w.Digest,p.OriginM,p.WalkEndM,
        p.MaxGrade,walk.Starts,walk.Forward,walk.Cross,walk.Resume,stand.Trees.size(),stand.Stones.size(),
        r.Path[r.Count-1].Along,q.Supply.size(),q.Rate,q.AreaM2,p.BankClearanceM,burial,
        result->MaxFluxErrorM3s,fit,checkMs,Waterline(w));
    std::fflush(stdout);
    assert(walk.Clear() && walk.Starts==8 && burial>.22);
    assert(walk.Forward>3.06 && walk.Cross>9.32 && walk.Resume>3.37);
    assert(p.BankClearanceM>31.44 && p.MaxGrade<.142 && p.OriginM==.01*1337 && p.WalkEndM==.01*1098);
    assert(stand.Trees.size()==(fresh?636u:630u) && stand.Stones.size()==(fresh?1092u:1091u));
    if (fresh)
    {
        assert(!U::Inspect(f,8,w,r,q) && !R::Inspect(f,7,w,r,q));
        auto coarse=r;
        coarse.Divisions=8;
        assert(!R::Inspect(f,8,w,coarse,q));
        auto bad=w;
        bad.Producer=U::Producer;
        assert(!R::Inspect(f,8,bad,r,q));
        bad=w; ++bad.Nodes[A::NodeAt(76,24)].Cm;
        assert(!R::Inspect(f,8,bad,r,q));
        auto stale=q;
        stale.Gains[3]=NAN;
        assert(!R::Inspect(f,8,w,r,stale));
        stale=q; stale.Gains[500]*=.8;
        assert(!R::Inspect(f,8,w,r,stale));
        auto missing=obstacles;
        missing[0].Top+=.01; r.Rocks=missing;
        assert(!R::Inspect(f,8,w,r,q));
        r.Rocks={};
        assert(!R::Inspect(f,8,w,r,q));
    }
    else assert(!R::Inspect(f,8,w,r,q));
    return q;
}

// Eye poses from 114-Uplands205A CSV shot events 620, 704 and 749.
// Fixed 1280 x 720 and estimated 90 degree horizontal lens. Terrain
// only, before occlusion by foliage and instances or any shading.
struct Eye
{
    int Shot;
    double X,Y,Z,PitchSine;
    int Left,Top,Right,Bottom;
};

static std::pair<double,double> WallHit(const V::World& w,Eye e,int x,int y)
{
    const double v=(359.5-y)/640.,s=e.PitchSine,c=std::sqrt(1.-s*s);
    const double dx=c-s*v,dy=(x-639.5)/640.,dz=s+c*v;
    // The ray is linear between all x, y and x+y grid crossings.
    double stops[132]{};
    int count=0;
    auto cuts=[&](double p,double d)
    {
        for (double edge=4.*(1.+std::floor(p/4.));edge<=p+120.*d;edge+=4.)
        {
            assert(count<132);
            stops[count++]=(edge-p)/d;
        }
    };
    cuts(e.X,dx); cuts(e.Y,dy); cuts(e.X+e.Y,dx+dy);
    std::sort(stops,stops+count);
    double t=0.,gap=e.Z-w.At(e.X,e.Y)->ElevationM;
    assert(gap>0.);
    for (int i=0;i<count;++i)
    {
        const double u=stops[i];
        const double h=e.Z+u*dz-w.At(e.X+u*dx,e.Y+u*dy)->ElevationM;
        if (h<=0.)
        {
            const double d=std::lerp(t,u,gap/(gap-h));
            return {e.X+d*dx,e.Y+d*dy};
        }
        t=u; gap=h;
    }
    assert(false);
    return {};
}

static void Views(const V::World& a,const V::World& b)
{
    constexpr Eye views[]={
        {7,28.388608,-.018368,14.285946,-.003531,1110,142,1220,270},
        {11,43.437891,.019157,13.044907,.004144,981,132,1065,253},
        {12,47.854263,0.,12.568568,-.002166,1066,144,1170,284}};
    for (const auto& e:views)
    {
        std::vector<double> lift,turn,parallax;
        int fans=0,stripped=0;
        for (int y=e.Top;y<e.Bottom;y+=4)
        for (int x=e.Left;x<e.Right;x+=4)
        {
            const auto [u,v]=WallHit(a,e,x,y);
            const auto [p,q]=WallHit(b,e,x,y);
            const auto old=*a.At(u,v),now=*b.At(p,q),column=*b.At(u,v);
            lift.push_back(std::abs(column.ElevationM-old.ElevationM));
            parallax.push_back(std::hypot(p-u,q-v));
            turn.push_back(std::acos(std::clamp(old.NormalX*now.NormalX+old.NormalY*now.NormalY+
                old.NormalZ*now.NormalZ,-1.,1.))*180./std::numbers::pi);
            fans+=column.TalusM>old.TalusM+.25;
            stripped+=column.ScourM>old.ScourM+.25;
        }
        for (auto* s:{&lift,&parallax,&turn}) std::sort(s->begin(),s->end());
        const auto mid=lift.size()/2,high=lift.size()*9/10;
        std::printf("shot=%d rays=%zu abs_dz_m(p50/p90)=%.3f/%.3f hit_xy_shift_m=%.3f/%.3f "
            "normal_turn_deg=%.3f/%.3f talus=%d scour=%d\n",e.Shot,lift.size(),lift[mid],lift[high],
            parallax[mid],parallax[high],turn[mid],turn[high],fans,stripped);
        std::fflush(stdout);
        assert(lift[mid]>.35 && turn[mid]>4. && turn[high]>10. && fans>int(mid));
    }
}

static void Timings(const V::World& a,const V::World& b)
{
    // Keep validation and destructors outside the measured intervals.
    std::array<double,7> control{},candidate{},delta{};
    for (int n=0;n<7;++n)
    {
        for (int j=0;j<2;++j)
        {
            const bool fresh=(n+j)%2==1;
            const auto start=Clock::now();
            const auto w=fresh?R::Generate(a.Field):U::Generate(a.Field);
            const auto ms=Elapsed(start);
            assert(w.Nodes==(fresh?b:a).Nodes && w.Digest==(fresh?b:a).Digest);
            (fresh?candidate:control)[n]=ms;
        }
        delta[n]=candidate[n]-control[n];
    }
    for (auto* data:{&control,&candidate,&delta}) std::sort(data->begin(),data->end());
    std::printf("seven paired warm generations ms median control=%.3f variant=%.3f paired_delta=%.3f "
        "variant_range=%.3f/%.3f\n",control[3],candidate[3],delta[3],candidate.front(),candidate.back());
}

// A lower endpoint does not guarantee that debris can reach it.
// Exercise each orientation, the crossed diagonal and a hidden ridge.
static void CheckTransport()
{
    Terra::Erosion::Grid terrain(5*V::Width);
    const int k=2*V::Width+8;
    for (int sign:{-1,1})
    {
        const int d=sign*V::Width;
        terrain[k].Z=600;
        terrain[k+d+sign].Z=100;
        terrain[k+d].Z=250;
        terrain[k+sign].Z=400;
        assert(R::Wall::Falls(terrain,k,k+d+sign));
        terrain[k+d].Z=900;
        assert(!R::Wall::Falls(terrain,k,k+d+sign));
        terrain[k+2*d].Z=100;
        assert(!R::Wall::Falls(terrain,k,k+2*d));
        terrain[k+d].Z=350;
        assert(R::Wall::Falls(terrain,k,k+2*d));
    }
}

// On the actual six mesh links, measure the support of significant
// height changes. Small disjoint pockets need special review in motion.
static void Connected(const V::World& a,const V::World& b,int sign)
{
    std::set<int> pending;
    R::Wall::Each([&](int k){
        if ((b.HeightCm(k)-a.HeightCm(k))*sign>=100.) pending.insert(k);
    });
    int total=int(pending.size()),largest=0,isolated=0;
    while (!pending.empty())
    {
        std::vector<int> component{*pending.begin()};
        pending.erase(pending.begin());
        for (size_t i=0;i<component.size();++i)
            for (int d:{-1,1,-V::Width,V::Width,1-V::Width,V::Width-1})
            {
                const int n=component[i]+d;
                if (pending.erase(n)) component.push_back(n);
            }
        largest=std::max(largest,int(component.size()));
        isolated+=component.size()==1;
    }
    std::printf("%s >=1m samples=%d largest_group=%d isolated=%d\n",sign<0?"cut":"rise",total,largest,isolated);
    assert(largest>=10 && isolated*5<total);
}

int main(int argc,char** argv)
{
    const Coast::Field field{205,512.,84.};
    assert(!R::Generate({207,512.,84.}).Valid() && !R::Generate({222,512.,84.}).Valid());
    assert(!R::Generate({205,1024.,84.}).Valid() && !R::Generate({205,512.,85.}).Valid());
    auto start=Clock::now();
    const auto original=U::Generate(field);
    const double prior=Elapsed(start);
    start=Clock::now();
    const auto w=R::Generate(field);
    std::printf("control=%.3f study=%.3f ms extra hydraulic=%.2f thermal=%.2f m3\n",prior,Elapsed(start),
        w.Cost.HydraulicM3-original.Cost.HydraulicM3,w.Cost.ThermalM3-original.Cost.ThermalM3);
    assert(original.Valid() && U::Matches(field,8,original.Producer,original.Digest));
    assert(w.Valid() && R::Matches(field,8,w.Producer,w.Digest));
    Compare(original,w);
    CheckTransport();
    Connected(original,w,-1);
    Connected(original,w,1);
    Fields(w);
    Seams(w);
    const auto first=Fit(original),second=Fit(w);
    assert(first.Supply==second.Supply && first.Gains==second.Gains && first.AreaM2==second.AreaM2);
    Views(original,w);
    if (argc==2 && std::string_view(argv[1])=="--cost") Timings(original,w);
    else assert(argc==1);
    const auto repeat=R::Generate(field);
    assert(repeat.Digest==w.Digest && repeat.Nodes==w.Nodes);
    std::puts("PASS 205 ravines, perimeter, stock passage, channel, rock support and mixed seams");
}
