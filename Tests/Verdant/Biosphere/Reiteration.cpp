// Opt-in detached survey. Existing 204 v2 inputs are evidence, never grants.
// Reiteration.exe wildwood <Canopy2e74 folder> <171Bend.log> <11201|11202> [cells]
// Keep assertions on. All output goes to stdout. No world or image writes.
#include "WoodlandFixture.h"
#include "Verdant/Biosphere/ReiterationBatches.h"
#include "Verdant/Arbor/Pocket.h"
#include "Verdant/Biosphere/GapSaplings.h"
#include <set>
#include <fstream>
#include <sstream>
#include <memory>
#include <string>

namespace R=W::ReiterationTrial;
using U64=unsigned long long;
static constexpr R::Ticket Trial{R::Rule,1,2,3,4,5,R::A::Revision,11201,true};

static void Boundary()
{
    assert(!R::Ticket{}.Valid());
    auto old=Trial;
    old.Edition=2;
    assert(!old.Valid());
    old=Trial;
    old.Recipe=R::Palmar;
    assert(old.Valid() && old!=Trial);
    assert(!R::P::Bind(11202,0,"SM_Bankwood_Vault",11202));
    assert(!R::P::Bind(11203,0,"SM_Scaffold_Reach",11201));
    assert(R::P::Bind(11202,7,"SM_Palmate_Vault",11202));
    const R::Disc p{0.,0.,1.,0.,1.};
    assert(R::Touch(p,{2.+R::Guard,0.,1.,1.+R::Guard,2.}));
    assert(!R::Touch(p,{2.+R::Guard+.000001,0.,1.,0.,1.}));
    assert(!R::Touch(p,{0.,0.,1.,1.+R::Guard+.000001,2.}));
    assert(!(R::Cell{0,0,true,0.,0.,0.,.48,1.}).Clear());
    assert(!(R::Cell{0,0,true,0.,0.,0.,0.,0.}).Clear());
    for (unsigned key:{11202u,11203u}) for (unsigned k=0;k<8;++k)
        for (double s:{.90,1.,1.06})
        {
            const auto f=R::A::Resolve(key,k);
            assert(f);
            R::Offer a{{0,0,0,key},{1,key-11000u,-11.,.05,2.,s,37.},k,*f,0.,0.};
            const double yaw=37.*R::C::Degrees,u=s*std::cos(yaw),v=s*std::sin(yaw);
            W::PlantContact::Readback pose{1,key-11000u,{-11.,.05,2.},{u,v,0.},{-v,u,0.},{0.,0.,s}};
            assert(R::Pose(a,pose));
            pose.Z[0]=.00016;
            assert(!R::Pose(a,pose));
            R::Cover c;
            assert(c.Set(a) && c.Count>7 && c.Count<=256);
            const auto head=c.Read().back();
            assert(std::abs(head.R-s*2.85)<1.e-12 &&
                std::abs(head.Low-2.-s*13.35)<1.e-12 &&
                std::abs(head.High-2.-s*16.35)<1.e-12);
            // Midpoints and ends including every knot must be covered.
            for (unsigned j=1;j<f->Path.size();++j) for (unsigned i=0;i<=128;++i)
            {
                const double u=i/128.,t=37.*R::C::Degrees;
                const auto& x=f->Path[j-1];
                const auto& y=f->Path[j];
                const double h=x.X+u*(y.X-x.X),v=x.Y+u*(y.Y-x.Y),z=2.+s*(x.Z+u*(y.Z-x.Z));
                const double px=-11.+s*(std::cos(t)*h-std::sin(t)*v);
                const double py=.05+s*(std::sin(t)*h+std::cos(t)*v);
                bool covered=false;
                for (const auto& d:c.Read().first(c.Count-1))
                    if (std::hypot(px-d.X,py-d.Y)+s*.60<=d.R+1.e-10 &&
                        d.Low<=z-s*.15+1.e-10 && d.High>=z+s*.15-1.e-10) {covered=true;break;}
                assert(covered);
            }
        }
}
static auto Columns(std::string line)
{
    std::replace(line.begin(),line.end(),',',' ');
    return std::istringstream(line);
}

// Compact historical blocker index. Only these two exports include
// measured height inputs. Unmeasured floor rights remain unknown.
struct LowerControl
{
    using Key=std::pair<int,int>;
    static constexpr double Gap=W::GapSaplings::Gap;
    static_assert(Gap==.075);
    std::map<Key,std::vector<R::Disc>> Holds,Undated;
    static Key Cell(double x,double y){return {int(std::floor(x/8.)),int(std::floor(y/8.))};}
    LowerControl(const std::string& folder,const std::string& log,const W::Canopy& parents)
    {
        std::ifstream late(folder+"/WildwoodMixedLate.csv"),wood(folder+"/WildwoodMixedWood.csv"),
            floor(folder+"/WildwoodMixedFloor.csv");
        std::string line;
        assert(std::getline(late,line) && std::getline(wood,line) && std::getline(floor,line));
        std::map<std::pair<double,double>,double> ground;
        double x,y,r;
        while (std::getline(floor,line))
        {
            assert(Columns(line)>>x>>y>>r);
            assert(r>0. && r<=4.5 && std::isfinite(x+y+r) && ground.emplace(std::make_pair(x,y),r).second);
        }
        assert(ground.size()==97690);
        unsigned n=0;
        std::uint64_t hash=14695981039346656037ull,id,parent;
        unsigned f;
        double z,yaw,s,root,h,east,north;
        while (std::getline(late,line))
        {
            assert(Columns(line)>>id>>parent>>f>>x>>y>>z>>yaw>>s>>root>>r>>h);
            hash=((hash^id)*1099511628211ull^f)*1099511628211ull;
            const auto* a=Verdant::Arbor::CrownBands::Find(f,id,0.,0.,false);
            assert(a && (f==111 || f==112 || f==311) && s>0. && r<2.);
            for (const auto& b:a->Bands)
            {
                assert(s*b.RadiusM<=r+1.e-8);
                Holds[Cell(x,y)].push_back({x,y,s*b.RadiusM+Gap,z+s*b.LowM,z+s*b.HighM});
            }
            ++n;
        }
        assert(n==262 && hash==0xbda509262bc5c533ull);
        // Same tilted holds as LivingGround.mjs, no inferred new seats.
        constexpr double profiles[][4]={{.35,.62,.85,.064},{.41,.59,.57,.064},{.39,.64,.86,.064},
            {.42,.61,.61,.064},{.58,.70,.57,0.},{.71,.89,.90,0.},{.66,.86,.90,0.},{.87,1.16,1.28,0.}};
        n=0;
        while (std::getline(wood,line))
        {
            assert(Columns(line)>>id>>parent>>f>>x>>y>>z>>yaw>>s>>r>>east>>north);
            assert((f>=441 && f<=444) || (f>=521 && f<=524));
            const auto& a=profiles[f<500 ? f-441 : f-521+4];
            const double grade=std::hypot(east,north),m=s/std::hypot(grade,1.);
            assert(std::abs(r-a[1]*s)<1.e-9 && std::abs(ground.at({x,y})-r-.075)<1.e-9 &&
                grade<=(f<500?.48:.32)+1.e-9 && r>0. && r<2.);
            ground.erase({x,y});
            Holds[Cell(x,y)].push_back({x,y,r+Gap,z-m*(a[3]+grade*a[0]),z+m*(a[2]+grade*a[0])});
            ++n;
        }
        assert(n==2617 && ground.size()==95073);
        // The original canopy still owns all roots. Count them once, separately
        // from holds which do not identify their installed plant or height.
        for (unsigned i=0;i<parents.Count();++i)
        {
            const auto* t=parents.Parent(i);
            assert(t);
            const auto* form=Art::Find(t->Form);
            const auto p=ground.find({t->X,t->Y});
            assert(form && p!=ground.end() && std::abs(p->second-std::max(.32,form->RootM*t->Scale))<1.e-9);
            ground.erase(p);
        }
        assert(ground.size()==86151);
        for (const auto& [xy,radius]:ground)
            Undated[Cell(xy.first,xy.second)].push_back({xy.first,xy.second,radius,0.,0.});
        Groves(log,parents);
    }
    void Groves(const std::string& path,const W::Canopy& parents)
    {
        // Only the original, unextended registered Bend log. Logical GT
        // transforms give a negative screen. They do not prove packing.
        namespace Art2=Verdant::Arbor;
        constexpr unsigned codes[]={113,314,114,315};
        constexpr const char* names[]={"SM_Compact_SpindleFir","SM_Brushwood_Goldstem",
            "SM_Pocket_FiveNeedle","SM_Brushwood_CopperBud"};
        constexpr unsigned totals[][4]={{482,1132,778,1275},{111,255,232,298}};
        constexpr std::uint64_t ids[]={0xd350b4ec057a5a73ull,0x41ef592e84629f47ull};
        constexpr const char* sets[]={
            "GROVE_SET layer=0 count=3667 original=3667 ids=d350b4ec057a5a73 all=d350b4ec057a5a73",
            "GROVE_SET layer=1 count=896 original=896 ids=41ef592e84629f47 all=41ef592e84629f47"};
        std::set<std::uint64_t> seen,known;
        for (unsigned i=0;i<parents.Count();++i) known.insert(parents.Parent(i)->Id);
        unsigned level=0,count[4]{};
        std::uint64_t stamp=14695981039346656037ull;
        bool canopy=false,stand=false,mid=false;
        std::ifstream in(path);
        std::string line;
        while (std::getline(in,line))
        {
            assert(line.find("GROVE_INVALID")==std::string::npos);
            if (line.find("WILDWOOD_CANOPY parents=")!=std::string::npos)
            {
                assert(!canopy && line.find("parents=8922 snapshot=7a44f0a524e30890")!=std::string::npos);
                canopy=true;
            }
            if (line.find("WOODLAND_MIDSTORY ready=1 count=262 fir=182 hemlock=36 birch=44 ids=bda509262bc5c533")!=std::string::npos) mid=true;
            if (line.find("GROVE_STAND ")!=std::string::npos)
            {
                assert(!stand && level==2 && line.find("active=0 prefix=41ef592e84629f47 poses=b39ec13c062a887f original=896")!=std::string::npos);
                stand=true;
            }
            if (line.find("GROVE_SET ")!=std::string::npos)
            {
                assert(level<2 && line.find(sets[level])!=std::string::npos && stamp==ids[level]);
                for (unsigned i=0;i<4;++i) {assert(count[i]==totals[level][i]);count[i]=0;}
                ++level;
                stamp=14695981039346656037ull;
            }
            const auto start=line.find("GROVE_POSE ");
            if (start==std::string::npos) continue;
            assert(canopy && level<2);
            auto words=Columns(line.substr(start));
            const auto field=[&](const char* name)
            {
                std::string token;
                assert(words>>token);
                const auto first=token.find('=');
                assert(first!=std::string::npos && token.substr(0,first)==name && first+1<token.size());
                return token.substr(first+1);
            };
            std::string token;
            assert(words>>token && token=="GROVE_POSE" && std::stoul(field("layer"))==level);
            const auto id=std::stoull(field("id")),parent=std::stoull(field("parent"));
            const auto f=std::stoul(field("code")),group=std::stoul(field("group"));
            assert(group<4 && f==codes[group] && seen.insert(id).second && known.contains(parent));
            assert(std::stoul(field("ordinal"))==count[group]++);
            field("source");field("family");
            assert(field("extra")=="0");
            const auto x=std::stod(field("xyz"));
            double y,z;
            assert(words>>y>>z);
            const double s=std::stod(field("scale")),yaw=std::stod(field("yaw"));
            assert(field("mesh")==names[group] && !(words>>token) && std::abs(yaw)<=180.00001 &&
                std::abs(x)<477. && std::abs(y)<477. && std::abs(z)<512. && s>=.89999 && s<=1.06001);
            const auto& f0=group<2 ? Art2::Compact::Forms[group] : Art2::Pocket::Forms[group-2];
            assert(f0.Code==f);
            // Retain even the empty space between the per-tier radial
            // rings. Registration error is additional to the nursery gap.
            Holds[Cell(x,y)].push_back({x,y,f0.RadiusM*s+Gap,z-s*f0.DepthM,z+s*f0.HeightM});
            stamp=((stamp^id)*1099511628211ull^f)*1099511628211ull;
        }
        assert(in.eof() && level==2 && stand && mid && seen.size()==4563);
    }
    // A floor disc with no vertical receipt can veto but cannot certify.
    // Track any such overlap for the final field survey. Height here is
    // room above the old ground at that anchor, not a guessed plant top.
    bool Unresolved(const W::World& w,const R::Offer& a,std::span<const R::Disc> rows) const
    {
        double margin=1.e6;
        std::set<std::pair<double,double>> touched;
        for (const auto& d:rows)
        {
            const auto [i,j]=Cell(d.X,d.Y);
            for (int y=j-1;y<=j+1;++y) for (int x=i-1;x<=i+1;++x)
            {
                const auto p=Undated.find({x,y});
                if (p==Undated.end()) continue;
                for (const auto& f:p->second)
                {
                    if (std::hypot(f.X-d.X,f.Y-d.Y)>d.R+f.R+.075+R::Guard) continue;
                    const auto site=w.At(f.X,f.Y);
                    assert(site);
                    touched.emplace(f.X,f.Y);
                    margin=std::min(margin,d.Low-site->ElevationM-R::Guard);
                }
            }
        }
        if (touched.empty()) return false;
        std::printf("R112_XY_ONLY %llu %u %u %.17g\n",U64(a.Tree.Id),a.Sector,unsigned(touched.size()),margin);
        return true;
    }
    bool Clear(std::span<const R::Disc> rows) const
    {
        for (const auto& t:rows)
        {
            const auto [i,j]=Cell(t.X,t.Y);
            for (int y=j-1;y<=j+1;++y) for (int x=i-1;x<=i+1;++x)
            {
                const auto p=Holds.find({x,y});
                if (p!=Holds.end()) for (const auto& b:p->second) if (R::Touch(t,b)) return false;
            }
        }
        return true;
    }
};

struct Archive
{
    const R::Ticket Expected;
    const W::World& Land;
    const WoodlandFixture& Map;
    const LowerControl& Prior;
    bool Verbose=false;
    mutable unsigned Samples=0,XY=0;
    bool Current(const R::Ticket& k,const R::Baseline& b) const
    {
        return k==Expected && &b.Land==&Land && b.Land.Digest==0x845b1ddbu && b.Parents.Snapshot()==W::SugarStand::Snapshot;
    }
    bool Original(const R::Ticket&,unsigned,const W::Belt::Row& p,unsigned key,std::string_view mesh) const
    {
        if (key==11203) return p.Slope && p.Tree.Form==203 && mesh=="SM_Scaffold_Reach";
        if (key==11202) return p.Slope && p.Tree.Form==202 && mesh==(Expected.Recipe==R::Palmar ? "SM_Palmate_Vault" : "SM_Bankwood_Vault");
        return !mesh.empty();
    }
    std::optional<bool> Lower(const R::Ticket&,const R::Offer&,std::span<const R::Disc> rows) const
    {
        return Prior.Clear(rows);
    }
    void Blocked(const R::Ticket&,const R::Offer& a,std::uint64_t other) const
    {
        if (Verbose) std::printf("R112_BLOCK %llu %u %llu\n",U64(a.Tree.Id),a.Sector,U64(other));
    }
    void CellsAt(const R::Ticket&,const R::Offer& a,std::span<const R::Cell> cells) const
    {
        for (const auto& c:cells)
        {
            ++Samples;
            if (Verbose)
            {
                if (!c.Known)
                {
                    std::printf("R112_WET %llu %u %d %d %d\n",U64(a.Tree.Id),a.Sector,int(c.Tip),c.X,c.Y);
                    continue;
                }
                std::printf("R112_CELL %llu %u %d %d %d %.17g %.17g %.17g %.17g %.17g %d\n",
                    U64(a.Tree.Id),a.Sector,int(c.Tip),c.X,c.Y,c.Meadow,c.Clearing,c.Sum,c.Opening,c.StemsHa,int(c.Clear()));
            }
        }
    }
    std::optional<R::Reading> Read(const R::Ticket&,const R::Offer&,R::Phase) const {assert(false);return {};}
    std::optional<bool> Screen(const R::Ticket&,const R::Offer& a,std::span<const R::Disc> rows,R::Phase p) const
    {
        assert(p==R::Phase::Nomination);
        for (const auto& d:rows)
        {
            // Existing map holds plus the unmodified approach rectangles.
            // Archive has no certified corridor ceiling. Hold entire columns.
            const double r=d.R+R::Guard;
            // A max-scale tip plus a 13 m mask reaches beyond one
            // 16 m neighbouring cell. Retain the original grid, look two out.
            const auto [u,v]=WoodlandFixture::KeyAt(d.X,d.Y);
            for (int j=v-2;j<=v+2;++j) for (int i=u-2;i<=u+2;++i)
            {
                const auto group=Map.Masks.find({i,j});
                if (group!=Map.Masks.end()) for (const auto& b:group->second)
                    if (std::hypot(d.X-b.X,d.Y-b.Y)<=r+b.R) return false;
            }
            if (std::hypot(d.X,d.Y)<=6.71+r ||
                (d.X>=-r && d.X<=68.+r && std::abs(d.Y)<=3.55+r) ||
                (d.X>=43.-r && d.X<=61.+r && d.Y>=-r && d.Y<=7.+r)) return false;
        }
        if (Prior.Unresolved(Land,a,rows)) ++XY;
        // Remaining lower, water, routes, habitat, bodies and readback are
        // deliberately unknown here. Survey can only report an opportunity.
        return std::nullopt;
    }
    void Report(const R::Ticket&,const R::Offer& a,R::Result r) const
    {
        if (r==R::Result::Offered || r==R::Result::Unknown) return;
        std::printf("R112_ROW %llu %u %u %u %u %s %.17g %.17g %u\n",U64(a.Tree.Id),a.Owner.Group,
            a.Owner.Row,a.Owner.Carrier,a.Sector,a.Art.Mesh,a.Score,a.Priority,unsigned(r));
    }
};

static void Survey(const std::string& folder,const std::string& log,bool palm,bool verbose)
{
    namespace J=Verdant::CoveSelection;
    const auto w=J::ForestFor({204,512.,84.},J::Wildwood.Digest);
    const auto prior=std::make_unique<WoodlandFixture>(w);
    W::BeltMix b;
    assert(b.Build(w,.64f,[&](double x,double y,double r){return prior->Clear(x,y,r);},true));
    W::Canopy parents;
    std::uint64_t display=14695981039346656037ull;
    for (const auto& row:b.Rows())
    {
        const auto& p=row.Tree;
        assert(parents.Add(p));
        const auto* crown=Art::CrownFor(p.Form,p.Id);
        const auto group=p.Form*4u+(crown ? crown->Slot : 0u);
        display=((display^p.Id)*1099511628211ull^group)*1099511628211ull;
    }
    assert(parents.Freeze(w) && parents.Snapshot()==W::SugarStand::Snapshot && display==R::L::DisplayId);
    // Match the old signal-producing join against the maple-only path.
    const auto frozen=R::L::Bind(w,parents,2,display);
    assert(frozen);
    using Pair=std::pair<std::uint64_t,unsigned>;
    std::vector<Pair> order;
    unsigned acted=0;
    assert(R::L::ForEach101(w,parents,*frozen,b,8922,
        [&](unsigned i,std::uint64_t id,unsigned group){
            if (i!=order.size()) return false;
            order.emplace_back(id,group);
            return true;
        },[&](const R::L::Entry& item){++acted;return item.Site.Id==item.Tree.Id;}));
    assert(acted==5502 && order.size()==8922);
    unsigned joined=0;
    const auto exact=[&](unsigned i,std::uint64_t id,unsigned group){
        return i==joined++ && i<order.size() && order[i]==std::make_pair(id,group);
    };
    assert(R::L::ForEach101(w,parents,*frozen,b,8922,exact,R::L::RosterOnly{}) && joined==8922);
    for (unsigned fault:{0u,4461u,8921u})
    {
        joined=0;
        order[fault].second^=1;
        assert(!R::L::ForEach101(w,parents,*frozen,b,8922,exact,R::L::RosterOnly{}));
        assert(joined==fault+1);
        order[fault].second^=1;
    }
    R::LC::Index habitat;
    assert(habitat.Begin(w,parents,parents.Snapshot()) && habitat.Step(w,parents,R::L::Count) && habitat.Ready());
    const R::Baseline input{w,parents,b,habitat,Verdant::Ecoregions::Defaults,2,display};
    auto ticket=Trial;
    if (palm)
    {
        ticket.Recipe=R::Palmar;
        ticket.Edition=R::P::Revision;
        ticket.Assets=R::P::Revision;
        ++ticket.Generation;
    }
    const LowerControl lower(folder,log,parents);
    const Archive host{ticket,w,*prior,lower,verbose};
    std::printf("R112_INPUT survey=1 edition=%u parent=%s registered=4563 mid=262 wood=2617 roots=8922 xy_only=86151\n",
        ticket.Edition,palm?"SM_Palmate_Vault":"SM_Bankwood_Vault");
    R::Plan plan;
    assert(plan.Begin(ticket,input,host));
    auto stale=ticket;
    ++stale.Claims;
    R::Plan mismatch;
    assert(!mismatch.Begin(stale,input,host) && !plan.Preview(ticket,host));
    while (!plan.Ready()) assert(plan.Step(ticket,17,host));
    const auto rows=plan.Preview(ticket,host);
    assert(rows && !plan.Preview(stale,host) && !plan.Certified(ticket,host));
    assert(!R::Batches::Stage(plan,stale,input,host));
    const auto batches=R::Batches::Stage(plan,ticket,input,host);
    assert(batches);
    std::set<std::pair<unsigned,unsigned>> members;
    unsigned added=0,shifted=0;
    for (const auto& batch:batches->Draws)
    {
        unsigned index=0;
        for (const auto& m:batch.Members)
        {
            assert(batch.Group==m.Group && m.Row<b.Rows().size() && m.Carrier<8594);
            assert(m.Ordinal<(m.Group==11202 ? W::SugarStand::Count : W::ShoulderStand::Count));
            assert(members.emplace(m.Group,m.Ordinal).second);
            const auto parent=palm ? R::P::Resolve(m.Group,0) : R::A::Resolve(m.Group,0);
            assert(parent);
            if (batch.Mesh!=parent->Parent) ++added;
            else shifted+=index!=m.Ordinal;
            if (verbose)
                std::printf("R112_BATCH %u %u %u %u %llu %s %u\n",m.Group,m.Ordinal,m.Row,m.Carrier,
                    U64(b.Rows()[m.Row].Tree.Id),batch.Mesh.data(),index);
            ++index;
        }
    }
    assert(members.size()==R::Hosts && added==rows->size());
    std::printf("R112_LAYOUT members=%u draws=%u added=%u retained_shifted=%u live=0\n",
                unsigned(members.size()),batches->Nonempty(),added,shifted);
    const auto n=plan.Totals();
    assert(n.Directions==8*R::Hosts && n.Candidates==n.Open+n.Ground+n.Rights+n.Contested+n.Selected);
    assert(n.Selected==rows->size() && n.Unknown==n.Contested+n.Selected && host.Samples>=n.Directions);
    std::printf("R112_SURVEY_ONLY live=0 parents=%016llx directions=%u cells=%u stem=%u head=%u "
        "lower=%u nominees=%u opening=%u ground=%u rights=%u unverified=%u lost=%u provisional=%u unresolved_xy=%u\n",
        U64(parents.Snapshot()),n.Directions,host.Samples,n.Stem,n.Head,n.Lower,n.Candidates,
        n.Open,n.Ground,n.Rights,n.Unknown,n.Contested,n.Selected,host.XY);
    assert(!plan.Verify(ticket,1,host) && !plan.Certified(ticket,host));
}
int main(int argc,char** argv)
{
    Boundary();
    if (argc==1) return 0;
    assert((argc==5 || argc==6) && std::string_view(argv[1])=="wildwood");
    const auto arm=std::string_view(argv[4]);
    assert(arm=="11201" || arm=="11202");
    assert(argc!=6 || std::string_view(argv[5])=="cells");
    Survey(argv[2],argv[3],arm=="11202",argc==6);
}
