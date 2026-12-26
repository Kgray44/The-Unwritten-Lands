#pragma once
#include "StudioGroundLife.h"

namespace WildwoodStudio::DenseLitter {
inline constexpr int TileMetres=4,Grid=32;
inline constexpr unsigned TileCap=288,BaseCap=80,TriangleCap=275000,ResidentCap=25;
inline constexpr double Gap=.004;
struct Source {unsigned Code,Triangles;double ProjectedM2,Radius;};
// Actual original Litter.py LOD0 top projection raster (0.1mm); deliberately
// rounded DOWN, not footprint disc area, not visible pixels or cherry species.
inline constexpr Source Sources[]={{401,870,.00677,.07827},{402,814,.00463,.07125},{403,1278,.00279,.05544},
 {404,1162,.00154,.04997},{405,396,.00043,.08985},{407,466,.00323,.17180},{408,506,.00967,.25368},
 {409,674,.00328,.07017},{410,906,.00971,.13607}};
inline constexpr const Source* Find(unsigned code){for(const auto& s:Sources)if(s.Code==code)return &s;return nullptr;}
struct Key{int X=0,Y=0;bool operator==(const Key&)const=default;};
inline Key At(double x,double y){return {int(std::floor(x/TileMetres)),int(std::floor(y/TileMetres))};}
struct Disc{double X,Y,Radius;bool MatureRoot=false;};
struct Item{GroundLife::Litter L;bool Base=false;double ProjectedM2=0;unsigned Triangles=0;bool operator==(const Item&)const=default;};
struct Plan{Key Tile;std::vector<Item> Items;unsigned Requested=0,Rejected=0,Triangles=0,EligibleCells=0;double ProjectedM2=0;};
inline bool Clear(double x,double y,double radius,const std::vector<Disc>& occupied){
    for(const auto& p:occupied)if(std::hypot(x-p.X,y-p.Y)<radius+p.Radius+Gap)return false;return true;
}
template<class Sample> Plan Build(std::uint64_t seed,Key tile,const Sample& sample,const std::vector<Disc>& blocked){
    Plan out;out.Tile=tile;struct Candidate{std::uint64_t Id;double X,Y,Weight;};
    std::vector<Candidate> candidates;
    const double ox=double(tile.X)*TileMetres,oy=double(tile.Y)*TileMetres,pitch=double(TileMetres)/Grid;
    for(int y=0;y<Grid;++y)for(int x=0;x<Grid;++x){
        const auto ix=std::int64_t(tile.X)*Grid+x,iy=std::int64_t(tile.Y)*Grid+y;
        const auto id=Mix64(seed^Mix64(std::uint64_t(ix)^0x2ab15e39ull)^Mix64(std::uint64_t(iy)^0xbce199bfull));if(!id)continue;
        const auto u=[&](unsigned k){return double(Mix64(id^k)>>11)/9007199254740992.;};
        const double px=ox+(x+.18+.64*u(1))*pitch,py=oy+(y+.18+.64*u(2))*pitch;
        const auto h=sample(px,py);if(!GroundLife::DriftHabitat(h)||h.RockPotential>.52)continue;
        double hanami=1.;if constexpr(requires{h.Biome.HanamiFloor;})hanami=Sat(h.Biome.HanamiFloor);
        if(hanami<.25)continue;
        // Coherent retention beds; leaf cover follows shade/moisture and
        // concavity, not the same allocation as open grass, fern or moss.
        double nearest=9.;for(const auto& root:blocked)if(root.MatureRoot)nearest=std::min(nearest,std::hypot(px-root.X,py-root.Y));
        if(nearest>=8.)continue; // actual registered mature-root adjacency proxy, not measured canopy transmission
        const double shade=Smooth(.24,.68,h.CanopyPotential),damp=Smooth(.12,.45,h.Moisture);
        const double patch=.72*(.5+.5*Noise(seed,px,py,1.35,0x62714u))+.28*(.5+.5*Noise(seed,px,py,.43,0x62717u));
        const double weight=shade*damp*(1.-Smooth(4.5,8.,nearest))*(1.-Smooth(.38,.62,h.RockPotential))*(.5+.5*hanami);
        const double retention=Smooth(.38,.72,patch)*weight;
        if(retention<.14)continue;++out.EligibleCells;
        if(u(3)>.32+.68*retention)continue;
        candidates.push_back({id,px,py,retention+.12*u(4)});
    }
    std::sort(candidates.begin(),candidates.end(),[](const Candidate& a,const Candidate& b){return a.Weight==b.Weight?a.Id<b.Id:a.Weight>b.Weight;});
    std::vector<Disc> accepted;accepted.reserve(TileCap);
    for(const auto& c:candidates){
        if(out.Items.size()>=TileCap)break;
        const auto u=[&](unsigned k){return double(Mix64(c.Id^k)>>11)/9007199254740992.;};
        // Primarily broad maple/birch decay, occasional smaller wood; never
        // falsely call these cherry leaves. No manufactured grass or stones.
        const double k=u(5);const unsigned code=k<.44?401u:k<.70?402u:k<.83?403u:k<.92?404u:k<.945?409u:k<.965?407u:k<.975?408u:k<.985?410u:405u;
        const auto* src=Find(code);const auto* form=Verdant::Arbor::Litter::Find(code);if(!src||!form)continue;
        ++out.Requested;
        const auto h=sample(c.X,c.Y);
        const double scale=Lerp(form->MinScale,form->MaxScale,u(6)),radius=form->RadiusM*scale;
        // Full actual authored footprint retained inside signed world tile.
        // Adjacent tile leaves therefore cannot overlap even when streamed independently.
        if(h.Slope>form->MaxGrade||c.X-radius-Gap<ox||c.X+radius+Gap>ox+TileMetres||c.Y-radius-Gap<oy||c.Y+radius+Gap>oy+TileMetres||
           !Clear(c.X,c.Y,radius,blocked)||!Clear(c.X,c.Y,radius,accepted)||out.Triangles+src->Triangles>TriangleCap){++out.Rejected;continue;}
        bool fit=true;
        for(unsigned j=0;j<8;++j){
            const double a=double(j)*.7853981633974483,dx=radius*std::cos(a),dy=radius*std::sin(a);
            const auto q=sample(c.X+dx,c.Y+dy);const double z=h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ;
            if(!GroundLife::DriftHabitat(q)||std::abs(q.HeightM-z)>form->ReliefM*scale+.002){fit=false;break;}
        }
        if(!fit){++out.Rejected;continue;}
        const bool base=out.Items.size()<BaseCap;const double projected=src->ProjectedM2*scale*scale;
        out.Items.push_back({{c.Id,code,c.X,c.Y,h.HeightM,h.NormalX,h.NormalY,h.NormalZ,u(7)*6.283185307179586,scale},base,projected,src->Triangles});
        accepted.push_back({c.X,c.Y,radius});out.Triangles+=src->Triangles;out.ProjectedM2+=projected;
    }
    return out;
}
}
