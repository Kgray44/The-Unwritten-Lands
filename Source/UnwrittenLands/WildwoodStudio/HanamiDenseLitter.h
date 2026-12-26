#pragma once
#include "StudioGroundLife.h"
#include "HanamiLitterFootprint.h"

namespace WildwoodStudio::DenseLitter {
inline constexpr int TileMetres=4,Grid=32;
inline constexpr unsigned TileCap=288,BaseCap=80,TriangleCap=275000,ResidentCap=25;
inline constexpr double Gap=.004;
// Extra five authored leaf forms may spend ONLY spare resident instance slots.
// Old LOD0 source budget and existing exact oriented stock remain untouched.
inline constexpr unsigned LowLeafCap=64,LowLeafTriangleCap=8192,LowLeafLod=2,LowLeafGrid=32;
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
struct Item{GroundLife::Litter L;bool Base=false;double ProjectedM2=0;unsigned Triangles=0;bool OrientedExtra=false,LowLeaf=false;bool operator==(const Item&)const=default;};
struct Plan{Key Tile;std::vector<Item> Items;unsigned Requested=0,Rejected=0,Triangles=0,EligibleCells=0;double ProjectedM2=0;unsigned OrientedEligible=0,OrientedAdded=0,OrientedCells=0;double OrientedProjectionM2=0.;unsigned LowLeafAdded=0,LowLeafTriangles=0,LowLeafEnvelopeCells=0,LowLeafSourceCells=0;std::vector<std::uint64_t> ReservationOwners;};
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

// The exact existing accepted dense stock is an immutable prefix. An explicit
// separate candidate only spends its unspent original tile/triangle budget
// on actual oriented leaf silhouettes, never replaces or moves canonical
// roots, or treats discarded LOD silhouettes as free physical space.
inline constexpr int OrientedGrid=64;
inline bool RasterItem(const Item& I,Key K,std::vector<unsigned>& Cells,bool Clip=false){const auto* S=Footprints::ShapeFor(I.L.Code);const auto& L=I.L;if(!S){const auto* F=Verdant::Arbor::Litter::Find(L.Code);return F&&Footprints::RasterDisc(L.X-K.X*TileMetres,L.Y-K.Y*TileMetres,F->RadiusM*L.Scale,Cells,Clip);}
    return Footprints::RasterPose(*S,L.X-K.X*TileMetres,L.Y-K.Y*TileMetres,L.Scale,Footprints::Tangent(L.NX,L.NY,L.NZ,L.Yaw),Cells,Clip);}
template<class Sample> Plan BuildOriented(std::uint64_t seed,Key tile,const Sample& sample,const std::vector<Disc>& blocked,bool LowLeafStock=false){
    Plan out=Build(seed,tile,sample,blocked);
    Footprints::Occupancy occupancy;std::vector<unsigned> cells;out.ReservationOwners.resize(Footprints::WorldWidth*Footprints::WorldWidth);
    std::vector<Disc> fallback;fallback.reserve(out.Items.size());
    std::vector<std::uint64_t> ids;ids.reserve(TileCap);
    for(const auto& q:out.Items){ids.push_back(q.L.Id);const auto* form=Verdant::Arbor::Litter::Find(q.L.Code);
        const bool RasterOK=RasterItem(q,tile,cells,true);
        if(RasterOK){occupancy.Mark(cells,true);Footprints::Reserve(out.ReservationOwners,cells,q.L.Id);}
        if((!RasterOK||!Footprints::ShapeFor(q.L.Code))&&form)fallback.push_back({q.L.X,q.L.Y,form->RadiusM*q.L.Scale});}
    struct Extra{std::uint64_t Id;double X,Y,Rank;};std::vector<Extra> possible;
    const double ox=double(tile.X)*TileMetres,oy=double(tile.Y)*TileMetres,pitch=double(TileMetres)/OrientedGrid;
    for(int y=0;y<OrientedGrid;++y)for(int x=0;x<OrientedGrid;++x){
        const auto ix=std::int64_t(tile.X)*OrientedGrid+x,iy=std::int64_t(tile.Y)*OrientedGrid+y;
        const auto id=Mix64(seed^Mix64(std::uint64_t(ix)^0xad41fe91ull)^Mix64(std::uint64_t(iy)^0x98b63801ull));if(!id||id==Footprints::SharedOwner||std::find(ids.begin(),ids.end(),id)!=ids.end())continue;
        const auto u=[&](unsigned k){return double(Mix64(id^k)>>11)/9007199254740992.;};
        const double px=ox+(x+.10+.80*u(1))*pitch,py=oy+(y+.10+.80*u(2))*pitch;
        const auto h=sample(px,py);if(!GroundLife::DriftHabitat(h)||h.RockPotential>.52)continue;
        double hanami=1.;if constexpr(requires{h.Biome.HanamiFloor;})hanami=Sat(h.Biome.HanamiFloor);if(hanami<.25)continue;
        double nearest=9.;for(const auto& root:blocked)if(root.MatureRoot)nearest=std::min(nearest,std::hypot(px-root.X,py-root.Y));if(nearest>=8.)continue;
        const double shade=Smooth(.24,.68,h.CanopyPotential),damp=Smooth(.12,.45,h.Moisture);
        const double patch=.72*(.5+.5*Noise(seed,px,py,1.35,0x62714u))+.28*(.5+.5*Noise(seed,px,py,.43,0x62717u));
        const double weight=shade*damp*(1.-Smooth(4.5,8.,nearest))*(1.-Smooth(.38,.62,h.RockPotential))*(.5+.5*hanami);
        const double retention=Smooth(.38,.72,patch)*weight;if(retention<.14)continue;++out.OrientedEligible;
        if(u(3)>.32+.68*retention)continue;possible.push_back({id,px,py,retention+.12*u(4)});
    }
    std::sort(possible.begin(),possible.end(),[](const Extra& A,const Extra& B){return A.Rank==B.Rank?A.Id<B.Id:A.Rank>B.Rank;});
    for(const auto& c:possible){if(out.Items.size()>=TileCap)break;if(std::find(ids.begin(),ids.end(),c.Id)!=ids.end())continue;
        const auto u=[&](unsigned k){return double(Mix64(c.Id^k)>>11)/9007199254740992.;};
        const double k=u(5);const unsigned code=k<.48?401u:k<.74?402u:k<.88?403u:k<.97?404u:405u;
        const auto* src=Find(code);const auto* form=Verdant::Arbor::Litter::Find(code);if(!src||!form||!Footprints::ShapeFor(code))continue;++out.Requested;
        const auto h=sample(c.X,c.Y);const double scale=Lerp(form->MinScale,form->MaxScale,u(6)),radius=form->RadiusM*scale;
        if(h.Slope>form->MaxGrade||c.X-radius-Gap<ox||c.X+radius+Gap>ox+TileMetres||c.Y-radius-Gap<oy||c.Y+radius+Gap>oy+TileMetres||
           !Clear(c.X,c.Y,radius,blocked)||!Clear(c.X,c.Y,radius,fallback)||out.Triangles+src->Triangles>TriangleCap){++out.Rejected;continue;}
        const double projected=src->ProjectedM2*scale*scale;
        const Item item{{c.Id,code,c.X,c.Y,h.HeightM,h.NormalX,h.NormalY,h.NormalZ,u(7)*6.283185307179586,scale},false,projected,src->Triangles,true};
        if(!RasterItem(item,tile,cells)||!occupancy.Clear(cells)){++out.Rejected;continue;}
        bool fit=true;for(unsigned j=0;j<8;++j){const double a=double(j)*.7853981633974483,dx=radius*std::cos(a),dy=radius*std::sin(a);const auto q=sample(c.X+dx,c.Y+dy);const double z=h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ;
            if(!GroundLife::DriftHabitat(q)||std::abs(q.HeightM-z)>form->ReliefM*scale+.002){fit=false;break;}}
        if(!fit||!occupancy.Mark(cells)){++out.Rejected;continue;}
        Footprints::Reserve(out.ReservationOwners,cells,c.Id);ids.push_back(c.Id);out.Items.push_back(item);out.Triangles+=src->Triangles;out.ProjectedM2+=projected;++out.OrientedAdded;out.OrientedProjectionM2+=projected;
    }
    out.OrientedCells=occupancy.Cells();
    // Second independent deterministic coarse pass. This retains the full
    // union of all four real authored LOD envelopes for physical exclusion.
    // Never claim LOD2 raster-grid cells are visible leaf area.
    if(LowLeafStock&&!out.Items.empty()&&out.Items.size()<TileCap){
        std::vector<Extra> fine;const double lowPitch=double(TileMetres)/LowLeafGrid;
        for(unsigned y=0;y<LowLeafGrid;++y)for(unsigned x=0;x<LowLeafGrid;++x){
            const auto ix=std::int64_t(tile.X)*LowLeafGrid+x,iy=std::int64_t(tile.Y)*LowLeafGrid+y;
            const auto id=Mix64(seed^Mix64(std::uint64_t(ix)^0x395fa739ull)^Mix64(std::uint64_t(iy)^0xa6c741e9ull));
            if(!id||id==Footprints::SharedOwner||std::find(ids.begin(),ids.end(),id)!=ids.end())continue;
            const auto u=[&](unsigned k){return double(Mix64(id^k)>>11)/9007199254740992.;};
            const double px=ox+(x+.10+.80*u(1))*lowPitch,py=oy+(y+.10+.80*u(2))*lowPitch;
            const auto h=sample(px,py);if(!GroundLife::DriftHabitat(h)||h.RockPotential>.52)continue;
            double hanami=1.;if constexpr(requires{h.Biome.HanamiFloor;})hanami=Sat(h.Biome.HanamiFloor);if(hanami<.25)continue;
            double nearest=9.;for(const auto& root:blocked)if(root.MatureRoot)nearest=std::min(nearest,std::hypot(px-root.X,py-root.Y));if(nearest>=8.)continue;
            const double shade=Smooth(.24,.68,h.CanopyPotential),damp=Smooth(.12,.45,h.Moisture);
            const double patch=.72*(.5+.5*Noise(seed,px,py,1.35,0x62714u))+.28*(.5+.5*Noise(seed,px,py,.43,0x62717u));
            const double weight=shade*damp*(1.-Smooth(4.5,8.,nearest))*(1.-Smooth(.38,.62,h.RockPotential))*(.5+.5*hanami);
            const double retention=Smooth(.38,.72,patch)*weight;
            if(retention<.14||u(3)>.32+.68*retention)continue;fine.push_back({id,px,py,retention+.12*u(4)});
        }
        std::sort(fine.begin(),fine.end(),[](const Extra& A,const Extra& B){return A.Rank==B.Rank?A.Id<B.Id:A.Rank>B.Rank;});
        for(const auto& c:fine){
            if(out.Items.size()>=TileCap||out.LowLeafAdded>=LowLeafCap)break;
            if(std::find(ids.begin(),ids.end(),c.Id)!=ids.end())continue;
            const auto u=[&](unsigned k){return double(Mix64(c.Id^k)>>11)/9007199254740992.;};
            const double k=u(5);const unsigned code=k<.48?401u:k<.74?402u:k<.88?403u:k<.97?404u:405u;
            const auto* form=Verdant::Arbor::Litter::Find(code);const auto* shape=Footprints::ShapeFor(code);if(!form||!shape)continue;++out.Requested;
            const unsigned triangles=shape->Lods[LowLeafLod].Triangles;
            const auto h=sample(c.X,c.Y);const double scale=Lerp(form->MinScale,form->MaxScale,u(6)),radius=form->RadiusM*scale;
            if(!triangles||out.LowLeafTriangles+triangles>LowLeafTriangleCap||h.Slope>form->MaxGrade||
               c.X-radius-Gap<ox||c.X+radius+Gap>ox+TileMetres||c.Y-radius-Gap<oy||c.Y+radius+Gap>oy+TileMetres||
               !Clear(c.X,c.Y,radius,blocked)||!Clear(c.X,c.Y,radius,fallback)){++out.Rejected;continue;}
            const Item item{{c.Id,code,c.X,c.Y,h.HeightM,h.NormalX,h.NormalY,h.NormalZ,u(7)*6.283185307179586,scale},false,0.,0,true,true};
            if(!RasterItem(item,tile,cells)||!occupancy.Clear(cells)){++out.Rejected;continue;}
            bool fit=true;for(unsigned j=0;j<8;++j){const double a=double(j)*.7853981633974483,dx=radius*std::cos(a),dy=radius*std::sin(a);const auto q=sample(c.X+dx,c.Y+dy);const double z=h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ;
                if(!GroundLife::DriftHabitat(q)||std::abs(q.HeightM-z)>form->ReliefM*scale+.002){fit=false;break;}}
            if(!fit||!occupancy.Mark(cells)){++out.Rejected;continue;}
            Footprints::Reserve(out.ReservationOwners,cells,c.Id);ids.push_back(c.Id);out.Items.push_back(item);++out.LowLeafAdded;out.LowLeafTriangles+=triangles;out.LowLeafSourceCells+=shape->Lods[LowLeafLod].Cells;
        }
    }
    out.LowLeafEnvelopeCells=occupancy.Cells()-out.OrientedCells;return out;
}
}
