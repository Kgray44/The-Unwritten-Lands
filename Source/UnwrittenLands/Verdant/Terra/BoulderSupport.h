#pragma once
#include "../../CoastRill.h"
#include <numbers>

namespace Terra::Valley
{
namespace Footing
{
// SM_BoulderFit, original Tools/GroveArt.py _boulder().points[:18] / 100.
// The lower ring is open. Test its entire perimeter against the support.
struct Point { double X,Y,Z; };
inline constexpr Point Rim[]={
    {0.560779179,0.000000000,-0.547914406},
    {0.592526323,0.201541387,-0.508334547},
    {0.421223843,0.351596850,-0.498159390},
    {0.238893058,0.477405966,-0.604510893},
    {-0.008243156,0.460965332,-0.676347260},
    {-0.215896470,0.465156004,-0.639021129},
    {-0.460653468,0.475445103,-0.681355232},
    {-0.643657854,0.351091393,-0.781786340},
    {-0.819871456,0.202727844,-0.779643247},
    {-0.778220821,0.000000000,-0.691049089},
    {-0.665722096,-0.158605824,-0.707541375},
    {-0.604509666,-0.325258503,-0.736420727},
    {-0.430606942,-0.434518785,-0.632695047},
    {-0.240758066,-0.576037232,-0.560587142},
    {0.016618440,-0.571846560,-0.589524650},
    {0.208846532,-0.436479647,-0.566404702},
    {0.382075656,-0.325763960,-0.466819394},
    {0.438376963,-0.157419367,-0.491885430},
};

inline constexpr double MaxGrade=.675; // 34 degrees, loose freestanding stone

template<class HeightCm>
bool Accept(const Coast::StoneSite& s,const HeightCm& z)
{
    // Bounds include the whole scaled mesh with room for all 3 indices.
    if (!(std::abs(s.X)<500. && std::abs(s.Y)<500. &&
          s.Scale>0. && s.Scale<=2. && s.ScaleY>0. && s.ScaleY<=2.5 &&
          s.ScaleZ>0. && s.ScaleZ<=2.5 && std::abs(s.Yaw)<=360. &&
          std::abs(s.Roll)<=20. && std::isfinite(s.GroundCm))) return false;
    const auto face=Coast::RillFace(s.X*.25,s.Y*.25);
    const int k=(face.Y+128)*257+face.X+128;
    const double h=z(k),u=z(k+face.Step),v=z(k+257*face.Step);
    if (!(std::abs(face.At(h,u,v)-s.GroundCm)<.001 &&
        (u-h)*(u-h)+(v-h)*(v-h)<=400.*400.*MaxGrade*MaxGrade)) return false;

    const double yaw=s.Yaw*std::numbers::pi/180.,roll=s.Roll*std::numbers::pi/180.;
    const double cy=std::cos(yaw),sy=std::sin(yaw),cr=std::cos(roll),sr=std::sin(roll);
    const auto place=[&](Point p)
    {
        const double x=p.X*s.Scale,y=p.Y*s.ScaleY*cr+p.Z*s.ScaleZ*sr;
        return Point{s.X+x*cy-y*sy,s.Y+x*sy+y*cy,
            .01*s.GroundCm-.15*s.Scale+p.Z*s.ScaleZ*cr-p.Y*s.ScaleY*sr};
    };
    const auto buried=[&](Point p)
    {
        const auto q=Coast::RillFace(p.X*.25,p.Y*.25);
        const int i=(q.Y+128)*257+q.X+128;
        const double floor=.01*q.At(z(i),z(i+q.Step),z(i+257*q.Step));
        return std::isfinite(floor) && floor>=p.Z+.015;
    };
    Point a=place(Rim[17]);
    for (Point local:Rim)
    {
        const Point b=place(local);
        if (!buried(b)) return false;
        // The height difference is linear inside a face. Its minimum
        // lies at a rim endpoint or at an X, Y or X+Y grid crossing.
        auto crosses=[&](double start,double end)
        {
            const double low=std::min(start,end),high=std::max(start,end);
            for (double line=4.*(1.+std::floor(low*.25));line<high;line+=4.)
            {
                const double alpha=(line-start)/(end-start);
                if (!buried({a.X+alpha*(b.X-a.X),a.Y+alpha*(b.Y-a.Y),a.Z+alpha*(b.Z-a.Z)}))
                    return false;
            }
            return true;
        };
        if (!crosses(a.X,b.X) || !crosses(a.Y,b.Y) || !crosses(a.X+a.Y,b.X+b.Y)) return false;
        a=b;
    }
    return true;
}
}

// Filter an already accepted BoulderAt result, using the same pre-carve
// centimetres in both Populate and BuildCreek. Never filter old worlds.
// The existing water solver and mesh seating still own final bed contact.
template<class HeightCm>
bool BoulderSupported(int recipe,const Coast::StoneSite& site,const HeightCm& z)
{
    return recipe!=8 || Footing::Accept(site,z);
}
}
