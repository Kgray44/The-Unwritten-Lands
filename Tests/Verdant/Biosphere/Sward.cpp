// Core 489fcdd8, 118-WildwoodWalkAreteA shots 9–11. Primary grass only,
// before the stone outline fit and seat. The nine rock fringe attempts
// must keep their own rules. No changes to RootedPatch, Grow or Meadow.
#include "InitialFloor.h"
#include "Verdant/Terra/CorriesFloor.h"
#include "Verdant/GroundGrass.h"
#include "Verdant/Biosphere/Sward.h"
#include <memory>
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4505)
#endif
#include "../Terra/BankMesh.inl"
#ifdef _MSC_VER
#pragma warning(pop)
#endif

namespace
{
#include "AreteFixture.h"
namespace Grass=Verdant::Wildwood;
namespace Sward=Verdant::Biosphere::Sward;
struct Cell
{
    bool Soil{},Before{},After{},Was{},Now{},Refined{};
    double Grade{},Rock{},Shade{},Tufts{},Woods{};
    bool operator==(const Cell&) const=default;
};

struct Position {double X,Y,Bend;};
Position Centre(const Coast::Field& f,int i,int j)
{
    const double bend=.42*f.Noise(i,j,6.4,15701);
    return {i+.5+.29*(Coast::Unit(f.Seed,i,j,15670)-.5)+.72*bend,
            j+.5+.61*(Coast::Unit(f.Seed,i,j,15671)-.5)-.37*bend,bend};
}

enum class Mode {Inspect, Original, Interleaved};
template<Mode Run=Mode::Inspect>
Cell Sample(const InitialFloor& s,const W::World& w,const Trial* trial,const W::Canopy& canopy,int i,int j)
{
    const auto& f=w.Field;
    const auto draw=[&](unsigned k){return Coast::Unit(f.Seed,i,j,15670+k);};
    const auto [x,y,bend]=Centre(f,i,j);
    assert(i<=x && x<i+1 && j<=y && y<j+1 && x*x+y*y<.85*f.Radius*f.Radius);
    const auto face=Coast::RillFace(x*.25,y*.25);
    const int k=257*(face.Y+128)+face.X+128;
    Cell r;
    r.Grade=std::max(std::abs(s.Grid[k+face.Step]-s.Grid[k]),
                     std::abs(s.Grid[k+257*face.Step]-s.Grid[k]))/400.;
    double z=s.WoodlandFixture::Ground(x,y);
    if (trial)
    {
        const auto hit=trial->SampleCm(100.*x,100.*y);
        assert(hit);
        r.Refined=hit->Refined;
        if (r.Refined)
        {
            z=.01*hit->HeightCm;
            r.Grade=std::max(std::abs(hit->NX),std::abs(hit->NY))/hit->NZ;
        }
    }
    if (z<1.3 || (z<4.8 && draw(12)<Coast::LandformAt(f,x,y,z).Sand)) return r;
    const double roll=draw(2),cover=2.35f;
    const double bound=cover*.52*Grass::MaxGrass(z,r.Grade);
    if constexpr (Run!=Mode::Inspect)
        if (roll>=bound) return r;
    const auto soil=w.MaterialAt(x,y);
    if (!soil || soil->Bedrock>.72) return r;
    r.Soil=true;
    r.Rock=soil->Bedrock;
    const auto h=Grass::Habitat(f,x,y,z,r.Grade,soil->Moisture);
    if constexpr (Run==Mode::Inspect) r.Tufts=Coast::Ramp(-.54,.38,f.Noise(x+2.*f.Noise(x,y,13.,14132),y,2.4,14133));
    r.Woods=h.Woods;
    const double base=cover*.52*h.Cover;
    const double gap=Run==Mode::Original ? 0. : Sward::Gap(f,x,y,z,r.Grade,soil->Moisture,bend,cover,base,roll);

    r.Before=roll<1.26*base;
    r.After=roll<1.26*(base+gap);
    if constexpr (Run==Mode::Inspect)
    {
        assert(!r.After || roll<bound);
        assert(gap>=0. && gap<=.10*cover*.52+1.e-12 && 1.26*(base+gap)<=bound);
        if (r.Grade>=.64) assert(gap==0.);
    }
    else if (!r.After) return r;
    // Read even rejected sites here to diagnose actual shade at the gaps.
    // Production retains both early outs and uses base on a missing sample.
    const auto ground=canopy.At(w,x,y);
    assert(ground);
    const auto site=Grass::Swale(f,x,y,*ground);
    r.Shade=ground->Shade;
    const double extra=Sward::Lit(gap,r.Shade,site.Stature);

    r.Was=roll<base*site.Density;
    r.Now=roll<(base+extra)*site.Density;
    if constexpr (Run==Mode::Inspect)
    {
        assert(extra>=0. && extra<=gap && site.Density<=1.26);
        assert(!r.Was || (r.Before && r.Now));
        assert(!r.Now || r.After);
        assert(r.Was || !r.Now || (r.Shade<.35 && site.Stature>.6 && r.Grade<.64));
    }
    return r;
}

struct Stats
{
    int N{},Soil{},Refined{},Before{},After{},Was{},Now{};
    double MaxGrade{},MaxRock{},Shade{},Tufts{},Woods{};
};
void Study(W::World& w,const Trial* trial)
{
    const auto owner=std::make_unique<InitialFloor>(w,true);
    W::Canopy c;
    for (const auto& t:owner->Parents) assert(c.Add(t));
    assert(c.Freeze(w));
    printf("canopy=%016llx\n",static_cast<unsigned long long>(c.Snapshot()));
    if (trial)
    {
        assert(owner->Identity==0x9d1649c3ad0c67aaull);
        // Fast math is an independent diagnostic, never a live ticket.
#ifdef BIOSPHERE_FAST_STUDY
        assert(c.Snapshot()==0xafdb25cc8aec62d1ull);
#else
        assert(c.Snapshot()==0x4582a3e09e605875ull);
#endif
    }
    constexpr int width=192,height=96;
    std::vector<Cell> rows(width*height);
    const auto at=[&](int i,int j)->Cell& {return rows.at((j+48)*width+i+48);};
    for (int j=-48;j<48;++j) for (int i=-48;i<144;++i)
        at(i,j)=Sample(*owner,w,trial,c,i,j);
    // One timed pass per version over the same 128 tiles. Alternate which
    // goes first. Compare accepted cells, including early outs, to the full
    // diagnostic pass. No UE mesh uploads, stone fitting or seating timed.
    std::vector<double> oldTime,newTime;
    std::uint64_t oldMask=0,newMask=0;
    for (const auto& r:rows)
    {
        oldMask=oldMask*1099511628211ull+r.Was;
        newMask=newMask*1099511628211ull+r.Now;
    }
    const auto timed=[&]<Mode run>(int u,int v,std::vector<double>& times){
        std::array<bool,144> results;
        const auto start=Clock::now();
        for (int k=0;k<144;++k)
            results[k]=Sample<run>(*owner,w,trial,c,12*u+k%12,12*v+k/12).Now;
        times.push_back(Milliseconds(start)*1000.);
        for (int k=0;k<144;++k)
        {
            const auto& r=at(12*u+k%12,12*v+k/12);
            assert(results[k]==(run==Mode::Original ? r.Was : r.Now));
        }
    };
    int peak=0,reads=0;
    for (int v=3;v>=-4;--v) for (int u=11;u>=-4;--u)
    {
        if ((u+v)%2) timed.template operator()<Mode::Original>(u,v,oldTime);
        timed.template operator()<Mode::Interleaved>(u,v,newTime);
        if (!((u+v)%2)) timed.template operator()<Mode::Original>(u,v,oldTime);
        int delta=0,lookups=0;
        for (int j=12*v+11;j>=12*v;--j) for (int i=12*u+11;i>=12*u;--i)
        {
            const auto r=Sample(*owner,w,trial,c,i,j);
            assert(r==at(i,j));
            delta+=r.Now-r.Was;
            lookups+=r.After-r.Before;
        }
        peak=std::max(peak,delta);
        reads=std::max(reads,lookups);
    }
    printf("seed=%u max additional roots/reads per tile=%d/%d\n",w.Field.Seed,peak,reads);
    std::sort(oldTime.begin(),oldTime.end());
    std::sort(newTime.begin(),newTime.end());
    printf("masks=%016llx/%016llx p50/p95 us per tile %.2f/%.2f -> %.2f/%.2f\n",
           (unsigned long long)oldMask,(unsigned long long)newMask,
           oldTime[63],oldTime[121],newTime[63],newTime[121]);
    const auto count=[&](int x,int end,int y,int top)
    {
        Stats a;
        for (int j=y;j<top;++j) for (int i=x;i<end;++i)
        {
            const auto r=at(i,j);
            ++a.N;
            a.Soil+=r.Soil;
            a.Refined+=r.Refined;
            a.Before+=r.Before;
            a.After+=r.After;
            a.Was+=r.Was;
            a.Now+=r.Now;
            a.MaxGrade=std::max(a.MaxGrade,r.Grade);
            a.MaxRock=std::max(a.MaxRock,r.Rock);
            a.Shade=std::max(a.Shade,r.Shade);
            a.Tufts+=r.Tufts;
            a.Woods+=r.Woods;
        }
        printf("[%d,%d) [%d,%d) cells=%d soil=%d fine=%d reads=%d->%d roots=%d->%d\n",
               x,end,y,top,a.N,a.Soil,a.Refined,a.Before,a.After,a.Was,a.Now);
        return a;
    };
    count(-48,144,-48,48);
    count(36,72,-12,12);
    if (!trial) return;
    for (int i=3;i<=5;++i)
    {
        count(12*i,12*i+12,-12,0);
        count(12*i,12*i+12,0,12);
    }
    const auto a=count(47,52,1,5);
    printf("max grade/rock/shade %.4f %.4f %.4f mean tufts/woods %.4f %.4f\n",
           a.MaxGrade,a.MaxRock,a.Shade,a.Tufts/a.N,a.Woods/a.N);
    assert(a.Soil==20 && !a.Refined && a.MaxGrade<.22 && a.MaxRock<.41 && !a.Shade);
    assert(a.Before==3 && !a.Was && a.Now==3);
    // Locate the two isolated plants in the original shot. No new centre
    // may enter either herb's swept disc in this regression window.
    int sedges=0;
    double margin=100.;
    for (const auto& herb:owner->Captured)
    {
        if (herb.Code!=515 || herb.X<47 || herb.X>=52 || herb.Y<1 || herb.Y>=5) continue;
        ++sedges;
        const double radius=herb.Size*Living::Vale::Forms[herb.Code-501].TiltedRadiusM;
        for (int j=0;j<6;++j) for (int i=46;i<53;++i)
        {
            if (at(i,j).Was || !at(i,j).Now) continue;
            const auto [x,y,bend]=Centre(w.Field,i,j);
            margin=std::min(margin,std::hypot(x-herb.X,y-herb.Y)-radius);
        }
    }
    printf("BronzeDrop=%d closest new centre outside sweep by %.4f m\n",sedges,margin);
    assert(sedges==2 && margin>.7 && margin<100.);
    const auto lower=count(56,60,1,10);
    assert(lower.Was==10 && lower.Now==11);
    const auto cliff=count(42,60,12,16);
    assert(!cliff.Was && !cliff.Now);
}
}
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    auto arete=V::Aretes::Generate({204,512.,84.});
    const auto trial=Stage(arete);
    Study(arete,trial.get());
    auto corries=V::Corries::Generate({232,512.,84.});
    Study(corries,nullptr);
}
