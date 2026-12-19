// Single-threaded offline check. Run in a scratch folder to emit CSVs.
// MSVC /std:c++20 /Ox /W4 /WX /EHsc /DBIOSPHERE_RIDGE /fp:precise
#include <fstream>
#include <iomanip>
#include <string>
#include <memory>
#include "WoodlandFixture.h"
#include "Verdant/Journey.h"
#include "Verdant/Biosphere/Belt.h"
#include "Verdant/Arbor/Leader.h"
#include "Verdant/Arbor/Folia.h"
#include "Verdant/Arbor/SpruceFlush.h"

namespace
{
using Plan=W::Belt;
using Row=Plan::Row;
namespace Route=Verdant::CoveSelection;
using Grant=std::span<const Row>;

bool Same(const W::Stem& a,const W::Stem& b)
{
    return a.Id==b.Id && a.Form==b.Form && a.X==b.X && a.Y==b.Y &&
           a.Z==b.Z && a.Scale==b.Scale && a.Yaw==b.Yaw;
}

// Four-neighbour connected stand area on the 4 m land lattice. Count
// actual physical trees, not decorative whips. Crown is a padded envelope.
struct Area
{
    struct Pixel {unsigned Trees=0;bool Covered=false,Stand=false;};
    std::vector<Pixel> Map=std::vector<Pixel>(V::Count);
    void Tree(const W::Stem& p,double crown)
    {
        const int u=int(std::floor(p.X*.25))+128,v=int(std::floor(p.Y*.25))+128;
        for (int j=v-2;j<=v+2;++j)
        for (int i=u-2;i<=u+2;++i)
        {
            const int k=V::Index(i,j);
            const double d=std::hypot(V::X(k)-p.X,V::Y(k)-p.Y);
            if (d<=8.) ++Map[k].Trees;
            if (d<=crown) Map[k].Covered=true;
        }
    }
    void Print(const W::World& w)
    {
        int dry=0,crown=0,wood=0,close=0,largest=0,approach=0,onWalk=0;
        for (int k=0;k<V::Count;++k)
        {
            if (w.HeightCm(k)<=0.) continue;
            ++dry;
            crown+=Map[k].Covered;
            close+=Map[k].Trees!=0;
            Map[k].Stand=Map[k].Trees>=4;
            wood+=Map[k].Stand;
            if (V::X(k)>=0 && V::X(k)<68 && std::abs(V::Y(k))<=24)
            {
                ++approach;
                onWalk+=Map[k].Stand;
            }
        }
        std::vector<int> todo;
        for (int k=0;k<V::Count;++k)
        {
            if (!Map[k].Stand) continue;
            todo.assign(1,k);
            Map[k].Stand=false;
            for (std::size_t i=0;i<todo.size();++i)
            for (int delta:{-1,1,-V::Width,V::Width})
            {
                const int n=todo[i]+delta;
                if (Map[n].Stand) {Map[n].Stand=false;todo.push_back(n);}
            }
            largest=std::max(largest,int(todo.size()));
        }
        std::printf(" dry=%d crown=%d near=%d stand=%d connected=%d approach=%d/%d\n",
                    dry,crown,close,wood,largest,onWalk,approach);
    }
};

struct Axis { double X,Y,R; };
Axis Body(const W::Stem& p)
{
    const double t=p.Yaw*std::numbers::pi/180.;
    return {p.X+p.Scale*(.04*std::cos(t)+.02*std::sin(t)),
            p.Y+p.Scale*(.04*std::sin(t)-.02*std::cos(t)),p.Scale*.16};
}

void Export(const std::string& name,const W::World& w,const WoodlandFixture& s,Grant grant,Grant control)
{
    std::ofstream csv(name+".csv");
    csv<<"Id,Form,X,Y,Z,Scale,Yaw,Original,Slope,HeightGrade,Exposure,Maturity,Crown,Root,Body,Moisture,ChannelM,Soil\n"
       <<std::setprecision(17);
    Area area;
    W::Canopy canopy;
    std::map<unsigned,unsigned> bins;
    std::map<WoodlandFixture::Cell,std::vector<const Row*>> neighbors;
    unsigned bodies=0,old=0,clumps=0,young=0,mature=0,added=0;
    std::array<unsigned long long,4> tris{};
    std::uint64_t identity=14695981039346656037ull,last=0;
    double gap=100.,route=100.;
    std::size_t prior=0;
    for (const auto& r:grant)
    {
        const auto& p=r.Tree;
        assert(p.Id>last && canopy.Add(p));
        last=p.Id;
        if (r.Original) {assert(old<s.Parents.size() && Same(s.Parents[old],p) && !r.Slope);++old;}
        if (!r.Slope && !control.empty())
        {
            assert(prior<control.size() && Same(control[prior].Tree,p));
            ++prior;
        }
        const auto& a=*Art::Find(p.Form);
        const bool solid=a.Intent==Art::Collision::ExistingProxy;
        const double foot=a.RootM*p.Scale,crown=a.CrownM*p.Scale;
        assert(s.Clear(p.X,p.Y,foot) && p.Scale>=a.MinScale && p.Scale<=a.MaxScale);
        assert(!r.Slope || p.Form==101);
        const auto it=w.At(p.X,p.Y).value();
        assert(it.ElevationM==p.Z && it.ChannelM>=13. && it.CoastM>=5.);
        if (!r.Original)
        {
            assert(std::hypot(p.X,p.Y)>=6.71+foot);
            assert(p.X<=-foot || p.X>=68.+foot || std::abs(p.Y)>=3.55+foot);
            assert(p.X<=43.-foot || p.X>=61.+foot || p.Y<=-foot || p.Y>=7.+foot);
            for (int t=0;t<16;++t)
            {
                const double theta=t*std::numbers::pi/8.;
                const auto z=w.At(p.X+foot*std::cos(theta),p.Y+foot*std::sin(theta)).value().ElevationM;
                assert(std::abs(z-p.Z)<=(r.Slope ? .598 : a.ReliefM)*p.Scale+1.e-8);
            }
            ++added;
        }
        const auto center=Body(p);
        if (solid)
        {
            area.Tree(p,crown);
            ++bodies;
            route=std::min(route,std::hypot(center.X-std::clamp(center.X,0.,68.),center.Y)-center.R-.44);
        }
        const auto [u,v]=WoodlandFixture::KeyAt(p.X,p.Y);
        for (int j=v-1;j<=v+1;++j)
        for (int i=u-1;i<=u+1;++i)
        {
            auto found=neighbors.find({i,j});
            if (found==neighbors.end()) continue;
            for (const auto* other:found->second)
            {
                if (r.Original && other->Original) continue;
                const auto& q=other->Tree;
                const auto& b=*Art::Find(q.Form);
                const double d=std::hypot(q.X-p.X,q.Y-p.Y);
                assert(d>=foot+q.Scale*b.RootM+.14);
                if (!solid || b.Intent!=Art::Collision::ExistingProxy) continue;
                const auto peer=Body(q);
                gap=std::min(gap,std::hypot(peer.X-center.X,peer.Y-center.Y)-peer.R-center.R);
                assert(gap>=1.80);
            }
        }
        neighbors[{u,v}].push_back(&r);
        ++bins[p.Form];
        clumps+=a.Class==Art::Age::Sapling;
        young+=a.Class==Art::Age::Young;
        mature+=a.Class==Art::Age::Mature;
        const auto* variant=Art::CrownFor(p.Form,p.Id);
        const auto slot=variant ? variant->Slot : 0u;
        const auto key=p.Form*4+slot;
        identity=((identity^p.Id)*1099511628211ull^key)*1099511628211ull;
        const unsigned* cost=Art::MeshFor(p.Form)->Triangles;
        if (const auto* leaf=Art::FoliaFor(p.Form,slot)) cost=leaf->Triangles;
        if (const auto* spruce=Art::LeaderFor(p.Form)) cost=spruce->Triangles;
        if (p.Form==101 && !r.Slope)
        {
            const auto* shape=Art::SpireFor(p.Form,p.Id,r.Growth.Exposure,r.Growth.Maturity);
            cost=Art::SpruceFlush[shape ? shape->Slot : 0u].Triangles;
        }
        for (unsigned k=0;k<4;++k) tris[k]+=cost[k];
        csv<<p.Id<<','<<p.Form<<','<<p.X<<','<<p.Y<<','<<p.Z<<','<<p.Scale<<','<<p.Yaw<<','
           <<r.Original<<','<<r.Slope<<','<<std::tan(it.SlopeRad)<<','<<r.Growth.Exposure<<','<<r.Growth.Maturity
           <<','<<crown<<','<<foot<<','<<solid<<','<<it.Moisture<<','<<it.ChannelM<<','<<it.Soil<<'\n';
    }
    csv.close();
    assert(csv && old==s.Parents.size() && prior==control.size() && route>0. && canopy.Freeze(w));
    if (!added) assert(identity==s.Identity);
    std::printf("%s rows=%zu bodies=%u old=%u added=%u ids=%016llx snapshot=%016llx age=%u/%u/%u gap=%.4f walk=%.4f",
                name.c_str(),grant.size(),bodies,old,added,identity,canopy.Snapshot(),clumps,young,mature,gap,route);
    area.Print(w);
    for (const auto& [code,count]:bins) std::printf(" %u=%u",code,count);
    std::printf(" tier=%llu/%llu/%llu/%llu\n",tris[0],tris[1],tris[2],tris[3]);
}

void Study(const std::string& name,const Route::FEntry& route,std::uint64_t expected)
{
    auto world=Route::ForestFor({unsigned(route.Seed),512.,84.},route.Digest);
    auto fixture=std::make_unique<WoodlandFixture>(world);
    const auto& s=*fixture;
    assert(s.Identity==expected);
    auto clear=[&](double x,double y,double r){return s.Clear(x,y,r);};
    Plan base,full,wrong;
    const auto build=[&](Plan& plan,bool slope){
        const auto start=Clock::now();
        const bool ok=plan.Build(world,.64f,clear,slope);
        const auto& c=plan.Stats();
        std::printf(" %s slope=%d ok=%d ms=%.3f old=%u add=%u bodies=%u slopes=%u "
                    "veto site=%u opening=%u support=%u mask=%u proxy=%u foot=%u crown=%u\n",
                    name.c_str(),int(slope),int(ok),Milliseconds(start),c.Original,c.Added,c.Physical,c.Slopes,
                    c.SiteVeto,c.OpeningVeto,c.SupportVeto,c.MaskVeto,c.ProxyVeto,c.RootVeto,c.CrownVeto);
        assert(ok && plan.Rows().size()==c.Original+c.Added && !plan.Build(world,.64f,clear));
    };
    std::vector<Row> originals;
    build(base,false);
    for (const auto& row:base.Rows()) if (row.Original) originals.push_back(row);
    Export(name+"Original",world,s,originals,{});
    Export(name+"Belt",world,s,base.Rows(),{});
    build(full,true);
    Export(name+"Slope",world,s,full.Rows(),base.Rows());
    ++world.Producer;
    assert(!wrong.Build(world,.64f,clear,true) && wrong.Rows().empty());
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Study("Wildwood",Route::Wildwood,0x6911f098e9386a2bull);
    Study("Corrie",Route::Corrie,0xb87cdc07da1d1bcbull);
    Study("Ridge",Route::Ridge,0x128116e085d8e493ull);
}
