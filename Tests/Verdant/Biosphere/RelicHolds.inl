// Project V6 whole events onto the complete retained mixed rights.
// Source rows already carry the V6 water and rock decisions. Low is
// diagnostic only. Never authorize a log on the strength of Low alone.
struct Hold { double X,Y,R; };
struct Event
{
    unsigned Form;
    bool Foot=true,Full=true;
    std::vector<Hold> Parts;
};
using EventId=std::uint64_t;
std::map<std::pair<bool,EventId>,Event> events;
std::vector<Hold> granted;
{
    const auto wild=w.Digest==Route::Wildwood.Digest;
    const auto ridge=w.Digest==Route::Ridge.Digest;
    assert(c.Snapshot()==(wild ? 0x7a44f0a524e30890ull : ridge ? 0xe9206c1404374d35ull : 0xe42f6a24afc9ca47ull));
    const auto label=name.substr(0,name.size()-5);
    std::ifstream file(label+"-Holds.csv");
    std::string header;
    std::getline(file,header);
    assert(header=="Event,Form,Ordinal,X,Y,RadiusM");
    unsigned n=0;
    while (std::getline(file,header))
    {
        std::replace(header.begin(),header.end(),',',' ');
        std::istringstream line(header);
        EventId id{};
        unsigned code{},ordinal{};
        double x{},y{},r{};
        assert(line>>id>>code>>ordinal>>x>>y>>r);
        assert(id && (code==451 || code==452 || code==454) && r>0. && r<=W::Rights::Limit);
        auto& e=events[{code!=454,id}];
        if (!ordinal) e.Form=code;
        assert(e.Parts.size()==ordinal && code==e.Form);
        e.Parts.push_back({x,y,r});
        e.Foot&=p.ClearLow(x,y,r,[](const W::Stem&){return true;}).value_or(false);
        e.Full&=p.Clear(x,y,r).value_or(false);
        ++n;
    }
    assert(n==(wild?1123u:ridge?802u:608u) && events.size()==(wild?19u:ridge?14u:9u));
    std::ofstream sheet(name+"Events.csv");
    sheet<<"Event,Form,Parts,Foot,Full,External,Granted,Reason\n";
    unsigned low=0,high=0,arches=0,logs=0;
    for (const auto& [key,e]:events)
    {
        bool external=true;
        for (auto d:e.Parts) for (auto a:granted)
            if (std::hypot(a.X-d.X,a.Y-d.Y)<=a.R+d.R) external=false;
        low+=e.Foot;
        high+=e.Full;
        assert(!e.Full || e.Foot);
        const bool accept=e.Full && external;
        if (accept)
        {
            granted.insert(granted.end(),e.Parts.begin(),e.Parts.end());
            (e.Form==454 ? arches : logs)++;
        }
        sheet<<key.second<<','<<e.Form<<','<<e.Parts.size()<<','<<e.Foot<<','<<e.Full<<','<<external<<','<<accept
             <<','<<(!e.Foot?"root_floor_or_path":!e.Full?"crown":!external?"prior_event":"open")<<'\n';
    }
    sheet.close();
    assert(sheet);
    std::printf("events %s n=%zu low=%u high=%u logs=%u arches=%u\n",label.c_str(),events.size(),low,high,logs,arches);
}
// All actual candidate floor discs, including retained rejections. Stand
// roots plus any camera-independent movement and padding are included.
// Use the canopy CSV separately for broad and vertical crown holds.
{
    std::ofstream disks(name+"Floor.csv");
    disks<<"X,Y,RadiusM\n"<<std::setprecision(17);
    for (const auto& [key,list]:cover)
        for (const auto& d:list) disks<<d.X<<','<<d.Y<<','<<d.R<<'\n';
    disks.close();
    assert(disks);
}
