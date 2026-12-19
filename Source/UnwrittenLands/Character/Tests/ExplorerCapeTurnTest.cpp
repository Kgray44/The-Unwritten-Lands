// Standalone C++17. Exercise display-only frames, repeated sudden reversals
// and the ordinary fixed-step solver without driving a character.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <cstdio>
#include <cstring>

namespace
{
using namespace ExplorerDrape;
void Reverse(float wet,bool pack)
{
    Cloth cloth;
    Frame f;
    Tunic shirt;
    shirt.Clear();
    for (int i=-10;i<=10;++i) shirt.Include(-17.f,float(i*2),-19.f,false);
    shirt.Finish();
    f.Shirt=&shirt;
    f.Pack=pack;
    f.Floor=-140;
    cloth.Fit(112.f,83.f,wet);
    for (int i=0;i<200;++i) cloth.Advance(f,i==0);
    const int end=Cloth::N-Cloth::W/2-1;
    const Point rest=cloth.Position[end];
    const float moisture=cloth.Moisture[end];
    const auto before=cloth.Position,history=cloth.Previous;
    Cloth::Grid shown;
    const float angle=.067f;
    Frame render=f;
    render.Sleeves[0].Fit({-12,-23,-5},{-22,-26,-29},10.f);
    cloth.BetweenSteps(render,shown,angle,{.08f,-.04f,0.f},.45f);
    for (int k=Cloth::W;k<Cloth::N;++k)
        assert(shown[k].x<=render.Sleeves[0].Clearance(shown[k],1000.f)+.01f);
    assert(!std::memcmp(before.data(),cloth.Position.data(),sizeof(before)));
    assert(!std::memcmp(history.data(),cloth.Previous.data(),sizeof(history)));
    const Point submitted=shown[end].Turn(std::cos(angle),-std::sin(angle));
    const float lag=std::sqrt((submitted-before[end]).Square());
    const float rigid=std::sqrt((before[end].Turn(std::cos(angle),-std::sin(angle))-before[end]).Square());
    assert(rigid>.2f && lag<rigid);
    double pending=0.;
    assert(Cloth::SplitTurn(pending,179.,0.,false,false)==179.);
    const double total=Cloth::SplitTurn(pending,179.,.25,true,false);
    assert(total==358. && pending==44.75);
    Cloth::Passage split(float((total-pending)*.01745329252),{.1f,-.2f,0.f});
    assert(split.Count>=21);
    assert(Cloth::SplitTurn(pending,0.,0.,true,false)==44.75 && pending==0.);
    float peak=0.f;
    for (int j=0;j<4;++j)
    {
        const float turn=(j%2 ? -1.f : 1.f)*3.12414f;
        f.YawRate=turn/Cloth::Step;
        const Point old=cloth.Position[end];
        const Point stretch{-80.f,0.f,-101.f};
        const Point carried=Cloth::Passage(turn,{}).Carry(stretch,f,f.SleeveBack(),101.f);
        const float motion=(carried.Turn(std::cos(turn),-std::sin(turn))-stretch).Square();
        const float following=(stretch.Turn(std::cos(turn),-std::sin(turn))-stretch).Square();
        assert(motion<.90f*following);
        cloth.Advance(f);
        const Point after=cloth.Position[end].Turn(std::cos(turn),-std::sin(turn));
        if (!j) assert((cloth.Position[end]-old).Square()>4.f);
        peak=std::max(peak,std::sqrt((after-old).Square()));
        assert(cloth.FreeTurn>.9f && cloth.Moisture[end]==moisture);
        for (int k=Cloth::W;k<Cloth::N;++k)
        {
            const Point p=cloth.Position[k];
            assert(std::isfinite(p.Square()) && p.z>=f.Floor+1.99f);
            assert(p.x<=f.BackLimit(p.y,p.z)+.01f);
        }
        f.YawRate=0.f;
        for (int i=0;i<12;++i) cloth.Advance(f);
    }
    for (int i=0;i<540;++i) cloth.Advance(f);
    assert(cloth.FreeTurn==0.f);
    const float drift=std::sqrt((cloth.Position[end]-rest).Square());
    assert(std::isfinite(peak) && drift<6.f);
    std::printf("wet=%.1f pack=%d freeStep=%.3f rigidStep=%.3f peak=%.3f recovery=%.3f\n",
        wet,int(pack),lag,rigid,peak,drift);
}
}

int main()
{
    for (float wet:{0.f,1.f}) for (bool pack:{false,true}) Reverse(wet,pack);
    return 0;
}
#endif
