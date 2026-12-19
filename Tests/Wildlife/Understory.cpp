// Pass the directory of the three Biosphere *Slope.csv accepted-parent
// exports. This tests numerical terrain and tree envelopes. Native sweeps,
// carved water, prior landing seats, rendering and motion need a game walk.
#include "Wildlife/WildUnderstory.h"
#include "Wildlife/WildCove.h"
#include "Wildlife/WildAwareness.h"
#include "Wildlife/WildHerd.h"
#include "Wildlife/WildBark.h"
#include "Wildlife/WildWarren.h"
#include <iomanip>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace Wilds;
namespace Grove=Wilds::Understory;
namespace Land=Verdant::CoveSelection;
using Stem=Grove::Woods::Stem;
using World=Grove::Woods::World;
using Stand=Grove::Woods::Canopy;

static void Require(bool ok,const char* why)
{
    if (!ok) throw std::runtime_error(why);
}


namespace Shelter=Wilds::Warren;
using Opening=Shelter::Mouth;
using Stage=Shelter::Step;
using Point=Shelter::XY;

static void Retreat(const Opening& p)
{
    const Point out{p.OutX,p.OutY};
    Point at=out.Scale(Shelter::Reach);
    const std::array<Point,1> runner{out.Scale(3.)};
    const std::array<Point,2> both{runner[0],out.Scale(-1.7)};
    const std::array<Point,0> empty{};
    auto stage=Stage::Free;
    Require(Shelter::Route(stage,at,out,false,runner,0.,0.).Action==Stage::Free,"no sight or sound");
    for (int leg=0;leg<2;++leg)
    {
        Require(Shelter::Route(stage,at,out,true,both,0.,0.).Action==Stage::Free,"person in escape lane");
        const auto route=Shelter::Route(stage,at,out,true,runner,0.,0.);
        Require(route.Action==(leg==0?Stage::Approach:Stage::Enter),"entry order");
        Require(route.Delta.Size2()<=1.65*1.65+.0001 && Hare::Away(runner,route.Delta),"bad approach");
        at=Herd::Add(at,route.Delta);
        stage=route.Action;
    }
    Require(std::abs(at.Dot(out)+Shelter::Pocket)<1.e-7,"missed chamber");
    const auto quiet=Shelter::Rest(p.Key,7);
    Require(quiet>=3.5 && quiet<=6.5,"quiet period");
    Require(Shelter::Route(stage,at,out,false,runner,30.,quiet).Action==Stage::Wait,"occupied exit");
    Require(Shelter::Route(Stage::Wait,at,out,false,empty,quiet-.1,quiet).Action==Stage::Wait,"early exit");
    const auto back=Shelter::Route(Stage::Wait,at,out,false,empty,quiet+.1,quiet);
    Require(back.Action==Stage::Leave && std::abs(Herd::Add(at,back.Delta).Dot(out)-.55)<1.e-7,"exit");
    const auto midway=Herd::Add(at,back.Delta.Scale(.5));
    Shelter::Resident revoked{p,Stage::Leave,quiet,30.};
    Shelter::Revoke(revoked);
    Require(revoked.Home.Id==p.Id && revoked.Phase==Stage::Free &&
        revoked.RetryAt==0. && revoked.QuietUntil==0. &&
        Shelter::Route(revoked.Phase,midway,out,false,empty,31.,0.).Action==Stage::Free &&
        Shelter::Route(revoked.Phase,out.Scale(3.),out,true,runner,32.,0.).Action==Stage::Approach,"revoked exit");
    const auto interrupted=Shelter::Route(Stage::Leave,midway,out,true,runner,30.,quiet);
    Require(interrupted.Action==Stage::Enter && Hare::Away(runner,interrupted.Delta) &&
        Herd::Delta(at,Herd::Add(midway,interrupted.Delta)).Size2()<1.e-8,"exit interrupted");
    Require(Shelter::Route(Stage::Leave,midway,out,true,both,30.,quiet).Action==Stage::Retry,"exit flanked");
    Require(Shelter::Route(Stage::Retry,midway,out,true,runner,31.,quiet).Action==Stage::Enter,"retry");
    const double duck=Shelter::Duck(.35,.43,1.,true,true);
    Require(duck>0. && duck<1. && Shelter::Duck(0.,.12,duck,true,false)==duck &&
        Shelter::Duck(.12,.12,duck,true,false)==1.,"interrupted crouch");
    Require(Shelter::Route(Stage::Free,out.Scale(7.),out,true,runner,0.,0.).Action==Stage::Free,"far chase");
    const auto beside=Herd::Add(out.Scale(2.),Point{-out.Y*2.,out.X*2.});
    Require(Shelter::Route(Stage::Free,beside,out,true,runner,0.,0.).Action==Stage::Free,"unsafe side approach");
}

static std::vector<Stem> ReadTrees(const std::string& file,int expected)
{
    std::ifstream input(file);
    std::string row;
    std::getline(input,row);
    Require(row.starts_with("Id,Form,X,Y,Z,Scale,Yaw,"),"missing or wrong export");
    std::vector<Stem> trees;
    while (std::getline(input,row))
    {
        std::replace(row.begin(),row.end(),',',' ');
        std::istringstream line(row);
        Stem tree;
        Require(bool(line>>tree.Id>>tree.Form>>tree.X>>tree.Y>>tree.Z>>tree.Scale>>tree.Yaw),"bad row");
        trees.push_back(tree);
    }
    Require(int(trees.size())==expected,"partial export");
    return trees;
}

struct Animal
{
    Species Kind;
    std::uint32_t Key;
    double X,Y,Heading,Angle,Height;
    bool operator==(const Animal&) const=default;
};

static double Square(double v) {return v*v;}
struct Route
{
    const World& Terrain;
    const std::vector<Stem>& Trees;
    std::vector<Animal> Sites{};
    bool Clear(double x,double y,double radius) const
    {
        const auto soil=Terrain.At(x,y);
        if (!soil || soil->ElevationM<3.2 || std::tan(soil->SlopeRad)>.26) return false;
        for (const auto& t:Trees)
            if (Square(x-t.X)+Square(y-t.Y)<Square(radius)) return false;
        return true;
    }
    bool Try(const Grove::Range& range,const Grove::Choice& p)
    {
        const auto kind=range.Kind;
        for (const auto& other:Sites)
        {
            Require(p.Key!=other.Key,"repeated key");
            if (!Grove::Spaced(kind,range.SpacingM,other.Kind,Square(p.X-other.X)+Square(p.Y-other.Y))) return false;
        }
        const auto soil=Terrain.At(p.X,p.Y);
        if (!soil || soil->ElevationM<3.2) return false;
        double shade=0.;
        bool neighbor=false;
        for (const auto& t:Trees)
        {
            const auto* profile=Grove::Woods::TreeArt::Find(t.Form);
            if (profile->Intent!=Grove::Woods::TreeArt::Collision::ExistingProxy) continue;
            const double d2=Square(p.X-t.X)+Square(p.Y-t.Y);
            shade+=Cove::Shade(std::sqrt(d2));
            if (kind==Squirrel && t.Id!=p.Tree.Id)
            {
                if (d2<1.5*1.5) return false;
                if (d2<=7.6*7.6) neighbor=true;
            }
        }
        const auto c=Cove::Read(Terrain,p.X,p.Y,{soil->ElevationM,std::tan(soil->SlopeRad),
            std::min(1.,shade),2.35,true});
        if (!c || !Grove::Fits(kind,*c)) return false;
        const auto axis=Herd::Direction(p.Heading);
        Bark::Hold grip{};
        if (kind==Squirrel)
        {
            if (!neighbor) return false;
            const double front=p.Heading-p.Tree.Yaw*Herd::Circle/360.;
            const auto hold=Grove::FirstGrip(p.Key,front,true);
            if (!hold) return false;
            grip=*hold;
        }
        if (kind==Rabbit)
            for (int i=0;i<=15;++i)
            {
                const auto step=axis.Scale(i*Grove::RefugeM/15.);
                if (!Clear(p.X+step.X,p.Y+step.Y,.45)) return false;
            }
        if (kind==Deer)
            for (const auto& foot:Herd::AtGlade({p.X,p.Y},p.Heading))
                for (int k=-1;k<=3;++k)
                    if (!Clear(foot.X+.6*k*axis.X,foot.Y+.6*k*axis.Y,.75)) return false;
        Sites.push_back({kind,p.Key,p.X,p.Y,p.Heading,grip.Angle,grip.Height});
        return true;
    }
};


// Thirty-two feeding decisions after emerging. Compare identical
// headings and terrain under the ordinary and admitted-cover policies.
// Sampling does not replace collision, water or an actual game walk.
struct Bouts
{
    int Moves=0,Exposed=0,Door=0,Reachable=0;
};
static Bouts BrowseRun(const Route& route,const Opening& m,bool admitted)
{
    const Point out{m.OutX,m.OutY},origin{m.X,m.Y};
    const auto relative=[&](double along){return Herd::Add(origin,out.Scale(along));};
    const auto feed=relative(Shelter::Reach),base=relative(Shelter::Threshold);
    auto at=base,prev=relative(-Shelter::Pocket);
    Bouts stats;
    for (unsigned attempt=1;attempt<=32;++attempt)
    {
        const auto key=Scramble(m.Key^Scramble(attempt));
        const auto options=Shelter::Graze(key,Herd::Delta(at,origin),out);
        Require(options.Count>=0 && options.Count<=8,"feeding budget");
        auto end=at;
        double best=-1.;
        int clear=0;
        for (int i=0;i<(admitted?options.Count:8) && clear<2;++i)
        {
            const auto step=admitted?options.Hops[i]:Shelter::Bite(key,i);
            const auto to=Herd::Add(at,step);
            if (!Hare::FreshPatch(to,base,feed,prev)) continue;
            bool dry=true;
            for (int j=1;j<=8;++j)
            {
                const auto p=Herd::Add(at,step.Scale(j/8.));
                if (!route.Clear(p.X,p.Y,.45)) {dry=false;break;}
            }
            if (!dry) continue;
            const auto site=route.Terrain.At(to.X,to.Y);
            double shade=0.;
            for (const auto& t:route.Trees)
                shade+=Cove::Shade(std::hypot(t.X-to.X,t.Y-to.Y));
            const auto habitat=Cove::Read(route.Terrain,to.X,to.Y,
                {site->ElevationM,std::tan(site->SlopeRad),std::min(shade,1.),2.35,true});
            if (!habitat) continue;
            const double score=Fitness(Rabbit,*habitat);
            ++clear;
            if (score>best) {best=score;end=to;}
        }
        if (!clear) continue;
        Require(Herd::Delta(end,at).Size2()>.5 && Herd::Delta(end,prev).Size2()>.36,
            "stationary or reversing");
        prev=at;
        at=end;
        ++stats.Moves;
        const auto here=Herd::Delta(at,origin);
        for (int j=1;j<=20;++j)
        {
            const auto test=Herd::Delta(Herd::Add(prev,Herd::Delta(at,prev).Scale(j/20.)),origin);
            if (test.Dot(out)<Shelter::Threshold-.001 && test.Dot(out)>-.82 &&
                std::abs(test.X*out.Y-test.Y*out.X)<.75) {++stats.Door;break;}
        }
        const std::array<Point,1> foot{out.Scale(2.)};
        const auto plan=Shelter::Route(Stage::Free,here,out,true,foot,0.,0.);
        if (plan.Action==Stage::Free) ++stats.Exposed;
        else ++stats.Reachable;
    }
    return stats;
}

static void Walk(const Route& route)
{
    int outer[Count]{},mobile=0,bolts=0,climbs=0;
    for (const auto& a:route.Sites)
    {
        const auto at=Herd::Vector{a.X,a.Y},axis=Herd::Direction(a.Heading);
        if (at.Size2()>245.*245.) ++outer[a.Kind];
        Require(Notice(a.Kind,{1.,0.,4.,0.},false)!=Cue::None &&
                Notice(a.Kind,{1.,0.,0.,30.},true)!=Cue::None &&
                Notice(a.Kind,{1.,12.,4.,0.},false)==Cue::None,"approach, pause or vertical limit");
        if (a.Kind==Squirrel)
        {
            const Bark::Hold here{a.Angle,a.Height};
            for (const double shift:{0.,-.78,.78})
            {
                const auto flee=Bark::Choose(a.Key,1,here,here,true,false,a.Angle+.5*Herd::Circle+shift);
                Require(flee.Distance>=12. && Bark::ClearPath(here,flee.To),"no climbing route");
            }
            ++climbs;
        }
        else if (a.Kind==Rabbit)
        {
            const std::array<Hare::XY,1> people{axis.Scale(-2.)};
            const auto escape=Hare::Escape(people,axis,[&](Hare::XY step)
            {
                for (int k=1;k<=9;++k)
                    if (!route.Clear(at.X+step.X*k/9.,at.Y+step.Y*k/9.,.45)) return false;
                return true;
            },Hare::Jink(Unit(a.Key),Unit(a.Key+1)));
            Require(escape.Clear && Hare::Away(people,escape.Direction),"no dry escape to cover");
            ++bolts;
        }
        else
        {
            const auto family=Herd::AtGlade(at,a.Heading);
            const std::array<Herd::Vector,1> people{Herd::Delta(at,axis.Scale(8.))};
            for (unsigned decision=1;decision<=4;++decision)
            {
                int probes[Herd::Size]{};
                const auto flee=Herd::Choose(a.Key,decision,family,at,at,people,true,
                    [&](int i,Herd::Vector end)
                    {
                        Require(++probes[i]<=4,"too many individual corridor checks");
                        const auto step=Herd::Delta(end,family[i]);
                        for (int k=1;k<=16;++k)
                            if (!route.Clear(family[i].X+step.X*k/16.,family[i].Y+step.Y*k/16.,.65))
                                return false;
                        return true;
                    },decision>1);
                if (!flee.Seconds) continue;
                for (int i=0;i<Herd::Size;++i)
                    Require(Herd::Delta(people[0],family[i]).Dot(Herd::Delta(flee.To[i],family[i]))<=1.e-7,
                        "flight toward visitor");
                ++mobile;
                break;
            }
        }
    }
    Require(outer[Deer] && outer[Rabbit]>=3 && outer[Squirrel]>=8,"empty outer woods");
    Require(mobile+bolts+climbs==int(route.Sites.size()),"blocked family escape");
    std::cout<<"proxy flight families="<<mobile<<" rabbits="<<bolts<<" climbs="<<climbs<<std::endl;
}


// The player walks up again from the exposed side after the first move.
static std::array<int,Count> Pursuit(const Route& route,bool dense,int waves)
{
    std::array<int,Count> withheld{},retry{},responded{},outer{};
    for (const auto& a:route.Sites)
    for (int side=0;side<8;++side)
    {
        const auto at=Herd::Vector{a.X,a.Y};
        auto axis=Herd::Direction(a.Heading+Herd::Circle*side/8.);
        if (a.Kind==Squirrel)
        {
            Bark::Hold here{a.Angle,a.Height},last=here;
            const auto first=Bark::Choose(a.Key,1,here,last,true,false,here.Angle+.5*Herd::Circle);
            here=first.To;
            const auto away=here.Angle+.5*Herd::Circle+(side-3.5)*.22;
            Require(first.Distance>0.,"lost opening grip");
            int wave=1,attempt=1;
            for (;wave<waves;++wave)
            {
                const double out=wave==1?away:here.Angle+.5*Herd::Circle-(side-3.5)*.22;
                int k=0;
                for (;k<4;++k)
                {
                    const auto flee=Bark::Choose(a.Key,++attempt,here,last,true,false,out,dense);
                    if (flee.Distance<=0.) continue;
                    Require(Bark::ClearPath(here,flee.To) && flee.Distance>=11. &&
                        flee.To.Height>=here.Height-4. && Bark::Length(flee.To,last)>=8.,"unsafe grip");
                    last=here;
                    here=flee.To;
                    break;
                }
                if (k==4) break;
            }
            if (wave==waves && at.Size2()>255.*255.) ++outer[a.Kind];
            ++(wave<waves?withheld:attempt>waves?retry:responded)[a.Kind];
            continue;
        }
        if (a.Kind==Rabbit)
        {
            auto from=at;
            bool success=true;
            auto forward=Herd::Direction(a.Heading);
            for (int wave=0;wave<waves;++wave)
            {
                const std::array<Hare::XY,1> people{axis.Scale(-1.7)};
                const auto key=a.Key^Scramble(1+wave*2);
                const auto escape=Hare::Escape(people,forward,[&](Hare::XY step)
                {
                    for (int k=1;k<=9;++k)
                        if (!route.Clear(from.X+step.X*k/9.,from.Y+step.Y*k/9.,.45)) return false;
                    return true;
                },Hare::Jink(Unit(key),Unit(key+1)));
                if (!escape.Clear) { success=false;break; }
                Require(Hare::Away(people,escape.Direction),"approached person");
                forward=escape.Direction;
                from=Herd::Add(from,forward.Scale(escape.Metres));
                axis=forward;
            }
            if (success && at.Size2()>255.*255.) ++outer[a.Kind];
            ++(success?responded:withheld)[a.Kind];
            continue;
        }
        auto family=Herd::AtGlade(at,a.Heading);
        auto previous=at;
        std::vector<Stem> near;
        for (const auto& tree:route.Trees)
            if (Square(tree.X-a.X)+Square(tree.Y-a.Y)<36.*36.) near.push_back(tree);
        Route local{route.Terrain,near};
        int attempts=0,wave=0;
        for (;wave<waves;++wave)
        {
            auto center=Herd::Center(family);
            const std::array<Herd::Vector,1> people{Herd::Delta(center,axis.Scale(8.))};
            int k=0;
            for (;k<4;++k)
            {
                int probes[Herd::Size]{};
                const auto pick=Herd::Choose(a.Key,++attempts,family,center,previous,people,true,
                    [&](int i,Herd::Vector end)
                    {
                        Require(++probes[i]<=4,"too many individual corridor checks");
                        const auto step=Herd::Delta(end,family[i]);
                        for (int j=1;j<=16;++j)
                            if (!local.Clear(family[i].X+step.X*j/16.,family[i].Y+step.Y*j/16.,.65))
                                return false;
                        return true;
                    },k!=0,dense);
                Require(pick.Probes<=4,"exceeded terrain budget");
                if (!pick.Seconds) continue;
                if (dense && k) Require(pick.Seconds>=.44,"bound shorter than turn");
                for (int i=0;i<Herd::Size;++i)
                    Require(Herd::Delta(people[0],family[i]).Dot(Herd::Delta(pick.To[i],family[i]))<=1.e-7,
                        "retry toward visitor");
                previous=center;
                family=pick.To;
                axis=Herd::Delta(Herd::Center(family),center).Unit();
                break;
            }
            if (k==4) break;
        }
        if (wave==waves && at.Size2()>255.*255.) ++outer[a.Kind];
        ++(wave<waves?withheld:attempts>waves?retry:responded)[a.Kind];
    }
    std::cout<<(dense?"dense":"control");
    for (Species k:{Deer,Rabbit,Squirrel})
        std::cout<<" "<<Catalogue[k].Name<<" "<<responded[k]<<"/"<<retry[k]<<"/"<<withheld[k];
    std::cout<<std::endl;
    if (dense) Require(outer[Deer] && outer[Squirrel] && outer[Rabbit],"no outer pursuit");
    return withheld;
}

static void Run(const std::string& dir,const std::string& name,const Land::FEntry& entry,int expected,int version)
{
    auto trees=ReadTrees(dir+"/"+name+(version==1 ? "Slope.csv" : "Mixed.csv"),expected);
    const auto world=Land::ForestFor({entry.Seed,512.,84.},entry.Digest);
    Require(Cove::Reference(&world,1) && world.Digest==entry.Digest,"wrong terrain");
    std::vector<Animal> first;
    std::vector<std::uint64_t> original;
    for (int pass=0;pass<2;++pass)
    {
        Stand canopy;
        for (const auto& t:trees) Require(canopy.Add(t),"unacceptable parent");
        Require(canopy.Freeze(world),"wrong accepted stand");
        const auto no=[](auto,auto){Require(false,"unexpected proposal");return false;};
        for (int v:{0,3}) Grove::Visit(v,8,world,canopy,no);
        Grove::Visit(version,7,world,canopy,no);
        Grove::Visit(version,8,world,Stand{},no);
        Route route{world,trees};
        Bouts feeding[2];
        std::vector<std::uint64_t> ids;
        const auto n=Grove::Visit(version,8,world,canopy,[&](auto r,auto c)
        {
            if (!route.Try(r,c)) return false;
            if (r.Kind!=Rabbit) return true;
            const auto out=Herd::Direction(c.Heading).Scale(-1.);
            const double x=c.X-out.X*Shelter::Reach,y=c.Y-out.Y*Shelter::Reach;
            const auto site=world.At(x,y);
            Require(bool(site),"missing lip");
            const auto m=Shelter::Offer(version,world.Digest,c.Tree.Id,c.Key,x,y,site->ElevationM,out.X,out.Y);
            if (version!=2) {Require(!m.Id,"legacy allocation");return true;}
            Require(m.Id && std::find(ids.begin(),ids.end(),m.Id)==ids.end(),"duplicate habitat");
            Require(Shelter::Offer(1,world.Digest,c.Tree.Id,c.Key,x,y,m.Z,out.X,out.Y).Id==0,"v1");
            Require(Shelter::Offer(2,world.Digest,c.Tree.Id,c.Key,x,y,m.Z,0.,0.).Id==0,"bad axis");
            ids.push_back(m.Id);
            Retreat(m);
            if (!pass)
            {
                std::vector<Stem> local;
                for (const auto& t:trees)
                {
                    const auto* profile=Grove::Woods::TreeArt::Find(t.Form);
                    if (profile->Intent==Grove::Woods::TreeArt::Collision::ExistingProxy &&
                        std::hypot(t.X-x,t.Y-y)<16.) local.push_back(t);
                }
                for (int mode=0;mode<2;++mode)
                {
                    const auto stats=BrowseRun({world,local},m,mode==1);
                    auto& total=feeding[mode];
                    total.Moves+=stats.Moves;
                    total.Exposed+=stats.Exposed;
                    total.Door+=stats.Door;
                    total.Reachable+=stats.Reachable;
                }
            }
            if (!pass)
                std::cout<<std::setprecision(16)<<"MOUTH,"<<name<<","<<m.Id<<","<<m.TreeId<<","<<m.Key
                    <<","<<x<<","<<y<<","<<m.Z<<","<<out.X<<","<<out.Y<<std::endl;
            return true;
        });
        if (version==2 && !pass)
        {
            for (const auto& b:feeding)
                std::cout<<name<<" grazing moves="<<b.Moves<<" crossing="<<b.Door
                    <<" accessible="<<b.Reachable<<" outside="<<b.Exposed<<std::endl;
            Require(feeding[1].Moves>=feeding[0].Moves*.95 && !feeding[1].Door && feeding[0].Door &&
                feeding[1].Reachable>feeding[0].Reachable,"grazing regression");
        }
        if (version==2) Require(ids.size()>=8,"insufficient lanes");
        if (pass) Require(ids==original,"different warrens on reload");
        else original=ids;
        Require(n.Probes<=Grove::ProbeLimit,"probe cap");
        Require(route.Sites.size()>=40 && n.Families[0] && n.Families[2] &&
            n.Refuges[0]>=2 && n.Refuges[1]>=2 && n.Refuges[2]>=4 &&
            n.Climbers[0]>=5 && n.Climbers[1]>=6 && n.Climbers[2]>=8,"too few encounters");
        const auto bounds=Grove::Balance(entry.Digest);
        for (int i=0;i<3;++i)
            Require(n.Families[i]<=bounds[0].Limit[i] && n.Refuges[i]<=bounds[1].Limit[i] &&
                n.Climbers[i]<=bounds[2].Limit[i],"over capacity");
        if (pass) Require(first==route.Sites,"order-dependent census");
        else
        {
            std::cout<<name<<" parents="<<expected<<" probes="<<n.Probes<<" groups="<<route.Sites.size();
            for (const auto band:{n.Families,n.Refuges,n.Climbers})
                std::cout<<" ["<<band[0]<<","<<band[1]<<","<<band[2]<<"]";
            std::cout<<std::endl;
            for (Species k:{Deer,Rabbit,Squirrel})
                for (const auto& a:route.Sites)
                    if (a.Kind==k && Square(a.X)+Square(a.Y)>255.*255.)
                    {
                        std::cout<<Catalogue[k].Name<<" "<<a.X<<" "<<a.Y<<std::endl;
                        break;
                    }
            Walk(route);
            // Successful on first try / after retries / held for lack of a clear route.
            for (int waves:{2,3})
            {
                const auto control=Pursuit(route,false,waves),dense=Pursuit(route,true,waves);
                Require(dense[Deer]<control[Deer] && dense[Squirrel]<control[Squirrel] &&
                    dense[Rabbit]==control[Rabbit],"no improved repeated escape");
            }
            const auto blocked=Grove::Visit(version,8,world,canopy,[](auto,auto){return false;});
            Require(blocked.Probes<=Grove::ProbeLimit && blocked.Families==Grove::Bands{} &&
                blocked.Climbers==Grove::Bands{} && blocked.Refuges==Grove::Bands{},"unsafe fallback");
            first=route.Sites;
            std::reverse(trees.begin(),trees.end());
        }
    }
}

int main(int argc,char** argv)
{
    try
    {
        Require(argc==2 || (argc==3 && std::string(argv[2])=="mixed"),"supply Biosphere Belt CSV directory [mixed]");
        const int version=argc==3 ? 2 : 1;
        Run(argv[1],"Wildwood",Land::Wildwood,8922,version);
        Run(argv[1],"Corrie",Land::Corrie,6423,version);
        Run(argv[1],"Ridge",Land::Ridge,8094,version);
    }
    catch (const std::exception& error) {std::cerr<<error.what()<<std::endl;return 1;}
}
