// Isolated C++20 fixture against V2 a86899ac and V3 47729575.
// Uses genuine generator output on analytic folded ground. No game claims.
#include "Verdant/Aesthetica/BirchFoot.h"
#include "Verdant/Biosphere/ProvinceModelMesh.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#ifdef NDEBUG
#error Assertions required
#endif
namespace F=Verdant::Biosphere::ForestTiles;
namespace M=F::MixedModels;
namespace T=M::Spruce;
namespace B=M::Birch;
namespace C=Verdant::Aesthetica::RootCollar;
namespace P=Verdant::Aesthetica::BirchFoot;
static_assert(B::Revision==63 && M::TrioRevision==1);
namespace
{
constexpr F::Ticket World{204,1,2,3,4,5};
struct Ground
{
    struct Site {double ElevationM,Moisture,Soil,Bedrock,BankM,CoastM;};
    struct Tri {int X,Y,Step;double A,B,C;};
    double Fold{},Rock{},Bank=18.;
    double Height(double x,double y) const {return 13.+Fold*std::abs(x+y);}
    std::optional<Site> Sample(double x,double y) const
    {
        return Site{Height(x,y),.69,.85,Rock,Bank,22.};
    }
    std::optional<Tri> Face(double x,double y) const
    {
        const int u=int(std::floor(x)),v=int(std::floor(y)),d=(x-u)+(y-v)>1.;
        const int i=u+d,j=v+d,s=1-2*d;
        return Tri{i,j,s,Height(i,j),Height(i+s,j),Height(i,j+s)};
    }
};
struct Fixture
{
    Ground Land;
    bool Current(const F::Ticket& k) const {return k==World;}
};
struct Reader
{
    C::Sheet Binding{51,77,C::Transfer::Raw};
    bool Hole=false;
    std::optional<C::Pixel> operator()(const F::Ticket& k,std::uint64_t id,int x,int y) const
    {
        assert(k==World && id==51 && (x==-64 || x==-62) && (y==62 || y==64));
        if (Hole && x==-64 && y==64) return {};
        return C::Pixel{19,165,166,8};
    }
};
bool Same(const T::Mesh& a,const T::Mesh& b)
{
    return a.Id==b.Id && a.Key==b.Key && a.Lod==b.Lod && a.Indices==b.Indices &&
        a.Vertices.size()==b.Vertices.size() && !std::memcmp(
            a.Vertices.data(),b.Vertices.data(),a.Vertices.size()*sizeof(T::Vertex));
}
void Panel(unsigned level,double fold,double scale)
{
    const double grade=std::hypot(fold,fold);
    const T::Input seed{107,302,scale,53.,.45,.72,grade,.78,.35,.72,0.,0.,0.,0.,fold,fold};
    const auto tree=B::Resolve(seed);
    T::Mesh stem;
    assert(tree && B::Build(*tree,level,stem));
    F::Row r{};
    r.Tree={seed.Id,302,-63.6,63.6,13.,scale,seed.Yaw};
    r.Grade=grade;r.Growth.Exposure=.45;r.Growth.Maturity=.72;
    r.Solid=true;r.RootM=1.15*scale;r.Mount=F::Seat::Bankwood;
    r.CrownM=B::Lantern.CrownM*scale;r.HeightM=B::Lantern.HeightM*scale;
    const M::Record record=*tree;
    M::Batch batch{World,-1,0,{&r,1},{&record,1},M::Palette::Trio};
    assert(batch.Binding(0)==2u);
    Reader reader;
    Fixture src{{fold}};
    unsigned calls=0;
    bool late=false;
    const auto current=[&](const F::Ticket& k,C::Sheet sheet,const F::Row& row)->std::optional<bool>{
        ++calls;
        return k==World && sheet==reader.Binding && &row==&r && (!late || calls==1);
    };
    T::Mesh copy;
    const auto run=[&](bool rip=false){
        copy=stem;calls=0;
        if (rip) copy.Vertices.front().R+=.01f;
        return P::Paint(src,batch,0,level,copy,reader,current);
    };
    constexpr unsigned count[]{399,289,207,20},width[]{21,11,8,5},foot[]{9,7,5,0};
    const auto result=run();
    assert(result && !Same(stem,copy) && calls==2 && result->Vertices==count[level]);
    const T::Mesh saved=copy;
    assert(run() && Same(copy,saved));
    const auto close=[&](unsigned start,unsigned n){
        const auto& a=copy.Vertices[start];
        const auto& b=copy.Vertices[start+n-1];
        assert(a.U==0 && b.U==1 && a.R==b.R && a.G==b.G && a.B==b.B);
    };
    for (unsigned j=0;j<4;++j)close(j*width[level],width[level]);
    if (foot[level]) for (unsigned j=0;j<35;++j)
        close(20*width[level]+j*foot[level],foot[level]);
    for (unsigned j=0;j<copy.Vertices.size();++j)
    {
        const auto& original=stem.Vertices[j];
        auto& v=copy.Vertices[j];
        if (v.Z>=56.f || v.A!=0 || v.U>1)continue;
        v.R=original.R;v.G=original.G;v.B=original.B;
    }
    assert(Same(copy,stem)); // all upper bark, poses, masks, tangents and grips
    const auto trial=[&](T::Mesh& fresh){
        calls=0;
        return P::Paint<6501>(src,batch,0,level,fresh,reader,current);
    };
    auto joined=stem;
    const auto paired=trial(joined);
    assert(paired && paired->Vertices==result->Vertices && paired->Planes==result->Planes && calls==2);
    auto neutral=stem;
    assert(Verdant::Arbor::BirchCollar::Apply(*tree,63u,neutral));
    if (foot[level])
    {
        auto twice=neutral;
        assert(!trial(twice) && Same(twice,neutral));
    }
    // Independent analytic ground. Reconstruct every root with the neutral
    // palette factor and the physical slope, including the duplicate wrap.
    const auto p=C::Prepare({19./255.,165./255.,166./255.,8./255.},.69,.85,0.);
    const double radians=seed.Yaw*.017453292519943295;
    const double c=std::cos(radians),s=std::sin(radians);
    for (unsigned j=0;j<35*foot[level];++j)
    {
        const auto i=20*width[level]+j;
        const auto& base=neutral.Vertices[i];
        const double e=.01*base.X*scale,n=.01*base.Y*scale,z=.01*base.Z;
        const double gap=z*scale-fold*std::abs((c+s)*e+(c-s)*n);
        const auto rgb=P::Colour(p,{base.R,base.G,base.B},0.,z,gap,scale,e,n);
        auto& v=joined.Vertices[i];
        assert(std::abs(v.R-rgb[0])<1.e-7 && std::abs(v.G-rgb[1])<1.e-7 &&
               std::abs(v.B-rgb[2])<1.e-7);
        v.R=saved.Vertices[i].R;v.G=saved.Vertices[i].G;v.B=saved.Vertices[i].B;
    }
    assert(Same(joined,saved)); // shaft, all L3, normals, UVs, alpha and grips
    auto rejected=stem;
    late=true;assert(!trial(rejected) && calls==2);late=false;
    rejected=stem;
    reader.Hole=true;assert(!trial(rejected) && Same(rejected,stem));reader.Hole=false;
    assert(!run(true));
    late=true;assert(!run() && calls==2);late=false;
    reader.Hole=true;assert(!run());reader.Hole=false;
    src.Land.Rock=.6;assert(run() && Same(copy,stem));
    assert(trial(rejected) && Same(rejected,stem));
    src.Land.Rock=0.;src.Land.Bank=2.;assert(run() && Same(copy,stem));
    assert(trial(rejected) && Same(rejected,stem));
    batch.Set=M::Palette::Pair;assert(!run());
    std::printf("302 L%u grade=%g scale=%g rings=%u\n",level,fold,scale,foot[level]?39u:4u);
}
}
int main()
{
    for (unsigned lod=0;lod<4;++lod) for (double scale:{.90,1.06})
        for (double fold:{-.36,0.,.36}) Panel(lod,fold,scale);
}
