#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <initializer_list>
namespace WildwoodStudio::Ecology
{
inline double UnitInterval(double x){return std::clamp(x,0.,1.);}
inline double Curve(double x){x=UnitInterval(x);return x*x*(3.-2.*x);}
struct CanopyContext
{
    double NearestM=std::numeric_limits<double>::infinity(),Closure=0.,Broadleaf=0.;
    // Approximate projected crown influence from actual same planned trunks;
    // not a claim of measured sunlight or optical coverage.
    void Add(double distance,double nativeWidth,bool broadleaf)
    {
        NearestM=std::min(NearestM,distance);
        const double spread=std::max(.5,nativeWidth*.50);
        const double shade=std::exp(-.5*distance*distance/(spread*spread));
        Broadleaf+=broadleaf?shade:0.;Closure+=shade;
    }
    double Light()const{return std::exp(-.95*Closure);}
    double BroadleafShare()const{return Closure>1.e-7?Broadleaf/Closure:.5;}
};
template<class H> double SuccessionWeight(const H& h,const CanopyContext& c)
{
    // Moderate true crown gaps and well-drained soil permit a younger cohort.
    // Dense mature canopy, dry rock, exposed shore and the trunk collar do not.
    const double light=c.Light();
    const double gap=Curve((c.NearestM-1.8)/2.)*Curve((11.-c.NearestM)/5.);
    return UnitInterval(gap*(.25+.75*light)*(.28+.72*h.Moisture)*(1.-.65*h.RockPotential)*(.70+.30*h.Exposure));
}
template<class H> double DeadfallWeight(const H& h,const CanopyContext& c)
{
    const double shelter=1.-c.Light();
    return UnitInterval((.16+.84*shelter)*(.35+.65*h.Moisture)*(.72+.28*h.Slope)*(1.-.72*h.RockPotential));
}
template<class H> double TrunkBedWeight(const H& h,bool broadleaf)
{
    return UnitInterval((.25+.65*h.Moisture+.15*h.FernPotential)*(1.-.43*h.Exposure)*(broadleaf?1.:.88));
}
template<class H> double RiverShelfWeight(const H& h)
{
    const double shore=Curve((h.DrainageDistanceM-1.6)/1.5)*Curve((9.-h.DrainageDistanceM)/4.);
    return UnitInterval(shore*(.22+.70*h.Moisture)*(1.-.40*h.Exposure)*(1.-.5*h.RockPotential));
}
// Planar fit of a real long piece of deadwood/ledge. Its visible boundary
// must stay on dry physical land, not float above a concavity or cross water.
// The center normal describes the same triangle tangent as native placement.
template<class Sampler,class H> bool FitsAxis(const Sampler& sample,const H& center,double x,double y,double yaw,double halfLength,double halfWidth,double tolerance)
{
    if(!(halfLength>0.&&halfWidth>0.&&tolerance>0.&&center.NormalZ>.8))return false;
    const double co=std::cos(yaw),si=std::sin(yaw);
    for(double along:{-1.,-.5,0.,.5,1.})for(double across:{-1.,0.,1.}){
        const double dx=along*halfLength*co-across*halfWidth*si,dy=along*halfLength*si+across*halfWidth*co;
        const H h=sample(x+dx,y+dy);
        if(!h.Valid||h.Wet||h.Channel||h.WaterDepthM>.001||h.DrainageDistanceM<1.6||h.NormalZ<.78)return false;
        const double expected=center.HeightM-(center.NormalX*dx+center.NormalY*dy)/center.NormalZ;
        if(std::abs(h.HeightM-expected)>tolerance)return false;
    }
    return true;
}

// Exact native MakeFromZX tangent basis and 15 support samples. A rock's
// bounding-box heel sits below the local physical terrain across its footprint,
// not simply at the central point. This is a conservative support envelope, not
// a claim that every actual mesh vertex or authored collision is covered.
struct RockSeat {bool Valid=false;double EmbedM=0.,ExposedM=0.,HalfLengthM=0.,HalfWidthM=0.,Axis=0.;};
template<class Sampler,class H,class Dimensions>
RockSeat FitEmbeddedRock(const Sampler& sample,const H& c,double x,double y,double yaw,const Dimensions& d,double scale,double minBurial=.22,double maxBurial=.70,double gap=1.7,double minCenterNormal=.78,double minSupportNormal=.76)
{
    RockSeat result;
    if(!d.Valid()||!std::isfinite(scale+yaw+minBurial+maxBurial+gap+minCenterNormal+minSupportNormal)||scale<=0.||minBurial<0.||maxBurial<=minBurial||minCenterNormal<.70||minSupportNormal<.68||
       c.NormalZ<minCenterNormal||!c.Valid||c.Wet||c.Channel||c.WaterDepthM>.001||c.DrainageDistanceM<gap)return result;
    const double co=std::cos(yaw),si=std::sin(yaw),dot=co*c.NormalX+si*c.NormalY;
    const double ax=co-dot*c.NormalX,ay=si-dot*c.NormalY,az=-dot*c.NormalZ;
    const double n=std::sqrt(ax*ax+ay*ay+az*az);if(n<1.e-8)return result;
    const double ux=ax/n,uy=ay/n,uz=az/n;
    const double vx=c.NormalY*uz-c.NormalZ*uy,vy=c.NormalZ*ux-c.NormalX*uz,vz=c.NormalX*uy-c.NormalY*ux;
    const double rx=.5*d.WidthM*scale,ry=.5*d.DepthM*scale,vertical=d.HeightM*scale*c.NormalZ;
    if(!(vertical>.025))return result;
    double drop=0.;
    for(double a:{-1.,-.5,0.,.5,1.})for(double b:{-1.,0.,1.})
    {
        const double dx=a*rx*ux+b*ry*vx,dy=a*rx*uy+b*ry*vy,dz=a*rx*uz+b*ry*vz;
        const H h=sample(x+dx,y+dy);
        if(!h.Valid||!std::isfinite(h.HeightM+h.NormalZ+h.WaterDepthM+h.DrainageDistanceM)||h.Wet||h.Channel||h.WaterDepthM<0.||h.WaterDepthM>.001||h.DrainageDistanceM<gap||h.NormalZ<minSupportNormal)return result;
        // Highest actual ground is allowed to bury a corner naturally. Only
        // lower ground creates a suspended edge; reject excessive uplift.
        drop=std::max(drop,c.HeightM+dz-h.HeightM);
    }
    const double embed=std::max(vertical*minBurial,drop+.018);
    if(embed>vertical*maxBurial)return result;
    result.Valid=true;result.EmbedM=embed;result.ExposedM=vertical-embed+drop;
    // Native sloped rock OBB projects as a skew quadrilateral; reserve a
    // conservative horizontal oriented rectangle around the actual base and
    // top excursion, not merely the unprojected source XY dimensions.
    result.Axis=ry>rx?std::atan2(vy,vx):std::atan2(uy,ux);
    const double ac=std::cos(result.Axis),as=std::sin(result.Axis),height=d.HeightM*scale;
    result.HalfLengthM=rx*std::abs(ux*ac+uy*as)+ry*std::abs(vx*ac+vy*as)+height*std::abs(c.NormalX*ac+c.NormalY*as);
    result.HalfWidthM=rx*std::abs(-ux*as+uy*ac)+ry*std::abs(-vx*as+vy*ac)+height*std::abs(-c.NormalX*as+c.NormalY*ac);
    return result;
}
}
