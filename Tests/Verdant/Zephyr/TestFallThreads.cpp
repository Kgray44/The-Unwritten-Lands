// Compile C++20 with assertions and Source/UnwrittenLands on the include path.
#include "Verdant/Zephyr/FallThreads.h"
#include <cassert>
#include <cstdio>

using Verdant::Zephyr::FallThreads::Profile;
int main()
{
    // Three recorded flight times plus the endpoints of the survey gate.
    for(double fall:{1.438398,1.379537,1.352928,std::sqrt(380./490.3325),std::sqrt(1200./490.3325)})
    for(unsigned layout:{0u,1u,0x12345678u,0x76543210u,0xffffffffu})
    {
        const Profile flow{layout};
        double minimum=1.,maximum=0.;
        int thin=0,dense=0,changed=0;
        for(int i=2;i<=54;++i)
        {
            const double u=i/56.;
            const double core=std::sin(43.*u+1.8*std::cos(17.*u));
            int previous=-1;
            for(int k=0;k<48;++k)
            for(int j=0;j<=24;++j)
            {
                const double t=j/24.,release=k/24.-t*fall;
                const auto packet=flow.Read(i,release);
                const auto later=flow.Read(i,(release+.875*fall)-.875*fall);
                assert(std::abs(packet.Thick-later.Thick)<1.e-12);
                assert(std::abs(packet.Drift-later.Drift)<1.e-12);
                assert(packet.Thick>=0. && packet.Thick<=1. && std::abs(packet.Drift)<=1.);
                const double pulse=std::sin(release*10.+u*23.)+.5*std::sin(release*19.-u*41.);
                const double edge=std::sin(67.*u+pulse+t*5.);
                const auto film=Profile::Shade(packet,t,core,edge,pulse);
                assert(film.Coverage>=.07999 && film.Coverage<=1.);
                assert(film.White>=.06 && film.White<=1.27);
                if(j<=10) assert(film.Coverage==1.);
                if(j!=18) continue;
                minimum=std::min(minimum,film.Coverage);
                maximum=std::max(maximum,film.Coverage);
                const int byte=int(std::round(film.Coverage*255.));
                thin+=int(byte<72);
                dense+=int(byte>180);
                changed+=int(k>0 && std::abs(previous-byte)>8);
                previous=byte;
            }
        }
        std::printf("T=%.6f key=%08x opacity=%.4f..%.4f thin=%d dense=%d changes=%d\n",
            fall,layout,minimum,maximum,thin,dense,changed);
        assert(thin>0 && dense>0 && changed>0);
    }
    for(double radius:{.02025,.042,.06498})
    {
        const double fall=1.352928;
        const auto density=[&](double seconds){
            return Verdant::Zephyr::FallThreads::Ease((fall-seconds)/radius);
        };
        assert(density(fall)==0.);
        assert(std::abs(density(fall-.5*radius)-.5)<1.e-12);
        assert(density(fall-1.01*radius)==1.);
        assert(density(fall-1.e-6)<1.e-8);
    }
    for(int hz:{24,60,120})
    for(int i=0;i<56;++i)
    {
        const Profile flow{unsigned(i*7109)};
        Profile::Launch launch;
        constexpr double period=1.352928+.30;
        const double phase=.4122+(i%22)*.61803398875;
        for(int n=0;n<=hz*2;++n)
        {
            const double age=n/double(hz);
            const double now=age+(n<hz ? 0. : period*7+.001);
            const double elapsed=std::fmod(now+phase*period,period)-.30;
            const auto live=flow.Read(i+.5,now-elapsed);
            const auto cached=launch.Sample(flow,i+.5,now-elapsed,phase,period);
            assert(std::abs(cached.Thick-live.Thick)<1.e-12);
            assert(std::abs(cached.Drift-live.Drift)<1.e-12);
            const auto packet=flow.Read(i+.5,2.+age-age);
            const auto start=flow.Read(i+.5,2.);
            assert(std::abs(packet.Thick-start.Thick)<1.e-12);
            assert(std::abs(packet.Drift-start.Drift)<1.e-12);
        }
    }
}
