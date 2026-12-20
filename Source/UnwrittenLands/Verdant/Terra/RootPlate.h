#pragma once
#include "ForestContact.h"
#include <numbers>

namespace Terra::Woodland::Plate
{
// An optional fresh-world primitive, never applied to an existing save.
// Exactly one V6 451 witness in uncarved Wildwood. Positions in island m.
// Carry the revision AND acquisition tokens through staging and commit.
inline constexpr unsigned Revision=1;
inline constexpr std::uint64_t Event=9537249463940356182ull;
struct Key
{
    std::uint64_t Id,Snapshot,Token,Surface;
    unsigned Producer,Digest,Version;
    bool operator==(const Key&) const=default;
};
using Point=Support::Point;
struct Vertex
{
    Point P;
    double B,C; // interpolate every parent channel with (1-B-C,B,C)
    bool operator==(const Vertex&) const=default;
};
struct Contact
{
    double Height,East,North;
    int Primitive;
};
struct Replacement
{
    static constexpr int Segments=12;
    static constexpr int Parent=Valley::Index(76,160); // -208,128 lower triangle
    using Face=std::array<int,3>;
    Key Stamp{};
    std::array<Vertex,4+2*Segments> Vertices{};
    std::array<Face,4*Segments+3> Faces{};
    double Grade=0.,Residual=0.,RingM=0.;
    bool operator==(const Replacement&) const=default;

    // Same original diagonal and exact displaced primitives for placement,
    // ground, collision verification and the owner-side replacement lookup.
    std::optional<Contact> At(Key current,double x,double y) const
    {
        if (Stamp!=current || current.Id!=Event || current.Version!=Revision || !current.Surface ||
            !(x>=-208. && y>=128. && x+y<=-76.)) return {};
        for (int i=0;i<int(Faces.size());++i)
        {
            const auto [a,b,c]=Faces[i];
            if (std::min({a,b,c})<0 || std::max({a,b,c})>=int(Vertices.size())) return {};
            const auto p=Vertices[a].P,u=Vertices[b].P,v=Vertices[c].P;
            const double dx=u.X-p.X,dy=u.Y-p.Y,ex=v.X-p.X,ey=v.Y-p.Y;
            const double d=dx*ey-dy*ex;
            if (!(d>0.)) return {};
            const double s=((x-p.X)*ey-(y-p.Y)*ex)/d,t=(dx*(y-p.Y)-dy*(x-p.X))/d;
            if (s>=-1.e-10 && t>=-1.e-10 && s+t<=1.+1.e-10)
                return Contact{p.Z+s*(u.Z-p.Z)+t*(v.Z-p.Z),
                    ((u.Z-p.Z)*ey-(v.Z-p.Z)*dy)/d,(dx*(v.Z-p.Z)-ex*(u.Z-p.Z))/d,i};
        }
        return {};
    }
};

// seat is the actual Relics::Seat. confirm must bind that entire pose,
// surface, event, frozen stand, water and unedited support rights. Check
// again immediately before owner swap. Never use a reconstructed fixture
// as a grant. Parent edges and all foot and keel triangles remain level
// with the original plane. No vertices are added to any external edge.
template<class Seat,class Confirm>
inline std::optional<Replacement> Stage(const Valley::World& w,Key key,const Seat& seat,const Confirm& confirm)
{
    if (!Supported(w) || w.Field.Seed!=204 || key.Id!=Event || key.Version!=Revision ||
        !key.Snapshot || !key.Token || !key.Surface || key.Producer!=0x54530107u ||
        key.Digest!=0x845b1ddbu || key.Producer!=w.Producer || key.Digest!=w.Digest ||
        !(seat.Ground.Residual>=0. && seat.Ground.Residual<=.018) || !seat.Count ||
        seat.Count>seat.Holds.size()) return {};
    const auto& frame=seat.Pose;
    const auto p=frame.At(-.33,-.48);
    const auto o=frame.Origin;
    if (!(std::hypot(o.X+205.4115591439,o.Y-128.3301252243)<.00001 &&
          std::abs(o.Z-58.3972964152)<.00001 && std::abs(p.X+205.9428907202)<.00001 &&
          std::abs(p.Y-128.5688430931)<.00001 && frame.Up.Z>.9999)) return {};
    // Verify the actual full keel even though the cut is behind the butt.
    // The pad and mouth intervals are in the plate's projected local frame.
    const double scale=std::hypot(frame.Forward.X,frame.Forward.Y);
    if (!(scale>.9999 && std::abs(frame.Up.X+.00249998437515)<1.e-7 &&
          std::abs(frame.Up.Y+.00249998437515)<1.e-7 &&
          std::abs(frame.Forward.X-.179064064605)<1.e-7 &&
          std::abs(frame.Forward.Y+.983835358641)<1.e-7)) return {};
    const auto lip=frame.At(-.26,.99);
    if (!Bed(w,o.X,o.Y,o.Z,std::atan2(frame.Forward.Y,frame.Forward.X),
             seat.Ground.East,seat.Ground.North,1.,true) ||
        !Mouth(w,lip.X,lip.Y,lip.Z,-frame.Forward.X/scale,-frame.Forward.Y/scale,true)) return {};
    const auto land=Woodland::At(w,p.X,p.Y);
    const auto ground=Footprint(w,p.X,p.Y,.166);
    if (!land || !(land->SoilDepthM>.05) || !ground || !(ground->Grade<.005)) return {};
    const std::optional<bool> permit=confirm(key,seat,p.X,p.Y,.166);
    if (!permit.value_or(false)) return {};
    Replacement mesh{};
    mesh.Stamp=key;
    constexpr int K=Replacement::Parent,N=Replacement::Segments;
    const double z=.01*w.HeightCm(K),u=.01*w.HeightCm(K+1),v=.01*w.HeightCm(K+Valley::Width);
    if (!(std::abs(z-58.39)<1.e-8 && std::abs(u-z-.01)<1.e-8 && std::abs(v-z-.01)<1.e-8)) return {};
    auto& verts=mesh.Vertices;
    const auto add=[&](int i,double x,double y,double change){
        const double b=.25*(x+208.),c=.25*(y-128.);
        verts[i]={{x,y,z+b*(u-z)+c*(v-z)+change},b,c};
    };
    add(0,-208.,128.,0.); add(1,-204.,128.,0.); add(2,-208.,132.,0.);
    constexpr double depth=.016,r=.68;
    // Similar polygons at radius r and 1. Integrating the piecewise
    // linear height over both rings gives zero net volume at this rise.
    mesh.RingM=depth*r*r/(1.+r);
    add(3,p.X,p.Y,-depth);
    const auto outer=[](int i){return 4+i%N;};
    const auto inner=[](int i){return 4+N+i%N;};
    int n=0;
    for (int i=0;i<3;++i)
    {
        const int j=(i+1)%3;
        const auto angle=[&](int k){return std::atan2(verts[k].P.Y-p.Y,verts[k].P.X-p.X);};
        const double a=angle(i),b=angle(j);
        const double arc=b>a?b-a:2.*std::numbers::pi+b-a;
        for (int f=0;f<4;++f)
        {
            const int k=4*i+f;
            const double t=a+.25*f*arc;
            const double radius=.163+.001*((7*k)%4);
            const double dx=radius*std::cos(t),dy=radius*std::sin(t);
            add(outer(k),p.X+dx,p.Y+dy,0.);
            add(inner(k),p.X+r*dx,p.Y+r*dy,mesh.RingM);
            mesh.Faces[n++]={f<2?i:j,outer(k+1),outer(k)};
            mesh.Faces[n++]={outer(k),outer(k+1),inner(k+1)};
            mesh.Faces[n++]={outer(k),inner(k+1),inner(k)};
            mesh.Faces[n++]={3,inner(k),inner(k+1)};
        }
        mesh.Faces[n++]={i,j,outer(4*i+2)};
    }
    if (n!=int(mesh.Faces.size())) return {};
    for (const auto& a:verts)
    {
        if (!(a.B>=0. && a.C>=0. && a.B+a.C<=1.)) return {};
        const auto& q=a.P;
        const double dz=(q.X-o.X)*frame.Up.X+(q.Y-o.Y)*frame.Up.Y+(q.Z-o.Z)*frame.Up.Z;
        mesh.Residual=std::max(mesh.Residual,std::abs(dz/frame.Up.Z));
    }
    double area=0.;
    for (auto [a,b,c]:mesh.Faces)
    {
        const auto x=verts[a].P,y=verts[b].P,h=verts[c].P;
        const double ab=y.X-x.X,ac=h.X-x.X,de=y.Y-x.Y,df=h.Y-x.Y;
        const double d=ab*df-ac*de;
        if (!(d>1.e-6)) return {};
        area+=d*.5;
        const double grade=std::hypot((y.Z-x.Z)*df-(h.Z-x.Z)*de,ab*(h.Z-x.Z)-ac*(y.Z-x.Z))/d;
        mesh.Grade=std::max(mesh.Grade,grade);
    }
    if (!(std::abs(area-8.)<1.e-8 && mesh.Grade<=.23 && mesh.Residual<=.018)) return {};
    return mesh;
}
}
