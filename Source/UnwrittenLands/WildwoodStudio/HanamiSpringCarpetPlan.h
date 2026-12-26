#pragma once
#include "HanamiBloomPockets.h"
namespace Verdant::Zephyr::HanamiGround::SpringCarpet {
inline constexpr unsigned GroupCap=320,TriangleCap=1200000,LooseCap=3072,ResidentCap=9;
inline constexpr std::array<unsigned,3> NativeTriangles{{4144,3472,3248}};
inline constexpr std::array<unsigned,3> SourcePetals{{37,31,29}};
inline constexpr double PitchM=.105,MinCentreM=.075,RadiusX=1.45,RadiusY=.95;
static_assert((LooseCap+GroupCap)*ResidentCap+288*25<=44064);
struct GroupToken{std::uint64_t Id=0;unsigned Variant=0;double X=0.,Y=0.,Yaw=0.;};
struct Plan {std::vector<GroupToken> Groups;unsigned Drifts=0,Triangles=0,SourceComponents=0,CentreChoices=0,ShapeCandidates=0,RejectedCentre=0,RejectedHabitat=0,RejectedSupports=0,RejectedSpacing=0,RejectedDry=0,RejectedMoisture=0,RejectedExposure=0,RejectedSpring=0;};
template<class Sample,class Clear> Plan Build(int tx,int ty,const std::vector<Crown>& roots,const Sample& sample,const Clear& clear,const Bloom::CoverField& cover){
    Plan out;const double x0=tx*SignedTileM,y0=ty*SignedTileM;
    struct Drift{Bloom::Pocket P;std::uint64_t Root=0;};std::vector<Drift> choices;
    std::unordered_map<std::uint64_t,bool> seen;
    for(const auto& c:roots){if(!c.Tree||!c.ActualRegistered||seen.contains(c.Tree))continue;seen[c.Tree]=true;
        if(c.X+7.<x0||c.X-7.>x0+SignedTileM||c.Y+7.<y0||c.Y-7.>y0+SignedTileM)continue;
        for(const auto& p:Bloom::Select(c,sample,clear,&cover,12))
            if(p.X>=x0+1.6&&p.X<x0+SignedTileM-1.6&&p.Y>=y0+1.6&&p.Y<y0+SignedTileM-1.6)choices.push_back({p,c.Tree});}
    out.CentreChoices=unsigned(choices.size());
    std::sort(choices.begin(),choices.end(),[](const Drift& a,const Drift& b){return a.P.Score==b.P.Score?a.P.Id<b.P.Id:a.P.Score>b.P.Score;});
    std::vector<Bloom::Pocket> admitted;
    for(const auto& d:choices){
        if(out.Groups.size()>=GroupCap||out.Drifts>=2)break;
        bool distinct=true;for(const auto& prior:admitted)if(std::hypot(prior.X-d.P.X,prior.Y-d.P.Y)<2.9)distinct=false;if(!distinct)continue;
        struct Ranked{GroupToken G;double Rank=0.;};std::vector<Ranked> ranked;
        const double co=std::cos(d.P.Yaw),si=std::sin(d.P.Yaw);
        for(int y=-10;y<=10;++y)for(int x=-15;x<=15;++x){
            const auto id=WildwoodStudio::Mix64(d.P.Id^WildwoodStudio::Mix64(std::uint64_t(std::uint32_t(x))<<32|std::uint32_t(y))^0x434152504554ull);
            if(!id)continue;
            const double u=(x+(y%2?.25:-.25))*PitchM+.018*(U(id^1)-.5),v=y*PitchM+.018*(U(id^2)-.5);
            const double edge=std::hypot(u/RadiusX,v/RadiusY);if(edge>.88+.12*U(id^3)||U(id^4)>.96-.50*WildwoodStudio::Smooth(.55,1.,edge))continue;
            ++out.ShapeCandidates;
            const double X=d.P.X+co*u-si*v,Y=d.P.Y+si*u+co*v;
            if(X<x0+.20||Y<y0+.20||X>=x0+SignedTileM-.20||Y>=y0+SignedTileM-.20||!clear(X,Y)||cover.Hidden(X,Y)){++out.RejectedCentre;continue;}
            const auto h=sample(X,Y);if(!Bloom::Dry(h)){++out.RejectedHabitat;++out.RejectedDry;continue;}if(h.Moisture<.14){++out.RejectedHabitat;++out.RejectedMoisture;continue;}if(h.Exposure>.84){++out.RejectedHabitat;++out.RejectedExposure;continue;}
            const double spring=std::clamp(h.Biome.HanamiFloor,0.,1.);if(spring<.25){++out.RejectedHabitat;++out.RejectedSpring;continue;}
            bool supports=true;for(unsigned k=0;k<4;++k){const double a=k*1.5707963267948966,dx=.10*std::cos(a),dy=.10*std::sin(a);const auto q=sample(X+dx,Y+dy);
                if(!Bloom::Dry(q)||!clear(X+dx,Y+dy)||std::abs(q.HeightM-(h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ))>.008){supports=false;break;}}
            if(!supports){++out.RejectedSupports;continue;}
            ranked.push_back({{id,unsigned(id%3u),X,Y,6.283185307179586*U(id^5)},1.-edge+.18*U(id^6)});
        }
        std::sort(ranked.begin(),ranked.end(),[](const Ranked& a,const Ranked& b){return a.Rank==b.Rank?a.G.Id<b.G.Id:a.Rank>b.Rank;});
        std::vector<GroupToken> next;unsigned nextTriangles=0,nextComponents=0;
        const auto spacing=[](const GroupToken& a,const GroupToken& b){return a.Id!=b.Id&&std::hypot(a.X-b.X,a.Y-b.Y)>=MinCentreM;};
        for(const auto& row:ranked){const auto& g=row.G;const auto cost=NativeTriangles[g.Variant];
            if(out.Groups.size()+next.size()>=GroupCap||out.Triangles+nextTriangles+cost>TriangleCap)continue;
            if(std::any_of(out.Groups.begin(),out.Groups.end(),[&](const auto& p){return !spacing(g,p);})||std::any_of(next.begin(),next.end(),[&](const auto& p){return !spacing(g,p);})){++out.RejectedSpacing;continue;}
            next.push_back(g);nextTriangles+=cost;nextComponents+=SourcePetals[g.Variant];}
        if(next.size()<24)continue;admitted.push_back(d.P);++out.Drifts;out.Triangles+=nextTriangles;out.SourceComponents+=nextComponents;out.Groups.insert(out.Groups.end(),next.begin(),next.end());
    }
    std::sort(out.Groups.begin(),out.Groups.end(),[](const auto& a,const auto& b){return a.Id<b.Id;});return out;
}
}
