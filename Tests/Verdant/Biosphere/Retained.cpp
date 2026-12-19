// Joint test with Landscape/Strand.h from b62bc6cd. Only the transform and
// array carriers are stand-ins. Exercise the exact trial index and Form().
#include "Verdant/Biosphere/Retained.h"
#include "Landscape/Strand.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <vector>
#ifdef NDEBUG
#error This fixture requires assertions.
#endif

using namespace Verdant::Biosphere;
struct Vec
{
    double X,Y,Z;
    Vec operator*(double n) const {return {X*n,Y*n,Z*n};}
    Vec GetAbs() const {return {std::abs(X),std::abs(Y),std::abs(Z)};}
};
struct Transform
{
    Vec Scale{1.,1.,1.},Location{1800.,600.,100.};
    Vec GetLocation() const {return Location;}
    Vec GetScale3D() const {return Scale;}
    bool ContainsNaN() const {return !std::isfinite(Scale.X+Scale.Y+Scale.Z+Location.X+Location.Y+Location.Z);}
};
template<class T> struct Batch:std::vector<T>
{
    int Num() const {return int(this->size());}
    void Add(T value) {this->push_back(value);}
};
template<int N> struct Scene {Batch<Transform> Plants[N];};

int main()
{
    constexpr int floorSlot=5,shale=20,wrack=23,scarp=24,beach=25;
    static_assert(floorSlot+int(Herb::Shale)==shale);
    const Request r{{1166,512.,84.},7,1,0,1,1};
    Batch<RetainedRoot> roots;
    auto index=[&](const auto& stand){
        roots.clear();
        return IndexRetained(r,floorSlot,stand,roots);
    };
    Scene<25> old;
    Scene<31> current;
    assert(index(old) && roots.empty());
    assert(index(current) && roots.empty());
    assert(!index(Scene<24>{}) && !index(Scene<26>{}) && !index(Scene<32>{}));
    assert(!IndexRetained(r,11,current,roots)); // 11+16+4 would have passed the old check
    for (int slot=0;slot<25;++slot)
    {
        const Transform t{{1.2,.8,slot==scarp ? .9 : 1.2}};
        old.Plants[slot].Add(t);
        current.Plants[slot].Add(t);
    }
    auto check=[&](){
        assert(roots.Num()==18); // five tree groups and two offshore groups skipped
        assert(roots[0].X==18. && roots[0].Y==6.);
        assert(roots[0].Radius==1.2*Library[0].Space && roots[15].Radius==.60);
        assert(roots[16].Radius==1.2*.93);
        assert(std::abs(roots[17].Radius-std::hypot(1.61*1.2,.96*.8)-.17)<1.e-12);
    };
    assert(index(old));
    check();
    assert(index(current)); // six missing optional meshes
    check();
    for (auto& group:current.Plants) group.clear();

    int tested=0;
    unsigned seen=0;
    for (int ray=0;ray<384;++ray)
    for (int slot=0;slot<4;++slot)
    {
        const auto form=Mosaic::Form(r.Field.Seed,ray,slot);
        const bool wood=slot==0;
        const int group=form.Variant ? beach+(wood ? 0 : 3)+form.Variant-1 : (wood ? wrack : shale);
        seen|=1u<<(form.Variant+(wood ? 0 : 4));
        const double scale=wood ? 1.25 : .79;
        current.Plants[group].Add({{scale*form.LongScale,scale*form.WideScale,scale}});
        assert(index(current) && roots.Num()==1);
        assert(roots[0].Radius==scale*(wood ? .93 : .50));
        current.Plants[group].clear();
        ++tested;
    }
    assert(seen==255);
    auto& chips=current.Plants[30];
    chips.resize(8192,Transform{{1.,1.,1.},{3401.,600.,0.}});
    assert(index(current) && roots.empty());
    chips.Add({});
    assert(!index(current));
    chips.clear();
    chips.resize(2048);
    assert(index(current) && roots.Num()==2048);
    current.Plants[25].Add({});
    assert(!index(current));
    chips.clear();
    chips.Add({{1.,1.,std::numeric_limits<double>::quiet_NaN()}});
    assert(!index(current));
    std::printf("PASS slots=25,31 forms=%d kinds=8 limits=8192,2048\n",tested);
}
