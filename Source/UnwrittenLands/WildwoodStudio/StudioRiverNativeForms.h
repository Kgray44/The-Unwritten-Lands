#pragma once
// Asset bounds are measured native source envelopes, not actual occupied surface or collision.
// No source package paths or binary assets in the public portable planner.
#include "StudioRiverSuccession.h"
namespace WildwoodStudio::RiverSuccession {
enum class Form : unsigned { GravelSheet,LowStoneAggregate,ReliefStoneAggregate,MajorLandform,RiparianTree,GrassTuft,FlowerStem,ReferenceOnly };
struct NativeEnvelope {double SpanXM=0.,SpanYM=0.,HeightM=0.;bool VerifiedBounds=false;};
inline bool ReferenceEnvelope(Form f,const NativeEnvelope& m){
    if(!m.VerifiedBounds||!std::isfinite(m.SpanXM+m.SpanYM+m.HeightM)||m.SpanXM<=0.||m.SpanYM<=0.||m.HeightM<=0.)return false;
    const double span=std::max(m.SpanXM,m.SpanYM),width=std::min(m.SpanXM,m.SpanYM);
    // Actual source forms span 2--3m gravel, 1--5m "small" aggregate,
    // 3--7.4m mids and one 12.48m large rock. Never treat these as loose pebbles.
    switch(f){
        case Form::GravelSheet:return span>=1.7&&span<=3.1&&width>=1.5&&m.HeightM<=.11;
        case Form::LowStoneAggregate:return span>=1.2&&span<=5.&&m.HeightM>=.11&&m.HeightM<=.50;
        case Form::ReliefStoneAggregate:return span>=2.2&&span<=7.5&&m.HeightM>=.23&&m.HeightM<=1.65;
        case Form::MajorLandform:return span>=7.5&&span<=13.&&m.HeightM>=1.5&&m.HeightM<=2.;
        case Form::RiparianTree:return m.HeightM>=1.0&&m.HeightM<=8.0;
        case Form::GrassTuft:return span>=.60&&span<=.80&&m.HeightM>=.45&&m.HeightM<=.56;
        case Form::FlowerStem:return span<=.14&&m.HeightM>=.18&&m.HeightM<=.35;
        default:return false;
    }
}
struct DryFormOpportunity {double Gravel=0.,LowStone=0.,ReliefStone=0.,Grass=0.,Flower=0.,Tree=0.;};
inline DryFormOpportunity DryBankOpportunity(const Context& c,double colony,double gap){
    DryFormOpportunity v;
    if(!c.Valid||c.Wet||c.Channel||c.Depth>.001||c.Slope>.40)return v;
    const auto h=Classify(c);const auto w=Opportunities(c,colony,gap);
    v.Gravel=w.Gravel;v.LowStone=w.Coarse;
    // Only dry exterior support for substantial relief. No wet rock,
    // major landform, or waterfall geometry in the initial visual trial.
    if(h==Habitat::OutsideBank||h==Habitat::OldDrainage)v.ReliefStone=w.Coarse*.40;
    // Separate vegetation response curves: light-loving grass, smaller flowering
    // stems at a partly sheltered bank, and distinct sparse riparian tree forms.
    const double open=1.-Ramp(.25,.78,c.Canopy);
    v.Grass=w.SmallPlant*open*Ramp(.20,.65,c.Exposure);
    v.Flower=w.SmallPlant*Ramp(.12,.42,c.Exposure)*(1.-Ramp(.65,.90,c.Exposure))*(1.-Ramp(.55,.87,c.Canopy));
    v.Tree=w.Tree*Ramp(.25,.70,c.Moisture);
    return v;
}
// Occupied columns come from actual source vertex/triangle intersections, not
// reference bounds. Column samples must be on the actual native mesh.
struct OccupiedColumn {double X=0.,Y=0.,Lower=0.,Upper=0.;};
struct RockSeat {bool Valid=false;double Z=0.,MaxRootGap=0.,MaxBurial=0.;unsigned Exposed=0;};
template<class PhysicalSample,class Clear> RockSeat SeatDryScan(const NativeEnvelope&m,Form f,const std::vector<OccupiedColumn>& cols,double x,double y,double yaw,const PhysicalSample&sample,const Clear&clear){
    RockSeat out;
    if(!ReferenceEnvelope(f,m)||!std::isfinite(x+y+yaw)||cols.size()<12||cols.size()>512)return out;
    if(f!=Form::GravelSheet&&f!=Form::LowStoneAggregate&&f!=Form::ReliefStoneAggregate)return out;
    const double co=std::cos(yaw),si=std::sin(yaw);
    // A scanned low-relief gravel sheet cannot project far above the real floor.
    // All true lower columns must lie at or below ground except <= 1cm tolerance.
    const double gap=.010,burial=f==Form::GravelSheet?.045:f==Form::LowStoneAggregate?.12:.22;
    double maxSeat=1.e9,minSeat=-1.e9;std::vector<double>ground;ground.reserve(cols.size());
    for(const auto&p:cols){
      if(!std::isfinite(p.X+p.Y+p.Lower+p.Upper)||p.Upper<=p.Lower)return out;
      const double X=x+co*p.X-si*p.Y,Y=y+si*p.X+co*p.Y;const auto q=sample(X,Y);
      if(!q.Valid||q.Wet||q.Channel||q.DepthM>.001||q.NZ<=.02||std::hypot(q.NX,q.NY)/q.NZ>.40||!clear(X,Y))return out;
      const double z=q.HeightM-p.Lower;minSeat=std::max(minSeat,z-burial);maxSeat=std::min(maxSeat,z+gap);ground.push_back(q.HeightM);
    }
    if(minSeat>maxSeat)return out;
    // Keep the lower-surface placement inside the independently measured
    // support interval. Do not squash or stretch the source to fit.
    out.Z=maxSeat-gap;
    if(out.Z<minSeat)out.Z=minSeat;
    for(std::size_t i=0;i<cols.size();++i){
      const double d=out.Z+cols[i].Lower-ground[i];
      out.MaxRootGap=std::max(out.MaxRootGap,d);out.MaxBurial=std::max(out.MaxBurial,-d);
      if(out.Z+cols[i].Upper-ground[i]>.012)++out.Exposed;
    }
    // At least half of genuinely occupied columns retain measurable relief.
    if(out.Exposed*2<cols.size()||out.MaxRootGap>gap+1.e-8||out.MaxBurial>burial+1.e-8)return RockSeat{};
    out.Valid=true;return out;
}
}
