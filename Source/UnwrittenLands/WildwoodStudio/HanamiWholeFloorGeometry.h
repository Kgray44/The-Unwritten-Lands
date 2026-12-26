#pragma once
#include "StudioAdaptiveMesh.h"
#include "StudioTerrain.h"
#include <array>
#include <vector>

namespace WildwoodStudio::WholeFloorGeometry {
// Tiny visual *geometry*, separate from real 18cm shared physical terrain.
// Source maps are relative, not metre-calibrated. No new collision/stock/roots.
inline constexpr int TileM=4,Grid=32,HeightSide=128;
inline constexpr double CellM=double(TileM)/Grid,MinClearM=.001,MaxRiseM=.008;
inline constexpr unsigned ResidentCap=25,FaceCap=145000;
enum class Role:unsigned { OvergrownSoil,Leaf,Moss,Grass,Count };
struct Field {
    double TileMetres=0,P10=0,P90=0,AuthoredAmplitudeM=0;
    std::array<std::vector<std::uint16_t>,3> Filtered; // periodic .125/.0625/.03125 m source filter
    bool Valid()const{
        if(!(TileMetres>.1&&P10>=0&&P90<=1.&&P90>P10&&AuthoredAmplitudeM>0&&AuthoredAmplitudeM<=MaxRiseM-MinClearM))return false;
        for(const auto& a:Filtered)if(a.size()!=std::size_t(HeightSide)*HeightSide)return false;
        return true;
    }
    double At(unsigned tier,double x,double y)const{
        if(tier>2||!std::isfinite(x+y)||!Valid())return -1.;
        x=(x/TileMetres-std::floor(x/TileMetres))*HeightSide-.5;
        y=(y/TileMetres-std::floor(y/TileMetres))*HeightSide-.5;
        const int i=int(std::floor(x)),j=int(std::floor(y));
        const auto get=[&](int u,int v){return double(Filtered[tier][std::size_t((v+HeightSide)%HeightSide)*HeightSide+std::size_t((u+HeightSide)%HeightSide)])/65535.;};
        return AuthoredAmplitudeM*Sat((Lerp(Lerp(get(i,j),get(i+1,j),x-i),Lerp(get(i,j+1),get(i+1,j+1),x-i),y-j)-P10)/(P90-P10));
    }
};
struct Sources {std::array<Field,unsigned(Role::Count)> Maps;bool GrassMaterialAdmitted=false;bool Valid()const{for(const auto& f:Maps)if(!f.Valid())return false;return true;}};
struct Seat {
    bool Valid=false,Wet=false,Channel=false;
    double HeightM=0,NormalZ=1,Moisture=0,Canopy=0,Rock=0,Exposure=0,DepthM=0;
    double MappedRegion=0,MappedGrass=0;
};
inline bool Dry(const Seat& s){return s.Valid&&!s.Wet&&!s.Channel&&s.DepthM<=.001&&s.NormalZ>=.70&&std::isfinite(s.HeightM+s.Moisture+s.Canopy+s.Rock+s.Exposure);}
inline std::array<double,4> Weights(const Seat& s,bool grassAdmitted){
    const double shade=Smooth(.25,.72,s.Canopy);
    const double moss=shade*Smooth(.45,.83,s.Moisture);
    const double leaves=shade*(1.-moss);
    const double grass=grassAdmitted?(1.-shade)*Smooth(.28,.62,s.Moisture)*Smooth(.28,.70,s.Exposure):0.;
    const double soil=std::max(0.,1.-moss-leaves-grass);
    return {soil,leaves,moss,grass};
}
// Exact same hash/noise and gate as StudioHanamiMeadowSurface.py.
inline double MeadowHash(int x,int y){
    std::uint32_t h=std::uint32_t(x)*0x9e3779b9u+std::uint32_t(y)*0x85ebca6bu+0x61c88647u;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;
    return double(h&0xffffffu)/16777215.;
}
inline double MeadowNoise(double x,double y,double scale){
    x/=scale;y/=scale;const int i=int(std::floor(x)),j=int(std::floor(y));
    const double a=Smooth(0.,1.,x-i),b=Smooth(0.,1.,y-j);
    return Lerp(Lerp(MeadowHash(i,j),MeadowHash(i+1,j),a),Lerp(MeadowHash(i,j+1),MeadowHash(i+1,j+1),a),b);
}
inline double MeadowWeight(const Seat& h,double x,double y){
    const double patch=.75*MeadowNoise(x+19.5,y-47.2,3.3)+.25*MeadowNoise(x-21.,y+7.,.9);
    return .95*Smooth(.24,.62,h.MappedRegion)*Smooth(.20,.60,h.MappedGrass)*(1.-Smooth(.40,.78,h.Canopy))*
        Smooth(.20,.48,h.Moisture)*(1.-Smooth(.22,.57,h.Rock))*(.70+.30*Smooth(.25,.58,patch));
}
inline std::array<double,4> GreenWeights(const Seat& h,double x,double y){
    auto w=Weights(h,false);const double g=MeadowWeight(h,x,y);
    for(unsigned i=0;i<3;++i)w[i]*=1.-g;w[3]=g;return w;
}
inline double Rise(const Sources& s,const Seat& h,unsigned tier,double edge,double x,double y){
    if(!Dry(h)||tier>2)return 0.;
    const auto w=s.GrassMaterialAdmitted?GreenWeights(h,x,y):Weights(h,false);double z=0.;
    const double blend=Smooth(0.,.30,edge); // same coarse signal at every tile edge
    for(unsigned k=0;k<w.size();++k){
        const auto& field=s.Maps[k];const double coarse=field.At(0,x,y),detail=field.At(tier,x,y);
        if(coarse<0.||detail<0.)return -1.;
        z+=w[k]*Lerp(coarse,detail,blend);
    }
    return MinClearM+(1.-Smooth(.25,.78,h.Rock))*z;
}
struct Key {int X=0,Y=0;bool operator==(const Key&)const=default;};
inline Key TileAt(double x,double y){return {int(std::floor(x/TileM)),int(std::floor(y/TileM))};}
inline unsigned Tier(Key k,Key focus){const int d=std::max(std::abs(k.X-focus.X),std::abs(k.Y-focus.Y));return d==0?2u:d==1?1u:0u;}
struct Vertex {double X=0,Y=0,Z=0,Floor=0,RiseM=0;Seat Habitat;};
struct Patch {Key Tile;unsigned LOD=0;std::vector<Vertex> V;std::vector<std::uint32_t> I;double EnvelopeM2=0,MaxRise=0,MaxSupportResidual=0;unsigned RejectedFaces=0;bool Complete=false;};
template<class Sample> Patch Build(Key k,unsigned tier,const Sources& sources,const Sample& sample)
{
    Patch out;out.Tile=k;out.LOD=tier;
    if(tier>2||!sources.Valid())return out;
    std::vector<AdaptiveIntent> intents(std::size_t(Grid)*Grid);
    // Every outer cell stays at the same .125m level; adjacent tiles with
    // different interior LOD share identical boundary segments and heights.
    for(int y=1;y<Grid-1;++y)for(int x=1;x<Grid-1;++x){
        auto& v=intents[std::size_t(y)*Grid+std::size_t(x)];
        if(tier>=1)v.Priority=1;if(tier==2)v.FinePriority=1;
    }
    const auto plan=MakeAdaptivePlan(Grid,intents,std::size_t(Grid)*Grid*(tier==2?32u:tier==1?8u:2u));
    AdaptiveMesh tess;
    const double ox=double(k.X)*TileM+.5*TileM,oy=double(k.Y)*TileM+.5*TileM;
    if(!plan.Valid()||!tess.Build(plan,[&](double x,double y,AdaptiveVertex& v){
        const auto h=sample(ox+x*CellM,oy+y*CellM);
        // Rejected or wet areas stay represented by the original real mesh.
        v.HeightM=h.Valid?float(h.HeightM):0.f;return std::isfinite(v.HeightM);
    }))return out;
    out.V.reserve(tess.Vertices().size());
    for(const auto& v:tess.Vertices()){
        const double x=ox+tess.X(v)*CellM,y=oy+tess.Y(v)*CellM;
        const auto h=sample(x,y);
        const double edge=std::min({x-(ox-2.),ox+2.-x,y-(oy-2.),oy+2.-y});
        const double z=Rise(sources,h,tier,edge,x,y);
        if(z<0.||z>MaxRiseM+.000001)return Patch{};
        out.V.push_back({x,y,h.HeightM+z,h.HeightM,z,h});
    }
    for(std::size_t i=0;i<tess.Indices().size();i+=3){
        const auto a=tess.Indices()[i],b=tess.Indices()[i+1],c=tess.Indices()[i+2];
        const auto& A=out.V[a];const auto& B=out.V[b];const auto& C=out.V[c];
        if(!Dry(A.Habitat)||!Dry(B.Habitat)||!Dry(C.Habitat)){++out.RejectedFaces;continue;}
        bool fit=true;double residual=0.;
        for(const auto& w:std::array<std::array<double,3>,4>{{{{.5,.5,0.}},{{0.,.5,.5}},{{.5,0.,.5}},{{1./3.,1./3.,1./3.}}}}){
            const double x=w[0]*A.X+w[1]*B.X+w[2]*C.X,y=w[0]*A.Y+w[1]*B.Y+w[2]*C.Y;
            const auto q=sample(x,y);
            const double floor=w[0]*A.Floor+w[1]*B.Floor+w[2]*C.Floor;
            const double gap=w[0]*A.Z+w[1]*B.Z+w[2]*C.Z-q.HeightM;
            residual=std::max(residual,std::abs(q.HeightM-floor));
            if(!Dry(q)||std::abs(q.HeightM-floor)>.0015||gap<.0003||gap>MaxRiseM+.0015){fit=false;break;}
        }
        if(!fit){++out.RejectedFaces;continue;}
        const double area=.5*std::abs((B.X-A.X)*(C.Y-A.Y)-(B.Y-A.Y)*(C.X-A.X));
        if(!(area>0.))return Patch{};
        out.I.insert(out.I.end(),{a,b,c});out.EnvelopeM2+=area;out.MaxSupportResidual=std::max(out.MaxSupportResidual,residual);
        out.MaxRise=std::max({out.MaxRise,A.RiseM,B.RiseM,C.RiseM});
    }
    out.Complete=true;return out;
}
} // namespace WildwoodStudio::WholeFloorGeometry
