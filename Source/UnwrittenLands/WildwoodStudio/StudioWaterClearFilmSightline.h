#pragma once
// Deterministic geometric candidate only, not native rendered visibility.
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
namespace WildwoodStudio::ClearFilmSightline {
struct P {double X=0,Y=0,Z=0;};
struct Sample {bool Valid=false;double Ground=0,Water=0,NZ=1;};
struct View {
    P Seat{},Eye{},Surface{},Bed{};
    double SurfaceDepth=0,IncidentCos=0,ApproxWaterPath=0,BedDepth=0;
    bool Found=false;
};
template<class Query> View Check(P Seat,P Target,Query At)
{
    View V;auto D=At(Seat.X,Seat.Y),W=At(Target.X,Target.Y);
    if(!D.Valid||!W.Valid||D.Ground-D.Water<.08||D.NZ<.94||W.Water-W.Ground<.08)return V;
    for(double X:{-.35,0.,.35})for(double Y:{-.35,0.,.35}){
        const auto Q=At(Seat.X+X,Seat.Y+Y);
        if(!Q.Valid||Q.Ground-Q.Water<.04||Q.NZ<.90||std::abs(Q.Ground-D.Ground)>.16)return V;
    }
    V.Seat={Seat.X,Seat.Y,D.Ground};V.Eye={Seat.X,Seat.Y,D.Ground+1.68};V.Surface={Target.X,Target.Y,W.Water};
    V.SurfaceDepth=W.Water-W.Ground;
    const P I{V.Surface.X-V.Eye.X,V.Surface.Y-V.Eye.Y,V.Surface.Z-V.Eye.Z};
    const double L=std::sqrt(I.X*I.X+I.Y*I.Y+I.Z*I.Z);if(L<.2||L>80.||I.Z>=-.04)return View{};
    V.IncidentCos=-I.Z/L;
    // No terrain or water surface in front of intended surface intersection.
    // This is a source-field check, not a native tree/capsule/visibility query.
    const int Steps=std::max(2,int(std::ceil(L/.10)));
    for(int K=1;K<Steps;++K){
        const double T=double(K)/Steps;const auto Q=At(V.Eye.X+I.X*T,V.Eye.Y+I.Y*T);
        const double Z=V.Eye.Z+I.Z*T;if(!Q.Valid||Q.Ground>Z-.015||(Q.Water>Q.Ground+.025&&Q.Water>Z-.005))return View{};
    }
    // Flat, actual neighboring water stage only. Never approximate cascade
    // normals as horizontal. The geometric ray models refraction into n=1.333.
    for(double X:{-.12,.12})for(double Y:{-.12,.12}){
        const auto Q=At(V.Surface.X+X,V.Surface.Y+Y);
        if(!Q.Valid||Q.Water-Q.Ground<.02||std::abs(Q.Water-W.Water)>.006)return View{};
    }
    const double Eta=1./1.333,TX=Eta*I.X/L,TY=Eta*I.Y/L,TZ=-std::sqrt(std::max(0.,1.-TX*TX-TY*TY));
    const auto Signed=[&](double T){const auto Q=At(V.Surface.X+TX*T,V.Surface.Y+TY*T);return Q.Valid?V.Surface.Z+TZ*T-Q.Ground:std::numeric_limits<double>::quiet_NaN();};
    double Prev=0.;
    for(int K=1;K<=400;++K){
        const double T=.05*double(K),S=Signed(T);if(!std::isfinite(S))return View{};
        const auto Q=At(V.Surface.X+TX*T,V.Surface.Y+TY*T);
        if(!Q.Valid||Q.Water-Q.Ground<=.001||std::abs(Q.Water-W.Water)>.01)return View{};
        if(S<=0.){
            double A=Prev,B=T;
            for(int J=0;J<18;++J){const double M=.5*(A+B),SM=Signed(M);if(!std::isfinite(SM))return View{};if(SM>0.)A=M;else B=M;}
            V.ApproxWaterPath=.5*(A+B);const double U=V.ApproxWaterPath;
            V.Bed={V.Surface.X+TX*U,V.Surface.Y+TY*U,V.Surface.Z+TZ*U};V.BedDepth=W.Water-V.Bed.Z;V.Found=true;return V;
        }
        Prev=T;
    }
    return View{};
}
struct Set {View ShallowNormal{},ShallowGrazing{},DeepGrazing{};bool Complete()const{return ShallowNormal.Found&&ShallowGrazing.Found&&DeepGrazing.Found;}};
template<class Query> Set Find(P Bank,P Lake,Query At)
{
    Set Out;const double DX=Lake.X-Bank.X,DY=Lake.Y-Bank.Y,Length=std::hypot(DX,DY);if(Length<1.)return Out;
    const double UX=DX/Length,UY=DY/Length;
    // Bounded real source seat search around bank anchor, toward lake along
    // multiple bearings. Select first eligible stable candidate, not brightness.
    for(int Side=-8;Side<=8;++Side)for(int Away=0;Away<=20;++Away){
        const P Seat{Bank.X-UX*.5*Away-UY*.5*Side,Bank.Y-UY*.5*Away+UX*.5*Side,0.};
        const auto D=At(Seat.X,Seat.Y);if(!D.Valid||D.Ground-D.Water<.08||D.NZ<.94)continue;
        for(int Heading=-2;Heading<=2;++Heading){
            const double A=.15*Heading,C=std::cos(A),S=std::sin(A),VX=C*UX-S*UY,VY=S*UX+C*UY;
            for(int Step=1;Step<=180;++Step){
                const double R=.25*Step;const P Target{Seat.X+VX*R,Seat.Y+VY*R,0.};
                const auto W=At(Target.X,Target.Y);if(!W.Valid)continue;
                const double Depth=W.Water-W.Ground,Cos=(D.Ground+1.68-W.Water)/std::hypot(R,D.Ground+1.68-W.Water);
                const bool Shallow=Depth>=.08&&Depth<=.25,Deep=Depth>=2.;
                const bool N=!Out.ShallowNormal.Found&&Shallow&&Cos>=.66;
                const bool G=!Out.ShallowGrazing.Found&&Shallow&&Cos>=.10&&Cos<=.40;
                const bool DG=!Out.DeepGrazing.Found&&Deep&&Cos>=.08&&Cos<=.40;
                if(!N&&!G&&!DG)continue;
                auto V=Check(Seat,Target,At);if(!V.Found)continue;
                // Qualify actual source-bed depth along refracted geometric ray
                // too, rather than merely depth directly underneath the target.
                if(N&&V.BedDepth>=.08&&V.BedDepth<=.40)Out.ShallowNormal=V;
                if(G&&V.BedDepth>=.08&&V.BedDepth<=.40)Out.ShallowGrazing=V;
                if(DG&&V.BedDepth>=2.)Out.DeepGrazing=V;
                if(Out.Complete())return Out;
            }
        }
    }
    return Out;
}
}
