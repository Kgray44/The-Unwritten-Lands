// Keep full mixed rights, certified V6 grants, the late saplings and the
// complete earlier 431-434 station survey. No dependencies on visible rows.
{
    namespace Bank=W::FreshBank;
    std::map<std::pair<int,int>,Bank::Node> nodes;
    const auto read=[&](int i,int j)->std::optional<Bank::Node>{
        const auto key=std::pair{i,j};
        const auto it=nodes.find(key);
        if (it!=nodes.end()) return it->second;
        if (!s.Node(i,j)) return Bank::Node{};
        const double x=.25*i,y=.25*j;
        const auto v=s.River.Vertex(s.Field,x,y,s.Base(x,y));
        const auto n=Bank::Packed(float(100.*(v.Bed+v.Depth)),float(100.*v.Depth),v.Gravel,v.Wet,s.Base(x,y)<.69);
        assert(n);
        nodes.emplace(key,*n);
        return n;
    };
    const auto retained=late.Resolve(tag).value();
    const auto room=[&](double x,double y,double r)->std::optional<bool>{
        if (!s.Clear(x,y,r,false) || s.Floodplain(x,y,s.Ground(x,y))) return false;
        for (auto d:granted) if (std::hypot(x-d.X,y-d.Y)<=r+d.R) return false;
        for (const auto& b:retained)
            if (std::hypot(x-b.Plant.X,y-b.Plant.Y)<=r+b.Crown+Plan::Gap) return false;
        return p.Clear(x,y,r);
    };
    Bank::Reader river;
    assert(river.Capture(w,tag,s.River,s.Course.Num()-1));
    assert(!river.Transect(w,c,tag));
    while (!river.Ready()) assert(river.Step(w,c,tag,8,read,room));
    const auto reach=river.Transect(w,c,tag).value();
    assert(!river.Transect(w,c,tag+1) && !reach.empty());
    const auto banks=river.Count(w,c,tag).value();
    const auto clear=[&](double x,double y,double radius)->std::optional<bool>{
        for (std::size_t k=0;k<banks;++k)
        {
            const auto b=river.Get(w,c,tag,k).value().Plant;
            if (std::hypot(x-b.X,y-b.Y)<=radius+b.RadiusM+.06) return false;
        }
        return room(x,y,radius);
    };
    const auto missing=[](int,int)->std::optional<Bank::Node>{return {};};
    assert(!Bank::BankThicket(w,c,reach.front(),missing,clear));
    const auto probe=[&](bool reverse)
    {
        std::vector<Bank::Willow> proposed;
        for (std::size_t k=0;k<reach.size();++k)
        {
            const auto& station=reach[reverse ? reach.size()-1-k : k];
            const auto group=Bank::BankThicket(w,c,station,read,clear).value();
            for (unsigned i=0;i<group.Count;++i) proposed.push_back(group.Rows[i]);
        }
        std::map<std::uint64_t,Bank::Willow> accepted;
        for (const auto& q:proposed)
        {
            if (std::ranges::any_of(proposed,[&](const auto& b){return Bank::Yields(q,b);})) continue;
            assert(accepted.emplace(q.Plant.Id,q).second);
        }
        return std::pair{proposed.size(),accepted};
    };
    const auto [offered,winners]=probe(false);
    const auto [back,reverse]=probe(true);
    assert(back==offered && winners.size()==reverse.size());
    std::ofstream willow(name+"River.csv");
    willow<<"Id,Form,X,Y,Z,Yaw,Scale,Root,Crown,WaterX,WaterY,Level,Grade\n"<<std::setprecision(17);
    unsigned alder=0;
    double highest=0.;
    std::uint64_t ids=14695981039346656037ull;
    for (const auto& [id,q]:winners)
    {
        const auto& b=q.Plant;
        const auto& a=reverse.at(id).Plant;
        const auto& art=*Verdant::Arbor::Riparian::Find(b.Form);
        assert(b.Form==a.Form && a.X==b.X && a.Y==b.Y && b.Z==a.Z && b.Scale==a.Scale && b.Yaw==a.Yaw);
        assert(!unique.contains(id) && b.Id==id && (b.Form==312 || b.Form==313));
        assert(clear(b.X,b.Y,q.Crown+.075).value() && std::abs(s.Ground(b.X,b.Y)-b.Z)<1.e-5);
        assert(Bank::At(read,q.WaterX,q.WaterY).value().Ground.Lower>=.04);
        for (const auto& [key,u]:winners)
            if (key!=id) assert(std::hypot(b.X-u.Plant.X,b.Y-u.Plant.Y)>q.Crown+u.Crown+.15);
        for (int k=0;k<64;++k)
        {
            const double theta=k*std::numbers::pi/32.;
            for (double r:{q.Root,q.Crown})
            {
                const auto point=Bank::At(read,b.X+r*std::cos(theta),b.Y+r*std::sin(theta)).value();
                assert(point.Ground.Upper<-.005);
                const double rise=point.Ground.Z-b.Z;
                if (r==q.Root) assert(std::abs(rise)<=art.ReliefM*b.Scale+1.e-8);
                else assert(rise<=(art.BranchM-.02)*b.Scale+1.e-8);
            }
        }
        alder+=b.Form==312;
        highest=std::max(highest,q.Grade);
        ids=((ids^id)*1099511628211ull^b.Form)*1099511628211ull;
        willow<<id<<','<<b.Form<<','<<b.X<<','<<b.Y<<','<<b.Z<<','<<b.Yaw<<','<<b.Scale<<','<<q.Root<<','
              <<q.Crown<<','<<q.WaterX<<','<<q.WaterY<<','<<q.Level<<','<<q.Grade<<'\n';
    }
    willow.close();
    assert(willow);
    std::printf("river %s stations=%zu bank=%zu proposed=%zu accepted=%zu alder=%u willow=%zu grade=%.6f ids=%016llx\n",
                name.c_str(),reach.size(),banks,offered,winners.size(),alder,winners.size()-alder,highest,ids);
}
