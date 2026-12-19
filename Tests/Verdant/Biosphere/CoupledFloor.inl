// New token, independent buffers, same original roots, full rematerialisation.
{
    W::Regeneration floor2;
    const auto reserved=early.Resolve(fresh).value();
    constexpr unsigned edition=fresh+1;
    assert(floor2.Begin(c,w,edition,s.Prior.size()+reserved.size()+granted.size()));
    for (const auto& d:s.Prior) assert(floor2.Keep(d.X,d.Y,d.R));
    for (const auto& d:granted) assert(floor2.Keep(d.X,d.Y,d.R));
    for (const auto& q:reserved) assert(floor2.Keep(q.Plant.X,q.Plant.Y,q.Crown+Plan::Gap));
    while (!floor2.Ready()) assert(floor2.Step(c,w,edition,32));
    W::Thicket brush2;
    W::AdvanceGrowth young2;
    W::DryShade shade2;
    W::Brakes brakes2;
    assert(brush2.Begin(c,w,edition,floor2));
    while (!brush2.Ready()) assert(brush2.Step(c,w,edition,floor2,32));
    assert(young2.Begin(c,w,edition,floor2,brush2));
    while (!young2.Ready()) assert(young2.Step(c,w,edition,floor2,brush2,32));
    assert(shade2.Begin(c,w,edition,floor2,brush2,young2));
    while (!shade2.Ready()) assert(shade2.Step(c,w,edition,floor2,brush2,young2,32));
    assert(brakes2.Begin(c,w,edition,floor2,brush2,young2,shade2,true));
    while (!brakes2.Ready()) assert(brakes2.Step(c,w,edition,floor2,brush2,young2,shade2,s,32));
    std::map<WoodlandFixture::Cell,std::vector<Hold>> index2;
    for (const auto& t:reserved) index2[{bin(t.Plant.X),bin(t.Plant.Y)}].push_back({t.Plant.X,t.Plant.Y,t.Crown+Plan::Gap});
    const auto tally=[&](std::span<const W::Bud> plants,double pad)
    {
        Receipt kept;
        for (const auto& b:plants)
        {
            for (int j=bin(b.Y)-1;j<=bin(b.Y)+1;++j)
            for (int i=bin(b.X)-1;i<=bin(b.X)+1;++i)
            {
                const auto it=index2.find({i,j});
                if (it!=index2.end()) for (auto d:it->second)
                    assert(std::hypot(d.X-b.X,d.Y-b.Y)>=d.R+b.RadiusM+pad);
            }
            if (Fit(s,w,b)==Keep) kept.Add(b);
        }
        std::printf(" %u/%zu:%016llx",kept.Count,plants.size(),kept.Hash);
    };
    std::printf("coupled %s",name.c_str());
    tally(floor2.Resolve(c,w,edition).value(),.025);
    tally(brush2.Resolve(c,w,edition,floor2).value(),.075);
    tally(young2.Resolve(c,w,edition,floor2,brush2).value(),.055);
    tally(shade2.Resolve(c,w,edition,floor2,brush2,young2).value(),.035);
    const auto beds2=brakes2.Resolve(c,w,edition,floor2,brush2,young2,shade2).value();
    const auto split=std::find_if(beds2.begin(),beds2.end(),[](const auto& b){return (b.Id&0xff000000u)==0xc0000000u;});
    tally(beds2.first(std::size_t(split-beds2.begin())),.035);
    tally(beds2.subspan(std::size_t(split-beds2.begin())),.075);
    std::printf("\n");
    assert(p.Current() && extension.Resolve(c,w,tag,prior,brush,young,shade).value().size()==all.size());
}
