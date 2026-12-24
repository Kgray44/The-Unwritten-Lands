#pragma once
#include "StudioTerrain.h"
#include "../Verdant/Arbor/Litter.h"
#include "../Verdant/Zephyr/GroundContact.h"
#include <vector>

namespace WildwoodStudio::GroundLife
{
// Extra tiny contact debris only; not a replacement for scanned ground art.
// Each exact existing Arbor profile is already authored with footprint/relief
// tolerance and twig fracture geometry. Separate seed stream from all forest IDs.
struct Litter {std::uint64_t Id{};unsigned Code{};double X{},Y{},Z{},NX{},NY{},NZ{1.},Yaw{},Scale{1.};bool operator==(const Litter&)const=default;};
inline constexpr unsigned TileCap=96;
template<class Sampler,class Clear>
std::vector<Litter> Plan(std::uint64_t seed,int tx,int ty,const Sampler& sample,const Clear& clear)
{
    std::vector<Litter> out;
    for(int y=0;y<16;++y)for(int x=0;x<16;++x)
    {
        const auto ix=std::int64_t(tx)*16+x,iy=std::int64_t(ty)*16+y;
        const auto random=[&](unsigned axis){return Hash(seed^UINT64_C(0xcaf41870ba532d99),ix,iy,axis+8121u);};
        const double px=double(ix)+.23+.54*random(0),py=double(iy)+.23+.54*random(1);
        const auto s=sample(px,py);
        if(!s.Valid||s.Wet||s.Channel||s.WaterDepthM>.001||s.NormalZ<.90||s.Slope>.44)continue;
        const double shelter=Sat(s.CanopyPotential), moisture=Sat(s.Moisture);
        // Drifted leaf/needle beds, with isolated twigs and bark rather
        // than a uniformly salted floor. Same actual existing five meshes.
        // The coherent signed-cell field does not depend on tile residency.
        const auto cx=std::int64_t(std::floor(px/5.)),cy=std::int64_t(std::floor(py/5.));
        const double u=px/5.-double(cx),v=py/5.-double(cy),blendX=u*u*(3.-2.*u),blendY=v*v*(3.-2.*v);
        const auto patch=[&](std::int64_t x,std::int64_t y){return Hash(seed^UINT64_C(0x214ea011abc11983),x,y,219u);};
        const double drift=std::lerp(std::lerp(patch(cx,cy),patch(cx+1,cy),blendX),std::lerp(patch(cx,cy+1),patch(cx+1,cy+1),blendX),blendY);
        const double bed=Sat((drift-.25)/.50);
        if(random(2)>Sat((.10+.44*shelter+.17*moisture)*(.32+.98*bed)))continue;
        const double kind=random(3);
        const double twig=.12+.13*(1.-bed),stick=twig+.06;
        const double needle=stick+.27+.14*(1.-moisture);
        const double leaf=needle+.25+.08*moisture;
        const unsigned code=kind<twig?407u:kind<stick?408u:kind<needle?405u:kind<leaf?404u:409u;
        const auto* form=Verdant::Arbor::Litter::Find(code);
        if(!form||s.Slope>form->MaxGrade)continue;
        const double scale=std::lerp(form->MinScale,form->MaxScale,random(4));
        const double radius=form->RadiusM*scale;
        // Confirm the entire footprint is near one physical plane; do not
        // bridge a fine rock, sharp seam, puddle or slope with a flat leaf.
        bool fits=true;
        for(int k=0;k<8;++k)
        {
            const double a=double(k)*.7853981633974483,dx=radius*std::cos(a),dy=radius*std::sin(a);
            const auto t=sample(px+dx,py+dy);
            const double plane=s.HeightM-(s.NormalX*dx+s.NormalY*dy)/s.NormalZ;
            if(!t.Valid||t.Wet||t.Channel||t.WaterDepthM>.001||std::abs(t.HeightM-plane)>form->ReliefM*scale+.002){fits=false;break;}
        }
        if(!fits||!clear(px,py,radius))continue;
        auto id=Mix64(seed^Mix64(std::uint64_t(ix))^Mix64(std::uint64_t(iy)+UINT64_C(0x316abac4591f1c08)));
        if(!id)id=1;
        out.push_back({id,code,px,py,s.HeightM,s.NormalX,s.NormalY,s.NormalZ,random(5)*6.283185307179586,scale});
    }
    // Stable thinning, independent of evaluation order or residency.
    std::sort(out.begin(),out.end(),[](const Litter& a,const Litter& b){return a.Id<b.Id;});
    if(out.size()>TileCap)out.resize(TileCap);
    return out;
}
// Surface litter dries by direct exposure; underlying habitat moisture is
// not the same quantity as water on a twig. Actual recent surface wetness and
// rain remain the dominant adhesion/brittleness drivers; deeper moist soil
// contributes a limited humidity coupling to exposed loose material.
// This is a bounded game model, not a universal calibrated wood assay.
inline double LitterDamp(double soil,double wet,double rain)
{
    if(!std::isfinite(soil)||!std::isfinite(wet)||!std::isfinite(rain))return 1.;
    return std::max({Sat(wet),Sat(rain),.15*Sat(soil)});
}
inline double Dust(double speed,double landing,double moisture,double wet,double rain,double depth,double exposure)
{
    for(const double v:{speed,landing,moisture,wet,rain,depth,exposure})if(!std::isfinite(v))return 0.;
    if(depth>0.||wet>=.16||rain>=.025||moisture>.62||(speed<65.&&landing<140.))return 0.;
    const double load=Sat((speed+.35*landing)/650.);
    return std::clamp((.12+.48*load)*(1.-wet/.16)*(1.-moisture/.63)*(.65+.35*Sat(exposure)),0.,.45);
}
}
