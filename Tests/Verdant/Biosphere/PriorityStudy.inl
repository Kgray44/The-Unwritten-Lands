// Survey before granting any small herb. Keep the complete current
// signatures for all adult, site, A35 and original contact decisions.
constexpr std::uint64_t release134=6135;
const auto receipt135=wildTrial?0x9840758fb45879d0ull:corrieTrial?0xac90b91b5634d864ull:0x217c4cba6137bbe3ull;
using First135=W::FirstShelter;
First135 broad134(early),control135(early),bad135(early),partial135(early),active135(early);
static_assert(!First135::Herb(7) && !First135::Herb(11) && !First135::Herb(19) &&
              !First135::Herb(20) && !First135::Herb(24) && !First135::Herb(43) &&
              !First135::Herb(46) && !First135::Herb(49) && !First135::Herb(100));
assert(!active135.Begin(fresh,release134,receipt135,false));
assert(bad135.Begin(fresh,release134,receipt135,true) && !bad135.Consider(release134,0.,0.,0.,31,true));
assert(partial135.Begin(fresh,release134,receipt135,true) && !partial135.Step(release134,clear134,1));
assert(s.SurveySlots.size()==s.Prior.size());
{
    First135 crossed135(early);
    assert(crossed135.Begin(fresh,release134,receipt135^1u,true));
    for (std::size_t i=0;i<s.Prior.size();++i)
    {
        const auto& d=s.Prior[i];
        assert(crossed135.Consider(release134,d.X,d.Y,d.R,s.SurveySlots[i],true));
    }
    assert(!crossed135.Step(release134,clear134,1) && !crossed135.Resolve(release134));
}
const auto prepare135=[&](First135& candidate135,bool permit135,unsigned budget135){
    assert(candidate135.Begin(fresh,release134,receipt135,true));
    assert(!candidate135.Retain(release134,0) && !candidate135.Resolve(release134));
    for (std::size_t i=0;i<s.Prior.size();++i)
    {
        const auto& d=s.Prior[i];
        // Only a fresh uncommitted test vector. No active claims converted.
        assert(candidate135.Consider(release134,d.X,d.Y,d.R,s.SurveySlots[i],permit135));
    }
    while (!candidate135.Ready()) assert(candidate135.Step(release134,clear134,budget135));
    assert(!candidate135.Resolve(fresh) && !candidate135.Retain(fresh,0) &&
           !candidate135.Retain(release134,s.Prior.size()));
};
prepare135(control135,false,17);
assert(!control135.Displaced());
const auto hard135=control135.Resolve(release134).value();
const auto clock134=Clock::now();
prepare135(broad134,true,11);
const double work134=Milliseconds(clock134);
const auto bonus134=broad134.Resolve(release134).value();
assert(!bonus134.empty());
std::ofstream hardFile135(name+"Hard.csv");
hardFile135<<"Id,Parent,Form,X,Y,Z,Yaw,Scale,Root,Crown\n"<<std::setprecision(17);
for (const auto& q:hard135)
{
    const auto& t=q.Plant;
    hardFile135<<t.Id<<','<<q.Parent<<','<<t.Form<<','<<t.X<<','<<t.Y<<','<<t.Z<<','<<t.Yaw<<','
               <<t.Scale<<','<<q.Root<<','<<q.Crown<<'\n';
}
hardFile135.close();
assert(hardFile135);
decltype(s.Prior) prior135;
prior135.reserve(s.Prior.size());
ER::Receipt mask135;
mask135.Word(receipt135);
mask135.Word(frame.Expected);
mask135.Word(broad134.Displaced());
std::ofstream declined135(name+"Unselected.csv");
declined135<<"Ordinal,Slot,X,Y,RadiusM\n"<<std::setprecision(17);
std::map<unsigned,unsigned> yielded135;
// Independently cross the complete initial inventory with all new
// crowns. Original discs are neither moved nor reduced in radius.
for (std::size_t i=0;i<s.Prior.size();++i)
{
    const auto& d=s.Prior[i];
    const auto keep135=broad134.Retain(release134,i).value();
    const bool clear135=std::none_of(bonus134.begin(),bonus134.end(),[&](const Plan::Row& q){
        return std::abs(q.Plant.X-d.X)<5. && std::hypot(q.Plant.X-d.X,q.Plant.Y-d.Y)<=d.R+q.Crown+Plan::Gap;
    });
    assert(keep135==clear135);
    if (keep135) {prior135.push_back(d);continue;}
    const auto at135=w.At(d.X,d.Y).value();
    assert(First135::Herb(s.SurveySlots[i]) && at135.ChannelM>=18.+d.R && at135.CoastM>=16.+d.R);
    mask135.Word(i);mask135.Word(s.SurveySlots[i]);mask135.Disc(d.X,d.Y,d.R);
    declined135<<i<<','<<s.SurveySlots[i]<<','<<d.X<<','<<d.Y<<','<<d.R<<'\n';
    ++yielded135[s.SurveySlots[i]];
}
declined135.close();
assert(declined135 && prior135.size()+broad134.Displaced()==s.Prior.size());
std::printf("priority %s hard=%zu tentative=%zu displaced=%zu retained=%zu order=%016llx",
            name.c_str(),hard135.size(),bonus134.size(),broad134.Displaced(),prior135.size(),mask135.Value);
for (auto [slot135,n135]:yielded135) std::printf(" %u=%u",slot135,n135);
std::printf("\n");
