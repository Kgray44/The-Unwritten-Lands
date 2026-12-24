#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <utility>

namespace Compass::Folio {
struct Point { double X=0.,Y=0.;bool operator==(const Point&)const=default; };
using Stroke=std::vector<Point>;
using Drawing=std::vector<Stroke>;
inline double Unit(double x){return std::isfinite(x)?std::clamp(x,0.,1.):0.;}
inline double Ease(double x){x=Unit(x);return x*x*(3.-2.*x);}
inline double Length(Point a,Point b){return std::hypot(b.X-a.X,b.Y-a.Y);}
inline bool Finite(Point p){return std::isfinite(p.X)&&std::isfinite(p.Y);}

// Progressive ink follows the original arc length. Never scale the entire
// drawing toward an endpoint or use alpha-only fade as a fake draw.
inline Drawing Trace(const Drawing& source,double fraction){
    double total=0.;for(const auto& line:source)for(std::size_t i=1;i<line.size();++i){
        if(!Finite(line[i-1])||!Finite(line[i]))return {};
        total+=Length(line[i-1],line[i]);
    }
    if(!std::isfinite(total)||total<=0.||Unit(fraction)==0.)return {};
    if(Unit(fraction)==1.)return source;
    double remain=total*Unit(fraction);Drawing out;
    for(const auto& line:source){
        if(line.size()<2||remain<=0.)continue;
        Stroke visible{line.front()};
        for(std::size_t i=1;i<line.size();++i){
            const auto a=line[i-1],b=line[i];const double segment=Length(a,b);
            if(segment<=0.)continue;
            if(remain>=segment){visible.push_back(b);remain-=segment;}
            else{
                const auto t=remain/segment;
                visible.push_back({a.X+(b.X-a.X)*t,a.Y+(b.Y-a.Y)*t});remain=0.;break;
            }
        }
        if(visible.size()>1)out.push_back(std::move(visible));
    }
    return out;
}

// Reversible interaction envelope, real time rather than cursor movement.
// Retargeting snapshots current amplitude, preserving position continuity.
class Envelope {
    double From=0.,To=0.,Started=0.,Duration=0.;
public:
    double Value(double now)const{
        if(Duration<=0.)return To;
        return From+(To-From)*Ease((now-Started)/Duration);
    }
    bool Settled(double now)const{return Duration<=0.||now>=Started+Duration;}
    void Retarget(double target,double now,double seconds,bool reduced=false){
        From=Value(now);To=Unit(target);Started=now;
        Duration=reduced||!std::isfinite(seconds)||seconds<=0.||std::abs(From-To)<1.e-9?0.:seconds;
    }
};

struct RollEdges {double Left=0.,Right=0.,Opacity=0.;};
inline RollEdges Opening(double width,double elapsed,bool reduced=false){
    if(!std::isfinite(width)||width<=0.)return {};
    const double progress=reduced?1.:Ease(elapsed/.28);
    const double half=width*.5;
    return {half*(1.-progress),half*(1.+progress),(1.-progress)*.25};
}
}
