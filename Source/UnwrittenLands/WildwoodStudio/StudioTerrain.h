#pragma once
#include "StudioRockShelfRelief.h"
#include "StudioRosewaterLayout.h"
// Independent new forest terrain/habitat model. All positions, elevation and
// distances in SI metres. No UE, asset, old Wildwood recipe or global RNG dependency.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <functional>
#include <queue>
#include <utility>
#include <vector>

namespace WildwoodStudio {
inline constexpr std::uint32_t TerrainVersion=1;
inline constexpr std::uint32_t RockShelfTerrainVersion=2;
inline constexpr std::uint32_t RosewaterTerrainVersion=3;
inline constexpr std::uint32_t RosewaterWideMeadowTerrainVersion=4;
inline constexpr bool IsRosewaterTerrain(std::uint32_t Version){return Version==RosewaterTerrainVersion||Version==RosewaterWideMeadowTerrainVersion;}

inline constexpr std::size_t NoReceiver=std::numeric_limits<std::size_t>::max();
inline double Sat(double x){return std::clamp(x,0.,1.);}
inline double Smooth(double a,double b,double x){const double t=Sat((x-a)/(b-a));return t*t*(3.-2.*t);}
inline double Lerp(double a,double b,double t){return a+(b-a)*t;}
inline std::uint64_t Mix64(std::uint64_t x){x^=x>>30;x*=UINT64_C(0xbf58476d1ce4e5b9);x^=x>>27;x*=UINT64_C(0x94d049bb133111eb);return x^(x>>31);}
inline double Hash(std::uint64_t seed,std::int64_t x,std::int64_t y,std::uint64_t stream){
    const auto h=Mix64(seed^Mix64(static_cast<std::uint64_t>(x)+UINT64_C(0x9e3779b97f4a7c15))^Mix64(static_cast<std::uint64_t>(y)+stream));
    return double(h>>11)*(1./9007199254740992.);
}
inline double Noise(std::uint64_t seed,double x,double y,double scale,std::uint64_t stream){
    x/=scale;y/=scale;const auto i=static_cast<std::int64_t>(std::floor(x)),j=static_cast<std::int64_t>(std::floor(y));
    const double tx=Smooth(0.,1.,x-double(i)),ty=Smooth(0.,1.,y-double(j));
    return 2.*Lerp(Lerp(Hash(seed,i,j,stream),Hash(seed,i+1,j,stream),tx),Lerp(Hash(seed,i,j+1,stream),Hash(seed,i+1,j+1,stream),tx),ty)-1.;
}
struct TerrainRecipe {
    std::uint64_t Seed=UINT64_C(0x57494c44574f4f44);
    double HalfExtentM=512.,CellM=4.,SeaLevelM=0.,ReliefM=84.;
    double ChannelThresholdM2=2400.,MicroReliefM=.42,FineReliefM=0.;
    std::uint32_t Version=TerrainVersion;
    bool Valid()const{
        if((Version!=TerrainVersion&&Version!=RockShelfTerrainVersion&&!IsRosewaterTerrain(Version))||!std::isfinite(HalfExtentM)||!std::isfinite(CellM)||!std::isfinite(SeaLevelM)||!std::isfinite(ReliefM)||!std::isfinite(ChannelThresholdM2)||!std::isfinite(MicroReliefM)||!std::isfinite(FineReliefM))return false;
        if(HalfExtentM<96.||HalfExtentM>2048.||CellM<1.||CellM>16.||std::abs(SeaLevelM)>1000.||ReliefM<20.||ReliefM>180.||ChannelThresholdM2<CellM*CellM*4.||ChannelThresholdM2>HalfExtentM*HalfExtentM*.2||MicroReliefM<0.||MicroReliefM>1.||FineReliefM<0.||FineReliefM>.08)return false;
        if(IsRosewaterTerrain(Version)&&(HalfExtentM<192.||HalfExtentM>256.||CellM>4.))return false;
        const double cells=2.*HalfExtentM/CellM;
        return cells>=24.&&cells<=512.&&std::abs(cells-std::round(cells))<1.e-8;
    }
};
struct TerrainNode {
    double RawHeightM=0.,FilledHeightM=0.,FlowAreaM2=0.,DrainageDistanceM=0.;
    double ChannelWidthM=0.,ChannelDepthM=0.,WaterSurfaceM=0.,PondDepthM=0.;
    double MeshWaterStageM=0.,MeshPondStageM=0.; // shared, bankfull-limited hydraulic stages
    std::size_t PondBasin=NoReceiver;
    std::size_t Receiver=NoReceiver,DrainRank=0;
    bool Channel=false,Pond=false;
};
struct TerrainSample {
    bool Valid=false,Channel=false,Pond=false,Wet=false;
    double HeightM=0.,MacroHeightM=0.,MicroHeightM=0.,FineHeightM=0.,WaterSurfaceM=0.,WaterDepthM=0.;
    double NormalX=0.,NormalY=0.,NormalZ=1.,Slope=0.;
    double Moisture=0.,Exposure=0.,CanopyPotential=0.,FernPotential=0.,RockPotential=0.;
    double DrainageDistanceM=0.,FlowAreaM2=0.;
    // Local hydraulic stage support for exact adaptive water clipping; old terrain/habitat recipe remains unchanged.
    double MeshWaterSurfaceM=0.,MeshWaterStageDX=0.,MeshWaterStageDY=0.;
    double MeshWaterSourceDistanceM=0.,MeshWaterSourceWidthM=0.,MeshWaterUnclampedStageM=0.;
    bool MeshWaterConstrained=false,MeshWaterChannel=false,MeshWaterSpill=false;
    std::size_t MeshWaterSourceNode=NoReceiver,MeshWaterSourceBasin=NoReceiver;
};
// A root shoulder is a physical terrain contribution only when the caller
// owns the corresponding rooted tree placement; do not apply it to water.
inline double RootShoulderM(double distanceM,double radiusM,double heightM){
    if(!std::isfinite(distanceM)||!std::isfinite(radiusM)||!std::isfinite(heightM)||distanceM<0.||radiusM<=0.||heightM<0.)return 0.;
    return std::min(heightM,.65)*(1.-Smooth(0.,radiusM,distanceM));
}
class TerrainField {
    TerrainRecipe R{};std::size_t N=0;std::vector<TerrainNode> G;
    bool HydraulicTerrainReady=false,ExactHydraulicSupport=true;
    Rosewater::Layout RosewaterLayout{};
    static constexpr std::array<int,8> DX{{-1,0,1,-1,1,-1,0,1}},DY{{-1,-1,-1,0,0,1,1,1}};
    std::size_t Id(std::size_t x,std::size_t y)const{return y*N+x;}
    double X(std::size_t i)const{return double(i%N)*R.CellM-R.HalfExtentM;}
    double Y(std::size_t i)const{return double(i/N)*R.CellM-R.HalfExtentM;}
    bool Boundary(std::size_t i)const{return i%N==0||i%N==N-1||i/N==0||i/N==N-1;}
    template<class Fn> void Neighbors(std::size_t i,Fn fn)const{
        const int x=static_cast<int>(i%N),y=static_cast<int>(i/N);
        for(std::size_t d=0;d<DX.size();++d){const int a=x+DX[d],b=y+DY[d];if(a>=0&&b>=0&&a<static_cast<int>(N)&&b<static_cast<int>(N))fn(Id(static_cast<std::size_t>(a),static_cast<std::size_t>(b)),R.CellM*((DX[d]&&DY[d])?1.414213562373095:1.));}
    }
    double Macro(double x,double y)const{
        if(IsRosewaterTerrain(R.Version))return Rosewater::Evaluate(RosewaterLayout,x,y,R.MicroReliefM).Terrain;
        // Coherent, warped ridges and a winding broad valley; no independent
        // per-vertex random noise. The finite outer shelf meets a single datum.
        const double u=x/R.HalfExtentM,v=y/R.HalfExtentM;
        const double edge=1.-Smooth(.75,1.,std::max(std::abs(u),std::abs(v)));
        const double warpX=x+34.*Noise(R.Seed,x,y,180.,11),warpY=y+26.*Noise(R.Seed,x,y,210.,17);
        const double valleyX=R.HalfExtentM*(.15*std::sin(v*4.3+Hash(R.Seed,0,0,31)*4.)+.065*Noise(R.Seed,0,y,180.,37));
        const double valley=Smooth(.075*R.HalfExtentM,.48*R.HalfExtentM,std::abs(x-valleyX));
        const double ridge=1.-std::abs(Noise(R.Seed,warpX,warpY,230.,43));
        const double broad=Noise(R.Seed,warpX,warpY,310.,47),rolling=Noise(R.Seed,warpX,warpY,76.,53);
        const double bench=.57*rolling+.28*Noise(R.Seed,warpX,warpY,35.,59)+.15*Noise(R.Seed,warpX,warpY,17.,61);
        const double valleyGrade=.13+.105*v;
        const double hillside=valley*(.34+.31*ridge+.15*broad+.065*bench);
        const double floor=.048*rolling+.025*bench;
        return R.SeaLevelM-3.+edge*(5.+R.ReliefM*(valleyGrade+hillside+floor));
    }
    template<class F> double Blend(double x,double y,F fn)const{
        const double a=std::clamp((x+R.HalfExtentM)/R.CellM,0.,double(N-1)),b=std::clamp((y+R.HalfExtentM)/R.CellM,0.,double(N-1));
        const auto i=std::min(N-2,static_cast<std::size_t>(std::floor(a))),j=std::min(N-2,static_cast<std::size_t>(std::floor(b)));
        return Lerp(Lerp(fn(G[Id(i,j)]),fn(G[Id(i+1,j)]),a-double(i)),Lerp(fn(G[Id(i,j+1)]),fn(G[Id(i+1,j+1)]),a-double(i)),b-double(j));
    }
    bool InBounds(double x,double y)const{return N>1&&std::isfinite(x)&&std::isfinite(y)&&std::abs(x)<=R.HalfExtentM&&std::abs(y)<=R.HalfExtentM;}
    struct Surface {double Macro=0.,Height=0.,CarvedHeight=0.,Water=0.,Micro=0.,Fine=0.,MeshWater=0.,MeshWaterDX=0.,MeshWaterDY=0.,MeshWaterSourceDistance=0.,MeshWaterSourceWidth=0.,MeshWaterUnclampedStage=0.;bool Channel=false,Pond=false,MeshWaterConstrained=false,MeshWaterChannel=false,MeshWaterSpill=false;std::size_t MeshWaterSourceNode=NoReceiver,MeshWaterSourceBasin=NoReceiver;};
    std::size_t RosewaterRouteNode(double y)const{
        const double q=std::clamp(std::round((y+R.HalfExtentM)/R.CellM)*R.CellM-R.HalfExtentM,-R.HalfExtentM,R.HalfExtentM);
        const auto p=RosewaterLayout.World(Rosewater::CenterX(RosewaterLayout,q),q);
        const auto Xidx=std::size_t(std::clamp(std::round((p.X+R.HalfExtentM)/R.CellM),0.,double(N-1)));
        const auto Yidx=std::size_t(std::clamp(std::round((p.Y+R.HalfExtentM)/R.CellM),0.,double(N-1)));
        return Id(Xidx,Yidx);
    }
    Surface SurfaceAt(double x,double y,bool meshHydraulics=true)const{
        if(IsRosewaterTerrain(R.Version)){
            const auto q=Rosewater::Evaluate(RosewaterLayout,x,y,R.MicroReliefM);
            Surface out;out.Macro=out.Height=out.CarvedHeight=q.Terrain;out.Water=q.WaterStage;out.MeshWater=q.MeshStage;
            using W=Rosewater::WetKind;out.Channel=q.Kind==W::Inlet||q.Kind==W::Cascade||q.Kind==W::Outlet;out.Pond=q.Kind==W::Lake;
            out.MeshWaterChannel=out.Channel;out.MeshWaterDX=q.StageDX;out.MeshWaterDY=q.StageDY;out.MeshWaterSourceDistance=q.ChannelDistance;out.MeshWaterSourceWidth=q.ChannelWidth;out.MeshWaterUnclampedStage=q.MeshStage;
            if(q.ChannelSupport){const auto local=RosewaterLayout.Local(x,y);out.MeshWaterSourceNode=RosewaterRouteNode(local.Y);}
            if(q.LakeSupport&&!out.Channel)out.MeshWaterSourceBasin=0;
            (void)meshHydraulics;return out;
        }
        Surface out;const double raw=Blend(x,y,[](const TerrainNode& n){return n.RawHeightM;});out.Macro=raw;out.Height=raw;out.Water=R.SeaLevelM;
        // Project onto shared continuous creek segments. Only a narrow bed is
        // carved, rather than depressing every four-metre cell uniformly.
        const int xi=static_cast<int>(std::floor((x+R.HalfExtentM)/R.CellM)),yi=static_cast<int>(std::floor((y+R.HalfExtentM)/R.CellM));
        double nearest=1.e9;
        double stageRank=1.e9,stage=R.SeaLevelM,stageDistance=1.e9,stageWidth=0.,stageDX=0.,stageDY=0.;
        double stageWeight=0.,stageSum=0.;
        struct StageSupport{std::size_t A,B;double Weight,Level;};
        std::array<StageSupport,256> supports;unsigned supportCount=0;
        std::size_t nearestA=NoReceiver,nearestB=NoReceiver;
        const bool wantsStage=HydraulicTerrainReady;
        double pondDistance=1.e9,pondStage=R.SeaLevelM,pondDesignStage=R.SeaLevelM;
        std::size_t nearestPondNode=NoReceiver;
        const int search=std::max(2,static_cast<int>(std::ceil((4.9+1.414213562373095*R.CellM)/R.CellM)));
        for(int j=std::max(0,yi-search);j<=std::min(static_cast<int>(N)-1,yi+search);++j)for(int i=std::max(0,xi-search);i<=std::min(static_cast<int>(N)-1,xi+search);++i){
            const auto idx=Id(static_cast<std::size_t>(i),static_cast<std::size_t>(j));const auto& a=G[idx];
            if(wantsStage&&a.Pond){const double d=std::hypot(x-X(idx),y-Y(idx));if(d<pondDistance){pondDistance=d;pondDesignStage=a.FilledHeightM;pondStage=a.MeshPondStageM;nearestPondNode=idx;}}
            if(!a.Channel||a.Receiver==NoReceiver)continue;
            const auto next=a.Receiver;const auto& b=G[next];const double dx=X(next)-X(idx),dy=Y(next)-Y(idx),den=dx*dx+dy*dy;
            if(den<=0.)continue;
            const double t=Sat(((x-X(idx))*dx+(y-Y(idx))*dy)/den),dist=std::hypot(x-X(idx)-t*dx,y-Y(idx)-t*dy);
            const double width=Lerp(a.ChannelWidthM,b.Channel?b.ChannelWidthM:a.ChannelWidthM,t);
            const double depth=Lerp(a.ChannelDepthM,b.Channel?b.ChannelDepthM:a.ChannelDepthM,t);
            const double endStage=b.Channel?b.WaterSurfaceM:std::max(R.SeaLevelM,b.FilledHeightM-.2*depth);
            const double originalSurface=Lerp(a.WaterSurfaceM,endStage,t);
            const double hydraulicEnd=b.Channel?b.MeshWaterStageM:std::min(endStage,b.MeshWaterStageM);
            const double hydraulicSurface=Lerp(a.MeshWaterStageM,hydraulicEnd,t);
            const double surface=HydraulicTerrainReady?hydraulicSurface:originalSurface;
            const double blend=1.-Smooth(width*.40,width+1.3,dist);
            // A channel cross-section shares one longitudinal grade (stage).
            // Extend support to immediate dry mesh vertices instead of
            // substituting sea level there. Nearest relative stream segment
            // wins, rather than the tallest unrelated nearby branch.
            const double rank=dist/std::max(.1,width);
            if(wantsStage&&dist<=width+2.8){
                // Continuous locality-weighted interpolation across nearby
                // connected channel sections; exact centre points keep their
                // shared node/segment stage. No hard per-tile transitions.
                const double support=1.-Smooth(width+.8,width+2.8,dist);
                const double weight=support*support/(.025+dist*dist);
                if(weight>0.&&supportCount<supports.size())supports[supportCount++]={idx,next,weight,hydraulicSurface};
                if(rank<stageRank){nearestA=idx;nearestB=next;stageRank=rank;stage=hydraulicSurface;stageDistance=dist;stageWidth=width;
                    stageDX=(hydraulicEnd-a.MeshWaterStageM)*dx/den;stageDY=(hydraulicEnd-a.MeshWaterStageM)*dy/den;}
            }
            nearest=std::min(nearest,dist);
            const double bed=std::min(raw,surface-depth);
            out.Height=std::min(out.Height,Lerp(raw,bed,blend));
            if(!HydraulicTerrainReady&&dist<width&&out.Height<surface){out.Water=std::max(out.Water,surface);out.Channel=true;}
        }
        const double pond=Blend(x,y,[](const TerrainNode& n){return n.PondDepthM;});
        if(!HydraulicTerrainReady){
            if(pond>.06){out.Pond=true;out.Water=std::max(out.Water,raw+pond);}
        }else{
            // Shared actual stage drives both the newly carved bed and water.
            // It may extend through the existing curved shoulder, not beyond
            // the measured bankfull reach. At a connected channel turn the
            // interpolant remains spatially continuous.
            for(unsigned m=0;m<supportCount;++m){
                const auto& v=supports[m];
                // Only sections sharing a real network node may mix. A
                // spatially close but unrelated channel has its own stage.
                if(v.A!=nearestA&&v.A!=nearestB&&v.B!=nearestA&&v.B!=nearestB)continue;
                stageWeight+=v.Weight;stageSum+=v.Weight*v.Level;
            }
            if(stageWeight>0.&&stageDistance>.001)stage=stageSum/stageWeight;
            // Lowered overflow levels regrade the actual depression bowl,
            // rather than leaving the old perched lake above the newly
            // carved outlet. Preserve its natural shoreline and only lower
            // its own depression floor; a deeper stream bed stays deeper.
            if(pond>.06&&pondDistance<=1.414213562373095*R.CellM+2.){
                const double drop=std::max(0.,pondDesignStage-pondStage);
                out.Height=std::min(out.Height,raw-drop*Smooth(.06,.45,pond));
            }
            // Retain the natural longitudinal coastal grade. On a steep
            // stream bank, a dry support vertex just outside the narrow
            // physical channel cannot borrow a stage metres below its own
            // cross-section. Correct the actual shoulder by at most 0.75m,
            // only inside existing routed support. Do not excavate a valley
            // or expand water across the forest to hide the render seam.
            if(ExactHydraulicSupport&&std::hypot(stageDX,stageDY)>.65&&stageDistance>=stageWidth+1.3&&stageDistance<stageWidth+2.8&&stage>out.Height){
                const double margin=.035*(1.-Smooth(stageWidth+1.3,stageWidth+2.8,stageDistance));
                const double rise=std::min(.75,stage+margin-out.Height);
                out.Height+=rise*(1.-Smooth(stageWidth+2.3,stageWidth+2.8,stageDistance));
            }
            if(stageDistance<stageWidth+1.3&&stage>out.Height){out.Water=std::max(out.Water,stage);out.Channel=true;}
            if(pond>.06&&pondDistance<=1.414213562373095*R.CellM+2.&&pondStage>out.Height){out.Pond=true;out.Water=std::max(out.Water,pondStage);}
        }
        // Biological microtopography: coarse hummocks, smaller relief and
        // damp shallow fern hollows. The same height must feed collision and
        // render vertices; do not substitute shader-only displacement.
        const double drain=Blend(x,y,[](const TerrainNode& n){return n.DrainageDistanceM;});
        const double scale=Smooth(1.5,8.,std::min(drain,nearest))*Smooth(.25,2.,out.Height-out.Water);
        const double m=Noise(R.Seed,x,y,5.3,101),detail=Noise(R.Seed,x,y,2.1,103),patch=Noise(R.Seed,x,y,15.,107);
        const double hollow=-.30*Smooth(.1,.8,-patch)*(1.-Smooth(12.,70.,drain));
        const double hummock=.53*Smooth(-.15,.85,m)+.24*detail+hollow-.19;
        out.Micro=R.MicroReliefM*hummock*scale;
        // Independent bounded sub-metre physical detail, suppressed by the
        // same actual creek/pond buffers. Zero by default preserves the
        // first Studio recipe. No scan-height calibration is implied.
        if(R.FineReliefM>0.&&scale>0.){
            const double fine=.68*Noise(R.Seed,x,y,.82,109)+.32*Noise(R.Seed,x,y,.43,113);
            out.Fine=R.FineReliefM*fine*scale;
        }
        out.CarvedHeight=out.Height;out.Micro+=out.Fine;out.Height+=out.Micro;
        if(!meshHydraulics)return out;
        if(!HydraulicTerrainReady){out.MeshWater=out.Water;out.MeshWaterChannel=out.Channel;return out;}
        // Extend the physical stage across dry supporting vertices only, so
        // exact triangle clipping meets the freshly carved terrain banks.
        out.MeshWater=R.SeaLevelM;
        if(stageRank<1.e9){
            // The geometric channel was carved to width+1.3, not the
            // old arbitrary wet cutoff at width. Permit actual bankfull spill
            // only inside that already-carved shoulder; this is explicit
            // corrected hydrology, not a fake wet material or dry-land flood.
            const bool wet=stageDistance<stageWidth+1.3&&stage>out.Height;
            const double level=wet?stage:std::min(stage,out.Height-.025);
            if(level>out.MeshWater){
                out.MeshWater=level;out.MeshWaterDX=stageDX;out.MeshWaterDY=stageDY;out.MeshWaterConstrained=level!=stage;
                out.MeshWaterChannel=wet;out.MeshWaterSpill=wet&&stageDistance>=stageWidth;out.MeshWaterSourceNode=nearestA;out.MeshWaterSourceDistance=stageDistance;out.MeshWaterSourceWidth=stageWidth;out.MeshWaterUnclampedStage=stage;out.MeshWaterSourceBasin=nearestA==NoReceiver?NoReceiver:G[nearestA].PondBasin;
            }
        }
        if(pondDistance<=1.414213562373095*R.CellM+(ExactHydraulicSupport?3.5:2.)){
            // Use the actual priority-flood spill level of the nearest pond
            // node. Interpolating raw+pond across a dry uphill neighbor
            // produces a fictitious inclined reservoir.
            const bool wet=out.Water>out.Height&&out.Pond&&pondStage>out.Height;
            const double level=wet?pondStage:std::min(pondStage,out.Height-.025);
            if(level>out.MeshWater){out.MeshWater=level;out.MeshWaterDX=0.;out.MeshWaterDY=0.;out.MeshWaterConstrained=level!=pondStage;out.MeshWaterChannel=false;out.MeshWaterSpill=false;out.MeshWaterSourceNode=nearestPondNode;out.MeshWaterSourceDistance=0.;out.MeshWaterSourceWidth=0.;out.MeshWaterUnclampedStage=pondStage;out.MeshWaterSourceBasin=nearestPondNode==NoReceiver?NoReceiver:G[nearestPondNode].PondBasin;}
        }
        return out;
    }
    void ApplyHabitat(TerrainSample& q,double x,double y)const{
        const double elev=Sat((q.HeightM-R.SeaLevelM)/R.ReliefM),waterNear=1.-Smooth(4.,95.,q.DrainageDistanceM);
        const double wetPatch=.5+.5*Noise(R.Seed,x,y,34.,131),lightGap=.5+.5*Noise(R.Seed,x,y,56.,137);
        // Windward aspects and exposed ridge tops dry faster; valleys and
        // concavities retain moisture. These are habitat probabilities, not
        // live weather state or a forced single species per cell.
        q.Exposure=Sat(.19+.43*elev+.30*Smooth(.04,.72,q.Slope)+.12*Sat((-q.NormalX+q.NormalY*.35)*1.2)-.20*waterNear);
        q.Moisture=q.Wet?1.:Sat(.20+.53*waterNear+.20*wetPatch+.12*(1.-Smooth(.08,.55,q.Slope))-.23*q.Exposure);
        const double dryGround=q.Wet?0.:Smooth(.08,1.5,q.HeightM-R.SeaLevelM);
        q.CanopyPotential=dryGround*Sat(.73+.18*q.Moisture-.25*q.Exposure-.62*Smooth(.34,1.1,q.Slope)-.39*Smooth(.62,.93,lightGap));
        q.FernPotential=dryGround*Sat(.12+.77*q.Moisture+.20*q.CanopyPotential-.33*q.Exposure-.48*Smooth(.24,.85,q.Slope));
        q.RockPotential=dryGround*Sat(.1+.58*Smooth(.21,.90,q.Slope)+.22*q.Exposure-.23*q.Moisture+.14*(.5+.5*Noise(R.Seed,x,y,17.,139)));
        if(IsRosewaterTerrain(R.Version)&&!q.Wet){
            const auto& l=RosewaterLayout;
            const double dark=1.-Smooth(12.,30.,std::hypot(x-l.Approach.X,y-l.Approach.Y));
            const double grove=1.-Smooth(10.,23.,std::hypot(x-l.Grove.X,y-l.Grove.Y));
            const auto p=l.Local(x,y);const double ir=Rosewater::IslandRadius(l,p.X,p.Y);
            // This is a physical-capacity proposal, not a grass scatter or
            // a tint: measured dry grade and actual source water distance
            // determine how much of the wider landform is an open habitat.
            double meadow=1.-Smooth(12.,27.,std::hypot(x-l.Meadow.X,y-l.Meadow.Y));
            if(l.WideMeadow){
                const auto Legacy=l.World(l.LakeX+l.RX+l.E*.075,-l.RY*.45);
                meadow=std::max(1.-Smooth(12.,27.,std::hypot(x-Legacy.X,y-Legacy.Y)),
                    Rosewater::WideMeadowWeight(l,p.X,p.Y)*(1.-Smooth(.16,.30,q.Slope))*Smooth(4.,12.,q.DrainageDistanceM));
            }
            q.Exposure=Sat(Lerp(Lerp(Lerp(q.Exposure,.34,dark),.48,grove),.79,meadow));
            q.CanopyPotential=Sat(Lerp(Lerp(Lerp(q.CanopyPotential,.77,dark),.58,grove),.14,meadow));
            if(ir<1.&&Rosewater::LakeRadius(l,p.X,p.Y)<1.)q.CanopyPotential=std::min(q.CanopyPotential,.28);
            q.FernPotential=Sat(q.FernPotential*(1.-.58*meadow));
        }
    }
public:
    // New fields are built once from an immutable recipe; a rejected build
    // preserves the previous valid field. No runtime cache or mutation.
    bool Build(const TerrainRecipe& recipe,bool correctedHydraulics=true,bool exactSupport=true){
        if(!recipe.Valid())return false;
        TerrainField next;next.R=recipe;next.ExactHydraulicSupport=exactSupport;
        if(IsRosewaterTerrain(recipe.Version)){next.RosewaterLayout=Rosewater::MakeLayout(recipe.Seed,recipe.HalfExtentM,recipe.SeaLevelM,recipe.ReliefM,recipe.Version==RosewaterWideMeadowTerrainVersion);if(!next.RosewaterLayout.Valid)return false;}
        next.N=static_cast<std::size_t>(std::llround(2.*recipe.HalfExtentM/recipe.CellM))+1;
        const auto count=next.N*next.N;next.G.resize(count);
        using Q=std::pair<double,std::size_t>;std::priority_queue<Q,std::vector<Q>,std::greater<Q>> flood;
        std::vector<unsigned char> seen(count,0);std::vector<std::size_t> order;order.reserve(count);
        for(std::size_t i=0;i<count;++i){auto& n=next.G[i];n.RawHeightM=n.FilledHeightM=next.Macro(next.X(i),next.Y(i));n.WaterSurfaceM=recipe.SeaLevelM;n.FlowAreaM2=n.RawHeightM>recipe.SeaLevelM?recipe.CellM*recipe.CellM:0.;
            if(next.Boundary(i)){seen[i]=1;flood.emplace(n.FilledHeightM,i);}}
        // Priority flood ranks flat/depression cells before their upstream
        // children. Receiver never points to a later rank: no cyclic streams.
        while(!flood.empty()){
            const auto i=flood.top().second;flood.pop();auto& n=next.G[i];n.DrainRank=order.size();order.push_back(i);
            next.Neighbors(i,[&](std::size_t j,double){if(seen[j])return;seen[j]=1;auto& m=next.G[j];m.FilledHeightM=std::max(m.RawHeightM,n.FilledHeightM);m.Receiver=i;flood.emplace(m.FilledHeightM,j);});
        }
        if(order.size()!=count)return false;
        // Refine downhill routing using the steepest already ranked neighbor;
        // retain the flood predecessor for equal elevations in flat basins.
        for(auto i:order){auto& n=next.G[i];if(next.Boundary(i))continue;double best=0.;
            next.Neighbors(i,[&](std::size_t j,double d){const auto& m=next.G[j];if(m.DrainRank>=n.DrainRank)return;const double slope=(n.FilledHeightM-m.FilledHeightM)/d;if(slope>best+1.e-12){best=slope;n.Receiver=j;}});
        }
        for(auto it=order.rbegin();it!=order.rend();++it){auto& n=next.G[*it];if(n.Receiver!=NoReceiver)next.G[n.Receiver].FlowAreaM2+=n.FlowAreaM2;}
        if(IsRosewaterTerrain(recipe.Version)){
            // Actual seeded generated heights already entered the existing
            // priority-flood drainage and area pass. The versioned design
            // stage is a physically supported lake/control profile, not a
            // second hydraulic solver or a claimed volume discharge.
            using W=Rosewater::WetKind;
            for(std::size_t i=0;i<count;++i){auto& n=next.G[i];const auto q=Rosewater::Evaluate(next.RosewaterLayout,next.X(i),next.Y(i),recipe.MicroReliefM);
                n.Pond=q.Kind==W::Lake;n.Channel=q.Kind==W::Inlet||q.Kind==W::Cascade||q.Kind==W::Outlet;
                n.PondDepthM=n.Pond?std::max(0.,q.WaterStage-q.Terrain):0.;
                n.PondBasin=n.Pond?0:NoReceiver;n.WaterSurfaceM=q.WaterStage;n.MeshWaterStageM=q.MeshStage;n.MeshPondStageM=next.RosewaterLayout.Stage;
                n.ChannelWidthM=n.Channel?q.ChannelWidth:0.;n.ChannelDepthM=n.Channel?std::max(0.,q.WaterStage-q.Terrain):0.;
                n.DrainageDistanceM=q.WaterDistance;
            }
            // Explicit centreline provenance along the actual designed
            // connected reach. Every link goes downstream toward the lake/sea.
            // The flood-derived field remains the contributing-area proxy.
            const auto& l=next.RosewaterLayout;
            for(double y=-l.E+recipe.CellM;y<=l.E-recipe.CellM;y+=recipe.CellM){
                const bool inlet=y>=.19*l.E&&y<=.79*l.E,outlet=y<=-.19*l.E;if(!inlet&&!outlet)continue;
                const auto i=next.RosewaterRouteNode(y),j=next.RosewaterRouteNode(y-recipe.CellM);
                if(i==j||j>=count)continue;
                auto& a=next.G[i];const auto q=Rosewater::Evaluate(l,next.X(i),next.Y(i),recipe.MicroReliefM);
                if(q.Terrain>=q.WaterStage||q.Kind==W::Lake)continue;
                a.Channel=true;a.ChannelWidthM=Rosewater::ChannelHalfWidth(l,y);a.ChannelDepthM=std::max(0.,q.WaterStage-q.Terrain);
                a.WaterSurfaceM=q.WaterStage;a.MeshWaterStageM=q.MeshStage;
                const auto DX0=std::abs(int(i%next.N)-int(j%next.N)),DY0=std::abs(int(i/next.N)-int(j/next.N));
                if(DX0<=1&&DY0<=1&&next.G[j].DrainRank<a.DrainRank)a.Receiver=j;
            }
            // Reaccumulate on the final acyclic receivers: no post-routing
            // stale contribution values, and each cell reaches exactly one
            // boundary sink. This remains contributing area, not discharge.
            for(auto& n:next.G)n.FlowAreaM2=n.RawHeightM>recipe.SeaLevelM?recipe.CellM*recipe.CellM:0.;
            for(auto it=order.rbegin();it!=order.rend();++it){auto& n=next.G[*it];if(n.Receiver!=NoReceiver)next.G[n.Receiver].FlowAreaM2+=n.FlowAreaM2;}
            next.HydraulicTerrainReady=true;*this=std::move(next);return true;
        }
        std::priority_queue<Q,std::vector<Q>,std::greater<Q>> distance;
        const double far=4.*recipe.HalfExtentM;
        for(std::size_t i=0;i<count;++i){auto& n=next.G[i];n.DrainageDistanceM=far;
            if(n.RawHeightM>recipe.SeaLevelM){
                n.PondDepthM=std::max(0.,n.FilledHeightM-n.RawHeightM);n.Pond=n.PondDepthM>.18;
                n.Channel=n.Receiver!=NoReceiver&&n.FlowAreaM2>=recipe.ChannelThresholdM2;
                if(n.Channel){const double size=Sat(std::log2(n.FlowAreaM2/recipe.ChannelThresholdM2)/6.);
                    n.ChannelWidthM=Lerp(.65,3.6,size);n.ChannelDepthM=Lerp(.38,2.2,size);n.WaterSurfaceM=std::max(recipe.SeaLevelM,n.FilledHeightM-.2*n.ChannelDepthM);}
                if(n.Pond)n.WaterSurfaceM=std::max(n.WaterSurfaceM,n.FilledHeightM);
                if(n.Channel||n.Pond){n.DrainageDistanceM=0.;distance.emplace(0.,i);}
            }
        }
        // Ensure channel water surface has no upstream-to-downstream rise.
        // Flow ranks follow filled-height drainage; backwater pond surface
        // remains the retained depression level, not a second simulator.
        for(auto it=order.rbegin();it!=order.rend();++it){auto& a=next.G[*it];if(!a.Channel||a.Receiver==NoReceiver)continue;auto& b=next.G[a.Receiver];if(b.Channel&&!b.Pond)b.WaterSurfaceM=std::min(b.WaterSurfaceM,a.WaterSurfaceM);}
        // Deterministic multi-source distance to real water features. Distances
        // represent a habitat proxy, not an authored uniform grass mask.
        while(!distance.empty()){
            const auto [d,i]=distance.top();distance.pop();if(d>next.G[i].DrainageDistanceM)continue;
            next.Neighbors(i,[&](std::size_t j,double step){auto& n=next.G[j];if(d+step<n.DrainageDistanceM){n.DrainageDistanceM=d+step;distance.emplace(d+step,j);}});
        }
        // Original terrain was carved using the earlier design stage. A dry
        // bank can sit below that stage (notably a shallow oblique crossing).
        // A water renderer must not bend the liquid down the bank to hide
        // this. Measure the genuine dry cross-section of each channel segment
        // against the previous design terrain, then lower its shared stage
        // at both ends by the limiting bankfull margin. Connected receivers
        // inherit the lower node before interpolation. Re-carve the true
        // connected bed from those same stages, so channel continuity is not
        // sacrificed just to keep obsolete physical terrain heights.
        for(auto& n:next.G){n.MeshWaterStageM=n.WaterSurfaceM;n.MeshPondStageM=n.FilledHeightM;}
        if(correctedHydraulics){
        for(std::size_t i=0;i<count;++i){
            auto& a=next.G[i];if(!a.Channel||a.Receiver==NoReceiver)continue;
            auto& b=next.G[a.Receiver];
            const double ax=next.X(i),ay=next.Y(i),dx=next.X(a.Receiver)-ax,dy=next.Y(a.Receiver)-ay;
            const double length=std::hypot(dx,dy);if(length<=0.)continue;
            const double ux=-dy/length,uy=dx/length;
            double drop=0.;
            for(unsigned sample=0;sample<=5;++sample){
                const double t=double(sample)/5.,x=ax+t*dx,y=ay+t*dy;
                const double width=Lerp(a.ChannelWidthM,b.Channel?b.ChannelWidthM:a.ChannelWidthM,t);
                const double depth=Lerp(a.ChannelDepthM,b.Channel?b.ChannelDepthM:a.ChannelDepthM,t);
                const double end=b.Channel?b.WaterSurfaceM:std::max(recipe.SeaLevelM,b.FilledHeightM-.2*depth);
                const double design=Lerp(a.WaterSurfaceM,end,t);
                for(double side:{-1.,1.}){
                    // True outer carved bank (width+1.3) plus a search past a
                    // genuinely wet junction. First dry surface, not a made-up
                    // bank cap; 3.5cm margin covers the 10cm sample spacing.
                    for(unsigned n=0;n<=8;++n){
                        const double offset=width+1.3+.001+.10*double(n);
                        const double px=x+side*offset*ux,py=y+side*offset*uy;
                        if(!next.InBounds(px,py))break;
                        const auto edge=next.SurfaceAt(px,py,false);
                        const double bankTerrain=edge.CarvedHeight;
                        if(edge.Water>bankTerrain+.001)continue;
                        drop=std::max(drop,design-bankTerrain+.035);break;
                    }
                }
            }
            a.MeshWaterStageM=std::min(a.MeshWaterStageM,std::max(recipe.SeaLevelM,a.WaterSurfaceM-drop));
            if(b.Channel&&!b.Pond)b.MeshWaterStageM=std::min(b.MeshWaterStageM,std::max(recipe.SeaLevelM,b.WaterSurfaceM-drop));
        }
        for(auto it=order.rbegin();it!=order.rend();++it){
            const auto& a=next.G[*it];if(!a.Channel||a.Receiver==NoReceiver)continue;
            auto& b=next.G[a.Receiver];if(b.Channel&&!b.Pond)b.MeshWaterStageM=std::min(b.MeshWaterStageM,a.MeshWaterStageM);
        }
        // A priority-flood depression is a connected level basin, not an
        // independent water height at every coarse cell. Collapse equal
        // filled-height depression cells, including shallow wet boundary
        // cells, into true pond basins. Transmit the actual lowered channel
        // bankfull stage through the basin and its connected outlet, keeping
        // a single water stage inside the basin and an acyclic downstream
        // non-rise relation. This prevents the generic mesh from bridging
        // a perched pond to the lower stream with a near-vertical wedge.
        struct Basin {double Stage=0.;std::vector<std::size_t> Members;};
        std::vector<Basin> basins;
        for(std::size_t root=0;root<count;++root){
            auto& first=next.G[root];if(first.PondDepthM<=1.e-6||first.PondBasin!=NoReceiver)continue;
            const std::size_t id=basins.size();basins.push_back({first.FilledHeightM,{root}});first.PondBasin=id;
            auto& basin=basins.back();
            for(std::size_t at=0;at<basin.Members.size();++at){
                const auto v=basin.Members[at];
                next.Neighbors(v,[&](std::size_t j,double){auto& n=next.G[j];
                    if(n.PondBasin!=NoReceiver||n.PondDepthM<=1.e-6||std::abs(n.FilledHeightM-first.FilledHeightM)>1.e-7)return;
                    n.PondBasin=id;basin.Members.push_back(j);});
            }
        }
        // Each stage only decreases to a finite source stage. Processing the
        // minimum stage first is a deterministic graph propagation, not a
        // fixed iteration count or a visual smoothing shortcut. Pond members
        // share equality; channels transmit only downstream.
        std::priority_queue<Q,std::vector<Q>,std::greater<Q>> levels;
        // An immediate routed outlet is the same physical spill interface.
        // It also transmits a lower bankfull stage back into the basin; do not
        // let a lower receiving section create a wedge against the pond.
        std::vector<std::vector<std::size_t>> outletBasins(count);
        for(std::size_t id=0;id<basins.size();++id)for(const auto v:basins[id].Members){
            const auto receiver=next.G[v].Receiver;
            if(receiver!=NoReceiver&&next.G[receiver].Channel&&next.G[receiver].PondBasin!=id)
                outletBasins[receiver].push_back(id);
        }
        for(std::size_t i=0;i<count;++i)if(next.G[i].Channel)levels.emplace(next.G[i].MeshWaterStageM,i);
        for(std::size_t id=0;id<basins.size();++id)levels.emplace(basins[id].Stage,count+id);
        const auto lowerNode=[&](std::size_t i,double stage){
            auto& n=next.G[i];if(n.Channel&&stage<n.MeshWaterStageM){n.MeshWaterStageM=stage;levels.emplace(stage,i);}
        };
        const auto lowerBasin=[&](std::size_t id,double stage){
            if(id!=NoReceiver&&stage<basins[id].Stage){basins[id].Stage=stage;levels.emplace(stage,count+id);}
        };
        while(!levels.empty()){
            const auto [stage,u]=levels.top();levels.pop();
            if(u<count){
                const auto& n=next.G[u];if(stage!=n.MeshWaterStageM)continue;
                lowerBasin(n.PondBasin,stage);
                for(const auto id:outletBasins[u])lowerBasin(id,stage);
                if(n.Receiver!=NoReceiver){lowerNode(n.Receiver,stage);lowerBasin(next.G[n.Receiver].PondBasin,stage);}
            }else{
                const auto id=u-count;const auto& basin=basins[id];if(stage!=basin.Stage)continue;
                for(const auto v:basin.Members){
                    const auto& n=next.G[v];lowerNode(v,stage);
                    if(n.Receiver!=NoReceiver){lowerNode(n.Receiver,stage);lowerBasin(next.G[n.Receiver].PondBasin,stage);}
                }
            }
        }
        for(std::size_t id=0;id<basins.size();++id)for(const auto v:basins[id].Members)next.G[v].MeshPondStageM=basins[id].Stage;
        next.HydraulicTerrainReady=true;
        }
        *this=std::move(next);return true;
    }
    const TerrainRecipe& GetRecipe()const{return R;}
    const Rosewater::Layout& GetRosewaterLayout()const{return RosewaterLayout;}
    std::size_t Width()const{return N;}
    const std::vector<TerrainNode>& Nodes()const{return G;}
    double Height(double x,double y)const{return InBounds(x,y)?SurfaceAt(x,y,false).Height:0.;}
    // Expensive water/terrain authority sampled once per adaptive vertex.
    // The actual triangle mesh supplies vertex normals before classification.
    TerrainSample SurfaceSample(double x,double y)const{
        TerrainSample q;if(!InBounds(x,y))return q;q.Valid=true;
        const auto surf=SurfaceAt(x,y);q.HeightM=surf.Height;q.MacroHeightM=surf.Macro;q.MicroHeightM=surf.Micro;q.FineHeightM=surf.Fine;q.WaterSurfaceM=surf.Water;q.MeshWaterSurfaceM=surf.MeshWater;q.MeshWaterStageDX=surf.MeshWaterDX;q.MeshWaterStageDY=surf.MeshWaterDY;q.MeshWaterConstrained=surf.MeshWaterConstrained;q.MeshWaterChannel=surf.MeshWaterChannel;q.MeshWaterSpill=surf.MeshWaterSpill;q.MeshWaterSourceNode=surf.MeshWaterSourceNode;q.MeshWaterSourceDistanceM=surf.MeshWaterSourceDistance;q.MeshWaterSourceWidthM=surf.MeshWaterSourceWidth;q.MeshWaterUnclampedStageM=surf.MeshWaterUnclampedStage;q.MeshWaterSourceBasin=surf.MeshWaterSourceBasin;q.WaterDepthM=std::max(0.,surf.Water-surf.Height);q.Channel=surf.Channel&&q.WaterDepthM>.025;q.Pond=surf.Pond&&q.WaterDepthM>.025;q.Wet=q.WaterDepthM>.025;
        q.FlowAreaM2=Blend(x,y,[](const TerrainNode& n){return n.FlowAreaM2;});q.DrainageDistanceM=Blend(x,y,[](const TerrainNode& n){return n.DrainageDistanceM;});
        if(IsRosewaterTerrain(R.Version))q.DrainageDistanceM=Rosewater::Evaluate(RosewaterLayout,x,y,R.MicroReliefM).WaterDistance;
        return q;
    }
    double DryRockShelfRelief(double x,double y,double grade)const{
        if(R.Version!=RockShelfTerrainVersion)return 0.;
        const auto q=SurfaceSample(x,y);
        if(!q.Valid||q.Channel||q.Pond||q.Wet||q.MeshWaterChannel||q.MeshWaterSpill||q.MeshWaterConstrained)return 0.;
        const double clearance=std::min(q.HeightM-q.WaterSurfaceM,q.HeightM-q.MeshWaterSurfaceM);
        if(clearance<2.5||q.DrainageDistanceM<10.)return 0.;
        const double shelfPatch=Noise(R.Seed,x,y,7.8,571);
        const double strike=6.283185307179586*Hash(R.Seed,0,0,573);
        const double beddingU=std::cos(strike)*x+std::sin(strike)*y;
        const double beddingV=-std::sin(strike)*x+std::cos(strike)*y;
        const double broad=.5+.5*Noise(R.Seed,beddingU,beddingV*.24,1.85,577);
        const double fine=.5+.5*Noise(R.Seed,x,y,.64,579);
        return StudioRockShelfRelief(grade,clearance,q.DrainageDistanceM,shelfPatch,broad,fine);
    }
    bool ClassifySurface(TerrainSample& q,double x,double y)const{
        if(!q.Valid||!InBounds(x,y)||!std::isfinite(q.HeightM)||!std::isfinite(q.DrainageDistanceM)||
           !std::isfinite(q.NormalX)||!std::isfinite(q.NormalY)||!std::isfinite(q.NormalZ)||q.NormalZ<=0.)return false;
        q.Slope=std::hypot(q.NormalX,q.NormalY)/q.NormalZ;
        ApplyHabitat(q,x,y);return true;
    }
    TerrainSample Sample(double x,double y)const{
        auto q=SurfaceSample(x,y);if(!q.Valid)return q;
        const double h=.20,x0=std::max(-R.HalfExtentM,x-h),x1=std::min(R.HalfExtentM,x+h),y0=std::max(-R.HalfExtentM,y-h),y1=std::min(R.HalfExtentM,y+h);
        const double dx=(Height(x1,y)-Height(x0,y))/(x1-x0),dy=(Height(x,y1)-Height(x,y0))/(y1-y0);
        q.Slope=std::hypot(dx,dy);const double len=std::sqrt(1.+dx*dx+dy*dy);q.NormalX=-dx/len;q.NormalY=-dy/len;q.NormalZ=1./len;
        ApplyHabitat(q,x,y);
        return q;
    }
    // Match a native regular mesh's exact triangles, using the same global
    // lower-left to upper-right diagonal in every quad. Place physics/art on
    // this surface, and use Height at every actual mesh vertex.
    TerrainSample SampleMesh(double x,double y,double meshCellM)const{
        TerrainSample q;if(!InBounds(x,y)||!std::isfinite(meshCellM)||meshCellM<.25||meshCellM>16.)return q;
        const double cells=2.*R.HalfExtentM/meshCellM;
        if(cells<12.||cells>4096.||std::abs(cells-std::round(cells))>1.e-8)return q;
        const auto n=static_cast<std::size_t>(std::llround(cells));
        const double gx=std::clamp((x+R.HalfExtentM)/meshCellM,0.,cells),gy=std::clamp((y+R.HalfExtentM)/meshCellM,0.,cells);
        const auto i=std::min(n-1,static_cast<std::size_t>(std::floor(gx))),j=std::min(n-1,static_cast<std::size_t>(std::floor(gy)));
        const double fx=gx-double(i),fy=gy-double(j),x0=double(i)*meshCellM-R.HalfExtentM,y0=double(j)*meshCellM-R.HalfExtentM;
        const double x1=std::min(R.HalfExtentM,x0+meshCellM),y1=std::min(R.HalfExtentM,y0+meshCellM);
        const double h00=Height(x0,y0),h10=Height(x1,y0),h01=Height(x0,y1),h11=Height(x1,y1);
        q=Sample(x,y);double dx=0.,dy=0.;
        if(fy<=fx){dx=h10-h00;dy=h11-h10;}else{dx=h11-h01;dy=h01-h00;}
        q.HeightM=h00+dx*fx+dy*fy;dx/=meshCellM;dy/=meshCellM;
        q.Slope=std::hypot(dx,dy);const double length=std::sqrt(1.+dx*dx+dy*dy);q.NormalX=-dx/length;q.NormalY=-dy/length;q.NormalZ=1./length;
        if(IsRosewaterTerrain(R.Version)){
            const double z00=SurfaceAt(x0,y0).MeshWater,z10=SurfaceAt(x1,y0).MeshWater,z01=SurfaceAt(x0,y1).MeshWater,z11=SurfaceAt(x1,y1).MeshWater;
            q.MeshWaterSurfaceM=q.WaterSurfaceM=fy<=fx?z00+(z10-z00)*fx+(z11-z10)*fy:z00+(z11-z01)*fx+(z01-z00)*fy;
        }
        q.WaterDepthM=std::max(0.,q.WaterSurfaceM-q.HeightM);q.Wet=q.WaterDepthM>.025;q.Channel=q.Channel&&q.Wet;q.Pond=q.Pond&&q.Wet;
        ApplyHabitat(q,x,y);return q;
    }
};
} // namespace WildwoodStudio