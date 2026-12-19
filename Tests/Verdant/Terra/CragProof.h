#pragma once
#include "UplandsFixture.h"
#include "Verdant/Terra/SpursStudy.h"
#include "Performance/Ground/BedLayout.h"
#include <map>

namespace TerrainCheck
{
// The recorder gives approximate station XY. For a fixed yaw (+X) and
// horizontal FOV of 90 degrees, a world X slice projects onto a column.
// Enumerate the actual three families of triangle edges, keeping the
// highest elevation angle. Report geometry separately from rendered sky.
struct Ray {double X,Y,Z,Row;};
inline Ray Horizon(const V::World& w,double x,double y,int column)
{
    const double z=w.At(x,y)->ElevationM+1.72;
    const double lean=(column-640)/640.;
    Ray top{0.,0.,0.,1.e6};
    for (auto [start,rate]:{std::pair{x,1.},std::pair{y,lean},std::pair{x+y,1.+lean}})
    {
        if (rate<=0.) continue;
        for (double edge=4.*(1.+std::floor(start*.25));;edge+=4.)
        {
            const double t=(edge-start)/rate;
            const double u=x+t,v=y+t*lean;
            if (u>=512. || v>=512.) break;
            const auto f=Coast::RillFace(u*.25,v*.25);
            const auto k=V::Index(128+f.X,128+f.Y);
            const double h=.01*f.At(w.HeightCm(k),w.HeightCm(k+f.Step),w.HeightCm(k+257*f.Step));
            if (h<=0.) continue;
            const double row=360.-640.*(h-z)/t;
            if (row<top.Row) top={u,v,h,row};
        }
    }
    return top;
}
inline void ReadProfile(const V::World& w,double x,bool detail)
{
    std::array<Ray,61> samples{};
    double deviation=0.,turn=0.,maximum=0.;
    for (int i=0;i<=60;++i)
    {
        samples[i]=Horizon(w,x,0.,664+8*i);
        if (detail && i%4==0)
            std::printf(" %d y=%.1f at %.1f %.1f %.1f\n",664+8*i,samples[i].Row,
                samples[i].X,samples[i].Y,samples[i].Z);
    }
    for (int i=4;i<=56;++i)
    {
        const double gap=samples[i].Row-.5*(samples[i-4].Row+samples[i+4].Row);
        deviation+=std::abs(gap);
        turn+=std::abs(samples[i-1].Row-2.*samples[i].Row+samples[i+1].Row);
        maximum=std::max(maximum,std::abs(gap));
    }
    std::printf("%08x x=%.1f mean/max 64px chord deviation %.3f/%.3f 8px second diff=%.3f\n",
        w.Digest,x,deviation/53.,maximum,turn/53.);
}
}

namespace TerrainCheck
{
struct River
{
    Coast::Rill Course;
    Coast::Catchment Basin;
    Coast::Discharge Budget;
    std::vector<Coast::ChannelRock> Rocks;
    std::vector<Coast::StoneSite> Sites;
    using Key=std::pair<int,int>;
    std::map<Key,Coast::RillVertex> Nodes;
    double FitMs=0.;
    int Mouth=0;

    River(const River&)=delete;
    River& operator=(const River&)=delete;
    explicit River(const V::World& w)
    {
        const auto start=Clock::now();
        const auto z=[&](int k){return w.HeightCm(k);};
        const auto ground=[&](double x,double y){
            const auto a=Coast::RillFace(x/4.,y/4.);
            const int k=V::Index(a.X+128,a.Y+128);
            return .01*a.At(z(k),z(k+a.Step),z(k+257*a.Step));};
        const auto route=Coast::TraceCreek(w.Field,V::DrainageVersion,true,z);
        assert(route.Count>=2 && route.Count==w.Course.Count);
        Course.Build(w.Field,route,z,true,true,true);
        assert(Course.Count>=4 && Course.Divisions==16);
        Course.FocusRapids();
        Rocks=Obstacles(w,Course,&Sites);
        Course.Rocks=Rocks;
        Basin.Gather(route,z);
        Budget.Build(w.Field,Course,ground,true,&route,&Basin);
        FitMs=Elapsed(start);
        assert(Budget.End>0);
    }

    // Reconstruct the same pre-render stage, bed, banks, signed velocity
    // and tail as Creek.cpp. No change to order, shared edge or first owner.
    template<class Adjust>
    void Build(const V::World& w,const Adjust& adjust)
    {
        auto& r=Course;
        assert(!Mouth && Nodes.empty());
        Mouth=r.Count-1;
        const auto a=r.Path[Mouth],b=r.Path[Mouth-3];
        const double dx=a.X-b.X,dy=a.Y-b.Y,inv=1./std::sqrt(dx*dx+dy*dy);
        const auto ground=[&](double x,double y){
            const auto hit=Coast::RillFace(x*.25,y*.25);
            const int k=V::Index(hit.X+128,hit.Y+128);
            return .01*hit.At(w.HeightCm(k),w.HeightCm(k+hit.Step),w.HeightCm(k+257*hit.Step));};
        for (int j=1;j<=24 && r.Count<Coast::BendCapacity;++j)
        {
            const double run=1.25*j,x=a.X+dx*inv*run,y=a.Y+dy*inv*run;
            if (std::max(std::abs(x),std::abs(y))>=119.*r.Cell) break;
            const double z=ground(x,y);
            if (z>.02 || z< -1.65) break;
            const int i=r.Count++;
            r.Path[i]={x,y,-.012*run,a.Along+run};
            r.Width[i]=std::min(Coast::Rill::MaxWidth-.09,r.Width[Mouth]+.042*run);
            r.Stone[i]=r.Stone[Mouth];
            r.Apron[i]=r.Apron[Mouth];
        }
        for (int i=Mouth-1;i>=0 && r.Path[i].Z<.69;--i)
            r.Path[i].Z=std::max(r.Path[i].Z,r.Path[i+1].Z+.002);
        std::vector<Key> ranges(V::Count);
        std::vector<Unwritten::Reach::FTerms> rows;
        std::vector<std::uint8_t> marks(V::Count);
        Unwritten::Ground::FBedLayout layout(marks);
        for (int i=1;i<r.Count;++i)
        {
            rows.push_back(Unwritten::Reach::FTerms::Read(r,i));
            const auto& u=r.Path[i-1];
            const auto& v=r.Path[i];
            const double pad=std::max(r.Width[i-1],r.Width[i])+.09+
                std::min(3.,1.54*std::max(r.Apron[i-1],r.Apron[i])+.11)+1.36+r.Pitch;
            for (int y=int(std::floor((std::min(u.Y,v.Y)-pad)/4.));y*4<=std::max(u.Y,v.Y)+pad;++y)
            for (int x=int(std::floor((std::min(u.X,v.X)-pad)/4.));x*4<=std::max(u.X,v.X)+pad;++x)
            {
                auto& range=ranges.at(V::Index(x+128,y+128));
                if (!range.first) range.first=i;
                range.second=i;
                layout.Include(x,y);
            }
        }
        const int d=r.Divisions;
        assert(layout.Finish(d));
        std::vector<int> scratch((d+1)*(d+1));
        const auto emit=[&](int i,int j,Key span,bool){
            auto [pos,added]=Nodes.try_emplace({i,j});
            if (!added) return 0;
            const auto [lo,hi]=span;
            const double x=i*r.Pitch,y=j*r.Pitch,z=ground(x,y);
            auto p=r.Vertex(w.Field,x,y,z,lo,hi,rows);
            assert(Unwritten::Reach::Same(p,r.Vertex(w.Field,x,y,z,lo,hi)));
            Budget.Apply(r,p,lo,hi);
            adjust(i,j,z,p);
            pos->second=p;
            return 0;
        };
        for (int k=0;k<V::Count;++k)
            if (layout.IsPatch(k)) Coast::RillPatch(V::X(k)/4,V::Y(k)/4,d,scratch.data(),ranges[k],emit,
                [](int,int,int){});
        assert(int(Nodes.size())==layout.Nodes);
    }
    void Stock(const V::World& w) {Build(w,[](int,int,double,auto&){});}
    double Ground(const V::World& w,double x,double y) const
    {
        const auto f=Coast::RillFace(x*4.,y*4.);
        const auto a=Nodes.find({f.X,f.Y}),b=Nodes.find({f.X+f.Step,f.Y}),c=Nodes.find({f.X,f.Y+f.Step});
        if (a==Nodes.end() || b==Nodes.end() || c==Nodes.end()) return w.At(x,y)->ElevationM;
        const auto bed=[](const auto& p){
            return .01*double(float(100.*(p.Bed+p.Depth))-float(100.*p.Depth));};
        return f.At(bed(a->second),bed(b->second),bed(c->second));
    }
};

inline void CompareCreek(const River& a,const River& b)
{
    assert(a.Basin.Cells==b.Basin.Cells && a.Basin.Total==b.Basin.Total);
    assert(a.Budget.Gains==b.Budget.Gains && a.Budget.Supply==b.Budget.Supply);
    assert(a.Course.Count==b.Course.Count && a.Rocks.size()==b.Rocks.size());
    assert(a.Nodes.size()==b.Nodes.size());
    int wet=0;
    for (const auto& [key,p]:a.Nodes)
    {
        const auto& other=b.Nodes.at(key);
        assert(Unwritten::Reach::Same(p,other));
        wet+=p.Depth>0.;
    }
    std::printf("identical raw cells=%d signed=%zu tail=%d nodes=%zu wet=%d rate=%.9f\n",
        a.Basin.Total,a.Budget.Supply.size(),a.Course.Count-a.Mouth-1,a.Nodes.size(),wet,a.Budget.Rate);
}

inline void CompareLand(const V::World& base,const V::World& w)
{
    int net=0,changed=0,large=0,down=0,up=0,mass=0,dry=0,stones=0,accepted=0,steep=0;
    double worst=0.,perched=0.;
    assert(w.Valid() && base.Valid() && base.Field.Seed==w.Field.Seed);
    for (int k=0;k<V::Count;++k)
    {
        const auto& a=base.Nodes[k];
        const auto& b=w.Nodes[k];
        assert(a.CoastM==b.CoastM && a.ChannelM==b.ChannelM && (a.Cm>0)==(b.Cm>0));
        assert(b.SedimentM>=b.TalusM && b.TalusM>=0.);
        if ((V::X(k)>=-16 && V::X(k)<=68 && V::Y(k)>=-12 && V::Y(k)<=12) ||
            a.ChannelM<26. || a.CoastM<12. || a.Cm<650) assert(a.Cm==b.Cm);
        if (a.Cm<=0) continue;
        ++dry;
        const int cm=b.Cm-a.Cm;
        mass+=std::max(cm,0);
        down=std::min(down,cm);up=std::max(up,cm);
        net+=cm; changed+=cm!=0; large+=std::abs(cm)>=100;
        if (w.Producer==V::Crags::Producer)
            assert(std::abs(.01*cm-(b.SedimentM-a.SedimentM-b.ScourM+a.ScourM))<.000002);
        const double grade=std::hypot(w.HeightCm(k+1)-b.Cm,w.HeightCm(k+V::Width)-b.Cm)/400.;
        worst=std::max(worst,grade);
        if (w.Producer==V::Spurs::Producer && b.TalusM>a.TalusM+.001f)
        {
            for (int d:V::Crags::Rockfall::Edges)
            {
                const double rise=.01*(b.Cm-w.HeightCm(k+d));
                const double run=std::hypot(V::X(k)-V::X(k+d),V::Y(k)-V::Y(k+d));
                assert(rise<=.62*run+.0001);
            }
        }
        if (b.TalusM>a.TalusM+.25f)
        {
            steep+=grade>1.;
            perched=std::max(perched,grade);
        }
    }
    const auto z=[&](int k){return w.HeightCm(k);};
    for (int i=-93;i<93;++i)
    for (int j=-93;j<93;++j)
    {
        Coast::StoneSite s;
        if (!Coast::BoulderAt(w.Field,i,j,true,z,s)) continue;
        ++stones;
        accepted+=V::BoulderSupported(8,s,z);
    }
    std::printf("dry=%d changed=%d large=%d cm=%d..%d net=%.2f m3 raised=%.2f maxGrade=%.4f "
        "steep_talus=%d max=%.4f boulders=%d/%d\n",dry,changed,large,down,up,.16*net,
        .16*mass,worst,steep,perched,accepted,stones);
    assert(changed>1000 && large>200 && accepted>0 && accepted<stones);
    if (w.Producer==V::Crags::Producer) assert(net==0 && base.FillM3==w.FillM3);
}
}
