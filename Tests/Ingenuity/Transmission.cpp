#include "../../Source/UnwrittenLands/Engineering/Transmission.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity;

namespace
{
void Check(bool Pass, int Line)
{
    if (Pass) return;
    std::fprintf(stderr,"Transmission failure on line %d\n",Line);
    std::exit(1);
}
#define CHECK(...) Check((__VA_ARGS__),__LINE__)
bool Near(double A,double B) { return std::abs(A-B)<1.e-10; }

void Workshop()
{
    constexpr double Mass=35., Radius=.1, Gravity=9.80665;
    for (const int Reduction : {3,6})
    {
        const auto& T=WinchTrain(Reduction==6);
        CHECK(T.Valid() && T.Inertia()==3. && T.Efficiency(DrumShaft)==.88);
        CHECK(T.Rotation(FlywheelShaft,6.)==6. && T.Rotation(GeneratorShaft,6.)==6.);
        CHECK(T.Rotation(GearShaft,6.)==-2. && Near(T.Rotation(DrumShaft,6.),-6./Reduction));
        const double Turn=1.5*Reduction/Radius;
        const double Torque=Mass*Gravity*Radius;
        const double Required=Mass*Gravity*1.5/.88;
        const std::array Loads={ShaftLoad{DrumShaft,Torque}};
        CHECK(Near(T.ReflectedInertia(DrumShaft,Mass*Radius*Radius),Mass*Radius*Radius/(Reduction*Reduction)));
        const auto Lift=T.Work(Turn,Required+1.e-8,Loads);
        CHECK(Lift.Valid && Near(Lift.InputNm,Torque/(Reduction*.88)) && Near(Lift.InputJ,Required));
        CHECK(Near(Lift.UsefulJ,Mass*Gravity*1.5) && Near(Lift.InputJ-Lift.UsefulJ,Lift.LossJ));
        const auto Stall=T.Work(0.,0.,Loads);
        CHECK(Stall.Valid && Stall.InputNm==Lift.InputNm && Stall.InputJ==0. && Stall.UsefulJ==0.);
        CHECK(!T.Work(Turn,Required-.01,Loads).Valid);
        std::printf("%d:1 input %.6f Nm %.6f J lift %.6f J loss %.6f J\n",
                    Reduction,Lift.InputNm,Lift.InputJ,Lift.UsefulJ,Lift.LossJ);
    }
}

void Branches()
{
    // Deliberately scrambled attachment order. One input also drives an
    // independent crossed belt with a speed increase and an opposing load.
    constexpr std::array Shafts={ShaftSpec{17,1.}, ShaftSpec{28,.2}, ShaftSpec{3,.01},
                                 ShaftSpec{7,.5}, ShaftSpec{9,.25}, ShaftSpec{12,.75}};
    std::array Edges={ShaftLink{7,28,Coupling::OpenBelt,100,200,.9},
                      ShaftLink{17,3,Coupling::CrossedBelt,200,100,.8},
                      ShaftLink{28,9,Coupling::Chain,16,32,.96},
                      ShaftLink{17,12,Coupling::Gear,18,54,.95},
                      ShaftLink{12,7,Coupling::Clutch}};
    const Transmission T(Shafts,Edges);
    CHECK(T.Valid() && Near(T.Ratio(9),-1./12.) && Near(T.Efficiency(9),.95*.9*.96));
    CHECK(T.Rotation(3,-4.)==8. && Near(T.Rotation(28,-12.),2.));
    const std::array Loads={ShaftLoad{9,24.},ShaftLoad{3,1.}};
    const auto W=T.Work(-.5,3.,Loads);
    CHECK(W.Valid && Near(W.UsefulJ,2.) && Near(W.InputJ,1./(.95*.9*.96)+1./.8));
    CHECK(Near(W.InputJ,.5*W.InputNm) && W.LossJ>0.);
    CHECK(!T.Work(-.5,1.5,Loads).Valid); // either alone fits, both together cannot
    CHECK(Near(T.Work(.5,3.,Loads).InputJ,W.InputJ));

    // With no drive, the energy of all rotors pays both branches until stop.
    // The last step uses only the travel available before zero speed.
    double Speed=4., Useful=0., Loss=0., Initial=.5*T.Inertia()*Speed*Speed;
    for (int I=0;I<600 && Speed>0.;++I)
    {
        double Sum=0.;
        for (const auto& S : Shafts)
        {
            const double Local=T.Rotation(S.Id,Speed);
            Sum+=.5*S.InertiaKgM2*Local*Local;
        }
        CHECK(Near(Sum,.5*T.Inertia()*Speed*Speed));
        const double Next=std::max(0.,Speed-W.InputNm/(60.*T.Inertia()));
        const double Remaining=.5*T.Inertia()*Next*Next;
        const double Turn=(Sum-Remaining)/W.InputNm;
        const auto Step=T.Work(Turn,Sum+1.e-12,Loads);
        CHECK(Step.Valid);
        Useful+=Step.UsefulJ;
        Loss+=Step.LossJ;
        Speed=Next;
    }
    CHECK(Speed==0. && Near(Initial,Useful+Loss) && Loss>0.);
    std::printf("Flywheel stop %.8f J delivered %.8f J dissipated %.8f J residual %.3g J\n",
                Initial,Useful,Loss,Initial-Useful-Loss);

    Edges.back().Engaged=false;
    const Transmission Open(Shafts,Edges);
    CHECK(Open.Valid() && Open.Connected(12) && !Open.Connected(7) && !Open.Connected(9));
    CHECK(Open.Rotation(9,12.)==0. && Open.ReflectedLoad(9,24.)==0. && Open.Inertia()<T.Inertia());
    CHECK(!Open.Work(1.,5.,Loads).Valid && Open.Work(1.,5.,std::array{Loads[1]}).Valid);
    CHECK(!Open.Work(1.,5.,std::array{ShaftLoad{0,0.}}).Valid);
}

void Rejections()
{
    CHECK(!Transmission({},{}).Valid());
    CHECK(!Transmission(std::array{ShaftSpec{1,0.}},{}).Valid());
    CHECK(!Transmission(std::array<ShaftSpec,17>{},std::array<ShaftLink,16>{}).Valid());
    std::array Shafts={ShaftSpec{1,1.},ShaftSpec{2,1.},ShaftSpec{3,1.}};
    const auto A=ShaftLink{1,2,Coupling::Shaft};
    const auto B=ShaftLink{2,3,Coupling::Gear,8,24};
    const double Nan=std::numeric_limits<double>::quiet_NaN();
    CHECK(!Transmission(Shafts,std::array{A}).Valid()); // missing output
    CHECK(!Transmission(Shafts,std::array{A,B,ShaftLink{3,1,Coupling::Shaft}}).Valid());
    CHECK(!Transmission(Shafts,std::array{B,ShaftLink{3,2,Coupling::Clutch,1,1,1.,false}}).Valid());
    for (const auto& Edge : {A,ShaftLink{3,3,Coupling::Shaft},ShaftLink{45,3,Coupling::Shaft},
             ShaftLink{1,3,Coupling::Chain,2,3},ShaftLink{2,3,Coupling::Gear,12,0},
             ShaftLink{2,3,Coupling::Shaft,1,2},ShaftLink{2,3,Coupling::Clutch,1,1,1.1},
             ShaftLink{2,3,Coupling::Shaft,1,1,1.,false},ShaftLink{2,3,Coupling::OpenBelt,1,10000},
             ShaftLink{2,3,Coupling::Shaft,1,1,Nan},ShaftLink{2,3,static_cast<Coupling>(97)}})
        CHECK(!Transmission(Shafts,std::array{A,Edge}).Valid());
    const Transmission T(Shafts,std::array{A,B});
    CHECK(T.Valid() && !T.Work(Nan,0.,{}).Valid && !T.Work(1.,Nan,{}).Valid);
    const auto Ideal=T.Work(-3.,5.,std::array{ShaftLoad{3,5.}});
    CHECK(Ideal.Valid && Near(Ideal.UsefulJ,5.) && Near(Ideal.LossJ,0.));
    CHECK(!T.Work(1.,1.,std::array<ShaftLoad,17>{}).Valid);
    CHECK(!T.Work(1.,100.,std::array{ShaftLoad{3,-1.}}).Valid);
    CHECK(!T.Work(1.,100.,std::array{ShaftLoad{3,Nan}}).Valid);
    Shafts[0].InertiaKgM2=Nan;
    CHECK(!Transmission(Shafts,std::array{A,B}).Valid());
    Shafts[0].InertiaKgM2=-1.;
    CHECK(!Transmission(Shafts,std::array{A,B}).Valid());
    Shafts[0]=Shafts[1];
    CHECK(!Transmission(Shafts,std::array{A,B}).Valid());
}

void Cost()
{
    std::array<ShaftSpec,16> Shafts{};
    std::array<ShaftLink,15> Edges{};
    std::array<ShaftLoad,8> Loads{};
    for (unsigned I=0; I<Shafts.size(); ++I)
    {
        Shafts[I]={I+1,.025};
        if (I) Edges[I-1]={(I+1)/2,I+1,Coupling::Gear,16,24,.98};
        if (I>=8) Loads[I-8]={I+1,2.};
    }
    const Transmission T(Shafts,Edges);
    CHECK(T.Valid());
    constexpr int Steps=60000;
    double Total=0.;
    const auto Start=std::chrono::steady_clock::now();
    for (int I=0; I<Steps; ++I)
    {
        const auto W=T.Work((I%60)/600.,2.,Loads);
        CHECK(W.Valid && W.LossJ>=0.);
        Total+=W.UsefulJ;
    }
    const auto Elapsed=std::chrono::steady_clock::now()-Start;
    std::printf("16 shafts 8 loads %d evaluations %.2f ns/step checksum %.6f\n",
                Steps,std::chrono::duration<double,std::nano>(Elapsed).count()/Steps,Total);
}
}

int main()
{
    Workshop();
    Branches();
    Rejections();
    Cost();
}
