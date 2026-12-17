// Standalone C++17. Compile with EXPLORER_TEST_MAIN. No engine or renderer.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace ExplorerDrape;
    constexpr int Hem=Cloth::N-Cloth::W/2-1;
    Cloth cloth;
    Frame f;
    auto run=[&](float moisture)
    {
        cloth.Fit(116,86,moisture);
        for(int i=0;i<450;++i) cloth.Advance(f);
        return cloth.Position[Hem];
    };
    const Point still=run(0);
    // A trailing wind must not drive the centred cloth through the tunic.
    for (int z=0;z<=26;++z)
    {
        Point p{15,0,f.Hips.z-z};
        Cloth::Project(p,f);
        assert(p.x<=f.Hips.x-25.f);
    }
    f.Wind={-940,420,0};
    f.Gust=f.HemGust=.55f;
    const Point dry=run(0);
    const Point soaked=run(1);
    std::printf("Hem calm %.2f wind %.2f wet %.2f crosswind %.2f vs %.2f\n",
        still.x,dry.x,soaked.x,dry.y,soaked.y);
    std::fflush(stdout);
    assert(dry.x+10<still.x && dry.x<soaked.x && dry.y>soaked.y && soaked.z<dry.z);
    f={};
    run(0);
    f.Sea=-89;
    cloth.Expose(f,2.);
    assert(cloth.Moisture[Hem]>.98f && cloth.Moisture[0]==0);
    f.Sea=-300;
    f.Rain=1;
    cloth.Expose(f,30.);
    assert(cloth.Moisture[0]>.88f);
    f.Rain=0;
    const float night=Evaporation(Sun(0,-8,.01f,0),5);
    const float noon=Evaporation(Sun(8,32,.01f,0),5);
    const float partial=Evaporation(Sun(8,32,.2f,0),5);
    assert(noon>partial && partial>night && night>Evaporation(0,1));
    f.Dry=noon;
    cloth.Expose(f,60.);
    assert(cloth.Moisture[Hem]<.06f);
    float peak=0;
    for(int i=0;i<1800;++i)
    {
        f.Wind={i%300<150 ? -2300.f : 2300.f,910.f,0};
        f.Gust=1;
        f.Velocity={i%180<90 ? 760.f : -760.f,0,i%80<40 ? -550.f : 550.f};
        f.YawRate=i%240<120 ? 11.f : -11.f;
        f.Floor=-115;
        f.Sea=i%120<60 ? -80.f : -300.f;
        f.Pack=i>900;
        f.Ankles[0].x=std::sin(i*.14f)*46;
        if (i%9==0) cloth.Expose(f,.1);
        cloth.Advance(f);
        for(int k=Cloth::W;k<Cloth::N;++k)
        {
            const Point p=cloth.Position[k];
            assert(std::isfinite(p.Square()) && p.z>=-113.01 && p.x<=.01);
            assert(p.z<cloth.Position[k%Cloth::W].z);
            if (k==Hem) assert(p.z < -33.f);
            peak=std::max(peak,p.Square());
        }
    }
    std::printf("Peak distance %.2f cm\n",std::sqrt(peak));
    std::fflush(stdout);
    assert(peak<170*170);
    f={};
    for(int i=0;i<540;++i) cloth.Advance(f);
    const Point settled=cloth.Position[Hem]-still;
    std::printf("Settlement difference x %.2f y %.2f z %.2f\n",settled.x,settled.y,settled.z);
    std::fflush(stdout);
    assert(settled.Square()<4.f);
    cloth.Reset();
    assert(cloth.Position[Hem].x==cloth.Rest[Hem].x);
    std::puts("PASS");
}
#endif
