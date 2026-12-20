// Portable C++20. Synthetic, two hidden 64 m owners, no world grants.
// cl /std:c++20 /EHsc /fp:precise /W4 /ISource/UnwrittenLands Tests/Verdant/Biosphere/PlantFrames.cpp
#include "Verdant/Biosphere/ProvincePlantFrames.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Assertions required
#endif

namespace
{
namespace T=Verdant::Biosphere::ForestTiles;
namespace A=T::PlantFrames;
namespace R=T::Registered;
namespace U=T::Thickets;
namespace L=T::Lower;
constexpr T::Ticket World{204,1,2,3,4,5};
constexpr U::Key Upper{World,6,7};
constexpr L::Key Lower{Upper,8,0x53};
constexpr double Centre=-1.25000015;
constexpr double North=33.25;

struct Plane
{
    static double Z(double y){return 4.5+(y-North)*.125;}
    bool Valid() const {return true;}
    std::optional<Terra::Province::Triangle> Face(double x,double y) const
    {
        const int i=int(std::floor(x)),j=int(std::floor(y));
        const bool low=x-i+y-j<=1.;
        const int a=low ? i:i+1,b=low ? j:j+1,d=low ? 1:-1;
        return Terra::Province::Triangle{a,b,d,Z(b),Z(b),Z(b+d)};
    }
};
struct Surface
{
    struct Origin {double X=100.,Y=100.;};
    struct {Origin Start;} Chart{};
    Plane Land{};
    mutable unsigned Footprints{};
    bool Current(const T::Ticket& k) const {return k==World;}
    std::optional<T::Disk> Footprint(double,double y,double r) const
    {
        ++Footprints;
        return T::Disk{Plane::Z(y),.125,r*.125,r*.125,.8,.1,12.,80.};
    }
};
struct Rights
{
    double Shore{};
    bool Missing=false;
    mutable unsigned Calls{};
    bool Current(const U::Key& k) const {return k==Upper;}
    bool Current(const L::Key& k) const {return k==Lower;}
    std::optional<bool> Bands(const U::Key&,const T::Row&,const Verdant::Arbor::CrownBands::Profile&) const
    {return false;}
    template<class K>
    std::optional<bool> Clear(const K& k,const U::Shoot& q) const
    {
        if (!Current(k)) return {};
        ++Calls;
        // The right bank is a separate dry patch. On the left test the
        // complete guarded sweep against a closed synthetic flood edge.
        if (q.Tree.X>=0. || q.Tree.X+q.HoldM()<Shore) return true;
        if (Missing) return {};
        return false;
    }
};

R::Frame Packed(R::Frame f)
{
    // Float local centimetres in a signed 16 m cell. The test has no
    // renderer, so both frames are imposed, even on the passing branch.
    auto cm=[](double m){const double base=16.*std::floor(m/16.);return base+.01*float(100.*(m-base));};
    f.Pivot={cm(f.Pivot.X),cm(f.Pivot.Y),cm(f.Pivot.Z)};
    for (auto* p:{&f.X,&f.Y,&f.Z}) *p={float(p->X),float(p->Y),float(p->Z)};
    return f;
}

U::Shoot Bush(unsigned n)
{
    const unsigned code=n ? 113u : 206u;
    const auto p=U::Pocket::Form(code);
    return {{U::Pocket::Family(World.Seed,-1,4)|n,code,n ? 1.20:Centre,North,4.5,1.,0.},
        p.Root,p.Radius,4.5-p.Depth,4.5+p.Height,2,n};
}

L::Plant Herb(unsigned n)
{
    const auto p=L::Mix::Fit(503,1.,{.5,0.,0.,0.,0.,0.}).value();
    return {{{L::Colony::Address(Lower,-1,4)|n,503,n==2 ? Centre:1.20,North,4.5,1.,73.},
        p.SupportM,p.RadiusM,4.5-p.HalfExtentM,4.5+p.HalfExtentM,2,n},
        p.Tall,0.,.125,p.ReliefM,p.StemClass};
}

template<class Key,class Item>
struct Split
{
    Key Stamp;
    std::array<Item,2> Rows;
    bool Absent=false;
    std::optional<std::span<const Item>> operator()(const Key& k,int i,int j) const
    {
        if (k!=Stamp || j || i< -1 || i>0 || (Absent && !i)) return {};
        return std::span<const Item>(&Rows[i+1],1);
    }
};
}

int main()
{
    Surface src{};
    Rights rights{};
    const auto adults=[](const T::Ticket& k,int,int)->std::optional<std::span<const T::Row>>
    {if (k!=World) return {};return std::span<const T::Row>{};};
    const auto shrubs=[](const U::Key& k,int,int)->std::optional<std::span<const U::Shoot>>
    {if (k!=Upper) return {};return std::span<const U::Shoot>{};};
    bool expired=false,old=false,omit=false;
    const auto active=[&](const auto& w){return !expired && w.Epoch==41;};
    Split<U::Key,U::Shoot> shoots{Upper,{Bush(0),Bush(3)}};
    Split<L::Key,L::Plant> plants{Lower,{Herb(2),Herb(5)}};
    for (int i:{-1,0})
    {
        assert(U::Complete(Upper,i,0,shoots));
        assert(L::Complete(Lower,i,0,plants));
    }
    const auto upright=[&](A::Window<U::Key> w,const U::Shoot& a)->std::optional<A::Bush>
    {
        if (a.Ordinal && omit) return {};
        if (a.Ordinal && old) --w.Epoch;
        U::Measurement m{a.Tree.Id,a.Tree.Form,R::Basis(a.Tree),false},p=m;
        p.Visual=Packed(m.Visual);
        return A::Bush{w,m,p};
    };
    const auto tangent=[&](A::Window<L::Key> w,const L::Plant& a)->std::optional<A::Herb>
    {
        if (a.Stem.Ordinal==5 && omit) return {};
        if (a.Stem.Ordinal==5 && old) --w.Epoch;
        const auto& t=a.Stem.Tree;
        L::Measurement m{t.Id,t.Form,a.StemClass,L::FrameOf(a),false},p=m;
        p.Visual=Packed(m.Visual);
        return A::Herb{w,m,p};
    };
    const auto run=[&](bool herb,std::uint64_t id)
    {
        rights.Calls=src.Footprints=0;
        return herb ? A::Tangent({Lower,41},id,src,adults,shrubs,rights,plants,tangent,active)
                    : A::Upright({Upper,41},id,src,adults,rights,shoots,upright,active);
    };
    for (bool herb:{false,true})
    {
        const auto& a=herb ? plants.Rows[0].Stem : shoots.Rows[0];
        const auto id=herb ? plants.Rows[1].Stem.Tree.Id : shoots.Rows[1].Tree.Id;
        const double upload=Packed(R::Basis(a.Tree)).Pivot.X;
        assert(std::abs(upload+1.25)<1.e-12);
        rights.Shore=Centre+.000000075+a.HoldM();
        assert(Centre+a.HoldM()<rights.Shore && upload+a.HoldM()>rights.Shore);
        assert(!run(herb,id) && rights.Calls==2);
        rights.Missing=true;
        assert(!run(herb,id) && rights.Calls==2);
        rights.Missing=false;
        rights.Shore+=.000001;
        assert(run(herb,id) && rights.Calls==4 && src.Footprints==(herb ? 4u:8u));
        assert(!run(herb,id^1u)); // not a surviving ordinal
        old=true;assert(!run(herb,id));old=false;
        omit=true;assert(!run(herb,id));omit=false;
        expired=true;assert(!run(herb,id));expired=false;
        shoots.Absent=plants.Absent=true;
        assert(!run(herb,a.Tree.Id));
        shoots.Absent=plants.Absent=false;
    }
    // Static guards clear by 75 nanometres. The uploaded west pivot
    // moves 150 nanometres east, so a mixed-frame pair now touches.
    auto& west=shoots.Rows[0];
    auto& east=shoots.Rows[1];
    east.Tree.X=west.Tree.X+west.HoldM()+east.HoldM()+.000000075;
    assert(U::Complete(Upper,-1,0,shoots) && U::Complete(Upper,0,0,shoots));
    rights.Shore=100.;
    assert(!run(false,east.Tree.Id) && rights.Calls==4);
    east.Tree.X+=.000001;
    assert(run(false,east.Tree.Id) && rights.Calls==4);
    std::puts("Two-owner plant pairs PASS synthetic=1 bush=2 herb=2 native=0");
}
