#pragma once
#include "StudioBedrockTriangleSeat.h"
#include <array>
#include <vector>
#include <cstdint>
#include <map>
namespace WildwoodStudio::PetalAggregate {
namespace B=BedrockTriangleSeat;
inline constexpr int PeriodCells=28,MaximumPatchSide=200;
inline constexpr double PitchM=.01,PeriodM=.28,MaximumSourceHeightM=.01;
inline constexpr unsigned MaximumPatchTriangles=100000;
inline constexpr double MaximumLodSourceErrorM=.001;
struct Atlas {
    std::array<float,PeriodCells*PeriodCells> HeightM{},AlphaArea{};
    std::array<std::uint8_t,32> SourceDigest{},MaterialAtlasDigest{};
    bool ExactSourceProof=false;
    bool Valid()const{
        if(!ExactSourceProof||!std::any_of(SourceDigest.begin(),SourceDigest.end(),[](auto x){return x!=0;})||
           !std::any_of(MaterialAtlasDigest.begin(),MaterialAtlasDigest.end(),[](auto x){return x!=0;}))return false;
        for(unsigned i=0;i<HeightM.size();++i)if(!std::isfinite(HeightM[i]+AlphaArea[i])||HeightM[i]<0||HeightM[i]>MaximumSourceHeightM||AlphaArea[i]<0||AlphaArea[i]>1)return false;
        return true;
    }
};
inline int SignedPhase(int x){const int q=x%PeriodCells;return q<0?q+PeriodCells:q;}
inline unsigned Phase(int x,int y){return unsigned(SignedPhase(y)*PeriodCells+SignedPhase(x));}
struct Site {bool Valid=false,Wet=false,Channel=false;double GroundM=0.,Slope=0.,NormalZ=0.;};
inline bool Eligible(const Site& S){return S.Valid&&!S.Wet&&!S.Channel&&std::isfinite(S.GroundM+S.Slope+S.NormalZ)&&S.Slope<=.45&&S.NormalZ>=.90;}
struct Habitat {
    double FloweringCrown=0.,Shelter=0.,Moisture=0.,Exposure=0.,Rock=0.;
    bool NativeFloweringOwner=false,Clear=false;
};
// Owner supplies actual CrownFall footprint/lee/physical habitat. A stable
// broad/detail world field determines which real source patches are present,
// never based on the camera or requested LOD. Nothing is painted outside it.
inline bool EcologicalCell(const Habitat& H,double Broad,double Detail){
    if(!H.NativeFloweringOwner||!H.Clear||!std::isfinite(H.FloweringCrown+H.Shelter+H.Moisture+H.Exposure+H.Rock+Broad+Detail))return false;
    if(H.FloweringCrown<.25||H.Moisture<.14||H.Exposure>.84||H.Rock>.70)return false;
    return .74*std::clamp(Broad,0.,1.)+.26*std::clamp(Detail,0.,1.)+.08*std::clamp(H.Shelter,0.,1.)>=.56;
}
struct Patch {
    std::uint64_t Id=0;int X=0,Y=0,W=0,H=0; // fixed signed centimetre lattice, camera-independent
    std::array<std::uint8_t,20> TerrainDigest{};
};
struct Vertex {B::P Position;double U=0.,V=0.,GroundM=0.;};
struct Mesh {
    bool Valid=false;std::uint64_t Id=0;
    std::vector<Vertex> Vertices;
    std::vector<std::array<unsigned,3>> Triangles;
    std::vector<std::uint8_t> CanonicalCells;
    unsigned FineCells=0;double AreaM2=0.,SourceAlphaAreaM2=0.,MaximumThicknessM=0.;
};
struct Block{int X=0,Y=0,Step=1;};
inline double Ground(const B::P& P,const B::Facet& F,bool& valid){
    const auto W=B::Bary(P,F);double z=0.,water=0.;
    for(unsigned k=0;k<3;++k){if(F[k].Channel)valid=false;z+=W[k]*F[k].Position.Z;water+=W[k]*F[k].Water;}
    valid&=std::isfinite(z+water)&&water-z<=.001+1.e-8;return z;
}
// A complete exact intersection with the actual final terrain. Every affine
// difference has extrema at polygon vertices: no floating planar shelf, no
// terrain penetration, no hidden wet triangle under a coarse block.
template<class Visit> bool Supported(const B::Triangle& T,const Visit& visit,double maxThickness){
    const double expected=std::abs(B::Cross(B::Sub(T[1],T[0]),B::Sub(T[2],T[0])))*.5;
    if(expected<=1.e-12)return false;
    double covered=0.;bool valid=true;
    if(!visit(B::Bounds(T),[&](const B::Facet& F){
        const auto P=B::Overlap(T,F);if(!P.Valid){valid=false;return false;}
        const double a=B::Area(P);if(a<=1.e-12)return true;covered+=a;
        for(unsigned k=0;k<P.Count;++k){
            const auto U=P.V[k];const double dz=U.Z-Ground(U,F,valid);
            if(!valid||dz< -0.00005||dz>maxThickness+.00005){valid=false;return false;}
        }
        return true;
    })||!valid)return false;
    return std::abs(covered-expected)<=std::max(1.e-9,expected*1.e-6);
}
// Canonical one-centimetre occupancy is independent of camera or LOD. Merge
// only full blocks; outer and mixed-resolution edges retain the same lattice
// vertices. Native owner must still use the exact final mesh and dry permit.
template<class Query,class Permit,class Visit> Mesh Build(const Patch& P,const Atlas& A,
    const std::array<std::uint8_t,20>& CurrentDigest,int RequestedStride,
    const Query& query,const Permit& permit,const Visit& visit)
{
    Mesh Out;Out.Id=P.Id;
    if(!P.Id||P.TerrainDigest!=CurrentDigest||!std::any_of(CurrentDigest.begin(),CurrentDigest.end(),[](auto x){return x!=0;})||
       !A.Valid()||P.W<=0||P.H<=0||P.W>MaximumPatchSide||P.H>MaximumPatchSide||
       (RequestedStride!=1&&RequestedStride!=2&&RequestedStride!=4))return Out;
    const auto Index=[&](int x,int y){return std::size_t(y*P.W+x);};
    const auto NodeIndex=[&](int x,int y){return std::size_t(y*(P.W+1)+x);};
    std::vector<Site> Nodes(std::size_t(P.W+1)*(P.H+1));
    for(int y=0;y<=P.H;++y)for(int x=0;x<=P.W;++x)Nodes[NodeIndex(x,y)]=query((P.X+x)*PitchM,(P.Y+y)*PitchM);
    Out.CanonicalCells.resize(std::size_t(P.W)*P.H);
    for(int y=0;y<P.H;++y)for(int x=0;x<P.W;++x){
        bool ok=permit((P.X+x)*PitchM,(P.Y+y)*PitchM,(P.X+x+1)*PitchM,(P.Y+y+1)*PitchM);
        for(int dy:{0,1})for(int dx:{0,1})ok&=Eligible(Nodes[NodeIndex(x+dx,y+dy)]);
        const unsigned Phase0=Phase(P.X+x,P.Y+y);
        // Full authentic alpha controls the visible deposit. Entirely empty
        // source cells remain absent; no invented coverage at dry boundaries.
        if(!ok||A.AlphaArea[Phase0]<=0)continue;
        Out.CanonicalCells[Index(x,y)]=1;++Out.FineCells;
        Out.SourceAlphaAreaM2+=double(A.AlphaArea[Phase0])*PitchM*PitchM;
    }
    Out.AreaM2=Out.FineCells*PitchM*PitchM;if(!Out.FineCells)return Out;
    double Max=0.;for(auto h:A.HeightM)Max=std::max(Max,double(h));if(Max<=0)return Out;
    for(int stride=RequestedStride;stride>=1;stride/=2){
        Out.Vertices.clear();Out.Triangles.clear();Out.MaximumThicknessM=0.;
        std::vector<int> Owner(Out.CanonicalCells.size(),-1);
        std::vector<Block> Blocks;
        for(int y=0;y<P.H;++y)for(int x=0;x<P.W;++x){
            if(!Out.CanonicalCells[Index(x,y)]||Owner[Index(x,y)]>=0)continue;
            int S=stride;
            for(;S>1;S/=2){
                if((P.X+x)%S||(P.Y+y)%S||x+S>P.W||y+S>P.H)continue;
                bool full=true;for(int dy=0;dy<S;++dy)for(int dx=0;dx<S;++dx)full&=Out.CanonicalCells[Index(x+dx,y+dy)]&&Owner[Index(x+dx,y+dy)]<0;
                if(full)break;
            }
            const int id=int(Blocks.size());Blocks.push_back({x,y,S});
            for(int dy=0;dy<S;++dy)for(int dx=0;dx<S;++dx)Owner[Index(x+dx,y+dy)]=id;
        }
        std::map<std::pair<int,int>,unsigned> Vertices;
        const auto V=[&](int x,int y){
            const auto K=std::make_pair(x,y);auto found=Vertices.find(K);if(found!=Vertices.end())return found->second;
            const auto& N=Nodes[NodeIndex(x,y)];const double h=A.HeightM[Phase(P.X+x,P.Y+y)];
            const unsigned i=unsigned(Out.Vertices.size());Vertices.emplace(K,i);
            Out.Vertices.push_back({{(P.X+x)*PitchM,(P.Y+y)*PitchM,N.GroundM+h},
                double(P.X+x)/PeriodCells,double(P.Y+y)/PeriodCells,N.GroundM});
            Out.MaximumThicknessM=std::max(Out.MaximumThicknessM,h);return i;
        };
        bool Valid=true;
        const auto Emit=[&](unsigned a,unsigned b,unsigned c){
            if(Out.Triangles.size()>=MaximumPatchTriangles){Valid=false;return;}
            const B::Triangle T{Out.Vertices[a].Position,Out.Vertices[b].Position,Out.Vertices[c].Position};
            const B::Box Bounds=B::Bounds(T);
            const int ax=std::max(0,int(std::llround(Bounds.X0/PitchM))-P.X), bx=std::min(P.W,int(std::llround(Bounds.X1/PitchM))-P.X);
            const int ay=std::max(0,int(std::llround(Bounds.Y0/PitchM))-P.Y), by=std::min(P.H,int(std::llround(Bounds.Y1/PitchM))-P.Y);
            const double D=B::Cross(B::Sub(T[1],T[0]),B::Sub(T[2],T[0]));
            if(std::abs(D)<=1.e-12){Valid=false;return;}
            for(int y=ay;y<=by&&Valid;++y)for(int x=ax;x<=bx&&Valid;++x){
                const B::P Q{(P.X+x)*PitchM,(P.Y+y)*PitchM,0.};
                const double u=B::Cross(B::Sub(Q,T[0]),B::Sub(T[2],T[0]))/D;
                const double v=B::Cross(B::Sub(T[1],T[0]),B::Sub(Q,T[0]))/D;
                if(u< -1.e-8||v< -1.e-8||u+v>1.+1.e-8)continue;
                const double Height=(1.-u-v)*T[0].Z+u*T[1].Z+v*T[2].Z-Nodes[NodeIndex(x,y)].GroundM;
                if(std::abs(Height-double(A.HeightM[Phase(P.X+x,P.Y+y)]))>MaximumLodSourceErrorM)Valid=false;
            }
            if(!Valid||!Supported(T,visit,Max)){Valid=false;return;}Out.Triangles.push_back({a,b,c});
        };
        const auto Neighbor=[&](int x,int y){if(x<0||y<0||x>=P.W||y>=P.H)return 1;const int i=Owner[Index(x,y)];return i<0?1:Blocks[std::size_t(i)].Step;};
        for(const auto& K:Blocks){
            if(!Valid)break;const int x=K.X,y=K.Y,s=K.Step;
            int bottom=s,top=s,left=s,right=s;
            for(int i=0;i<s;++i){bottom=std::min(bottom,Neighbor(x+i,y-1));top=std::min(top,Neighbor(x+i,y+s));left=std::min(left,Neighbor(x-1,y+i));right=std::min(right,Neighbor(x+s,y+i));}
            std::vector<unsigned> Ring;
            for(int i=0;i<s;i+=bottom)Ring.push_back(V(x+i,y));
            for(int i=0;i<s;i+=right)Ring.push_back(V(x+s,y+i));
            for(int i=0;i<s;i+=top)Ring.push_back(V(x+s-i,y+s));
            for(int i=0;i<s;i+=left)Ring.push_back(V(x,y+s-i));
            if(Ring.size()==4){Emit(Ring[0],Ring[1],Ring[2]);if(Valid)Emit(Ring[0],Ring[2],Ring[3]);}
            else if(s>1){const unsigned C=V(x+s/2,y+s/2);for(std::size_t i=0;i<Ring.size()&&Valid;++i)Emit(Ring[i],Ring[(i+1)%Ring.size()],C);}
            else Valid=false;
        }
        if(Valid&&!Out.Triangles.empty()){Out.Valid=true;return Out;}
        // A coarse block crossing real terrain relief may not seat. Rebuild
        // the same canonical footprint at finer stride, never change habitat.
    }
    Out.Vertices.clear();Out.Triangles.clear();return Out;
}
// Near individual petal overlays use the same fixed patch and actual aggregate
// triangle, not an arbitrary vertical offset. Native must independently
// establish this exact mesh is registered and its terrain owner remains current.
inline bool ReadTop(const Mesh& M,double X,double Y,double& TopM){
    if(!M.Valid||!std::isfinite(X+Y))return false;
    bool Found=false;double Z=0.;
    for(const auto& I:M.Triangles){
        const auto a=M.Vertices[I[0]].Position,b=M.Vertices[I[1]].Position,c=M.Vertices[I[2]].Position;
        const B::P P{X,Y,0.};
        const double D=B::Cross(B::Sub(b,a),B::Sub(c,a));if(std::abs(D)<=1.e-12)continue;
        const double U=B::Cross(B::Sub(P,a),B::Sub(c,a))/D,V=B::Cross(B::Sub(b,a),B::Sub(P,a))/D;
        if(U< -1.e-8||V< -1.e-8||U+V>1.+1.e-8)continue;
        const double Q=(1.-U-V)*a.Z+U*b.Z+V*c.Z;
        if(Found&&std::abs(Q-Z)>.00005)return false;
        Found=true;Z=Q;
    }
    if(!Found)return false;TopM=Z;return true;
}

}
