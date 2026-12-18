#include "../../Source/UnwrittenLands/Camera/GazeSeat.h"
#include <cassert>
#include <limits>
#include <cstdio>

using namespace FreeGaze;
int main()
{
    assert(GlanceYaw(32.,std::numeric_limits<double>::quiet_NaN())==0.);
    for (int Rate : {24,30,60,90,120,165})
    {
        for (const double Sign : {-1.,1.})
        {
            double Yaw=0.,Pitch=0.;
            const double Dt=1./Rate;
            for (int Tick=0;Tick<Rate;++Tick)
            {
                const double Old=Yaw;
                const double Input=Sign*160.*Dt;
                Yaw=GlanceYaw(Yaw,Input);
                assert(Sign*(Yaw-Old)>=0. && std::abs(Yaw)<=82.);
                double Replay=Old;
                for (int i=0;i<6;++i) Replay=GlanceYaw(Replay,Input);
                assert(std::abs(GlanceYaw(Old,Input*6.)-Replay)<1.e-8);
            }
            assert(Yaw==82.*Sign && GlanceYaw(Yaw,-Sign*.5)==81.5*Sign);
            FBlend Eye,Glass;
            Eye.Advance(true,0.,0.,true);
            double Time=0.;
            while (Yaw!=0. && Time<1.)
            {
                const double Old=Yaw;
                AlignToEye(Yaw,Pitch,Eye,Dt,.4,14.,false);
                assert(std::abs(Yaw)<std::abs(Old) && Yaw*Sign>=0.);
                const double Step=LensTime(Dt,true,Eye.Weight(),Yaw,Pitch);
                AdvanceOptics(Glass,Eye,true,Step,.4,false);
                if (Yaw!=0.) assert(Glass.Weight()==0.);
                Time+=Dt;
            }
            assert(Time<.4 && Yaw==0.);
            Yaw=44.; Pitch=-30.;
            AlignToEye(Yaw,Pitch,Eye,Dt,.4,14.,true);
            assert(Yaw==0. && Pitch==0.);
            std::printf("glance rate=%d direction=%.0f release=%.3f s\n",Rate,Sign,Time);
        }
    }
}
