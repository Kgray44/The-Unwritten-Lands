#include "PrecisionStand.h"
#include "ArrivalChecks.h"
#include "Verdant/Biosphere/PilotWork.h"
#include "Verdant/Biosphere/PilotProof.h"
#include "BankDepth.h"
#include "Verdant/Terra/BoulderSupport.h"
#include "Verdant/Arbor/DisplayInputs.h"
#include <numbers>
#include <string_view>
#include <chrono>
#include <cstdio>
#include <memory>

namespace R=Verdant::Biosphere::Regional;
namespace V=Terra::Valley;
namespace Display=Verdant::Arbor::Pilot;
using Clock=std::chrono::steady_clock;

struct Grant
{
    bool Valid=true,Complete=true;
    Key Cut=0;
    bool Current(const R::Ticket&) const {return Valid;}
    bool Covers(const R::Ticket&,int halo) const {return Complete && halo==17;}
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key id) const {return Cut==id;}
};

static R::Ticket Input(const V::World& world)
{
    return {{9,7,3,1},world.Digest,1,1,1,R::Revision,world.Producer,R::Palette::Expanded,{world.Field,8,0,0,1,1}};
}

struct Receipt
{
    std::vector<R::Tree> Stems;
    std::vector<Plant> Herbs;
    Key Hash=14695981039346656037ull,Ids{},Trunks{};
};

static Receipt Run(const V::World& land,PrecisionStand& s,bool backwards,int fault=0,Key cut=0,
                   std::uint32_t worldWord=9)
{
    auto job=std::make_unique<R::Pilot>(backwards);
    Grant grant;
    grant.Cut=cut;
    auto id=Input(land);
    id.World[0]=worldWord;
    const auto original=id;
    if (fault==1) id.TerrainRevision=land.Producer==V::Revision ? R::EastCove : V::Revision;
    if (fault==2) id.Terrain=land.Digest==0xed5ba057 ? 0x13780f7c : 0xed5ba057;
    if (fault==3) grant.Complete=false;
    int steps=0,probes=0,trees=0,herbs=0;
    double sum=0.,peak=0.;
    const auto validate=[&](const R::Ticket&,const auto& p){
        if constexpr (std::is_same_v<std::remove_cvref_t<decltype(p)>,R::Tree>) ++trees;
        else ++herbs;
        if (fault==4 && (trees+herbs)==3) return R::Admission::Wet;
        return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
            ++probes;
            const double z=s.Ground(x,y);
            const double grade=std::hypot(s.Ground(x+.00001,y)-z,s.Ground(x,y+.00001)-z)*100000.;
            return R::Contact{z,grade,z>1. && !Submerged(s,x,y,1.)};
        });
    };
    while (job->State()!=R::Phase::Ready && job->State()!=R::Phase::Fallback)
    {
        assert(!job->Resolve(id,s,grant));
        ++steps;
        assert(steps<12000);
        if (fault==5 && steps>100) grant.Valid=false;
        if (fault==6 && steps==100) s.Plants[23].push_back({});
        if (fault==7 && steps==100)
        {
            assert(job->CompletedTiles()>0);
            ++id.World[0]; // Same seed and terrain in a different world.
        }
        const auto start=Clock::now();
        job->Advance(id,land,s,grant,validate);
        const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        sum+=ms;peak=std::max(peak,ms);
    }
    const auto* batch=job->Resolve(id,s,grant);
    if (fault==6) s.Plants[23].pop_back();
    if (fault)
    {
        assert(!batch && job->State()==R::Phase::Fallback);
        if (fault==4) assert(job->ContactFailure()==R::Admission::Wet);
        if (fault==7)
        {
            assert(job->Failure()==R::Hold::Stale && !job->Resolve(original,s,grant));
            assert(job->Advance(original,land,s,grant,validate)==R::Phase::Fallback);
        }
        return {};
    }
    if (!batch)
        std::fprintf(stderr,"FAIL tile=%d checks=%d reason=%d live=%d\n",job->CompletedTiles(),trees+herbs,int(job->Failure()),int(job->ContactFailure()));
    assert(batch && job->CompletedTiles()==96);
    assert(Display::CurrentGrant(batch->Input,land,id.World,id.Edits));
    assert(Display::ValidRows(batch->Trees(),batch->Groups(),batch->Physical));
    auto foreign=id;
    ++foreign.World[0];
    assert(!job->Resolve(foreign,s,grant) && !Display::CurrentGrant(id,land,foreign.World,id.Edits));
    assert(!Display::CurrentGrant(id,land,id.World,id.Edits+1));
    auto legacy=id;
    legacy.Tile.Recipe=7;
    assert(!job->Resolve(legacy,s,grant) && !Display::CurrentGrant(legacy,land,id.World,id.Edits));
    Receipt out;
    int first=0,physical=0;
    unsigned previous=0;
    const auto add=[&](Key value){out.Hash=(out.Hash^value)*1099511628211ull;};
    std::array<int,6> patchTrees{},patchHerbs{};
    std::array<HerbMix,96> expected{};
    std::set<Key> ids;
    for (const auto& group:batch->Groups())
    {
        assert(group.First==first && group.Count>0 && group.Form>previous);
        previous=group.Form;
        Key last=0;
        for (int n=0;n<group.Count;++n)
        {
            const auto& p=batch->Trees()[first++];
            assert(p.Form==group.Form && p.Id>last && ids.insert(p.Id).second && R::Approach(p));
            assert(!s.OnStone(p.X,p.Y,p.Root) && s.BankDistance(p.X,p.Y)>4.35+p.Root);
            for (const auto& old:out.Stems) assert(!R::Compete(p,old));
            for (const auto& old:s.Trees) assert(std::hypot(p.X-old.X,p.Y-old.Y)>=p.Root+2.26);
            if (p.Intent==R::Collision::ExistingProxy) ++physical;
            ++patchTrees.at(2*int(p.X/48.)+int(p.Y>=0.));
            add(p.Id);add(p.Form);
            for (double v:{p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown,p.Radius,p.Height}) add(std::bit_cast<Key>(v));
            out.Stems.push_back(p);
            last=p.Id;
            if (!backwards && !cut)
                std::printf("%08x,%016llx,%u,%d,%d,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n",
                    land.Digest,p.Id,p.Form,p.I,p.J,p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown);
        }
    }
    for (const auto& p:batch->Plants())
    {
        const int ix=int(p.X/12.),iy=int(std::floor(p.Y/12.));
        const int section=2*(ix/4)+int(iy>=0);
        ++patchHerbs.at(section);
        ++expected.at(16*section+4*((iy+4)%4)+ix%4).Counts[int(p.Kind)];
        assert(ids.insert(p.Id).second && !s.OnStone(p.X,p.Y,p.Space) && s.BankDistance(p.X,p.Y)>4.35+p.Space);
        for (const auto& q:out.Stems) assert(std::hypot(p.X-q.X,p.Y-q.Y)>=p.Space+q.Root);
        for (const auto& q:out.Herbs) assert(!Overlap(p,q));
        out.Hash=PlacementDigest(out.Hash,p);
        out.Herbs.push_back(p);
    }
    for (int k=0;k<96;++k)
        assert(batch->HabitatMix[k].Revision==1 && expected[k].Counts==batch->HabitatMix[k].Counts);
    for (int k=5;k<31;++k)
    for (const auto& t:s.Plants[k])
    {
        const double radius=RetainedRadius(k,t.Scale.GetAbs());
        if (radius<=0.) continue;
        const auto free=[&](double x,double y,double pad){return std::hypot(x-.01*t.Location.X,y-.01*t.Location.Y)>=radius+pad;};
        for (const auto& p:out.Stems) assert(free(p.X,p.Y,p.Root));
        for (const auto& p:out.Herbs) assert(free(p.X,p.Y,p.Space));
    }
    assert(trees==first && first==int(batch->Trees().size()) && physical==batch->Physical && herbs==int(out.Herbs.size()));
    assert(probes==9*(trees+herbs));
    const R::PilotProof proof(*batch);
    assert(proof.Full==out.Hash);
    out.Ids=proof.Ids;
    out.Trunks=proof.Trunks;
    if (!cut && land.Producer==R::EastCove && proof.Full==R::CoveStamp.Full)
    {
        if (!backwards) ArrivalChecks::Exercise(*batch,id,s);
    }
    else assert(R::CheckArrival(batch,id,{0.,0.,10.,.43,.99},R::CoveStamp).State==R::ArrivalState::Unavailable);
    std::fprintf(stderr,"ids=%016llx trunks=%016llx ",out.Ids,out.Trunks);
    std::fprintf(stderr,"world=%08x producer=%08x retained=%d trees=%d physical=%d herbs=%d families=%zu probes=%d hash=%016llx steps=%d ms=%.4f peak=%.4f bytes=%zu\n",
        land.Digest,land.Producer,job->Indexed(),trees,physical,herbs,batch->Groups().size(),probes,out.Hash,steps,sum,peak,job->Bytes());
    for (int k=0;k<6;++k) std::fprintf(stderr," %d/%d",patchTrees[k],patchHerbs[k]);
    std::fprintf(stderr,"\n");
    grant.Valid=false;
    assert(!job->Resolve(id,s,grant));
    return out;
}

static void Verify(const V::World& land,bool footing)
{
    int tested=0,kept=0;
    PrecisionStand s(land,[&](const auto& site,const auto& z){
        ++tested;
        if (footing && !V::BoulderSupported(8,site,z)) return false;
        ++kept;
        return true;
    });
    assert(tested>0 && kept>0 && (footing ? kept<tested : kept==tested));
    std::fprintf(stderr,"footing=%d boulders=%d/%d in stock fixture\n",int(footing),kept,tested);
    const auto a=Run(land,s,false);
    if (land.Producer==R::EastCove) assert((a.Hash==R::CoveStamp.Full)==footing);
    const auto b=Run(land,s,true);
    assert(!a.Stems.empty() && !a.Herbs.empty() && a.Hash==b.Hash && a.Stems==b.Stems && a.Herbs==b.Herbs);
    assert(a.Ids==b.Ids && a.Trunks==b.Trunks);
    for (int k=1;k<=6;++k) Run(land,s,false,k);
    const auto& p=a.Stems.front();
    auto cut=Run(land,s,false,0,p.Id);
    assert(cut.Stems.size()+1==a.Stems.size() && cut.Herbs==a.Herbs);
    assert(cut.Ids!=a.Ids && cut.Trunks!=a.Trunks && cut.Hash!=a.Hash);
}

static void CheckFootprints()
{
    struct Stand {List<PoseSample> Plants[31];} s;
    for (auto& group:s.Plants) group.push_back({});
    int seen=0;
    assert(R::StockFootprints(s,[&](int k,std::string_view name){
        ++seen;
        if (k==5) return name=="Fern";
        if (k==20) return name=="Shale";
        if (k==23) return name=="Wrack";
        if (k==24) return name=="Scarp";
        if (k==30) return name=="QuartzChips";
        return k>5 && k!=21 && k!=22 && !name.empty();
    }) && seen==24);
    for (int replacement:{5,17,20,23,24,25,30})
    {
        const auto matches=[&](int k,const char*){return k!=replacement;};
        assert(!R::StockFootprints(s,matches));
        s.Plants[replacement].clear();
        assert(R::StockFootprints(s,matches));
        s.Plants[replacement].push_back({});
    }
}

// A fresh job, retained stand and terrain on each visit. The previous live
// result cannot be reused. This tests reconstruction from identity only,
// never serializes a player or drives Core's actual waymark controller.
static Receipt Cove(std::uint32_t worldWord,bool reverse,bool interrupt)
{
    auto land=V::GenerateCove({1166,512.,84.});
    assert(land.Digest==0x13780f7c && land.Producer==R::EastCove);
    PrecisionStand stand(land,[](const auto& site,const auto& z){return V::BoulderSupported(8,site,z);});
    if (interrupt) Run(land,stand,false,7);
    auto result=Run(land,stand,reverse,0,0,worldWord);
    assert(result.Stems.size()==28 && result.Herbs.size()==872);
    assert(result.Ids==0x2a6aa01eb9609e6aull && result.Trunks==0x0f41108fc0a7ac08ull &&
           result.Hash==0xb3740891b6d0247aull);
    return result;
}

static void CheckReturn(bool restart)
{
    if (!restart)
    {
        const auto saved=Cove(9,false,true);
        // Same recipe with a foreign GUID is a stricter stale-owner test
        // than a different terrain. Shared local IDs must not grant reuse.
        const auto other=Cove(10,true,false);
        const auto back=Cove(9,true,false);
        assert(saved.Stems==other.Stems && saved.Herbs==other.Herbs);
        assert(saved.Stems==back.Stems && saved.Herbs==back.Herbs);
        return;
    }
    const auto result=Cove(9,false,false);
    double clearance=1.e9;
    int bodies=0;
    for (const auto& p:result.Stems)
    {
        if (p.Intent!=R::Collision::ExistingProxy) continue;
        ++bodies;
        // Arbor Stand.h centre, yaw around Z, Visit's 43 cm capsule.
        // Project onto the entire measured path including both endpoints.
        const double a=p.Yaw*std::numbers::pi/180.;
        const double x=p.X+p.Scale*(.04*std::cos(a)+.02*std::sin(a));
        const double y=p.Y+p.Scale*(.04*std::sin(a)-.02*std::cos(a));
        const double d=std::hypot(x-std::clamp(x,0.,47.71753),y);
        clearance=std::min(clearance,d-p.Radius-.43);
    }
    assert(bodies==23 && clearance>0.);
    std::fprintf(stderr,"route_cm=4771.753 pawn_radius_m=0.43 bodies=%d min_gap_m=%.6f\n",bodies,clearance);
}

int main(int argc,char** argv)
{
    const bool footing=argc==2 && std::string_view(argv[1])=="--footing";
    const bool restart=argc==2 && std::string_view(argv[1])=="--restart";
    const bool revisit=argc==2 && std::string_view(argv[1])=="--revisit";
    if (argc!=1 && !footing && !restart && !revisit) return 2;
    CheckFootprints();
    const Coast::Field f{1166,512.,84.};
    std::puts("Terrain,Id,Form,I,J,X,Y,Z,Yaw,Scale,Root,Crown");
    if (restart || revisit)
    {
        CheckReturn(restart);
        return 0;
    }
    auto world=V::Generate(f);
    assert(world.Digest==0xed5ba057 && world.Producer==V::Revision);
    Verify(world,footing);
    world=V::GenerateCove(f);
    assert(world.Digest==0x13780f7c && world.Producer==R::EastCove);
    Verify(world,footing);
}
