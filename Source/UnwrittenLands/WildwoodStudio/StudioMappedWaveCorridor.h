#pragma once
#include "StudioControlledGustFront.h"
#include "StudioWaveAction.h"
#include <array>
#include <optional>
namespace WildwoodStudio::MappedWaveCorridor {
// Fixed geography, not a camera-following wave field. The domain is selected
// before any weather arm and the exact source collision must be checked natively.
struct Point {double X=0.,Y=0.,Z=0.;};
struct Surface {bool Valid=false,Wet=false,Channel=false;double Bed=0.,Stage=0.,Depth=0.,NZ=0.;};
struct Plan {
    Point Center{},Eye{},GustOrigin{};std::array<Point,3> WetStations{};
    double OriginX=0.,OriginY=0.,Spacing=2.;unsigned WetCells=0;
    double SightDistance=0.;bool Valid=false;
};
inline bool Wet(const Surface& Q,double Stage){
    return Q.Valid&&Q.Wet&&!Q.Channel&&std::isfinite(Q.Bed+Q.Stage+Q.Depth)&&Q.Depth>=.25&&std::abs(Q.Stage-Stage)<=.025;
}
inline bool Dry(const Surface& Q){
    return Q.Valid&&!Q.Wet&&!Q.Channel&&Q.Depth<=.001&&Q.NZ>=.95&&std::isfinite(Q.Bed);
}
template<class Query> std::optional<Plan> Find(double LakeX,double LakeY,double Stage,const Query& Q){
    if(!std::isfinite(LakeX+LakeY+Stage))return {};
    constexpr double Ux=ControlledGustFront::Ux,Uy=ControlledGustFront::Uy;
    // Same existing 11x11 two-metre action domain and three 3m wet patches.
    // Candidate centers use a stable 4m world-space lake roster.
    for(int Ring=0;Ring<=14;++Ring)for(int I=-Ring;I<=Ring;++I)for(int J=-Ring;J<=Ring;++J){
        if(std::max(std::abs(I),std::abs(J))!=Ring)continue;
        Plan P;P.Center={LakeX+4.*I,LakeY+4.*J,Stage};P.OriginX=P.Center.X-11.;P.OriginY=P.Center.Y-11.;
        P.GustOrigin={P.Center.X-14.*Ux,P.Center.Y-14.*Uy,Stage};
        bool Supported=true;
        for(int i=0;i<3;++i){
            const double T=6.*(i-1);auto& S=P.WetStations[std::size_t(i)];S={P.Center.X+T*Ux,P.Center.Y+T*Uy,Stage};
            for(int A=-1;A<=1;++A)for(int B=-1;B<=1;++B)
                if(!Wet(Q(S.X+A*1.5,S.Y+B*1.5),Stage))Supported=false;
        }
        for(int I0=-12;I0<=12;++I0){const double t=.5*I0;
            if(!Wet(Q(P.Center.X+t*Ux,P.Center.Y+t*Uy),Stage))Supported=false;}
        if(!Supported)continue;
        const auto Hydro=[&](double X,double Y){const auto V=Q(X,Y);return WaveAction::Hydro{V.Valid,V.Wet,V.Depth,V.Wet?V.Stage:V.Bed};};
        const auto D=WaveAction::BuildDomain(1,1,11,P.OriginX,P.OriginY,P.Spacing,Hydro);
        if(!D)continue;
        for(const auto& Cell:D->Cells)P.WetCells+=unsigned(Cell.Wet);
        if(P.WetCells<36)continue;
        const auto CellAt=[&](Point S){return std::array<int,2>{int(std::floor((S.X-P.OriginX)/2.)),int(std::floor((S.Y-P.OriginY)/2.))};};
        std::array<bool,121> Seen{};std::array<std::array<int,2>,121> Queue{};unsigned Count=0,Read=0;
        const auto First=CellAt(P.WetStations[0]);if(!D->Bounds(First[0],First[1])||!D->Cells[D->Index(First[0],First[1])].Wet)continue;
        Queue[Count++]=First;Seen[D->Index(First[0],First[1])]=true;
        while(Read<Count){const auto C=Queue[Read++];for(const auto Delta:std::array<std::array<int,2>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){
            const int X1=C[0]+Delta[0],Y1=C[1]+Delta[1];if(!D->Face(C[0],C[1],X1,Y1))continue;
            const auto K=D->Index(X1,Y1);if(!Seen[K]){Seen[K]=true;Queue[Count++]={X1,Y1};}}}
        for(const auto S:P.WetStations){const auto C=CellAt(S);if(!D->Bounds(C[0],C[1])||!Seen[D->Index(C[0],C[1])])Supported=false;}
        if(!Supported)continue;
        // Exact dry, supported camera footprint and terrain line of sight to
        // each wet patch. No foliage occlusion or native raster is claimed.
        for(int Dist=16;Dist<=96;Dist+=4)for(int A=0;A<32;++A){
            const double Angle=6.28318530717958647692*double(A)/32.,X=P.Center.X+Dist*std::cos(Angle),Y=P.Center.Y+Dist*std::sin(Angle);
            const auto Seat=Q(X,Y);if(!Dry(Seat))continue;
            bool Clear=true;for(int K=0;K<8;++K){const double T=6.28318530717958647692*K/8.;const auto V=Q(X+.35*std::cos(T),Y+.35*std::sin(T));
                if(!Dry(V)||std::abs(V.Bed-Seat.Bed)>.11)Clear=false;}
            if(!Clear)continue;
            const Point Eye{X,Y,Seat.Bed+1.65};const double DC=std::hypot(P.Center.X-X,P.Center.Y-Y);
            for(const auto& S:P.WetStations){
                const double L=std::hypot(S.X-X,S.Y-Y);
                const double Dot=((S.X-X)*(P.Center.X-X)+(S.Y-Y)*(P.Center.Y-Y))/(L*DC);
                if(Dot<std::cos(25.*3.14159265358979323846/180.)){Clear=false;break;}
                const int N=int(std::ceil(L));
                for(int K=1;K<N;++K){const double t=double(K)/N;const auto V=Q(X+(S.X-X)*t,Y+(S.Y-Y)*t);
                    const double Z=Eye.Z+(S.Z+.07-Eye.Z)*t;
                    if(!V.Valid||V.Bed>Z-.04||(V.Wet&&V.Stage>Z-.02)){Clear=false;break;}}
                if(!Clear)break;
            }
            if(Clear){P.Eye=Eye;P.SightDistance=DC;P.Valid=true;
                // First candidate at the nearest deterministic lake ring; all
                // seats alternative actual native trace, no optimizer wiggle.
                return P;}
        }
    }
    return {};
}
}
