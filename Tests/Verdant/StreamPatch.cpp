// MSVC C++20, both /fp:precise and /fp:fast, assertions enabled.
#include "Verdant/Journey.h"
#include "Verdant/StreamPatch.h"
#include "Terra/CragProof.h"

namespace S=Verdant::StreamPatch;
namespace C=Verdant::CoveSelection;
struct Height {double Z;};

static void Replay(C::FEntry entry,int expected)
{
    const auto w=C::ForestFor({entry.Seed,512.,84.},entry.Digest);
    assert(w.Valid() && w.Digest==entry.Digest);
    TerrainCheck::River river(w);
    river.Stock(w);
    const auto& r=river.Course;
    assert(r.Divisions==16 && int(river.Nodes.size())==expected);
    std::vector<Height> p(V::Count);
    for (int i=0;i<V::Count;++i) p[i].Z=w.HeightCm(i);
    std::vector<Unwritten::Reach::FTerms> rows;
    std::map<int,S::Cell> cells;
    for (int i=1;i<r.Count;++i)
    {
        rows.push_back(Unwritten::Reach::FTerms::Read(r,i));
        const auto& a=r.Path[i-1];
        const auto& b=r.Path[i];
        const double pad=std::max(r.Width[i-1],r.Width[i])+.09+
            std::min(3.,1.54*std::max(r.Apron[i-1],r.Apron[i])+.11)+1.36+r.Pitch;
        for (int y=int(std::floor((std::min(a.Y,b.Y)-pad)/4.));y*4<=std::max(a.Y,b.Y)+pad;++y)
        for (int x=int(std::floor((std::min(a.X,b.X)-pad)/4.));x*4<=std::max(a.X,b.X)+pad;++x)
        {
            const int key=V::Index(128+x,128+y);
            cells.try_emplace(key,S::Cell{key,i,i}).first->second.Last=i;
        }
    }
    std::vector<S::Cell> jobs;
    for (auto& item:cells) jobs.push_back(item.second);
    std::vector<S::Point> scratch(S::BatchSize*S::PerCell);
    int interiors=0,strikes=0,edges=0,shared=0,ids[289]{};
    std::set<std::pair<int,int>> done;
    const auto bits=[](double z){return std::bit_cast<std::uint64_t>(z);};
    for (int j=0;j<int(jobs.size());++j)
    {
        const int slot=j%S::BatchSize;
        // Complete in reverse order, including the partially occupied batch.
        if (!slot)
            for (int l=std::min(int(jobs.size())-j,S::BatchSize)-1;l>=0;--l)
                S::Project(r,w.Field,rows,p.data(),jobs[j+l],scratch.data()+l*S::PerCell);
        const auto& cell=jobs[j];
        const int x=V::X(cell.Key)/4,y=V::Y(cell.Key)/4;
        const auto node=[&](int i,int k,const S::Cell& area,bool rim)
        {
            if (!done.emplace(i,k).second) {assert(rim);++shared;return 0;}
            const auto face=Coast::RillFace(i/16.,k/16.);
            const int h=V::Index(128+face.X,128+face.Y);
            const double z=face.At(w.HeightCm(h),w.HeightCm(h+face.Step),w.HeightCm(h+257*face.Step));
            Coast::RockStrike strike;
            auto v=r.Vertex(w.Field,i*r.Pitch,k*r.Pitch,z*.01,area.First,area.Last,{},&strike);
            if (rim) ++edges;
            else
            {
                const int offset=(k-16*y-1)*S::InnerSide+i-16*x-1;
                assert(0<=offset && offset<S::PerCell);
                const auto& sample=scratch.at(slot*S::PerCell+offset);
                assert(Unwritten::Reach::Same(v,sample.V));
                const auto& actual=sample.Strike;
                assert(strike.Index==actual.Index && bits(strike.Energy)==bits(actual.Energy));
                assert(bits(strike.NX)==bits(actual.NX) && bits(strike.NY)==bits(actual.NY));
                if (strike.Index>=0) ++strikes;
                ++interiors;
                v=sample.V;
            }
            river.Budget.Apply(r,v,area.First,area.Last);
            assert(Unwritten::Reach::Same(v,river.Nodes.at({i,k})));
            return 0;
        };
        Coast::RillPatch(x,y,16,ids,cell,node,[](int,int,int){});
    }
    assert(int(done.size())==expected && interiors+edges==expected && shared>0);
    assert(interiors==int(jobs.size())*S::PerCell && interiors>.8*expected && strikes>0);
    std::printf("%08x cells=%zu inside=%d edges=%d shared=%d hits=%d total=%d\n",
        entry.Digest,jobs.size(),interiors,edges,shared,strikes,expected);
}

int main()
{
    Replay(C::Wildwood,61809);
    Replay(C::Corrie,65425);
    Replay(C::Ridge,61809);
}
