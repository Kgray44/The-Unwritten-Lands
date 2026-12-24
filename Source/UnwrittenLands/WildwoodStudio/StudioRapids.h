#pragma once
#include "StudioTerrain.h"
#include "StudioWaterMesh.h"

namespace WildwoodStudio {
// Static hydraulic geometry is not solved transport. This only separates
// naturally descending, physically supported wetted reaches from ordinary
// pools/streams and unsupported steep artifacts. No discharge, velocity,
// foam, spray, impact or airborne-water claim is manufactured here.
struct RapidGeometry {
    enum class Kind : unsigned char { Ordinary, Rapid, Unsupported };
    struct Face {Kind Type=Kind::Ordinary;double Longitudinal=0.,Cross=0.,SourceGrade=0.,SourceWidth=0.,Depth=0.;};
    std::vector<Face> Faces;
    std::vector<std::uint32_t> OrdinaryIndices,RapidIndices,UnsupportedIndices;
    unsigned RapidFaceCount=0,UnsupportedFaceCount=0;
    double RapidAreaM2=0.,UnsupportedAreaM2=0.,UnsupportedSteepAreaM2=0.,MaxRapidWidthM=0.,MaxRapidCrossGrade=0.,MaxRapidGrade=0.;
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
            const double sourceGrade=std::hypot(source.MeshWaterStageDX,source.MeshWaterStageDY);
            item.SourceGrade=sourceGrade;item.SourceWidth=source.MeshWaterSourceWidthM;item.Depth=actual.DepthM;
            if(sourceGrade>1.e-9){item.Longitudinal=(gx*source.MeshWaterStageDX+gy*source.MeshWaterStageDY)/sourceGrade;
                item.Cross=std::abs(gx*source.MeshWaterStageDY-gy*source.MeshWaterStageDX)/sourceGrade;}
            // A dry support vertex may set the clipped edge, but every
            // physically wet source corner must belong to a real routed
            // channel, not a perched pond/sea or an unrelated high stage.
            bool wetCorner=false,allWetRouted=true;
            const auto parent=water.SourceFaces[i/3];
            for(unsigned k=0;k<3;++k){const auto& v=mesh.Vertices()[mesh.Indices()[parent*3+k]];
                if(double(v.WaterM)-double(v.HeightM)<=.025)continue;
                wetCorner=true;const auto q=field.SurfaceSample(mesh.X(v),mesh.Y(v));
                const bool routed=q.MeshWaterChannel&&q.MeshWaterSourceNode!=NoReceiver&&q.MeshWaterSourceWidthM>=.65&&q.MeshWaterSourceDistanceM<=q.MeshWaterSourceWidthM+1.3+.00001;
                allWetRouted&=routed;}
            const bool realRoute=source.MeshWaterSourceNode!=NoReceiver&&source.MeshWaterSourceNode<field.Nodes().size()&&
                field.Nodes()[source.MeshWaterSourceNode].Channel&&source.MeshWaterSourceWidthM>=.65&&source.MeshWaterSourceWidthM<=3.6&&
                source.MeshWaterSourceDistanceM<=source.MeshWaterSourceWidthM+1.3+1.e-5;
            const bool proven=actual.Valid&&actual.DepthM>0.&&wetCorner&&allWetRouted&&realRoute&&sourceGrade>=.65&&
                item.Longitudinal>=.65&&item.Cross<=1.&&item.Longitudinal>=item.Cross;
            if(proven){item.Type=RapidGeometry::Kind::Rapid;++out.RapidFaceCount;out.RapidAreaM2+=area;
                out.MaxRapidWidthM=std::max(out.MaxRapidWidthM,2.*(item.SourceWidth+1.3));out.MaxRapidCrossGrade=std::max(out.MaxRapidCrossGrade,item.Cross);out.MaxRapidGrade=std::max(out.MaxRapidGrade,grade);}
            else if(grade>1.){item.Type=RapidGeometry::Kind::Unsupported;++out.UnsupportedFaceCount;out.UnsupportedAreaM2+=area;out.UnsupportedSteepAreaM2+=area;}
        }
        const auto& ids=water.Indices;auto& dst=item.Type==RapidGeometry::Kind::Rapid?out.RapidIndices:item.Type==RapidGeometry::Kind::Unsupported?out.UnsupportedIndices:out.OrdinaryIndices;
        dst.insert(dst.end(),ids.begin()+i,ids.begin()+i+3);out.Faces.push_back(item);
    }
    return out;
}
}
