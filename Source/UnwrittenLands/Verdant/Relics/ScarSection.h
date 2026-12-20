#pragma once
#include "WindfallScene.h"

namespace Verdant::Relics::NurseLog::Scar
{
// The owner supplies the one immutable section in island centimetres.
// Terra lists faces CCW. BuildCreek emits (a,c,b) on this dry parent.
// Verify topology separately from the cooked collision and FloorAt.
using Mesh=Plate::Replacement;
using XYZ=std::array<double,3>;
using Indices=std::array<unsigned,3>;
static_assert(Mesh::Parent==160*257+76 && Terra::Valley::Width==257);
struct Record
{
    unsigned Faces=0,Seams=0,Queries=0;
    double ErrorCm=0.;
};

inline double Side(const XYZ& a,const XYZ& b,const XYZ& p)
{
    return (b[0]-a[0])*(p[1]-a[1])-(b[1]-a[1])*(p[0]-a[0]);
}

// Inclusive separation at a shared edge is intentional. A triangle
// meeting a cut only along the exact seam is a neighbour, not a cover.
inline bool Outside(const std::array<XYZ,3>& p,const std::array<XYZ,3>& q)
{
    const double area=Side(p[0],p[1],p[2]);
    if (!area) return false;
    for (unsigned i=0;i<3;++i)
    {
        const auto off=[&](const XYZ& v){
            const auto d=Side(p[i],p[(i+1)%3],v);
            return area>0. ? d<=0. : d>=0.;
        };
        if (off(q[0]) && off(q[1]) && off(q[2])) return true;
    }
    return false;
}

template<class Position,class Floor>
bool Match(const Mesh& patch,Plate::Key key,unsigned count,std::span<const unsigned> indices,
           const Position& position,const Floor& floor,Record& result)
{
    result={};
    if (patch.Stamp!=key || key.Version!=Plate::Revision || key.Id!=Treefall ||
        !key.Surface || !key.Token || !key.Snapshot || key.Digest!=0x845b1ddbu ||
        key.Producer!=0x54530107u || count<257*257+25 || indices.size()%3) return false;
    constexpr unsigned k=Mesh::Parent;
    std::array<unsigned,28> slots{};
    slots.fill(count);
    slots[0]=k; slots[1]=k+1; slots[2]=k+257;
    const std::array<XYZ,3> parent={position(k),position(k+1),position(k+257)};
    const auto cm=[](const auto& v)->XYZ{return {100.*v.P.X,100.*v.P.Y,100.*v.P.Z};};
    const auto same=[](const XYZ& a,const XYZ& b){
        return std::abs(a[0]-b[0])<=.005 && std::abs(a[1]-b[1])<=.005 && std::abs(a[2]-b[2])<=.005;
    };
    for (unsigned i=0;i<3;++i)
        if (!same(parent[i],cm(patch.Vertices[i])) ||
            parent[i][0]!=cm(patch.Vertices[i])[0] || parent[i][1]!=cm(patch.Vertices[i])[1]) return false;
    std::array<bool,51> seen{};
    std::array<bool,3> edges{};
    for (std::size_t t=0;t<indices.size();t+=3)
    {
        const Indices face={indices[t],indices[t+1],indices[t+2]};
        if (std::max({face[0],face[1],face[2]})>=count) return false;
        const std::array<XYZ,3> tri={position(face[0]),position(face[1]),position(face[2])};
        for (const auto& p:tri)
            if (!std::isfinite(p[0]+p[1]+p[2])) return false;
        if (Outside(parent,tri) || Outside(tri,parent))
        {
            for (unsigned j=0;j<3;++j)
            for (unsigned e=0;e<3;++e)
                if (face[j]==slots[e] && face[(j+1)%3]==slots[(e+1)%3])
                {
                    if (edges[e] || !(Side(tri[0],tri[1],tri[2])<0.)) return false;
                    edges[e]=true; ++result.Seams;
                }
            continue;
        }
        // Detect old parent, a second layer, split nodes, flipped winding
        // and holes even when all sampled floor traces happen to pass.
        std::array<int,3> local{};
        for (unsigned j=0;j<3;++j)
        {
            unsigned i=0;
            while (i<slots.size() && !same(tri[j],cm(patch.Vertices[i]))) ++i;
            if (i==slots.size() || (i>=3 && face[j]<257*257) ||
                (slots[i]!=count && slots[i]!=face[j])) return false;
            slots[i]=face[j];
            local[j]=int(i);
        }
        bool found=false;
        for (unsigned i=0;i<seen.size() && !found;++i)
        for (unsigned j=0;j<3;++j)
            if (patch.Faces[i]==Mesh::Face{local[j],local[(j+2)%3],local[(j+1)%3]})
            {
                if (seen[i]) return false;
                found=seen[i]=true;
                ++result.Faces;
                break;
            }
        if (!found) return false;
    }
    if (result.Seams!=3 || result.Faces!=seen.size() ||
        std::find(slots.begin(),slots.end(),count)!=slots.end()) return false;
    const auto verify=[&](XYZ p){
        const std::optional<double> z=floor(p);
        if (!z || !(std::abs(*z-p[2])<=.10)) return false;
        result.ErrorCm=std::max(result.ErrorCm,std::abs(*z-p[2]));
        ++result.Queries;
        return true;
    };
    for (const auto& v:patch.Vertices) if (!verify(cm(v))) return false;
    for (const auto& f:patch.Faces)
    {
        XYZ centre{};
        for (const int i:f)
        {
            const auto p=cm(patch.Vertices[i]);
            for (unsigned j=0;j<3;++j) centre[j]+=p[j]/3.;
        }
        if (!verify(centre)) return false;
    }
    return result.Queries==79;
}
}
