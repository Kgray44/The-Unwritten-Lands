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
// Build this same file with EXPLORER_CAPE_REFERENCE beside the 143
// control header to compare the fixed-step trace. Keep assertions enabled.
// Ordinary RQ01 motion, separate from an instantaneous 179 degree cut.
// The default movement cap is 640 degrees/s. In 145 that disabled the
// width and fold constraints completely throughout this reversal.
void RunOut(float wet,bool pack,float direction=1.f)
{
    Cloth sheet;
    Frame f;
    f.Pack=pack;
    f.Wind={0.f,360.f,0.f};
    f.Gust=.45f;
    sheet.Fit(112.f,83.f,wet);
    const float rad=3.14159265f/180.f;
    float yaw=0.f;
    float peak=0.f;
    double turnEnergy=0.;
    float panelPeak=0.f;
    int worstStep=-1,worstVertex=-1;
    auto last=sheet.Position;
#if !defined(EXPLORER_CAPE_REFERENCE)
    Cloth::Grid from{},displayed{},lastDisplay{};
    float displayPeak=0.f,displayRight=0.f;
#endif
    for (int i=0;i<784;++i)
    {
        const float degrees=i>=216 && i<242 ? std::min(640.f*Cloth::Step,180.f-yaw) : 0.f;
        yaw+=degrees;
        const float turn=direction*degrees*rad;
        f.YawRate=turn/Cloth::Step;
        f.Wind=Point{0.f,360.f,0.f}.Turn(std::cos(yaw*rad),std::sin(direction*yaw*rad));
        // Brake through zero and retrace the same world line. Turning a
        // constant forward speed with the shoulders would trace a U-turn.
        const float speed=i<144 ? 0.f : i<180 ? 760.f*float(i-144)/36.f :
            i<216 ? 760.f : i<242 ? 760.f*(1.f-2.f*float(i-216)/25.f) :
            i<324 ? -760.f : i<360 ? -760.f*float(360-i)/36.f : 0.f;
        const float c=std::cos(yaw*rad), s=std::sin(direction*yaw*rad);
        f.Velocity=Point{speed,0.f,0.f}.Turn(c,s);
        const float run=std::clamp((std::abs(speed)-250.f)/400.f,0.f,1.f);
        f.AcrossRun=Point{0.f,std::copysign(run*run*(3.f-2.f*run),speed),0.f}.Turn(c,s);
#if defined(EXPLORER_CAPE_REFERENCE)
        sheet.Advance(f,i==0);
#else
        sheet.Advance(f,i==0,{},&from);
        if (i>=215 && i<=242)
        {
            // At 90 Hz the residual is zero. As in Display, interpolate
            // from the completed snapshot and reproject the live contacts.
            sheet.BetweenSteps(f,displayed,0.f,{},0.f,&from);
            if (i>215)
                for (int k=Cloth::W;k<Cloth::N;++k)
                {
                    const Point start=lastDisplay[k].Turn(std::cos(turn),std::sin(turn));
                    const float distance=std::sqrt((displayed[k]+f.Velocity*Cloth::Step-start).Square());
                    assert(std::isfinite(distance));
                    displayPeak=std::max(displayPeak,distance);
                    if (k==Cloth::N-1) displayRight=std::max(displayRight,distance);
                }
            lastDisplay=displayed;
        }
#endif
        const auto& points=sheet.Position;
        for (int k=Cloth::W;k<Cloth::N;++k)
        {
            const auto p=points[k];
            assert(std::isfinite(p.Square()));
            assert(Cloth::Height(points[k-Cloth::W])-Cloth::Height(p)>.55f);
            if (k%Cloth::W) assert(p.y>points[k-1].y);
            if (i>=216 && i<242)
            {
                const Point prior=last[k].Turn(std::cos(turn),std::sin(turn));
                const float distance=std::sqrt((p+f.Velocity*Cloth::Step-prior).Square());
                if (distance>panelPeak)
                {
                    panelPeak=distance;
                    worstStep=i;
                    worstVertex=k;
                }
            }
        }
        const Point current=points.back();
        const Point start=last.back().Turn(std::cos(turn),std::sin(turn));
        const float step=std::sqrt((current+f.Velocity*Cloth::Step-start).Square());
        if (i>=216 && i<242)
        {
            peak=std::max(peak,step);
            turnEnergy+=step*step;
        }
        last=points;
        if (i==241) assert(std::abs(yaw-180.f)<.01f);
    }
    assert(peak>0.f && std::isfinite(peak));
    std::printf("HemRight turn peak %.6f rms %.6f cm/step wet %.1f pack %d\n",
        peak,std::sqrt(turnEnergy/26.),wet,int(pack));
    std::printf("direction %.0f panel %.6f vertex %d step %d\n",direction,panelPeak,worstVertex,worstStep);
#if !defined(EXPLORER_CAPE_REFERENCE)
    std::printf("display panel %.6f HemRight %.6f cm/step\n",displayPeak,displayRight);
    // Regression guard on this route. Do not cap simulated motion to pass.
    if (!pack)
    {
        assert(peak<30.f && panelPeak<32.f);
        assert(displayRight<32.f && displayPeak<32.f);
    }
#endif
}

#if !defined(EXPLORER_CAPE_REFERENCE)
void RenderClock()
{
    Cloth cloth;
    Frame f;
    f.Aerodynamics=false;
    cloth.Fit(112.f,83.f,0.f);
    const int hem=Cloth::N-Cloth::W/2-1;
    // Unobstructed hem. The previous and current solution are expressed
    // in the same basis, half a centimetre apart along the run.
    Cloth::Grid from=cloth.Position, shown;
    from[hem].x-=.5f;
    const Point current=cloth.Position[hem];
    for (int rate:{24,60,90,120,144,240})
    for (int frame=0;frame<=rate;++frame)
    {
        const float phase=float((frame*90)%rate)/float(rate);
        const Point travel{760.f*phase*Cloth::Step,0.f,0.f};
        cloth.BetweenSteps(f,shown,0.f,travel,phase,&from);
        const Point expected=from[hem]+(current-from[hem])*phase;
        assert((shown[hem]+travel-expected).Square()<1.e-6f);
        assert((shown[Cloth::W/2]-cloth.Position[Cloth::W/2]).Square()<1.e-6f);
    }
    // Verify the actual snapshot uses destination coordinates, including
    // the portion of anchor displacement beyond the air speed input.
    f.YawRate=3.f;
    f.Velocity={350.f,70.f,0.f};
    const Point extra{.5f,.1f,0.f};
    cloth.Advance(f,false,extra,&from);
    const float angle=f.YawRate*Cloth::Step;
    const Point carried=current.Turn(std::cos(angle),std::sin(angle))-f.Velocity*Cloth::Step-extra;
    assert((from[hem]-carried).Square()<1.e-6f);
}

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
    const Point drift{.08f,-.04f,0.f};
    cloth.BetweenSteps(render,shown,angle,drift,.45f,&before);
    // A collision correction in the previous solve must not invent a
    // second surface on a render with the same pose and anchor.
    for (int k=Cloth::W;k<Cloth::N;++k)
        cloth.Previous[k]=cloth.Position[k]+Point{-16.f,11.f,-8.f};
    Cloth::Grid repeated;
    cloth.BetweenSteps(render,repeated,angle,drift,.45f,&before);
    assert(!std::memcmp(shown.data(),repeated.data(),sizeof(shown)));
    cloth.Previous=history;
    for (int k=Cloth::W;k<Cloth::N;++k)
        assert(shown[k].x<=render.Sleeves[0].Clearance(shown[k],1000.f)+.01f);
    assert(!std::memcmp(before.data(),cloth.Position.data(),sizeof(before)));
    assert(!std::memcmp(history.data(),cloth.Previous.data(),sizeof(history)));
    const Point submitted=(shown[end]+drift).Turn(std::cos(angle),-std::sin(angle));
    const float lag=std::sqrt((submitted-before[end]).Square());
    const float rigid=std::sqrt((before[end].Turn(std::cos(angle),-std::sin(angle))-before[end]).Square());
    assert(rigid>.2f && lag<rigid);
    cloth.BetweenSteps(render,shown);
    for (int k=Cloth::W;k<Cloth::N;++k)
        assert(shown[k].x<=render.Sleeves[0].Clearance(shown[k],1000.f)+.01f);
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
        assert(cloth.Moisture[end]==moisture);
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
    const float restDrift=std::sqrt((cloth.Position[end]-rest).Square());
    assert(std::isfinite(peak) && restDrift<6.f);
    std::printf("wet=%.1f pack=%d freeStep=%.3f rigidStep=%.3f peak=%.3f recovery=%.3f\n",
        wet,int(pack),lag,rigid,peak,restDrift);
}
#endif
}

int main()
{
#if !defined(EXPLORER_CAPE_REFERENCE)
    RenderClock();
#endif
    for (float wet:{0.f,1.f}) for (bool pack:{false,true})
    {
        RunOut(wet,pack);
        if (!pack) RunOut(wet,false,-1.f);
#if !defined(EXPLORER_CAPE_REFERENCE)
        Reverse(wet,pack);
#endif
    }
    return 0;
}
#endif
