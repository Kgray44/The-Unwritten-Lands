// Exercise only the CPU coordinate step that precedes selection in Rainfall.cpp.
// Synthetic cameras and drops. No renderer, terrain actor or gameplay RNG access.
#include "../../../Source/UnwrittenLands/CoastRain.h"
#include "RainTrial.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string_view>
#include <vector>

#ifdef NDEBUG
#error Assertions required for this probe
#endif
#ifdef RAIN_EXPECT_ACTIVE
static_assert(RainTrial::Enabled == bool(RAIN_EXPECT_ACTIVE));
#endif

namespace
{
using Vec = std::array<double,3>;
struct Drop { Vec P; float Terminal, Carry, Size, Opacity; };
struct View { Vec Eye, Forward, Anchor, Drift; double OuterCos2; float Dt; };
constexpr int Count=7200;
constexpr double Radius=1080.;
constexpr double Rad=3.14159265358979323846/180.;

bool Same(double A,double B)
{
    return std::bit_cast<std::uint64_t>(A)==std::bit_cast<std::uint64_t>(B);
}

void Edges()
{
    int Tests=0, Mismatches=0, RainMismatches=0;
    for (double R : {1.,15.,128.,1080.,4096.})
    for (double C : {-10000000.,-98765.375,-1080.,-0.,0.,1.,1080.,98765.375,10000000.})
    for (int I=-16; I<=16; ++I)
    {
        const double Edge=C+(2*I-1)*R;
        for (double P : {std::nextafter(Edge,-std::numeric_limits<double>::infinity()), Edge,
                         std::nextafter(Edge,std::numeric_limits<double>::infinity()),-0.,0.,C})
        {
            const auto A=Coast::NearEye(P,C,R), B=RainTrial::NearEye(P,C,R);
            if (!Same(A,B))
            {
                if (Mismatches<4 || (R==1080. && RainMismatches<2))
                    std::fprintf(stderr,"edge r=%.1f eye=%.17g p=%.17g control=%.17g trial=%.17g\n",R,C,P,A,B);
                ++Mismatches;
                RainMismatches+=R==1080.;
            }
            assert(Same(Coast::NearEye(P,C,R),RainTrial::NearEye(P,C,R)));
            ++Tests;
        }
    }
    std::printf("edge_checks=%d mismatches=%d rain_mismatches=%d\n",Tests,Mismatches,RainMismatches);
    assert(!Mismatches);
}

std::vector<Drop> Start()
{
    std::vector<Drop> Scene;
    Scene.reserve(Count);
    // Independent deterministic positions with the production distribution.
    std::uint32_t State=18859;
    auto Rand=[&](){State=Coast::Scramble(State+0x9e3779b9U); return float(State>>8)/16777216.f;};
    for (int I=0; I<Count; ++I)
    {
        const float Size=Rand();
        const Vec P={(2.*Rand()-1.)*Radius,(2.*Rand()-1.)*Radius,(2.*Rand()-1.)*Radius+170.};
        Scene.push_back({P,500.f+Size*410.f,.42f+.43f*Rand(),.44f+.68f*Size,.29f+.43f*Rand()});
    }
    return Scene;
}

std::vector<View> Route(int Rate,bool Cut)
{
    std::vector<View> Path;
    constexpr float Steps[]={1.f/165,1.f/60,1.f/30,1.f/120,.073f,.009f,.011f,.016f};
    double Time=0.;
    while (Time<4.-1.e-6)
    {
        float Dt=Rate ? 1.f/Rate : Steps[Path.size()%std::size(Steps)];
        if (Time+Dt>4.) Dt=float(4.-Time);
        Time+=Dt;
        const double Shift=Cut && int(Time*4)%2 ? 34000. : 0.;
        const double Yaw=Rad*(Time*46.+33.*std::sin(Time*.73)+(Cut ? (int(Time*4)%2)*180. : 0.));
        const double Pitch=Rad*(Cut ? -42. : -10.);
        const double Half=std::clamp(45.+11.+23.*std::sin(Time*2.),43.,75.);
        const double Cos=std::cos((Half+7.)*Rad);
        const Vec Eye={760.*Time+Shift,80.*std::sin(Time)-Shift*.5,170.+Shift*.1};
        const Vec Forward={std::cos(Yaw)*std::cos(Pitch),std::sin(Yaw)*std::cos(Pitch),std::sin(Pitch)};
        const float Gust=Coast::Air(float(Eye[0]*.01),float(Eye[1]*.01),float(Time-.15)).Front;
        const Vec Drift={16.5*(55.+45.*Gust),6.4*(55.+45.*Gust),0.};
        Vec Anchor{};
        for (int D=0; D<3; ++D) Anchor[D]=Eye[D]+200.*Forward[D];
        Path.push_back({Eye,Forward,Anchor,Drift,Cos*Cos,Dt});
        assert(Path.size()<=700);
    }
    return Path;
}

template<bool Trial>
inline void Step(Drop& Item,const View& V)
{
    for (int D=0; D<3; ++D)
    {
        const double Velocity=V.Drift[D]*Item.Carry-(D==2 ? Item.Terminal : 0.);
        const double Value=Item.P[D]+Velocity*V.Dt;
        Item.P[D]=Trial ? RainTrial::NearEye(Value,V.Anchor[D],Radius) :
                          Coast::NearEye(Value,V.Anchor[D],Radius);
    }
}

unsigned Candidate(const Drop& Item,const View& V)
{
    // Same early gates before FloorAt. A contact here is only a crossing of
    // a synthetic flat plane. It is not a real water query or splash count.
    double Along=0., R2=0., Distance2=0.;
    for (int D=0; D<3; ++D)
    {
        const double Offset=Item.P[D]-V.Eye[D];
        Along+=Offset*V.Forward[D];
        R2+=Offset*Offset;
        const double Local=Item.P[D]-V.Anchor[D];
        Distance2+=Local*Local;
    }
    if (Along<65.) return 0;
    const bool InCone=Along*Along>V.OuterCos2*R2;
    if ((!InCone && R2>=820.*820.) || Distance2>=Radius*Radius) return 0;
    if (Item.P[2]<=0.) return R2<820.*820. && Item.P[2]+double(Item.Terminal)*V.Dt>0. ? 2 : 0;
    return InCone ? 1 : 0;
}

void Validate(const std::vector<View>& Path,int Rate,bool Cut)
{
    auto A=Start(), B=A;
    std::uint64_t Interior=0, Above=0, Crossing=0;
    for (const auto& V : Path)
    for (int I=0; I<Count; ++I)
    {
        for (int D=0; D<3; ++D)
        {
            const double Velocity=V.Drift[D]*A[I].Carry-(D==2 ? A[I].Terminal : 0.);
            const double Offset=A[I].P[D]+Velocity*V.Dt-V.Anchor[D]+Radius;
            Interior+=Offset>=0. && Offset<2.*Radius;
        }
        Step<false>(A[I],V);
        Step<true>(B[I],V);
        for (int D=0; D<3; ++D) assert(Same(A[I].P[D],B[I].P[D]));
        const auto Choice=Candidate(A[I],V);
        assert(Choice==Candidate(B[I],V));
        Above+=Choice==1;
        Crossing+=Choice==2;
    }
    assert(Above && Crossing);
    std::printf("hz=%d cuts=%d frames=%zu axes=%zu inside=%llu above=%llu crossing=%llu\n",
                Rate,int(Cut),Path.size(),Path.size()*Count*3,static_cast<unsigned long long>(Interior),
                static_cast<unsigned long long>(Above),static_cast<unsigned long long>(Crossing));
}

template<bool Trial>
double Measure(const std::vector<View>& Path,std::vector<Drop>& Scene)
{
    const auto Begin=std::chrono::steady_clock::now();
    for (const auto& V : Path)
        for (auto& Item : Scene) Step<Trial>(Item,V);
    const auto End=std::chrono::steady_clock::now();
    return std::chrono::duration<double,std::micro>(End-Begin).count()/Path.size();
}

void Timings(const std::vector<View>& Path,bool Cut)
{
    for (int I=-1; I<8; ++I)
    {
        auto A=Start(), B=A;
        double Original, Fast;
        if (I%2) {Fast=Measure<true>(Path,B); Original=Measure<false>(Path,A);}
        else {Original=Measure<false>(Path,A); Fast=Measure<true>(Path,B);}
        for (int J=0; J<Count; ++J)
            for (int D=0; D<3; ++D) assert(Same(A[J].P[D],B[J].P[D]));
        if (I>=0) std::printf("cuts=%d pair=%d control_us=%.4f trial_us=%.4f\n",int(Cut),I+1,Original,Fast);
    }
}
}

int main(int argc,char** argv)
{
    const bool Time=argc==2 && std::string_view(argv[1])=="--time";
    if (!Time && argc!=1) return 2;
    std::printf("trial_enabled=%d\n",int(RainTrial::Enabled));
    if (Time && !RainTrial::Enabled) return 3;
    Edges();
    for (bool Cut : {false,true})
    {
        for (int Rate : {30,60,120,165,0}) Validate(Route(Rate,Cut),Rate,Cut);
        if (Time) Timings(Route(60,Cut),Cut);
    }
    std::puts("PASS exact positions and ordered selection");
}
