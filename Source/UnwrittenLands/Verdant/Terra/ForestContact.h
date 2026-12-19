#pragma once
#include "Woodland.h"

namespace Terra::Woodland
{
namespace Support
{
struct Point
{
    double X,Y,Z;
    bool operator==(const Point&) const=default;
};
struct Surface
{
    double Min=1.e6,Max=-1.e6,Along=0.,Across=0.;
    double Residual() const {return std::max(-Min,Max);}
    bool operator==(const Surface&) const=default;
};

// A clipped triangle or quadrilateral gains at most one vertex per half-plane.
template<std::size_t N,class Visit>
inline bool Clip(const Face& f,const std::array<Point,N>& corners,Visit&& visit)
{
    static_assert(N==3 || N==4);
    std::array<Point,10> points{},next{};
    std::copy(corners.begin(),corners.end(),points.begin());
    int n=int(N);
    const auto cut=[&](auto distance)
    {
        if (n==0) return;
        int count=0;
        auto a=points[n-1];
        double da=distance(a);
        for (int i=0;i<n;++i)
        {
            const auto& b=points[i];
            const double db=distance(b);
            if ((da<0.)!=(db<0.))
            {
                const double t=da/(da-db);
                next[count++]={a.X+t*(b.X-a.X),a.Y+t*(b.Y-a.Y),a.Z+t*(b.Z-a.Z)};
            }
            if (db>=0.) next[count++]=b;
            a=b; da=db;
        }
        n=count;
        points.swap(next);
    };
    cut([&](Point p){return f.Sign*(p.X-f.X);});
    cut([&](Point p){return f.Sign*(p.Y-f.Y);});
    cut([&](Point p){return 4.-f.Sign*(p.X-f.X+p.Y-f.Y);});
    return !n || visit(points,n);
}

// Affine interpolation of ground minus support Z on every clipped face.
// Handles both a horizontal lip and the projected footprint of a pitched,
// rolled solid. Vertices of the clipped convex polygons are sufficient.
inline std::optional<Surface> Sweep(const Valley::World& w,const std::array<Point,4>& corners,
                                    double dx,double dy)
{
    double left=512.,right=-512.,bottom=512.,top=-512.;
    for (const auto& p:corners)
    {
        if (!std::isfinite(p.X+p.Y+p.Z)) return {};
        left=std::min(left,p.X); right=std::max(right,p.X);
        bottom=std::min(bottom,p.Y); top=std::max(top,p.Y);
    }
    Surface out;
    const bool ok=Faces(w,left,bottom,right,top,[&](const Face& f)
    {
        return Clip(f,corners,[&](const auto& points,int n)
        {
            out.Along=std::max(out.Along,std::abs(f.East*dx+f.North*dy));
            out.Across=std::max(out.Across,std::abs(f.North*dx-f.East*dy));
            for (int i=0;i<n;++i)
            {
                const auto& p=points[i];
                const double z=f.Height(p.X,p.Y);
                if (!(z>1.2)) return false;
                out.Min=std::min(out.Min,z-p.Z); out.Max=std::max(out.Max,z-p.Z);
            }
            return true;
        });
    });
    if (!ok || out.Min>out.Max) return {};
    return out;
}
}

struct Refuge
{
    double Z,LipErrorM,ResidualM,Along,Across,RetreatZ,SoilDepthM,Pocket,RootExposure;
    bool operator==(const Refuge&) const=default;
};

// Terrain half of the Wilds warren. Out points toward feed. No excavation.
// Relics still checks its actual tilted arch, Wilds the 3 m approach, identity
// and parent gap. wholeDry must cover the whole pad and lane after carving.
inline std::optional<Refuge> Mouth(const Valley::World& w,double x,double y,double z,
                                   double outX,double outY,bool wholeDry)
{
    if (!wholeDry || !Supported(w) || !(std::abs(std::hypot(outX,outY)-1.)<1.e-9)) return {};
    const auto s=w.At(x,y);
    if (!s || !Support::Inland(*s,.85) || !(std::abs(s->ElevationM-z)<=.02)) return {};
    const double east=-s->NormalX/s->NormalZ,north=-s->NormalY/s->NormalZ;
    const auto at=[&](double along,double side)
    {
        const double u=outX*along-outY*side,v=outY*along+outX*side;
        return Support::Point{x+u,y+v,s->ElevationM+east*u+north*v};
    };
    const std::array<Support::Point,4> pad={at(-.82,-.21),at(.70,-.21),at(.70,.21),at(-.82,.21)};
    const auto base=Support::Sweep(w,pad,outX,outY);
    if (!base || base->Along>.23 || base->Across>.23 || base->Residual()>.05) return {};
    // No soil excavation implied. Return the thinnest estimated cover
    // at the four corners, lip and retreat centre for ecological ranking.
    const auto rear=at(-.52,0.);
    const auto retreat=w.At(rear.X,rear.Y);
    if (!retreat) return {};
    double depth=2.,pocket=0.,roots=0.;
    for (const auto& p:{pad[0],pad[1],pad[2],pad[3],at(0.,0.),rear})
    {
        const auto field=At(w,p.X,p.Y);
        if (!field) return {};
        depth=std::min(depth,field->SoilDepthM);
        pocket+=field->Pocket;
        roots=std::max(roots,field->ExposedRoot);
    }
    return Refuge{s->ElevationM,std::abs(s->ElevationM-z),base->Residual(),base->Along,base->Across,
                  retreat->ElevationM,depth,pocket/6.,roots};
}

// A33 (451/452), yaw in radians from +X toward +Y. Origin is the *butt*
// pivot on the proposed plane, not the centre of the log or burrow lip.
// Use V6's established rigid pose. No extra sink or ground adjustment.
struct Bearing
{
    Support::Point Forward,Side,Up;
    double ResidualM,MinBurialM,MaxBurialM;
    bool operator==(const Bearing&) const=default;
};
inline std::optional<Bearing> Bed(const Valley::World& w,double x,double y,double z,double headingRad,
                                  double east,double north,double scale,bool wholeDry)
{
    if (!wholeDry || !Supported(w) || !(std::isfinite(headingRad+z) && std::hypot(east,north)<=.6 &&
        scale>=.90 && scale<=1.06)) return {};
    const auto center=w.At(x,y);
    if (!center || !Support::Inland(*center,6.02*scale) ||
        std::abs(center->ElevationM-z)>.018*scale) return {};
    const double dx=std::cos(headingRad),dy=std::sin(headingRad),h=dx*east+dy*north;
    const double a=1./std::hypot(1.,h),b=1./std::hypot(1.,east,north);
    const Support::Point f{dx*a,dy*a,h*a},u{-east*b,-north*b,b};
    const Support::Point v{u.Y*f.Z-u.Z*f.Y,u.Z*f.X-u.X*f.Z,u.X*f.Y-u.Y*f.X};
    const auto at=[&](double i,double j,double k)
    {
        return Support::Point{x+scale*(i*f.X+j*v.X+k*u.X),y+scale*(i*f.Y+j*v.Y+k*u.Y),
                              z+scale*(i*f.Z+j*v.Z+k*u.Z)};
    };
    const auto range=[&](double lo,double hi,double width,double level)
    {
        return Support::Sweep(w,{at(lo,-width,level),at(hi,-width,level),
                                 at(hi,width,level),at(lo,width,level)},dx,dy);
    };
    const auto plane=range(0.,6.,.30,0.);
    if (!plane || plane->Residual()>.018*scale) return {};
    // Shifting along local -Z changes the projected XY. Test this actual
    // continuous strip independently. Report penetration normal to the bed.
    const auto keel=range(.50,5.50,.035,-.030);
    if (!keel || keel->Min*b<.012*scale || keel->Max*b>.048*scale) return {};
    return Bearing{f,v,u,plane->Residual(),keel->Min*b,keel->Max*b};
}
}
