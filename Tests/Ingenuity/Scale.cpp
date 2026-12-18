// Single-thread, nonexclusive diagnostic. Times cover one 60 Hz fleet update,
// including the sleep scan and optional local instrument reads. Creation,
// saving, verification and allocation are outside the measured intervals.
#include "../../Source/UnwrittenLands/Engineering/Record.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace
{
using namespace Ingenuity;
using Clock=std::chrono::steady_clock;
constexpr int Seconds=6; // first second warms the fleet
constexpr Identity World{0x49474502};

void Check(bool Ok,const char* What)
{
    if (!Ok)
    {
        std::fprintf(stderr,"FAIL: %s\n",What);
        std::exit(1);
    }
}

Machine Mill(int Index)
{
    Machine M;
    auto Apply=[&](Action Op,int Times=1)
    {
        for (int I=0;I<Times;++I) Check(M.Command(Op),"configuration");
    };
    Apply(Action::Snap,4);
    switch (Index%8)
    {
    case 0: Apply(Action::Circuit,3); break; // parallel DC lamps
    case 1: Apply(Action::Shift); break; // lift
    case 2: Apply(Action::Select,4); break; // saw
    case 3: Apply(Action::Select,3); break; // return pump
    case 4: case 5: case 6: Apply(Action::Alternator,Index%8-3); break;
    case 7: Apply(Action::PumpDrive); break;
    }
    if (Index%3==1) Apply(Action::WindClutch);
    Apply(Action::Open,4-(Index/8)%2);
    Check(M.Valid() && !M.Quiet(),"active startup");
    return M;
}

// A sleeping device still owns water and charge. Bring one through a normal
// working cycle and brake it. Clones get distinct IDs at the save boundary.
Machine Parked()
{
    Machine M=Mill(0);
    for (int I=0;I<180;++I) Check(M.Advance(M.Step),"parked preparation");
    Check(M.Command(Action::Brake) && M.Quiet() && M.Cell.StoredJ>0. && M.Valid(),"brake");
    return M;
}

auto Read(const Machine& M)
{
    const auto& R=M.Meter;
    return std::array{M.Speed,M.Height,M.Cell.StoredJ,M.Tool.Distance(M.Tool.Angle),
        M.LampW(0),M.LampW(1),M.LampW(2),R.ShaftW,R.WindW,R.DriveNm,R.LiftW,
        R.Water.FlowM3s,R.Return.FlowM3s,R.UpM,R.DownM,R.Electric.GeneratedJ,
        R.Alternating.Hz,R.Motor.SpeedRadS};
}

struct Snapshot
{
    Payload State{};
    decltype(Read(Machine{})) Instruments{};
    bool operator==(const Snapshot&) const=default;
};

Snapshot Inspect(const Machine& M,int Id)
{
    Snapshot Result;
    Check(Encode(M,World,{0,0,0,std::uint32_t(Id+1)},Result.State),"conservation or invalid state");
    Result.Instruments=Read(M);
    return Result;
}

void Run(int Active,int Hz,bool Readers,std::vector<Snapshot>& Reference)
{
    const bool Baseline=Reference.empty();
    const auto Idle=Parked();
    // Alternate a live machine with a parked one. Also time an idle-only scan.
    const int Sleeping=Active ? Active : 256;
    const int Count=Active+Sleeping;
    std::vector<Machine> Fleet(Count,Idle);
    for (int I=0;I<Active;++I) Fleet[2*I]=Mill(I);
    std::vector<double> Samples;
    Samples.reserve((Seconds-1)*60);
    double Checksum=0.,Worst=0.;
    for (int S=0;S<Seconds;++S)
    {
        const double Wind=6.+.75*(S%4); // change only on a shared time boundary
        for (int F=0;F<Hz;++F)
        {
            const auto Start=Clock::now();
            int Advanced=0;
            for (auto& M:Fleet)
            {
                if (!M.Quiet()) Advanced+=int(M.Advance(1./Hz,Wind));
                if (Readers) for (double V:Read(M)) Checksum+=V;
            }
            const auto End=Clock::now();
            Check(Advanced==Active,"missed update or unexpected wake");
            if (Hz==60 && S>0)
                Samples.push_back(std::chrono::duration<double,std::micro>(End-Start).count());
        }

        // Compare every device every second, including the unrounded saved
        // scalars and the live readings omitted from the save format.
        for (int I=0;I<Count;++I)
        {
            const auto& M=Fleet[I];
            const auto Seen=Inspect(M,I);
            if (Baseline) Reference.push_back(Seen);
            else Check(Seen==Reference[S*Count+I],"cadence or reader changed state");
            if (I%2 || !Active) Check(M.Quiet() && Seen==Inspect(Idle,I),"sleep changed state");
            else Check(!M.Quiet() && M.Meter.DownM>0. && M.Debt==0.,"active flow or debt");
            Worst=std::max(Worst,std::abs(M.ResidualJ()));
        }
    }
    if (Active>=8)
    {
        Check(Fleet[0].LightJ>0. && Fleet[2].Height>0. && Fleet[2].WindJ>0. &&
            Fleet[4].Tool.WorkJ()>0. && Fleet[6].Meter.UpM>0. &&
            Fleet[8].LightJ>0. && Fleet[10].LightJ>0. && Fleet[12].LightJ>0. &&
            Fleet[14].Meter.UpM>0.,"mixed services did no work");
    }
    Check(std::isfinite(Checksum) && (Readers ? Checksum>0. : Checksum==0.),"reader checksum");
    if (Hz!=60) return;
    std::sort(Samples.begin(),Samples.end());
    const auto N=Samples.size();
    std::printf("active=%d sleeping=%d readers=%d frames=%zu us/update p50=%.3f p95=%.3f "
                "max_sampled_residual_J=%.3g reader_checksum=%.6g\n",
        Active,Sleeping,int(Readers),N,Samples[N/2-1],Samples[N*95/100-1],Worst,Checksum);
}
}

int main()
{
    for (int Active : {0,1,32,256})
    {
        std::vector<Snapshot> Reference;
        for (int Hz : {60,30,120})
            for (bool Readers : {false,true})
                Run(Active,Hz,Readers,Reference);
    }
    std::puts("PASS full mills: 30/60/120 Hz, with/without meter reads, exact per-second state");
}
