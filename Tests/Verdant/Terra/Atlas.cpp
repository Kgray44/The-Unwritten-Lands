#include "CragProof.h"
#include "Verdant/Terra/Till.h"

using R=TerrainCheck::River;
static void Stones(const V::World& w,const R& fit)
{
    int accepted=0,banks=0,unsupported=0;
    double floor=10.;
    const auto z=[&](int k){return w.HeightCm(k);};
    for (int i=-93;i<93;++i)
    for (int j=-93;j<93;++j)
    {
        Coast::StoneSite s;
        if (!Coast::BoulderAt(w.Field,i,j,true,z,s) || !V::BoulderSupported(8,s,z)) continue;
        ++accepted;
        bool near=false;
        for(int n=0;n<fit.Course.Count;++n)
        {
            auto& p=fit.Course.Path[n];
            if (std::hypot(s.X-p.X,s.Y-p.Y)<14.) {near=true; break;}
        }
        if (!near) continue;
        ++banks;
        const auto depth=SupportedRim(s,fit.Course.Pitch,
            [&](double x,double y){return fit.Ground(w,x,y);});
        floor=std::min(floor,depth);
        if(depth<.015)
        {
            ++unsupported;
            std::printf("  %d,%d xy=%.3f/%.3f burial=%.4f\n",i,j,s.X,s.Y,depth);
        }
    }
    assert(unsupported==0 && banks>0);
    std::fprintf(stderr,"%d %08x kept=%d near=%d loss=%d min=%.4f\n",int(w.Field.Seed),w.Digest,accepted,banks,unsupported,floor);
}
// Deterministic uncurated terrain stations. No engine, placement, live
// water or visual judgement here. Report ground and a sight direction
// for Core to check against the actual stand, waves, body and sky.
enum class Kind { Beach,Bend,Wall,Talus,High,Soil,Count };
constexpr const char* Names[]={"shore","river","rock","debris","divide","soil"};

struct Candidate
{
    unsigned Rank;
    int I,J;
    double X,Y;
};
struct View
{
    double X,Y,Eye,TargetX,TargetY,TargetZ;
};
struct Surface
{
    const V::World& W;
    const R& Fit;
    double Z(double x,double y) const {return Fit.Ground(W,x,y);}
    bool Clear(double x,double y,double eye) const
    {
        if (!(std::abs(x)<455. && std::abs(y)<455. && eye>3.8)) return false;
        if (std::hypot(x-std::clamp(x,-8.,64.),y)<50.) return false;
        // Nine floor samples around the eye. This is a camera suggestion,
        // never a safe-spawn guarantee or a walkability classification.
        for(int i=-1;i<=1;++i)
        for(int j=-1;j<=1;++j)
        {
            const double px=x+.4*i,py=y+.4*j;
            const double z=Z(px,py);
            if (std::abs(z+1.72-eye)>.24) return false;
            const auto hit=Coast::RillFace(4.*px,4.*py);
            const auto a=Fit.Nodes.find({hit.X,hit.Y});
            if (a!=Fit.Nodes.end() && (a->second.Depth>=-.06 || a->second.Wet>0.)) return false;
        }
        return true;
    }

    bool Visible(const View& v) const
    {
        const double length=std::hypot(v.X-v.TargetX,v.Y-v.TargetY);
        const int n=int(std::ceil(8.*length));
        for (int k=1;k<n;++k)
        {
            const double t=double(k)/n;
            const double x=Coast::Mix(v.X,v.TargetX,t),y=Coast::Mix(v.Y,v.TargetY,t);
            if (Coast::Mix(v.Eye,v.TargetZ,t)<Z(x,y)+.015) return false;
        }
        return true;
    }
};

static auto Choose(const Surface& s,Kind kind,const Surface* paired)
{
    std::vector<Candidate> pool;
    auto add=[&](int i,int j,double x,double y){
        const auto key=Coast::Scramble(unsigned((i+2048)*8192+j+2048)^Coast::Scramble(s.W.Field.Seed)^
            (unsigned(kind)+1)*0x9e3779b9u);
        pool.push_back({key,i,j,x,y});
    };
    if (kind==Kind::Bend)
    {
        for(int i=8;i+8<s.Fit.Mouth;++i)
        {
            const auto& p=s.Fit.Course.Path[i];
            if (p.Z>2. && std::hypot(p.X-std::clamp(p.X,-8.,64.),p.Y)>45.) add(i,0,p.X,p.Y);
        }
    }
    else for(int k=0;k<V::Count;++k)
    {
        const auto& a=s.W.Nodes[k];
        const int x=V::X(k),y=V::Y(k);
        if (a.Cm<=0 || a.ChannelM<24. || std::hypot(x-std::clamp(x,-8,64),y)<60.) continue;
        const bool eligible=kind==Kind::Beach ? a.Cm<=155 && a.CoastM<12. :
            kind==Kind::Wall ? a.Bedrock>.56f && a.Cm>=1000 :
            kind==Kind::Talus ? a.TalusM>.025f && a.Substrate==Terra::Cover::Scree :
            kind==Kind::High ? a.Cm>5000 && a.Exposure>.45f :
            a.Soil>.53f && a.Moisture>.38f && a.Cm>=500;
        if(eligible) add(x,y,x,y);
    }
    std::sort(pool.begin(),pool.end(),[](const auto& a,const auto& b){return a.Rank<b.Rank;});
    std::optional<View> selected;
    for(const auto& c:pool)
    {
        for(int n=0;n<12;++n)
        {
            const double angle=std::numbers::pi*(n+int(c.Rank%12))/6.;
            const double radius=kind==Kind::High?42.:kind==Kind::Soil?2.:
                kind==Kind::Beach?14.:kind==Kind::Wall?12.:6.;
            const double u=std::cos(angle)*radius,v=std::sin(angle)*radius;
            const double x=kind==Kind::High?c.X:c.X+u,y=kind==Kind::High?c.Y:c.Y+v;
            const double tx=kind==Kind::High?x+u:c.X,ty=kind==Kind::High?y+v:c.Y;
            if (std::max(std::abs(tx),std::abs(ty))>480.) continue;
            const double eye=1.72+s.Z(x,y);
            if (!s.Clear(x,y,eye)) continue;
            // The ranked sample is independent of camera appearance. On
            // a comparison require common eye support, even off the route.
            if (paired && (std::abs(paired->Z(x,y)+1.72-eye)>.00001 ||
                !paired->Clear(x,y,eye))) continue;
            const double target=kind==Kind::Bend?s.Fit.Course.Path[c.I].Z+.08:s.Z(tx,ty)+.10;
            if (kind==Kind::High && target>eye-7.) continue;
            if (kind==Kind::Wall && target<eye+1.) continue;
            View view{x,y,eye,tx,ty,target};
            if(!s.Visible(view)) continue;
            selected=view;
            break;
        }
        if (selected) break;
    }
    return selected;
}

static void Report(const Surface& s,Kind kind,const View& view,const Surface* paired)
{
    const double x=view.TargetX-view.X,y=view.TargetY-view.Y;
    auto stamp=Coast::Scramble(s.W.Field.Seed*65537u+unsigned(kind));
    const double yaw=std::atan2(y,x)*180./std::numbers::pi;
    const double pitch=std::atan2(view.TargetZ-view.Eye,std::hypot(x,y))*180./std::numbers::pi;
    for (double v:{view.X,view.Y,view.Eye,yaw,pitch})
        stamp=Coast::Scramble(stamp^unsigned(int(std::round(v*1000.))));
    const char* state="single";
    if(paired)
    {
        const double h=paired->Z(view.X,view.Y)+1.72;
        if (std::abs(h-view.Eye)>.00001) state="floor";
        else if (!paired->Clear(view.X,view.Y,h) || !paired->Visible(view)) state="blocked";
        else state="same";
    }
    std::printf("%d,%08x,%08x,%08x,%s,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%s\n",
        int(s.W.Field.Seed),s.W.Producer,s.W.Digest,stamp,Names[int(kind)],view.X,view.Y,view.Eye,
        yaw,pitch,view.TargetX,view.TargetY,view.TargetZ,state);
}
static void Read(const V::World& w,const Surface* paired=nullptr)
{
    assert(w.Valid());
    R fit(w);
    if (w.Producer==V::CoveRevision) assert(A::Inspect(w.Field,8,w,fit.Course,fit.Budget));
    else if (w.Producer==V::Till::Producer) assert(V::Till::Inspect(w.Field,8,w,fit.Course,fit.Budget));
    else if (w.Producer==V::Spurs::Producer) assert(V::Spurs::Inspect(w.Field,8,w,fit.Course,fit.Budget));
    else assert(U::Inspect(w.Field,8,w,fit.Course,fit.Budget));
    fit.Stock(w);
    Stones(w,fit);
    Surface s{w,fit};
    for(int n=0;n<int(Kind::Count);++n)
    {
        const auto k=Kind(n);
        const auto view=Choose(s,k,paired);
        assert(view);
        Report(s,k,*view,paired);
    }
}
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    std::puts("seed,producer,terrain,station,region,x,y,eye,yaw,pitch,targetX,targetY,targetZ,control");
    for(unsigned seed:{31u,109u,1166u}) Read(V::GenerateCove({seed,512.,84.}));
    for(unsigned seed:{205u,207u,222u}) Read(U::Generate({seed,512.,84.}));
    const auto w=V::Drumlins::Generate({204,512.,84.});
    R fit(w);
    fit.Stock(w);
    const Surface base{w,fit};
    Stones(w,fit);
    assert(U::Matches(w.Field,8,w.Producer,w.Digest));
    for(int n=0;n<int(Kind::Count);++n)
    {
        const auto k=Kind(n);
        const auto view=Choose(base,k,nullptr);
        assert(view);
        Report(base,k,*view,nullptr);
    }
    Read(V::Spurs::Generate({204,512.,84.}),&base);
    Read(V::Till::Generate({204,512.,84.}),&base);
}
