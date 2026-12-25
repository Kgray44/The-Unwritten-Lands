#pragma once
#include "ForestArt.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>
namespace WildwoodStudio {
struct ArrivalPlan {
    bool Valid=false,Scenic=false;
    double X=0.,Y=0.,Height=0.,YawDegrees=0.,Score=-std::numeric_limits<double>::infinity();
    int MatureNear=0,MatureAhead=0,RootedAhead=0,SpeciesAhead=0;
};
// Uses the real terrain triangle sampler and actual deterministic forest art plan.
// Art counts are planned geometric context, not a rendered canopy-coverage claim.
// The real native spawn capsule and walking route remain independent gates.
template<class Sampler>
ArrivalPlan RankStudioArrival(std::uint64_t seed,const Sampler& sample,const ForestArt::CrownMetrics& crowns,int reach=176,bool mapped=false)
{
    using namespace ForestArt;
    struct Point {double X,Y,H,Rank;};std::vector<Point> possible;
    for(int y=-reach;y<=reach;y+=4)for(int x=-reach;x<=reach;x+=4){
        const Site s=sample(x,y);
        if(!s.Valid||s.Wet||s.Channel||s.WaterDepthM>.001||s.NormalZ<.92||s.HeightM<2.||s.DrainageDistanceM<5.)continue;
        bool safe=true;
        for(const auto off:{std::array<int,2>{1,0},std::array<int,2>{-1,0},std::array<int,2>{0,1},std::array<int,2>{0,-1}}){
            const Site q=sample(x+off[0],y+off[1]);
            if(!q.Valid||q.WaterDepthM>.001||q.NormalZ<.9||std::abs(q.HeightM-s.HeightM)>.45)safe=false;
        }
        if(!safe)continue;
        double around=0.;for(const auto off:{std::array<int,2>{8,0},std::array<int,2>{-8,0},std::array<int,2>{0,8},std::array<int,2>{0,-8}})around+=sample(x+off[0],y+off[1]).CanopyPotential;
        const double rank=2.2*s.CanopyPotential+around*.30+.70*s.FernPotential+.27*s.Moisture-.30*s.Exposure-.18*s.Slope;
        possible.push_back({double(x),double(y),s.HeightM,rank});
    }
    std::sort(possible.begin(),possible.end(),[](const Point&a,const Point&b){if(a.Rank!=b.Rank)return a.Rank>b.Rank;if(a.Y!=b.Y)return a.Y<b.Y;return a.X<b.X;});
    std::vector<Point> trial;
    for(const auto& p:possible){
        if(std::any_of(trial.begin(),trial.end(),[&](const Point& q){return std::hypot(p.X-q.X,p.Y-q.Y)<12.;}))continue;
        trial.push_back(p);if(trial.size()==24)break;
    }
    ArrivalPlan best;
    for(const auto& p:trial){
        const auto Clear=[&](const Placement& art){return std::hypot(art.X-p.X,art.Y-p.Y)>2.+art.HeelRadiusM;};
        std::vector<Placement> all;
        const int tx=int(std::floor(p.X/TileM)),ty=int(std::floor(p.Y/TileM));
        for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){
            // Preserve scenic launch ranking from the canonical macro art; the
            // new nonblocking low layer must not relocate an existing arrival.
            const auto plan=PlanTile(seed,tx+dx,ty+dy,sample,Clear,&crowns,false,true,false,mapped);
            for(const auto& a:plan.Items)if(std::hypot(a.X-p.X,a.Y-p.Y)<36.)all.push_back(a);
        }
        for(int h=0;h<16;++h){
            const double yaw=2.*Pi*h/16.,fx=std::cos(yaw),fy=std::sin(yaw);
            bool safe=true;
            for(double d:{1.5,3.,5.,8.}){const Site q=sample(p.X+d*fx,p.Y+d*fy);if(!q.Valid||q.Wet||q.WaterDepthM>.001||q.NormalZ<.84||std::abs(q.HeightM-p.H)>d*.55+.2)safe=false;}
            if(!safe)continue;
            int near=0,ahead=0,rooted=0;bool spruce=false,aspen=false;
            for(const auto& a:all){
                const double dx=a.X-p.X,dy=a.Y-p.Y,d=std::hypot(dx,dy),forward=dx*fx+dy*fy,lateral=std::abs(dx*fy-dy*fx);
                if(d<.001)continue;
                if((a.Interaction==Contact::Trunk||a.Interaction==Contact::Obstacle)&&forward>0.&&forward<8.&&lateral<a.HeelRadiusM+.55){safe=false;break;}
                if(Mature(a.Kind)&&d<18.)++near;
                if(Mature(a.Kind)&&d<32.&&forward/d>.58){++ahead;spruce|=a.Kind==Role::Spruce;aspen|=a.Kind==Role::Aspen;}
                if(Rooted(a.Kind)&&d<12.&&forward/d>.35)++rooted;
            }
            if(!safe)continue;
            const int species=int(spruce)+int(aspen);
            const bool scenic=near>=5&&ahead>=5&&rooted>=6&&species==2;
            const double score=p.Rank+.25*near+.44*ahead+.075*std::min(rooted,40)+.7*species;
            if(!best.Valid||(scenic&&!best.Scenic)||(scenic==best.Scenic&&score>best.Score))best={true,scenic,p.X,p.Y,p.H,yaw*180./Pi,score,near,ahead,rooted,species};
        }
    }
    // Do not turn absent scenery into a fake qualification. The natural safe
    // fallback permits a future native scenery repair without invalid terrain.
    if(!best.Valid&&!possible.empty()){const auto& p=possible.front();best.Valid=true;best.X=p.X;best.Y=p.Y;best.Height=p.H;best.Score=p.Rank;}
    return best;
}
}
