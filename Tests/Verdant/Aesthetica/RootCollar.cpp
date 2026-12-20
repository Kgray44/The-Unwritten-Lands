// Fresh-edition portable C++20 fixture against the Core mixed-model headers.
// Synthetic signed inputs. No occupancy, visibility, performance or UE claim.
#include "Verdant/Aesthetica/RootCollar.h"
#include "Verdant/Biosphere/ProvinceModelMesh.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <vector>
#ifdef NDEBUG
#error RootCollar qualification requires assertions
#endif

namespace R=Verdant::Aesthetica::RootCollar;
namespace F=Verdant::Biosphere::ForestTiles;
namespace M=F::MixedModels;
namespace T=M::Spruce;
static_assert(T::Revision==55 && M::Maple::Revision==56);

namespace
{
constexpr F::Ticket ticket{204,1,2,3,4,5};
constexpr std::uint64_t epoch=66;
constexpr double cx=-63.63,cy=127.63;
struct Fixture
{
    struct Site {double ElevationM,Moisture,Soil,Bedrock,BankM,CoastM;};
    struct Tri {int X,Y,Step;double A,B,C;};
    struct Profile
    {
        double Bank=12.,Rock=.05;
        bool Bad=false;
        static double Height(double x,double y){return 14.+.36*std::abs(x+y-64.);}
        std::optional<Site> Sample(double x,double y) const
        {
            return Site{Height(x,y),.72,.91,Rock,Bank,116.};
        }
        std::optional<Tri> Face(double x,double y) const
        {
            const int u=int(std::floor(x)),v=int(std::floor(y)),f=(x-u)+(y-v)>1.;
            const int i=u+f,j=v+f,s=1-2*f;
            return Tri{i,j,Bad ? -s : s,Height(i,j),Height(i+s,j),Height(i,j+s)};
        }
    } Land;
    bool Current(const F::Ticket& k) const {return k==ticket;}
};

using V=T::Vertex;
bool Same(const T::Mesh& a,const T::Mesh& b)
{
    return a.Id==b.Id && a.Key==b.Key && a.Lod==b.Lod && a.Indices==b.Indices &&
        a.Vertices.size()==b.Vertices.size() &&
        !std::memcmp(a.Vertices.data(),b.Vertices.data(),a.Vertices.size()*sizeof(V));
}

void Check(unsigned form,double scale,unsigned lod)
{
    const T::Input input{795,form,scale,27.,.45,.72,.51,.78,.35,.72,.76,.25,0.,0.,.36,.36};
    F::Row row{};
    row.Tree={input.Id,form,cx,cy,14.,scale,input.Yaw};
    row.Grade=input.Grade;
    row.Solid=true;
    row.RootM=1.15*scale;
    M::Record record;
    T::Mesh model;
    if (form==101)
    {
        const auto p=T::Resolve(input);
        assert(p && T::Build(*p,lod,model));
        record=*p;
        row.Mount=F::Seat::Canopy101;
        row.HeightM=p->HeightM*scale;
        row.CrownM=p->CrownM*scale;
    }
    else
    {
        const auto p=M::Maple::Resolve(input);
        assert(p && M::Maple::Build(*p,lod,model));
        record=*p;
        row.Mount=F::Seat::Bankwood;
        row.HeightM=M::Maple::Find(form)->HeightM*scale;
        row.CrownM=M::Maple::Find(form)->CrownM*scale;
    }
    const M::Batch batch{ticket,-1,1,{&row,1},{&record,1}};
    assert(batch.Matches(ticket,0,model.Id,model.Key));
    Fixture ground;
    unsigned reads=0,calls=0;
    bool missing=false,late=false;
    R::Pixel pigment{16,146,183,12};
    const auto read=[&](const F::Ticket& k,std::uint64_t pass,int x,int y)->std::optional<R::Pixel>{
        assert(k==ticket && pass==epoch && (x==-64 || x==-62) && (y==126 || y==128));
        ++reads;
        if (missing && x==-64 && y==128) return {};
        return pigment;
    };
    const auto current=[&](const F::Ticket& k,std::uint64_t pass,const F::Row& r)->std::optional<bool>{
        ++calls;
        return k==ticket && pass==epoch && &r==&row && (!late || calls==1);
    };
    T::Mesh copy;
    const auto run=[&](std::uint64_t pass)
    {
        copy=model;
        reads=calls=0;
        return R::Paint(ground,batch,0,lod,copy,pass,read,current);
    };
    const unsigned expected[]={399,289,207,20};
    const auto result=run(epoch);
    assert(result && result->Vertices==expected[lod] && result->Lod==lod &&
           reads==4 && calls==2 && result->Planes>0 && result->Planes<=32);
    const T::Mesh colored=copy;
    assert(!Same(copy,model) && run(epoch) && Same(copy,colored));
    unsigned edits=0;
    for (unsigned i=0;i<model.Vertices.size();++i)
    {
        const V& v=model.Vertices[i];
        auto& p=copy.Vertices[i];
        if (v.R==p.R && v.G==p.G && v.B==p.B) continue;
        ++edits;
        assert(v.U>=0. && v.U<=1. && v.Z<56. && !v.A &&
               p.R>=0. && p.R<=1. && p.G>=0. && p.G<=1. && p.B>=0. && p.B<=1.);
        p.R=v.R;p.G=v.G;p.B=v.B;
    }
    assert(edits && Same(copy,model));
    std::printf("form=%u scale=%.2f level=%u planes=%u edits=%u\n",form,scale,lod,result->Planes,edits);
    assert(!run(epoch+1) && !reads && Same(copy,model));
    missing=true;
    assert(!run(epoch) && Same(copy,model));
    missing=false;late=true;
    assert(!run(epoch) && calls==2); // discard unpublished scratch
    late=false;ground.Land.Bad=true;
    assert(!run(epoch));
    ground.Land.Bad=false;ground.Land.Bank=2.;
    assert(run(epoch) && !reads && Same(copy,model));
    ground.Land.Bank=12.;ground.Land.Rock=.70;
    assert(run(epoch) && Same(copy,model));
    ground.Land.Rock=.05;
    for (auto p:{R::Pixel{0,0,0,0},R::Pixel{12,135,140,154}})
    {
        pigment=p;
        assert(run(epoch) && Same(copy,model));
    }
}
}

int main()
{
    R::Faces cache;
    const Fixture src;
    for (int i=-8;i<=8;++i) for (int j=-8;j<=8;++j)
    {
        const double x=cx+i*.1,y=cy+j*.1;
        const auto h=cache.Floor(src.Land,cx,cy,x,y);
        assert(h && std::abs(*h-Fixture::Profile::Height(x,y))<1.e-10);
    }
    const auto sample=R::Read(-.5,63.5,[](int x,int y){return R::Pixel{
        std::uint8_t(x==0?255:0),std::uint8_t(y==64?255:0),0,0};});
    assert(sample && std::abs((*sample)[0]-.75)<1.e-12 && std::abs((*sample)[1]-.75)<1.e-12);
    for (auto form:{101u,202u,203u}) for (double size:{.90,1.06})
        for (unsigned lod=0;lod<4;++lod) Check(form,size,lod);
}
