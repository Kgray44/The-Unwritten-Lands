#pragma once
#include "HanamiSpringDepositUndercoat.h"
namespace Verdant::Zephyr::HanamiGround::SpringCarpet::DepositUndercoat::CrownFall {
// Peak spring visual prior under actual flowering native crown, not a second
// loose petal stock. Real rooted group geometry remains unchanged above it.
inline constexpr double PatchM=3.2,DetailPatchM=1.45;
inline constexpr unsigned CrownCap=512;
struct CrownFootprint{
    std::uint64_t Id=0;double X=0.,Y=0.,RadiusX=0.,RadiusY=0.,Yaw=0.,RootX=0.,RootY=0.;
    bool ActualNative=false;
};
inline double Field(double x,double y,double metres,std::uint64_t salt){
    const double fx=x/metres,fy=y/metres;const int ix=int(std::floor(fx)),iy=int(std::floor(fy));
    const auto corner=[&](int a,int b){return U(WildwoodStudio::Mix64((std::uint64_t(std::uint32_t(a))<<32)|std::uint32_t(b))^salt);};
    const double ax=WildwoodStudio::Smooth(0.,1.,fx-ix),ay=WildwoodStudio::Smooth(0.,1.,fy-iy);
    const double row0=corner(ix,iy)*(1.-ax)+corner(ix+1,iy)*ax,row1=corner(ix,iy+1)*(1.-ax)+corner(ix+1,iy+1)*ax;
    return row0*(1.-ay)+row1*ay;
}
inline double CrownOpportunity(double x,double y,const std::vector<CrownFootprint>& crowns){
    double value=0.;
    for(const auto& c:crowns){
        if(std::abs(x-c.X)>std::max(c.RadiusX,c.RadiusY)||std::abs(y-c.Y)>std::max(c.RadiusX,c.RadiusY))continue;
        const double co=std::cos(c.Yaw),si=std::sin(c.Yaw),dx=x-c.X,dy=y-c.Y;
        const double q=std::hypot((co*dx+si*dy)/c.RadiusX,(-si*dx+co*dy)/c.RadiusY);
        // Broad canopy core, irregular open margin: never extend beyond
        // actual native source canopy footprint or root guard.
        if(q>=1.||std::hypot(x-c.RootX,y-c.RootY)<.22)continue;
        const double opacity=1.-WildwoodStudio::Smooth(.66,1.,q);
        value=std::max(value,opacity);
    }
    return value;
}
template<class Sample,class Clear> std::optional<Mask> Build(int tx,int ty,const std::vector<GroupToken>& nativeAccepted,
    std::vector<CrownFootprint> crowns,const Sample& sample,const Clear& clear,const Bloom::CoverField& cover,bool PhysicalMantle=false){
    auto out=DepositUndercoat::Build(tx,ty,nativeAccepted,sample,clear,cover,PhysicalMantle);if(!out||crowns.size()>CrownCap)return {};
    std::sort(crowns.begin(),crowns.end(),[](const auto& a,const auto& b){return a.Id<b.Id;});
    std::uint64_t prior=0;
    for(const auto& c:crowns){
        if(!c.ActualNative||!c.Id||c.Id==prior||!std::isfinite(c.X+c.Y+c.RadiusX+c.RadiusY+c.Yaw+c.RootX+c.RootY)||
           c.RadiusX<.2||c.RadiusY<.2||c.RadiusX>12.||c.RadiusY>12.)return {};
        prior=c.Id;
    }
    const double x0=tx*SignedTileM,y0=ty*SignedTileM;
    std::erase_if(crowns,[&](const auto& c){const double r=std::max(c.RadiusX,c.RadiusY);return c.X+r<x0||c.X-r>x0+SignedTileM||c.Y+r<y0||c.Y-r>y0+SignedTileM;});
    out->CrownSources=unsigned(crowns.size());
    // Cache shared physical corners once per tile, on this one pure worker.
    std::vector<std::uint8_t> corners((TilePixels+1)*(TilePixels+1),0);
    const auto Physical=[&](double x,double y){const auto h=sample(x,y);return Bloom::Dry(h)&&h.Biome.Active&&std::clamp(h.Biome.HanamiFloor,0.,1.)>=.25&&clear(x,y)&&!cover.Hidden(x,y);};
    const auto Corner=[&](int x,int y){auto& v=corners[y*(TilePixels+1)+x];if(!v)v=Physical(x0+x*PixelM,y0+y*PixelM)?2:1;return v==2;};
    for(int y=0;y<TilePixels;++y)for(int x=0;x<TilePixels;++x){
        const double px=x0+(x+.5)*PixelM,py=y0+(y+.5)*PixelM;
        const double crown=CrownOpportunity(px,py,crowns);if(crown<=.05)continue;
        const auto h=sample(px,py);
        if(!Bloom::Dry(h)||!h.Biome.Active||h.Moisture<.14||h.Exposure>.84||std::clamp(h.Biome.HanamiFloor,0.,1.)<.25||!clear(px,py)||cover.Hidden(px,py)||
           !Corner(x,y)||!Corner(x+1,y)||!Corner(x,y+1)||!Corner(x+1,y+1))continue;
        ++out->CrownEligible;
        // Multi-metre continuous signed-world field shapes drifts; no camera
        // or random per-pixel scatter. Actual canopy envelope, physical
        // slope, shelter and substrate retain organic bare gaps.
        const double broad=Field(px,py,PatchM,0x434852525946414cull);
        const double detail=Field(px,py,DetailPatchM,0x4445504f53495431ull);
        const double shelter=cover.Lee(px,py);
        const double moisture=WildwoodStudio::Smooth(.14,.37,h.Moisture)*(1.-.25*WildwoodStudio::Smooth(.72,.93,h.Moisture));
        const double slope=1.-.65*WildwoodStudio::Smooth(.12,.45,h.Slope);
        const double rank=.74*broad+.26*detail+.08*shelter;
        const double patch=WildwoodStudio::Smooth(.48,.60,rank);
        // A real accepted cluster kernel owns strong undercoat. Broad canopy
        // only contributes a faint seasonal trace, even when no group seated.
        // Same authentic atlas and physical crown/soil, not a coverage claim.
        const double w=(PhysicalMantle?SparseCrownTrace:MaximumTransfer)*crown*patch*(.78+.22*moisture)*slope;
        const auto q=std::uint8_t(std::floor(w*255.+.5));if(!q)continue;
        ++out->CrownPositive;out->CrownStrong+=q>=128;out->CrownWeightedAreaM2+=double(q)/255.*PixelM*PixelM;
        const unsigned i=unsigned(y*TilePixels+x);out->Pixels[i]=std::max(out->Pixels[i],q);
    }
    out->Positive=out->Strong=0;out->WeightedAreaM2=0.;
    for(auto q:out->Pixels){out->Positive+=q>0;out->Strong+=q>=128;out->WeightedAreaM2+=double(q)/255.*PixelM*PixelM;}
    return out;
}
}
