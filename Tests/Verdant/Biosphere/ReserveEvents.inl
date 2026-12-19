// Bind the unmodified mixed prefix to a separate event receipt. Input
// file loading and negative controls do not contribute to planning cost.
namespace ER=W::EventRights;
const auto place=name.substr(0,name.size()-5);
const auto wildTrial=w.Digest==Route::Wildwood.Digest;
const auto corrieTrial=w.Digest==Route::Corrie.Digest;
std::ifstream input(place+"-Claims.txt");
ER::Envelope frame{};
assert(input>>frame.Version>>frame.Seed>>frame.Producer>>frame.Digest>>frame.Snapshot>>
       frame.Groups>>frame.Parts>>frame.Expected);
assert(frame.Groups==(wildTrial?9u:corrieTrial?4u:5u) && frame.Parts==(wildTrial?477u:corrieTrial?292u:230u));
std::vector<ER::Part> packet(frame.Parts);
for (auto& d:packet)
    assert(input>>d.Event>>d.Form>>d.Count>>d.Ordinal>>d.X>>d.Y>>d.RadiusM>>d.LowM>>d.HighM);
input>>std::ws;
assert(input.eof() && granted.empty());
// Independently match the manifest to the held V6 projections including
// exact contact radii. V6 has already screened these against fixed rights.
const auto originalParts=[&](const ER::Part& d)->std::optional<bool>{
    auto it=events.find({d.Form!=454,d.Event});
    if (it==events.end() || d.Ordinal>=it->second.Parts.size()) return {};
    const auto& part=it->second.Parts[d.Ordinal];
    return d.Form==it->second.Form && d.Count==it->second.Parts.size() &&
        d.X==part.X && d.Y==part.Y && d.RadiusM==part.R;
};
#ifdef BIOSPHERE_SURVEY133
// Check the original group list against the new initial floor too, then
// replace it with the independently signed live V6 sweep. No rounding,
// no relaxing clearance, no reordering or adding a different event.
assert(ER::Accept(early,fresh,w,c,frame,packet,true,originalParts));
std::ifstream regenerated(place+"-LiveClaims.txt");
ER::Envelope liveFrame{};
assert(regenerated>>liveFrame.Version>>liveFrame.Seed>>liveFrame.Producer>>liveFrame.Digest>>
       liveFrame.Snapshot>>liveFrame.Groups>>liveFrame.Parts>>liveFrame.Expected);
assert(liveFrame.Groups==frame.Groups && liveFrame.Parts==packet.size());
assert(liveFrame.Expected==(wildTrial?0x935b84b7db428fe9ull:corrieTrial?0xfba3cc9e3a8e10b2ull:0x27500f930539f60cull));
frame=liveFrame;
std::map<std::pair<EventId,unsigned>,ER::Part> liveParts;
double liveChange=0.;
for (auto& d:packet)
{
    const auto previous=d;
    assert(regenerated>>d.Event>>d.Form>>d.Count>>d.Ordinal>>d.X>>d.Y>>d.RadiusM>>d.LowM>>d.HighM);
    assert(d.Event==previous.Event && d.Form==previous.Form && d.Count==previous.Count &&
           d.Ordinal==previous.Ordinal);
    liveChange=std::max({liveChange,std::abs(d.X-previous.X),std::abs(d.Y-previous.Y),
                         std::abs(d.RadiusM-previous.RadiusM),std::abs(d.LowM-previous.LowM),
                         std::abs(d.HighM-previous.HighM)});
    assert(liveParts.emplace(std::make_pair(d.Event,d.Ordinal),d).second);
}
regenerated>>std::ws;
assert(regenerated.eof());
std::printf("resweep %s maximum=%.12g\n",name.c_str(),liveChange);
const auto known=[&](const ER::Part& d)->std::optional<bool>{
    const auto it=liveParts.find({d.Event,d.Ordinal});
    if (it==liveParts.end()) return {};
    const auto& part=it->second;
    return d.Form==part.Form && d.Count==part.Count && d.X==part.X && d.Y==part.Y &&
           d.RadiusM==part.RadiusM && d.LowM==part.LowM && d.HighM==part.HighM;
};
#else
const auto& known=originalParts;
#endif
const auto valid=[&](const ER::Envelope& f,std::span<const ER::Part> rows)
{
    return ER::Accept(early,fresh,w,c,f,rows,true,known);
};
#ifdef BIOSPHERE_SITE134
if (place=="Ridge")
#include "Ridge134.inl"
#endif
const auto reserveBegin=Clock::now();
assert(valid(frame,packet));
for (auto& d:packet) granted.push_back({d.X,d.Y,d.RadiusM});
const double validationMs=Milliseconds(reserveBegin);
const auto unknown=[](const ER::Part&)->std::optional<bool>{return {};};
assert(!ER::Accept(early,fresh,w,c,frame,packet,true,unknown));
assert(!ER::Accept(late,tag,w,c,frame,packet,true,known));
assert(!ER::Accept(early,tag,w,c,frame,packet,true,known));
assert(!valid(frame,std::span<const ER::Part>(packet).subspan(1)));
auto crossedIdentity=frame;
++crossedIdentity.Version;
assert(!valid(crossedIdentity,packet));
crossedIdentity=frame;
++crossedIdentity.Snapshot;
assert(!valid(crossedIdentity,packet));
crossedIdentity=frame;
++crossedIdentity.Producer;
assert(!valid(crossedIdentity,packet));
auto changedPacket=packet;
changedPacket.front().HighM+=.001;
assert(!valid(frame,changedPacket));
std::swap(changedPacket.front().HighM,changedPacket.front().LowM);
assert(!valid(frame,changedPacket));
changedPacket=packet;
std::swap(changedPacket[1],changedPacket[2]);
assert(!valid(frame,changedPacket));
// Rights are order-sensitive within the fixed recipe. Keep all source
// reservations intact, including hidden rights. Do not mix in a live nonce.
ER::Receipt prefixReceipt;
prefixReceipt.Word(frame.Expected);
prefixReceipt.Word(s.Prior.size());
for (const auto& d:s.Prior) prefixReceipt.Disc(d.X,d.Y,d.R);
double eventTread=1000.,eventResume=1000.,eventStand=1000.,eventCross=1000.;
const auto segment=[](double x,double y,double l,double h,double north){
    return std::hypot(x-std::clamp(x,l,h),y-north);
};
for (const auto& d:packet)
{
    eventTread=std::min(eventTread,segment(d.X,d.Y,0.,68.,0.)-d.RadiusM);
    eventResume=std::min(eventResume,segment(d.X,d.Y,47.718,56.558,3.463)-d.RadiusM);
    eventCross=std::min(eventCross,segment(d.Y,d.X,0.,3.463,47.718)-d.RadiusM);
    eventStand=std::min(eventStand,std::hypot(d.X-eye.Eye.X,d.Y-eye.Eye.Y)-d.RadiusM);
}
assert(std::min({eventTread,eventCross,eventResume})>.44);
std::printf("prefix %s events=%u parts=%u groups=%016llx rights=%016llx inspect_ms=%.4f verify_ms=%.4f "
            "route=%.3f/%.3f/%.3f stand=%.3f\n",name.c_str(),frame.Groups,frame.Parts,
            frame.Expected,prefixReceipt.Value,inspectMs,validationMs,eventTread,eventCross,eventResume,eventStand);

// Independent Corrie entrance observation. Never add it to granted.
std::vector<Hold> alternative;
unsigned blockedByPrefix=0;
if (corrieTrial)
{
    std::ifstream ingress("Corrie15-Sweep.csv");
    std::string entry;
    assert(std::getline(ingress,entry) && entry=="Event,Form,Ordinal,X,Y,RadiusM,LowM,HighM");
    while (std::getline(ingress,entry))
    {
        std::replace(entry.begin(),entry.end(),',',' ');
        std::istringstream record(entry);
        ER::Part d{};
        assert(record>>d.Event>>d.Form>>d.Ordinal>>d.X>>d.Y>>d.RadiusM>>d.LowM>>d.HighM);
        assert(d.Event==11724897706188556170ull && d.Form==454 && d.Ordinal==alternative.size());
        if (!early.ClearEvent(fresh,d.X,d.Y,d.RadiusM,d.LowM,d.HighM,true).value_or(false))
            ++blockedByPrefix;
        alternative.push_back({d.X,d.Y,d.RadiusM});
    }
    assert(ingress.eof() && alternative.size()==24);
}
const auto probeAlternative=[&](const char* pass,EventId key,unsigned code,double x,double y,double radius,bool kept)
{
    for (std::size_t part=0;part<alternative.size();++part)
    {
        const auto& d=alternative[part];
        const double clearance=std::hypot(d.X-x,d.Y-y)-radius-d.R;
        if (clearance<=0.)
            std::printf("ingress hit=%s id=%llu code=%u part=%zu gap=%.7f realized=%d\n",
                        pass,key,code,part,clearance,int(kept));
    }
};
if (corrieTrial)
{
    std::printf("ingress 1490971545 prefixBlocked=%u/24\n",blockedByPrefix);
    for (const auto& d:packet) probeAlternative("event",d.Event,d.Form,d.X,d.Y,d.RadiusM,true);
}
