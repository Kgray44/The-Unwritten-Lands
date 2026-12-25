#pragma once
// Read-only rendering view of a coherent, accepted atmospheric field.
// SI metres / seconds / m/s. No new RNG, weather clock, transport or waves.
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace WildwoodStudio::SurfaceWind {
struct Identity {
    std::uint64_t World=0,Terrain=0,Weather=0,Canopy=0;
    bool operator==(const Identity&) const=default;
    bool Valid() const{return World&&Terrain&&Weather;}
};
struct Node {
    bool Valid=false,Wet=false;
    Identity Id{};
    double Seconds=0,X=0,Y=0,WindX=0,WindY=0,Gust=0,FetchM=0;
};
inline bool Finite(double V){return std::isfinite(V);}
inline bool Accepted(const Node& N,double X,double Y,double T){
    return N.Valid&&N.Id.Valid()&&Finite(N.Seconds)&&std::abs(N.Seconds-T)<=.001&&
        Finite(N.X)&&Finite(N.Y)&&std::abs(N.X-X)<=.001&&std::abs(N.Y-Y)<=.001&&
        Finite(N.WindX)&&Finite(N.WindY)&&std::hypot(N.WindX,N.WindY)<=50.&&
        Finite(N.Gust)&&N.Gust>=0.&&N.Gust<=1.&&Finite(N.FetchM)&&N.FetchM>=0.&&N.FetchM<=24.;
}
struct Field {
    static constexpr int Side=9;
    static constexpr double SpacingM=8.,MaxAgeS=1.0;
    std::array<Node,Side*Side> Nodes{};
    Identity Id{};
    double OriginX=0,OriginY=0,Seconds=0;
    double GridSpacingM=SpacingM,DisplayDelayS=.5;
    unsigned ValidCount=0,WetCount=0;
    bool Valid=false;
    template<class Sample> bool Build(double CenterX,double CenterY,double Time,Sample Read,double Spacing=SpacingM){
        *this={};
        if(!Finite(CenterX)||!Finite(CenterY)||!Finite(Time)||Time<0.||std::abs(CenterX)>1.e6||std::abs(CenterY)>1.e6)return false;
        if(Spacing!=SpacingM&&Spacing!=4.)return false;
        GridSpacingM=Spacing;DisplayDelayS=Spacing==4.?.25:.5;
        OriginX=std::floor(CenterX/GridSpacingM)*GridSpacingM-4.*GridSpacingM;
        OriginY=std::floor(CenterY/GridSpacingM)*GridSpacingM-4.*GridSpacingM;
        Seconds=Time;
        for(int Y=0;Y<Side;++Y)for(int X=0;X<Side;++X){
            const double PX=OriginX+X*GridSpacingM,PY=OriginY+Y*GridSpacingM;
            auto N=Read(PX,PY,Time);
            if(!Accepted(N,PX,PY,Time))continue;
            if(!ValidCount)Id=N.Id;
            if(!(N.Id==Id)){*this={};return false;}
            Nodes[std::size_t(Y*Side+X)]=N;++ValidCount;WetCount+=unsigned(N.Wet);
        }
        Valid=ValidCount>0&&WetCount>0;return Valid;
    }
    Node Query(double X,double Y,double Time,const Identity& Expected) const{
        if(!Valid||!(Expected==Id)||!Finite(X)||!Finite(Y)||!Finite(Time)||Time<Seconds||Time-Seconds>MaxAgeS)return {};
        const double U=(X-OriginX)/GridSpacingM,V=(Y-OriginY)/GridSpacingM;
        if(U<0.||V<0.||U>Side-1||V>Side-1)return {};
        const int I=std::min(Side-2,int(std::floor(U))),J=std::min(Side-2,int(std::floor(V)));
        const double A=U-I,B=V-J;
        const std::array<double,4> Weights{(1.-A)*(1.-B),A*(1.-B),(1.-A)*B,A*B};
        const std::array<int,4> Indices{J*Side+I,J*Side+I+1,(J+1)*Side+I,(J+1)*Side+I+1};
        Node Out;Out.Id=Id;Out.Seconds=Seconds;Out.X=X;Out.Y=Y;
        double SupportWet=0.;
        for(unsigned K=0;K<4;++K){
            if(Weights[K]<=1.e-12)continue;
            const auto& N=Nodes[std::size_t(Indices[K])];
            if(!N.Valid||!(N.Id==Id))return {};
            Out.WindX+=Weights[K]*N.WindX;Out.WindY+=Weights[K]*N.WindY;Out.Gust+=Weights[K]*N.Gust;Out.FetchM+=Weights[K]*N.FetchM;
            SupportWet+=Weights[K]*double(N.Wet);
        }
        // Wet is support provenance only. Actual hydraulic contact still owns
        // whether the query lies on water, including tiny unrepresented banks.
        Out.Wet=SupportWet>0.;Out.Valid=true;return Out;
    }
};
// Only same-grid, same-owner-revision, sequential accepted snapshots.
inline bool Compatible(const Field& A,const Field& B){
    return A.Valid&&B.Valid&&A.Id==B.Id&&A.OriginX==B.OriginX&&A.OriginY==B.OriginY&&A.GridSpacingM==B.GridSpacingM&&A.DisplayDelayS==B.DisplayDelayS&&
        B.Seconds>A.Seconds&&B.Seconds-A.Seconds<=Field::MaxAgeS;
}
inline bool BlendAt(const Field& A,const Field& B,double Now,double& Blend){
    if(!Compatible(A,B)||!Finite(Now)||Now<B.Seconds||Now-B.Seconds>Field::MaxAgeS)return false;
    // Default half-second (private detail quarter-second) readback latency; no future weather
    // prediction, no extrapolation. Slight cadence jitter may hold an endpoint.
    Blend=std::clamp((Now-A.DisplayDelayS-A.Seconds)/(B.Seconds-A.Seconds),0.,1.);return true;
}
using Pixel=std::array<float,4>;
inline std::array<Pixel,Field::Side*Field::Side> Pixels(const Field& F){
    std::array<Pixel,Field::Side*Field::Side> Out{};
    if(!F.Valid)return Out;
    for(std::size_t K=0;K<Out.size();++K){
        const auto& N=F.Nodes[K];if(!N.Valid||!(N.Id==F.Id))continue;
        Out[K]={float(N.WindX),float(N.WindY),float(N.FetchM),1.f};
    }
    return Out;
}
// Conservative bounded, horizontal upwind connected wet path. The callback
// reads actual water contact and stage (metres); this does not solve fetch
// growth, moving water, a waterfall, or waves. No direction in calm.
struct FetchContact {bool Wet=false;double StageM=0.;};
template<class Contact> double UpwindFetch(double X,double Y,double WX,double WY,FetchContact Start,Contact Read){
    const double Speed=std::hypot(WX,WY);
    if(!Start.Wet||!Finite(Start.StageM)||!Finite(Speed)||Speed<=.25)return 0.;
    constexpr double Step=.5;
    double Reach=0.,Last=Start.StageM;
    for(unsigned K=1;K<=48;++K){
        const double D=K*Step;const auto Q=Read(X-D*WX/Speed,Y-D*WY/Speed);
        if(!Q.Wet||!Finite(Q.StageM)||std::abs(Q.StageM-Last)>.25)break;
        Reach=D;Last=Q.StageM;
    }
    return Reach;
}
// Consumer-side response is based on actual horizontal velocity once;
// Gust is diagnostic only (already included by Living Air), not a multiplier.
inline double OpticalResponse(const Node& N){
    if(!N.Valid)return 0.;
    const double V=std::clamp((std::hypot(N.WindX,N.WindY)-.25)/(4.5-.25),0.,1.);
    return V*V*(3.-2.*V);
}
inline Node Interpolate(const Node& A,const Node& B,double Time){
    if(!A.Valid||!B.Valid||!(A.Id==B.Id)||std::abs(A.X-B.X)>.001||std::abs(A.Y-B.Y)>.001||
       !Finite(Time)||B.Seconds<=A.Seconds||B.Seconds-A.Seconds>Field::MaxAgeS||Time<A.Seconds||Time>B.Seconds)return {};
    const double F=(Time-A.Seconds)/(B.Seconds-A.Seconds);
    Node R=A;R.Seconds=Time;R.WindX=std::lerp(A.WindX,B.WindX,F);R.WindY=std::lerp(A.WindY,B.WindY,F);R.Gust=std::lerp(A.Gust,B.Gust,F);R.FetchM=std::lerp(A.FetchM,B.FetchM,F);R.Wet=A.Wet&&B.Wet;return R;
}
}
