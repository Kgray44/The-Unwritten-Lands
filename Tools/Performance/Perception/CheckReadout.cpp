// Standalone game-thread contract. No renderer counters or engine instance.
#include "../../../Source/UnwrittenLands/Performance/Perception/PerceptionReadout.h"
#include <cstdio>
#include <cstdlib>

using namespace Unwritten::Perception;
using Unwritten::Observatory::FViewSample;
static unsigned Checks{};
static void Check(bool Ok,int Line)
{
    if (!Ok) { std::printf("FAIL %d\n",Line); std::exit(1); }
    ++Checks;
}
#define EXPECT(x) Check(bool(x),__LINE__)

int main()
{
    FPerceptionReadout Meter;
    constexpr std::uint64_t First=0x100000001ULL;
    FViewSample V{};
    V.Frame=First;
    V.Layout.OutputX=2048;
    V.Layout.OutputY=1280;
    V.ViewKey=42;
    V.FovDegrees=90.f;
    FMeadowRow Row{First,4550,42,32,19,3,28.};
    EXPECT(!Meter.CanSample(First,false));
    for (const auto Mode : {EReadout::Off,EReadout::Collect,EReadout::Graph})
    {
        Meter.Start(Mode);
        constexpr unsigned Ticks=108000;
        unsigned N{};
        for (unsigned I=0;I<Ticks;++I)
        {
            V.Frame=Row.Frame=First+I;
            V.Cut=(I%61==0);
            const bool Clean=I%7==0;
            const bool Good=Mode!=EReadout::Off && !Clean && !V.Cut;
            const auto R=Meter.Record(V,Row,V.Frame,Clean);
            EXPECT(R.Sample.Complete==Good);
            EXPECT(R.Current(V.Frame,42,false)==(Good && Mode==EReadout::Graph));
            EXPECT(!R.Current(V.Frame,42,true));
            EXPECT(!R.Current(V.Frame,43,false));
            EXPECT(!R.Current(V.Frame+1,42,false));
            EXPECT(!R.Sample.Visible && !R.Sample.Submitted && !R.Sample.GpuResident);
            if (Good)
            {
                ++N;
                EXPECT(R.Sample.Components==54 && R.Plants==4550 && R.Sample.TraversalUs==28.);
                EXPECT(!Meter.Drawn(V.Frame,43,4.));
                EXPECT(Meter.Drawn(V.Frame,42,4.)==(Mode==EReadout::Graph));
                EXPECT(!Meter.Drawn(V.Frame,42,4.));
                EXPECT(!Meter.Record(V,Row,V.Frame,false).Sample.Complete);
            }
        }
        auto Out=Meter.Stop();
        EXPECT(Out.Samples==N && Out.Drawn==(Mode==EReadout::Graph ? N : 0));
        EXPECT(Out.Plants==4550ULL*N && Out.Components==54ULL*N);
        EXPECT(Out.Potential+Out.Unknown+Out.Outside==Out.Components);
        EXPECT(Out.ScanUs==28.*N && Out.TextUs==4.*Out.Drawn);
        EXPECT(!Meter.CanSample(V.Frame+1,false) && !Meter.Stop().Samples);
    }
    Meter.Start(EReadout::Graph);
    V.Cut=false;
    for (int I=0;I<10;++I)
    {
        auto A=V;
        auto B=Row;
        if (I==0) A.Frame-=0x100000000ULL;
        if (I==1) A.ViewKey=0;
        if (I==2) A.FovDegrees=180.f;
        if (I==3) A.Layout.OutputY=0;
        if (I==4) B.ViewKey=41;
        if (I==5) --B.Frame;
        if (I==6) B.Instances=53;
        if (I==7) B.Microseconds=std::numeric_limits<double>::quiet_NaN();
        if (I==8) B.Unknown=512;
        if (I==9) B.Microseconds=-1.;
        EXPECT(!Meter.Record(A,B,V.Frame,false).Sample.Complete);
    }
    EXPECT(!Meter.Stop().Samples);
    std::printf("PASS %u checks, %zu byte meter, %zu byte reading\n",Checks,sizeof(Meter),sizeof(FPerceptionReading));
}
