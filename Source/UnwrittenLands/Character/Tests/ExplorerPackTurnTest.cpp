// C++17. Exercise a pack arriving on a rendered frame with no cloth step.
// Compare against the same contact projected before a physical solve.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace ExplorerDrape;
    constexpr int Hem=Cloth::N-Cloth::W/2-1;
    int missed=0,loaded=0;
    float peak=0.f,settled=0.f,maxGap=0.f,physical=0.f,presented=0.f,arrival=0.f;
    for (float direction:{-1.f,1.f})
    for (float wet:{0.f,.9f})
    for (bool crouch:{false,true})
    {
        Cloth sheet;
        sheet.Fit(112.f,83.f,wet);
        Frame f;
        for (int i=0;i<360;++i) sheet.Advance(f,i==0);
        const Point still=sheet.Position[Hem];
        Cloth control=sheet;
        f.Wind={90.f,350.f,0.f};
        for (int i=0;i<165;++i)
        {
            f.YawRate=i>=70 && i<115 ? direction*6.28f : 0.f;
            if (crouch)
            {
                f.Hips.x=-9.f;
                f.Floor=-108.f;
                for (int s=0;s<2;++s)
                {
                    f.Knees[s]={22.f,s ? 12.f : -12.f,-70.f};
                    f.Ankles[s]={-1.f,s ? 12.f : -12.f,-98.f};
                }
            }
            if (i==90)
            {
                f.Pack=true;
                const auto prior=sheet.Position;
                const float phase=sheet.TravelPhase;
                Cloth::Grid draw;
                // The first render can have a residual fraction of both the
                // turn and a step while the load is waiting for its first fit.
                for (float t:{.0005f,.004f,.008f})
                {
                    sheet.BetweenSteps(f,draw,f.YawRate*t,Point{125.f*t,15.f*t*direction,0.f});
                    for (int k=Cloth::W;k<Cloth::N;++k)
                    {
                        auto p=draw[k];
                        Cloth::Project(p,f,f.SleeveBack(),-sheet.Rest[k].z);
                        arrival=std::max(arrival,p.x-draw[k].x);
                    }
                }
                sheet.BetweenSteps(f,draw);
                assert(sheet.TravelPhase==phase);
                for (int k=0;k<Cloth::N;++k) assert((sheet.Position[k]-prior[k]).Square()==0.);
                sheet.FitPack(f);
                assert((sheet.Position[Hem]-prior[Hem]).Square()==0.);
                for (int k=Cloth::W;k<Cloth::N;++k)
                {
                    if (sheet.Position[k].x<=prior[k].x+.001f) continue;
                    ++loaded;
                    // Separation can change height or column. Measure
                    // penetration at the actual final position.
                    auto projected=draw[k];
                    Cloth::Project(projected,f,f.SleeveBack(),-sheet.Rest[k].z);
                    const float gap=projected.x-draw[k].x;
                    maxGap=std::max(maxGap,gap);
                    if (gap>.01f) ++missed;
                }
            }
            if (i==111) { f.Pack=false; sheet.FitPack(f); }
            Frame unloaded=f;
            unloaded.Pack=false;
            control.Advance(unloaded);
            const auto old=sheet.Position[Hem];
            sheet.Advance(f);
            if (f.Pack)
            {
                Cloth::Grid blended;
                sheet.BetweenSteps(f,blended,f.YawRate*.005f);
                auto gap=[&](Point p,int k)
                {
                    const float x=p.x;
                    Cloth::Project(p,f,f.SleeveBack(),-sheet.Rest[k].z);
                    return p.x-x;
                };
                for (int k=Cloth::W;k<Cloth::N;++k)
                {
                    physical=std::max(physical,gap(sheet.Position[k],k));
                    presented=std::max(presented,gap(blended[k],k));
                }
            }
            peak=std::max(peak,std::sqrt((sheet.Position[Hem]-old).Square()));
        }
        f={};
        for (int i=0;i<720;++i) { sheet.Advance(f); control.Advance(f); }
        const auto delta=sheet.Position[Hem]-still;
        std::printf("residual_xyz %.3f %.3f %.3f control_error %.3f loaded_minus_control %.3f ",
            delta.x,delta.y,delta.z,std::sqrt((control.Position[Hem]-still).Square()),
            std::sqrt((sheet.Position[Hem]-control.Position[Hem]).Square()));
        const Point rest=sheet.Position[Hem];
        float speed=0.f;
        for (int i=0;i<90;++i)
        {
            const Point before=sheet.Position[Hem];
            sheet.Advance(f);
            speed=std::max(speed,std::sqrt((sheet.Position[Hem]-before).Square()));
        }
        std::printf("direction %.0f wet %.1f crouch %d original_delta %.3f last_second_delta %.3f step %.3f\n",
            direction,wet,int(crouch),std::sqrt((rest-still).Square()),std::sqrt((sheet.Position[Hem]-rest).Square()),speed);
        settled=std::max(settled,std::sqrt((rest-still).Square()));
    }
    std::printf("turns=8 loaded=%d missed=%d pack_delta_cm=%.4f peak_hem_cm=%.4f calm_delta_cm=%.4f\n",
        loaded,missed,maxGap,peak,settled);
    std::printf("max_pack_residual_cm on_step=%.4f between_steps=%.4f moving_equip=%.4f\n",physical,presented,arrival);
    std::fflush(stdout);
    assert(loaded>0 && !missed && peak<30.f && settled<2.);
    assert(physical<=.01f && presented<=.01f && arrival<=.01f);
}
#endif
