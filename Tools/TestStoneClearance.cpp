#include "../Source/UnwrittenLands/StoneClearance.h"
#include <cassert>
#include <cstdio>
#include <random>
using Coast::StoneOutline;

int main()
{
    StoneOutline Rock,Grass;
    Rock.Include(-100,-100);
    Rock.Include(100,100);
    Rock.Include(100,-100);
    Rock.Include(-100,100);
    Grass.Include(60,50);
    Grass.Include(-60,50);
    Grass.Include(60,-50);
    Grass.Include(-60,-50);
    assert(Rock.EdgeGap(0,0)==-100.);
    assert(Rock.EdgeGap(-100,10)==0.);
    assert(Rock.EdgeGap(170,0)==70.);
    assert(std::abs(Rock.EdgeGap(-140,-140)-40.*std::sqrt(2.))<1.e-9);
    int face=-1;
    Rock.EdgeGap(-140,-140,&face);
    assert(face==5);
    Rock.EdgeGap(170,0,&face);
    assert(face==0);
    for (int i=0;i<StoneOutline::Directions;++i)
    {
        double angle=StoneOutline::Yaw(i)*3.141592653589793/180.;
        assert(std::abs(std::cos(angle)-Rock.X[i])<1.e-12);
        assert(std::abs(std::sin(angle)-Rock.Y[i])<1.e-12);
        assert(Rock.X[i^4]==-Rock.X[i] && Rock.Y[i^4]==-Rock.Y[i]);
    }
    assert(Rock.Fit(Grass,0,0,43)==0);
    assert(Rock.Fit(Grass,140,0,43)==0);
    assert(std::abs(Rock.Fit(Grass,140,0,43,18)-.5)<1.e-9);
    Rock.Bank=true;
    assert(Rock.Fit(Grass,140,0,43,18)==0);
    Rock.Bank=false;
    assert(Rock.Fit(Grass,174,0,43)==.5);
    assert(Rock.Fit(Grass,-174,0,43)==.5);
    assert(Rock.Fit(Grass,0,-194,43)==1);
    assert(Rock.Fit(Grass,204,0,43)==1);
    assert(Rock.Fit(Grass,180,0,0)==1);
    std::mt19937 Gen(306);
    std::uniform_real_distribution<double> Rand(-1.,1.);
    int Cut=0,Trimmed=0,Full=0,Closer=0;
    for (int Trial=0;Trial<100000;++Trial)
    {
        // Offset across positive and negative 12 m tile boundaries.
        double CX=1200.*(Trial%5-2)+Rand(Gen)*150.;
        double CY=1200.*(Trial%7-3)+Rand(Gen)*150.;
        double A=Rand(Gen)*3.14,B=Rand(Gen)*3.14;
        double X=CX+Rand(Gen)*320.,Y=CY+Rand(Gen)*320.;
        StoneOutline S,G;
        double SX[4],SY[4],GX[4],GY[4];
        for (int J=0;J<4;++J)
        {
            double U=J&1 ? 120. : -110.,V=J&2 ? 57. : -65.;
            SX[J]=CX+U*cos(A)-V*sin(A);
            SY[J]=CY+U*sin(A)+V*cos(A);
            GX[J]=U*cos(B)-V*sin(B);
            GY[J]=U*sin(B)+V*cos(B);
            S.Include(SX[J],SY[J]);
            G.Include(GX[J],GY[J]);
        }
        double K=S.Fit(G,X,Y,43.);
        S.Bank=true;
        const double eight=S.Fit(G,X,Y,43.);
        S.Bank=false;
        assert(K>=eight);
        if (K>eight) ++Closer;
        assert((K>0.)==(S.EdgeGap(X,Y)>44.));
        const double Travel=3.+(Trial%122);
        const double Short=S.Fit(G,X,Y,43.,Travel);
        assert(Short>=K && Short<=1.);
        if (Short>0.)
        {
            bool Clear=false;
            for (int I=0;I<StoneOutline::Directions;++I)
                Clear|=X*S.X[I]+Y*S.Y[I]-S.Limits[I]-Short*G.Limits[I^4]
                       >=.999999+std::min(43.,Short*Travel);
            assert(Clear);
        }
        if (K<.32) { ++Cut; continue; }
        if (K<1.) ++Trimmed; else ++Full;
        // Independently measure full corner separation at the returned size.
        bool Clear=false;
        for (int I=0;I<16;++I)
        {
            double DX=cos(I*3.141592653589793/8),DY=sin(I*3.141592653589793/8);
            double Nearest=1.e30;
            for (int J=0;J<4;++J)
            for (int L=0;L<4;++L)
                Nearest=std::min(Nearest,(X+K*GX[J]-SX[L])*DX+(Y+K*GY[J]-SY[L])*DY);
            Clear|=Nearest>=43.999999;
        }
        assert(Clear);
    }
    assert(Cut && Trimmed && Full && Closer);
    printf("%d pairs gain room with sixteen support planes\n",Closer);
    printf("PASS rotated pairs only: %d full %d trimmed %d excluded\n",Full,Trimmed,Cut);
}
