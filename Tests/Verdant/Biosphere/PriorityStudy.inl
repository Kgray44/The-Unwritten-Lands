// Survey before granting any small herb. Keep the complete current
// signatures for all adult, site, A35 and original contact decisions.
constexpr std::uint64_t release134=6135;
const auto receipt135=wildTrial?0x9840758fb45879d0ull:corrieTrial?0xac90b91b5634d864ull:0x217c4cba6137bbe3ull;
using First135=W::FirstShelter;
First135 broad134(early),control135(early),bad135(early),partial135(early),active135(early);
static_assert(!First135::Herb(7) && !First135::Herb(11) && !First135::Herb(19) &&
              !First135::Herb(20) && !First135::Herb(24) && !First135::Herb(43) &&
              !First135::Herb(46) && !First135::Herb(49) && !First135::Herb(100));
assert(s.SurveySlots.size()==s.Prior.size());
constexpr std::uint64_t fixed135=7135;
const auto permission135=[&](std::uint64_t stamp135,bool permit135){
    auto policy135=First135::StartPolicy(fresh,stamp135,receipt135,frame.Expected);
    for (auto slot135:s.SurveySlots)
        First135::AppendPolicy(policy135,slot135,permit135 && First135::Herb(slot135));
    return policy135.Value;
};
const auto allowed135=permission135(release134,true);
const auto locked135=permission135(fixed135,false);
assert(allowed135 && locked135 && allowed135!=locked135);
assert(!active135.Begin(fresh,release134,receipt135,frame.Expected,allowed135,false));
assert(bad135.Begin(fresh,release134,receipt135,frame.Expected,allowed135,true) &&
       !bad135.Consider(release134,0.,0.,0.,31,true));
assert(partial135.Begin(fresh,release134,receipt135,frame.Expected,allowed135,true) &&
       !partial135.Step(release134,clear134,1));
// One stale field at a time. Identical geometry cannot license a change
// of slot, permission or preceding events. Reject before the first station.
for (int scenario135=0;scenario135<4;++scenario135)
{
    First135 crossed135(early);
    const auto survey135=receipt135^(scenario135==0 ? 1ull : 0ull);
    const auto events135=frame.Expected^(scenario135==3 ? 1ull : 0ull);
    assert(crossed135.Begin(fresh,release134,survey135,events135,allowed135,true));
    bool altered135=false;
    for (std::size_t i=0;i<s.Prior.size();++i)
    {
        const auto& d=s.Prior[i];
        auto slot135=s.SurveySlots[i];
        bool permit135=First135::Herb(slot135);
        if (!altered135 && permit135)
        {
            if (scenario135==1) slot135=slot135==31u?32u:31u;
            if (scenario135==2) permit135=false;
            altered135=true;
        }
        assert(crossed135.Consider(release134,d.X,d.Y,d.R,slot135,permit135));
    }
    assert(altered135 && !crossed135.Step(release134,clear134,1) &&
           !crossed135.Resolve(release134) && !crossed135.Stats().Stations);
}
const auto prepare135=[&](First135& candidate135,bool permit135,unsigned budget135){
    const auto stamp135=permit135?release134:fixed135;
    const auto maskStamp135=permit135?allowed135:locked135;
    assert(candidate135.Begin(fresh,stamp135,receipt135,frame.Expected,maskStamp135,true));
    assert(!candidate135.Retain(stamp135,0) && !candidate135.Resolve(stamp135));
    for (std::size_t i=0;i<s.Prior.size();++i)
    {
        const auto& d=s.Prior[i];
        // Only a fresh uncommitted test vector. No active claims converted.
        const auto slot135=s.SurveySlots[i];
        assert(candidate135.Consider(stamp135,d.X,d.Y,d.R,slot135,permit135 && First135::Herb(slot135)));
    }
    while (!candidate135.Ready()) assert(candidate135.Step(stamp135,clear134,budget135));
    assert(!candidate135.Resolve(fresh) && !candidate135.Retain(fresh,0) &&
           !candidate135.Retain(stamp135,s.Prior.size()));
};
prepare135(control135,false,17);
assert(!control135.Displaced() && !control135.Resolve(release134));
const auto hard135=control135.Resolve(fixed135).value();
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
std::printf("policy %s hard=%016llx tentative=%016llx\n",name.c_str(),locked135,allowed135);
std::printf("priority %s hard=%zu tentative=%zu displaced=%zu retained=%zu order=%016llx",
            name.c_str(),hard135.size(),bonus134.size(),broad134.Displaced(),prior135.size(),mask135.Value);
for (auto [slot135,n135]:yielded135) std::printf(" %u=%u",slot135,n135);
std::printf("\n");
