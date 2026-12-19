// Standalone C++20. No Unreal, terrain generation or canopy writer.
#include "../../../Source/UnwrittenLands/Verdant/Aesthetica/Foothill.h"
#include <limits>
#include <iostream>

namespace F=Verdant::Aesthetica::Foothill;
struct FloorSample
{
    double X,Y,ElevationM,BankM,CoastM,Hardness,Bedrock,Moisture,TalusM,SedimentM;
};
struct Pressure { double Enclosure,Open; };

int main()
{
    const Pressure Mixed{.8,.12};
    FloorSample S{-1024.,1024.,26.,3.,50.,.69,.42,.72,.12,.12};
    auto A=F::Pack(S,Mixed);
    if (!A || F::Submerged(S) || A->Woods!=.8f || A->Meadow!=.12f ||
        A->Site.Hardness!=.69f || A->Site.Bedrock!=.42f ||
        A->Site.Moisture!=.72f || A->Site.Deposit!=.75f) return 1;
    S.SedimentM=.24;
    A=F::Pack(S,Mixed);
    if (!A || A->Site.Deposit!=.5f) return 2;
    S.BankM=-.01;
    A=F::Submerged(S);
    if (!A || F::Pack(S,Mixed) || A->Woods || A->Meadow || A->Site.Deposit!=.5f) return 3;
    S.BankM=2.;
    S.ElevationM=0.;
    if (F::Pack(S,Mixed) || !F::Submerged(S)) return 4;
    S.ElevationM=1.;
    if (F::Pack(S,Pressure{1.02,0.})) return 5;
    S.X=1024.01;
    if (F::Pack(S,Mixed)) return 6;
    S.X=0.;
    S.Hardness=std::numeric_limits<double>::quiet_NaN();
    if (F::Pack(S,Mixed)) return 7;
    for (int T=0;T<32;++T) for (int I=0;I<=64;++I)
    {
        const int X=-1024+T*64+I;
        const float U=static_cast<float>(F::CanopyUV(X));
        if (std::abs(U*1025.f-.5f-(32*T+.5f*I))>.0001f) return 8;
        if (I==64 && T<31 && F::CanopyUV(X)!=F::CanopyUV((T+1)*64-1024)) return 9;
    }
    if (F::CanopyUV(-1025)!=F::CanopyUV(-1024) || F::CanopyUV(1025)!=F::CanopyUV(1024)) return 10;
    std::cout<<"Foothill field, wet veto and canopy seams PASS\n";
}
