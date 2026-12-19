// Begin with exactly the captured, complete event-first midstory.
// Lanes are a supplement to all original fitted water/rock checks.
// DenseOnly.csv is a dry source diagnostic and confers no grant.
const auto initial134=early.Resolve(fresh).value();
assert(initial134.size()==(wildTrial?473u:corrieTrial?378u:494u));
assert(frame.Expected==(wildTrial?0x935b84b7db428fe9ull:
                        corrieTrial?0xfba3cc9e3a8e10b2ull:0xd83e805d757882c0ull));
// Hold out sites before considering any release candidate. The station
// permutation, canopy and community targets have no access to the bonus.
{
    std::ofstream eyes134(name+"Holdout.csv");
    eyes134<<"Stratum,X,Y,GroundZ,Adults,Closure,Density,Shade\n"<<std::setprecision(17);
    std::array<unsigned,3> n134{};
    std::vector<std::pair<double,double>> chosen134;
    constexpr unsigned quota134[]={32,32,24};
    for (unsigned step134=0;step134<65536 && chosen134.size()<88;++step134)
    {
        const auto h134=(29573u*step134+13433u)&65535u;
        const double x134=(int(h134&255u)-128)*4.+1.375;
        const double y134=(int(h134>>8)-128)*4.+2.125;
        if (std::max(std::abs(x134),std::abs(y134))>448. || std::hypot(x134,y134)<=100. ||
            (x134>=-30. && x134<=174. && std::abs(y134)<=64.)) continue;
        const auto a134=w.At(x134,y134).value();
        if (a134.ElevationM<5. || a134.ElevationM>=78. || a134.ChannelM<24. ||
            a134.NormalZ<.943 || !s.Clear(x134,y134,.60) || s.Floodplain(x134,y134,a134.ElevationM)) continue;
        const auto b134=p.Nearby(x134,y134).value();
        if (b134.RootRoom<=.60) continue;
        const auto f134=c.At(w,x134,y134).value();
        const auto e134=Verdant::Ecoregions::Sample(w,x134,y134,a134,f134.Shade).value();
        const int bucket134=e134.Closure<.38 ? 2 : e134.Closure>=.65 ? 0 : 1;
        if (n134[bucket134]>=quota134[bucket134] || (bucket134!=2 && b134.Adults<3)) continue;
        bool clearEye134=true;
        for (const auto& loc134:chosen134)
            if (std::hypot(loc134.first-x134,loc134.second-y134)<24.) clearEye134=false;
        for (const auto& q:initial134)
            if (std::hypot(q.Plant.X-x134,q.Plant.Y-y134)<=q.Crown+.44) clearEye134=false;
        for (auto d:granted)
            if (std::hypot(d.X-x134,d.Y-y134)<=d.R+.44) clearEye134=false;
        if (!clearEye134) continue;
        ++n134[bucket134];
        chosen134.emplace_back(x134,y134);
        eyes134<<(bucket134==0?"dense":bucket134==1?"mixed":"open")<<','<<x134<<','<<y134<<','
               <<a134.ElevationM<<','<<b134.Adults<<','<<e134.Closure<<','<<e134.Density<<','<<f134.Shade<<'\n';
    }
    eyes134.close();
    assert(eyes134);
    std::printf("heldout %s dense=%u mixed=%u open=%u\n",name.c_str(),n134[0],n134[1],n134[2]);
}
std::vector<std::array<double,4>> ways134;
{
    std::ifstream file134("Offers.csv");
    std::string row134;
    assert(std::getline(file134,row134) && row134=="Name,Id,TreeId,Key,X,Y,Z,OutX,OutY");
    while (std::getline(file134,row134))
    {
        std::replace(row134.begin(),row134.end(),',',' ');
        std::istringstream parsed134(row134);
        std::string where134;
        EventId id134{},tree134{};
        unsigned animal134{};
        double mx,my,mz,ux,uy;
        assert(parsed134>>where134>>id134>>tree134>>animal134>>mx>>my>>mz>>ux>>uy);
        if (where134!=place) continue;
        assert(std::abs(std::hypot(ux,uy)-1.)<1.e-9);
        ways134.push_back({mx,my,ux,uy});
    }
    assert(ways134.size()==(wildTrial ? 15u : corrieTrial ? 17u : 21u));
}
const auto clear134=[&](const Plan::Row& q,double edge)
{
    for (auto [mx,my,ux,uy]:ways134)
    {
        const double dx=q.Plant.X-mx,dy=q.Plant.Y-my;
        const double advance134=std::clamp(dx*ux+dy*uy,-1.40,1.60);
        if (std::hypot(dx-advance134*ux,dy-advance134*uy)<=edge+.15) return Plan::Right::Closed;
    }
    return guarded(q,edge);
};
#ifdef BIOSPHERE_SPRAYS
#include "SprayStudy.inl"
#else
#ifdef BIOSPHERE_PRIORITY
#include "PriorityStudy.inl"
#else
const auto fixed134=s.Prior.size()+granted.size()+initial134.size();
constexpr std::uint64_t release134=6134;
W::ReleaseGrowth broad134(early),fail134(early);
assert(!fail134.Begin(fresh,fresh,fixed134));
assert(broad134.Begin(fresh,release134,fixed134) && !broad134.Resolve(release134));
const auto clock134=Clock::now();
while (!broad134.Ready()) assert(broad134.Step(release134,clear134,11));
const double work134=Milliseconds(clock134);
const auto bonus134=broad134.Resolve(release134).value();
assert(!broad134.Resolve(fresh) && !bonus134.empty());
const auto& prior135=s.Prior;
#endif
std::vector<Plan::Row> reserved(initial134.begin(),initial134.end());
std::ofstream additions134(name+"DenseOnly.csv");
additions134<<"Id,Parent,Form,X,Y,Z,Yaw,Scale,Root,Crown,Height,Adults10m,Closure,Density,Shade\n"
            <<std::setprecision(17);
unsigned under134=0,off134=0,target134=0,in134=0;
std::map<unsigned,unsigned> forms134;
double margin134=1000.;
std::array<EventId,4> tris134{};
for (const auto& q:bonus134)
{
    const auto& t=q.Plant;
    assert(t.Id>reserved.back().Plant.Id && !unique.contains(t.Id));
    const auto& art134=*Verdant::Arbor::Midstory::Find(t.Form);
    const auto site134=w.At(t.X,t.Y).value();
    const auto floor134=c.At(w,t.X,t.Y).value();
    const auto community134=Verdant::Ecoregions::Sample(w,t.X,t.Y,site134,floor134.Shade).value();
    const auto near134=p.Nearby(t.X,t.Y).value();
    const double pad134=q.Crown+Plan::Gap;
    assert(clear134(q,pad134)==Plan::Right::Open && near134.RootRoom>pad134 && near134.Adults>=2);
    if (near134.Room<=pad134)
    {
        ++under134;
        namespace Shapes134=Verdant::Arbor::CrownBands;
        const auto* b134=Shapes134::Find(t.Form,t.Id,0.,0.,false);
        for (const auto& h:deck.Rows())
        {
            const auto& z134=h.Tree;
            if (std::abs(z134.X-t.X)>8. || std::abs(z134.Y-t.Y)>8.) continue;
            const double span134=std::hypot(z134.X-t.X,z134.Y-t.Y);
            if (span134>pad134+Art::Find(z134.Form)->CrownM*z134.Scale) continue;
            const auto* a134=Shapes134::Find(z134.Form,z134.Id,h.Growth.Exposure,h.Growth.Maturity,h.Slope);
            assert(a134 && b134);
            for (const auto& left134:a134->Bands) for (const auto& right134:b134->Bands)
                assert(z134.Z+left134.LowM*z134.Scale>t.Z+right134.HighM*t.Scale+.02 ||
                       z134.Z+left134.HighM*z134.Scale<t.Z+right134.LowM*t.Scale-.02 ||
                       span134>left134.RadiusM*z134.Scale+right134.RadiusM*t.Scale+Plan::Gap);
        }
    }
    for (auto d:prior135)
        if (std::abs(d.X-t.X)<6.) assert(std::hypot(d.X-t.X,d.Y-t.Y)>pad134+d.R);
    for (const auto& held134:reserved)
        if (std::abs(held134.Plant.X-t.X)<5.)
            margin134=std::min(margin134,std::hypot(held134.Plant.X-t.X,held134.Plant.Y-t.Y)
                               -held134.Crown-Plan::Gap-pad134);
    for (int k134=0;k134<32;++k134)
    {
        const double theta134=k134*std::numbers::pi/16.;
        const auto at134=[&](double r){return w.At(t.X+r*std::cos(theta134),t.Y+r*std::sin(theta134)).value();};
        assert(std::abs(at134(q.Root).ElevationM-t.Z)<=art134.ReliefM*t.Scale+1.e-9);
        assert(at134(q.Crown).ElevationM-t.Z<=(art134.BranchM-.02)*t.Scale+1.e-9);
    }
    ++forms134[t.Form];
    off134+=std::hypot(t.X,t.Y)>100.;
    target134+=community134.Closure>=.6;
    in134+=std::hypot(t.X-eye.Eye.X,t.Y-eye.Eye.Y)<=20.;
    for (int l134=0;l134<4;++l134)
    {
        constexpr unsigned tiers134[][4]={{10152,3562,950,414},{7172,2644,706,338},{8188,1847,484,222}};
        tris134[l134]+=tiers134[t.Form==111?0:t.Form==112?1:2][l134];
    }
    additions134<<t.Id<<','<<q.Parent<<','<<t.Form<<','<<t.X<<','<<t.Y<<','<<t.Z<<','<<t.Yaw<<','
                <<t.Scale<<','<<q.Root<<','<<q.Crown<<','<<t.Scale*art134.HeightM<<','<<near134.Adults<<','
                <<community134.Closure<<','<<community134.Density<<','<<floor134.Shade<<'\n';
    reserved.push_back(q);
}
additions134.close();
assert(additions134 && margin134>0.);
const auto& veto134=broad134.Stats();
std::printf("release %s extra=%zu forms=%u/%u/%u under=%u off=%u dense=%u stand=%u gap=%.6f "
            "tris=%llu/%llu/%llu/%llu bytes=%zu ms=%.3f stations=%u canopy=%u grade=%u held=%u "
            "eco=%u crowd=%u closed=%u\n",name.c_str(),bonus134.size(),forms134[111],forms134[112],forms134[311],
            under134,off134,target134,in134,margin134,tris134[0],tris134[1],tris134[2],tris134[3],
            broad134.Bytes(),work134,veto134.Stations,veto134.Canopy,veto134.Grade,veto134.Held,veto134.Ecology,
            veto134.Sibling,veto134.Closed);
#endif
