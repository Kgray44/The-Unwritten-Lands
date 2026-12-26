#pragma once
#include "StudioTerrain.h"
#include "StudioDuffBeds.h"
#include "../Verdant/Arbor/Litter.h"
#include "../Verdant/Zephyr/GroundContact.h"
#include <vector>

namespace WildwoodStudio::GroundLife
{
// Extra tiny contact debris only; not a replacement for scanned ground art.
// Each exact existing Arbor profile is already authored with footprint/relief
// tolerance and twig fracture geometry. Separate seed stream from all forest IDs.
struct Litter {std::uint64_t Id{};unsigned Code{};double X{},Y{},Z{},NX{},NY{},NZ{1.},Yaw{},Scale{1.};std::uint64_t DriftParent{},DriftCluster{};unsigned DriftKind{};std::uint64_t DuffBedId{};bool operator==(const Litter&)const=default;};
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
        double Spring=0.;
        if constexpr(requires{s.Biome.HanamiFloor;})Spring=Sat(s.Biome.HanamiFloor);
        // Broadleaf blossom woodland retains twig and needle texture, but
        // darker authentic broadleaf litter dominates sheltered cherry
        // pockets. Existing source types and cap remain unchanged.
        const double needle=stick+(.27+.14*(1.-moisture))*(1.-.62*Spring);
        const double leaf=needle+.25+.08*moisture+.24*Spring;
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
// Authored hierarchy child group of actual already-accepted roots, deadwood,
// stones, or trunk heels. Source physical geometry remains authoritative.
struct DriftShelter {std::uint64_t Id;unsigned Kind;double X,Y,Yaw,HalfLength,HalfWidth;};
inline constexpr unsigned DriftTileCap=30,DriftClusterCap=6,DriftClusterMembers=7;
struct DriftPlan {unsigned Requested=0,Accepted=0,Rejected=0;};
template<class S> bool DriftHabitat(const S& h)
{
    return h.Valid&&!h.Wet&&!h.Channel&&h.WaterDepthM<=.001&&h.NormalZ>=.92&&h.Slope<=.40&&
        h.Exposure<=.78&&h.CanopyPotential>=.23&&h.Moisture>=.12;
}
template<class Sampler> double DriftConcavity(double x,double y,const Sampler& sample)
{
    const auto h=sample(x,y);if(!DriftHabitat(h))return -1.;
    double mean=0.;
    for(unsigned j=0;j<8;++j){
        const double a=double(j)*.7853981633974483,dx=.35*std::cos(a),dy=.35*std::sin(a);
        const auto q=sample(x+dx,y+dy);if(!q.Valid||q.Wet||q.Channel||q.WaterDepthM>.001)return -1.;
        mean+=q.HeightM-(h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ);
    }
    return mean/8.;
}
template<class Sampler,class Clear>
DriftPlan AppendDrifts(std::uint64_t seed,int tx,int ty,const Sampler& sample,const Clear& clear,
    const std::vector<DriftShelter>& shelters,std::vector<Litter>& items)
{
    DriftPlan result;
    // All ordinary persistent contact positions and order are immutable.
    struct Center {std::uint64_t Parent,Id;unsigned Kind;double X,Y,Yaw,Priority;};
    std::vector<Center> centers;
    const double minX=double(tx)*16.,minY=double(ty)*16.,maxX=minX+16.,maxY=minY+16.;
    constexpr double Margin=.75;
    for(const auto& parent:shelters){
        if(!parent.Id||parent.Kind<1||parent.Kind>3||!std::isfinite(parent.X+parent.Y+parent.Yaw+parent.HalfLength+parent.HalfWidth)||
            parent.HalfLength<=0.||parent.HalfWidth<=0.||parent.HalfLength>7.||parent.HalfWidth>7.)continue;
        const double co=std::cos(parent.Yaw),si=std::sin(parent.Yaw);
        for(unsigned n=0;n<6;++n){
            const auto key=Mix64(seed^parent.Id^Mix64(UINT64_C(0x13ddcc100)+n));
            const auto u=[&](unsigned salt){return double(Mix64(key^salt)>>11)*(1./9007199254740992.);};
            // Favor short strips alongside long wood, on either side of
            // its *actual* footprint; round trunks/rocks host partial arcs.
            const double side=n%2?1.:-1.,along=(.18+.70*u(1))*(n<3?-1.:1.)*parent.HalfLength;
            const double across=side*(parent.HalfWidth+.20+.31*u(2));
            const double x=parent.X+co*along-si*across,y=parent.Y+si*along+co*across;
            if(x<minX+Margin||x>maxX-Margin||y<minY+Margin||y>maxY-Margin)continue;
            const auto h=sample(x,y);if(!DriftHabitat(h)||!clear(x,y,.34))continue;
            // Favour retention in actual subtle concavity and the lower
            // lee side without tying static ground to instantaneous wind.
            const double concavity=DriftConcavity(x,y,sample);if(concavity<-.025)continue;
            const double nearer=sample(parent.X,parent.Y).HeightM;
            const double down=Sat(.5+2.*(nearer-h.HeightM));
            const double patch=.5+.5*Noise(seed,x,y,3.4,UINT64_C(0x13ddcc101));
            if(u(3)>.22+.48*patch+.18*down)continue;
            centers.push_back({parent.Id,Mix64(key^0x13ddcc102ull),parent.Kind,x,y,parent.Yaw,
                .32*h.CanopyPotential+.18*(1.-h.Exposure)+.28*down+.18*patch+std::clamp(concavity*10.,-.15,.25)});
        }
    }
    std::sort(centers.begin(),centers.end(),[](const Center&a,const Center&b){return a.Priority!=b.Priority?a.Priority>b.Priority:a.Id<b.Id;});
    std::vector<Center> admitted;
    for(const auto& c:centers){
        if(admitted.size()>=DriftClusterCap||result.Accepted>=DriftTileCap||items.size()>=TileCap)break;
        bool duplicate=false;for(const auto& prior:admitted)if(prior.Id==c.Id||std::hypot(prior.X-c.X,prior.Y-c.Y)<.65){duplicate=true;break;}
        if(duplicate)continue;
        unsigned children=0;
        for(unsigned n=0;n<DriftClusterMembers;++n){
            const auto key=Mix64(c.Id^Mix64(UINT64_C(0x13ddcc103)+n));
            const auto u=[&](unsigned salt){return double(Mix64(key^salt)>>11)*(1./9007199254740992.);};
            const double angle=6.283185307179586*u(4),radius=.31*std::sqrt(u(5));
            const double px=c.X+radius*std::cos(angle),py=c.Y+radius*std::sin(angle);
            const auto h=sample(px,py);if(!DriftHabitat(h))continue;
            // Leaves/needle casts dominate each parent cluster. Sparse
            // true forked twigs and curled bark retain mechanical contact.
            const double kind=u(6);const unsigned code=kind<.48?404u:kind<.82?405u:kind<.91?409u:407u;
            const auto* form=Verdant::Arbor::Litter::Find(code);if(!form||h.Slope>form->MaxGrade)continue;
            const double scale=std::lerp(form->MinScale,form->MaxScale,u(7)),heel=form->RadiusM*scale;
            ++result.Requested;
            bool fits=clear(px,py,heel);
            for(unsigned j=0;j<8;++j){
                const double a=double(j)*.7853981633974483,dx=heel*std::cos(a),dy=heel*std::sin(a);
                const auto q=sample(px+dx,py+dy);const double plane=h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ;
                if(!DriftHabitat(q)||std::abs(q.HeightM-plane)>form->ReliefM*scale+.002){fits=false;break;}
            }
            for(const auto& prior:items){
                const auto* old=Verdant::Arbor::Litter::Find(prior.Code);
                const double keep=old?old->RadiusM*prior.Scale+heel:heel;
                if(std::hypot(px-prior.X,py-prior.Y)<keep+.008){fits=false;break;}
            }
            if(!fits||result.Accepted>=DriftTileCap||items.size()>=TileCap){++result.Rejected;continue;}
            // Orientation loosely follows the real parent edge with variation.
            const double yaw=c.Yaw+3.141592653589793*(n%2)+1.1*(u(8)-.5);
            const auto id=Mix64(key^UINT64_C(0x13ddcc104));if(!id){++result.Rejected;continue;}
            bool duplicateId=false;for(const auto& prior:items)if(prior.Id==id){duplicateId=true;break;}
            if(duplicateId){++result.Rejected;continue;}
            items.push_back({id,code,px,py,h.HeightM,h.NormalX,h.NormalY,h.NormalZ,yaw,scale,c.Parent,c.Id,c.Kind});
            ++result.Accepted;++children;
        }
        if(children)admitted.push_back(c);
    }
    return result;
}
// Separate near-only authored leaf relief, no replacement of ordinary contact items.
inline constexpr unsigned DuffTileCap=144,DuffClusterCap=12,DuffMembers=18;
inline constexpr unsigned DuffCodes[]={401,402,403,406,410};
template<class Sample,class Clear>
unsigned AppendDuffBeds(std::uint64_t seed,int tx,int ty,const Sample& sample,const Clear& clear,std::vector<Litter>& items,bool BroadleafPrior=false)
{
    struct Bed{double X,Y,Weight;std::uint64_t Id;};
    std::vector<Bed> beds;
    for(int y=0;y<8;++y)for(int x=0;x<8;++x){
        const auto ix=std::int64_t(tx)*8+x,iy=std::int64_t(ty)*8+y;
        const auto id=Mix64(seed^Mix64(std::uint64_t(ix)+0xFE74311ull)^Mix64(std::uint64_t(iy)+0x710C35ull));
        const auto u=[&](unsigned k){return double(Mix64(id^k)>>11)/9007199254740992.;};
        const double px=double(ix)*2.+.68+.64*u(1),py=double(iy)*2.+.68+.64*u(2);
        const auto h=sample(px,py);if(!DriftHabitat(h)||!clear(px,py,.24))continue;
        const double m=DuffBeds::Coverage(px,py,h.Moisture,h.CanopyPotential,h.RockPotential,h.Exposure);
        if(m<.38||!id)continue;
        beds.push_back({px,py,m,id});
    }
    std::sort(beds.begin(),beds.end(),[](const Bed&a,const Bed&b){return a.Weight!=b.Weight?a.Weight>b.Weight:a.Id<b.Id;});
    unsigned added=0,active=0;
    for(const auto& bed:beds){
        if(active>=DuffClusterCap||added>=DuffTileCap)break;
        unsigned children=0;
        for(unsigned n=0;n<DuffMembers&&added<DuffTileCap;++n){
            const auto id=Mix64(bed.Id^Mix64(0xCF1569ull+n));if(!id)continue;
            const auto u=[&](unsigned k){return double(Mix64(id^k)>>11)/9007199254740992.;};
            const double a=u(1)*6.283185307179586,d=.56*std::sqrt(u(2));
            const double x=bed.X+d*std::cos(a),y=bed.Y+d*std::sin(a);
            const auto h=sample(x,y);if(!DriftHabitat(h)||DuffBeds::Coverage(x,y,h.Moisture,h.CanopyPotential,h.RockPotential,h.Exposure)<.30)continue;
            const double k=u(3);const unsigned code=BroadleafPrior?(k<.32?401u:k<.55?402u:k<.90?403u:410u):(k<.29?401u:k<.48?402u:k<.76?403u:k<.94?406u:410u);
            const auto* form=Verdant::Arbor::Litter::Find(code);
            if(!form||h.Slope>form->MaxGrade)continue;
            const double scale=std::lerp(form->MinScale,form->MaxScale,u(4)),heel=form->RadiusM*scale;
            if(x-heel<double(tx)*16.||x+heel>double(tx+1)*16.||y-heel<double(ty)*16.||y+heel>double(ty+1)*16.||!clear(x,y,heel))continue;
            bool fit=true;
            for(unsigned j=0;j<8;++j){
                const double angle=double(j)*.7853981633974483,dx=heel*std::cos(angle),dy=heel*std::sin(angle);
                const auto q=sample(x+dx,y+dy);const double z=h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ;
                if(!DriftHabitat(q)||std::abs(q.HeightM-z)>form->ReliefM*scale+.002){fit=false;break;}
            }
            for(const auto& prior:items){
                const auto* old=Verdant::Arbor::Litter::Find(prior.Code);
                if(prior.Id==id||std::hypot(x-prior.X,y-prior.Y)<heel+(old?old->RadiusM*prior.Scale:0.)+.008){fit=false;break;}
            }
            if(!fit)continue;
            items.push_back({id,code,x,y,h.HeightM,h.NormalX,h.NormalY,h.NormalZ,u(5)*6.283185307179586,scale,0,0,0,bed.Id});
            ++added;++children;
        }
        if(children)++active;
    }
    return added;
}
// Pure preparation used by both ordinary synchronous and immutable worker paths.
struct PreparedLitter
{
    std::vector<Litter> Items;
    DriftPlan Drift;
    std::size_t OrdinaryPlanned=0;
    unsigned DuffPlanned=0;
};
template<class Sample,class Clear,class DuffClear>
PreparedLitter PrepareLitter(std::uint64_t seed,int tx,int ty,bool drifts,bool duff,bool broadleaf,const Sample& query,const Clear& clear,const std::vector<DriftShelter>& shelters,const DuffClear& clearDuff)
{
    PreparedLitter result;
    result.Items=Plan(seed,tx,ty,query,clear);
    result.Drift=drifts?AppendDrifts(seed,tx,ty,query,clear,shelters,result.Items):DriftPlan{};
    result.OrdinaryPlanned=result.Items.size();
    result.DuffPlanned=duff?AppendDuffBeds(seed,tx,ty,query,clearDuff,result.Items,broadleaf):0;
    return result;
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
