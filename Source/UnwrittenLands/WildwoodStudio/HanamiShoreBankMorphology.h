#pragma once
// A separate candidate physical dry shoreline skin, not a simulated sediment
// history. Never changes the wet clip, water stage or natural hydraulic source.
#include "StudioAdaptiveMesh.h"
#include "StudioWaterMesh.h"
#include "StudioTerrain.h"
#include <array>
#include <map>
#include <vector>
namespace WildwoodStudio::ShoreBankMorphology {
inline constexpr double Rise=.18,Cut=.07,MaxAddedGrade=.22,MaxChangedGrade=.50,ReachM=6.;
struct P {double X=0.,Y=0.,Z=0.;};
struct Segment{P A,B;};
struct Nearest {bool Valid=false;double Distance=ReachM+1.,Stage=0.;};
struct Stats {unsigned ShoreSegments=0,ProtectedFaces=0,Raised=0,Lowered=0;double MaxRise=0.,MaxCut=0.,MaxAdded=0.,MaxGrade=0.;};
inline double S(double x){x=std::clamp(x,0.,1.);return x*x*(3.-2.*x);}
inline double Shape(double distance,double height,double rock,double moisture,double coherence){
    if(!std::isfinite(distance+height+rock+moisture+coherence)||distance<=.65||distance>=ReachM||height<=.06||height>=1.8)return 0.;
    const double outer=S((ReachM-distance)/1.8),inner=S((distance-.65)/.85);
    const double stage=S((height-.06)/.22)*S((1.8-height)/.55);
    const double sediment=(.65+.35*(1.-std::clamp(rock,0.,1.)))*(.70+.30*std::clamp(moisture,0.,1.));
    const double berm=std::max(0.,1.-std::abs(distance-2.2)/1.55);
    const double swale=std::max(0.,1.-std::abs(distance-4.25)/1.50);
    const double patch=S((coherence+.55)/1.10);
    return std::clamp((Rise*berm*berm*patch-Cut*swale*swale*(1.-.45*patch))*outer*inner*stage*sediment,-Cut,Rise);
}
inline Nearest ToSegment(P q,const Segment& e){
    const double dx=e.B.X-e.A.X,dy=e.B.Y-e.A.Y,d2=dx*dx+dy*dy;
    if(d2<=1.e-16)return {};
    const double t=std::clamp(((q.X-e.A.X)*dx+(q.Y-e.A.Y)*dy)/d2,0.,1.);
    return {true,std::hypot(q.X-e.A.X-t*dx,q.Y-e.A.Y-t*dy),e.A.Z+t*(e.B.Z-e.A.Z)};
}
inline bool SameWet(const WaterMesh& a,const WaterMesh& b){
    if(a.Indices!=b.Indices||a.SourceFaces!=b.SourceFaces||a.Vertices.size()!=b.Vertices.size()||a.Faces!=b.Faces)return false;
    for(std::size_t k=0;k<a.Vertices.size();++k){const auto& x=a.Vertices[k];const auto& y=b.Vertices[k];
        if(x.X!=y.X||x.Y!=y.Y||x.Z!=y.Z||x.Depth!=y.Depth||x.NX!=y.NX||x.NY!=y.NY||x.NZ!=y.NZ)return false;}
    return true;
}
// Explicit future candidate only; do not call from default or current Art.
// ApplyContinuousDryValley protects each actual wet-face neighborhood and
// applies the documented drainage fade; account for that exact fade here.
inline bool Apply(AdaptiveMesh& mesh,std::uint64_t Seed,Stats& Out){
    const auto& V=mesh.Vertices();const auto& I=mesh.Indices();
    if(V.empty()||I.empty()||I.size()%3)return false;
    constexpr double Bin=8.;using Key=std::pair<int,int>;std::map<Key,std::vector<Segment>> Segments;
    const auto Cell=[&](double x,double y){return Key{int(std::floor(x/Bin)),int(std::floor(y/Bin))};};
    const auto Position=[&](unsigned k){return P{mesh.X(V[k]),mesh.Y(V[k]),double(V[k].WaterM)};};
    std::vector<unsigned char> Locked(V.size(),0);
    const auto Grade=[&](unsigned a,unsigned b,unsigned c,double za,double zb,double zc){
        const double bx=mesh.X(V[b])-mesh.X(V[a]),by=mesh.Y(V[b])-mesh.Y(V[a]),cx=mesh.X(V[c])-mesh.X(V[a]),cy=mesh.Y(V[c])-mesh.Y(V[a]),det=bx*cy-by*cx;
        return std::array<double,2>{((zb-za)*cy-(zc-za)*by)/det,(bx*(zc-za)-cx*(zb-za))/det};};
    Stats Result;
    for(std::size_t k=0;k<I.size();k+=3){
        bool Wet=false,Dry=false,Protect=false;std::array<double,3> H{};std::array<unsigned,3> J={I[k],I[k+1],I[k+2]};
        for(unsigned n=0;n<3;++n){const auto& A=V[J[n]];H[n]=double(A.WaterM)-A.HeightM;Wet|=H[n]>0.;Dry|=H[n]<=0.;Protect|=A.Channel||H[n]>=-.025;}
        const auto G=Grade(J[0],J[1],J[2],V[J[0]].HeightM,V[J[1]].HeightM,V[J[2]].HeightM);
        Protect|=std::hypot(G[0],G[1])>.38;
        if(Protect){++Result.ProtectedFaces;for(auto j:J)Locked[j]=1;}
        if(!Wet||!Dry)continue;
        std::array<P,3> C{};unsigned N=0;
        for(unsigned n=0;n<3;++n){const unsigned m=(n+1)%3;if((H[n]>0.)==(H[m]>0.))continue;
            const auto a=Position(J[n]),b=Position(J[m]);const double t=H[n]/(H[n]-H[m]);const P q{std::lerp(a.X,b.X,t),std::lerp(a.Y,b.Y,t),std::lerp(a.Z,b.Z,t)};
            if(N&&std::hypot(C[N-1].X-q.X,C[N-1].Y-q.Y)<1.e-10)continue;
            if(N>=C.size())return false;C[N++]=q;}
        if(N!=2||std::hypot(C[0].X-C[1].X,C[0].Y-C[1].Y)<=1.e-10)continue;
        ++Result.ShoreSegments;const Segment e{C[0],C[1]};
        const auto lo=Cell(std::min(e.A.X,e.B.X),std::min(e.A.Y,e.B.Y)),hi=Cell(std::max(e.A.X,e.B.X),std::max(e.A.Y,e.B.Y));
        for(int y=lo.second;y<=hi.second;++y)for(int x=lo.first;x<=hi.first;++x)Segments[{x,y}].push_back(e);
    }
    if(!Result.ShoreSegments)return false;
    std::vector<double> Requested(V.size(),0.),Faded(V.size(),0.);
    const auto Fade=[](const AdaptiveVertex& q){return S(double(q.DrainageM)/3.);};
    for(std::size_t i=0;i<V.size();++i){
        const auto& A=V[i];if(Locked[i]||A.Channel||A.NZ<=.02||A.DrainageM<=.35||std::hypot(A.NX,A.NY)/A.NZ>.38)continue;
        const P q{mesh.X(A),mesh.Y(A),A.HeightM};const auto key=Cell(q.X,q.Y);Nearest Near;
        for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){const auto it=Segments.find({key.first+x,key.second+y});if(it==Segments.end())continue;
            for(const auto& e:it->second){const auto n=ToSegment(q,e);if(n.Valid&&n.Distance<Near.Distance)Near=n;}}
        if(!Near.Valid||Near.Distance>=ReachM)continue;
        const double patch=Noise(Seed,q.X+.37,q.Y-.89,8.6,89417);
        Requested[i]=Shape(Near.Distance,q.Z-Near.Stage,A.Rock,A.Moisture,patch);
        Faded[i]=Requested[i]*Fade(A);
    }
    // Grade-limited exact dry deformation, no arbitrary obstacle or altered wet face.
    for(unsigned sweep=0;sweep<24;++sweep){bool Changed=false;
        for(std::size_t k=0;k<I.size();k+=3){const auto a=I[k],b=I[k+1],c=I[k+2];if(Faded[a]==0.&&Faded[b]==0.&&Faded[c]==0.)continue;
            const auto G=Grade(a,b,c,V[a].HeightM,V[b].HeightM,V[c].HeightM),D=Grade(a,b,c,Faded[a],Faded[b],Faded[c]);
            if(std::hypot(D[0],D[1])<=MaxAddedGrade-.0001&&std::hypot(G[0]+D[0],G[1]+D[1])<=MaxChangedGrade-.0001)continue;
            for(auto j:{a,b,c}){Requested[j]*=.5;Faded[j]*=.5;}Changed=true;}
        if(!Changed)break;
    }
    for(std::size_t i=0;i<V.size();++i){
        const double H=V[i].HeightM,T=std::clamp(double(V[i].DrainageM)/3.,0.,1.),Target=H+Requested[i];
        const double Applied=H+(Target-H)*T*T*(3.-2.*T);
        const double Delta=Locked[i]?0.:double(float(std::max(Applied,double(V[i].WaterM)+.025)))-H;Faded[i]=Delta;
        if(!std::isfinite(Delta)||Delta>Rise+.00002||Delta< -Cut-.00002||(Locked[i]&&Delta!=0.)||
           (Delta!=0.&&double(V[i].HeightM)+Delta<=double(V[i].WaterM)+.025))return false;
        Result.Raised+=Delta>.001;Result.Lowered+=Delta<-.001;Result.MaxRise=std::max(Result.MaxRise,Delta);Result.MaxCut=std::max(Result.MaxCut,-Delta);}
    for(std::size_t k=0;k<I.size();k+=3){const auto a=I[k],b=I[k+1],c=I[k+2];if(Faded[a]==0.&&Faded[b]==0.&&Faded[c]==0.)continue;
        const auto G=Grade(a,b,c,V[a].HeightM,V[b].HeightM,V[c].HeightM),D=Grade(a,b,c,Faded[a],Faded[b],Faded[c]);
        Result.MaxAdded=std::max(Result.MaxAdded,std::hypot(D[0],D[1]));Result.MaxGrade=std::max(Result.MaxGrade,std::hypot(G[0]+D[0],G[1]+D[1]));}
    if(!Result.Raised||!Result.Lowered||Result.MaxAdded>MaxAddedGrade+.0002||Result.MaxGrade>MaxChangedGrade+.0002)return false;
    std::vector<float> Expected(V.size());for(std::size_t i=0;i<V.size();++i)Expected[i]=float(double(V[i].HeightM)+Faded[i]);
    const auto Before=BuildWaterMesh(mesh,true);
    if(!mesh.ApplyContinuousDryValley([&](const AdaptiveVertex& A){return double(A.HeightM)+Requested[std::size_t(&A-V.data())];}))return false;
    for(std::size_t i=0;i<V.size();++i)if(V[i].HeightM!=Expected[i])return false;
    if(!SameWet(Before,BuildWaterMesh(mesh,true)))return false;
    Out=Result;return true;
}
}
