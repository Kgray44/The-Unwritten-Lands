// Offline only. Build with assertions, once /fp:precise and once /fp:fast.
// Use the same Core and stock headers as UplandsSolo.cpp.
#include "Verdant/Terra/ForkFit.h"
#include "UplandsFixture.h"
namespace F=Terra::Valley::Forks;
using Q=Coast::Discharge;

struct Trial
{
    unsigned Seed,Digest;
    int X,Y;
    std::array<int,3> Area,Stations,Sections;
    int Rocks;
    double Outlet;
};
constexpr Trial Trials[]={
    {319,0x13201719u,84,20,{83616,83792,2464},{538,581,53},{590,635,95},2,.104728135},
    {333,0x073cb157u,88,12,{72880,43792,848},{511,692,53},{565,745,135},2,.457673512},
    {357,0x6ad6fec5u,104,-20,{71232,63552,1056},{572,588,53},{625,640,65},4,.767880769}
};

// Independently walk every dry cell DOWN to its first receiving segment.
// A single owner per bucket. No use of the uphill Gather for this check.
static void Areas(const F::Network& n,const Trial& trial)
{
    const auto& w=n.Terrain;
    auto graph=w.Digest;
    for (const auto& v:w.Nodes)
    {
        graph=Coast::Scramble(graph^unsigned(v.Receiver));
        graph=Coast::Scramble(graph^unsigned(v.AreaM2));
    }
    assert(graph==(trial.Seed==319?0xc2c6de23u:trial.Seed==333?0x41af55e6u:0x2d91246fu));
    std::printf("receiver and area digest=%08x\n",graph);
    const F::Reach* arms[]={&n.Upper,&n.Branch,&n.Lower};
    std::vector<int> tags(V::Count,-1);
    constexpr int slots=F::Course::Capacity;
    std::array<int,3*slots> seen{};
    for (int i=0;i<3;++i)
    {
        const auto& a=*arms[i];
        for (int j=0;j<a.Line.Count-1;++j)
        {
            const int k=a.Line.Points[j].Index;
            assert(w.Nodes[k].Cm>0 && tags[k]==-1);
            tags[k]=i*slots+j;
            const auto p=n.At(V::X(k),V::Y(k));
            assert(p && p->ChannelM==0. && p->WaterM==0.);
        }
    }
    assert(tags[n.Join]==2*slots);
    for (int k=0;k<V::Count;++k)
    {
        int to=k;
        while (w.Nodes[to].Cm>0 && tags[to]<0)
        {
            const int next=w.Nodes[to].Receiver;
            assert(next>=0 && next<V::Count && w.Nodes[next].Cm<w.Nodes[to].Cm);
            to=next;
        }
        if (tags[to]>=0) ++seen[tags[to]];
    }
    for (int i=0;i<3;++i)
    {
        assert(arms[i]->AreaM2()==trial.Area[i]);
        for (int j=0;j<slots;++j) assert(arms[i]->Local.Cells[j]==seen[i*slots+j]);
    }
}

static void Mixed(const F::Network& n)
{
    const auto& w=n.Terrain;
    std::vector<double> ms;
    size_t bytes=0;
    for (int i=0;i<24;++i)
    {
        const bool east=i%4<2;
        V::PatchKey a{w.Field.Seed,w.Digest,F::Producer,V::Recipe,i%6-2,i/6-2,4},b=a;
        b.SpacingM=1;
        if (east) ++b.X; else ++b.Y;
        const auto time=Clock::now();
        auto left=F::Section(n,i%2?a:b);
        auto right=F::Section(n,i%2?b:a);
        ms.push_back(Elapsed(time));
        assert(left.Valid() && right.Valid());
        bytes=std::max(bytes,left.Bytes()+right.Bytes());
        const auto edge=[&](const V::Patch& patch)
        {
            std::vector<V::Vertex> line;
            for (const auto& v:patch.Vertices)
            {
                if ((east?v.Xcm:v.Ycm)!=(east?b.X:b.Y)*4800) continue;
                const auto s=n.At(.01*v.Xcm,.01*v.Ycm);
                assert(s && *s==v.Fields && std::abs(100.*s->ElevationM-v.Zcm)<1.e-9);
                line.push_back(v);
            }
            std::sort(line.begin(),line.end(),[&](const auto& x,const auto& y){
                return east?x.Ycm<y.Ycm:x.Xcm<y.Xcm;});
            return line;
        };
        auto row=edge(left);
        assert(row.size()==49 && row==edge(right));
        a.Producer=U::Producer;
        assert(!F::Section(n,a).Valid());
    }
    const double first=ms.front();
    std::sort(ms.begin(),ms.end());
    std::printf("mixed=1176 pair first/p50/p95 ms=%.4f/%.4f/%.4f pair_bytes=%zu\n",first,ms[11],ms[22],bytes);
}

static void Signed(const F::Network& n,const F::Fitted& f,const Trial& trial)
{
    const auto& w=n.Terrain;
    const auto& j=f.Join;
    assert(V::X(n.Join)==trial.X && V::Y(n.Join)==trial.Y && j.Index==n.Join);
    const auto ground=[&](double x,double y){return F::Merge::Parent(w,x,y);};
    const auto knot=F::Cut(n,f,j.X,j.Y);
    assert(knot && knot->Mixing && std::abs(knot->BedM-j.BedM)<1.e-7);
    const int total=j.UpperM2+j.BranchM2+j.LowerLocalM2;
    const int heads=(n.Upper.Local.Cells[0]+n.Branch.Local.Cells[0])*16;
    assert(std::abs(j.OutletM3s-j.Scale*(.35+.000012*(total-heads)))<1.e-10);
    assert(std::abs(j.OutletM3s-trial.Outlet)<1.e-7);
    assert(std::abs(f.Upper.Budget.Spring+f.Branch.Budget.Spring-.35*j.Scale)<1.e-12);
    assert(f.Lower.Budget.AreaM2==total);
    int which=0,rocks=0;
    double seat=1.e6,worst=0.,inside=0.,outside=0.;
    for (const auto* c:{&f.Upper,&f.Branch,&f.Lower})
    {
        const auto& r=c->River;
        const auto& q=c->Budget;
        const auto& p=c->Boundary;
        const bool lower=c==&f.Lower;
        assert(int(q.Supply.size())==trial.Sections[which] && q.End*Q::Subdivisions==trial.Sections[which]);
        assert(p.Station==trial.Stations[which] && q.Supply[p.Station]==p.TargetM3s && p.ErrorM3s<.0001);
        assert(r.Rocks.data()==c->Obstacles.data() && r.Rocks.size()==c->Obstacles.size());
        auto clean=r;
        clean.Rocks={};
        std::vector<Coast::StoneSite> sites;
        const auto found=Obstacles(w,clean,&sites);
        assert(found.size()==r.Rocks.size());
        for (const auto& s:sites)
        {
            ++rocks;
            seat=std::min(seat,Seated(w,r,s));
        }
        const auto& join=r.Path[lower?0:r.Count-1];
        assert(join.X==j.X && join.Y==j.Y && join.Z==j.StageM);
        const auto sample=r.Vertex(w.Field,j.X,j.Y,ground(j.X,j.Y));
        assert(std::abs(sample.Bed-j.BedM)<1.e-7 && std::abs(sample.Depth+j.BedM-j.StageM)<1.e-7);
        for (int k=0;k<int(q.Supply.size());++k)
        {
            const int i=k/Q::Subdivisions;
            const double t=double(k%Q::Subdivisions)/Q::Subdivisions;
            const auto section=Q::Sample(w.Field,r,ground,i,t);
            assert(!k || q.Supply[k]>=q.Supply[k-1]-1.e-12);
            worst=std::max(worst,std::abs(q.VelocityUnit*section.Flow(q.Gains[k])-q.Supply[k]));
            const auto a=r.Path[i],b=r.Path[i+1];
            const auto x=Coast::Mix(a.X,b.X,t),y=Coast::Mix(a.Y,b.Y,t);
            const double half=Coast::Mix(r.Width[i],r.Width[i+1],t)+.1;
            for (int lane=0;lane<Q::Strips;++lane)
            {
                const double off=half*((2.*lane+1.)/Q::Strips-1.)/(b.Along-a.Along);
                const double u=x-(b.Y-a.Y)*off,v=y+(b.X-a.X)*off;
                const auto h=F::Cut(n,f,u,v);
                const auto ref=r.Vertex(w.Field,u,v,ground(u,v),std::max(1,i-3),i+5);
                assert(h && h->BedM<=ground(u,v)+1.e-10);
                auto& diff=(lower?k>=p.Station:k<=p.Station)?outside:inside;
                diff=std::max(diff,std::abs(ref.Bed-h->BedM));
            }
        }
        std::printf(" leg=%d points=%d/%d area=%.0f rocks=%zu sections=%zu port=%d (%.4f,%.4f) Q=%.9f..%.9f..%.9f\n",
            which,which==0?n.Upper.Line.Count:which==1?n.Branch.Line.Count:n.Lower.Line.Count,
            r.Count,q.AreaM2,r.Rocks.size(),q.Supply.size(),p.Station,p.X,p.Y,q.Spring,p.TargetM3s,q.Rate);
        ++which;
    }
    std::printf("dry join stage/bed=%.6f/%.6f Q=%.9f scale=%.8f residual=%.3g seat=%.4f inner/outer delta=%.6f/%.8g\n",
        j.StageM,j.BedM,j.MergedM3s,j.Scale,worst,seat,inside,outside);
    assert(worst<.0001 && seat>0. && rocks==trial.Rocks && outside<1.e-7);
    assert(!F::AtWetness(f,-.01) && !F::AtWetness(f,1.01));
    for (int sample=0;sample<=100;++sample)
    {
        const auto q=F::AtWetness(f,sample*.01);
        assert(q && q->MergedM3s==q->UpperM3s+q->BranchM3s && q->OutletM3s>=q->LowerPortM3s);
        assert(std::abs(q->UpperPortM3s+q->BranchPortM3s+q->InteriorPickupM3s-q->LowerPortM3s)<1.e-12);
        assert(std::abs(q->MergedM3s-Coast::Supply(sample*.01)*j.MergedM3s)<1.e-12);
    }
}

// Broad stock screen. Include even trunks the new dual-bank mask will
// remove. Include every supported stone and shingle from all three Rills.
// No population ticket is reused or issued.
static void Passage(const F::Network& n,const F::Fitted& f)
{
    const auto& w=n.Terrain;
    A::Passage strip{};
    assert(A::Checks::Strip(w,strip));
    StockFixture stand(StockFixture::TerrainOnly{},w);
    stand.River={};
    stand.Stock(true,[](const auto& s,const auto& height){return V::BoulderSupported(8,s,height);});
    double margin=1.e6;
    for (const auto* r:{&f.Upper.River,&f.Branch.River,&f.Lower.River})
    {
        Coast::ScatterShingle(w.Field,*r,[&](const Coast::Shingle& s){
            stand.Stones.push_back({s.X,s.Y,1.1*std::max({s.Length,s.Width,s.Height})});
        });
        for (int i=1;i<r->Count;++i)
        {
            const auto& a=r->Path[i-1];
            const auto& b=r->Path[i];
            // Enclose the whole fitted segment, actual maximum bank
            // extent and a 25 cm face diagonal. Distance to the full strip.
            const double x=.5*(a.X+b.X),y=.5*(a.Y+b.Y);
            const double pad=.5*(b.Along-a.Along)+std::max(r->Width[i-1],r->Width[i])+.09+3.69+.36;
            const double gap=std::hypot(x-std::clamp(x,-8.,60.),y-std::clamp(y,-4.,4.))-pad;
            margin=std::min(margin,gap);
        }
    }
    const auto clearance=[&](double x,double y,double endX,double endY)
    {
        const double u=endX-x,v=endY-y;
        const auto gap=[&](double a,double b){
            const double t=std::clamp(((a-x)*u+(b-y)*v)/std::max(1.e-15,u*u+v*v),0.,1.);
            return std::hypot(a-x-t*u,b-y-t*v)-.44;
        };
        double d=500.;
        for (const auto& tr:stand.Trees) d=std::min(d,gap(tr.X,tr.Y)-2.26);
        for (const auto& s:stand.Stones) d=std::min(d,gap(s.X,s.Y)-s.R-.20);
        return d;
    };
    double starts=500.;
    for (int i=0;i<8;++i)
    {
        const double x=-2.5*(i/3),y=2.5*((i+1)%3-1);
        starts=std::min(starts,clearance(x,y,x,y));
    }
    const double forward=clearance(0.,0.,48.,0.);
    const double side=clearance(47.718,0.,47.718,3.463);
    const double onward=clearance(47.718,3.463,56.558,3.463);
    std::printf("strip z=%.2f..%.2f grade=%.5f starts=%.3f forward/side/onward=%.3f/%.3f/%.3f bank=%.3f\n",
        strip.OriginM,strip.WalkEndM,strip.MaxGrade,starts,forward,side,onward,margin);
    assert(std::min({starts,forward,side,onward,margin})>0.);
    if (w.Field.Seed==333)
    {
        // Extra station beyond the common strip. Check both halves of
        // every coarse face touched by the 44 cm swept disk, and all
        // 25 cm bed nodes, before using this as a dry view.
        double grade=0.,minZ=500.,maxZ=-500.,cut=0.;
        for (int x=56;x<68;x+=4)
        {
            const int k=A::NodeAt(x,0);
            for (int a:{k,k+V::Width+1})
                grade=std::max(grade,std::hypot(w.HeightCm(k+1)-w.HeightCm(a),
                    w.HeightCm(k+V::Width)-w.HeightCm(a))/400.);
        }
        for (int x=224;x<=272;++x)
        for (int y=0;y<=16;++y)
        {
            const auto g=F::Cut(n,f,x*.25,y*.25);
            assert(g);
            minZ=std::min(minZ,g->BedM);
            maxZ=std::max(maxZ,g->BedM);
            cut=std::max(cut,stand.Base(x*.25,y*.25)-g->BedM);
        }
        const auto gap=clearance(56.558,3.463,64.,3.);
        assert(grade<.16 && minZ>1.2 && maxZ<20. && cut==0. && gap>0.);
        std::printf("333 spur grade %.4f min/max=%.2f/%.2f cut=%.3f stock=%.3f\n",grade,minZ,maxZ,cut,gap);
    }
    for (int i=-32;i<=240;++i)
    for (int j=-16;j<=16;++j)
    {
        const auto h=F::Cut(n,f,i*.25,j*.25);
        assert(h && h->BedM==stand.Base(i*.25,j*.25) && h->Gravel==0. && h->Wet==0.);
    }
}

// Terrain line of sight to the water at the knot, over the proposed
// 25 cm bed. Crossing every x, y and x+y line visits every triangle edge.
// Negative clearance reports actual occlusion. Excludes foliage/objects.
static double Sightline(const F::Network& n,const F::Fitted& f,double x,double y)
{
    const double eye=n.At(x,y)->ElevationM+1.72;
    const auto& knot=f.Join;
    const double u=knot.X-x,v=knot.Y-y;
    const auto node=[&](int i,int j){return F::Cut(n,f,i*.25,j*.25)->BedM;};
    double least=500.;
    for (const double b:{u,v,u+v})
    {
        const int steps=int(std::abs(b*4.));
        for (int i=0;i<=steps;++i)
        {
            const double t=double(i)/std::max(1,steps);
            const auto hit=Coast::RillFace((x+t*u)*4.,(y+t*v)*4.);
            const auto z=hit.At(node(hit.X,hit.Y),node(hit.X+hit.Step,hit.Y),node(hit.X,hit.Y+hit.Step));
            least=std::min(least,Coast::Mix(eye,knot.StageM,t)-z);
        }
    }
    constexpr double deg=180./std::numbers::pi;
    std::printf(" view (%.3f,%.3f,%.3f) yaw=%.3f pitch=%.3f terrain gap=%.4f\n",
        x,y,eye,deg*std::atan2(v,u),deg*std::atan2(knot.StageM-eye,std::hypot(u,v)),least);
    return least;
}

static void Junction(const F::Network& n,const F::Fitted& f)
{
    const auto& j=f.Join;
    int shared=0;
    double split=0.;
    const auto start=Clock::now();
    for (int y=-80;y<=80;++y)
    for (int x=-80;x<=80;++x)
    {
        const double u=j.X+.25*x,v=j.Y+.25*y;
        const auto g=F::Cut(n,f,u,v);
        const auto z=F::Merge::Parent(n.Terrain,u,v);
        double bed=z,gravel=0.,wet=0.,low=1.e6,high=-1.e6;
        int streams=0;
        for (const auto* r:{&f.Lower.River,&f.Branch.River,&f.Upper.River})
        {
            const auto p=r->Vertex(n.Terrain.Field,u,v,z);
            bed=std::min(p.Bed,bed);
            gravel=std::max(p.Gravel,gravel);
            wet=std::max(p.Wet,wet);
            if (p.Depth<=0.) continue;
            ++streams;
            low=std::min(low,p.Bed+p.Depth);
            high=std::max(high,p.Bed+p.Depth);
            split=std::max(split,high-low);
        }
        assert(g && g->BedM==bed && g->Gravel==gravel && g->Wet==wet);
        if (streams>1) {++shared;assert(g->Mixing && x*x+y*y<=60*60);}
    }
    assert(shared>0);
    std::printf("junction 25921 nodes shared=%d max standalone stage spread=%.6f dual replay ms=%.3f\n",
        shared,split,Elapsed(start));
}

static auto FitStock(const F::Network& n)
{
    return F::Fit(n,[&](F::Leg,const Coast::Rill& r){return std::optional{Obstacles(n.Terrain,r)};});
}

static void Reject(const F::Network& n,const F::Fitted& f)
{
    auto stale=n;
    stale.Terrain.Nodes[40].Cm++;
    assert(!FitStock(stale));
    stale=n;
    stale.Terrain.Producer=V::CoveRevision;
    assert(!FitStock(stale) && !F::Cut(stale,f,0.,0.));
    stale=n;
    ++stale.Branch.Local.Cells[0];
    assert(!FitStock(stale));
    stale=n;
    stale.Lower.Line.Count=F::Course::Capacity+1;
    assert(!FitStock(stale));
    stale=n;
    stale.Upper.Line.Points[1].DistanceM+=.001;
    assert(!FitStock(stale));
    stale=n;
    stale.Terrain.Nodes[n.Branch.Line.Points[1].Index].Receiver=-1;
    assert(!FitStock(stale));
    assert(!F::Fit(n,[](F::Leg,const Coast::Rill&){
        return std::optional<std::vector<Coast::ChannelRock>>{};}));
    assert(!F::Fit(n,[&](F::Leg,const Coast::Rill&){
        return std::optional{std::vector<Coast::ChannelRock>{{f.Join.X,f.Join.Y,1.,0.,.2,.2,5.}}};}));
    assert(!F::Cut(n,f,512.001,0.) && !n.At(0.,-513.) && !n.MaterialAt(-513.,0.));
    assert(!F::Generate({333,512.,85.}).Valid() && !F::Generate({333,511.,84.}).Valid());
    assert(!F::Generate({312,512.,84.}).Valid());
    const auto blocked=F::Generate({301,512.,84.});
    assert(blocked.Valid() && !FitStock(blocked));
}

static void Run(const Trial& trial)
{
    const Coast::Field field{trial.Seed,512.,84.};
    const auto start=Clock::now();
    const auto n=F::Generate(field);
    const double gen=Elapsed(start);
    const auto& w=n.Terrain;
    assert(n.Valid() && w.Digest==trial.Digest);
    const auto grid=Verdant::FValleyGrid::Prepare(field,w);
    assert(grid && grid->Digest()==trial.Digest && !U::Find(field,8) && !A::Find(field,8));
    assert(std::abs(w.Cost.BalanceErrorM3)<1.e-6 && w.Cost.HydraulicM3>0. && w.Cost.ThermalM3>0.);
    const auto time=Clock::now();
    const auto f=FitStock(n);
    const double fit=Elapsed(time);
    assert(f);
    std::printf("id=%u/%08x generation/verified stock fit ms=%.4f/%.4f waterline=%.2f\n",
        trial.Seed,w.Digest,gen,fit,Waterline(w));
    Areas(n,trial);
    Signed(n,*f,trial);
    Passage(n,*f);
    const double origin=Sightline(n,*f,0.,0.);
    const double walk=Sightline(n,*f,48.,0.);
    assert(origin<0. && (trial.Seed==333?walk<0.:walk>.18));
    if (trial.Seed==333)
    {
        const double reveal=Sightline(n,*f,64.,3.);
        assert(reveal>.11);
    }
    Junction(n,*f);
    Fields(w);
    Mixed(n);
    const auto repeat=F::Generate(field);
    assert(repeat.Terrain.Nodes==w.Nodes && repeat.Terrain.Digest==w.Digest && repeat.Join==n.Join);
    const auto again=FitStock(repeat);
    assert(again);
    for (auto [a,b]:{std::pair{&f->Upper,&again->Upper},std::pair{&f->Branch,&again->Branch},
        std::pair{&f->Lower,&again->Lower}})
    {
        assert(a->Budget.Supply==b->Budget.Supply && a->Budget.Gains==b->Budget.Gains);
        assert(a->River.Count==b->River.Count);
        for (int i=0;i<a->River.Count;++i)
        {
            const auto& p=a->River.Path[i];
            const auto& q=b->River.Path[i];
            assert(p.X==q.X && p.Y==q.Y && p.Z==q.Z && p.Along==q.Along);
        }
    }
    if (trial.Seed==333) Reject(n,*f);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for (auto t:Trials) Run(t);
    for (const auto& t:A::Candidates)
    {
        const auto w=V::GenerateCove({t.Seed,512.,84.});
        assert(w.Digest==t.Digest && w.Producer==V::CoveRevision);
    }
    for (const auto& study:U::Studies)
    {
        const auto& t=study.Terrain;
        const auto w=U::Generate({t.Seed,512.,84.});
        assert(w.Digest==t.Digest && w.Producer==U::Producer);
        if (t.Seed==205) Seams(w);
    }
    std::puts("PASS Forks independent drainage, signed ports, walking strip, mixed edges and legacy controls");
}
