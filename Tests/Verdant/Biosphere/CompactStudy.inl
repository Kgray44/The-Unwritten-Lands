// A39 capacity only, after all fixed v3 masks. The separate lane audit
// never drops a blocked event from this diagnostic set. A denied lane
// invalidates that island for live use even if the spacing proof passes.
{
    namespace Small=Verdant::Arbor::Compact;
    assert(rightsStamp.Value==(wildTrial ? 0xa7e27dd95fd95b30ull :
          corrieTrial ? 0x4fa3da28664780e2ull : 0x5858a98cb10ce38bull));
    std::ifstream offers133("Offers.csv");
    std::string record133;
    assert(std::getline(offers133,record133) && record133=="Name,Id,TreeId,Key,X,Y,Z,OutX,OutY");
    std::vector<std::array<double,4>> lanes133;
    unsigned streets=0,obstructed=0;
    while (std::getline(offers133,record133))
    {
        std::replace(record133.begin(),record133.end(),',',' ');
        std::istringstream entry133(record133);
        std::string world133;
        EventId event133{},parent133{};
        unsigned key133{};
        double mx,my,mz,ux,uy;
        assert(entry133>>world133>>event133>>parent133>>key133>>mx>>my>>mz>>ux>>uy);
        if (world133!=place) continue;
        assert(std::abs(std::hypot(ux,uy)-1.)<1.e-9);
        lanes133.push_back({mx,my,ux,uy});
        if (!liveParts.contains({event133,0u})) continue;
        ++streets;
        unsigned clipped=0;
        for (int station=0;station<=24;++station)
        {
            const double reach=1.60-3.*station/24.;
            const double lx=mx+ux*reach,ly=my+uy*reach,lz=s.Ground(lx,ly);
            const bool hitStone=s.OnStone(lx,ly,.15);
            const bool atRisk=lz<=1.2 || s.Floodplain(lx,ly,lz);
            if (hitStone || atRisk || (key133==1103724533u && !station))
            {
                double spare=1000.,rx=0.,ry=0.,rr=0.;
                for (const auto& stone133:s.Stones)
                {
                    const double q=std::hypot(lx-stone133.X,ly-stone133.Y)-stone133.R-.15;
                    if (q<spare) {spare=q;rx=stone133.X;ry=stone133.Y;rr=stone133.R;}
                }
                std::printf("lane133 %s id=%llu key=%u sample=%d xy=%.8f/%.8f z=%.5f stone=%d wetRisk=%d "
                            "rock=%.8f/%.8f/%.8f margin=%.8f\n",place.c_str(),event133,key133,station,lx,ly,lz,
                            int(hitStone),int(atRisk),rx,ry,rr,spare);
            }
            clipped+=hitStone || atRisk;
        }
        obstructed+=clipped!=0;
    }
    assert(streets==(wildTrial ? 3u : corrieTrial ? 0u : 2u));
    std::printf("refuges %s offers=%zu grantedInFixture=%u blocked=%u\n",place.c_str(),lanes133.size(),streets,obstructed);
    const auto laneRoom=[&](const Plan::Row& q,double edge)
    {
        double room=1000.;
        for (auto [mx,my,ux,uy]:lanes133)
        {
            const double dx=q.Plant.X-mx,dy=q.Plant.Y-my;
            const double along=std::clamp(dx*ux+dy*uy,-1.40,1.60);
            room=std::min(room,std::hypot(dx-ux*along,dy-uy*along)-edge-.15);
        }
        return room;
    };
    const auto screen133=[&](const Plan::Row& q,double edge)
    {
        if (laneRoom(q,edge)<=0.) return Plan::Right::Closed;
        return guarded(q,edge);
    };
    const W::Rights post{c,w,epoch,floor2,brush2,young2,shade2,brakes2};
    auto expired=post;
    ++expired.Token;
    W::CompactGrowth unmapped(early),invalid(early),uncertain(early),small(early),chunked(early);
    assert(!unmapped.Begin(post,fresh,false) && !invalid.Begin(post,fresh+1,true));
    assert(uncertain.Begin(post,fresh,true));
    assert(!uncertain.Step(post,[](const Plan::Row&,double){return Plan::Right::Unknown;},4096));
    assert(!uncertain.Resolve(post));
    double slowest=0.;
    const auto sapStart=Clock::now();
    assert(small.Begin(post,fresh,true) && !small.Resolve(post));
    while (!small.Ready())
    {
        const auto sapTick=Clock::now();
        assert(small.Step(post,screen133,1));
        slowest=std::max(slowest,Milliseconds(sapTick));
    }
    const double sapCost=Milliseconds(sapStart);
    const auto saplings=small.Resolve(post).value();
    assert(!small.Resolve(expired) && !small.Resolve(p));
    assert(chunked.Begin(post,fresh,true));
    while (!chunked.Ready()) assert(chunked.Step(post,screen133,37));
    const auto paired=chunked.Resolve(post).value();
    assert(!saplings.empty() && paired.size()==saplings.size());

    // Re-index the exact ordered output independently, including every
    // closed lower row and the retained live contact radii.
    std::ifstream reread133(name+"PreviewBounds.csv");
    std::map<WoodlandFixture::Cell,std::vector<Hold>> check133;
    assert(std::getline(reread133,record133));
    while (std::getline(reread133,record133))
    {
        std::replace(record133.begin(),record133.end(),',',' ');
        std::istringstream point133(record133);
        std::string layer133;
        EventId row133{};
        unsigned form133{},number133{},shown133{};
        Hold disk133{};
        assert(point133>>layer133>>row133>>form133>>number133>>disk133.X>>disk133.Y>>disk133.R>>shown133);
        assert(disk133.R>0. && disk133.R<=4.5);
        check133[{bin(disk133.X),bin(disk133.Y)}].push_back(disk133);
    }
    std::ofstream smallCSV(name+"Compact.csv");
    smallCSV<<"Id,Parent,Form,X,Y,Z,Yaw,Scale,Root,Crown,Height,Adults10m\n"<<std::setprecision(17);
    auto smallStamp=rightsStamp;
    smallStamp.Word(saplings.size());
    std::map<EventId,unsigned> families133;
    EventId previous133=0;
    double minGap133=1000.,road133=1000.,lane133=1000.,stone133Gap=1000.;
    unsigned fir133=0,beyond133=0,under133=0,nearEye133=0;
    std::array<EventId,4> budget133{};
    for (std::size_t n133=0;n133<saplings.size();++n133)
    {
        const auto& q=saplings[n133];
        const auto& u=q.Plant;
        const auto& v=paired[n133].Plant;
        assert(u.Id==v.Id && u.Form==v.Form && u.Scale==v.Scale && u.Yaw==v.Yaw &&
               u.X==v.X && u.Y==v.Y && u.Z==v.Z && q.Parent==paired[n133].Parent);
        assert(u.Id>previous133 && !unique.contains(u.Id) && distinct.insert(u.Id).second);
        previous133=u.Id;
        assert(((u.Id>>5)&0x7fffffull)==(q.Parent&0x7fffffull));
        const auto& model=*Small::Find(u.Form);
        const double r=q.Crown+Plan::Gap;
        const auto neighbours=post.Nearby(u.X,u.Y).value();
        assert(neighbours.RootRoom>r && neighbours.Adults>=2 && screen133(q,r)==Plan::Right::Open);
        for (int j=bin(u.Y)-1;j<=bin(u.Y)+1;++j)
        for (int i=bin(u.X)-1;i<=bin(u.X)+1;++i)
        {
            const auto it=check133.find({i,j});
            if (it!=check133.end()) for (auto h:it->second)
                minGap133=std::min(minGap133,std::hypot(h.X-u.X,h.Y-u.Y)-h.R-r);
        }
        check133[{bin(u.X),bin(u.Y)}].push_back({u.X,u.Y,r});
        for (const auto& rock133:s.Stones)
            stone133Gap=std::min(stone133Gap,std::hypot(rock133.X-u.X,rock133.Y-u.Y)-rock133.R-r);
        road133=std::min({road133,segment(u.X,u.Y,0.,68.,0.)-r,segment(u.X,u.Y,47.718,56.558,3.463)-r,
                          segment(u.Y,u.X,0.,3.463,47.718)-r});
        lane133=std::min(lane133,laneRoom(q,r));
        probeAlternative("A39",u.Id,u.Form,u.X,u.Y,r,true);
        ++families133[q.Parent];
        fir133+=u.Form==113;
        beyond133+=u.X<0. || u.X>=144. || std::abs(u.Y)>=48.;
        under133+=neighbours.Room<=r;
        nearEye133+=std::hypot(u.X-eye.Eye.X,u.Y-eye.Eye.Y)<20.;
        for (int tier133=0;tier133<4;++tier133) budget133[tier133]+=model.Triangles[tier133];
        smallStamp.Word(u.Id);smallStamp.Word(u.Form);smallStamp.Disc(u.X,u.Y,r);
        smallStamp.Scalar(u.Z);smallStamp.Scalar(u.Scale);smallStamp.Scalar(u.Yaw);
        smallCSV<<u.Id<<','<<q.Parent<<','<<u.Form<<','<<u.X<<','<<u.Y<<','<<u.Z<<','<<u.Yaw<<','
                <<u.Scale<<','<<q.Root<<','<<q.Crown<<','<<model.HeightM*u.Scale<<','<<neighbours.Adults<<'\n';
    }
    smallCSV.close();
    const auto& facts=small.Report();
    assert(smallCSV && facts.Groups==families133.size());
    for (const auto& pair133:families133) assert(pair133.second==2 || pair133.second==3);
    std::printf("compact %s anchors=%zu groups=%u added=%zu fir=%u birch=%zu beyond=%u under=%u nearEye=%u "
                "gap=%.9f route=%.5f refuge=%.5f stone=%.5f stamp=%016llx ms=%.5f peak=%.5f bytes=%zu "
                "budget=%llu/%llu/%llu/%llu rest=%u sites=%u terrain=%u light=%u grade=%u veto=%u other=%u lonely=%u\n",
                name.c_str(),reserved.size(),facts.Groups,saplings.size(),fir133,saplings.size()-fir133,beyond133,
                under133,nearEye133,minGap133,road133,lane133,stone133Gap,smallStamp.Value,sapCost,slowest,small.Bytes(),
                budget133[0],budget133[1],budget133[2],budget133[3],facts.Rest,facts.Sites,facts.Terrain,facts.Light,
                facts.Grade,facts.Veto,facts.Other,facts.Lonely);
    assert(minGap133>0. && road133>.44 && lane133>0. && stone133Gap>0.);
}
