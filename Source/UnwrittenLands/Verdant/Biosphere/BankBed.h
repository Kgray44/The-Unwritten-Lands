#pragma once
#include "BankStand.h"
#include "../Arbor/Bankwood.h"
#include "../Terra/ContactDisc.h"

namespace Verdant::Biosphere::Woodland::BankBed
{
// Read the same mesh submitted to collision and the same packed heights
// used by BedAt. A missing node inside a patch is never dry ground.
struct Vertex { double Mesh,Ground,Upper; };
inline bool Flood(std::span<const Coast::RillPoint> course,double x,double y,double low,double radius)
{
    for (size_t k=1;k<course.size();++k)
    {
        const auto& a=course[k-1];
        const auto& b=course[k];
        const double dx=b.X-a.X,dy=b.Y-a.Y;
        const double t=std::clamp(((x-a.X)*dx+(y-a.Y)*dy)/std::max(1.e-12,dx*dx+dy*dy),0.,1.);
        if (std::hypot(x-a.X-t*dx,y-a.Y-t*dy)<4.35+radius && low<a.Z+t*(b.Z-a.Z)+.07)
            return true;
    }
    return false;
}
inline bool Valid(const Vertex& p)
{
    return std::isfinite(p.Mesh+p.Ground+p.Upper) && p.Mesh>1.25 &&
        std::abs(p.Mesh-p.Ground)<.0001;
}

// The caller certifies an unedited inland layout. Coarse corner heights
// are metres, fine coordinates are signed 25 cm grid indices.
template<class Patch,class Fine,class Base>
BankStand::Seat Inspect(double x,double y,double hold,double crown,unsigned code,double scale,
                        const Patch& patch,const Fine& fine,const Base& base)
{
    namespace H=Arbor::Hillside;
    const auto* art=H::BankFor(code);
    const auto* profile=art ? &art->Limits : H::Find(code);
    if (!profile || !(scale>=.90 && scale<=1.06 && hold>=1.15*scale && hold<=1.30 &&
        crown>=profile->CrownM*scale && crown<=4.5 && std::abs(x)<480. && std::abs(y)<480.)) return {};
    // Bound the entire overhanging crown, including adjacent cut cells.
    // A wet vertex excludes its whole incident triangle out to the
    // diagonal. This is a lower bound on shore distance, never a proxy
    // derived from distance to the old guide.
    double peak=-1.e6;
    const double shore=1.60+hold+.001;
    const bool open=Terra::Contacts::UnitDisc(128,x*.25,y*.25,std::max(crown,shore)*.25,
        [&](int i,int j,int d,const auto&){
            const int u=i-(d<0),v=j-(d<0);
            const bool cut=patch(u,v);
            if (!cut)
            {
                for (int k=0;k<3;++k)
                {
                    const double h=base(i+d*(k==1),j+d*(k==2));
                    if (!(h>1.25 && h<120.)) return false;
                    peak=std::max(peak,h);
                }
            }
            // Visit one half of a cut square per coarse triangle. Also
            // bound actual split edges of neighbouring transition fans.
            for (int b=0;b<=16;++b)
            for (int a=0;a+b<=16;++a)
            {
                if (!cut && a && b && a<16 && b<16) continue;
                const int m=16*i+d*a,n=16*j+d*b;
                const auto p=fine(m,n);
                if (!p) {if (cut) return false;continue;}
                if (!Valid(*p)) return false;
                if (!cut)
                {
                    const double h=base(i,j);
                    const double expected=h+(a*(base(i+d,j)-h)+b*(base(i,j+d)-h))/16.;
                    if (std::abs(p->Mesh-expected)>.00001 || p->Upper>=-.0005) return false;
                }
                const double distance=std::hypot(.25*m-x,.25*n-y);
                if (distance<=shore+.354 && p->Upper>=-.0005) return false;
                if (!cut || distance<=crown+.354) peak=std::max({peak,p->Mesh,p->Ground});
            }
            return true;
        });
    if (!open) return {};

    // A stitched square with unaltered edges is coplanar with each of
    // its two source faces. Subdivide for clipping only. Include both
    // sides of every tangent and the three packed nodes at a seam.
    auto vertex=[&](int i,int j,int d,int k)->std::optional<Vertex>{
        const int m=i+d*(k==1),n=j+d*(k==2);
        const auto p=fine(m,n);
        if (p) return p;
        const int u=int(std::floor((i-(d<0))/16.)),v=int(std::floor((j-(d<0))/16.));
        if (patch(u,v)) return {};
        const auto f=Coast::RillFace(m/16.,n/16.);
        const double h=f.At(base(f.X,f.Y),base(f.X+f.Step,f.Y),base(f.X,f.Y+f.Step));
        return Vertex{h,h,-1.};
    };
    BankStand::Seat out{};
    double pivot=0.;
    bool centre=false;
    auto supports=[&](double radius,double relief){
        double low=1.e6,high=-1.e6;
        const bool ok=Terra::Contacts::UnitDisc(2048,4.*x,4.*y,4.*radius,
            [&](int i,int j,int d,const Terra::Contacts::Clip& c){
                const auto a=vertex(i,j,d,0),b=vertex(i,j,d,1),e=vertex(i,j,d,2);
                if (!a || !b || !e || !Valid(*a) || !Valid(*b) || !Valid(*e)) return false;
                if (c.Inside(c.A,c.B))
                {
                    const double h=a->Mesh+c.A*(b->Mesh-a->Mesh)+c.B*(e->Mesh-a->Mesh);
                    if (centre && std::abs(h-pivot)>.0001) return false;
                    centre=true; pivot=h;
                }
                for (const auto f:{&Vertex::Mesh,&Vertex::Ground})
                {
                    const double h=(*a).*f,u=(*b).*f,v=(*e).*f;
                    const auto z=c.Range(h,u,v);
                    low=std::min(low,z.Lo); high=std::max(high,z.Hi);
                    out.Grade=std::max(out.Grade,4.*std::hypot(u-h,v-h));
                }
                return out.Grade<=profile->MaxGrade;
            });
        if (!ok || !centre) return false;
        out.Above=std::max(out.Above,high-pivot);
        out.Below=std::max(out.Below,pivot-low);
        return std::max(high-pivot,pivot-low)<=relief;
    };
    if (!supports(hold,.598*scale) ||
        (profile->RootM<1.15 && !supports(profile->RootM*scale,profile->ReliefM*scale))) return {};
    out.Z=pivot; out.CrownRise=std::max(0.,peak-pivot);
    out.Dry=true; out.Clear=true; out.WaterM=shore;
    return out;
}
}
