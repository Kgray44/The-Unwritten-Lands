// Standalone C++20. Synthetic camera controls exercise the actual response.
#include "../../Source/UnwrittenLands/Radiance/ForestEye.h"
#include "../../Source/UnwrittenLands/UI/HighwoodSky.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <iostream>

using namespace Radiance::ForestEye;

static FInput Blind()
{
    FInput I;
    I.Cover=I.Ahead=I.Day=I.Dark=1;
    I.Current=true;
    I.Light=.00167f;
    I.Ground=I.Centre=.00001f;
    I.Elevation=.55f;
    return I;
}
static void Hold(FResponse& R,FInput I,int Hz,int Seconds)
{
    for (int N=0; N<Hz*Seconds; ++N)
    {
        R.Tick(I,1.f/Hz);
        assert(R.Total()>=0 && R.Total()<=4);
        assert(R.Deep<=1 && R.Base<=3);
    }
}
// Replay only recorded meter inputs, to check response curves and timing.
// Does not predict a rendered image, GPU time or native auto-exposure gain.
static int Replay()
{
    FResponse R;
    FInput I;
    int Valid,Reset,Frame;
    float Dt;
    while (std::cin>>Frame>>Reset>>Valid>>Dt>>I.Cover>>I.Ahead>>I.Light>>I.Sunward
        >>I.Day>>I.Rain>>I.Elevation>>I.Ground>>I.Centre>>I.Dark>>I.Open>>I.Lit>>I.High)
    {
        I.Current=Valid!=0;
        if (Reset) R={};
        R.Tick(I,Dt);
        std::printf("%d %.6f %.6f %.6f %.6f\n",Frame,R.Base,R.Deep,R.BaseTarget,R.DeepTarget);
    }
    return std::cin.eof() ? 0 : 1;
}
int main(int argc,char**)
{
    if (argc==2) return Replay();
    using namespace FieldVideo;
    int M=0;
    for (int I=0;I<=LastAdaptive-LastSky+4;++I)
    {
        int Next=ShiftShade(M,-1);
        assert(Next!=M && ShiftShade(Next,1)==M);
        M=Next;
    }
    assert(M==AdaptiveSky);
    for (int Hz : {12,24,30,60,120,240})
    {
        FResponse R;
        FInput I=Blind();
        Hold(R,I,Hz,3);
        assert(R.Base>2.3f && R.Base<2.6f && R.Deep==0);
        Hold(R,I,Hz,12);
        assert(R.Deep>.9f);
        const float Last=R.Total();
        FResponse Other;
        auto Open=I; Open.Open=.45f;
        Hold(Other,Open,Hz,10);
        assert(Other.Total()==0 && R.Total()==Last);
        int Exit=0;
        while (R.Total()>.02f && Exit<3*Hz)
        {
            R.Tick(Open,1.f/Hz);
            ++Exit;
        }
        assert(float(Exit)/Hz<1.4f);
        std::printf("%d Hz, 15 s %.4f EV, release %.4f s\n",Hz,Last,float(Exit)/Hz);
        for (int J=0;J<14;++J)
        {
            I=Blind();
            switch (J)
            {
            case 0:I.Cover=0;break;
            case 1:I.Day=0;break;
            case 2:I.Light=.01f;break;
            case 3:I.Centre=.02f;break;
            case 4:I.Sunward=1;break;
            case 5:I.Lit=.2f;break;
            case 6:I.Current=false;break;
            case 7:I.Light=NAN;break;
            case 8:I.Rain=.7f;break;
            case 9:I.Ground=.001f;break;
            case 10:I.Ahead=0;break;
            case 11:I.Dark=.15f;break;
            case 12:I.Elevation=.10f;break;
            case 13:I.Day=.25f;break;
            }
            R={};
            Hold(R,I,Hz,15);
            if (J<8) assert(R.Total()==0);
            assert(R.Deep==0);
        }
        I=Blind();
        auto Ground=I;
        Ground.High=.00006f;
        Ground.Light=.02435f;
        FResponse Low;
        Hold(Low,Ground,Hz,1);
        assert(Low.ExtendedRange==1.f && Low.Base>0);
        Ground.Light=.00004f;
        Hold(Low,Ground,Hz,15);
        assert(Low.ExtendedRange==1.f && Low.Total()>3.9f);
        Ground.Open=.08f;
        Low.Tick(Ground,1.f/Hz);
        assert(Low.ExtendedRange==0.f);
        Ground.Open=0;
        Low.Tick(Ground,1.f/Hz);
        assert(Low.ExtendedRange==0.f);
        I.Open=.002f;
        Hold(R,I,Hz,16);
        assert(R.Total()>3.9f);
        I.Day=0;
        R.Tick(I,.02f);
        assert(R.Total()==0);
    }
}
