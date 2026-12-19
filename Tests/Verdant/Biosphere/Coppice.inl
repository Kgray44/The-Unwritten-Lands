// Included inside BeltFloor.cpp for /DBIOSPHERE_COPPICE.
// Replay slot six on the precise Corrie control, before any slope
// species swaps. Its only prerequisite is the original accepted canopy.
void TraceFern(const W::World& w,std::span<const W::Belt::Row> rows)
{
    if (w.Digest!=Route::Corrie.Digest) return;
    W::Canopy c;
    W::Stem parent{};
    for (auto r:rows)
    {
        if (r.Slope) r.Tree.Form=101;
        if (r.Tree.Id==996446634061ull) parent=r.Tree;
        assert(c.Add(r.Tree));
    }
    assert(parent.Form==302 && c.Freeze(w));
    using Coast::Ramp;
    using W::Unit;
    const auto draw=[](int k){return Coast::Unit(232,77,217,20110+k);};
    const double spin=draw(2)*6.283185307179586,dx=std::cos(spin),dy=std::sin(spin);
    const double r=Art::Find(parent.Form)->CrownM*parent.Scale*(.46+.41*draw(27));
    const double cx=parent.X+r*dx,cy=parent.Y+r*dy;
    const double t=(.8*draw(120)+.1-1.5)*.54,h=(draw(121)-.5)*.89+.18*t*t;
    const double x0=cx+dx*h-dy*t,y0=cy+dy*h+dx*t;
    const double x=.001*std::round(x0*1000.),y=.001*std::round(y0*1000.);
    const auto s=w.At(x,y).value();
    const auto f=c.At(w,x,y).value();
    const double patch=w.Field.Noise(cx,cy,3.1,20101);
    const double streak=Unit(.68+.27*patch+.12*w.Field.Noise(parent.X,parent.Y,17.,20100));
    const double cool=Ramp(0.,.65,13.-s.TemperatureC);
    const double stone=s.Substrate==Terra::Cover::Scree ? .62 : s.Bedrock;
    const double soil=Unit(.29+.73*s.Soil+.28*f.Duff-.52*stone-.3*f.Disturbance);
    const double wet=Ramp(.2,.54,s.Moisture);
    const double light=Ramp(.045,.49,f.Sun);
    const double edge=Unit(2.7*f.Shade*(1.-f.Shade)+.5*f.Regrowth);
    const double nurse=Unit(.62*f.Moss+.45*wet+.29*edge+.19*cool-.16*s.Exposure);
    const double chance=soil*Unit(.17+.59*edge+.31*light+.26*nurse+.11*patch);
    const double pick=.67*draw(30)+.33*draw(124);
    std::printf("corrie fern %.16f %.16f streak_gap=%.15g draw=%.15g chance=%.15g delta=%.15g nurse_gap=%.15g "
                "raw soil=%.15g bedrock=%.15g substrate=%u duff=%.15g disturbance=%.15g\n",
                x0,y0,streak-draw(28),draw(123),chance,chance-draw(123),nurse-pick,
                s.Soil,s.Bedrock,unsigned(s.Substrate),f.Duff,f.Disturbance);
    assert(streak>draw(28) && chance>draw(123) && nurse>pick && std::abs(x+236.893)<1e-7 && std::abs(y-195.177)<1e-7);
}

void Woody(const std::string& name,const W::World& w,const InitialFloor& s,const W::Canopy& c,
           const W::Regeneration& prior,const W::Thicket& brush,const W::AdvanceGrowth& young,
           const W::DryShade& shade,const W::Brakes& original,const StaticScene& scene,View eye)
{
    constexpr std::uint64_t tag=128;
    const auto before=original.Resolve(c,w,tag,prior,brush,young,shade).value();
    W::Brakes extension;
    assert(extension.Begin(c,w,tag,prior,brush,young,shade,true));
    assert(!extension.Resolve(c,w,tag,prior,brush,young,shade));
    // Vary scheduling in one replay. Compare to the single-step prefix.
    std::size_t steps=0;
    while (steps<2*c.Count())
    {
        const auto n=std::min<std::size_t>(2*c.Count()-steps,17);
        assert(extension.Step(c,w,tag,prior,brush,young,shade,s,unsigned(n)));
        steps+=n;
    }
    assert(!extension.Ready());
    const auto start=Clock::now();
    double peak=0.;
    while (!extension.Ready())
    {
        const auto tick=Clock::now();
        assert(extension.Step(c,w,tag,prior,brush,young,shade,s,1));
        ++steps;
        peak=std::max(peak,Milliseconds(tick));
    }
    const double cost=Milliseconds(start);
    assert(steps==3*c.Count() && extension.Bytes()==original.Bytes());
    assert(!extension.Resolve(c,w,tag+1,prior,brush,young,shade));
    const auto all=extension.Resolve(c,w,tag,prior,brush,young,shade).value();
    assert(all.size()>before.size() && all.size()<=c.Count()*W::Brakes::PerParent);
    assert(std::equal(before.begin(),before.end(),all.begin()));

    struct Disk {double X,Y,R;};
    std::map<WoodlandFixture::Cell,std::vector<Disk>> cover;
    auto bin=[](double x){return int(std::floor(x/6.));};
    auto add=[&](double x,double y,double r){
        assert(r<=3.);
        cover[{bin(x),bin(y)}].push_back({x,y,r});
    };
    for (const auto& p:s.Prior) add(p.X,p.Y,p.R);
    for (const auto& p:s.Parents) add(p.X,p.Y,std::max(.32,Art::Find(p.Form)->RootM*p.Scale));
    std::set<std::uint64_t> unique;
    std::map<unsigned,unsigned> earlier,extra;
    auto remember=[&](std::span<const W::Bud> rows,double pad){
        for (const auto& b:rows)
        {
            add(b.X,b.Y,b.RadiusM+pad);
            assert(unique.insert(b.Id).second);
            if (Fit(s,w,b)==Keep) ++earlier[b.Code];
        }
    };
    remember(prior.Resolve(c,w,tag).value(),.025);
    remember(brush.Resolve(c,w,tag,prior).value(),.075);
    remember(young.Resolve(c,w,tag,prior,brush).value(),.055);
    remember(shade.Resolve(c,w,tag,prior,brush,young).value(),.035);
    remember(before,.035);

    std::ofstream out(name+"Wood.csv");
    out<<"Id,Parent,Code,X,Y,Z,Yaw,Scale,Radius,EdgeSlopeX,EdgeSlopeY\n"<<std::setprecision(17);
    Receipt receipt,total;
    for (const auto& b:before) if (Fit(s,w,b)==Keep) total.Add(b);
    unsigned local=0,visible=0,approach=0,tall=0,shrubs=0;
    double tight=10.,tread=100.,nearest=1000.;
    std::map<std::uint64_t,unsigned> groups,drafts;
    std::array<unsigned,End> veto{};
    std::array<std::uint64_t,4> triangles{};
    for (const auto& b:all.subspan(before.size()))
    {
        assert((b.Id&0xff000000ull)==0xc0000000ull && unique.insert(b.Id).second && b.StemClass==1);
        const auto key=(b.Id&~127ull)+((b.Id&127u)/24);
        ++drafts[key];
        const auto* a=Verdant::Arbor::Underspray::Find(b.Code);
        const auto* h=Verdant::Biosphere::Copse::Find(b.Code);
        assert((a!=nullptr)!=(h!=nullptr));
        assert(a ? (b.Size>=.84 && b.Size<=1.12) : (b.Size>=.80 && b.Size<=1.08));
        assert(b.SupportM==b.Size*(a ? a->RootM : h->SupportM));
        assert(b.RadiusM==b.Size*(a ? a->TiltedRadiusM : h->TiltedM));
        const double r=b.RadiusM+.075;
        for (int j=bin(b.Y)-1;j<=bin(b.Y)+1;++j)
        for (int i=bin(b.X)-1;i<=bin(b.X)+1;++i)
        {
            auto it=cover.find({i,j});
            if (it!=cover.end()) for (auto d:it->second)
                tight=std::min(tight,std::hypot(b.X-d.X,b.Y-d.Y)-r-d.R);
        }
        add(b.X,b.Y,r);
        assert(std::hypot(b.X,b.Y)>=std::sqrt(45.)+r);
        if (b.X>=-r && b.X<=68.+r) tread=std::min(tread,std::abs(b.Y)-3.55-r);
        assert(b.X<43.-r || b.X>61.+r || b.Y< -r || b.Y>7.+r);
        const auto mask=Fit(s,w,b);
        ++veto[mask];
        if (mask!=Keep) continue;
        const double z=s.Ground(b.X,b.Y);
        const auto hit=W::DryContact(w,b,z,true).value();
        receipt.Add(b);
        total.Add(b);
        ++groups[key];
        ++extra[b.Code];
        const double height=(a ? a->HeightM : h->HeightM)*b.Size;
        for (int n=0;n<4;++n) triangles[n]+=a ? a->Triangles[n] : h->Triangles[n];
        tall+=height>.75;
        shrubs+=h!=nullptr;
        nearest=std::min(nearest,std::hypot(b.X-eye.Eye.X,b.Y-eye.Eye.Y));
        if (eye.In(b.X,b.Y))
        {
            ++local;
            if (!eye.Pixel({b.X,b.Y,z+height*.64},s,scene)) ++visible;
        }
        if (b.X>=0. && b.X<68. && std::abs(b.Y)<24.) ++approach;
        out<<b.Id<<','<<b.Parent<<','<<b.Code<<','<<b.X<<','<<b.Y<<','<<z<<','<<b.Yaw<<','<<b.Size<<','
           <<b.RadiusM<<','<<hit.East<<','<<hit.North<<'\n';
    }
    out.close();
    assert(out && tight>0. && tread>0. && shrubs>0 && tall>0);
    unsigned isolated=0,large=0;
    for (auto [key,n]:drafts)
    {
        assert(n>=2 && n<=5);
        isolated+=groups[key]==1;
        large+=groups[key]>=3;
    }
    std::printf(" woody proposed=%zu accepted=%u ids=%016llx shrubs=%u taller075=%u patches=%zu triples=%u singles=%u "
                "nearest=%.3f sector=%u clear=%u approach=%u gap=%.9f tread=%.4f cost=%.3f peak=%.3f "
                "full=%u fullIDs=%016llx bytes=%zu\n",
                all.size()-before.size(),receipt.Count,receipt.Hash,shrubs,tall,drafts.size(),large,isolated,
                nearest,local,visible,approach,tight,tread,cost,peak,total.Count,total.Hash,extension.Bytes());
    for (int k=1;k<End;++k) if (veto[k]) std::printf(" %s=%u",Reasons[k],veto[k]);
    for (auto [code,n]:extra) std::printf(" %u=%u+%u",code,earlier[code],n);
    std::printf(" triangles=%llu/%llu/%llu/%llu\n",triangles[0],triangles[1],triangles[2],triangles[3]);
#ifdef BIOSPHERE_GAP
#include "GapStudy.inl"
#endif
}
