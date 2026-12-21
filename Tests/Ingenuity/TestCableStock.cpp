#include "CableStock.h"
#include <cstdlib>
#include <cstdio>
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Cable;

#define PACKED(...) do {if (!(__VA_ARGS__)) {std::fprintf(stderr,"cable section %d\n",__LINE__);std::exit(1);}} while(false)
int main()
{
    Recipe R;
    const auto Original=R;
    PACKED(R.Valid() && !R.Remove(1) && !R.Add(R.Cores[0]) && !R.Set(1,R.Cores[0]));
    PACKED(!R.Set(-1,{}) && !R.Set(0,{Colour::Red,Copper::Grade(255)}) && R==Original);
    int Cases=0;
    for (int N=2;N<=6;++N)
    {
        if (N>2) PACKED(R.Add({Colour(N-1)}));
        for (int Mask=0;Mask<int(std::pow(3,N)+.5);++Mask)
        {
            int Bits=Mask;
            for (int I=0;I<N;++I)
            {
                PACKED(R.Set(I,{Colour(I),Copper::Grade(Bits%3)}));
                Bits/=3;
            }
            for (int I=0;I<N;++I)
            {
                auto A=R.CentreCm(I);
                const double Radius=Copper::StockFor(R.Cores[I].Gauge).RadiusCm();
                PACKED(std::hypot(A[0],A[1])+Radius+Recipe::SkinCm<=R.RadiusCm()+1.e-10);
                for (int J=0;J<I;++J)
                {
                    auto B=R.CentreCm(J);
                    PACKED(std::hypot(A[0]-B[0],A[1]-B[1])+1.e-10>=
                        Radius+Copper::StockFor(R.Cores[J].Gauge).RadiusCm()+Recipe::WebCm);
                }
            }
            ++Cases;
        }
    }
    PACKED(Cases==1089 && !R.Add({Colour::Violet}) && R.Remove(1) && R.Cores[1].Color==Colour::Green);
    R.Count=255;
    PACKED(!R.Valid() && !R.RadiusCm() && !R.Add({}) && !R.Remove(0));
    std::printf("sections %d\n",Cases);
}
