// Standalone numerical replay. --query is an explicit Windows self-test,
// independent of Unreal. No device, renderer or reservation is created.
#include "Performance/Memory/BudgetWindow.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string_view>
#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#include <dxgi1_4.h>
#include "Performance/Memory/DxgiReader.h"
#include <chrono>
#endif

namespace
{
using namespace Unwritten::Memory;
void Test(bool Ok)
{
    if (!Ok) std::abort();
}

void Replay()
{
    FBudgetWindow Window;
    Test(!Window.Begin(0.,1));
    Window.Start();
    Test(!Window.Begin(-.5,1) && !Window.Begin(std::numeric_limits<double>::infinity(),1));
    const auto Start = Window.Begin(0.,1).value();
    Test(!Window.Begin(9.,2));
    const FReply Good{Start,.05,.06,{8,10},{1,20}};
    auto A = Window.Publish(Good,.1,3,{64,100,36,12.});
    Test(A && A->TimingValid && A->Pressure == EPressure::Warning);
    Test(A->Stream.Pool == 64 && A->Stream.Required == 100 && A->Stream.Cached == 12.);
    Test(A->Query.Local.Spare()==2 && A->Query.Local.Excess()==0);
    Test(!Window.Publish(Good,.1,3) && !Window.Begin(1.,4));
    Test(!Window.Current(.09) && Window.Current(.11) && !Window.Current(3.06));
    const auto Old = Window.Begin(4.,6).value();
    Window.Stop();
    Test(!Window.Current(4.) && Window.Count()==1);
    Window.Start();
    const auto New = Window.Begin(4.,6).value();
    Test(Window.Count()==0 && !Window.Publish({Old,4.,4.,{18,10},{}},4.,6));
    A = Window.Publish({New,4.,4.01,{18,10},{}},4.02,7);
    Test(A && A->Pressure==EPressure::Critical && A->Query.Local.Excess()==8 && !A->Query.Local.Spare());
    Test(!A->Query.Nonlocal.Valid());
    Test(A->Stream.Pool == -1);
    auto B = Window.Begin(5.,8).value();
    A = Window.Publish({B,5.,5.,{22,0},{0,5}},5.1,9);
    Test(A && A->Pressure==EPressure::Unknown && !A->Query.Local.Valid() &&
         A->Query.Nonlocal.Valid() && Window.Current(5.1));
    B = Window.Begin(6.,10).value();
    A = Window.Publish({B,6.,6.,{1,2},{}},9.1,11);
    Test(A && A->Expired && !Window.Current(9.1));
    B = Window.Begin(10.,12).value();
    A = Window.Publish({B,9.,9.,{1,2},{}},10.,12);
    Test(A && !A->TimingValid && !Window.Current(10.));
    B = Window.Begin(11.,13).value();
    A = Window.Publish({B,11.,11.,{},{}},11.,13);
    Test(A && A->TimingValid && !Window.Current(11.));
    B = Window.Begin(12.,14).value();
    A = Window.Publish({B,17.,17.02,{2,3},{5,8}},17.1,16,{64,100,36,12.});
    Test(A && A->Expired && A->Stream.Pool == -1 && !Window.Current(17.1));
    Test(!Window.Begin(17.9,17));
    Window.Start();
    for (unsigned I=0; I<10000; ++I)
    {
        const auto R=Window.Begin(I,I).value();
        Test(Window.Publish({R,double(I),double(I),{0,1},{}},I,I)->Pressure==EPressure::Normal);
    }
    Test(Window.Count()==64 && Window.At(0)->Query.Request.Sequence==9937 && !Window.At(64));
    Test(Window.At(63)->Query.Request.Sequence==10000);

    FPressure Pressure;
    using P = EPressure;
    auto At=[&](double T,unsigned U) { return Pressure.Update(T,{U,100}); };
    Test(At(0.,74)==P::Normal && At(1.,75)==P::Warning && At(2.,90)==P::Critical);
    Test(At(3.,85)==P::Critical);
    for (unsigned I=4; I<14; ++I) Test(At(I,10)==P::Critical);
    Test(Pressure.Update(14.,{})==P::Unknown);
    for (unsigned I=15; I<25; ++I) Test(At(I,84)==P::Critical);
    Test(At(25.,84)==P::Warning);
    Test(At(26.,70)==P::Warning);
    for (unsigned I=27; I<37; ++I) Test(At(I,69)==P::Warning);
    for (unsigned I=39; I<49; ++I) Test(At(I,69)==P::Warning);
    Test(At(49.,69)==P::Normal);
    std::printf("PASS slots=%zu window_bytes=%zu writes=10000\n",Window.Capacity,sizeof(Window));
}

#if defined(_WIN32)
double Seconds()
{
    using Clock=std::chrono::steady_clock;
    return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();
}

int SelfTest()
{
    FDxgiReader Empty({});
    Test(Empty.Matches({}) && !Empty.Matches({1,0}));
    const auto None = Empty.Collect({},Seconds);
    Test(!None.Local.Valid() && !None.Nonlocal.Valid());
    IDXGIFactory1* Factory{};
    if (CreateDXGIFactory1(IID_PPV_ARGS(&Factory))!=S_OK || !Factory) return 2;
    unsigned Found=0;
    for (unsigned I=0; I<8; ++I)
    {
        IDXGIAdapter1* Adapter{};
        if (Factory->EnumAdapters1(I,&Adapter)!=S_OK || !Adapter) break;
        DXGI_ADAPTER_DESC1 Desc{};
        const bool Ok=Adapter->GetDesc1(&Desc)==S_OK && !(Desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE);
        Adapter->Release();
        if (!Ok) continue;
        FDxgiReader Reader(Desc.AdapterLuid);
        const auto First=Reader.Collect({},Seconds);
        if (!First.Local.Valid()) continue;
        std::array<double,65> Latency{};
        for (auto& Ms:Latency)
        {
            const auto S=Reader.Collect({},Seconds);
            Test(S.Local.Valid() && S.Finished>=S.Started);
            Ms=1000.*(S.Finished-S.Started);
        }
        std::sort(Latency.begin(),Latency.end());
        std::printf("process=self local_valid=1 nonlocal_valid=%d cold_ms=%.4f "
                    "warm_n=65 warm_median_ms=%.4f warm_p95_ms=%.4f warm_max_ms=%.4f\n",
                    int(First.Nonlocal.Valid()),1000.*(First.Finished-First.Started),
                    Latency[32],Latency[61],Latency[64]);
        ++Found;
    }
    Factory->Release();
    return Found ? 0 : 3;
}
#endif
}

int main(int argc, char** argv)
{
    if (argc==1) { Replay(); return 0; }
#if defined(_WIN32)
    if (argc==2 && std::string_view(argv[1])=="--query") return SelfTest();
#else
    (void)argv;
#endif
    return 1;
}
