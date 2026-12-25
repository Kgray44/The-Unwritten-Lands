#pragma once
#include "StudioAdaptiveMesh.h"
namespace WildwoodStudio {
// Real triangle geometry audit, not vertex-average normal, renderer colour,
// or analytic terrain sample. No mesh writer and no new revision activation.
struct PhysicalSlopeAudit
{
    bool Valid=false;
    std::size_t Faces=0,ChangedFaces=0,ProtectedChangedFaces=0;
    std::size_t NewlyUnwalkable=0,NewlyWalkable=0;
    double MaximumRaiseM=0.,MaximumDropM=0.,MaximumFaceGradeChange=0.;
    double MaximumEdgeGradeChange=0.,MaximumNormalDeltaDegrees=0.;
    double MaximumNewlyUnwalkableGrade=0.;
    std::size_t WorstFace=0,FirstNewlyUnwalkable=std::numeric_limits<std::size_t>::max();
};
struct SlopeFaceGradient {double X=0.,Y=0.;};
inline bool PhysicalFaceGradient(const AdaptiveMesh& M,std::size_t Face,SlopeFaceGradient& G)
{
    const auto& I=M.Indices();const auto& V=M.Vertices();
    if(Face>=I.size()/3)return false;
    const auto& a=V[I[3*Face]];const auto& b=V[I[3*Face+1]];const auto& c=V[I[3*Face+2]];
    const double bx=M.X(b)-M.X(a),by=M.Y(b)-M.Y(a),cx=M.X(c)-M.X(a),cy=M.Y(c)-M.Y(a);
    const double bz=double(b.HeightM)-a.HeightM,cz=double(c.HeightM)-a.HeightM,det=bx*cy-by*cx;
    if(!std::isfinite(det)||std::abs(det)<1.e-10)return false;
    G={(bz*cy-by*cz)/det,(bx*cz-bz*cx)/det};
    return std::isfinite(G.X)&&std::isfinite(G.Y);
}
inline PhysicalSlopeAudit AuditPhysicalSlope(const AdaptiveMesh& Base,const AdaptiveMesh& Trial,double ActualWalkableFloorZ)
{
    PhysicalSlopeAudit Q;
    const auto& A=Base.Vertices();const auto& B=Trial.Vertices();const auto& I=Base.Indices();
    if(!std::isfinite(ActualWalkableFloorZ)||ActualWalkableFloorZ<=0.||ActualWalkableFloorZ>=1.||
       A.empty()||A.size()!=B.size()||I.empty()||I.size()%3||I!=Trial.Indices()||Base.Cells()!=Trial.Cells()||
       Base.CellFaceOffsets()!=Trial.CellFaceOffsets())return Q;
    for(std::size_t k=0;k<A.size();++k){
        if(A[k].X8!=B[k].X8||A[k].Y8!=B[k].Y8||A[k].WaterM!=B[k].WaterM||A[k].DrainageM!=B[k].DrainageM||A[k].Channel!=B[k].Channel)return Q;
        const double d=double(B[k].HeightM)-A[k].HeightM;
        if(!std::isfinite(d))return Q;
        Q.MaximumRaiseM=std::max(Q.MaximumRaiseM,d);Q.MaximumDropM=std::max(Q.MaximumDropM,-d);
    }
    Q.Faces=I.size()/3;
    for(std::size_t f=0;f<Q.Faces;++f){
        const std::array<std::uint32_t,3> ids{I[3*f],I[3*f+1],I[3*f+2]};
        if(std::any_of(ids.begin(),ids.end(),[&](auto k){return k>=A.size();}))return Q;
        bool changed=false,protectedFace=false;
        for(const auto k:ids){changed=changed||A[k].HeightM!=B[k].HeightM;
            protectedFace=protectedFace||A[k].Channel||double(A[k].HeightM)-A[k].WaterM<2.5||A[k].DrainageM<10.f;}
        if(!changed)continue;
        ++Q.ChangedFaces;Q.ProtectedChangedFaces+=std::size_t(protectedFace);
        SlopeFaceGradient oldG,newG;if(!PhysicalFaceGradient(Base,f,oldG)||!PhysicalFaceGradient(Trial,f,newG))return Q;
        const double oldGrade=std::hypot(oldG.X,oldG.Y),newGrade=std::hypot(newG.X,newG.Y);
        const double oldZ=1./std::hypot(1.,oldGrade),newZ=1./std::hypot(1.,newGrade);
        if(oldZ>=ActualWalkableFloorZ&&newZ<ActualWalkableFloorZ){++Q.NewlyUnwalkable;Q.MaximumNewlyUnwalkableGrade=std::max(Q.MaximumNewlyUnwalkableGrade,newGrade);if(Q.FirstNewlyUnwalkable==std::numeric_limits<std::size_t>::max())Q.FirstNewlyUnwalkable=f;}
        if(oldZ<ActualWalkableFloorZ&&newZ>=ActualWalkableFloorZ)++Q.NewlyWalkable;
        const double change=std::hypot(newG.X-oldG.X,newG.Y-oldG.Y);
        if(change>Q.MaximumFaceGradeChange){Q.MaximumFaceGradeChange=change;Q.WorstFace=f;}
        const double dp=(1.+oldG.X*newG.X+oldG.Y*newG.Y)*oldZ*newZ;
        Q.MaximumNormalDeltaDegrees=std::max(Q.MaximumNormalDeltaDegrees,std::acos(std::clamp(dp,-1.,1.))*180./3.14159265358979323846);
        for(std::size_t j=0;j<3;++j){const auto k=ids[j],l=ids[(j+1)%3];const double dist=std::hypot(Base.X(A[k])-Base.X(A[l]),Base.Y(A[k])-Base.Y(A[l]));
            if(!std::isfinite(dist)||dist<=0.)return Q;
            const double delta=std::abs((double(B[k].HeightM)-A[k].HeightM)-(double(B[l].HeightM)-A[l].HeightM));
            Q.MaximumEdgeGradeChange=std::max(Q.MaximumEdgeGradeChange,delta/dist);}
    }
    Q.Valid=true;return Q;
}
}
