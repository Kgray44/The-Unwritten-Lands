// All initial discs, even small herbs, retain their original rights.
// Trial A and B differ only in whether flexible tips may touch.
using Sprays136=W::Sprays;
namespace Bands136=Verdant::Arbor::ShootBands;
constexpr std::uint64_t release134=6136;
const auto prefix136=wildTrial?0x9840758fb45879d0ull:corrieTrial?0xac90b91b5634d864ull:0x217c4cba6137bbe3ull;
const Sprays136::Ticket tips136{fresh,release134,prefix136,frame.Expected,packet.size(),true,true,true};
auto rigid136=tips136;
rigid136.Owner=7136;
rigid136.FlexibleTips=false;
{
    Sprays136 stale136(early),old136(early),active136(early),missing136(early);
    auto copy136=tips136;
    copy136.Fresh=false;
    assert(!active136.Begin(copy136));
    copy136=tips136;
    copy136.MatchingArt=false;
    assert(!missing136.Begin(copy136));
    copy136=tips136;
    copy136.Events^=1;
    assert(stale136.Begin(tips136) && !stale136.Step(copy136,clear134,1) && !stale136.Resolve(tips136));
    copy136=tips136;
    copy136.Survey^=1;
    assert(old136.Begin(copy136) && !old136.Step(copy136,clear134,1024) && !old136.Report().Tests);
}
const auto solve136=[&](Sprays136& run136,const Sprays136::Ticket& t136,unsigned budget136){
    assert(run136.Begin(t136) && !run136.Resolve(t136));
    unsigned steps136=0;
    while (!run136.Ready()) {assert(run136.Step(t136,clear134,budget136));++steps136;}
    auto bad136=t136;
    bad136.FlexibleTips=!bad136.FlexibleTips;
    assert(!run136.Resolve(bad136));
    const auto rows136=run136.Resolve(t136).value();
    assert(!rows136.empty());
    const auto& cov136=run136.Report();
    std::printf("spray %s tips=%d groups=%u members=%zu tested=%u held=%u grade=%u adults=%u habitat=%u "
                "terrain=%u contact=%u collision=%u small=%u steps=%u bytes=%zu\n",name.c_str(),
                int(t136.FlexibleTips),cov136.Groups,rows136.size(),cov136.Tests,cov136.FirstHold,cov136.Grade,
                cov136.Adult,cov136.Habitat,cov136.Terrain,cov136.Closed,cov136.Collision,cov136.Small,
                steps136,run136.Bytes());
    return rows136;
};
Sprays136 hold136(early),live136(early);
const auto locked136=solve136(hold136,rigid136,19);
const auto bonus136=solve136(live136,tips136,7);
Sprays136 replay136(early);
const auto repeat136=solve136(replay136,tips136,29);
assert(repeat136.size()==bonus136.size());
for (std::size_t i=0;i<bonus136.size();++i)
{
    const auto& lhs136=bonus136[i];
    const auto& rhs136=repeat136[i];
    const auto& a=lhs136.Plant;
    const auto& b=rhs136.Plant;
    assert(a.Id==b.Id && a.Form==b.Form && a.X==b.X && a.Y==b.Y && a.Z==b.Z &&
           a.Scale==b.Scale && a.Yaw==b.Yaw && lhs136.Parent==rhs136.Parent &&
           lhs136.Root==rhs136.Root && lhs136.Crown==rhs136.Crown);
}
// Pairwise sweeps are evaluated independently in absolute elevation,
// including every vertical seam, without the solver's pruning shortcuts.
const auto screen136=[&](std::span<const Plan::Row> rows136,bool soft136){
    std::ofstream out136(name+(soft136?"Sprays.csv":"Firm.csv"));
    out136<<"Id,Parent,Form,X,Y,Z,Yaw,Scale,Root,Crown,Height\n"<<std::setprecision(17);
    std::map<unsigned,unsigned> kinds136;
    std::map<EventId,unsigned> groups136;
    std::map<WoodlandFixture::Cell,std::vector<Plan::Row>> occupied136;
    std::map<WoodlandFixture::Cell,std::vector<Hold>> existing136;
    for (auto d:s.Prior) existing136[{bin(d.X),bin(d.Y)}].push_back({d.X,d.Y,d.R});
    for (const auto& t:initial134)
        existing136[{bin(t.Plant.X),bin(t.Plant.Y)}].push_back({t.Plant.X,t.Plant.Y,t.Crown+Plan::Gap});
    std::array<EventId,4> cost136{};
    EventId last136=0;
    unsigned touched136=0,under136=0,off136=0;
    double minWood136=100.,minFoot136=100.,minOld136=100.,minBranch136=100.;
    const auto& edges136=Bands136::EdgesM;
    ER::Receipt seal136;
    for (const auto& q:rows136)
    {
        const auto& t=q.Plant;
        const auto& shape136=*Sprays136::Form(t.Form);
        const auto& src136=*Bands136::Find(t.Form);
        const double r136=q.Crown+Plan::Gap;
        assert(t.Id>last136 && !unique.contains(t.Id) && t.Id>initial134.back().Plant.Id);
        last136=t.Id;
        ++kinds136[t.Form];++groups136[q.Parent];
        off136+=std::hypot(t.X,t.Y)>100.;
        assert(t.Scale>=shape136.MinScale && t.Scale<=shape136.MaxScale &&
               q.Root==shape136.RootM*t.Scale && q.Crown==shape136.RadiusM*t.Scale &&
               clear134(q,r136)==Plan::Right::Open);
        for (unsigned n=0;n<4;++n) cost136[n]+=shape136.Triangles[n];
        const auto near136=p.Nearby(t.X,t.Y).value();
        assert(near136.RootRoom>r136 && near136.Adults>=2);
        // Separate rim samples supplement the planner's exact triangle test.
        for (int j=0;j<16;++j)
        {
            const double angle136=j*std::numbers::pi/8.;
            const auto rim136=w.At(t.X+q.Crown*std::cos(angle136),t.Y+q.Crown*std::sin(angle136)).value();
            minBranch136=std::min(minBranch136,t.Z+shape136.BranchM*t.Scale-rim136.ElevationM);
            assert(std::abs(t.Z-w.At(t.X+q.Root*std::cos(angle136),
                   t.Y+q.Root*std::sin(angle136)).value().ElevationM)<=shape136.ReliefM*t.Scale+1.e-9);
        }
        if (near136.Room<=r136)
        {
            ++under136;
            for (const auto& parent136:deck.Rows())
            {
                const auto& u=parent136.Tree;
                if (std::abs(u.X-t.X)>7. || std::abs(u.Y-t.Y)>7.) continue;
                const double dist136=std::hypot(t.X-u.X,t.Y-u.Y);
                if (dist136>r136+Art::Find(u.Form)->CrownM*u.Scale) continue;
                const auto* shape=Verdant::Arbor::CrownBands::Find(u.Form,u.Id,parent136.Growth.Exposure,
                                                                    parent136.Growth.Maturity,parent136.Slope);
                assert(shape);
                for (auto slab:shape->Bands) for (std::size_t v=0;v<src136.FullM.size();++v)
                    assert(t.Z+edges136[v]*t.Scale>u.Z+slab.HighM*u.Scale+.02 ||
                           t.Z+edges136[v+1]*t.Scale<u.Z+slab.LowM*u.Scale-.02 ||
                           dist136>src136.FullM[v]*t.Scale+slab.RadiusM*u.Scale+Plan::Gap);
            }
        }
        for (int j=bin(t.Y)-1;j<=bin(t.Y)+1;++j)
        for (int i=bin(t.X)-1;i<=bin(t.X)+1;++i)
        {
            if (auto it=existing136.find({i,j});it!=existing136.end()) for (auto d:it->second)
                minOld136=std::min(minOld136,std::hypot(t.X-d.X,t.Y-d.Y)-d.R-r136);
            auto ot=occupied136.find({i,j});
            if (ot==occupied136.end()) continue;
            for (const auto& other136:ot->second)
            {
                const auto& u=other136.Plant;
                const double dist136=std::hypot(t.X-u.X,t.Y-u.Y);
                if (q.Parent!=other136.Parent) {assert(dist136>r136+other136.Crown+Plan::Gap);continue;}
                minFoot136=std::min(minFoot136,dist136-std::max(q.Root+other136.Crown,q.Crown+other136.Root));
                const auto& alt136=*Bands136::Find(u.Form);
                bool contact136=false;
                for (std::size_t v=0;v<src136.FullM.size();++v)
                for (std::size_t z=0;z<alt136.FullM.size();++z)
                {
                    if (t.Z+edges136[v]*t.Scale>u.Z+edges136[z+1]*u.Scale+.02 ||
                        u.Z+edges136[z]*u.Scale>t.Z+edges136[v+1]*t.Scale+.02) continue;
                    minWood136=std::min({minWood136,dist136-src136.FullM[v]*t.Scale-alt136.HardM[z]*u.Scale,
                                          dist136-src136.HardM[v]*t.Scale-alt136.FullM[z]*u.Scale});
                    contact136|=dist136<src136.FullM[v]*t.Scale+alt136.FullM[z]*u.Scale;
                }
                touched136+=contact136;
            }
        }
        occupied136[{bin(t.X),bin(t.Y)}].push_back(q);
        seal136.Word(t.Id);seal136.Word(t.Form);seal136.Word(q.Parent);
        seal136.Disc(t.X,t.Y,r136);seal136.Scalar(t.Z);seal136.Scalar(t.Scale);seal136.Scalar(t.Yaw);
        out136<<t.Id<<','<<q.Parent<<','<<t.Form<<','<<t.X<<','<<t.Y<<','<<t.Z<<','<<t.Yaw<<','
              <<t.Scale<<','<<q.Root<<','<<q.Crown<<','<<shape136.HeightM*t.Scale<<'\n';
    }
    out136.close();
    for (auto& group136:groups136) assert(group136.second>=3 && group136.second<=6);
    assert(out136 && minOld136>0. && minWood136>.005 && minFoot136>Plan::Gap && minBranch136>.0179);
    assert(soft136 || !touched136);
    std::printf("sweep136 %s soft=%d mix=%u/%u/%u/%u pairs=%u under=%u off=%u wood=%.6f root=%.6f "
                "prior=%.6f branch=%.6f hash=%016llx tris=%llu/%llu/%llu/%llu\n",name.c_str(),int(soft136),
                kinds136[113],kinds136[114],kinds136[314],kinds136[315],touched136,under136,off136,
                minWood136,minFoot136,minOld136,minBranch136,seal136.Value,
                cost136[0],cost136[1],cost136[2],cost136[3]);
};
screen136(locked136,false);
screen136(bonus136,true);
std::vector<Plan::Row> reserved(initial134.begin(),initial134.end());
reserved.insert(reserved.end(),bonus136.begin(),bonus136.end());
