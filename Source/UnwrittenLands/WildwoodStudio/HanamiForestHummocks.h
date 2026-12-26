#pragma once
#include "StudioAdaptiveMesh.h"
#include "StudioTerrain.h"
#include <array>
#include <vector>

namespace WildwoodStudio::ForestHummocks {
// Authored soil morphology, not a calibrated displacement scan or actual
// exposed-root mesh. Existing photogrammetric materials remain responsible
// for their measured much smaller visual surface texture. No focus LOD pop.
inline constexpr double GridM=4.,MaxRise=.42,MaxCut=.24,MaxAddedFaceGrade=.34,MaxTraversableGrade=.55;
// Alternative more continuous dry forest soil mantle, not a new displacement layer.
// The original meadow shoulder source, shared collision and wet exclusion stay exact.
inline constexpr double MantleGridM=2.6,MantleMaxRise=.32,MantleMaxCut=.18;
struct Feature {double X=0.,Y=0.,HX=0.,HY=0.,DX=1.,DY=0.,Along=1.,Across=1.,Rise=0.,Cut=0.,Halo=0.;bool Valid=false,Meadow=false,Mantle=false;};
struct MeadowCensus {
    std::size_t Candidates=0,DryCenters=0,Classified=0,ForestOccupied=0,Open=0,RootableRock=0,Gentle=0,PhysicallyEligible=0;
    std::size_t PriorHabitat=0,PriorDraw=0,NewHabitat=0,NewDraw=0,HaloRejected=0,Admitted=0;
};
struct Stats {
    std::size_t Features=0,MeadowFeatures=0,MantleFeatures=0,Raised=0,Lowered=0,AboveTenCm=0,BelowFiveCm=0,ProtectedFaces=0;
    double MaxRiseM=0.,MaxCutM=0.,RmsM=0.,MaxAddedGrade=0.,MaxChangedFaceGrade=0.,SignedVolumeM3=0.;
    std::array<std::size_t,3> ChangedByLargestEdge{};
    MeadowCensus MeadowGlobal,MeadowNamed;
};
inline double Random(std::uint64_t seed,int x,int y,unsigned salt){
    const auto id=(std::uint64_t(std::uint32_t(x))<<32)|std::uint32_t(y);
    return double(Mix64(seed^Mix64(id+std::uint64_t(salt)*UINT64_C(0x9e3779b97f4a7c15)))>>11)*(1./9007199254740992.);
}
inline bool Dry(const AdaptiveQuery& q){
    return q.Valid&&!q.Wet&&!q.Channel&&q.HeightM-q.WaterM>=2.8&&q.DrainageM>=12.&&q.NZ>0.&&std::hypot(q.NX,q.NY)/q.NZ<=.38;
}
inline double Kernel(double x,double y,double rx,double ry){
    const double r=x*x/(rx*rx)+y*y/(ry*ry);if(r>=1.)return 0.;const double w=1.-r;return w*w;
}
inline Feature MakeFeature(const AdaptiveMesh& mesh,const TerrainField& field,std::uint64_t seed,int gx,int gy,bool MeadowRelief=false,MeadowCensus* Global=nullptr,MeadowCensus* Named=nullptr,bool DenseMantle=false){
    if(DenseMantle&&MeadowRelief)return {};
    const double grid=DenseMantle?MantleGridM:GridM;
    const double x=(double(gx)+.20+.60*Random(seed,gx,gy,1))*grid,y=(double(gy)+.20+.60*Random(seed,gx,gy,2))*grid;
    const bool NearNamed=MeadowRelief&&std::hypot(x-field.GetRosewaterLayout().Meadow.X,y-field.GetRosewaterLayout().Meadow.Y)<=8.;
    const auto Count=[&](std::size_t MeadowCensus::* Member){if(Global)++(Global->*Member);if(Named&&NearNamed)++(Named->*Member);};
    if(MeadowRelief)Count(&MeadowCensus::Candidates);
    const auto q=mesh.Query(x,y);if(!Dry(q))return {};
    if(MeadowRelief)Count(&MeadowCensus::DryCenters);
    TerrainSample h;h.Valid=true;h.HeightM=q.HeightM;h.WaterSurfaceM=q.WaterM;h.WaterDepthM=q.DepthM;h.Wet=q.Wet;h.Channel=q.Channel;
    h.NormalX=q.NX;h.NormalY=q.NY;h.NormalZ=q.NZ;h.DrainageDistanceM=q.DrainageM;h.Slope=std::hypot(q.NX,q.NY)/q.NZ;
    if(!field.ClassifySurface(h,x,y))return {};
    if(MeadowRelief)Count(&MeadowCensus::Classified);
    // Soil accumulation belongs on sheltered/rootable forest benches, not
    // every open meadow, bare rock, shore or steep slope.
    const double forest=Smooth(.26,.72,h.CanopyPotential),shelter=1.-Smooth(.50,.87,h.Exposure);
    const double soil=(1.-Smooth(.32,.76,h.RockPotential))*Smooth(.15,.52,h.Moisture);
    const double habitat=forest*shelter*soil*(1.-Smooth(.14,.38,h.Slope));
    const bool ForestEligible=DenseMantle?(habitat>=.070&&forest>=.24&&Random(seed,gx,gy,3)<=.68+.30*habitat):(habitat>=.085&&Random(seed,gx,gy,3)<=.24+.74*habitat);
    // Separate open-soil accumulation: small irregular swales, never a second
    // geometry layer, grass rule, crop row, or camera-local displacement.
    double meadowHabitat=0.;bool MeadowEligible=false;
    if(MeadowRelief){
        if(ForestEligible)Count(&MeadowCensus::ForestOccupied);
        else{
            // Current wetness/exposure do not establish the long-term mineral
            // soil morphology. Keep physical admission strictly dry, gently
            // sloped, open and rootable; use moisture and patchiness to
            // modulate the authored swales rather than zero whole dry soils.
            const double open=1.-Smooth(.18,.38,h.CanopyPotential);
            const double rock=1.-Smooth(.22,.58,h.RockPotential);
            const double gentle=1.-Smooth(.09,.26,h.Slope);
            const double moisture=Smooth(.12,.32,h.Moisture)*(1.-Smooth(.68,.92,h.Moisture));
            const double patch=Smooth(-.50,.65,Noise(seed,x+.37,y-.89,12.7,89109));
            const double prior=open*Smooth(.38,.76,h.Exposure)*rock*moisture*gentle*patch;
            const double draw=Random(seed,gx,gy,71);
            if(open>0.)Count(&MeadowCensus::Open);if(rock>0.)Count(&MeadowCensus::RootableRock);if(gentle>0.)Count(&MeadowCensus::Gentle);
            if(open>0.&&rock>0.&&gentle>0.)Count(&MeadowCensus::PhysicallyEligible);
            if(prior>.055){Count(&MeadowCensus::PriorHabitat);if(draw<.22+.62*prior)Count(&MeadowCensus::PriorDraw);}
            meadowHabitat=open*rock*gentle*(.55+.45*moisture)*(.65+.35*Smooth(.20,.76,h.Exposure))*(.42+.58*patch);
            if(meadowHabitat>.055){Count(&MeadowCensus::NewHabitat);MeadowEligible=draw<.22+.62*meadowHabitat;if(MeadowEligible)Count(&MeadowCensus::NewDraw);}
        }
    }
    if(!ForestEligible&&!MeadowEligible)return {};
    // Measured downhill direction where actual face slope is informative;
    // use deterministic oblique orientation on nearly level benches.
    const double angle=6.283185307179586*Random(seed,gx,gy,4);
    const double mag=std::hypot(q.NX,q.NY),dx=mag>.04?q.NX/mag:std::cos(angle),dy=mag>.04?q.NY/mag:std::sin(angle);
    Feature f;f.X=x;f.Y=y;f.DX=dx;f.DY=dy;
    f.Along=1.45+.60*Random(seed,gx,gy,5);f.Across=.95+.60*Random(seed,gx,gy,6);
    const double offset=.85+.40*Random(seed,gx,gy,7);
    f.HX=x+dx*offset;f.HY=y+dy*offset;
    // Paired mound and scalloped downslope depression; no simulated erosion
    // history or soil conservation is claimed. Signed displacement is measured.
    f.Rise=(.23+.18*Random(seed,gx,gy,8))*(.75+.25*habitat);
    f.Cut=(.13+.09*Random(seed,gx,gy,9))*(.80+.20*habitat);
    if(MeadowEligible){
        // Oblique short shoulders and shallow adjacent swales, irregular in
        // angle and dimensions even on level ground. No tillage-like axis.
        f.Meadow=true;const double rotation=(Random(seed,gx,gy,72)-.5)*1.6;
        f.DX=dx*std::cos(rotation)-dy*std::sin(rotation);f.DY=dx*std::sin(rotation)+dy*std::cos(rotation);
        f.Along=1.35+.53*Random(seed,gx,gy,73);f.Across=.85+.42*Random(seed,gx,gy,74);
        const double bend=.55+.55*Random(seed,gx,gy,75);f.HX=x+f.DX*bend;f.HY=y+f.DY*bend;
        f.Rise=(.07+.07*Random(seed,gx,gy,76))*(.78+.22*meadowHabitat);f.Cut=(.025+.055*Random(seed,gx,gy,77))*(.80+.20*meadowHabitat);
        f.Halo=std::max(f.Along,bend+f.Along*.75);
    }else if(DenseMantle){
        // More continuous protected forest soil bodies, with irregular oblique
        // saddles and depressions. These are geomorphic soil-height priors,
        // NOT measured exposed roots or a new hydrological flow simulation.
        f.Mantle=true;const double bend=(Random(seed,gx,gy,84)-.5)*1.25;
        f.DX=dx*std::cos(bend)-dy*std::sin(bend);f.DY=dx*std::sin(bend)+dy*std::cos(bend);
        f.Along=1.80+.60*Random(seed,gx,gy,85);f.Across=1.40+.46*Random(seed,gx,gy,86);
        const double offsetM=.85+.45*Random(seed,gx,gy,87);f.HX=x+f.DX*offsetM;f.HY=y+f.DY*offsetM;
        f.Rise=(.21+.09*Random(seed,gx,gy,88))*(.86+.14*habitat);f.Cut=(.10+.06*Random(seed,gx,gy,89))*(.85+.15*habitat);
        f.Halo=std::max(f.Along,offsetM+f.Along*.75);
    }else f.Halo=std::max(f.Along,offset+f.Along*.75);
    for(unsigned k=0;k<8;++k){const double a=k*.7853981633974483;
        if(!Dry(mesh.Query(x+f.Halo*std::cos(a),y+f.Halo*std::sin(a)))){if(f.Meadow)Count(&MeadowCensus::HaloRejected);return {};}
    }
    f.Valid=true;if(f.Meadow)Count(&MeadowCensus::Admitted);return f;
}
inline double SampleFeature(const Feature& f,double x,double y,double footprint){
    if(!f.Valid)return 0.;
    const double u=(x-f.X)*f.DX+(y-f.Y)*f.DY,v=-(x-f.X)*f.DY+(y-f.Y)*f.DX;
    const double hu=(x-f.HX)*f.DX+(y-f.HY)*f.DY,hv=-(x-f.HX)*f.DY+(y-f.HY)*f.DX;
    // Broad mound and hollow remain present on coarse faces. Only incident
    // finer faces contain smaller asymmetric soil lips; fixed mesh topology
    // controls detail, never the player's position.
    const double broad=f.Rise*Kernel(u,v,f.Along,f.Across)-f.Cut*Kernel(hu,hv,.75*f.Along,.78*f.Across);
    const double fine=(1.-Smooth(.30,.75,footprint))*(f.Meadow?.022:f.Mantle?.085:.065)*Kernel(u+.55,v-.44,f.Mantle?.85:.70,f.Mantle?.60:.46);
    return broad+fine;
}
struct Grade {double X=0.,Y=0.;double Magnitude()const{return std::hypot(X,Y);}};
inline Grade FaceGrade(const AdaptiveMesh& mesh,const AdaptiveVertex& a,const AdaptiveVertex& b,const AdaptiveVertex& c,double za,double zb,double zc){
    const double bx=mesh.X(b)-mesh.X(a),by=mesh.Y(b)-mesh.Y(a),cx=mesh.X(c)-mesh.X(a),cy=mesh.Y(c)-mesh.Y(a),det=bx*cy-by*cx;
    return {( (zb-za)*cy-(zc-za)*by)/det,(bx*(zc-za)-cx*(zb-za))/det};
}
inline bool Apply(AdaptiveMesh& mesh,const TerrainField& field,std::uint64_t seed,Stats& out,bool MeadowRelief=false,bool DenseForestMantle=false){
    const auto& v=mesh.Vertices();const auto& ids=mesh.Indices();
    if(v.empty()||ids.empty()||ids.size()%3||field.GetRecipe().Version!=RosewaterTerrainVersion)return false;
    const int lo=int(std::floor(-mesh.HalfExtent()/GridM))-1,hi=int(std::ceil(mesh.HalfExtent()/GridM))+1,width=hi-lo+1;
    std::vector<Feature> features(std::size_t(width)*std::size_t(width));Stats stats;
    for(int y=lo;y<=hi;++y)for(int x=lo;x<=hi;++x){auto& f=features[std::size_t(y-lo)*std::size_t(width)+std::size_t(x-lo)];f=MakeFeature(mesh,field,seed,x,y,MeadowRelief,MeadowRelief?&stats.MeadowGlobal:nullptr,MeadowRelief?&stats.MeadowNamed:nullptr);if(DenseForestMantle&&!f.Meadow)f.Valid=false;stats.Features+=f.Valid;stats.MeadowFeatures+=f.Valid&&f.Meadow;}
    const int mantleLo=int(std::floor(-mesh.HalfExtent()/MantleGridM))-2,mantleHi=int(std::ceil(mesh.HalfExtent()/MantleGridM))+2,mantleWidth=mantleHi-mantleLo+1;
    std::vector<Feature> mantles;
    if(DenseForestMantle){mantles.resize(std::size_t(mantleWidth)*std::size_t(mantleWidth));for(int y=mantleLo;y<=mantleHi;++y)for(int x=mantleLo;x<=mantleHi;++x){auto& f=mantles[std::size_t(y-mantleLo)*std::size_t(mantleWidth)+std::size_t(x-mantleLo)];f=MakeFeature(mesh,field,seed^UINT64_C(0x534f494c4d414e54),x,y,false,nullptr,nullptr,true);stats.MantleFeatures+=f.Valid;stats.Features+=f.Valid;}}
    if(DenseForestMantle&&!stats.MantleFeatures)return false;
    if(!stats.Features||(MeadowRelief&&(!stats.MeadowFeatures||stats.MeadowGlobal.Admitted!=stats.MeadowFeatures||stats.MeadowGlobal.NewDraw!=stats.MeadowGlobal.Admitted+stats.MeadowGlobal.HaloRejected)))return false;
    std::vector<double> footprint(v.size(),.25),target(v.size());std::vector<unsigned char> locked(v.size());
    for(std::size_t k=0;k<ids.size();k+=3){
        bool protect=false;double span=0.;
        for(unsigned j=0;j<3;++j){const auto a=ids[k+j],b=ids[k+(j+1)%3];const auto& q=v[a];protect|=q.Channel||double(q.HeightM)-q.WaterM<2.5||q.DrainageM<10.f;
            span=std::max(span,std::max(std::abs(mesh.X(v[a])-mesh.X(v[b])),std::abs(mesh.Y(v[a])-mesh.Y(v[b]))));}
        const auto&a=v[ids[k]],&b=v[ids[k+1]],&c=v[ids[k+2]];
        const double grade=FaceGrade(mesh,a,b,c,a.HeightM,b.HeightM,c.HeightM).Magnitude();
        protect|=grade>.38;stats.ProtectedFaces+=protect;
        for(unsigned j=0;j<3;++j){const auto aidx=ids[k+j];footprint[aidx]=std::max(footprint[aidx],span);if(protect)locked[aidx]=1;}
    }
    for(std::size_t k=0;k<v.size();++k){if(locked[k])continue;const auto& q=v[k];const double x=mesh.X(q),y=mesh.Y(q);
        const int gx=int(std::floor(x/GridM)),gy=int(std::floor(y/GridM));double z=0.;
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){const int ax=gx+dx,ay=gy+dy;if(ax<lo||ay<lo||ax>hi||ay>hi)continue;
            z+=SampleFeature(features[std::size_t(ay-lo)*std::size_t(width)+std::size_t(ax-lo)],x,y,footprint[k]);}
        if(DenseForestMantle){const int mx=int(std::floor(x/MantleGridM)),my=int(std::floor(y/MantleGridM));double mantle=0.;
            // Feature support can cross two signed cells; evaluate every potential contributor, no tile seam.
            for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){const int ax=mx+dx,ay=my+dy;if(ax<mantleLo||ax>mantleHi||ay<mantleLo||ay>mantleHi)continue;mantle+=SampleFeature(mantles[std::size_t(ay-mantleLo)*std::size_t(mantleWidth)+std::size_t(ax-mantleLo)],x,y,footprint[k]);}
            z+=std::clamp(mantle,-MantleMaxCut,MantleMaxRise);}
        const double waterFade=Smooth(2.5,4.,double(q.HeightM)-q.WaterM)*Smooth(10.,16.,q.DrainageM);
        target[k]=std::clamp(z*waterFade,DenseForestMantle?-MantleMaxCut:-MaxCut,DenseForestMantle?MantleMaxRise:MaxRise);
    }
    // Actual triangle gradient, not just vertex or averaged normal. Reduce
    // toward zero (never increase relief) and never move locked vertices.
    // Every originally gentle modified face remains below 0.55 grade.
    for(unsigned sweep=0;sweep<24;++sweep){bool changed=false;
        for(std::size_t k=0;k<ids.size();k+=3){const auto a=ids[k],b=ids[k+1],c=ids[k+2];
            if(target[a]==0.&&target[b]==0.&&target[c]==0.)continue;
            const auto base=FaceGrade(mesh,v[a],v[b],v[c],v[a].HeightM,v[b].HeightM,v[c].HeightM);
            const auto delta=FaceGrade(mesh,v[a],v[b],v[c],target[a],target[b],target[c]);
            if(delta.Magnitude()<=MaxAddedFaceGrade-.0001&&std::hypot(base.X+delta.X,base.Y+delta.Y)<=MaxTraversableGrade-.0001)continue;
            for(auto j:{a,b,c})if(!locked[j])target[j]*=.5;
            changed=true;
        }
        if(!changed)break;
    }
    // Exact float-quantized height and shared collision face proof.
    for(std::size_t k=0;k<v.size();++k){const double value=double(float(double(v[k].HeightM)+target[k]))-v[k].HeightM;
        if(!std::isfinite(value)||value>(DenseForestMantle?MantleMaxRise:MaxRise)+.00002||value< -(DenseForestMantle?MantleMaxCut:MaxCut)-.00002||(locked[k]&&value!=0.))return false;
        target[k]=value;stats.Raised+=value>.0001;stats.Lowered+=value<-.0001;stats.AboveTenCm+=value>=.10;stats.BelowFiveCm+=value<=-.05;
        stats.MaxRiseM=std::max(stats.MaxRiseM,value);stats.MaxCutM=std::max(stats.MaxCutM,-value);stats.RmsM+=value*value;
        if(std::abs(value)>.0001)++stats.ChangedByLargestEdge[footprint[k]>.5?2u:(footprint[k]>.25?1u:0u)];
    }
    for(std::size_t k=0;k<ids.size();k+=3){const auto a=ids[k],b=ids[k+1],c=ids[k+2];if(target[a]==0.&&target[b]==0.&&target[c]==0.)continue;
        const auto base=FaceGrade(mesh,v[a],v[b],v[c],v[a].HeightM,v[b].HeightM,v[c].HeightM);
        const auto delta=FaceGrade(mesh,v[a],v[b],v[c],target[a],target[b],target[c]);
        stats.MaxAddedGrade=std::max(stats.MaxAddedGrade,delta.Magnitude());stats.MaxChangedFaceGrade=std::max(stats.MaxChangedFaceGrade,std::hypot(base.X+delta.X,base.Y+delta.Y));
        const double area=.5*std::abs((mesh.X(v[b])-mesh.X(v[a]))*(mesh.Y(v[c])-mesh.Y(v[a]))-(mesh.Y(v[b])-mesh.Y(v[a]))*(mesh.X(v[c])-mesh.X(v[a])));
        stats.SignedVolumeM3+=area*(target[a]+target[b]+target[c])/3.;
    }
    if(stats.MaxAddedGrade>MaxAddedFaceGrade+.0002||stats.MaxChangedFaceGrade>MaxTraversableGrade+.0002||!stats.AboveTenCm||!stats.BelowFiveCm)return false;
    stats.RmsM=std::sqrt(stats.RmsM/double(v.size()));
    if(!mesh.ApplyDryRockRelief([&](const AdaptiveVertex& q){return target[std::size_t(&q-v.data())];},true))return false;
    out=stats;return true;
}
}
