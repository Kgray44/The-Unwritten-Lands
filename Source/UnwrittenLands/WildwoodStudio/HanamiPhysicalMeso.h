#pragma once
#include "StudioAdaptiveMesh.h"
#include "StudioTerrain.h"
#include <array>
#include <vector>

namespace WildwoodStudio::PhysicalMeso {
// Known relative height scans. Scale is an authored normal-gradient
// approximation, not provider-calibrated metric height. Do not displace
// unsupported material roles or pretend individual grass blades are soil.
inline constexpr int Side=128;
inline constexpr double MaxM=.04,MaxGrade=.10;
inline constexpr std::array<double,3> Pitch{{.25,.50,1.}};
struct Field {
    double Tile=0,Scale=0,Floor=0;
    std::array<std::vector<double>,3> Heights;
    std::vector<double> SourceMicro;
    bool Set(double tile,double scale,double floor,const std::uint16_t* raw){
        if(!raw||tile<=0.||scale<=0.||floor<0.||floor>=1.)return false;
        Tile=tile;Scale=scale;Floor=floor;SourceMicro.resize(Side*Side);for(int k=0;k<Side*Side;++k)SourceMicro[k]=double(raw[k])/65535.;
        for(unsigned tier=0;tier<Pitch.size();++tier){
            // Input already filtered to .125 m. Further periodic lowpass based
            // on the largest incident physical face footprint, no focus LOD.
            const int radius=int(std::lround(.5*Pitch[tier]*Side/Tile)),n=2*radius+1;
            std::vector<double> temp(Side*Side);
            auto& out=Heights[tier];out.resize(Side*Side);
            for(int y=0;y<Side;++y)for(int x=0;x<Side;++x){
                double sum=0;for(int d=-radius;d<=radius;++d)sum+=raw[y*Side+(x+d+Side*2)%Side];
                temp[y*Side+x]=sum/(65535.*n);
            }
            for(int y=0;y<Side;++y)for(int x=0;x<Side;++x){
                double sum=0;for(int d=-radius;d<=radius;++d)sum+=temp[((y+d+2*Side)%Side)*Side+x];
                out[y*Side+x]=sum/n;
            }
        }
        return true;
    }
    bool Valid()const {return Tile>0.&&Scale>0.&&Floor>=0.&&Floor<1.&&std::all_of(Heights.begin(),Heights.end(),[](const auto& h){return h.size()==Side*Side;});}
    double AtMicro(double x,double y)const {
        if(!Valid()||SourceMicro.size()!=Side*Side)return -1.;
        x=(x/Tile-std::floor(x/Tile))*Side-.5;y=(y/Tile-std::floor(y/Tile))*Side-.5;
        const int i=int(std::floor(x)),j=int(std::floor(y));
        const auto q=[&](int u,int v){return SourceMicro[((v+Side)%Side)*Side+(u+Side)%Side];};
        return std::clamp((Lerp(Lerp(q(i,j),q(i+1,j),x-i),Lerp(q(i,j+1),q(i+1,j+1),x-i),y-j)-Floor)*Scale,0.,MaxM);
    }
    double At(unsigned tier,double x,double y)const {
        if(tier>=Heights.size()||!Valid())return -1.;
        x=(x/Tile-std::floor(x/Tile))*Side-.5;y=(y/Tile-std::floor(y/Tile))*Side-.5;
        const int i=int(std::floor(x)),j=int(std::floor(y));
        const auto q=[&](int u,int v){return Heights[tier][((v+Side)%Side)*Side+(u+Side)%Side];};
        return std::clamp((Lerp(Lerp(q(i,j),q(i+1,j),x-i),Lerp(q(i,j+1),q(i+1,j+1),x-i),y-j)-Floor)*Scale,0.,MaxM);
    }
};
struct Sources {std::array<Field,3> Maps;bool Valid()const{return std::all_of(Maps.begin(),Maps.end(),[](const Field& f){return f.Valid();});}};
struct Stats {std::size_t Raised=0,OneCm=0,TwoCm=0;double Maximum=0,Rms=0,AddedGrade=0;};
// Same ecological pre-height blend channels as existing SpringFloor graph;
// exact GPU final role weights depend on other sampled source heights and are
// NOT equated to these conservative habitat priors.
inline std::array<double,3> Priors(const AdaptiveHabitat& h){
    const double m=Sat(h.Moisture),c=Sat(h.Canopy),r=Sat(h.Rock),e=Sat(h.Exposure);
    const double rock=Smooth(.22,.80,r*(.86+.14*e));
    double rem=1.-rock;
    const double litter=rem*Smooth(.28,.80,m)*Smooth(.20,.84,c)*(.72+.28*(1.-e));
    rem-=litter;const double duff=rem*Smooth(.14,.78,c)*(1.-.68*e);
    const double soil=rem-duff;
    // No scan geometry for the old soil, leaf/needle or rock slots in this
    // option. Ground037, actual forest_leaves_02 and Moss001 only.
    const double turf=Smooth(.28,.64,m)*(1.-Smooth(.50,.85,c))*(1.-Smooth(.23,.64,r))*(.55+.45*Smooth(.20,.65,e))*.88;
    const double moss=.42*Smooth(.48,.82,m)*Smooth(.28,.68,c)*(1.-Smooth(.22,.64,r))*(1.-.55*e);
    return {soil*turf*.5,litter,soil*(1.-turf)*moss*.5};
}
template<class Classify> bool Prepare(const AdaptiveMesh& mesh,const Sources& data,const Classify& classify,std::vector<double>& result,Stats& stats){
    if(!data.Valid())return false;
    const auto& v=mesh.Vertices();const auto& ids=mesh.Indices();if(v.empty()||ids.empty()||ids.size()%3)return false;
    std::vector<double> footprint(v.size(),.25);std::vector<unsigned char> locked(v.size());
    for(std::size_t k=0;k<ids.size();k+=3){
        bool wet=false;double span=0;
        for(unsigned j=0;j<3;++j){
            const auto a=ids[k+j],b=ids[k+(j+1)%3];
            const auto& q=v[a];wet|=q.Channel||double(q.HeightM)-q.WaterM<2.5||q.DrainageM<10.f;
            span=std::max(span,std::max(std::abs(mesh.X(v[a])-mesh.X(v[b])),std::abs(mesh.Y(v[a])-mesh.Y(v[b]))));
        }
        for(unsigned j=0;j<3;++j){const auto a=ids[k+j];footprint[a]=std::max(footprint[a],span);if(wet)locked[a]=1;}
    }
    std::vector<double> height(v.size());
    for(std::size_t k=0;k<v.size();++k){
        const auto& q=v[k];if(locked[k]||q.NZ<=0.)continue;
        const double grade=std::hypot(double(q.NX),double(q.NY))/double(q.NZ);
        const double fade=Smooth(2.5,4.5,double(q.HeightM)-q.WaterM)*Smooth(10.,18.,q.DrainageM)*(1.-Smooth(.25,.55,grade));
        if(fade<=0.)continue;
        AdaptiveHabitat h;if(!classify(q,h))return false;
        const auto weights=Priors(h);const unsigned tier=footprint[k]>.5?2u:footprint[k]>.25?1u:0u;
        double add=0.;for(unsigned role=0;role<weights.size();++role){const double z=data.Maps[role].At(tier,mesh.X(q),mesh.Y(q));if(z<0.)return false;add+=weights[role]*z;}
        height[k]=std::min(MaxM,fade*add);
    }
    for(unsigned sweep=0;sweep<8;++sweep){
        bool changed=false;for(std::size_t k=0;k<ids.size();k+=3)for(unsigned j=0;j<3;++j){
            const auto a=ids[k+j],b=ids[k+(j+1)%3];const double d=std::hypot(mesh.X(v[a])-mesh.X(v[b]),mesh.Y(v[a])-mesh.Y(v[b]))*MaxGrade;
            if(height[a]>height[b]+d){height[a]=height[b]+d;changed=true;}
            if(height[b]>height[a]+d){height[b]=height[a]+d;changed=true;}
        }if(!changed)break;
    }
    Stats s;for(std::size_t k=0;k<v.size();++k){
        const double z=height[k];if(!std::isfinite(z)||z<0.||z>MaxM|| (locked[k]&&z!=0.))return false;
        s.Raised+=z>.0001;s.OneCm+=z>=.01;s.TwoCm+=z>=.02;s.Maximum=std::max(s.Maximum,z);s.Rms+=z*z;
    }
    for(std::size_t k=0;k<ids.size();k+=3)for(unsigned j=0;j<3;++j){
        const auto a=ids[k+j],b=ids[k+(j+1)%3];const double d=std::hypot(mesh.X(v[a])-mesh.X(v[b]),mesh.Y(v[a])-mesh.Y(v[b]));
        if(d<.125)return false;s.AddedGrade=std::max(s.AddedGrade,std::abs(height[a]-height[b])/d);
    }
    if(!s.Raised||s.AddedGrade>MaxGrade+.000001)return false;
    s.Rms=std::sqrt(s.Rms/double(v.size()));stats=s;result=std::move(height);return true;
}
}
