#pragma once
#include "../CoastField.h"
#include <array>

// Global metres about sea level. The same immutable chart is shared by
// catchments, tile producers, ecology and previews. No mutable random stream.
namespace Verdant::Province
{
inline constexpr unsigned Revision=1;
inline constexpr int ExtentM=1024, TileM=64, PitchM=1;
struct Point
{
    double X{},Y{};
    bool operator==(const Point&) const=default;
};
struct Peak { Point Centre; double RadiusM,HeightM,PlateauM; };
struct Anchor { Point Centre; double RadiusM; unsigned Family; };
struct Chart
{
    std::uint32_t Seed{};
    std::array<Peak,5> Peaks{};
    std::array<Anchor,16> Districts{};
    std::array<Point,9> Main{};
    std::array<Point,5> Left{},Right{};
    Point Start{};

    // Project the coastline noise onto a ring so every radial transect
    // has one unambiguous mouth and inner and outer offsets in metres.
    double Coast(double x,double y) const
    {
        const double r=std::hypot(x,y);
        if (r<1.) return 835.-r;
        const double u=x*835./r,v=y*835./r;
        const ::Coast::Field field{Seed,1024.,175.};
        return 835.+82.*field.Noise(u,v,405.,2700)+40.*field.Noise(u,v,162.,2701)
            +14.*field.Noise(u,v,63.,2702)-r;
    }

    std::array<double,16> Affinity(double x,double y) const
    {
        const ::Coast::Field field{Seed,1024.,175.};
        const double u=x+32.*field.Noise(x,y,141.,2703)+7.*field.Noise(x,y,43.,2704);
        const double v=y+32.*field.Noise(x,y,141.,2705)+7.*field.Noise(x,y,43.,2706);
        std::array<double,16> mix{};
        double sum=0.;
        for (const auto& a:Districts)
        {
            const double dx=u-a.Centre.X,dy=v-a.Centre.Y;
            const double inv=1./(1.+(dx*dx+dy*dy)/(a.RadiusM*a.RadiusM));
            const double w=inv*inv*inv;
            mix[a.Family]=w;
            sum+=w;
        }
        if (sum>0.) for (double& w:mix) w/=sum;
        return mix;
    }

    std::uint64_t Signature() const
    {
        std::uint64_t value=14695981039346656037ull;
        const auto add=[&](std::uint64_t n){value=(value^n)*1099511628211ull;};
        const auto cm=[&](double m){add(std::uint64_t(std::llround(m*100.)));};
        const auto point=[&](Point p){cm(p.X);cm(p.Y);};
        add(Revision); add(Seed); point(Start);
        for (const auto& p:Peaks) {point(p.Centre);cm(p.RadiusM);cm(p.HeightM);cm(p.PlateauM);}
        for (const auto& a:Districts) {point(a.Centre);cm(a.RadiusM);add(a.Family);}
        for (auto p:Main) point(p);
        for (auto p:Left) point(p);
        for (auto p:Right) point(p);
        return value;
    }
};

inline Chart Make(std::uint32_t seed)
{
    Chart c{};
    c.Seed=seed;
    const auto roll=[&](int i,unsigned layer){return ::Coast::Unit(seed,i,0,layer);};
    const auto between=[&](int i,unsigned layer,double a,double b){return ::Coast::Mix(a,b,roll(i,layer));};
    const auto metre=[](double m){return std::round(m*100.)*.01;};
    const double angle=roll(0,2710)*6.283185307179586;
    const double east=std::cos(angle),north=std::sin(angle);
    const auto place=[&](double u,double v)
    {
        return Point{metre(east*u-north*v),metre(north*u+east*v)};
    };
    const auto shore=[&](double a,double inset)
    {
        const double x=std::cos(a),y=std::sin(a);
        const double radius=100.+c.Coast(x*100.,y*100.)-inset;
        return Point{metre(x*radius),metre(y*radius)};
    };
    // Junction order is fixed. Each tributary comes from the opposite
    // hillside and has independent bend lengths and a common join vertex.
    constexpr double stations[]{-546.,-392.,-227.,-62.,128.,307.,510.};
    for (int i=0;i<7;++i)
        c.Main[i]=place(stations[i]+between(i,2711,-35.,35.),between(i,2712,-70.,70.));
    c.Main[7]=shore(angle,0.);
    c.Main[8]=place(995.,0.);
    for (int i=0;i<4;++i)
    {
        c.Left[i]=place(-326.+72.*i+between(i,2713,-55.,55.),551.-126.*i+between(i,2714,-17.,17.));
        c.Right[i]=place(48.+65.*i+between(i,2715,-56.,56.),-584.+134.*i+between(i,2716,-17.,17.));
    }
    c.Left[4]=c.Main[3]; c.Right[4]=c.Main[5];
    c.Start=place(between(0,2717,290.,389.),between(0,2718,193.,258.));
    // Seeded uplift and summit benches. The first three occupy different
    // headwaters. Remaining massifs grow on the flanks between valleys.
    constexpr Point ridges[]{{-534.,-224.},{-480.,380.},{262.,-491.},{-201.,-357.},{102.,479.}};
    const int high=int(roll(0,2719)*5.);
    for (int i=0;i<5;++i)
    {
        const auto p=ridges[i];
        c.Peaks[i]={place(p.X+between(i,2720,-70.,70.),p.Y+between(i,2721,-52.,52.)),
            metre(between(i,2722,171.,261.)),metre(i==high ? between(i,2723,166.,175.) : between(i,2724,110.,154.)),
            metre(between(i,2725,29.,68.))};
    }
    // Shuffle lowland habitats independently of orientation. Retain
    // every family, with high, wet and littoral anchors tied to landforms.
    constexpr Point valley[]{{-426.,140.},{-315.,-132.},{-47.,181.},{-35.,-166.},{206.,149.},{490.,-172.},{299.,-252.}};
    std::array<unsigned,7> labels{0,1,2,3,4,5,6};
    for (int j=6;j>0;--j) std::swap(labels[j],labels[int(roll(j,2726)*(j+1))]);
    const auto anchor=[&](unsigned family,Point p,double radius){c.Districts[family]={p,metre(radius),family};};
    for (int i=0;i<7;++i)
        anchor(labels[i],place(valley[i].X+between(i,2727,-39.,39.),valley[i].Y+between(i,2728,-32.,32.)),
            between(i,2729,120.,183.));
    anchor(7,c.Main[4],85.);
    anchor(8,shore(angle,94.),88.);
    anchor(9,c.Peaks[(high+2)%5].Centre,160.);
    anchor(10,c.Peaks[(high+4)%5].Centre,144.);
    anchor(11,c.Peaks[high].Centre,129.);
    for (int i=0;i<4;++i)
    {
        const double bearing=angle+.76+1.54*i+between(i,2730,-.37,.37);
        anchor(12+i,shore(bearing,i==2 ? 126. : 44.),between(i,2731,95.,171.));
    }
    return c;
}
}
