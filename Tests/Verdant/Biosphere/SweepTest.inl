// Test V6's complete conservative volumes. Compare all tree band pairs
// without the production lookup, plus the full earlier floor and path.
// Neither sensitivity result grants or moves any event.
for (const auto& dataset:{std::string("Sweep"),std::string("Edge"),std::string("Drift")})
{
    struct Result
    {
        unsigned Form{},Parts{},Last{};
        bool Bands=true,Prefix=true,Full=true;
    };
    const auto label=name.substr(0,name.size()-5);
    std::ifstream file(label+"-"+dataset+".csv");
    std::string header;
    std::getline(file,header);
    assert(header=="Event,Form,Ordinal,X,Y,RadiusM,LowM,HighM");
    std::map<EventId,Result> swept;
    std::size_t parts=0;
    while (std::getline(file,header))
    {
        std::replace(header.begin(),header.end(),',',' ');
        std::istringstream line(header);
        EventId id{};
        unsigned code{},ordinal{};
        double x{},y{},r{},lo{},hi{};
        assert(line>>id>>code>>ordinal>>x>>y>>r>>lo>>hi);
        auto& e=swept[id];
        if (!ordinal) e.Form=code;
        assert(id && r>0. && r<=W::Rights::Limit && lo<=hi);
        if (dataset=="Drift")
        {
            assert(e.Form==408 && (e.Parts ? (code==405 || code==406) && ordinal>e.Last : !ordinal));
            e.Last=ordinal;
        }
        else assert(code==e.Form && ordinal==e.Parts);
        ++e.Parts;
        ++parts;
        const auto a=early.ClearEvent(fresh,x,y,r,lo,hi,true);
        const auto b=late.ClearEvent(tag,x,y,r,lo,hi,true);
        assert(a && b && (!*b || *a));
        bool safe=true;
        for (const auto& held:deck.Rows())
        {
            const auto& t=held.Tree;
            if (std::abs(t.X-x)>10. || std::abs(t.Y-y)>10.) continue;
            const auto d=std::hypot(t.X-x,t.Y-y);
            const auto& shape=*Art::Find(t.Form);
            if (d>r+shape.CrownM*t.Scale) continue;
            const auto* profile=Verdant::Arbor::CrownBands::Find(t.Form,t.Id,held.Growth.Exposure,held.Growth.Maturity,held.Slope);
            if (!profile) profile=Verdant::Arbor::YoungBands::Find(t.Form);
            const double hold=shape.Intent==Art::Collision::ExistingProxy ? std::max(shape.RootM,1.15) : shape.RootM;
            if (!profile || d<=r+hold*t.Scale) {safe=false;break;}
            for (const auto& band:profile->Bands)
                if (band.RadiusM*t.Scale+r>=d && t.Z+band.LowM*t.Scale<=hi+.02 &&
                    t.Z+band.HighM*t.Scale>=lo-.02) safe=false;
            if (!safe) break;
        }
        const bool common=safe && std::hypot(x,y)>=std::sqrt(45.)+r &&
            (x< -r || x>68.+r || std::abs(y)>3.55+r) && (x<43.-r || x>61.+r || y< -r || y>7.+r);
        bool prefix=common;
        if (prefix) for (const auto& d:s.Prior)
            if (std::abs(x-d.X)<8. && std::hypot(x-d.X,y-d.Y)<=r+d.R) {prefix=false;break;}
        const auto bare=p.ClearLow(x,y,r,[](const W::Stem&){return true;});
        assert(bare && prefix==*a && (*bare && safe)==*b);
        e.Bands&=safe;
        e.Prefix&=*a;
        e.Full&=*b;
    }
    if (dataset=="Sweep")
    {
        assert(swept.size()==events.size());
        for (const auto& [k,e]:events)
            assert(swept.contains(k.second) && swept.at(k.second).Parts==e.Parts.size());
    }
    else if (dataset=="Drift")
    {
        assert(swept.size()==(label=="Wildwood"?2u:label=="Corrie"?14u:11u));
        assert(parts==(label=="Wildwood"?8u:label=="Corrie"?52u:36u));
    }
    else
    {
        assert(swept.size()==(label=="Wildwood"?55u:label=="Corrie"?17u:14u));
        assert(parts==(label=="Wildwood"?3653u:label=="Corrie"?1109u:926u));
    }
    std::ofstream result(name+dataset+".csv");
    result<<"Event,Form,Parts,Bands,Prefix,Full\n";
    unsigned bands=0,prefixes=0,complete=0;
    for (const auto& [id,e]:swept)
    {
        result<<id<<','<<e.Form<<','<<e.Parts<<','<<e.Bands<<','<<e.Prefix<<','<<e.Full<<'\n';
        bands+=e.Bands;
        prefixes+=e.Prefix;
        complete+=e.Full;
    }
    result.close();
    assert(result);
    std::printf("sweep %s %s events=%zu parts=%zu bands=%u prefix=%u full=%u\n",
        label.c_str(),dataset.c_str(),swept.size(),parts,bands,prefixes,complete);
}
