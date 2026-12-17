// Detached v3 projection experiment. No world, RHI, engine or gameplay.
#include "ReachTrial.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <map>
#include <string_view>
#include <unordered_set>
#include <vector>
#ifdef NDEBUG
#error Assertions are part of this trial
#endif

namespace
{
using Unwritten::Reach::FTerms;
using Unwritten::Reach::FProjection;
using Unwritten::Reach::Same;
using Clock=std::chrono::steady_clock;
struct Range { int X,Y; };
struct Query { double X,Y,Floor; Range R; };
using Nodes=std::vector<Coast::RillVertex>;

struct Stats
{
    int Active=0,Dry=0;
    std::uint64_t NodesChecked=0,Projections=0,JoinChecks=0;
    std::uint64_t WideChecks=0;
    double Shortest=1.e8;
};

// Same range inclusion, Y/X order, shared-corner ownership and floor
// interpolation as 047. These detached containers are outside timing.
std::vector<Query> Inputs(const Coast::Rill& C,const std::vector<double>& Z)
{
    std::map<int,Range> regions;
    for (int i=1;i<C.Count;++i)
    {
        const auto& a=C.Path[i-1];
        const auto& b=C.Path[i];
        const double half=std::max(C.Width[i-1],C.Width[i]);
        const double apron=std::max(C.Apron[i-1],C.Apron[i]);
        const double pad=half+.09+std::min(3.,1.54*apron+.11)+1.36+C.Pitch;
        for (int y=int(std::floor((std::min(a.Y,b.Y)-pad)/C.Cell));
             y<=int(std::floor((std::max(a.Y,b.Y)+pad)/C.Cell));++y)
        for (int x=int(std::floor((std::min(a.X,b.X)-pad)/C.Cell));
             x<=int(std::floor((std::max(a.X,b.X)+pad)/C.Cell));++x)
            regions.try_emplace((y+128)*257+x+128,Range{i,i}).first->second.Y=i;
    }
    const int d=C.Divisions;
    std::vector<int> ids((d+1)*(d+1));
    std::unordered_set<std::uint64_t> shared;
    std::vector<Query> work;
    auto add=[&](int i,int j,const Range& range,bool boundary)
    {
        const auto key=(std::uint64_t(std::uint32_t(i))<<32)|std::uint32_t(j);
        if (boundary && !shared.insert(key).second) return 0;
        const auto f=Coast::RillFace(double(i)/d,double(j)/d);
        const int k=(f.Y+128)*257+128+f.X;
        const double h=f.At(Z.at(k),Z.at(k+f.Step),Z.at(k+257*f.Step));
        work.push_back({i*C.Pitch,j*C.Pitch,h*.01,range});
        return 0; // This replay does not submit faces.
    };
    for (int y=-128;y<128;++y)
    for (int x=-128;x<128;++x)
    {
        const auto found=regions.find((y+128)*257+x+128);
        if (found!=regions.end())
            Coast::RillPatch(x,y,d,ids.data(),found->second,add,[](int,int,int){});
    }
    return work;
}

template<int Mode>
double Run(const Coast::Field& field,const Coast::Rill& C,const std::vector<Query>& work,Nodes& result)
{
    const auto start=Clock::now();
    {
        const FProjection projection(C,Mode==2);
        for (std::size_t i=0;i<work.size();++i)
        {
            const auto& w=work[i];
            if constexpr (Mode==0) result[i]=C.Vertex(field,w.X,w.Y,w.Floor,w.R.X,w.R.Y);
            else result[i]=projection.Vertex(field,w.X,w.Y,w.Floor,w.R.X,w.R.Y);
        }
    }
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}

void Compare(const Nodes& a,const Nodes& b)
{
    assert(a.size()==b.size());
    for (std::size_t i=0;i<a.size();++i)
    {
        if (!Same(a[i],b[i])) std::fprintf(stderr,"Mismatch at vertex %zu\n",i);
        assert(Same(a[i],b[i]));
    }
}

void Trial(const Coast::Field& field,Stats& stats,bool windward,bool timing)
{
    const double step=field.Radius/128.;
    std::vector<double> heights(257*257);
    for (int j=-128;j<=128;++j)
    for (int i=-128;i<=128;++i)
        heights[(j+128)*257+128+i]=100.*Coast::TerrainHeight(field,3,i*step,j*step);
    const auto z=[&](int k) { return heights.at(k); };
    Coast::Rill c;
    c.Build(field,Coast::TraceCreek(field,3,true,z),z);
    if (!c.Count)
    {
        assert(!windward);
        assert(!FProjection(c).Active());
        ++stats.Dry;
        return;
    }
    assert(c.Count>1 && c.Count<=Coast::BendCapacity);
    const auto work=Inputs(c,heights);
    assert(!work.empty());
    Nodes reference(work.size()),stock(work.size()),trial(work.size());
    Run<0>(field,c,work,reference);
    Run<1>(field,c,work,stock);
    Run<2>(field,c,work,trial);
    Compare(reference,stock);
    Compare(reference,trial);
    // Full-range queries exactly at joins and 1 cm to either side of the
    // angle bisector. Include both margins, beyond the central jet.
    std::vector<FTerms> terms;
    const FProjection sample(c);
    assert(sample.Size()==std::size_t(c.Count-1));
    for (int i=1;i<c.Count;++i)
    {
        terms.push_back(FTerms::Read(c,i));
        const double radius=std::max(c.Width[i-1],c.Width[i])+.083;
        for (double offset : {-radius,radius})
        {
            const double run=terms.back().Length-std::max(0.,offset*c.HalfTurnTangent[i-1])
                                                -std::max(0.,offset*c.HalfTurnTangent[i]);
            assert(run>.01);
            stats.Shortest=std::min(stats.Shortest,run);
        }
    }
    for (int i=1;i+1<c.Count;++i)
    {
        const auto& p=c.Path[i];
        const auto& left=terms[i-1];
        const auto& right=terms[i];
        const double nx=left.TX+right.TX,ny=left.TY+right.TY,norm=std::hypot(nx,ny);
        assert(norm>0.);
        for (double side : {-.9,-.8,-.5,0.,.5,.8,.9})
        for (double advance : {-.01,0.,.01})
        {
            const double x=p.X+(advance*nx-side*c.Width[i]*ny)/norm;
            const double y=p.Y+(advance*ny+side*c.Width[i]*nx)/norm;
            const auto f=Coast::RillFace(x/step,y/step);
            const int k=(f.Y+128)*257+128+f.X;
            const double h=.01*f.At(z(k),z(k+f.Step),z(k+f.Step*257));
            const auto expected=c.Vertex(field,x,y,h);
            assert(Same(expected,sample.Vertex(field,x,y,h,1,c.Count-1)));
            ++stats.JoinChecks;
            if (std::abs(side*c.Width[i])>2.) ++stats.WideChecks;
        }
    }
    std::uint64_t projections=0,wet=0;
    for (std::size_t i=0;i<work.size();++i)
    {
        const auto& w=work[i];
        assert(w.R.X>0 && w.R.Y<c.Count && w.R.X<=w.R.Y);
        projections+=w.R.Y-w.R.X+1;
        wet+=trial[i].Depth>0.;
    }
    ++stats.Active;
    stats.NodesChecked+=work.size();
    stats.Projections+=projections;
    if (!windward) return;
    assert(work.size()==68465 && c.Count==152 && stats.WideChecks>0);
    std::printf("Windward nodes=%zu wet=%llu projections=%llu reaches=%d terms_bytes=%zu\n",
                work.size(),static_cast<unsigned long long>(wet),static_cast<unsigned long long>(projections),
                c.Count-1,(c.Count-1)*sizeof(FTerms));
    if (!timing) return;
    for (int i=0;i<16;++i)
    {
        // Reverse execution order and rotate output buffers to avoid
        // assigning a particular hot or cold array to just one method.
        double a,b;
        if (i&1)
        {
            b=Run<2>(field,c,work,trial);
            a=Run<0>(field,c,work,stock);
        }
        else
        {
            a=Run<0>(field,c,work,stock);
            b=Run<2>(field,c,work,trial);
        }
        Compare(reference,stock);
        Compare(reference,trial);
        if (i&1) stock.swap(trial);
        std::printf("pair %d %.6f %.6f\n",i,a,b);
    }
}
}

int main(int argc,char** argv)
{
    const bool timing=argc==2 && std::string_view(argv[1])=="--time";
    if (argc!=1 && !timing) return 2;
    Coast::RillVertex a,b;
    assert(Same(a,b));
    b.VX=-0.;
    assert(!Same(a,b));
    Stats stats;
    Trial({1166u,512.,84.},stats,true,timing);
    if (timing) return 0;
    for (double radius : {256.,512.,1024.})
    for (Coast::U32 seed : {31u,109u,781u,87651u,0u,4294967295u,57u,140u})
        Trial({seed,radius,84.},stats,false,false);
    assert(stats.Active+stats.Dry==25 && stats.Active>10 && stats.Dry>0);
    std::printf("Wide checks=%llu shortest_run_m=%.6f\n",static_cast<unsigned long long>(stats.WideChecks),
                stats.Shortest);
    std::printf("PASS active=%d dry=%d nodes=%llu projections=%llu join_checks=%llu\n",stats.Active,stats.Dry,
                static_cast<unsigned long long>(stats.NodesChecked),
                static_cast<unsigned long long>(stats.Projections),
                static_cast<unsigned long long>(stats.JoinChecks));
}
