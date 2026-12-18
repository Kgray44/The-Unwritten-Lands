#include "../../Source/UnwrittenLands/Engineering/Machine.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace Ingenuity;

// Fresh fill, lamp service, fully open gate. No return line or wind.
// Optional --csv writes all fixed steps. Summary goes to stderr.
int main(int argc, char** argv)
{
    const bool Trace=argc==2 && std::strcmp(argv[1],"--csv")==0;
    if (argc!=1 && !Trace) return 2;
    Machine M;
    for (int I=0; I<4; ++I) if (!M.Command(Action::Snap)) return 1;
    for (int I=0; I<2; ++I) if (!M.Command(Action::Select)) return 1;
    for (int I=0; I<4; ++I) if (!M.Command(Action::Open)) return 1;
    if (M.Mode!=Lamp || M.Gate!=4 || M.Wind) return 1;
    int Stall=0, Empty=0, Dark=0;
    double PeakJ=0., PeakM3=0., DarkLitres=0., StallLitres=0., StallJ=0.;
    if (Trace) std::puts("step,upper_L,lower_L,shaft_rad_s,cell_J,lamp_W,light_J,loss_J,shaft_W,residual_J");
    for (int I=0; I<=90*60; ++I)
    {
        const double Omega=M.Speed, Stored=M.Cell.StoredJ, Light=M.LightJ;
        if (I && !M.Advance(M.Step)) return 1;
        const double LampW=(M.LightJ-Light)/M.Step;
        if (!M.Valid() || LampW<0. || LampW>40.+1.e-8 || M.Meter.ShaftW<0.) return 1;
        PeakJ=std::max(PeakJ,std::abs(M.ResidualJ()));
        PeakM3=std::max(PeakM3,std::abs(M.Tanks.UpperM3+M.Tanks.LowerM3-1.));
        if (Omega>0. && M.Speed==0.)
        {
            Stall=I;
            StallLitres=1000.*M.Tanks.UpperM3;
            StallJ=M.Cell.StoredJ;
        }
        if (!Empty && !WaterDetail::RoomM3(M.Tanks,true))
            Empty=I;
        if (Stored>0. && M.Cell.StoredJ==0.)
        {
            Dark=I;
            DarkLitres=1000.*M.Tanks.UpperM3;
        }
        if (I>Stall && Stall && (M.Meter.ShaftW!=0. || M.Cell.StoredJ>Stored)) return 1;
        if (I>Dark && Dark && LampW!=0.) return 1;
        if (I>Empty && Empty && !M.Quiet()) return 1;
        if (Trace)
            std::printf("%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.12g\n",I,
                1000.*M.Tanks.UpperM3,1000.*M.Tanks.LowerM3,M.Speed,
                M.Cell.StoredJ,LampW,M.LightJ,M.LostJ,M.Meter.ShaftW,M.ResidualJ());
    }
    std::fprintf(stderr,"Stall %.5f s (%.5f L and %.5f J left), cell depleted %.5f s "
                 "(%.5f L left), empty %.5f s, lamp %.5f J, losses %.5f J, peak %.5g J and %.5g m3\n",
                 Stall*M.Step,StallLitres,StallJ,Dark*M.Step,DarkLitres,Empty*M.Step,M.LightJ,M.LostJ,PeakJ,PeakM3);
    if (!(Stall>0 && Stall<Dark && Dark<Empty && Empty<90*60 &&
          StallJ>0. && DarkLitres>0. && M.LightJ>0. && PeakJ<1.e-7 && PeakM3<1.e-12)) return 1;
    return std::ferror(stdout) ? 1 : 0;
}
