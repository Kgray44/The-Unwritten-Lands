#include "Verdant/Terra/Cutbank.h"
#include "CragProof.h"
#include "../Biosphere/InitialFloor.h"
#include "Verdant/Biosphere/BankRead.h"
#include "Verdant/Biosphere/AdvanceGrowth.h"

using Fit=TerrainCheck::River;
namespace Bk=V::Cutbank;
using Rock=StockFixture::Rock;
static_assert(!std::is_default_constructible_v<Bk::Relief>);
namespace Rush=W::FreshBank;
struct Mask
{
    std::vector<Rush::Proposal> Roots;
    std::map<std::pair<int,int>,std::vector<Rock>> bins;
    void Keep(Rock s)
    {
        const auto bin=[](double m){return int(std::floor(m/4.));};
        for (int j=bin(s.Y-s.R-1.);j<=bin(s.Y+s.R+1.);++j)
        for (int i=bin(s.X-s.R-1.);i<=bin(s.X+s.R+1.);++i) bins[{i,j}].push_back(s);
    }
    Bk::Key Grant{};
    std::optional<double> operator()(const Bk::Key& key,int i,int j) const
    {
        if (key!=Grant) return {};
        const auto it=bins.find({int(std::floor(i/16.)),int(std::floor(j/16.))});
        double gap=1.;
        if (it!=bins.end()) for (const auto& a:it->second)
            gap=std::min(gap,std::hypot(.25*i-a.X,.25*j-a.Y)-a.R);
        return std::max(0.,gap);
    }
};
// Rebuild the principal masks from the current shared generators.
// Include every offered understory disc, even one later rejected,
// plus every bank candidate reaching the coverage callback.
static void Hold(const InitialFloor& s,const V::World& w,const Fit& a,Mask& protect,Mask& planted,Mask& extra)
{
    W::Canopy canopy;
    for (const auto& p:s.Parents)
    {
        assert(canopy.Add(p));
        protect.Keep({p.X,p.Y,Art::Find(p.Form)->RootM*p.Scale});
    }
    for (const auto& p:s.Stones) protect.Keep(p);
    W::Regeneration prior;
    W::Thicket brush;
    W::AdvanceGrowth young;
    constexpr std::uint64_t token=312;
    assert(canopy.Freeze(w) && prior.Begin(canopy,w,token,s.Prior.size()));
    for (const auto& p:s.Prior)
    {
        protect.Keep(p);
        assert(prior.Keep(p.X,p.Y,p.R));
    }
    while (!prior.Ready()) assert(prior.Step(canopy,w,token,16));
    assert(brush.Begin(canopy,w,token,prior));
    while (!brush.Ready()) assert(brush.Step(canopy,w,token,prior,16));
    assert(young.Begin(canopy,w,token,prior,brush));
    while (!young.Ready()) assert(young.Step(canopy,w,token,prior,brush,16));
    const auto keep=[&](auto group){
        assert(group);
        for (const auto& p:*group) protect.Keep({p.X,p.Y,p.RadiusM});
        return group->size();
    };
    const auto low=keep(prior.Resolve(canopy,w,token));
    const auto shrubs=keep(brush.Resolve(canopy,w,token,prior));
    const auto growth=young.Resolve(canopy,w,token,prior,brush);
    const auto stems=keep(growth);
    extra=protect;
    planted=protect;
    Rush::Reader reader;
    assert(reader.Capture(w,token,a.Course,a.Mouth));
    int checks=0;
    const auto clear=[&](double x,double y,double r){
        extra.Keep({x,y,r});
        ++checks;
        const double edge=r+.04;
        if (!brush.ClearMargin(prior,x,y,edge) || s.OnStone(x,y,r) ||
            s.Floodplain(x,y,s.Ground(x,y))) return false;
        double root;
        s.Cover(x,y,root);
        if (root<edge+.25) return false;
        // Conservative even for juvenile proposals that later fail.
        for (const auto& b:*growth)
            if (std::hypot(x-b.X,y-b.Y)<=edge+b.RadiusM) return false;
        return true;
    };
    const auto read=[&](int i,int j)->std::optional<Rush::Node>{
        const auto it=a.Nodes.find({i,j});
        if (it==a.Nodes.end()) return Rush::Node{};
        const auto& v=it->second;
        return Rush::Packed(float((v.Bed+v.Depth)*100.),float(v.Depth*100.),v.Gravel,v.Wet,
                            s.Base(.25*i,.25*j)<.69);
    };
    while (!reader.Ready()) assert(reader.Step(w,canopy,token,16,read,clear));
    const auto count=reader.Count(w,canopy,token);
    assert(count);
    std::uint64_t hash=14695981039346656037ull;
    for (size_t k=0;k<*count;++k)
    {
        const auto offer=reader.Get(w,canopy,token,k);
        assert(offer);
        const auto& b=offer->Plant;
        hash=((hash^b.Id)*1099511628211ull^b.Code)*1099511628211ull;
        planted.Keep({b.X,b.Y,b.RadiusM});
        planted.Roots.push_back(*offer);
    }
    extra.Roots=planted.Roots;
    std::printf("accepted bank %zu %016llx\n",*count,hash);
    assert(*count==(w.Field.Seed==204?30u:26u));
    assert(hash==(w.Field.Seed==204?0xee45e26cd112e554ull:0x37d3b1bef78c2348ull));
    std::printf("protected low=%zu shrub=%zu stems=%zu bank=%d\n",low,shrubs,stems,checks);
}

// Independent of cameras, obstacle picks and the sculpting signal.
// One transect per fitted inland station, both banks, fixed offsets.
struct Summary
{
    int Flat{},Away{},Moved{},Floor{},Longest{},Similar{},SameRun{};
    std::vector<double> Bow;
};
static Summary Survey(const V::World& w,const Fit& a,const Fit& b,bool rank)
{
    const auto& c=a.Course;
    const auto& p=c.Path;
    const int count=a.Mouth+1;
    Summary out;
    int n=0,run=0,same=0;
    struct View {unsigned Rank{};int K{};double X{},Y{},Z{},Change{};};
    View sites[2]{};
    for (int k=4;k<count-6;++k)
    {
        const auto& q=p[k];
        if (q.Z<1.55 || std::abs(q.Y)<20.) continue;
        const double len=std::hypot(p[k+1].X-p[k-1].X,p[k+1].Y-p[k-1].Y);
        const double ux=(p[k+1].X-p[k-1].X)/len,uy=(p[k+1].Y-p[k-1].Y)/len;
        ++n;
        double near=1000.;
        for (const auto& r:a.Rocks) near=std::min(near,std::hypot(r.X-q.X,r.Y-q.Y));
        run=c.Width[k]<.720001?run+1:0;
        out.Longest=std::max(out.Longest,run);
        out.Floor+=run>0;
        double side[2]{},change=0.;
        for (int s:{-1,1})
        {
            double z[13]{};
            for (int m=0;m<=12;++m)
            {
                const double d=s*(c.Width[k]+.5+.125*m);
                const double x=q.X-uy*d,y=q.Y+ux*d;
                z[m]=b.Ground(w,x,y);
                change=std::max(change,std::abs(a.Ground(w,x,y)-z[m]));
            }
            side[(s+1)/2]=z[4];
            if (near<=6.) continue;
            const double bow=std::max(std::abs(z[4]-.5*(z[0]+z[8])),std::abs(z[8]-.5*(z[4]+z[12])));
            out.Flat+=bow<.025;
            out.Bow.push_back(bow);
        }
        same=std::abs(side[1]-side[0])<.08?same+1:0;
        out.SameRun=std::max(out.SameRun,same);
        out.Similar+=same>0;
        if (near>6.) {++out.Away;out.Moved+=change>=.02;}
        if (!rank) continue;

        // BookRoute.cpp preselection only. Stage/depth at zero rain.
        // Confluence body, live visibility sweep and final rank need UE.
        const bool turn=k>=count/2;
        const auto key=Coast::Scramble(w.Digest^unsigned(k)^0x3ed1102bu);
        if (key<=sites[turn].Rank) continue;
        const double ix=q.X-p[k-3].X,iy=q.Y-p[k-3].Y;
        const double ox=p[k+3].X-q.X,oy=p[k+3].Y-q.Y;
        if (turn && (ix*ox+iy*oy)>std::cos(.20943951023932)*std::hypot(ix,iy)*std::hypot(ox,oy)) continue;
        const auto water=[&](double x,double y,bool depth) {
            const auto f=Coast::RillFace(x*4.,y*4.);
            const auto z=[&](int i,int j) {
                const auto it=a.Nodes.find({i,j});
                if (it==a.Nodes.end()) return -1.;
                const auto& v=it->second;
                return .01*double(float(100.*(depth?v.Depth:v.Bed+v.Depth)));
            };
            return f.At(z(f.X,f.Y),z(f.X+f.Step,f.Y),z(f.X,f.Y+f.Step));
        };
        const double stage=water(q.X,q.Y,false);
        const double cross=(key&1u?1.:-1.)*(turn?3.85:.95);
        const double x=q.X-2.15*ux-cross*uy,y=q.Y-2.15*uy+cross*ux;
        if (stage<1.55 || water(q.X,q.Y,true)<.04 || (turn && water(x,y,true)>0.)) continue;
        sites[turn]={key,k,x,y,std::max(stage,a.Ground(w,x,y))+1.58,change};
    }
    assert(out.Away==(w.Field.Seed==204?111:123) && out.Bow.size()==2u*out.Away);
    std::sort(out.Bow.begin(),out.Bow.end());
    std::printf("inland=%d away=%d moved=%d widthFloor=%d run=%d similar=%d run=%d flat=%d p50/95=%.4f/%.4f\n",
        n,out.Away,out.Moved,out.Floor,out.Longest,out.Similar,out.SameRun,out.Flat,
        out.Bow[out.Bow.size()/2],out.Bow[out.Bow.size()*95/100]);
    if (rank) for (const auto& s:sites)
    {
        assert(s.K);
        std::printf("provisional k=%d rank=%08x xyz=%.3f %.3f %.3f sectionDelta=%.4f\n",
            s.K,s.Rank,s.X,s.Y,s.Z,s.Change);
        const auto& q=p[s.K];
        const double dx=p[s.K+1].X-p[s.K-1].X,dy=p[s.K+1].Y-p[s.K-1].Y;
        for (int side:{-1,1})
        {
            std::printf(" fixed mm side=%d",side);
            for (int j=0;j<=6;++j)
            {
                const double u=side*(c.Width[s.K]+.5+.25*j)/std::hypot(dx,dy);
                const double x=q.X-dy*u,y=q.Y+dx*u;
                std::printf(" %.0f/%.0f",1000.*(a.Ground(w,x,y)-q.Z),1000.*(b.Ground(w,x,y)-q.Z));
            }
            std::puts("");
        }
    }
    return out;
}

static void Verify(const V::World& w,const Fit& a,Fit& b,const Bk::Relief& out,const Mask& protect)
{
    assert(a.Basin.Cells==b.Basin.Cells && a.Basin.Total==b.Basin.Total);
    assert(a.Budget.Gains==b.Budget.Gains && a.Budget.Supply==b.Budget.Supply);
    assert(a.Course.Count==b.Course.Count && a.Nodes.size()==b.Nodes.size());
    double gain=0.,loss=0.,peak=0.,grade=0.,drift=0.;
    int strong=0,faces=0,wet=0;
    const auto read=[&](int i,int j){return &b.Nodes.at({i,j});};
    const auto edits=out.Resolve(protect.Grant,read);
    assert(edits && !out.Resolve(protect.Grant,[](int,int)->const Bk::Sample*{return nullptr;}));
    auto& last=b.Nodes.at({edits->back().I,edits->back().J});
    const auto original=last;
    last.Wet=1.;
    assert(!out.Resolve(protect.Grant,read));
    last=original;
    for (const auto& e:*edits)
    {
        const auto& v=a.Nodes.at({e.I,e.J});
        auto& n=b.Nodes.at({e.I,e.J});
        const auto gap=protect(protect.Grant,e.I,e.J);
        assert(n.Bed==v.Bed && e.Before==n.Bed && gap && *gap>.36);
        assert(v.Depth<=-.13 && !v.Wet && e.After>1.55 && (e.I%16 || e.J%16));
        assert(e.After<=w.At(.25*e.I,.25*e.J)->ElevationM);
        const double m=e.After-e.Before;
        gain+=std::max(m,0.)/16.;
        loss-=std::min(m,0.)/16.;
        peak=std::max(peak,std::abs(m));
        strong+=std::abs(m)>.0399;
        n.Bed=e.After;
    }
    assert(!out.Resolve(protect.Grant,read)); // already displaced
    for (const auto& [ij,v]:a.Nodes)
    {
        const auto [i,j]=ij;
        auto copy=b.Nodes.at(ij);
        const auto z=copy.Bed;
        copy.Bed=v.Bed;
        assert(Unwritten::Reach::Same(v,copy));
        wet+=v.Depth>0.;
        bool touched=z!=v.Bed,now=false;
        for (auto [di,dj]:{Fit::Key{1,0},{0,1},{-1,1},{-1,0},{0,-1},{1,-1}})
        {
            const Fit::Key p{i+di,j+dj};
            if (!a.Nodes.contains(p)) {assert(z==v.Bed);continue;}
            const auto old=a.Nodes.at(p).Bed,next=b.Nodes.at(p).Bed;
            touched|=old!=next;
            now|=next<z-.00002;
        }
        if (!touched) continue;
        assert(v.Depth<0. && !v.Wet && now);
        for (int d:{1,-1})
        {
            const Fit::Key h{i+d,j},k{i,j+d};
            if (!a.Nodes.contains(h) || !a.Nodes.contains(k)) continue;
            const double x=b.Nodes.at(h).Bed,y=b.Nodes.at(k).Bed;
            if (z==v.Bed && x==a.Nodes.at(h).Bed && y==a.Nodes.at(k).Bed) continue;
            ++faces;
            grade=std::max(grade,4.*std::hypot(x-z,y-z));
            const double center=b.Ground(w,.25*(i+d/3.),.25*(j+d/3.));
            drift=std::max(drift,std::abs(center-(x+y+z)/3.));
        }
    }
    assert(wet==(w.Field.Seed==204?9924:10283) && faces>0 && peak<=.115001 && grade<=.620001 && drift<.00001);
    std::printf("shape=%08x wet=%d edits=%zu strong=%d gain/loss=%.3f/%.3f peak=%.3f faces=%d grade=%.5f err_m=%.8f\n",
        out.Shape(),wet,out.Size(),strong,gain,loss,peak,faces,grade,drift);
}
static void Reject(const V::World& w,const Fit& a,const Coast::Rill& r,std::vector<Bk::Sample>& data,
                   const Mask& mask,const Bk::Relief& out)
{
    auto key=mask.Grant;
    const auto check=[&]{return Bk::Stage(key,8,w,r,a.Budget,data,mask);};
    key.Fresh=false;assert(!check());
    key=mask.Grant;key.Surveyed=false;assert(!check());
    key=mask.Grant;++key.Source;assert(!check());
    key=mask.Grant;++key.Digest;assert(!check());
    key=mask.Grant;++key.Surface;assert(!check());
    key=mask.Grant;++key.Lifetime;assert(!check() && !out.Current(key));
    key=mask.Grant;++key.Contacts;assert(!check() && !out.Current(key));
    key=mask.Grant;
    assert(!Bk::Stage(key,7,w,r,a.Budget,data,mask));
    assert(!Bk::Stage(key,8,w,a.Course,a.Budget,data,mask)); // already extended
    assert(!Bk::Stage(key,8,w,r,a.Budget,std::span(data).subspan(1),mask));
    const auto p=data[0];
    data[0]=data[1];assert(!check());
    data[0]=p;data[0].Bed+=.001;assert(!check());data[0]=p;
    auto curve=r;
    curve.Stone[4]+=.1;
    assert(!Bk::Stage(key,8,w,curve,a.Budget,data,mask));
    auto flow=a.Budget;
    flow.Supply[24]=0.;
    assert(!Bk::Stage(key,8,w,r,flow,data,mask));
    for (double value:{-1.,0.,1.1})
    {
        const auto denied=[&](const auto&,int,int){return std::optional{value};};
        assert(!Bk::Stage(key,8,w,r,a.Budget,data,denied));
    }
    const auto read=[&](int i,int j){return &a.Nodes.at({i,j});};
    const auto center=(*out.Resolve(key,read))[out.Size()/2];
    Mask hold=mask;
    hold.Grant=key;
    ++hold.Grant.Contacts;
    hold.Keep({.25*center.I,.25*center.J,1.25});
    const auto safe=Bk::Stage(hold.Grant,8,w,r,a.Budget,data,hold);
    assert(safe);
    const auto held=safe->Resolve(hold.Grant,read);
    assert(held);
    for (const auto& e:*held) assert(.25*std::hypot(e.I-center.I,e.J-center.J)>1.61);
}
static void Test(const V::World& w)
{
    Fit a(w);
    const auto r=a.Course;
    a.Stock(w);
    std::printf("input=%08x nodes=%zu obstacles=%zu sections=%zu rate=%.9f\n",
        w.Digest,a.Nodes.size(),a.Rocks.size(),a.Budget.Supply.size(),a.Budget.Rate);
    Mask protect,planted,extra;
    const auto stock=std::make_unique<InitialFloor>(w,true);
    Hold(*stock,w,a,protect,planted,extra);
    protect.Grant={w.Producer,w.Digest,Bk::Revision,312,430,true,true};
    extra.Grant=protect.Grant;
    ++extra.Grant.Contacts;
    planted.Grant=protect.Grant;
    planted.Grant.Contacts+=2;
    std::vector<Bk::Sample> data;
    for (const auto& [ij,v]:a.Nodes)
        data.push_back({ij.first,ij.second,v.Bed,v.Depth,v.Wet,v.Along,v.Cross});
    const auto control=Survey(w,a,a,false);
    for (auto mask:{&protect,&planted,&extra})
    {
        const auto& key=mask->Grant;
        Fit b(w);
        b.Stock(w);
        const auto start=Clock::now();
        const auto out=Bk::Stage(key,8,w,r,a.Budget,data,*mask);
        const double ms=Elapsed(start);
        assert(out && out->Current(key));
        const bool is204=w.Field.Seed==204;
        const auto expected=mask==&protect ? (is204?0x04f59ed3u:0x60cc2e0cu) :
                                            (is204?0xd5b02de7u:0xcb799039u);
        if (mask!=&planted) assert(out->Shape()==expected);
        std::reverse(data.begin(),data.end());
        const auto replay=Bk::Stage(key,8,w,r,a.Budget,data,*mask);
        assert(replay && replay->Shape()==out->Shape());
        const auto read=[&](int i,int j){return &a.Nodes.at({i,j});};
        const auto normal=out->Resolve(key,read),reverse=replay->Resolve(key,read);
        assert(normal && reverse && std::equal(normal->begin(),normal->end(),reverse->begin(),reverse->end()));
        std::printf("mask=%llu stage_ms=%.3f ",key.Contacts,ms);
        Verify(w,a,b,*out,*mask);
        const auto afterRead=[&](int i,int j)->std::optional<Rush::Node>{
            const auto it=b.Nodes.find({i,j});
            if (it==b.Nodes.end()) return Rush::Node{};
            const auto& v=it->second;
            return Rush::Packed(float((v.Bed+v.Depth)*100.),float(v.Depth*100.),v.Gravel,v.Wet,
                                stock->Base(.25*i,.25*j)<.69);
        };
        for (const auto& root:mask->Roots)
        {
            const auto& p=root.Plant;
            const auto* form=Verdant::Arbor::Wetland::Find(p.Code);
            assert(form && Rush::Seat(afterRead,p.X,p.Y,*form,p.Size)==root.Plane);
            const auto wet=Rush::At(afterRead,root.WitnessX,root.WitnessY);
            assert(wet && wet->Ground.Lower>0. && wet->Ground.Upper>0.);
        }
        const auto after=Survey(w,a,b,true);
        assert(after.Flat<control.Flat && after.Moved>=30 && after.Similar<=control.Similar);
        if (mask==&protect) assert(after.Moved>=80 && after.Flat+50<=control.Flat);
        if (mask==&protect && w.Producer==V::Drumlins::Producer) Reject(w,a,r,data,*mask,*out);
    }
}
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for (unsigned seed:{204u,232u,1204u})
    {
        const Coast::Field f{seed%1000,512.,84.};
        Test(seed==1204?V::Aretes::Generate(f):seed==204?V::Drumlins::Generate(f):V::Corries::Generate(f));
    }
}
