// No ticket is issued on disagreement with any of the earlier layers.
using Plan139=W::Recruits;
using EventId=std::uint64_t;
const auto place=name.substr(0,name.size()-5);
const bool wildTrial=place=="Wildwood",corrieTrial=place=="Corrie";
const auto expectedMid=wildTrial ? 0xbda509262bc5c533ull : corrieTrial ? 0xfc4cf35578cb3763ull : 0xa79cbd693881f0deull;
const auto expectedNurse=wildTrial ? 0xd350b4ec057a5a73ull : corrieTrial ? 0x9ca9e86102d7968bull : 0x865b2d476e87dfc1ull;
assert(midHash==expectedMid && nurseHash==expectedNurse);
assert(draft.Rows.size()==(wildTrial?4038u:corrieTrial?3064u:2925u));
assert(families==(wildTrial?1452:corrieTrial?1057:1045));
assert(remote==(wildTrial?3393:corrieTrial?2616:2350));
const std::array<int,4> expectedKinds=wildTrial ? std::array<int,4>{482,1132,778,1275} :
    corrieTrial ? std::array<int,4>{688,995,875,233} : std::array<int,4>{503,966,705,396};
assert(byForm==expectedKinds);
std::vector<EventId> keep;
for (const auto& shot:granted) keep.push_back(shot.Row.Plant.Id);
namespace ER=W::EventRights;
std::ifstream packet(place+(place=="Ridge"?"-FreshClaims.txt":"-LiveClaims.txt"));
ER::Envelope frame{};
assert(packet>>frame.Version>>frame.Seed>>frame.Producer>>frame.Digest>>frame.Snapshot>>
    frame.Groups>>frame.Parts>>frame.Expected);
assert(frame.Producer==w.Producer && frame.Digest==w.Digest && frame.Snapshot==c.Snapshot() &&
    frame.Parts==(wildTrial?477u:corrieTrial?292u:206u));
assert(frame.Expected==(wildTrial?0x935b84b7db428fe9ull:corrieTrial?0xfba3cc9e3a8e10b2ull:0xd83e805d757882c0ull));
std::vector<ER::Part> hard(frame.Parts);
for (auto& d:hard)
    assert(packet>>d.Event>>d.Form>>d.Count>>d.Ordinal>>d.X>>d.Y>>d.RadiusM>>d.LowM>>d.HighM);
packet>>std::ws;
assert(packet.eof());
ER::Receipt stamp139;
stamp139.Word(frame.Version);stamp139.Word(frame.Seed);stamp139.Word(frame.Producer);stamp139.Word(frame.Digest);
stamp139.Word(frame.Snapshot);stamp139.Word(frame.Groups);stamp139.Word(frame.Parts);
for (const auto& d:hard) stamp139.Append(d);
assert(stamp139.Value==frame.Expected);
struct Hold139 {double X,Y,U,V,R;};
std::map<WoodlandFixture::Cell,std::vector<Hold139>> bins139;
for (const auto& d:hard)
{
    assert(d.RadiusM<=4.5);
    bins139[{bin(d.X),bin(d.Y)}].push_back({d.X,d.Y,0.,0.,d.RadiusM});
}
std::vector<std::array<double,4>> ways134;
{
    std::ifstream file134("Offers.csv");
    std::string row134;
    assert(std::getline(file134,row134) && row134=="Name,Id,TreeId,Key,X,Y,Z,OutX,OutY");
    while (std::getline(file134,row134))
    {
        std::replace(row134.begin(),row134.end(),',',' ');
        std::istringstream parsed134(row134);
        std::string where134;
        EventId id134{},tree134{};
        unsigned animal134{};
        double mx,my,mz,ux,uy;
        assert(parsed134>>where134>>id134>>tree134>>animal134>>mx>>my>>mz>>ux>>uy);
        if (where134!=place) continue;
        assert(std::abs(std::hypot(ux,uy)-1.)<1.e-9);
        ways134.push_back({mx,my,ux,uy});
        bins139[{bin(mx),bin(my)}].push_back({mx,my,ux,uy,.15});
    }
    assert(ways134.size()==(wildTrial ? 15u : corrieTrial ? 17u : 21u));
}
const auto oracle139=[&](const Plan::Row& q,double edge)
{
    for (auto [mx,my,ux,uy]:ways134)
    {
        const double dx=q.Plant.X-mx,dy=q.Plant.Y-my;
        const double advance134=std::clamp(dx*ux+dy*uy,-1.40,1.60);
        if (std::hypot(dx-advance134*ux,dy-advance134*uy)<=edge+.15) return Plan::Right::Closed;
    }
    for (const auto& d:hard)
        if (std::hypot(q.Plant.X-d.X,q.Plant.Y-d.Y)<=d.RadiusM+edge) return Plan::Right::Closed;
    return contact(q,edge);
};

const auto clear134=[&](const Plan::Row& q,double edge)
{
    assert(edge<1.67);
    // Full wind-padded maple and a 4.5 m reservation can cross a 6 m bin.
    const int halo139=(edge+4.5>=6.) ? 2 : 1;
    const double x=q.Plant.X,y=q.Plant.Y;
    for (int j=bin(y)-halo139;j<=bin(y)+halo139;++j)
    for (int i=bin(x)-halo139;i<=bin(x)+halo139;++i)
    {
        const auto it=bins139.find({i,j});
        if (it==bins139.end()) continue;
        for (const auto& a:it->second)
        {
            const double dx=x-a.X,dy=y-a.Y,t=std::clamp(dx*a.U+dy*a.V,-1.40,1.60);
            if (std::hypot(dx-t*a.U,dy-t*a.V)<=edge+a.R) return Plan::Right::Closed;
        }
    }
    return contact(q,edge);
};
for (const auto& b:leaders) add(b.Plant.X,b.Plant.Y,b.Crown+Plan::Gap);
for (const auto& b:draft.Rows) add(b.Row.Plant.X,b.Row.Plant.Y,b.Row.Crown+Plan::Gap);
const auto retained139=cover;
for (const bool wide139 : {false,true})
{
    cover=retained139;
    const auto label139=name+(wide139 ? "Moor" : "Recruits");
    const Plan139::Permit key{frame.Expected,tag,c.Snapshot(),nurseHash,midHash,
        w.Field.Seed,w.Producer,w.Digest,wide139?Plan139::WideRevision:Plan139::Revision,true,true,true,wide139};
    Plan139 plan139;
    const auto at139=Clock::now();
    assert(plan139.Begin(key,p,deck,draft.Rows,keep,leaders) && !plan139.Resolve(key,p));
    const double setup139=Milliseconds(at139);
    size_t steps139=0;
    double largest139=0.;
    while (!plan139.Ready())
    {
        const auto mark=Clock::now();
        assert(plan139.Step(key,p,clear134,64));
        largest139=std::max(largest139,Milliseconds(mark));
        ++steps139;
    }
    const double cost139=Milliseconds(at139);
    const auto rows139=plan139.Resolve(key,p).value();
    const auto& n139=plan139.Stats();
    std::printf("grant %s n=%zu patches=%u/%u rest=%u tries=%u space=%u terrain=%u light=%u holds=%u ext=%u "
      "single=%u steps=%zu bytes=%zu setup=%.3f max64=%.3f total=%.3f\n",label139.c_str(),rows139.size(),
      n139.Patches,n139.Families,n139.Rest,n139.Attempts,n139.Space,n139.Terrain,n139.Cover,n139.RightsVeto,
      n139.ContactVeto,n139.Singles,steps139,plan139.Bytes(),setup139,largest139,cost139);
    assert(!rows139.empty() && n139.Families==unsigned(families));
    assert(n139.Attempts==n139.Space+n139.Terrain+n139.Cover+n139.RightsVeto+n139.ContactVeto+n139.Singles+rows139.size());
    Plan139 second139;
    assert(second139.Begin(key,p,deck,draft.Rows,keep,leaders));
    while (!second139.Ready()) assert(second139.Step(key,p,oracle139,7));
    auto stale139=key;
    ++stale139.Epoch;
    assert(!second139.Resolve(stale139,p));
    const auto other139=second139.Resolve(key,p).value();
    assert(other139.size()==rows139.size());
    for (int i=0;i<6;++i)
    {
        Plan139 broken;
        auto wrong=key;
        if (!i) wrong.Complete=false;
        if (i==1) wrong.Producer++;
        if (i==2) wrong.Nursery++;
        if (i==3) wrong.MatchingCrowns=false;
        if (i==4) wrong.PriorPackingCertified=false;
        if (i==5) wrong.CertifiedMaple=!key.CertifiedMaple;
        assert(!broken.Begin(wrong,p,deck,draft.Rows,keep,leaders) && !broken.Resolve(wrong,p));
    }
    Plan139 unknown139;
    assert(unknown139.Begin(key,p,deck,draft.Rows,keep,leaders));
    assert(!unknown139.Step(key,p,[](const Plan::Row&,double){return Plan::Right::Unknown;},100000));
    assert(!unknown139.Resolve(key,p));
    std::array<unsigned,5> kinds{};
    std::array<std::uint64_t,4> expense{};
    auto csv139=output(label139+".csv");
    std::uint64_t result139=14695981039346656037ull;
    double spacing=1.e3,trail=1.e3;
    unsigned count139=0,last139=0;
    for (size_t i=0;i<rows139.size();++i)
    {
        const auto& q=rows139[i].Site;
        const auto& b=q.Plant;
        const auto& other=other139[i].Site.Plant;
        assert(b.Id==other.Id && b.Form==other.Form && b.Scale==other.Scale && b.Yaw==other.Yaw &&
            b.X==other.X && b.Y==other.Y && b.Z==other.Z && rows139[i].Family==other139[i].Family);
        assert((b.Id&0xff000000ull)==(wide139 ? 0xc7000000ull : 0xc6000000ull) && unique.insert(b.Id).second);
        ++kinds[rows139[i].Index];
        const auto charge139=[&](const auto& model){
            assert(model.Code==b.Form && model.Decorative && b.Scale>=model.MinScale && b.Scale<=model.MaxScale);
            for (int lod=0;lod<4;++lod) expense[lod]+=model.Triangles[lod];
        };
        if (b.Form==206)
        {
            assert(wide139 && rows139[i].Index==4);
            charge139(Verdant::Arbor::MoorMaple::Maple);
        }
        else if (b.Form==314 || b.Form==315) charge139(*Verdant::Arbor::Brushwood::Find(b.Form));
        else charge139(Nurse::Form(int(rows139[i].Index)));
        const double edge=q.Crown+Plan::Gap;
        assert(oracle139(q,edge)==Plan::Right::Open);
        for (int j=bin(b.Y)-1;j<=bin(b.Y)+1;++j)
        for (int h=bin(b.X)-1;h<=bin(b.X)+1;++h)
        {
            const auto it=cover.find({h,j});
            if (it!=cover.end()) for (const auto& d:it->second)
                spacing=std::min(spacing,std::hypot(d.X-b.X,d.Y-b.Y)-d.R-edge);
        }
        add(b.X,b.Y,edge);
        if (b.X>=-edge && b.X<=68.+edge) trail=std::min(trail,std::abs(b.Y)-3.55-edge);
        assert(std::hypot(b.X,b.Y)>=std::sqrt(45.)+edge);
        assert(b.X<43.-edge || b.X>61.+edge || b.Y< -edge || b.Y>7.+edge);
        if (!i || rows139[i-1].Family!=rows139[i].Family)
        {
            assert(!i || (i-last139>=2 && i-last139<=Plan139::Limit));
            ++count139;
            last139=unsigned(i);
        }
        write(csv139,result139,q,int(count139));
    }
#include "PackedRecruits.inl"
    assert(rows139.size()-last139>=2 && count139==n139.Patches && spacing>0. && trail>0. && csv139);
    std::printf("next %s %016llx forms=%u/%u/%u/%u/%u spacing=%.5f trail=%.5f tris=%llu/%llu/%llu/%llu\n",
         label139.c_str(),result139,kinds[0],kinds[1],kinds[2],kinds[3],kinds[4],spacing,trail,expense[0],expense[1],expense[2],expense[3]);
}
