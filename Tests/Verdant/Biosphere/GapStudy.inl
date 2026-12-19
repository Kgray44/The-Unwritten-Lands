// Include at the end of Woody() to reuse its independently verified disk
// index, complete proposal sequence and the final, unabridged mixed plans.
{
    using Plan=W::GapSaplings;
    const Plan::Input p{c,w,tag,prior,brush,young,shade,extension};
    const auto contact=[&](const Plan::Row& q,double r){
        const auto& b=q.Plant;
        if (!s.Clear(b.X,b.Y,r) || s.OnStone(b.X,b.Y,r) || s.Floodplain(b.X,b.Y,b.Z) ||
            std::abs(s.Ground(b.X,b.Y)-b.Z)>1.e-5) return Plan::Right::Closed;
        // Mirror the existing root-cone dry-cell and water vetoes. A tree
        // uses upright support, so bypass the herb tangent test below.
        const auto cell=[](double a){return int(std::floor(a/4.+128.));};
        for (int j=cell(b.Y-r);j<=cell(b.Y+r);++j)
        for (int i=cell(b.X-r);i<=cell(b.X+r);++i)
        {
            if (i<8 || j<8 || i>=248 || j>=248 ||
                s.Node((i-128)*s.River.Divisions,(j-128)*s.River.Divisions)) return Plan::Right::Closed;
            const int t=i+257*j;
            const auto dx=s.Grid[t+1],dy=s.Grid[t+257],lo=s.Grid[t],hi=s.Grid[t+258];
            if (std::hypot(dx-lo,dy-lo)>400. || std::hypot(hi-dy,hi-dx)>400.) return Plan::Right::Closed;
        }
        return Plan::Right::Open;
    };
    const Plan::Input old{c,w,tag,prior,brush,young,shade,original};
    #include "RightsTest.inl"
#ifdef BIOSPHERE_CANOPY_LAYER
    #include "LayerStudy.inl"
#else
#ifdef BIOSPHERE_RENEWAL
    const auto selectPolicy=W::Renewal;
#else
    constexpr Plan::Select selectPolicy=nullptr;
#endif
    Plan disabled;
    assert(!disabled.Begin(old));
    Plan gaps;
    assert(gaps.Begin(p,selectPolicy) && !gaps.Resolve(p));
    double high=0.;
    const auto then=Clock::now();
    while (!gaps.Ready())
    {
        const auto frame=Clock::now();
        assert(gaps.Step(p,contact,1));
        high=std::max(high,Milliseconds(frame));
    }
    const double elapsed=Milliseconds(then);
    const auto additional=gaps.Resolve(p).value();
    auto stale=p;
    stale.Token++;
    assert(!gaps.Resolve(stale));
    // Repeat the new pass only, at a different step budget.
    Plan reordered;
    assert(reordered.Begin(p,selectPolicy));
    while (!reordered.Ready()) assert(reordered.Step(p,contact,37));
    const auto rows=reordered.Resolve(p).value();
    assert(rows.size()==additional.size());
    for (std::size_t k=0;k<rows.size();++k)
    {
        const auto& a=rows[k].Plant;
        const auto& b=additional[k].Plant;
        assert(a.Id==b.Id && a.Form==b.Form && a.X==b.X && a.Y==b.Y && a.Z==b.Z &&
               a.Yaw==b.Yaw && a.Scale==b.Scale && rows[k].Parent==additional[k].Parent);
    }
    if (!rows.empty())
    {
        Plan missing;
        const auto unknown=[](const auto&,double){return Plan::Right::Unknown;};
        assert(missing.Begin(p,selectPolicy) && !missing.Step(p,unknown,unsigned(c.Count())) && !missing.Resolve(p));
    }
    std::ofstream csv(name+"Saplings.csv");
    csv<<"Id,Parent,Form,X,Y,Z,Yaw,Scale,Root,Crown,Height,Adults10m\n"<<std::setprecision(17);
    unsigned walk=0,sector=0,sight=0,nearStand=0,paired=0,walkClose=0,dense=0;
    std::array<std::uint64_t,4> tris{};
    std::map<std::uint64_t,unsigned> offspring;
    std::uint64_t signature=14695981039346656037ull,previous=0;
    double crownGap=100.,priorGap=100.,routeGap=100.,minD=1.e4,lowTop=10.,highTop=0.;
    std::map<unsigned,unsigned> forms;
    for (const auto& q:rows)
    {
        const auto& b=q.Plant;
        ++forms[b.Form];
#ifdef BIOSPHERE_RENEWAL
        const auto& a=*Verdant::Arbor::Midstory::Find(b.Form);
        const double radius=a.RadiusM;
        const double top=a.HeightM;
        const auto& mesh=a;
        assert(a.Decorative && a.StemRadiusM<=.028);
        for (int k=0;k<48;++k)
        {
            const double theta=k*std::numbers::pi/24.;
            const auto site=w.At(b.X+q.Crown*std::cos(theta),b.Y+q.Crown*std::sin(theta)).value();
            assert(site.ElevationM-b.Z <= (a.BranchM-.02)*b.Scale+1.e-9);
        }
#else
        const auto& a=*Art::Find(b.Form);
        const auto& mesh=*Art::MeshFor(b.Form);
        const double radius=a.CrownM;
        const double top=.01*mesh.MaxCm[2];
        assert((b.Form==201 || b.Form==301) && a.Intent==Art::Collision::Decorative);
#endif
        assert(q.Crown==radius*b.Scale && q.Root==a.RootM*b.Scale &&
               b.Scale>=a.MinScale && b.Scale<=a.MaxScale);
        assert(b.Id>previous && unique.insert(b.Id).second && (b.Id&0xff000000u)==0xc1000000u);
        previous=b.Id;
        signature=((signature^b.Id)*1099511628211ull^b.Form)*1099511628211ull;
        const double edge=q.Crown+Plan::Gap;
        assert(contact(q,edge)==Plan::Right::Open);
        assert(std::hypot(b.X,b.Y)>=std::sqrt(45.)+edge);
        assert(b.X<43.-edge || b.X>61.+edge || b.Y< -edge || b.Y>7.+edge);
        if (b.X>=-edge && b.X<=68.+edge)
            routeGap=std::min(routeGap,std::abs(b.Y)-3.55-edge);
        for (int k=0;k<48;++k)
        {
            const double theta=k*std::numbers::pi/24.;
            const auto site=w.At(b.X+q.Root*std::cos(theta),b.Y+q.Root*std::sin(theta)).value();
            assert(std::abs(site.ElevationM-b.Z)<=a.ReliefM*b.Scale+1.e-9);
        }
        const auto& beforeTree=s.Parents;
        unsigned n=0;
        bool hasParent=false;
        for (const auto& t:beforeTree)
        {
            if (std::abs(t.X-b.X)>10. || std::abs(t.Y-b.Y)>10.) continue;
            const auto& profile=*Art::Find(t.Form);
            const double d=std::hypot(t.X-b.X,t.Y-b.Y);
            crownGap=std::min(crownGap,d-profile.CrownM*t.Scale-edge);
            n+=d<=10. && profile.Intent==Art::Collision::ExistingProxy;
            hasParent|=q.Parent==t.Id;
        }
        // The widest Reach can seed a station slightly beyond 10 m.
        if (!hasParent) for (const auto& t:beforeTree) hasParent|=q.Parent==t.Id;
        assert(n>=2 && hasParent);
        for (int j=bin(b.Y)-1;j<=bin(b.Y)+1;++j)
        for (int i=bin(b.X)-1;i<=bin(b.X)+1;++i)
        {
            const auto it=cover.find({i,j});
            if (it!=cover.end()) for (const auto& d:it->second)
                priorGap=std::min(priorGap,std::hypot(d.X-b.X,d.Y-b.Y)-d.R-edge);
        }
        add(b.X,b.Y,edge);
        const double height=top*b.Scale;
        highTop=std::max(highTop,height);
        lowTop=std::min(lowTop,height);
        for (int k=0;k<4;++k) tris[k]+=mesh.Triangles[k];
        const auto distance=std::hypot(b.X-eye.Eye.X,b.Y-eye.Eye.Y);
        minD=std::min(minD,distance);
        nearStand+=distance<=16.;
        sector+=eye.In(b.X,b.Y);
        if (eye.In(b.X,b.Y)) sight+=!eye.Pixel({b.X,b.Y,b.Z+1.52},s,scene);
        const bool onWalk=b.X>=0. && b.X<68.;
        walk+=onWalk && std::abs(b.Y)<24.;
        walkClose+=onWalk && std::abs(b.Y)<12.;
        dense+=n>=5;

        paired+=++offspring[q.Parent]==2;
        csv<<b.Id<<','<<q.Parent<<','<<b.Form<<','<<b.X<<','<<b.Y<<','<<b.Z<<','<<b.Yaw<<','<<b.Scale<<','
           <<q.Root<<','<<q.Crown<<','<<height<<','<<n<<'\n';
    }
    csv.close();
    for (auto [code,n]:forms) std::printf("form%u=%u ",code,n);
    std::printf("\n");
    const auto& v=reordered.Stats();
    assert(csv && priorGap>0. && crownGap>0. && routeGap>0.);
    assert(v.Stations==rows.size()+v.Terrain+v.Grade+v.Canopy+v.Shelter+v.Ecology+v.Held+v.Sibling+v.Closed);
    std::printf("saplings rows=%zu ids=%016llx dense=%u paired=%u "
        "near16=%u nearest=%.3f stand=%u possible=%u walk=%u inner=%u z=%.3f..%.3f "
        "prior=%.5f crown=%.5f route=%.5f ms=%.3f peak=%.3f bytes=%zu\n",rows.size(),
        signature,dense,paired,nearStand,minD,sector,sight,walk,walkClose,lowTop,highTop,
        priorGap,crownGap,routeGap,elapsed,high,reordered.Bytes());
    std::printf("stations=%u terrain=%u grade=%u canopy=%u shelter=%u suitability=%u held=%u sibling=%u "
                "closed=%u tris=%llu/%llu/%llu/%llu\n",v.Stations,v.Terrain,v.Grade,v.Canopy,v.Shelter,
                v.Ecology,v.Held,v.Sibling,v.Closed,tris[0],tris[1],tris[2],tris[3]);
#endif
}
