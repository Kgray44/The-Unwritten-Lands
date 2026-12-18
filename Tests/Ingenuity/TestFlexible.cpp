#include "Flexible.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity::Forge;

namespace
{
constexpr double Pi=std::numbers::pi;
void Require(bool Good,int Line)
{
    if (Good) return;
    std::fprintf(stderr,"Flexible check failed at line %d\n",Line);
    std::exit(1);
}
#define CHECK(X) Require((X),__LINE__)
bool Near(double A,double B) { return std::abs(A-B)<1.e-8; }
Sheave Cog(double Y,double Z,int Teeth=16,double Pitch=2.)
{
    return {Y,Z,SprocketRadius(Teeth,Pitch),0.,Teeth,Pitch};
}

void Geometry(const Track& T,std::span<const Sheave> Wheels)
{
    CHECK(T.Valid && T.Engaged && T.Count==int(Wheels.size()) && Near(T.Ratio[0],1.));
    CHECK(T.Efficiency>0. && T.Efficiency<1. && T.ForceN>0. && T.Rest>0.);
    double Distance=0., Sum=0.;
    for (int I=0;I<T.Count;++I)
    {
        const auto& A=Wheels[I];
        const auto& B=Wheels[(I+1)%T.Count];
        CHECK(T.Wrap[I]>0. && T.Ratio[I]>0.);
        Sum+=T.Wrap[I];
        const auto First=T.At(Distance);
        CHECK(Near(std::hypot(First.Y-A.Y,First.Z-A.Z),A.Radius));
        Distance+=A.Radius*T.Wrap[I];
        const auto Exit=T.At(Distance);
        const double Separation=std::hypot(A.Y-B.Y,A.Z-B.Z);
        Distance+=std::sqrt(Separation*Separation-(A.Radius-B.Radius)*(A.Radius-B.Radius));
        const auto Entry=T.At(Distance);
        CHECK(Near((Exit.Y-A.Y)*(Entry.Y-Exit.Y)+(Exit.Z-A.Z)*(Entry.Z-Exit.Z),0.));
        CHECK(Near((Entry.Y-B.Y)*(Entry.Y-Exit.Y)+(Entry.Z-B.Z)*(Entry.Z-Exit.Z),0.));
        CHECK(Near(T.Ratio[I]*T.TorqueNm(I),T.TorqueNm()));
    }
    CHECK(Near(Sum,2.*Pi) && Near(Distance,T.Length));
    auto Last=T.At(0.);
    double Polyline=0.;
    for (int K=1;K<=8192;++K)
    {
        const double S=T.Length*K/8192.;
        const auto P=T.At(S), Again=T.At(S-2.*T.Length);
        CHECK(Near(P.Y,Again.Y) && Near(P.Z,Again.Z));
        for (const auto& W : Wheels)
            CHECK(std::hypot(P.Y-W.Y,P.Z-W.Z)>=W.Radius-1.e-8);
        Polyline+=std::hypot(P.Y-Last.Y,P.Z-Last.Z);
        Last=P;
    }
    CHECK(std::abs(T.Length-Polyline)<.00002*T.Length);
}

void Belts()
{
    const Sheave Pair[]={{0,0,10},{80,0,10}};
    const auto T=Route(Pair,false);
    Geometry(T,Pair);
    CHECK(Near(T.Length,160.+20.*Pi) && Near(T.Travel(-Pi),-10.*Pi));
    CHECK(Near(T.At(10.*Pi+40.).Y,40.) && Near(T.At(10.*Pi+40.).Z,-10.));
    CHECK(Near(T.Strain,.0125) && Near(T.ForceN,800.*std::tanh(.19*Pi)));
    CHECK(!Route(Pair,false,T.Length).Engaged && !Route(Pair,false,.95*T.Length).Engaged);
    const auto Loose=Route(Pair,false,T.Length+1.);
    CHECK(Loose.Valid && !Loose.Engaged && Near(Loose.SlackCm,1.) && Loose.ForceN==0.);
    CHECK(Loose.Travel(1.)==0. && Loose.Efficiency==0. && Loose.TorqueNm()==0.);
    const Sheave Unequal[]={{0,0,5},{50,0,20}};
    const auto U=Route(Unequal,false);
    Geometry(U,Unequal);
    CHECK(Near(U.Wrap[0],Pi-2.*std::asin(.3)) && Near(U.Ratio[1],.25));
    CHECK(Near(U.Length,2.*std::sqrt(2500.-225.)+25.*Pi+30.*std::asin(.3)));
    CHECK(U.ForceN<T.ForceN);
    Sheave Third[]={Pair[0],{40,-11,10},Pair[1]};
    const auto Tight=Route(Third,false,T.Length);
    Geometry(Tight,Third);
    CHECK(Tight.Direction==1 && Tight.Strain>0. && Tight.Efficiency<T.Efficiency);
    Third[1].Z=-35.;
    CHECK(!Route(Third,false,T.Length).Engaged);
    std::printf("Belt %.4f cm, %.3f N at 180 deg, %.3f N after idler takeup\n",
                T.Length,T.ForceN,Tight.ForceN);
}

void Chains()
{
    Sheave Pair[]={Cog(0,0),Cog(80,0)};
    const auto T=Route(Pair,true);
    Geometry(T,Pair);
    CHECK(Near(2.*Pair[0].Radius*std::sin(Pi/16.),2.));
    CHECK(Near(T.Required,192.) && T.Links==96 && T.Rest==192.);
    CHECK(Near(T.Travel(2.*Pi/16.),T.Length/T.Links));
    Pair[1].Y=80.4;
    const auto Longer=Route(Pair,true);
    CHECK(Longer.Engaged && Longer.Links==97 && Near(Longer.SlackCm,1.2));
    CHECK(!Route(Pair,true,T.Rest).Engaged && !Route(Pair,true,Longer.Rest+2.).Engaged);
    CHECK(!Route(Pair,true,193.).Valid);
    Pair[1]=Cog(80,0,32);
    const auto Big=Route(Pair,true);
    Geometry(Big,Pair);
    CHECK(Near(Big.Ratio[1],.5) && Near(Big.TorqueNm(1),2.*Big.TorqueNm()));
    CHECK(!Near(Big.Ratio[1],Pair[0].Radius/Pair[1].Radius));
    Sheave Triangle[]={Cog(0,0),Cog(40,-4),Cog(80,0)};
    const auto Bare=Route(Triangle,true);
    CHECK(Bare.Valid && !Bare.Engaged && Bare.ForceN==0.);
    Triangle[1].Z=-28.;
    const auto Seated=Route(Triangle,true);
    Geometry(Seated,Triangle);
    CHECK(Seated.ForceN<T.ForceN);
    std::printf("Chain %.4f cm geometric, %.4f cm pitch, %d links, %.3f N, %.3f Nm\n",
                T.Length,T.Required,T.Links,T.ForceN,T.TorqueNm());
}

void Invalid()
{
    constexpr auto NaN=std::numeric_limits<double>::quiet_NaN();
    CHECK(SprocketRadius(0,2.)==0. && SprocketRadius(10,NaN)==0.);
    Sheave Seven[7]{};
    CHECK(!Route({},false).Valid && !Route(Seven,false).Valid);
    const Sheave Bow[]={{0,0,4},{90,70,4},{0,55,4},{80,0,4}};
    const Sheave Inside[]={{0,0,4},{80,0,4},{40,15,4},{80,80,4},{0,80,4}};
    const Sheave Grazing[]={{0,0,4},{40,0,4},{80,0,4}};
    CHECK(!Route(Bow,false).Valid && !Route(Inside,false).Valid && !Route(Grazing,false).Valid);
    Sheave Wheels[]={{0,0,5},{10,0,5}};
    CHECK(!Route(Wheels,false).Valid);
    Wheels[1]={40,0,5,1};
    CHECK(!Route(Wheels,false).Valid);
    Wheels[1]={40,0,5};
    CHECK(!Route(Wheels,false,NaN).Valid && !Route(Wheels,false,-1.).Valid);
    CHECK(!Route(Wheels,true).Valid);
    for (auto F : {&Sheave::Y,&Sheave::Z,&Sheave::Radius,&Sheave::X,&Sheave::PitchCm})
    {
        Wheels[1]={40,0,5};
        Wheels[1].*F=NaN;
        CHECK(!Route(Wheels,false).Valid);
    }
    Wheels[0]=Cog(0.,0.);
    Wheels[1]=Cog(40.,0.,16,3.);
    CHECK(!Route(Wheels,true).Valid && !Route(Wheels,false).Valid);
    Wheels[1]=Cog(40.,0.);
    Wheels[1].Radius+=.1;
    CHECK(!Route(Wheels,true).Valid);
}
}

int main()
{
    Belts();
    Chains();
    Invalid();
    std::array<Sheave,6> Ring{};
    for (int N=3;N<=6;++N)
    {
        for (int I=0;I<N;++I)
        {
            const double A=2.*Pi*I/N;
            Ring[I]={60.*std::cos(A),60.*std::sin(A),7.+I,13.};
        }
        auto Wheels=std::span<Sheave>(Ring.data(),N);
        const auto Forward=Route(Wheels,false);
        Geometry(Forward,Wheels);
        std::reverse(Wheels.begin()+1,Wheels.end());
        const auto Back=Route(Wheels,false,Forward.Rest);
        Geometry(Back,Wheels);
        CHECK(Near(Forward.Length,Back.Length) && Near(Forward.Travel(1.),-Back.Travel(1.)));
        CHECK(Near(Forward.TorqueNm(),Back.TorqueNm()) && Forward.Direction==-Back.Direction);
    }
    constexpr int Runs=60000;
    double Sum=0.;
    const auto Start=std::chrono::steady_clock::now();
    for (int I=0;I<Runs;++I)
    {
        Ring[0].Y=60.+I%20;
        const auto T=Route(Ring,false);
        CHECK(T.Engaged);
        Sum+=T.Length+T.TorqueNm();
    }
    const auto Mid=std::chrono::steady_clock::now();
    const auto T=Route(Ring,false);
    for (int I=0;I<Runs*10;++I) Sum+=T.At(.17*I).Y;
    const auto End=std::chrono::steady_clock::now();
    std::printf("PASS six-wheel solve %.1f ns, sample %.1f ns, check %.2f\n",
        std::chrono::duration<double,std::nano>(Mid-Start).count()/Runs,
        std::chrono::duration<double,std::nano>(End-Mid).count()/(10.*Runs),Sum);
}
