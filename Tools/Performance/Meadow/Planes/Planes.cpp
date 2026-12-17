// Standalone replay. Both types and native assertion suites come from Trial.py.
#include "Stock.h"
#include "Trial.h"
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string_view>
#include <vector>

void TestStock();
void TestTrial();

namespace
{
constexpr int Count=4096;
struct Point { double X,Y; };
struct Fixture
{
    Point Anchor;
    std::array<Point,8> Box;
    double Gust,Travel;
};

std::vector<Fixture> Generate()
{
    std::mt19937 Generator(8351);
    std::uniform_real_distribution<double> Draw(-1.,1.);
    std::vector<Fixture> Result;
    for (int I=0;I<Count;++I)
    {
        const double A=Draw(Generator)*3.14, W=55.+Draw(Generator)*45., H=68.+Draw(Generator)*35.;
        const double DX=12.*Draw(Generator), DY=12.*Draw(Generator);
        Fixture F{{Draw(Generator)*210.,Draw(Generator)*210.},{},I%2 ? 43. : 15.,
                  I%3 ? 75.+Draw(Generator)*70. : 1.e30};
        for (int J=0;J<8;++J)
        {
            const double U=J&1 ? W : -.85*W, V=J&2 ? H : -.95*H;
            const double Z=J&4 ? 1. : -.1;
            F.Box[J]={U*cos(A)-V*sin(A)+DX*Z, U*sin(A)+V*cos(A)+DY*Z};
        }
        Result.push_back(F);
    }
    return Result;
}

void Same(double A,double B)
{
    assert(std::bit_cast<std::uint64_t>(A)==std::bit_cast<std::uint64_t>(B));
}

void Compare(const Stock::StoneOutline& A,const Trial::StoneOutline& B)
{
    for (int I=0;I<A.Directions;++I) Same(A.Limits[I],B.Limits[I]);
}

void Validate(const std::vector<Fixture>& Input)
{
    TestStock();
    TestTrial();
    std::mt19937 Gen(9471);
    std::uniform_real_distribution<double> R(-1.,1.);
    for (int I=0;I<120000;++I)
    {
        const auto& F=Input[I%Count];
        const double X=1200.*(I%151-75), Y=1200.*(I%97-48);
        Stock::StoneOutline A,P;
        Trial::StoneOutline B,Q;
        A.Bank=B.Bank=I%2==0;
        const int N=A.Bank ? 2 : 4+I%23;
        for (int J=0;J<N;++J)
        {
            const double U=X+R(Gen)*125., V=Y+R(Gen)*125.;
            A.Include(U,V);
            B.Include(U,V);
            Compare(A,B);
        }
        if (A.Bank) for (int J=0;J<A.Directions;++J)
        {
            A.Limits[J]+=44.;
            B.Limits[J]+=44.;
        }
        for (const auto& V:F.Box)
        {
            P.Include(V.X,V.Y);
            Q.Include(V.X,V.Y);
            Compare(P,Q);
        }
        const double U=F.Anchor.X+X, V=F.Anchor.Y+Y;
        int IA=-1, IB=-1;
        Same(A.EdgeGap(U,V,&IA),B.EdgeGap(U,V,&IB));
        assert(IA==IB);
        Same(A.EdgeGap(U,V),B.EdgeGap(U,V));
        Same(A.Fit(P,U,V,F.Gust,F.Travel),B.Fit(Q,U,V,F.Gust,F.Travel));
    }
    for (bool Bank:{false,true})
    {
        Stock::StoneOutline A;
        Trial::StoneOutline B;
        A.Bank=B.Bank=Bank;
        for (double U:{0.,-0.,1.e-12,-1.e-12,1200.,-1200.})
        for (double V:{-0.,0.,1.e-12,-1.e-12,1200.,-1200.})
        {
            A.Include(U,V);
            B.Include(U,V);
            Compare(A,B);
        }
        int IA=-1,IB=-1;
        Same(A.EdgeGap(0.,0.,&IA),B.EdgeGap(0.,0.,&IB));
        assert(IA==IB && IA==0);
    }
    std::puts("PASS 120000 outlines, plant projections, gaps, faces and fits");
}

enum class Work { Capsules, Patches, Combined };
volatile double Sink;
template<class T, Work W>
__declspec(noinline) double Run(const std::vector<Fixture>& Input)
{
    T Rock;
    Rock.Include(-112.,-117.);
    Rock.Include(-98.,111.);
    Rock.Include(121.,-110.);
    Rock.Include(104.,118.);
    double Value=0.;
    for (const auto& F:Input)
    {
        T Patch;
        if constexpr (W==Work::Capsules)
        {
            Patch.Bank=true;
            Patch.Include(F.Box[0].X,F.Box[0].Y);
            Patch.Include(F.Box[7].X,F.Box[7].Y);
            for (int I=0;I<8;++I) Value+=Patch.Limits[I];
        }
        else
        {
            for (const auto& V:F.Box) Patch.Include(V.X,V.Y);
            if constexpr (W==Work::Patches)
                for (double V:Patch.Limits) Value+=V;
            else
            {
                int Face=-1;
                const double Gap=Rock.EdgeGap(F.Anchor.X,F.Anchor.Y,&Face);
                Value+=Gap+Face+Rock.Fit(Patch,F.Anchor.X,F.Anchor.Y,F.Gust,F.Travel);
            }
        }
    }
    return Value;
}

template<class T, Work W>
double Measure(const std::vector<Fixture>& Input)
{
    using Clock=std::chrono::steady_clock;
    constexpr int Repeat=W==Work::Capsules ? 24 : 8;
    const auto Start=Clock::now();
    for (int I=0;I<Repeat;++I) Sink=Run<T,W>(Input);
    return std::chrono::duration<double,std::milli>(Clock::now()-Start).count()/Repeat;
}

template<Work W>
void Pairs(const std::vector<Fixture>& Input,const char* Name)
{
    using A=Stock::StoneOutline;
    using B=Trial::StoneOutline;
    Same(Run<A,W>(Input),Run<B,W>(Input));
    std::printf("case %s\n",Name);
    for (int I=-2;I<12;++I)
    {
        double Base, Candidate;
        if (I%2) { Candidate=Measure<B,W>(Input); Base=Measure<A,W>(Input); }
        else { Base=Measure<A,W>(Input); Candidate=Measure<B,W>(Input); }
        if (I>=0) std::printf("pair %d %.9f %.9f\n",I,Base,Candidate);
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const auto Input=Generate();
    if (std::string_view(argv[1])=="--verify") Validate(Input);
    else if (std::string_view(argv[1])=="--pairs")
    {
        Pairs<Work::Capsules>(Input,"4096 bank capsules");
        Pairs<Work::Patches>(Input,"4096 eight corner plant projections");
        Pairs<Work::Combined>(Input,"4096 plant projections with rock face and fit");
    }
    else return 2;
}
