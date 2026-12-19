#pragma once
#include "Shore.h"
#include <numbers>

namespace Terra::Valley::Storm
{
// A former high-water beach above the present intertidal mesh. No
// runtime tides, active swash, erosion tick or alternate water query.
inline constexpr Coast::U32 Producer=0x5453010eu;
inline constexpr Coast::U32 Signature=0x4a250c54u;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return version==Recipe && f.Seed==204 && f.Radius==Half && f.Relief==84. &&
        producer==Producer && digest==Signature;
}
inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                            const Coast::Rill& r,const Coast::Discharge& q)
{
    if (!Matches(f,version,w.Producer,w.Digest)) return {};
    return Crags::Check::Aligned(Signature,f,version,w,r,q);
}

namespace RF=Crags::Rockfall;

// Centimetres of transported layer per 4 m node. These three classes
// are sediment fractions, never placement instructions or individual
// rocks. Existing material and habitat still read the standard fields.
struct Bed
{
    int Cobble=0,Shingle=0,Sand=0;
    int Depth() const {return Cobble+Shingle+Sand;}
};
struct Deposit
{
    double CobbleM,ShingleM,SandM;
};

struct Survey
{
    std::vector<Bed> Laid;
    Bed Source;
    int Cut=0;
    int Berm=0;

    // Additional retained storm layer only. Signed half-open island XY,
    // same triangles as the parent stock floor. No overlay or live state.
    std::optional<Deposit> At(const World& w,double x,double y) const
    {
        if (!Matches(w.Field,Recipe,w.Producer,w.Digest) || !w.Valid() || Laid.size()!=Count ||
            !(x>=-Half && y>=-Half && x<Half && y<Half)) return {};
        const auto t=Coast::RillFace(x/Step,y/Step);
        const int a=Index(128+t.X,128+t.Y),b=a+t.Step,c=a+Width*t.Step;
        const auto read=[&](int Bed::*p){
            return .01*t.At(Laid[a].*p,Laid[b].*p,Laid[c].*p);};
        return Deposit{read(&Bed::Cobble),read(&Bed::Shingle),read(&Bed::Sand)};
    }
};

namespace Beach
{
struct Wind
{
    double Energy=0.,X=0.,Y=0.,Crest=0.,Coarse=0.;
};

// A ray follows the actual 4 m triangles. Integer twelfths include all
// X, Y and X+Y crossings for the sixteen headings, including oblique
// diagonals. Stop at the first blocking crest or returning dry headland.
inline double WaterRun(const World& w,int k,int dx,int dy)
{
    if (std::max(std::abs(dx),std::abs(dy))!=2) return 0.;
    const double step=std::hypot(dx,dy)/3.;
    const int z=w.Nodes[k].Cm*12;
    int previous=z,at=0;
    double first=-1.;
    for(int t=1;t<=312;++t)
    {
        const int u=t*dx,v=t*dy;
        if ((!dx || u%12) && (!dy || v%12) && (dx+dy==0 || (u+v)%12)) continue;
        const int x=(k%Width)*12+u,y=(k/Width)*12+v;
        if(x<0 || y<0 || x>=(Width-1)*12 || y>=(Width-1)*12) break;
        const int a=Index(x/12,y/12);
        const int i=x%12,j=y%12;
        const int h=std::abs(12-i-j)*w.Nodes[i+j>12?a+1+Width:a].Cm+
            std::min(i,12-j)*w.Nodes[a+1].Cm+std::min(j,12-i)*w.Nodes[a+Width].Cm;
        if ((previous>0)!=(h>0))
        {
            const double point=step*(at+(t-at)*double(previous)/(previous-h));
            if (first>=0.) return Coast::Ramp(5.,128.,point-first)*(1.-Coast::Ramp(17.,62.,first));
            first=point;
        }
        if (first<0. && (h>z+12*65 || step*t>62.)) return 0.;
        if (first>=0. && step*t>=first+128.) break;
        at=t;
        previous=h;
    }
    // As on the Coast sea mesh, open water continues past the outer ring.
    return first<0.?0.:1.-Coast::Ramp(17.,62.,first);
}

// Estimate incident direction from uninterrupted water upwind. Island
// shelter is evaluated along complete sea runs, including the far arm of
// each cove. Oblique approach produces alongshore sorting on either side.
inline Wind Incident(const World& w,int k,double east,double north)
{
    using Coast::Ramp;
    double sum=0.,ux=0.,uy=0.,open=0.;
    constexpr int dirs[][2]={{2,0},{2,1},{2,2},{1,2},{0,2},{-1,2},{-2,2},{-2,1}};
    for (const auto& d:dirs)
    for (int sign:{1,-1})
    {
        const double n=std::hypot(double(d[0]),double(d[1]));
        const double x=sign*d[0]/n,y=sign*d[1]/n;
        const double aim=.27+.73*Ramp(-.67,.97,x*east+y*north);
        const double beam=WaterRun(w,k,sign*d[0],sign*d[1]);
        open+=beam;
        ux+=aim*beam*x;
        uy+=aim*beam*y;
        sum+=aim*beam;
    }
    const double norm=std::hypot(ux,uy);
    if (norm<.01) return {};
    return {Ramp(.2,4.7,sum),ux/norm,uy/norm,0.,Ramp(1.,6.,open)};
}

inline void Study(const World& w,RF::Land& land,std::vector<Wind>& waves)
{
    using Coast::Ramp;
    const auto& f=w.Field;
    RF::Reserve(w,land,true);
    const double weather=2.*std::numbers::pi*Coast::Unit(f.Seed,0,0,17801);
    const double east=std::cos(weather),north=std::sin(weather);
    for(int k=0;k<Count;++k)
    {
        auto& s=land[k];
        if (s.Locked) continue;
        s.Locked=true;
        const auto& a=w.Nodes[k];
        if (s.Next<0 || a.Cm<=149 || a.Cm>2000 || a.CoastM>52. || a.ChannelM<=64. ||
            std::hypot(X(k),Y(k))<120.) continue;
        bool low=false;
        for(int d:RF::Edges) low|=w.Nodes[k+d].Cm<=130;
        if (low) continue;
        auto& sea=waves[k];
        sea=Incident(w,k,east,north);
        if (sea.Energy<=0.) continue;
        const double x=X(k),y=Y(k),z=.01*a.Cm;
        const auto material=Coast::LandformV3::ExposureAt(f,x,y);
        const double wave=sea.Energy,fetch=sea.Coarse;
        const double split=f.Noise(x,y,20.,17802);
        const double inlet=f.Noise(x+7.*split,y,48.,17803);
        const double weak=1.-Ramp(.03,.49,std::abs(inlet+.17*split-.12));
        const double catchment=Ramp(4.,10.,std::log2(double(a.AreaM2)));
        const double resistance=.63*a.Hardness+.37*material.Rock;
        // Tilt the runup shelf by exposure. A short, steep foreshore
        // meets a broad lee slope. Weaker, drained gaps interrupt the lip.
        const double rim=2.12+1.41*wave+.47*inlet+.26*split;
        const double side=z-rim;
        const double crest=1.-Ramp(.04,side<0.?.67:1.61,std::abs(side));
        const double channel=weak*(.6+.4*catchment);
        const double beach=1.-Ramp(.19,.65,s.Grade);
        const double inside=Ramp(64.,84.,a.ChannelM)*Ramp(120.,144.,std::hypot(x,y));
        const double flat=beach*inside*(1.-Ramp(28.,50.,a.CoastM));
        const double severity=Ramp(.04,.78,wave)*(.25+.75*fetch);
        const double coarse=std::clamp(.09+.46*wave+.42*resistance+.19*split,.06,.95);
        sea.Crest=crest*flat*(1.-.93*channel);
        sea.Coarse=coarse;
        const double cove=inside*weak*Ramp(1.65,3.2,z)*(1.-Ramp(6.4,16.,z));
        const double retreat=(.43+1.31*severity)*cove*(1.35-.6*resistance);
        const double shoulder=flat*Ramp(2.,4.,z)*(1.-Ramp(5.,9.,z));
        const double scour=retreat+.71*shoulder*(.21+.79*severity);
        const double capacity=sea.Crest*(.37+.68*wave+.22*fetch);
        const double lowBar=flat*(1.-Ramp(1.55,3.,z))*(1.-.65*wave)*.29;
        const double room=capacity+lowBar;
        const bool sink=room>.045 && (channel<.42 || room>scour);
        if (sink) s.Space=int(std::round(100.*room));
        else s.Loss=int(std::round(100.*std::min(z-1.48,scour)));
        s.Locked=false;
    }
    for (int k=0;k<Count;++k)
    {
        auto& s=land[k];
        if (s.Next<0) continue;
        const int fall=w.Nodes[k].Cm-w.Nodes[s.Next].Cm;
        s.Loss=std::min(s.Loss,int(.83*(fall-1)));
        auto& lower=land[s.Next];
        lower.Space=std::min(lower.Space,fall-1-s.Loss);
    }
    // Tighten the remaining capacity against every incident sector.
    for(int k=0;k<Count;++k)
    {
        auto& s=land[k];
        if (!s.Space) continue;
        int low=0,high=s.Space;
        while (low<high)
        {
            const int candidate=(low+high+1)/2;
            if (Till::Drift::Supported(w,land,k,candidate)) low=candidate;
            else high=candidate-1;
        }
        s.Space=low;
    }
}

// Allocate from short to long runout. Every hop follows an actual
// triangle edge. Never hop over dry divides or the protected waterline.
// A former storm uprush can only climb within a finite head allowance.
inline void Transport(const World& w,RF::Land& land,const std::vector<Wind>& waves,Survey& result)
{
    std::vector<int> sources;
    for(int k=0;k<Count;++k) if (land[k].Loss>=2) sources.push_back(k);
    std::sort(sources.begin(),sources.end(),[&](int a,int b){
        if (land[a].Loss!=land[b].Loss) return land[a].Loss>land[b].Loss;
        return a<b;});
    for (int grade:{0,1,2})
    for (int k:sources)
    {
        auto& s=land[k];
        const auto& sea=waves[k];
        const int coarse=int(std::round(s.Loss*sea.Coarse));
        const int cobble=int(std::round(coarse*sea.Coarse*.69));
        int left=grade==0?cobble:grade==1?coarse-cobble:s.Loss-coarse;
        if (left<=0) continue;
        const int reach=grade==0?2:grade==1?3:5;
        const int lift=int(65.*sea.Energy);
        const int head=w.Nodes[k].Cm-s.Loss+lift;
        // The radius-five hexagonal neighbourhood has at most 91 nodes.
        std::array<int,91> queue{};
        std::array<bool,121> seen{};
        queue[0]=k;
        int begin=0,end=1;
        seen[60]=true;
        for (int hop=1;hop<=reach && left>0;++hop)
        {
            const int limit=end;
            for (int i=begin;i<limit;++i)
            for (int offset:RF::Edges)
            {
                const int a=queue[i],b=a+offset;
                if (land[b].Locked) continue;
                const int mark=60+(X(b)-X(k))/4+11*((Y(b)-Y(k))/4);
                if (seen[mark]) continue;
                const int top=w.Nodes[b].Cm+land[b].Space;
                if (top>head || top>w.Nodes[a].Cm-land[a].Loss+lift) continue;
                seen[mark]=true;
                queue[end++]=b;
            }
            begin=limit;
            if (end==begin) break;
            const auto prefer=[&](int b)
            {
                const auto& out=waves[b];
                const double dx=X(b)-X(k),dy=Y(b)-Y(k);
                const double wind=-(dx*sea.X+dy*sea.Y)/std::hypot(dx,dy);
                const double sort=grade==2?1.-out.Energy:grade==1?out.Crest:out.Coarse;
                return int(std::round(1000.*(sort+.28*wind+.21*out.Crest)));
            };
            std::sort(queue.begin()+begin,queue.begin()+end,[&](int a,int b){
                const int x=prefer(a),y=prefer(b);
                return x==y?a<b:x>y;});
            for(int i=begin;i<end && left>0;++i)
            {
                const int q=queue[i];
                auto& b=land[q];
                const int cm=std::min(left,b.Space-b.Deposit);
                if(cm<=0) continue;
                auto& layer=result.Laid[q];
                if (grade==0) {layer.Cobble+=cm;result.Source.Cobble+=cm;}
                if (grade==1) {layer.Shingle+=cm;result.Source.Shingle+=cm;}
                if (grade==2) {layer.Sand+=cm;result.Source.Sand+=cm;}
                if (grade!=2) b.Blocks+=cm;
                s.Removed+=cm;
                b.Deposit+=cm;
                result.Cut+=cm;
                if(waves[q].Crest>.3) result.Berm+=cm;
                left-=cm;
            }
        }
    }
}
}

inline World Generate(const Coast::Field& f,Survey* survey=nullptr)
{
    if (survey) *survey={};
    if (f.Seed!=204) return {};
    auto w=Shore::Generate(f);
    if (!w.Valid() || w.Producer!=Shore::Producer) return {};
    RF::Land land(Count);
    Survey out;
    out.Laid.resize(Count);
    {
        std::vector<Beach::Wind> waves(Count);
        Beach::Study(w,land,waves);
        Beach::Transport(w,land,waves,out);
    }
    if (!out.Cut || out.Cut!=out.Source.Depth() || !RF::Rebuild(w,land) || w.Digest!=Signature) return {};
    w.Cost.ScratchBytes+=out.Laid.capacity()*sizeof(Bed);
    w.Producer=Producer;
    if (survey) *survey=std::move(out);
    return w;
}
}
