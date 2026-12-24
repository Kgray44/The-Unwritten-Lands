#pragma once
// Diagnostic sampling only: exact source triangle surface, no synthetic
// foliage or source asset modification.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace Verdant::Zephyr::FernWitness {
struct Point { double X=0.,Y=0.,Z=0.; };
using Triangle=std::array<Point,3>;
inline Point Mix(Point a,Point b,double t){return {a.X+(b.X-a.X)*t,a.Y+(b.Y-a.Y)*t,a.Z+(b.Z-a.Z)*t};}
inline Point Barycentric(const Triangle& t,double a,double b,double c){
    return {a*t[0].X+b*t[1].X+c*t[2].X,a*t[0].Y+b*t[1].Y+c*t[2].Y,a*t[0].Z+b*t[1].Z+c*t[2].Z};
}
inline double Distance2(Point a,Point b){const double x=a.X-b.X,y=a.Y-b.Y,z=a.Z-b.Z;return x*x+y*y+z*z;}
inline bool Finite(Point p){return std::isfinite(p.X)&&std::isfinite(p.Y)&&std::isfinite(p.Z);}
inline std::vector<Point> ClipBelow(const Triangle& t,double roof){
    if(!std::isfinite(roof)||!std::all_of(t.begin(),t.end(),Finite))return {};
    std::vector<Point> out;
    for(unsigned i=0;i<3;++i){
        const Point a=t[i],b=t[(i+1)%3];const bool ia=a.Z<=roof,ib=b.Z<=roof;
        if(ia)out.push_back(a);
        if(ia!=ib)out.push_back(Mix(a,b,std::clamp((roof-a.Z)/(b.Z-a.Z),0.,1.)));
    }
    return out;
}
inline std::vector<Point> Basal(const Triangle& t,double minimum,double height){
    if(!std::isfinite(minimum)||!std::isfinite(height)||height<=0.)return {};
    // The existing real-contact gate remains the lowest 4% and <=3 cm
    // from actual terrain (terrain is checked by the caller).
    const auto clipped=ClipBelow(t,minimum+.04*height);
    std::vector<Point> out;
    for(unsigned i=1;i+1<clipped.size();++i){
        const Triangle tri{clipped[0],clipped[i],clipped[i+1]};
        for(int a=0;a<=4;++a)for(int b=0;b<=4-a;++b){
            auto p=Barycentric(tri,a*.25,b*.25,(4-a-b)*.25);
            if(p.Z+1.e-7<minimum||p.Z>minimum+.04*height+1.e-7)continue;
            if(std::none_of(out.begin(),out.end(),[p](Point q){return Distance2(p,q)<.0004;}))out.push_back(p);
        }
    }
    return out;
}
inline std::vector<Point> Frond(const Triangle& t,Point center,double width,double minimum,double height){
    if(!Finite(center)||!std::isfinite(width)||!std::isfinite(minimum)||!std::isfinite(height)||width<=0.||height<=0.||
        !std::all_of(t.begin(),t.end(),Finite))return {};
    std::vector<Point> out;
    // Interior surface points, not AABB corners/tips. Include low lateral
    // fronds instead of imposing a high upright-tree crown band.
    for(const std::array<double,3>& w:std::array<std::array<double,3>,4>{{{{1./3.,1./3.,1./3.}},{{.6,.2,.2}},{{.2,.6,.2}},{{.2,.2,.6}}}}){
        const auto p=Barycentric(t,w[0],w[1],w[2]);
        const double h=(p.Z-minimum)/height;
        if(h>=.08&&h<=1.001&&std::hypot(p.X-center.X,p.Y-center.Y)>=.10*width)out.push_back(p);
    }
    return out;
}
}
