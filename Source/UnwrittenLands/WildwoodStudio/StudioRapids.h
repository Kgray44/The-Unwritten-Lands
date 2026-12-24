#pragma once
#include "StudioTerrain.h"
#include "StudioWaterMesh.h"

namespace WildwoodStudio {
// Static hydraulic geometry is not solved transport. This only separates
// naturally descending, physically supported wetted reaches from ordinary
// pools/streams and unsupported steep artifacts. No discharge, velocity,
// foam, spray, impact or airborne-water claim is manufactured here.
struct RapidGeometry {
    enum class Kind : unsigned char { Ordinary, Rapid, RapidEdge, Unsupported };
    struct Face {Kind Type=Kind::Ordinary;double Longitudinal=0.,Cross=0.,SourceGrade=0.,SourceWidth=0.,ActualWidth=0.,EdgeOvershoot=0.,Depth=0.;unsigned FailureMask=0;};
    std::vector<Face> Faces;
    std::vector<std::uint32_t> OrdinaryIndices,RapidIndices,RapidEdgeIndices,UnsupportedIndices;
    unsigned RapidFaceCount=0,RapidEdgeFaceCount=0,UnsupportedFaceCount=0;
    double RapidAreaM2=0.,RapidEdgeAreaM2=0.,UnsupportedAreaM2=0.,UnsupportedSteepAreaM2=0.,MaxRapidWidthM=0.,MaxRapidActualWidthM=0.,MaxRapidEdgeOvershootM=0.,MaxRapidCrossGrade=0.,MaxRapidGrade=0.;
};
inline RapidGeometry SeparateRapids(const TerrainField& field,const AdaptiveMesh& mesh,const WaterMesh& water){
    RapidGeometry out;
    if(water.SourceFaces.size()!=water.Faces||water.Indices.size()!=std::size_t(water.Faces)*3)return out;
    out.Faces.reserve(water.Faces);
    for(std::size_t i=0;i<water.Indices.size();i+=3){
        const auto& a=water.Vertices[water.Indices[i]];const auto& b=water.Vertices[water.Indices[i+1]];const auto& c=water.Vertices[water.Indices[i+2]];
        const double ux=c.X-a.X,uy=c.Y-a.Y,uz=c.Z-a.Z,vx=b.X-a.X,vy=b.Y-a.Y,vz=b.Z-a.Z;
        const double nz=ux*vy-uy*vx,gx=-(uy*vz-uz*vy)/nz,gy=-(uz*vx-ux*vz)/nz,grade=std::hypot(gx,gy),area=.5*nz;
        RapidGeometry::Face item;
        if(grade>=.65){
            const double x=(a.X+b.X+c.X)/3.,y=(a.Y+b.Y+c.Y)/3.;
            const auto actual=mesh.Query(x,y);const auto source=field.SurfaceSample(x,y);
            item.Depth=actual.DepthM;
            const auto& nodes=field.Nodes();const auto& recipe=field.GetRecipe();
            const auto validSource=[&](std::size_t v){return v<nodes.size()&&nodes[v].Channel&&nodes[v].Receiver<nodes.size();};
            const auto connected=[&](std::size_t u,std::size_t v){return validSource(u)&&validSource(v)&&
                (u==v||nodes[u].Receiver==v||nodes[v].Receiver==u||nodes[u].Receiver==nodes[v].Receiver);};
            struct Corner {double X,Y,Depth;TerrainSample Source;};
            std::array<Corner,3> corners{};std::array<std::size_t,3> routed{};unsigned routedCount=0;
            double maxWetDepth=0.,parentSpan=0.;bool allWetRouted=true;
            const auto parent=water.SourceFaces[i/3];
            for(unsigned k=0;k<3;++k){const auto& v=mesh.Vertices()[mesh.Indices()[parent*3+k]];
                auto& q=corners[k];q={mesh.X(v),mesh.Y(v),double(v.WaterM)-double(v.HeightM),field.SurfaceSample(mesh.X(v),mesh.Y(v))};
                if(q.Depth<=0.)continue;
                maxWetDepth=std::max(maxWetDepth,q.Depth);
                const bool valid=q.Source.MeshWaterChannel&&validSource(q.Source.MeshWaterSourceNode)&&q.Source.MeshWaterSourceWidthM>=.65&&
                    q.Source.MeshWaterSourceWidthM<=3.6&&q.Source.MeshWaterSourceDistanceM<=q.Source.MeshWaterSourceWidthM+1.3+.00001;
                allWetRouted&=valid;if(valid)routed[routedCount++]=q.Source.MeshWaterSourceNode;
            }
            for(const auto& u:corners)for(const auto& v:corners)parentSpan=std::max(parentSpan,std::hypot(u.X-v.X,u.Y-v.Y));
            bool sameReach=routedCount>0;
            for(unsigned n=0;n<routedCount;++n)for(unsigned m=n+1;m<routedCount;++m)sameReach&=connected(routed[n],routed[m]);
            // The native water is the exact polygon clipped in this adaptive
            // source triangle, not a second analytic surface at the centroid.
            // Every positive parent corner must be routed. Every supporting
            // dry corner must be the same connected real reach; no pond/sea
            // or unrelated high stage may be bridged across a rapid face.
            for(const auto& q:corners){bool linked=false;for(unsigned n=0;n<routedCount;++n)linked|=connected(q.Source.MeshWaterSourceNode,routed[n]);sameReach&=linked;}
            bool centroidLinked=false;for(unsigned n=0;n<routedCount;++n)centroidLinked|=connected(source.MeshWaterSourceNode,routed[n]);
            const double rawGrade=std::hypot(source.MeshWaterStageDX,source.MeshWaterStageDY);
            double dx=0.,dy=0.;if(rawGrade>1.e-9){dx=source.MeshWaterStageDX/rawGrade;dy=source.MeshWaterStageDY/rawGrade;}
            item.Longitudinal=gx*dx+gy*dy;item.Cross=std::abs(gx*dy-gy*dx);item.SourceGrade=rawGrade;
            // Nearest route tangent is a direction, not the derivative of
            // the final continuous weighted bankfull stage. Measure that
            // actual *unclamped* hydraulic stage along the same real reach.
            const auto low=field.SurfaceSample(x-.20*dx,y-.20*dy),high=field.SurfaceSample(x+.20*dx,y+.20*dy);
            if(rawGrade>1.e-9&&connected(source.MeshWaterSourceNode,low.MeshWaterSourceNode)&&connected(source.MeshWaterSourceNode,high.MeshWaterSourceNode))
                item.SourceGrade=std::max(rawGrade,(high.MeshWaterUnclampedStageM-low.MeshWaterUnclampedStageM)/.40);
            // Exact clipped vertices may extend into the one source triangle
            // where the analytic route just becomes dry. Measure that actual
            // physical transverse envelope against the connected centreline,
            // not a guessed tolerance or an unconstrained centroid box.
            const auto side=field.Width();
            const auto distance=[&](std::size_t node,const WaterVertex& v){
                const auto end=nodes[node].Receiver;
                const double ax=double(node%side)*recipe.CellM-recipe.HalfExtentM,ay=double(node/side)*recipe.CellM-recipe.HalfExtentM;
                const double bx=double(end%side)*recipe.CellM-recipe.HalfExtentM,by=double(end/side)*recipe.CellM-recipe.HalfExtentM;
                const double vx0=bx-ax,vy0=by-ay,den=vx0*vx0+vy0*vy0,t=den>0.?Sat(((v.X-ax)*vx0+(v.Y-ay)*vy0)/den):0.;
                const double dist=std::hypot(v.X-ax-t*vx0,v.Y-ay-t*vy0);
                const double width=Lerp(nodes[node].ChannelWidthM,nodes[end].Channel?nodes[end].ChannelWidthM:nodes[node].ChannelWidthM,t);
                return std::pair{dist,width};};
            bool withinActualWidth=routedCount>0;
            for(const auto* v:{&a,&b,&c}){double best=1.e9,chosenWidth=0.;
                for(const auto& q:corners){bool linked=false;for(unsigned n=0;n<routedCount;++n)linked|=connected(q.Source.MeshWaterSourceNode,routed[n]);
                    if(!linked)continue;const auto [dist,width]=distance(q.Source.MeshWaterSourceNode,*v);if(dist<best){best=dist;chosenWidth=width;}}
                if(centroidLinked){const auto [dist,width]=distance(source.MeshWaterSourceNode,*v);if(dist<best){best=dist;chosenWidth=width;}}
                const double overshoot=std::max(0.,best-chosenWidth-1.3);item.EdgeOvershoot=std::max(item.EdgeOvershoot,overshoot);
                item.ActualWidth=std::max(item.ActualWidth,2.*best);item.SourceWidth=std::max(item.SourceWidth,chosenWidth);
                withinActualWidth&=chosenWidth>=.65&&chosenWidth<=3.6&&best<=4.9&&overshoot<=parentSpan+1.e-6;
            }
            item.FailureMask=(!actual.Valid||actual.DepthM<=0.?1u:0u)|(routedCount==0?2u:0u)|(!allWetRouted?4u:0u)|
                (!sameReach||!centroidLinked||!withinActualWidth?8u:0u)|(item.SourceGrade<.65?16u:0u)|
                (item.Longitudinal<.65?32u:0u)|(item.Cross>1.?64u:0u)|(item.Longitudinal<item.Cross?128u:0u);
            const bool proven=item.FailureMask==0;
            if(proven){
                // Thin positive-depth edge film stays explicitly separate;
                // no promotion to a deep rapid or manufactured water volume.
                const bool thin=maxWetDepth<=.025;item.Type=thin?RapidGeometry::Kind::RapidEdge:RapidGeometry::Kind::Rapid;
                if(thin){++out.RapidEdgeFaceCount;out.RapidEdgeAreaM2+=area;}else{++out.RapidFaceCount;out.RapidAreaM2+=area;}
                out.MaxRapidWidthM=std::max(out.MaxRapidWidthM,2.*(item.SourceWidth+1.3));out.MaxRapidActualWidthM=std::max(out.MaxRapidActualWidthM,item.ActualWidth);
                out.MaxRapidEdgeOvershootM=std::max(out.MaxRapidEdgeOvershootM,item.EdgeOvershoot);out.MaxRapidCrossGrade=std::max(out.MaxRapidCrossGrade,item.Cross);out.MaxRapidGrade=std::max(out.MaxRapidGrade,grade);}
            else if(grade>1.){item.Type=RapidGeometry::Kind::Unsupported;++out.UnsupportedFaceCount;out.UnsupportedAreaM2+=area;out.UnsupportedSteepAreaM2+=area;}
        }
        const auto& ids=water.Indices;auto& dst=item.Type==RapidGeometry::Kind::Rapid?out.RapidIndices:item.Type==RapidGeometry::Kind::RapidEdge?out.RapidEdgeIndices:item.Type==RapidGeometry::Kind::Unsupported?out.UnsupportedIndices:out.OrdinaryIndices;
        dst.insert(dst.end(),ids.begin()+i,ids.begin()+i+3);out.Faces.push_back(item);
    }
    return out;
}
}
