#include "Verdant/Terra/Corries.h"
#include "CragProof.h"

using River=TerrainCheck::River;
namespace G=V::Corries;
struct Vec {double X,Y,Z;};

// A fixed detached eye for comparative inspection only. Take all
// exact intersections with the X,Y,X+Y edge families. These rays run
// north of the creek. Measure the solid horizon, excluding vegetation.
static auto Crest(const V::World& w,Vec eye,double lean,bool north)
{
    const double dx=north?-lean:1.,dy=north?1.:lean;
    double slope=-100.;
    Vec top{};
    for (auto [a,d]:{std::pair{eye.X,dx},std::pair{eye.Y,dy},std::pair{eye.X+eye.Y,dx+dy}})
    {
        if (d==0.) continue;
        const int sign=d<0.?-1:1;
        const double first=d>0.?std::floor(a/4.)+1.:std::ceil(a/4.)-1.;
        for (double edge=4.*first;;edge+=4.*sign)
        {
            const double t=(edge-a)/d;
            const double x=eye.X+t*dx,y=eye.Y+t*dy;
            if (std::max(std::abs(x),std::abs(y))>=V::Half) break;
            const auto sample=w.At(x,y);
            assert(sample && sample->ChannelM>12.);
            const double z=sample->ElevationM;
            if (z>0. && z>eye.Z+t*slope)
            {
                slope=(z-eye.Z)/t;
                top={x,y,z};
            }
        }
    }
    assert(slope>-.5);
    return std::pair{slope,top};
}

static void Matched(const V::World& parent,const V::World& w,double x,double y,bool north)
{
    const double a=parent.At(x,y)->ElevationM,b=w.At(x,y)->ElevationM;
    const Vec eye{x,y,1.72+std::max(a,b)};
    assert(std::abs(a-b)<.01);
    const auto [up,peak]=Crest(w,eye,0.,north);
    const double pitch=north?std::atan(up)*180./std::numbers::pi-16.:0.;
    // Report unpitched elevations as angles. Do not label a detached
    // inspection eye as a match for a ground-relative gameplay camera.
    int count=0,significant=0,tops=0;
    double sum=0.,low=90.,high=-90.,largest=0.;
    for (int i=north?-480:24;i<=480;i+=4)
    {
        const auto [r,p]=Crest(parent,eye,i/640.,north);
        const auto [s,q]=Crest(w,eye,i/640.,north);
        const double norm=std::hypot(1.,i/640.);
        auto angle=[norm](double z){return std::atan(z/norm)*180./std::numbers::pi;};
        const double gain=std::abs(angle(s)-angle(r));
        largest=std::max(gain,largest);
        low=std::min(low,angle(s));high=std::max(high,angle(s));
        significant+=gain>2.;
        tops+=std::hypot(p.X-q.X,p.Y-q.Y)>4.;
        sum+=gain;
        ++count;
    }
    if (north) assert(significant>=190 && largest>8. && tops>190);
    std::printf("eye %.4f %.4f %.5f clear=%.4f/%.4f yaw=%d pitch=%.5f peak=%.3f %.3f %.3f "
        "range=%.3f..%.3f deltaMean/Max=%.3f/%.3f over2=%d/%d shifted=%d\n",
        x,y,eye.Z,eye.Z-a,eye.Z-b,north?90:0,pitch,peak.X,peak.Y,peak.Z,low,high,sum/count,largest,significant,count,tops);
}

struct Bound {Vec P;double R;};
static std::vector<Bound> Rims(const V::World& w,const River& fit)
{
    int near=0;
    double low=100.;
    std::vector<Bound> rocks;
    const auto height=[&](int k){return w.HeightCm(k);};
    for(int j=-93;j<93;++j)
    for(int i=-93;i<93;++i)
    {
        Coast::StoneSite s;
        if (!Coast::BoulderAt(w.Field,i,j,true,height,s) || !V::BoulderSupported(8,s,height)) continue;
        const auto bed=[&](double x,double y){return fit.Ground(w,x,y);};
        rocks.push_back({{s.X,s.Y,bed(s.X,s.Y)-.15*s.Scale},std::hypot(1.125*s.Scale,.911*s.ScaleY,.972*s.ScaleZ)});
        for(int k=0;k<fit.Course.Count;++k)
        {
            const auto& a=fit.Course.Path[k];
            if(std::hypot(s.X-a.X,s.Y-a.Y)>14.) continue;
            ++near;
            low=std::min(low,SupportedRim(s,.25,bed));
            break;
        }
    }
    std::printf("near=%d supported=%zu min rim burial %.6f\n",near,rocks.size(),low);
    assert(near>0 && low>.015);
    return rocks;
}

// Over a transition triangle both bed and stage are linear. Check
// the upper envelope of the two. The uncut floor may be higher only
// outside the exact fitted owner cells.
static double Surface(const V::World& w,const River& fit,double x,double y)
{
    const auto t=Coast::RillFace(4.*x,4.*y);
    const auto a=fit.Nodes.find({t.X,t.Y});
    const auto b=fit.Nodes.find({t.X+t.Step,t.Y});
    const auto c=fit.Nodes.find({t.X,t.Y+t.Step});
    const double ground=fit.Ground(w,x,y);
    if (a==fit.Nodes.end() || b==fit.Nodes.end() || c==fit.Nodes.end()) return ground;
    const auto stage=[](const auto& p){return .01*double(float(100.*(p.Bed+p.Depth)));};
    return std::max(ground,t.At(stage(a->second),stage(b->second),stage(c->second)));
}

static bool Visible(const V::World& w,const River& fit,const std::vector<Bound>& rocks,Vec eye,Vec p)
{
    if(p.Z<Surface(w,fit,p.X,p.Y)+.015) return false;
    const double u=p.X-eye.X,v=p.Y-eye.Y,h=p.Z-eye.Z;
    for(auto [a,b]:{std::pair{eye.X,p.X},std::pair{eye.Y,p.Y},std::pair{eye.X+eye.Y,p.X+p.Y}})
    {
        if (a==b) continue;
        for (double line=std::floor(4.*std::min(a,b))+1.;line<4.*std::max(a,b);++line)
        {
            const double t=(.25*line-a)/(b-a);
            if (eye.Z+t*h<Surface(w,fit,eye.X+t*u,eye.Y+t*v)+.015) return false;
        }
    }
    for(auto [s,r]:rocks)
    {
        const double dx=s.X-eye.X,dy=s.Y-eye.Y,dz=s.Z-eye.Z;
        const double t=std::clamp((dx*u+dy*v+dz*h)/(u*u+v*v+h*h),0.,1.);
        if (std::hypot(dx,dy)<r+.44 || std::hypot(dx-u*t,dy-v*t,dz-h*t)<r+.1) return false;
    }
    return true;
}

// Require both banks plus the stage in one dry, rock-clear sightline.
static void Bank(const V::World& w,const River& fit,const std::vector<Bound>& rocks)
{
    const auto& r=fit.Course;
    double best=0.;
    int index=-1;
    Vec eye{},focus{};
    for(int i=10;i+10<fit.Mouth;++i)
    {
        const auto& c=r.Path[i];
        const double width=r.Width[i];
        if(c.Z<2. || width<1.15) continue;
        const double dx=r.Path[i+1].X-r.Path[i-1].X,dy=r.Path[i+1].Y-r.Path[i-1].Y;
        const double inv=1./std::hypot(dx,dy);
        auto side=[&](double d,double along){
            const double x=c.X+(along*dx-d*dy)*inv,y=c.Y+(along*dy+d*dx)*inv;
            return Vec{x,y,fit.Ground(w,x,y)};};
        for(int s:{1,-1})
        {
            auto near=side(s*(width+.64),0.),far=side(-s*(width+.64),0.);
            auto e=side(s*(width+4.),-3.);
            if(e.Z<c.Z+.58) continue;
            bool clear=true;
            for (int j=-1;j<=1;++j)
            for (int n=-1;n<=1;++n)
            {
                const double x=e.X+.4*n,y=e.Y+.4*j;
                const double floor=fit.Ground(w,x,y);
                if (std::abs(floor-e.Z)>.24 || Surface(w,fit,x,y)>floor) clear=false;
            }
            if (!clear) continue;
            const Vec p{c.X,c.Y,c.Z+.06};
            near.Z+=.055;far.Z+=.055;
            if (std::min(near.Z,far.Z)<p.Z) continue;
            e.Z+=1.72;
            if (!Visible(w,fit,rocks,e,near) || !Visible(w,fit,rocks,e,far) || !Visible(w,fit,rocks,e,p)) continue;
            const double score=std::abs(r.Turn[i])*12.+r.Apron[i]+std::abs(near.Z-far.Z);
            if (score>best) {best=score;eye=e;focus=p;index=i;}
        }
    }
    assert(index>=0);
    const double x=focus.X-eye.X,y=focus.Y-eye.Y;
    std::printf("bank %d width=%.5f apron=%.5f turn=%.5f eye=%.6f %.6f %.6f yaw=%.6f pitch=%.6f focus=%.5f %.5f %.5f\n",
        index,r.Width[index],r.Apron[index],r.Turn[index],eye.X,eye.Y,eye.Z,
        std::atan2(y,x)*180./std::numbers::pi,std::atan2(focus.Z-eye.Z,std::hypot(x,y))*180./std::numbers::pi,
        focus.X,focus.Y,focus.Z);
}
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{232,512.,84.};
    const auto w=G::Generate(f),base=V::Drumlins::Generate(f);
    River fit(w);
    assert(G::Inspect(f,8,w,fit.Course,fit.Budget));
    fit.Stock(w);
    const auto rocks=Rims(w,fit);
    Bank(w,fit,rocks);
    for (double x:{17.,32.,43.5}) Matched(base,w,x,0.,false);
    Matched(base,w,47.718,3.463,true);
}
