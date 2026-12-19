#include "Verdant/GroundGrass.h"
#include "Verdant/Arbor/SpireCrown.h"
#include "Verdant/Terra/Drumlins.h"
#include "Verdant/Terra/Corries.h"
#include "Verdant/Terra/Aretes.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Use assertions
#endif

namespace F=Verdant::Wildwood;
namespace W=Verdant::Biosphere::Woodland;
static void Check(const W::World& world)
{
    W::Canopy canopy;
    namespace A=Verdant::Arbor::Stand;
    assert(!A::SpireFor(101,0,1.,1.) && !A::SpireFor(101,1,-.1,.5) && !A::SpireFor(101,1,.4,1.01));
    unsigned shapes[3]={};
    std::uint64_t fingerprint=14695981039346656037ull;
    for (int j=-F::Limit;j<F::Limit;++j)
    for (int i=-F::Limit;i<F::Limit;++i)
    {
        F::DisplayGrowth growth;
        const auto dry=[](double,double,double){return true;};
        const auto original=F::Grow(world,i,j,.64f,dry);
        const auto p=F::Grow(world,i,j,.64f,dry,&growth);
        assert(bool(p)==bool(original));
        if (p)
        {
            assert(p->Id==original->Id && p->Form==original->Form && p->Scale==original->Scale &&
                p->Yaw==original->Yaw && p->X==original->X && p->Y==original->Y && p->Z==original->Z);
            assert(std::abs(growth.Exposure-world.At(p->X,p->Y)->Exposure)<1.e-12);
            const auto age=world.Field.Noise(p->X,p->Y,31.,14149)+.32*(Coast::Unit(world.Field.Seed,i,j,14138)-.5);
            const double expected=Coast::Ramp(-.7,.7,age);
            // MSVC /fp:fast contracts a separately recomputed field. Compare
            // the exact discrete selector input as well as the numeric error.
            assert(std::abs(expected-growth.Maturity)<1.e-12);
            assert(int(expected*256.+.5)==int(growth.Maturity*256.+.5));
            const auto* choice=A::SpireFor(p->Form,p->Id,growth.Exposure,growth.Maturity);
            assert(choice==A::SpireFor(original->Form,original->Id,world.At(p->X,p->Y)->Exposure,expected));
            if (p->Form==101)
            {
                const unsigned slot=choice ? choice->Slot : 0u;
                assert(slot<3 && (!choice || choice==&A::SpireCrowns[slot-1]));
                ++shapes[slot];
                fingerprint=(fingerprint^p->Id^slot)*1099511628211ull;
            }
            else assert(!choice);
            assert(canopy.Add(*p));
        }
    }
    assert(canopy.Freeze(world));
    assert(shapes[0] && shapes[1] && shapes[2]);
    std::printf("Unmasked %08x %u / %u / %u %016llx\n",world.Digest,shapes[0],shapes[1],shapes[2],fingerprint);
    std::vector<F::GrassSite> positions;
    int shade=0,exposed=0,shorter=0;
    double low=0.,high=0.;
    for (int pass:{1,-1})
    for (int cell=0;cell<256*256;++cell)
    {
        const int n=pass==1?cell:65535-cell;
        const double x=(n%256-128)*.5+16.,y=(n/256-128)*.5;
        const auto g=canopy.At(world,x,y);
        assert(g);
        const auto v=F::Swale(world.Field,x,y,*g);
        const auto site=world.At(x,y);
        const double z=site->ElevationM, grade=std::tan(site->SlopeRad);
        const double limit=F::MaxGrass(z,grade);
        const double actual=F::Habitat(world.Field,x,y,z,grade,site->Moisture).Cover;
        assert(actual*1.26<=limit && actual*v.Density<=limit);
        assert(v.Density>=0. && v.Density<=1.26 && v.Stature>0. && v.Stature<=1.);
        double last=0.;
        for (double h:{.1,.19,.2,.35,.5,.65,1.,1.2,1.5})
        {
            const double scale=F::ForestBladeScale(*g,h);
            assert(scale>=.38-1.e-12 && scale<=1. && scale*h>last);
            if (h<=.19 || g->Needles<=.085 || g->Shade<=.045 || g->Duff<=.12) assert(scale==1.);
            last=scale*h;
        }
        if (pass<0)
        {
            const auto a=positions.at(n);
            assert(a.Density==v.Density && a.Stature==v.Stature);
            continue;
        }
        positions.push_back(v);
        shorter+=F::ForestBladeScale(*g,v.Stature)<.9;
        if (g->Shade>.6) { ++shade;low+=v.Stature; }
        if (g->Sun>.7 && g->Shade<.1) { ++exposed;high+=v.Stature; }
        auto spruce=*g;
        spruce.Needles=1.;
        assert(F::Swale(world.Field,x,y,spruce).Density<=v.Density);
    }
    assert(shorter>0 && shorter<int(positions.size()));
    std::printf("Scaled by more than a tenth at %d / %zu probes\n",shorter,positions.size());
    assert(shade>100 && exposed>100 && low/shade<high/exposed);
    for (double x:{0.,65.})
    for (double y=-3.;y<=3.;y+=.1)
    {
        const auto g=canopy.At(world,x,y);
        const auto a=F::Swale(world.Field,x-.00001,y,*g),b=F::Swale(world.Field,x+.00001,y,*g);
        assert(std::abs(a.Density-b.Density)<.001 && std::abs(a.Stature-b.Stature)<.001);
    }
    std::printf("PASS %08x reverse=%zu shade=%d %.3f open=%d %.3f\n",world.Digest,
        positions.size(),shade,low/shade,exposed,high/exposed);
}
int main()
{
    const Coast::Field f{204,512.,84.};
    Check(Terra::Valley::Drumlins::Generate(f));
    Check(Terra::Valley::Aretes::Generate(f));
    Check(Terra::Valley::Till::Generate(f));
    Check(Terra::Valley::Storm::Generate(f));
    Check(Terra::Valley::Corries::Generate({232,512.,84.}));
}
