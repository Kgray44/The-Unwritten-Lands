#include "Verdant/Terra/CoveLedge.h"
#include "Verdant/Aesthetica/Watershed.h"
#include "Verdant/Terra/BoulderSupport.h"
#include "../Biosphere/StockFixture.h"
#include "Landscape/Scarp.h"
#include <cstdio>
#include <chrono>
#ifdef NDEBUG
#error Keep assertions enabled
#endif
namespace V=Terra::Valley;
namespace L=V::Ledge;
using L::Vec;
using L::Disk;
using L::Vertex;

// Offline Island replay. The adapter reads the original packed channels
// and final dry status directly and refuses if unavailable.
L::Anchor Sample(const V::World& w,const StockFixture& scene,int k)
{
    const double x=V::X(k),y=V::Y(k),z=.01*w.HeightCm(k);
    const double dx=(w.HeightCm(k+1)-w.HeightCm(k-1))/800.;
    const double dy=(w.HeightCm(k+257)-w.HeightCm(k-257))/800.;
    const auto n=Vec{-dx,-dy,1.}.Unit();
    const auto shore=Coast::LandformAt(w.Field,x,y,z);
    const double stone=std::max(Coast::Ramp(.06,.23,1.-n.Z),shore.Rock);
    const double wet=.5+.5*w.Field.Noise(x,y,52.,12);
    auto tint=[&](double sand,double dry,double damp,double rock)
    {
        const double base=Coast::Mix(sand,Coast::Mix(dry,damp,wet),Coast::Ramp(1.,4.,z));
        return std::round(255.*Coast::Mix(base,rock,stone));
    };
    const auto m=Verdant::Aesthetica::Watershed(*w.MaterialAt(x,y));
    return {{x,y,z},n,Vec{1.,0.,dx}.Unit(),
        {tint(.39,.22,.044,.13),tint(.29,.185,.106,.115),tint(.165,.066,.038,.10),
         std::round(255.*shore.Sand*(1.-stone)),x*.25,y*.25,0.,0.,m.Hardness,m.Bedrock,m.Moisture,m.Deposit},
        z>1.2 && std::abs(z-scene.Ground(x,y))<1.e-7 && !scene.Floodplain(x,y,z)};
}

double Distance(Vec a,Vec b)
{
    return std::hypot(a.X-b.X,a.Y-b.Y,a.Z-b.Z);
}

// Approximate 1280x720 HFOV90 BookRoute views. Compare nearest depth
// against the unchanged triangulated terrain, including occlusion by
// other courses. No props, material, post-processing or temporal AA.
struct View
{
    Vec Eye;
    static constexpr int X0=700,Y0=120,Dx=320,Dy=360;
    struct Hit {double Inv=0.,Turn=0.;bool Skin=false;};
    std::vector<Hit> Hits=std::vector<Hit>(Dx*Dy);
    struct Pixel {double X,Y,Inv;};
    Pixel Project(Vec q) const
    {
        const double inv=1./(q.X-Eye.X);
        return {640.+640.*(q.Y-Eye.Y)*inv,360.-640.*(q.Z-Eye.Z)*inv,inv};
    }
    void Add(Vec a,Vec b,Vec c,bool skin,double da=0.,double db=0.,double dc=0.)
    {
        const auto p=Project(a),q=Project(b),r=Project(c);
        const double det=(q.X-p.X)*(r.Y-p.Y)-(q.Y-p.Y)*(r.X-p.X);
        if (det>=0.) return; // front faces have negative projected winding
        const int left=std::max(X0,int(std::floor(std::min({p.X,q.X,r.X}))));
        const int right=std::min(X0+Dx,int(std::ceil(std::max({p.X,q.X,r.X}))));
        const int top=std::max(Y0,int(std::floor(std::min({p.Y,q.Y,r.Y}))));
        const int bottom=std::min(Y0+Dy,int(std::ceil(std::max({p.Y,q.Y,r.Y}))));
        for (int y=top;y<bottom;++y)
        for (int x=left;x<right;++x)
        {
            const double u=((x+.5-p.X)*(r.Y-p.Y)-(y+.5-p.Y)*(r.X-p.X))/det;
            const double v=((y+.5-p.Y)*(q.X-p.X)-(x+.5-p.X)*(q.Y-p.Y))/det;
            if (u<0. || v<0. || u+v>1.) continue;
            const double s=(1.-u-v)*p.Inv,t=u*q.Inv,w=v*r.Inv;
            auto& hit=Hits[x-X0+Dx*(y-Y0)];
            if (s+t+w>hit.Inv) hit={s+t+w,(s*da+t*db+w*dc)/(s+t+w),skin};
        }
    }
    void Original(const StockFixture& scene)
    {
        auto p=[&](double x,double y){return Vec{x,y,scene.Base(x,y)};};
        for (int x=4*int(Eye.X/4.+1);x<132;x+=4)
        for (int y=0;y<60;y+=4)
        {
            Add(p(x,y),p(x,y+4),p(x+4,y),false);
            Add(p(x+4,y),p(x,y+4),p(x+4,y+4),false);
        }
    }
    void Report() const
    {
        int area=0,relief=0,minX=1280,minY=720,maxX=0,maxY=0;
        for (int i=0;i<Dx*Dy;++i)
        {
            if (!Hits[i].Skin) continue;
            ++area;
            relief+=Hits[i].Turn>.035;
            const int x=i%Dx+X0,y=i/Dx+Y0;
            minX=std::min(minX,x); minY=std::min(minY,y);
            maxX=std::max(maxX,x); maxY=std::max(maxY,y);
        }
        std::printf("eye %.2f projected pixels %d normal movement>2deg proxy %d bbox %d,%d-%d,%d\n",
            Eye.X,area,relief,minX,minY,maxX,maxY);
        assert(area>0 && relief>0 && minX>X0 && minY>Y0 && maxX<X0+Dx-1 && maxY<Y0+Dy-1);
    }
};

void Inspect(const V::World& w,const StockFixture& scene,const std::vector<Disk>& masks,
             const L::Skin& s,const L::Skin& replay)
{
    assert(s.Current(s.Id) && s.Faces==replay.Faces && s.Points.size()==replay.Points.size());
    auto stale=s.Id;
    ++stale.Exclusions;
    assert(!s.Current(stale));
    std::vector<bool> changed,used(s.Points.size());
    std::map<std::pair<int,int>,int> edges;
    std::vector<double> movement;
    int talus=0,rocks=0,turns=0,rim=0;
    double zMax=0.,nz=0.,minGrade=9.,maxGap=0.,minGap=9.;
    for (size_t i=0;i<s.Points.size();++i)
    {
        const auto& v=s.Points[i];
        const auto& q=replay.Points[i];
        const auto [x,y,z]=v.Position;
        assert(Distance(v.Position,q.Position)==0. && Distance(v.Normal,q.Normal)==0. &&
            Distance(v.Tangent,q.Tangent)==0. && v.Field==q.Field && v.Lift==q.Lift && v.Talus==q.Talus);
        assert(x>100. && x<128. && y>16. && y<24.);
        assert((x<104. && y>20.) || x>108.);
        for (const auto& d:masks)
        {
            const double gap=std::hypot(d.X-x,d.Y-y)-d.Radius;
            minGap=std::min(minGap,gap);
            assert(gap>=(v.Lift>0.?L::Margin:L::Margin-std::sqrt(2.)*L::Pitch)-1.e-8);
        }
        assert(v.Lift<=L::Cap && v.Lift>=L::Sink && std::abs(z-v.Lift-scene.Base(x,y))<1.e-9);
        const auto f=Coast::RillFace(x*.25,y*.25);
        const int k=V::Index(f.X+128,f.Y+128);
        const auto a=Sample(w,scene,k),b=Sample(w,scene,k+f.Step),c=Sample(w,scene,k+257*f.Step);
        const auto blend=[&](Vec u,Vec t,Vec r){
            return Vec{f.At(u.X,t.X,r.X),f.At(u.Y,t.Y,r.Y),f.At(u.Z,t.Z,r.Z)}.Unit();};
        for (size_t m=0;m<v.Field.size();++m) assert(std::abs(v.Field[m]-f.At(a.Field[m],b.Field[m],c.Field[m]))<1.e-9);
        assert(L::Detail::FrameValid(v.Normal) && L::Detail::FrameValid(v.Tangent));
        const auto original=blend(a.Normal,b.Normal,c.Normal);
        const double d=Distance(v.Normal,original);
        changed.push_back(d>1.e-9 || Distance(v.Tangent,blend(a.Tangent,b.Tangent,c.Tangent))>1.e-9);
        movement.push_back(d);
        turns+=d>.035;
        nz=std::max(nz,v.Normal.Z);
        zMax=std::max(zMax,v.Lift);
        talus+=v.Talus && v.Lift>0.;
        rocks+=!v.Talus && v.Lift>0.;
    }
    View views[]={{{43.476,0.,6.74}},{{47.718,3.463,6.36}}};
    for (auto& view:views) view.Original(scene);
    for (size_t i=0;i<s.Faces.size();i+=3)
    {
        const int u=s.Faces[i],v=s.Faces[i+1],r=s.Faces[i+2];
        const auto& a=s.Points.at(u);
        const auto& b=s.Points.at(v);
        const auto& c=s.Points.at(r);
        const auto [x,y,z]=a.Position;
        assert((b.Position.X-x)*(c.Position.Y-y)-(b.Position.Y-y)*(c.Position.X-x)==-L::Pitch*L::Pitch);
        Vec p{(x+b.Position.X+c.Position.X)/3.,(y+b.Position.Y+c.Position.Y)/3.,(z+b.Position.Z+c.Position.Z)/3.};
        const auto base=*w.At(p.X,p.Y);
        assert(std::abs(p.Z-(a.Lift+b.Lift+c.Lift)/3.-base.ElevationM)<1.e-9);
        minGrade=std::min(minGrade,std::tan(base.SlopeRad));
        const double lift=std::max({a.Lift,b.Lift,c.Lift});
        assert(lift>0.);
        maxGap=std::max(maxGap,lift*base.NormalZ);
        const bool shade=changed[u] || changed[v] || changed[r];
        if (std::min({a.Lift,b.Lift,c.Lift})<=0.) { assert(!shade); ++rim; }
        used[u]=used[v]=used[r]=true;
        for (auto e:{std::pair{u,v},std::pair{v,r},std::pair{r,u}}) assert(++edges[e]==1);
        for (auto& view:views) view.Add(a.Position,b.Position,c.Position,true,movement[u],movement[v],movement[r]);
    }
    for (const auto& [edge,n]:edges)
    {
        auto [a,b]=edge;
        if (!edges.contains({b,a})) assert(s.Points[a].Lift<=0. && s.Points[b].Lift<=0.);
    }
    assert(std::find(used.begin(),used.end(),false)==used.end());
    std::printf("halo=%d points=%zu tris=%zu boundary=%d ledge=%d talus=%d turn>2deg=%d maxNz=%.4f minGrade=%.3f maxVertical=%.4f maxNormal=%.4f diskGap=%.3f bytes=%zu\n",
        s.Id.KeepSurveyHalo,s.Points.size(),s.Faces.size()/3,rim,rocks,talus,turns,nz,minGrade,zMax,maxGap,minGap,s.Bytes());
    for (auto& view:views) view.Report();
    assert(talus>0 && rocks>0 && turns>0 && minGrade>1.08 && nz<.835);
}

int main()
{
    std::vector<Coast::U32> faces(257700*3);
    size_t slot=31002;
    for (int j=0;j<L::Rows-1;++j,slot+=300)
    for (int i=-1;i<L::Cols-1;++i)
    {
        const unsigned k=V::Index(128+L::West/4+i,128+L::South/4+j);
        for (auto v:{k,k+257,k+1,k+1,k+257,k+258}) faces[slot++]=v;
    }
    assert(L::OriginalFaces(faces));
    faces[31017]=V::Count+1;
    assert(!L::OriginalFaces(faces));
    const auto w=V::GenerateCove({1166,512.,84.});
    assert(w.Digest==0x13780f7cu);
    StockFixture scene(w,[](const auto& s,const auto& z){return V::BoulderSupported(8,s,z);});
    std::vector<Disk> masks;
    for (const auto& a:scene.Stones) masks.push_back({a.X,a.Y,a.R+.2});
    for (const auto& a:scene.Trees) masks.push_back({a.X,a.Y,2.26});
    for (int i=22;i<=46;++i)
    for (int j=2;j<=13;++j)
    {
        const double x=(i+Coast::Unit(1166,i,j,985))*512./144.;
        const double y=(j+Coast::Unit(1166,i,j,986))*512./144.;
        const auto b=Mosaic::Bedding(w.Field,i,j,x,y,[&](double u,double v){return scene.Base(u,v);});
        if (!b.Width) continue;
        // Cover the render centre offset as well as the source transform.
        const double reach=std::hypot(1.61*b.Width,.96*b.Height)+.19;
        masks.push_back({x,y,reach});
    }
    std::erase_if(masks,[](const Disk& d){return d.X+d.Radius<94. || d.X-d.Radius>130. ||
        d.Y+d.Radius<14. || d.Y-d.Radius>26.;});
    std::printf("digest=%08x exclusions=%zu\n",w.Digest,masks.size());
    L::Grant g{{9,7,3,1},7,5,3,true,true,true};
    const auto read=[&](int k)->std::optional<L::Anchor>{return Sample(w,scene,k);};
    {
        const auto frozen=L::Snapshot::Capture(w,g,masks,read);
        const auto s=frozen.Build();
        assert(frozen.Current(g));
        auto denied=g;
        denied.KeepSurveyHalo=false;
        assert(!s.Current(denied) && !frozen.Current(denied));
        assert(L::Snapshot::Capture(w,denied,masks,read).Build().Faces.empty());
        std::printf("captured bytes=%zu\n",frozen.Bytes());
        std::reverse(masks.begin(),masks.end());
        Inspect(w,scene,masks,s,L::Snapshot::Capture(w,g,masks,read).Build());
        std::vector<double> times;
        for (int i=0;i<25;++i)
        {
            const auto start=std::chrono::steady_clock::now();
            const auto next=frozen.Build();
            const auto end=std::chrono::steady_clock::now();
            assert(next.Faces==s.Faces);
            times.push_back(std::chrono::duration<double,std::milli>(end-start).count());
        }
        std::sort(times.begin(),times.end());
        std::printf("offline build ms p50=%.3f p95=%.3f scratch=%zu\n",times[12],times[23],
            sizeof(L::Detail::Node)*L::W*L::H);
    }
    auto bad=g;
    bad.Complete=false;
    assert(L::Snapshot::Capture(w,bad,masks,read).Build().Faces.empty());
    bad=g; bad.BuildToken=0;
    assert(L::Snapshot::Capture(w,bad,masks,read).Build().Faces.empty());
    bad=g; bad.Approved=false;
    assert(L::Snapshot::Capture(w,bad,masks,read).Build().Faces.empty());
    auto old=w;
    for (auto& n:{&old.Producer,&old.Field.Seed,&old.Digest})
    {
        ++*n;
        assert(L::Snapshot::Capture(old,g,masks,read).Build().Faces.empty());
        --*n;
    }
    for (int fault=0;fault<6;++fault)
        assert(L::Snapshot::Capture(w,g,masks,[&](int k){
            auto a=read(k);
            if (fault==0) a->Dry=false;
            if (fault==1) a->Field[7]=.1;
            if (fault==2) a->Position.Z+=.01;
            if (fault==3) a->Normal.X=NAN;
            if (fault==4) a->Field[10]=NAN;
            if (fault==5) a.reset();
            return a;}).Build().Faces.empty());
    assert(L::Snapshot::Capture(w,g,{},read).Build().Faces.empty());
    // A wet centre touches six formerly eligible coarse faces. No lifted
    // triangle may extend into one even when its other two controls are dry.
    const int wet=V::Index(128+116/4,128+20/4);
    const auto clipped=L::Snapshot::Capture(w,g,masks,[&](int k){
        auto a=read(k);
        if (k==wet) a->Dry=false;
        return a;
    }).Build();
    assert(clipped.Current(g));
    for (size_t n=0;n<clipped.Faces.size();n+=3)
    {
        double x=0.,y=0.;
        for (size_t j=0;j<3;++j)
        {
            const auto& p=clipped.Points[clipped.Faces[n+j]].Position;
            x+=p.X; y+=p.Y;
        }
        const auto f=Coast::RillFace(x/12.,y/12.);
        const int k=V::Index(f.X+128,f.Y+128);
        assert(k!=wet && k+f.Step!=wet && k+257*f.Step!=wet);
    }
    auto stale=g;
    ++stale.BuildToken;
    assert(!clipped.Current(stale));
    stale=g;
    ++stale.GeometryRevision;
    assert(!clipped.Current(stale));
    stale=g;
    ++stale.WorldId[0];
    assert(!clipped.Current(stale));
    masks.push_back({110.,20.,40.});
    assert(L::Snapshot::Capture(w,g,masks,read).Build().Faces.empty());
    masks.back().Radius=NAN;
    assert(L::Snapshot::Capture(w,g,masks,read).Build().Faces.empty());
    std::puts("PASS");
}
