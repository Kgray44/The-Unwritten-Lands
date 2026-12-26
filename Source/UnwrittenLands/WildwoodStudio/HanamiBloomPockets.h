#pragma once
#include "../Verdant/Zephyr/HanamiGroundDeposit.h"
#include <array>
#include <unordered_map>

namespace Verdant::Zephyr::HanamiGround::Bloom {
// Same finite authored initial reserve and exact natural A-source petals.
// Real imported geometry top projection (not masked pixels or stock).
inline constexpr std::array<double,3> SourceProjectedM2{{.00008812,.00011360,.00012095}};
inline constexpr unsigned TileCap=4096,ResidentCap=9,PocketsPerTree=4,CorePerPocket=768;
inline constexpr double MinSeparationM=.018,Pitch=.022,NominalPocketM2=.28;
inline constexpr double GapPitch=.0195,GapNominalPocketM2=NominalPocketM2*(GapPitch/Pitch)*(GapPitch/Pitch);
// World-signed actual source bounds, not an optical/pixel claim. The same
// complete canonical halo covers independently streamed neighboring tiles.
// Spatial bins keep all per-petal queries on the immutable worker snapshot.
struct CoverRect{double MinX=0.,MinY=0.,MaxX=0.,MaxY=0.;};
class CoverField{
    static constexpr double Bin=.5;
    struct Index{
        std::vector<CoverRect> Rects;
        std::unordered_map<std::uint64_t,std::vector<std::size_t>> Bins;
        static std::uint64_t Key(int x,int y){return (std::uint64_t(std::uint32_t(x))<<32)|std::uint32_t(y);}
        static int At(double v){return int(std::floor(v/Bin));}
        void Add(CoverRect r){
            if(!std::isfinite(r.MinX+r.MinY+r.MaxX+r.MaxY)||r.MaxX<=r.MinX||r.MaxY<=r.MinY||r.MaxX-r.MinX>12.||r.MaxY-r.MinY>12.)return;
            const auto id=Rects.size();Rects.push_back(r);
            for(int y=At(r.MinY);y<=At(r.MaxY);++y)for(int x=At(r.MinX);x<=At(r.MaxX);++x)Bins[Key(x,y)].push_back(id);
        }
        double Nearest(double x,double y,double radius)const{
            double nearest=radius;
            for(int iy=At(y-radius);iy<=At(y+radius);++iy)for(int ix=At(x-radius);ix<=At(x+radius);++ix){
                const auto it=Bins.find(Key(ix,iy));if(it==Bins.end())continue;
                for(auto id:it->second){const auto& r=Rects[id];const double dx=std::max({r.MinX-x,0.,x-r.MaxX}),dy=std::max({r.MinY-y,0.,y-r.MaxY});
                    nearest=std::min(nearest,std::hypot(dx,dy));}
            }return nearest;
        }
        bool Inside(double x,double y)const{
            const auto it=Bins.find(Key(At(x),At(y)));if(it==Bins.end())return false;
            for(auto id:it->second){const auto& r=Rects[id];if(x>=r.MinX&&x<=r.MaxX&&y>=r.MinY&&y<=r.MaxY)return true;}return false;
        }
    };
    Index Cover,Solid;
public:
    static constexpr unsigned MaxSnapshotRects=12000;
    CoverField(const std::vector<CoverRect>& c,const std::vector<CoverRect>& s){for(const auto& r:c)Cover.Add(r);for(const auto& r:s)Solid.Add(r);}
    bool Hidden(double x,double y)const{return Cover.Inside(x,y);}
    double Lee(double x,double y)const{return 1.-WildwoodStudio::Smooth(.04,.70,Solid.Nearest(x,y,.70));}
    std::size_t CoverCount()const{return Cover.Rects.size();}
    std::size_t SolidCount()const{return Solid.Rects.size();}
};
struct Pocket {std::uint64_t Id=0;double X=0.,Y=0.,Yaw=0.,Score=0.;};
struct PlanResult {std::vector<Token> Tokens;unsigned Pockets=0,RejectedSpacing=0,RejectedHabitat=0,RejectedCover=0;double SourceProjectedM2=0.;};
template<class Site> bool Dry(const Site& h){
    return h.Valid&&!h.Wet&&!h.Channel&&h.WaterDepthM>=0.&&h.WaterDepthM<=.001&&h.Slope<=.45&&h.NormalZ>=.90&&h.RockPotential<=.70&&std::isfinite(h.HeightM+h.Moisture+h.Exposure+h.CanopyPotential);
}
template<class Sample,class Clear> std::vector<Pocket> Select(const Crown& c,const Sample& sample,const Clear& clear,const CoverField* cover=nullptr,unsigned maxPockets=PocketsPerTree){
    std::vector<Pocket> candidates;
    for(unsigned ring=0;ring<4;++ring)for(unsigned angle=0;angle<16;++angle){
        const auto id=WildwoodStudio::Mix64(c.Tree^WildwoodStudio::Mix64(0x424c4f4f4dull+ring*16u+angle));if(!id)continue;
        const double a=6.283185307179586*(double(angle)+.35*U(id^1))/16.,radius=.95+.83*ring+.28*U(id^2);
        const double x=c.X+radius*std::cos(a),y=c.Y+radius*std::sin(a);const auto h=sample(x,y);
        if(!Dry(h)||!clear(x,y)||h.Moisture<.14||h.Exposure>.84||(cover&&cover->Hidden(x,y)))continue;
        double spring=0.;if constexpr(requires{h.Biome.HanamiFloor;})spring=std::clamp(h.Biome.HanamiFloor,0.,1.);
        if(spring<.25)continue;
        double concavity=0.;bool safe=true;
        for(unsigned j=0;j<8;++j){const double theta=j*.7853981633974483,dx=.28*std::cos(theta),dy=.28*std::sin(theta);const auto q=sample(x+dx,y+dy);
            if(!Dry(q)){safe=false;break;}concavity+=q.HeightM-(h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ);}
        if(!safe)continue;concavity/=8.;
        // Actual local dry terrain depression and root adjacency. Rock
        // potential is only a habitat cue, not a measured rock seam.
        const double shade=std::clamp(h.CanopyPotential,0.,1.),shelter=1.-std::clamp(h.Exposure,0.,1.);
        const double lip=WildwoodStudio::Smooth(.001,.035,concavity),bank=1.-WildwoodStudio::Smooth(1.5,8.,h.DrainageDistanceM);
        // Keep the original threshold; bias the naturally retained dry gap
        // toward actual nearby root/rock/wood support edges, not the camera.
        const double score=.25*spring+.20*shade+.20*shelter+.14*h.Moisture+.13*lip+.08*bank+.10*(U(id^3)-.5)+(cover?.12*cover->Lee(x,y):0.);
        if(score<.37)continue;
        candidates.push_back({id,x,y,6.283185307179586*U(id^4),score});
    }
    std::sort(candidates.begin(),candidates.end(),[](const Pocket& a,const Pocket& b){return a.Score==b.Score?a.Id<b.Id:a.Score>b.Score;});
    std::vector<Pocket> result;
    for(const auto& p:candidates){if(result.size()>=maxPockets)break;bool separated=true;for(const auto& q:result)if(std::hypot(p.X-q.X,p.Y-q.Y)<.86){separated=false;break;}if(separated)result.push_back(p);}
    return result;
}
template<class Sample,class Clear> PlanResult PlanPockets(int tx,int ty,const std::vector<Crown>& roots,const Sample& sample,const Clear& allowed,const CoverField* cover=nullptr,unsigned visualCap=TileCap){
    PlanResult out;visualCap=std::min(visualCap,TileCap);std::vector<Token> candidates;const double minX=tx*SignedTileM,minY=ty*SignedTileM;
    std::unordered_map<std::uint64_t,bool> seenRoots;
    for(const auto& c:roots){
        if(!c.Tree||!c.ActualRegistered||!std::isfinite(c.X+c.Y)||seenRoots.contains(c.Tree))continue;seenRoots[c.Tree]=true;
        if(c.X+7.<minX||c.X-7.>minX+SignedTileM||c.Y+7.<minY||c.Y-7.>minY+SignedTileM)continue;
        const auto pockets=Select(c,sample,allowed,cover);if(pockets.empty())continue;
        for(unsigned ordinal=0;ordinal<InitialSeasonReserve;++ordinal){
            const auto id=WildwoodStudio::Mix64(c.Tree^WildwoodStudio::Mix64(0x48414e414d49ull+ordinal));if(!id)continue;
            const bool core=ordinal<PocketsPerTree*CorePerPocket;
            const unsigned pi=core?ordinal/CorePerPocket:ordinal%PocketsPerTree;if(pi>=pockets.size())continue;
            const auto& p=pockets[pi];double u=0.,v=0.;
            if(core){
                // Staggered, rotated, independently jittered small cells.
                // Individual source silhouettes remain 13-15mm, physically
                // separate; irregular pocket edge leaves brown gaps.
                const unsigned j=ordinal%CorePerPocket,row=j/32,col=j%32;
                const double pitch=cover?GapPitch:Pitch,shapeScale=pitch/Pitch;
                u=(double(col)-15.5+(row%2?.25:-.25))*pitch+(.004*U(id^11)-.002);
                v=(double(row)-11.5)*pitch+(.004*U(id^12)-.002);
                const double shape=std::hypot(u/(.35*shapeScale),v/(.25*shapeScale));
                if(shape>.83+.17*U(id^13))continue;
            }else{
                const double a=6.283185307179586*U(id^14),r=.34+.95*std::sqrt(U(id^15));u=r*std::cos(a);v=r*std::sin(a);
            }
            const double co=std::cos(p.Yaw),si=std::sin(p.Yaw),x=p.X+co*u-si*v,y=p.Y+si*u+co*v;
            // Keep a half-spacing inset at signed tile transitions; same ID
            // cannot occur in two independently streamed parent tiles.
            if(x<minX+MinSeparationM*.5||x>=minX+SignedTileM-MinSeparationM*.5||y<minY+MinSeparationM*.5||y>=minY+SignedTileM-MinSeparationM*.5||std::hypot(x-c.X,y-c.Y)<.55)continue;
            const auto h=sample(x,y);if(!Dry(h)||!allowed(x,y)){++out.RejectedHabitat;continue;}
            if(cover&&cover->Hidden(x,y)){++out.RejectedCover;continue;}
            double spring=0.;if constexpr(requires{h.Biome.HanamiFloor;})spring=std::clamp(h.Biome.HanamiFloor,0.,1.);
            const double catchWeight=std::clamp((1.-h.RockPotential)*(.35+.65*h.Moisture)*(.45+.55*(1.-h.Exposure)),0.,1.);
            if(spring<.25||U(id^5)>(core?.70+.25*catchWeight:.45*catchWeight)){++out.RejectedHabitat;continue;}
            candidates.push_back({id,c.Tree,x,y,6.283185307179586*U(id^6),(core?2.:0.)+p.Score+.25*U(id^7),unsigned(id%3u),p.Id,core});
        }
    }
    std::sort(candidates.begin(),candidates.end(),[](const Token& a,const Token& b){return a.Priority==b.Priority?a.Id<b.Id:a.Priority>b.Priority;});
    std::unordered_map<std::uint64_t,std::vector<std::size_t>> cells;std::unordered_map<std::uint64_t,bool> used,pockets;
    const auto cell=[](int x,int y){return (std::uint64_t(std::uint32_t(x))<<32)|std::uint32_t(y);};
    for(const auto& token:candidates){
        if(out.Tokens.size()>=visualCap)break;
        const int x=int(std::floor(token.X/MinSeparationM)),y=int(std::floor(token.Y/MinSeparationM));bool fit=true;
        for(int dy=-1;dy<=1&&fit;++dy)for(int dx=-1;dx<=1&&fit;++dx){const auto it=cells.find(cell(x+dx,y+dy));if(it==cells.end())continue;
            for(auto i:it->second)if(std::hypot(token.X-out.Tokens[i].X,token.Y-out.Tokens[i].Y)<MinSeparationM){fit=false;break;}}
        if(!fit||used.contains(token.Id)){++out.RejectedSpacing;continue;}
        cells[cell(x,y)].push_back(out.Tokens.size());used[token.Id]=true;if(token.Core)pockets[token.Pocket]=true;
        out.SourceProjectedM2+=SourceProjectedM2[token.Variant];out.Tokens.push_back(token);
    }
    out.Pockets=unsigned(pockets.size());
    std::sort(out.Tokens.begin(),out.Tokens.end(),[](const Token&a,const Token&b){return a.Id<b.Id;});return out;
}
}
