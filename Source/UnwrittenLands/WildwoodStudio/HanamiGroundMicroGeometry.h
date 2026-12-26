#pragma once
#include "HanamiPhysicalMeso.h"
namespace WildwoodStudio::HanamiGroundMicroGeometry {
// Real relative source heights from the same authenticated Ground037,
// forest_leaves_02, Moss001 physical source. No synthesized "leaf bumps",
// texture color inference, or invented metric provider scale.
inline bool Apply(AdaptiveMesh& Mesh,const PhysicalMeso::Sources& Data,std::uint64_t Seed,AdaptiveMesh::MicroStats& Stats){
    if(!Data.Valid()||!std::all_of(Data.Maps.begin(),Data.Maps.end(),[](const auto& f){return f.SourceMicro.size()==PhysicalMeso::Side*PhysicalMeso::Side;}))return false;
    const auto Desired=[&](const AdaptiveVertex& a,const AdaptiveVertex& b,const AdaptiveVertex& c,const AdaptiveVertex& q,double wa,double wb,double wc){
        AdaptiveHabitat H{q.Moisture,q.Canopy,q.Fern,q.Rock,q.Exposure};
        const double moist=Smooth(.16,.36,H.Moisture),soil=1.-Smooth(.28,.62,H.Rock);
        const double forest=Smooth(.20,.64,H.Canopy)*(1.-.55*H.Exposure);
        const double open=(1.-Smooth(.45,.78,H.Canopy))*(.55+.45*H.Exposure);
        const double protection=Smooth(2.8,5.,double(q.HeightM)-q.WaterM)*Smooth(12.,22.,q.DrainageM);
        auto weights=PhysicalMeso::Priors(H);
        // Height-role priors describe source morphology, not optical coverage.
        // Reserve two genuinely different ecological roles and transition
        // continuously (closed duff, open turf, pockets moss).
        weights[0]+= .30*open*moist*soil;
        weights[1]+= .45*forest*moist*soil;
        weights[2]+= .15*forest*Smooth(.40,.72,H.Moisture)*soil;
        const double sum=weights[0]+weights[1]+weights[2];
        if(sum>1.)for(auto& w:weights)w/=sum;
        double residual=0.;
        for(unsigned k=0;k<3;++k){
            const auto& f=Data.Maps[k];
            const double z=f.AtMicro(Mesh.X(q),Mesh.Y(q)),za=f.AtMicro(Mesh.X(a),Mesh.Y(a)),zb=f.AtMicro(Mesh.X(b),Mesh.Y(b)),zc=f.AtMicro(Mesh.X(c),Mesh.Y(c));
            if(std::min({z,za,zb,zc})<0.)return std::pair<double,double>{std::numeric_limits<double>::quiet_NaN(),0.};
            residual+=weights[k]*(z-(wa*za+wb*zb+wc*zc));
        }
        const double priority=std::clamp(protection*moist*soil*(.48*forest+.42*open+.10),0.,1.);
        return std::pair<double,double>{residual*protection,priority};
    };
    return Mesh.RefineDrySourceMicro(Seed,Desired,Stats);
}
}
