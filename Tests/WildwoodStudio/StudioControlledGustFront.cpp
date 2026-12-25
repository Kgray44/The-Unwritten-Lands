#include "WildwoodStudio/StudioControlledGustFront.h"
#include <cassert>
int main(){
    namespace C=WildwoodStudio::ControlledGustFront;
    const double X=14.,Y=6.;
    double First[3]={-1.,-1.,-1.};
    for(int I=0;I<3;++I){
        const double QX=X+8.*I*C::Ux,QY=Y+8.*I*C::Uy;
        assert(C::Envelope(QX,QY,0.)==0.);
        for(int N=0;N<=2400;++N){
            const double T=.01*N,V=C::Envelope(QX,QY,T);
            assert(V>=0.&&V<=1.);
            if(V>=.35&&First[I]<0.)First[I]=T;
        }
        assert(C::Envelope(QX,QY,24.)==0.);
    }
    assert(First[0]>4.&&First[2]<12.);
    assert(std::abs((First[1]-First[0])-8./C::Advection)<.02);
    assert(std::abs((First[2]-First[1])-8./C::Advection)<.02);
    assert(C::Envelope(14.-100.*C::Uy,6.+100.*C::Ux,7.)==0.);
    assert(C::Envelope(X,Y,-1.)==0.);
}
