// Only unmodified 4 m faces far from the fitted bed. A future relief
// trial or a proposed root on a stitch is a separate contact question.
{
    using Grove=W::SteepPockets;
    constexpr Plan::Id escrow=0x1742c85bull;
    const auto openDry=[&](double x,double y,double r,double crown)->std::optional<bool>{
        if (!s->Clear(x,y,crown) || s->Floodplain(x,y,s->Ground(x,y)) || r>=crown) return false;
        for (int j=int(std::floor((y-crown)/4.));j<=std::floor((y+crown)/4.);++j)
        for (int i=int(std::floor((x-crown)/4.));i<=std::floor((x+crown)/4.);++i)
            if (s->Patches.contains({i,j}) || !survey.Uncut(i,j)) return false;
        return true;
    };
    Grove absent;
    assert(!absent.Begin(key,w,mixed,plan,escrow,false));
    Grove steep;
    assert(steep.Begin(key,w,mixed,plan,escrow,true));
    const auto begin51=Clock::now();
    while (!steep.Ready()) assert(steep.Step(key,w,escrow,64,openDry));
    const auto run51=Milliseconds(begin51);
    const auto result=steep.Resolve(key,w,escrow).value();
    assert(!steep.Resolve(key,w,escrow+1) && !steep.Resolve(wrong,w,escrow));
    Grove reversedBudget;
    assert(reversedBudget.Begin(key,w,mixed,plan,escrow,true));
    while (!reversedBudget.Ready()) assert(reversedBudget.Step(key,w,escrow,3,openDry));
    const auto replay51=reversedBudget.Resolve(key,w,escrow).value();
    assert(result.size()==replay51.size());
    std::ofstream out51(std::string(label)+"Escarpment.csv");
    out51<<"Id,Form,X,Y,Z,Scale,Yaw,Exposure,Maturity,Root,Crown,Grade,Relief,Clearance\n"<<std::setprecision(17);
    const auto& count=steep.Tally();
    for (std::size_t i=0;i<result.size();++i)
    {
        const auto& q=result[i];
        const auto& a=q.Row.Tree;
        const auto& b=replay51[i].Row.Tree;
        assert(ids.insert(a.Id).second && a.Form==101 && a.Id==b.Id && a.X==b.X &&
               a.Y==b.Y && a.Z==b.Z && a.Scale==b.Scale && a.Yaw==b.Yaw);
        assert(q.Grade>.52 && q.Grade<=.95 && q.Clearance>=1.92 && q.Relief<=1.0925*a.Scale);
        assert(std::abs(s->Ground(a.X,a.Y)-a.Z)<.00001);
        out51<<a.Id<<','<<a.Form<<','<<a.X<<','<<a.Y<<','<<a.Z<<','<<a.Scale<<','<<a.Yaw<<','
             <<q.Row.Growth.Exposure<<','<<q.Row.Growth.Maturity<<','<<1.15*a.Scale<<','<<2.91*a.Scale<<','
             <<q.Grade<<','<<q.Relief<<','<<q.Clearance<<'\n';
    }
    assert(out51);
    std::vector<Plan::Mounted> slopeMounts;
    for (const auto& r:result) slopeMounts.push_back(mounted(r.Row.Tree));
    assert(steep.CheckPacked(key,w,escrow,slopeMounts,covered));
    assert(!steep.CheckPacked(key,w,escrow+1,slopeMounts,covered));
    if (!slopeMounts.empty())
    {
        assert(!steep.CheckPacked(key,w,escrow,slopeMounts,
            [](const auto&,const auto&){return std::optional<bool>{};}));
        slopeMounts.front().Display.Pivot[2]+=.00026;
        assert(!steep.CheckPacked(key,w,escrow,slopeMounts,covered));
        slopeMounts.front()=mounted(result.front().Row.Tree);
        slopeMounts.front().Axis[1]+=.00055;
        assert(!steep.CheckPacked(key,w,escrow,slopeMounts,covered));
    }
    std::printf("bank steep %s tests=%u soil=%u crown=%u open=%u closed=%u singles=%u groups=%u n=%zu ms=%.2f\n",
        label,count.Tested,count.Suitable,count.CrownVeto,count.SoilVeto,count.Busy,count.Singles,
        count.Clusters,result.size(),run51);
}
