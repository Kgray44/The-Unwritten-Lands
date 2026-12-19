// Run after the complete v2 mixed passes. Check against the unmodified
// 2e74f668 native proposals including the hidden rock and beach holds.
if (w.Digest==Route::Wildwood.Digest)
    assert(s.Prior.size()==16135+1200+215 && all.size()==21510 && total.Hash==0x31c5a59ed3517b6full);
else if (w.Digest==Route::Corrie.Digest)
    assert(s.Prior.size()==14223+854+326 && all.size()==12853 && total.Hash==0xf3fa72cde64f5667ull);
else
    assert(s.Prior.size()==15334+551+215 && all.size()==18446 && total.Hash==0xf4364d7e86970d67ull);

const auto& deck=*mixedDeck;
W::CanopyLayer late(p);
assert(late.Begin(deck,tag,true));
assert(late.PrepareContacts(tag,[]{return false;}));
std::printf("grant %s speculative=%zu\n",name.c_str(),late.ContactCount());
if (w.Digest==Route::Wildwood.Digest) assert(late.ContactCount()==2494);
while (!late.Ready()) assert(late.Step(tag,contact,23));
const auto leaders=late.Resolve(tag).value();
using Nurse=Verdant::Underwood::FNursePlan;
const Verdant::Underwood::FForestPlan job{s};
Nurse draft;
assert(draft.Build(job,p,deck));
std::vector<Nurse::Shoot> granted;
std::uint64_t midHash=14695981039346656037ull,nurseHash=midHash;
const auto output=[](const std::string& file){
    std::ofstream out(file);
    out<<"Id,Parent,Form,X,Y,Z,Yaw,Scale,Root,Crown,Group\n"<<std::setprecision(17);
    return out;
};
const auto write=[](std::ofstream& csv,std::uint64_t& stamp,const Plan::Row& q,int group){
    const auto& b=q.Plant;
    stamp=((stamp^b.Id)*1099511628211ull^b.Form)*1099511628211ull;
    csv<<b.Id<<','<<q.Parent<<','<<b.Form<<','<<b.X<<','<<b.Y<<','<<b.Z<<','<<b.Yaw<<','<<b.Scale<<','
       <<q.Root<<','<<q.Crown<<','<<group<<'\n';
};
auto midCsv=output(name+"Late.csv"),grantCsv=output(name+"Nurse.csv");
for (const auto& b:leaders) write(midCsv,midHash,b,0);
int families=0,remote=0;
std::array<int,4> byForm{};
for (size_t k=0;k<draft.Rows.size();)
{
    const int group=draft.Rows[k].Group;
    const auto first=granted.size();
    while (k<draft.Rows.size() && draft.Rows[k].Group==group)
    {
        const auto& shoot=draft.Rows[k++];
        const auto& q=shoot.Row;
        const double edge=q.Crown+Nurse::Pad;
        bool nearTree=false;
        for (const auto& tall:leaders)
            if (std::hypot(tall.Plant.X-q.Plant.X,tall.Plant.Y-q.Plant.Y)<=tall.Crown+Nurse::Pad+edge)
                { nearTree=true; break; }
        if (!nearTree && contact(q,edge)==Plan::Right::Open) granted.push_back(shoot);
    }
    if (granted.size()-first<2) {granted.resize(first);continue;}
    ++families;
    for (auto j=first;j<granted.size();++j)
    {
        const auto& shot=granted[j];
        const auto& b=shot.Row.Plant;
        assert(unique.insert(b.Id).second);
        ++byForm[shot.Index];
        remote+=b.X*b.X+b.Y*b.Y>10000.;
        write(grantCsv,nurseHash,shot.Row,group);
    }
}
std::printf("nurse %s late=%zu %016llx offered=%zu families=%d %d/%d/%d/%d remote=%d signed=%016llx\n",
    name.c_str(),leaders.size(),midHash,draft.Rows.size(),families,byForm[0],byForm[1],byForm[2],byForm[3],remote,nurseHash);
assert(midCsv && grantCsv);
std::ofstream lower(name+"Lower.csv");
lower<<"Id,Parent,Form,X,Y,Z,Yaw,Scale,Crown,East,North\n"<<std::setprecision(17);
std::ofstream duff139(name+"Duff.csv");
duff139<<"Id,Parent,Form,X,Y,Z,Yaw,Scale,Crown,East,North\n"<<std::setprecision(17);
const auto record=[&](std::span<const W::Bud> plants){
    for (const auto& b:plants)
    {
        const bool fallen=b.Code>=401 && b.Code<=414;
        if ((!fallen && (b.Code<441 || (b.Code>444 && b.Code<521) || b.Code>524)) || Fit(s,w,b)!=Keep) continue;
        const double z=s.Ground(b.X,b.Y);
        const auto hit=W::DryContact(w,b,z,true).value();
        (fallen?duff139:lower)<<b.Id<<','<<b.Parent<<','<<b.Code<<','<<b.X<<','<<b.Y<<','<<z<<','<<b.Yaw<<','<<b.Size<<','
             <<b.RadiusM<<','<<hit.East<<','<<hit.North<<'\n';
    }
};
record(prior.Resolve(c,w,tag).value());
record(brush.Resolve(c,w,tag,prior).value());
record(young.Resolve(c,w,tag,prior,brush).value());
record(shade.Resolve(c,w,tag,prior,brush,young).value());
record(all);
assert(lower);
// Optical only. Do not invent physical IDs for the accepted Vale transforms.
std::ofstream herbs139(name+"Herbs.csv");
herbs139<<"Form,X,Y,Z,Yaw,Scale,Tall,Crown,East,North\n"<<std::setprecision(17);
for (const auto& herb:s.Captured)
{
    assert(herb.Up.Z>0.);
    herbs139<<herb.Code<<','<<herb.X<<','<<herb.Y<<','<<herb.Z<<','
       <<std::atan2(herb.Bearing.Y,herb.Bearing.X)*180./std::numbers::pi<<','<<herb.Size<<','<<herb.Tall<<','
       <<Living::Vale::Find(herb.Code)->TiltedRadiusM*herb.Size<<','
       <<-herb.Up.X/herb.Up.Z<<','<<-herb.Up.Y/herb.Up.Z<<'\n';
}
assert(herbs139);
#ifdef BIOSPHERE_RECRUITS
#include "Recruits.inl"
#endif
