// Single-threaded correctness checks. No game process, UE session or benchmark.
#include "../../../Source/UnwrittenLands/Performance/Observatory/WorkSample.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#endif

using namespace Unwritten::Observatory;
static void Check(bool Success)
{
    if (!Success) std::abort();
}

int main()
{
    FWorkClock Clock;
    FWorkDelta D;
    constexpr std::uint64_t Start=1ull<<36;
    Check(Clock.Record({Start,Start,10.,7},D) && D.User==0 && D.Kernel==0 && D.WallUs==0);
    Check(Clock.Record({Start,Start,10.025,7},D) && D.User==0 && D.Kernel==0 && D.WallUs==25000);
    Check(Clock.Record({Start+312500,Start+156250,10.05,7},D));
    Check(D.User==312500 && D.Kernel==156250 && D.WallUs==25000);
    for (const FWorkStamp S: {FWorkStamp{0,1,1.,7}, {1,0,1.,7}, {1,1,1.,8}, {1,1,1.,0},
                             {1,1,.1,7}, {1,1,.05,7}, {1,1,62.,7}, {600000002,1,1.,7},
                             {1,1,(std::numeric_limits<double>::quiet_NaN)(),7}})
    {
        FWorkClock C;
        Check(C.Record({1,1,.1,7},D) && !C.Record(S,D) && !C.Record({1,1,3.,7},D));
    }
    FClothWindow W;
    FClothWindow::Add(3);
    FClothWindow::Displayed();
    Check(!W.Moves);
    FClothWindow::Active=&W;
    FClothWindow::Displayed();
    FClothWindow::Add(0);
    FClothWindow::Add(2);
    FClothWindow::Displayed();
    FClothWindow::Add(10);
    Check(!W.Invalid && W.Moves==3 && W.Steps==12 && W.NoStep==1 && W.Displays==2);
    FClothWindow::Add(11);
    Check(W.Invalid);
    W={};
    FClothWindow::Add(-1);
    Check(W.Invalid);
    W={};
    for (int I=0;I<4096;++I) { FClothWindow::Displayed(); FClothWindow::Add(10); }
    Check(!W.Invalid && W.Steps==40960 && W.Displays==4096);
    FClothWindow::Displayed();
    Check(W.Invalid);
    W.Invalid=false;
    FClothWindow::Add(1);
    Check(W.Invalid);
    FClothWindow::Active=nullptr;

#if defined(_WIN32)
    FILETIME Created{}, ExitTime{}, Kernel{}, User{};
    Check(::GetThreadTimes(::GetCurrentThread(), &Created, &ExitTime, &Kernel, &User)!=0);
    const auto Ticks=[](FILETIME Value) {
        return (std::uint64_t(Value.dwHighDateTime)<<32) | std::uint64_t(Value.dwLowDateTime);
    };
    FWorkClock Native;
    Check(Native.Record({Ticks(User),Ticks(Kernel),.1,std::uint32_t(::GetCurrentThreadId())},D));
    ::Sleep(2);
    Check(::GetThreadTimes(::GetCurrentThread(), &Created, &ExitTime, &Kernel, &User)!=0);
    Check(Native.Record({Ticks(User),Ticks(Kernel),.2,std::uint32_t(::GetCurrentThreadId())},D));
    std::puts("GetThreadTimes available to this test thread");
#endif
    std::printf("PASS clock %zu bytes and cloth %zu bytes\n",sizeof(FWorkClock),sizeof(FClothWindow));
}
