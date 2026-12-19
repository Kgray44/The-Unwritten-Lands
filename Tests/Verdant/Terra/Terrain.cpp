#include "Verdant/Terra/TerrainCoverage.h"
#include "CragProof.h"
namespace T=V::Terrain;
struct Vec
{
    double X,Y,Z;
    bool operator==(const Vec&) const=default;
};
struct Mesh
{
    struct Output:std::vector<int>
    {
        int Num() const {return int(size());}
        void Append(std::initializer_list<int> a){insert(end(),a);}
        void AddUninitialized(int count){resize(size()+count);}
    } Faces;
    struct Pending:std::vector<Unwritten::Ground::FSeam>
    {
        void Add(Unwritten::Ground::FSeam a){push_back(a);}
    };
    std::vector<Vec> P;
    Mesh(const V::World& w,const TerrainCheck::River& fit)
    {
        for (int k=0;k<V::Count;++k) P.push_back({V::X(k)*100.,V::Y(k)*100.,w.HeightCm(k)});
        const auto& r=fit.Course;
        const int d=r.Divisions;
        std::vector<std::pair<int,int>> ranges(V::Count);
        std::vector<std::uint8_t> marks(V::Count);
        Unwritten::Ground::FBedLayout layout(marks);
        for (int k=1;k<r.Count;++k)
        {
            const auto& p=r.Path[k-1];
            const auto& q=r.Path[k];
            const double pad=std::max(r.Width[k-1],r.Width[k])+.09+
                std::min(3.,1.54*std::max(r.Apron[k-1],r.Apron[k])+.11)+1.36+r.Pitch;
            for (int j=int(std::floor((std::min(p.Y,q.Y)-pad)/4.));j*4<=std::max(p.Y,q.Y)+pad;++j)
            for (int i=int(std::floor((std::min(p.X,q.X)-pad)/4.));i*4<=std::max(p.X,q.X)+pad;++i)
            {
                auto& range=ranges.at((j+128)*257+i+128);
                if (!range.first) range.first=k;
                range.second=k;
                layout.Include(i,j);
            }
        }
        assert(layout.Finish(d));
        std::map<std::pair<int,int>,int> ids;
        Pending jobs;
        std::vector<int> scratch((d+1)*(d+1));
        auto node=[&](int i,int j,const std::pair<int,int>&,bool){
            auto [it,created]=ids.try_emplace({i,j},int(P.size()));
            if (created)
            {
                const auto& v=fit.Nodes.at({i,j});
                P.push_back({25.*i,25.*j,100.*v.Bed});
            }
            return it->second;
        };
        for (int y=-128;y<128;++y)
        for (int x=-128;x<128;++x)
        {
            const int k=(y+128)*257+x+128;
            if (layout.IsPatch(k))
                Coast::RillPatch(x,y,d,scratch.data(),ranges[k],node,[&](int u,int v,int t){Faces.Append({u,v,t});});
            else if (layout.NeedsFan(k)) layout.Defer(k,d,Faces,jobs);
            else Faces.Append({k,k+257,k+1,k+1,k+257,k+258});
        }
        for (auto f:jobs)
        {
            const int mid=int(P.size());
            auto avg=[&](auto field){return ((P[f.A].*field)+(P[f.B].*field)+(P[f.C].*field))/3.;};
            P.push_back({avg(&Vec::X),avg(&Vec::Y),avg(&Vec::Z)});
            int at=f.Slot;
            auto edge=[&](int u,int v,bool split)
            {
                int last=u;
                for (int h=1;h<=(split?d:1);++h)
                {
                    int next=(!split || h==d)?v:ids.at({(u%257-128)*d+h*(v%257-u%257),
                                                        (u/257-128)*d+h*(v/257-u/257)});
                    Faces[at++]=mid; Faces[at++]=last; Faces[at++]=next; last=next;
                }
            };
            const bool lower=f.B-f.A==257;
            edge(f.A,f.B,lower && f.Vertical);
            edge(f.B,f.C,!lower && f.Horizontal);
            edge(f.C,f.A,lower?f.Horizontal:f.Vertical);
            assert(at==f.Slot+f.Count(d));
        }
        std::printf("input points=%zu faces=%zu\n",P.size(),Faces.size()/3);
    }
};
using Surface=T::Surface<Vec>;

static std::vector<T::Request> Plan(const V::World& w)
{
    std::vector<T::Request> plan;
    int peak=0;
    for (int i=0;i<V::Count;++i)
        if (w.HeightCm(i)>w.HeightCm(peak)) peak=i;
    const int px=int(std::floor(V::X(peak)/48.)),py=int(std::floor((12.+V::Y(peak))/48.));
    for (int y=-9;y<=9;++y)
    for (int x=-10;x<=9;++x)
    {
        const bool high=x==px && y==py;
        if (!high && (x<0 || x>2 || y< -1 || y>1)) continue;
        T::Request p{x,y,(high || (x<2 && y==0))?1:2};
        p.Coverage.fill(T::Cell::Clear);
        // No installations or stands yet. Exercise retained cells on the
        // trail margin. Also reserve all fitted, channel and shoreline
        // margins from the dormant, unoccupied full island.
        for (int j=0;j<12;++j)
        for (int i=0;i<12;++i)
        {
            const int a=T::West(x)+4*i,b=T::South(y)+4*j;
            bool hold=a>=8 && a<=16 && b>=12 && b<=20;
            for(int u:{a,a+4})
            for(int v:{b,b+4})
            {
                const auto& site=w.Nodes[V::Arrival::NodeAt(u,v)];
                hold|=site.ChannelM<20. || site.CoastM<28. || site.Cm<550;
            }
            if (hold) p.Coverage[12*j+i]=T::Cell::Hold;
        }
        plan.push_back(p);
    }
    std::printf("summit %d,%d patch %d,%d\n",V::X(peak),V::Y(peak),px,py);
    return plan;
}

static void Verify(const V::World& w,const Mesh& m,const Surface& s,const T::Stamp& key,bool testRoad=true)
{
    const auto p=s.Positions();
    const auto faces=s.Indices();
    assert(s.Current(key) && s.Stats().Near>=2 && s.Stats().Medium>=2);
    assert(std::equal(m.P.begin(),m.P.end(),p.begin()));
    std::map<std::pair<int,int>,int> edges;
    auto edge=[&](int a,int b,int sign)
    {
        if(a>b) {std::swap(a,b);sign=-sign;}
        edges[{a,b}]+=sign;
    };
    // Boundary of a replacement must cancel the original exactly. Even
    // collinear T junctions leave unmatched edges and fail this test.
    int holds=0,contacts=0,grade=0;
    std::vector<bool> down(p.size()),was(p.size());
    const auto base=[&](int i)
    {
        const auto v=*s.Material(i);
        return v.Mix(m.P[v.A].Z,m.P[v.B].Z,m.P[v.C].Z);
    };
    for (int n=0;n<int(m.Faces.size());n+=3)
    {
        const auto r=*s.Final(n);
        if (r.Count==3)
        {
            for(int a=0;a<3;++a) assert(m.Faces[n+a]==faces[r.First+a]);
            ++holds;
            continue;
        }
        for (int a=0;a<3;++a) edge(m.Faces[n+a],m.Faces[n+(a+1)%3],-1);
        for (int k=r.First;k<r.First+r.Count;k+=3)
        {
            assert(s.Parent(k)->Slot==n);
            for (int i=0;i<3;++i)
            for (int j=0;j<3;++j)
            {
                const auto u=faces[k+i],v=faces[k+j];
                if (base(u)>base(v)) was[u]=true;
                if (p[u].Z>p[v].Z) down[u]=true;
            }
            for (int a=0;a<3;++a) edge(faces[k+a],faces[k+(a+1)%3],1);
            const auto& a=p[faces[k]];
            const auto& b=p[faces[k+1]];
            const auto& c=p[faces[k+2]];
            const double x=(a.X+b.X+c.X)/3.,y=(a.Y+b.Y+c.Y)/3.;
            if (testRoad) assert(!(x>800 && x<2000 && y>1200 && y<2400));
            const auto hit=s.SampleCm(key,x,y);
            assert(hit && hit->Slot==k && hit->Refined && hit->SourceSlot==n);
            assert(std::abs(hit->HeightCm-(a.Z+b.Z+c.Z)/3.)<1.e-6);
            assert(std::abs(hit->U-1./3.)<1.e-6 && std::abs(hit->V-1./3.)<1.e-6);
            const auto raw=*w.At(.01*x,.01*y);
            const double before=std::tan(raw.SlopeRad),now=std::hypot(hit->NX,hit->NY)/hit->NZ;
            grade+=std::abs(before-now)>.01;
            assert((before<=key.WalkGrade)==(now<=key.WalkGrade));
            for (const auto& q:{a,b,c})
            {
                const auto dot=hit->NX*(q.X-x)+hit->NY*(q.Y-y)+hit->NZ*(q.Z-hit->HeightCm);
                assert(std::abs(dot)<1.e-5);
            }
            for(int side=0;side<3;++side)
            {
                const auto& u=p[faces[k+side]];
                const auto& v=p[faces[k+(side+1)%3]];
                const auto g=s.SampleCm(key,(u.X+v.X)*.5,(u.Y+v.Y)*.5);
                assert(g && std::abs(g->HeightCm-.5*(u.Z+v.Z))<1.e-6);
                ++contacts;
            }
        }
    }
    for (const auto& e:edges) assert(e.second==0);
    for (int i=0;i<int(p.size());++i) assert(!was[i] || down[i]);
    int steep=0;
    double maxGrade=0.,walk=0.,wall=0.;
    for (int k=int(m.P.size());k<int(p.size());++k)
    {
        const auto& v=p[k];
        const auto h=*s.Material(k);
        assert(std::min({h.WA,h.WB,h.WC})>=0. && h.WA+h.WB+h.WC==1.);
        const auto& a=m.P[h.A];const auto& b=m.P[h.B];const auto& c=m.P[h.C];
        assert(v.X==h.Mix(a.X,b.X,c.X) && v.Y==h.Mix(a.Y,b.Y,c.Y));
        const auto d=std::abs(v.Z-h.Mix(a.Z,b.Z,c.Z));
        // The second Aretes ridge sits behind the first at X~144 m.
        const int endX=key.Version==T::AreteRevision?14800:10000;
        if(v.X>4800 && v.X<endX && v.Y>1200 && v.Y<4000)
        {
            steep+=d>5.;wall=std::max(wall,d);
        }
        assert(d<=(key.Version==T::Revision?68.00001:180.00001));
        // Use a nonlinear channel to distinguish interpolation of the
        // packed parent from re-evaluation at each added vertex.
        auto packed=[&](int i){
            auto f=Verdant::Aesthetica::Watershed(*w.MaterialAt(V::X(i),V::Y(i)));
            return double(f.Deposit);
        };
        const auto t=Coast::RillFace(v.X/400.,v.Y/400.);
        const int j=V::Index(t.X+128,t.Y+128);
        const double expected=t.At(packed(j),packed(j+t.Step),packed(j+t.Step*V::Width));
        assert(std::abs(expected-h.Mix(packed(h.A),packed(h.B),packed(h.C)))<1.e-7);
    }
    for (int i=0;i<=480;++i)
    {
        const auto hit=s.SampleCm(key,10.*i,0.);
        assert(hit);
        maxGrade=std::max(maxGrade,std::hypot(hit->NX,hit->NY)/hit->NZ);
        walk=std::max(walk,std::abs(hit->HeightCm-100.*w.At(i*.1,0.)->ElevationM));
    }
    std::printf("held %d changed grade %d contacts %d walk(max cm/grade) %.2f/%.3f wall cm %.2f >5cm %d\n",
        holds,grade,contacts,walk,maxGrade,wall,steep);
    assert(steep>=(s.Stats().Cells>1000?200:150));
    assert(maxGrade<.285 && grade>1000 && holds>200000);
    if (T::RockPlan(key.Version)) assert(walk<1.e-6);
    else assert(walk>1.);
}


static void Boundaries(const Surface& s,const T::Stamp& id,const Mesh& m,const TerrainCheck::River& fit)
{
    int carved=0,fan=0,wet=0;
    const int first=V::Count+int(fit.Nodes.size());
    for(int k=0;k<int(m.Faces.size());k+=3)
    {
        const int i=m.Faces[k],j=m.Faces[k+1],n=m.Faces[k+2];
        if (i<V::Count && j<V::Count && n<V::Count) continue;
        const bool stitch=i>=first;
        fan+=stitch;
        carved+=!stitch;
        const auto& a=m.P[i];const auto& b=m.P[j];const auto& c=m.P[n];
        const auto hit=s.SampleCm(id,(a.X+b.X+c.X)/3.,(a.Y+b.Y+c.Y)/3.);
        assert(hit && !hit->Refined && hit->SourceSlot==k &&
               std::abs(hit->HeightCm-(a.Z+b.Z+c.Z)/3.)<1.e-6);
    }
    for (const auto& [key,p]:fit.Nodes)
    {
        if (p.Depth<=0.) continue;
        const auto hit=s.SampleCm(id,key.first*25.,key.second*25.);
        assert(hit && !hit->Refined && std::abs(hit->HeightCm-p.Bed*100.)<1.e-6);
        ++wet;
    }
    std::printf("preserved %d channel and %d fan faces, %d wet vertices\n",carved,fan,wet);
    assert(carved>100000 && fan>0 && wet>9000);
}

static void Guards(const V::World& w,Mesh& m,const Surface& s,T::Stamp id,std::vector<T::Request> plan)
{
    const T::Grant grant{true,true,true};
    const auto build=[&](T::Stamp t,T::Grant g){return Surface::Stage(w,t,g,plan,m.Faces,m.P);};
    auto stale=id;
    ++stale.Lifetime;
    assert(!s.SampleCm(stale,5510.,1300.) && !s.SampleCm(id,48000.,0.) && !s.SampleCm(id,0.,-48001.));
    stale=id;
    ++stale.Geometry;
    assert(!s.Current(stale));
    stale=id;
    stale.RecipeVersion=7;
    assert(!build(stale,grant));
    stale=id;
    ++stale.Authored;
    assert(!build(stale,grant));
    stale=id;
    ++stale.Producer;
    assert(!build(stale,grant));
    assert(!build(id,{false,true,true}) && !build(id,{true,false,true}) && !build(id,{true,true,false}));
    auto& p=plan[0];
    const auto c=p.Coverage[0];
    p.Coverage[0]=T::Cell::Missing;
    assert(!T::Layout(plan) && !build(id,grant));
    p.Coverage[0]=c==T::Cell::Hold?T::Cell::Clear:T::Cell::Hold;
    assert(!build(id,grant));
    p.Coverage[0]=c;
    const int old=p.SpacingM;
    p.SpacingM=3;
    assert(!T::Layout(plan));
    p.SpacingM=old;
    std::swap(plan[0],plan[1]);
    assert(!T::Layout(plan));
    std::swap(plan[0],plan[1]);
    // Never silently reduce the layout when a clear or distant anchor
    // differs from the signed course's immutable height source.
    for (int k:{V::Arrival::NodeAt(60,20),V::Arrival::NodeAt(-384,-400)})
    {
        m.P[k].Z+=1.;
        assert(!build(id,grant));
        m.P[k].Z-=1.;
    }
    const int first=m.Faces[0];
    m.Faces[0]=-1;
    assert(!build(id,grant));
    m.Faces[0]=first;
    // Unequal indices can also have identical planar coverage. Reject
    // damaged post-carve winding, including outside the requested tiles.
    const auto it=std::find_if(m.Faces.begin(),m.Faces.end(),[](int n){return n>=V::Count;});
    assert(it!=m.Faces.end());
    const auto f=3*((it-m.Faces.begin())/3);
    std::swap(m.Faces[f+1],m.Faces[f+2]);
    assert(!build(id,grant));
    std::swap(m.Faces[f+1],m.Faces[f+2]);
    // Even if a coarse mask is accidentally generous, the dense river
    // and its transition fans are never candidates for replacement.
    for(auto& a:plan) a.Coverage.fill(T::Cell::Hold);
    auto single=plan.back();
    single.X=0;single.Y=-1;single.SpacingM=1;
    single.Coverage.fill(T::Cell::Clear);
    plan.assign(1,single);
    id.Layout=T::Layout(plan);
    auto isolated=build(id,grant);
    assert(isolated);
    for(const auto& r:isolated->Replacements())
        for(int i=0;i<3;++i)assert(m.Faces[r.Slot+i]<V::Count);
}

static void Reproduce(const Mesh& m,const V::World& w,const Surface& s,const T::Stamp& id,
                      std::span<const T::Request> plan)
{
    const auto begin=Clock::now();
    auto next=Surface::Stage(w,id,{true,true,true},plan,m.Faces,m.P);
    const double second=Elapsed(begin);
    assert(next && s.Stats().Shape==next->Stats().Shape);
    assert(std::equal(s.Positions().begin(),s.Positions().end(),next->Positions().begin(),next->Positions().end()));
    assert(std::equal(s.Indices().begin(),s.Indices().end(),next->Indices().begin(),next->Indices().end()));
    const auto start=Clock::now();
    double sum=0.;
    int count=0;
    for (int j=0;j<192;++j)
    for (int i=0;i<192;++i)
    {
        const double x=4800.+25.*i,y=-1200.+25.*j;
        const auto hit=s.SampleCm(id,x,y);
        assert(hit);
        const auto f=s.Indices();
        const auto p=s.Positions();
        const auto& a=p[f[hit->Slot]];const auto& b=p[f[hit->Slot+1]];const auto& c=p[f[hit->Slot+2]];
        const auto delta=[&](double u,double v,double t){return u+(v-u)*hit->U+(t-u)*hit->V;};
        assert(std::abs(x-delta(a.X,b.X,c.X))<1.e-7 && std::abs(y-delta(a.Y,b.Y,c.Y))<1.e-7);
        assert(std::abs(hit->HeightCm-delta(a.Z,b.Z,c.Z))<1.e-7);
        sum+=hit->HeightCm;
        count+=hit->Refined;
    }
    std::printf("second %.3f ms grass 36864 (%d refined) %.3f ms checksum %.4f\n",second,count,Elapsed(start),sum);
    assert(count>8000);
}

static void Frames(const Surface& s,T::Stamp key)
{
    const auto start=Clock::now();
    std::vector<Surface::Frame> frames(s.Stats().Added);
    assert(s.Frames(key,frames));
    std::printf("frames=%zu temporary=%zu ms=%.3f\n",frames.size(),frames.capacity()*sizeof(frames[0]),Elapsed(start));
    for (const auto& a:frames)
    {
        const auto n=a.Normal,t=a.Tangent;
        assert(n.Z>0. && t.X>0. && t.Y==0. && std::abs(n.X*t.X+n.Z*t.Z)<1.e-12);
        assert(std::abs(std::hypot(n.X,n.Y,n.Z)-1.)<1.e-12 && std::abs(std::hypot(t.X,t.Z)-1.)<1.e-12);
    }
    assert(!s.Frames(key,{}));
    ++key.Lifetime;
    assert(!s.Frames(key,frames));
}

static void Trial(const V::World& w,Mesh& m,const TerrainCheck::River& fit,const std::vector<T::Request>& plan)
{
    T::Stamp id{{9,8,7,6},w.Field.Seed,w.Digest,w.Producer,T::Revision,1,1,1,T::Layout(plan),888,8,1.};
    const auto go=Clock::now();
    const auto s=Surface::Stage(w,id,{true,true,true},plan,m.Faces,m.P);
    assert(s);
    const auto& st=s->Stats();
    assert(st.Shape==(w.Field.Seed==204?0x303e2b61u:0x5671fc14u));
    std::printf("%08x cells=%d diff=%d added=%d triangles=%d max=%.4f bytes=%zu scratch=%zu ms=%.3f stamp=%08x\n",
        w.Digest,st.Cells,st.Changed,st.Added,st.Triangles,st.MaxOffsetM,s->Bytes(),st.WorkBytes,Elapsed(go),st.Shape);
    Frames(*s,id);
    Verify(w,m,*s,id);
    Boundaries(*s,id,m,fit);
    Reproduce(m,w,*s,id,plan);
    Guards(w,m,*s,id,plan);
}
#include "TerrainSight.inl"
namespace S=T::Stock;
// Compare the integer mask against a brute closed-interval test,
// especially signed patch corners and boxes centred off-island.
static void Raster()
{
    using namespace S::Cover;
    const S::Box boxes[]={{-513.,-514.,-512.,-512.},{512.,512.,513.,514.},
        {-48.,-12.,-48.,-12.},{0.,0.,0.,0.},{-49.,-13.,-48.,36.},
        {-12.000001,-11.999999,4.,8.},{48.,-4.,55.75,0.},{600.,0.,610.,1.}};
    for(const auto& b:boxes)
    {
        Grid grid;
        assert(grid.Block(b,External));
        for(int j=0;j<256;++j)
        for(int i=0;i<256;++i)
        {
            const int k=V::Index(i,j),x=V::X(k),y=V::Y(k);
            const bool touch=x+4>=b.MinX && x<=b.MaxX && y+4>=b.MinY && y<=b.MaxY;
            assert(bool(grid.Flags(k)&External)==touch);
        }
    }
    Grid grid;
    assert(!grid.Block({2.,0.,1.,0.},External));
    assert(!grid.Block({std::numeric_limits<double>::quiet_NaN(),0.,1.,0.},External));
    assert(!grid.Block({0.,0.,1.,std::numeric_limits<double>::infinity()},External));
}

static void Supports(const V::World& w,const TerrainCheck::River& fit,const S::Candidate<Vec>& c)
{
    const auto z=[&](int k){return w.HeightCm(k);};
    int stones=0,gravel=0,flips=0;
    // Bound the ACTUAL transformed stock box by all eight rotated
    // corners. This is independent of the survey's sphere calculation.
    for(int j=-93;j<93;++j)
    for(int i=-93;i<93;++i)
    {
        Coast::StoneSite s;
        if (!Coast::BoulderAt(w.Field,i,j,true,z,s) || !V::BoulderSupported(8,s,z)) continue;
        const double yaw=s.Yaw*std::numbers::pi/180.,roll=s.Roll*std::numbers::pi/180.;
        S::Box b{s.X,s.Y,s.X,s.Y};
        for(int u:{-1,1})
        for(int v:{-1,1})
        for(int t:{-1,1})
        {
            const double a=(-.022149391174316406+u*1.1020941162109375)*s.Scale;
            const double d=(-.07550971984863281+v*.834791030883789)*s.ScaleY;
            const double h=(.09458621978759766+t*.8763725280761719)*s.ScaleZ;
            const double side=d*std::cos(roll)+h*std::sin(roll);
            const double x=s.X+a*std::cos(yaw)-side*std::sin(yaw);
            const double y=s.Y+a*std::sin(yaw)+side*std::cos(yaw);
            b.MinX=std::min(b.MinX,x-.20);b.MaxX=std::max(b.MaxX,x+.20);
            b.MinY=std::min(b.MinY,y-.20);b.MaxY=std::max(b.MaxY,y+.20);
        }
        assert(c.Preserved(c.Source,c.Identity,b));
        ++stones;
    }
    Coast::ScatterShingle(w.Field,fit.Course,[&](const Coast::Shingle& p)
    {
        const double r=.20+.5*std::hypot(p.Height,p.Width,p.Length);
        assert(c.Preserved(c.Source,c.Identity,{p.X-r,p.Y-r,p.X+r,p.Y+r}));
        ++gravel;
    });
    assert(c.Counts.Boulders==stones && c.Counts.Shingle==gravel);
    const auto& s=c.Floor;
    const auto f=s.Indices();
    const auto p=s.Positions();
    for (auto r:s.Replacements())
    for(int k=r.First;k<r.First+r.Count;k+=3)
    {
        const auto& a=p[f[k]];const auto& b=p[f[k+1]];const auto& d=p[f[k+2]];
        const double x=(a.X+b.X+d.X)/300.,y=(a.Y+b.Y+d.Y)/300.;
        const auto hit=*s.SampleCm(c.Identity,x*100.,y*100.);
        assert(!c.Preserved(c.Source,c.Identity,{x,y,x,y}));
        const auto site=*w.At(x,y);
        assert(site.ChannelM>18. && site.CoastM>24. && hit.HeightCm>120.);
        const double now=std::hypot(hit.NX,hit.NY)/hit.NZ;
        flips+=(std::tan(site.SlopeRad)<=V::Footing::MaxGrade)!=(now<=V::Footing::MaxGrade);
    }
    std::printf("verified %d rock hulls, %d shingle, %.3f threshold flips on unoccupied faces=%d\n",
        stones,gravel,V::Footing::MaxGrade,flips);
    assert(flips>0);
}

#if defined(TERRA_CONTACT_TRIAL) && WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CorriesContacts.inl"
#endif

static void RibCost(const V::World& w,std::span<const S::Tile> route)
{
    using namespace S::Cover;
    Grid reference;
    S::Totals all;
    assert(reference.Ribs(w,all));
    int compared=0;
    auto check=[&](std::span<const S::Tile> tiles)
    {
        Grid window;
        S::Totals local;
        assert(window.Ribs(w,local,tiles));
        for(auto a:tiles)
        for(int j=0;j<12;++j)
        for(int i=0;i<12;++i)
        {
            const int k=V::Index(128+T::West(a.X)/4+i,128+T::South(a.Y)/4+j);
            assert(reference.Flags(k)==window.Flags(k));
            ++compared;
        }
    };
    // Each tile alone exercises four edges even where adjacent
    // ownership would otherwise hide an undersized search.
    for(int y=-9;y<10;++y)
    for(int x=-10;x<10;++x)
    {
        const S::Tile one{x,y,1};
        check({&one,1});
    }
    check(route);
    int localCount=0;
    auto measure=[&](std::span<const S::Tile> tiles)
    {
        Grid window;
        S::Totals count;
        const auto start=Clock::now();
        assert(window.Ribs(w,count,tiles));
        const auto elapsed=Elapsed(start);
        if (!tiles.empty()) localCount=count.Scarps;
        else assert(count.Scarps==all.Scarps);
        return elapsed;
    };
    std::array<double,9> full{},local{};
    for(int i=0;i<9;++i)
    {
        if (i%2) {local[i]=measure(route);full[i]=measure({});}
        else {full[i]=measure({});local[i]=measure(route);}
    }
    std::sort(local.begin(),local.end());
    std::sort(full.begin(),full.end());
    std::printf("rib cells %d full %d scoped %d medians %.4f -> %.4f ms\n",compared,all.Scarps,localCount,
        full[4],local[4]);
    assert(localCount>0 && localCount<all.Scarps);
}

static void Coverage(const V::World& w)
{
    TerrainCheck::River fit(w);
    const S::Ticket ticket{{{9,8,7,6},w.Field.Seed,w.Digest,w.Producer,T::Revision,1,1,1,0,888,8,1.},3,4,2};
    const std::array<S::Box,2> exclusions{{{12.,16.,16.,20.},{-10.,-10.,0.,-8.}}};
    const S::Rights rights{{true,true,true},true,true,true};
    auto old=ticket;
    old.Base.RecipeVersion=7;
    assert(!S::Survey::Capture(w,old,fit.Course,fit.Budget));
    const double supply=fit.Budget.Rate;
    fit.Budget.Rate=0.;
    assert(!S::Survey::Capture(w,ticket,fit.Course,fit.Budget));
    fit.Budget.Rate=supply;
    const auto start=Clock::now();
    const auto proof=S::Survey::Capture(w,ticket,fit.Course,fit.Budget);
    std::printf("signed %.3f ms\n",Elapsed(start));
    assert(proof);
    // The actual fresh study has no test road or structure. Require
    // an independently signed, explicitly empty footprint set.
    auto empty=ticket;
    ++empty.Base.Exclusions;
    ++empty.Footprints;
    empty.External=0;
    // Native tangent reported by 113-SupportsA, to eight places.
    // Core must still read the current character's exact movement limit.
    empty.Base.WalkGrade=.99183330;
    const auto stock=S::Survey::Capture(w,empty,fit.Course,fit.Budget);
    assert(stock);
    fit.Stock(w);
    Mesh m(w,fit);
    std::vector<S::Tile> tiles;
    const auto plan=Plan(w);
    Trial(w,m,fit,plan);
    for(const auto& a:plan) tiles.push_back({a.X,a.Y,a.SpacingM});
    RibCost(w,tiles);
    {
        assert(!stock->Stage<Vec>(w,empty,rights,tiles,{},fit.Course,m.Faces,m.P));
        const auto startEmpty=Clock::now();
        const auto ready=stock->Stage<Vec>(w,empty,rights,tiles,std::span<const S::Box>{},fit.Course,m.Faces,m.P);
        assert(ready && !ready->Current(ticket,ready->Identity) && !ready->Counts.ProtectedOther);
        const auto& floor=ready->Floor;
        const auto& stats=floor.Stats();
        assert(stats.Shape==(w.Field.Seed==204?0x1c7c1929u:0x962f9de9u));
        std::printf("no external %08x shape=%08x ms=%.3f cells=%d added=%d moved=%d changedFaces=%d bytes=%zu\n",
            ready->Identity.Layout,stats.Shape,Elapsed(startEmpty),stats.Cells,stats.Added,
            stats.Changed,stats.Triangles,floor.Bytes());
        Frames(floor,ready->Identity);
        Verify(w,m,floor,ready->Identity,false);
        Supports(w,fit,*ready);
        Boundaries(floor,ready->Identity,m,fit);
        if (w.Field.Seed==232) Windows(floor,ready->Identity);
    }
#if defined(TERRA_CONTACT_TRIAL) && WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.Field.Seed==232) Bridge::Check(w,empty,rights,tiles,m,fit);
#endif
    const auto go=Clock::now();
    const auto result=proof->Stage<Vec>(w,ticket,rights,tiles,exclusions,fit.Course,m.Faces,m.P);
    assert(result);
    const auto& s=result->Floor;
    const auto id=result->Identity;
    assert(result->Current(ticket,id));
    const auto& st=s.Stats();
    const auto& n=result->Counts;
    std::printf("mask %08x rocks=%d shingle=%d ribs=%d water=%d stock=%d other=%d eligible=%d ms=%.3f\n",
        id.Layout,n.Boulders,n.Shingle,n.Scarps,n.ProtectedWater,n.ProtectedStock,n.ProtectedOther,
        n.Eligible,Elapsed(go));
    std::printf("%08x cells=%d diff=%d added=%d triangles=%d max=%.4f bytes=%zu scratch=%zu stamp=%08x\n",
        w.Digest,st.Cells,st.Changed,st.Added,st.Triangles,st.MaxOffsetM,s.Bytes(),st.WorkBytes,st.Shape);
    Frames(s,id);
    Verify(w,m,s,id);
    Boundaries(s,id,m,fit);
    assert(st.Shape==(w.Field.Seed==204?0xff1b45b0u:0x5b2f1579u));
    assert(n.Eligible+n.ProtectedStock+n.ProtectedOther+n.ProtectedWater==int(tiles.size())*144);
    for(auto b:exclusions) assert(result->Preserved(ticket,id,b));
    Supports(w,fit,*result);
    auto stale=ticket;
    ++stale.Water;
    assert(!result->Current(stale,id) && !result->Preserved(stale,id,exclusions[0]));
    const auto build=[&](const S::Ticket& key,S::Rights g,std::optional<std::span<const S::Box>> boxes)
    {
        return proof->Stage<Vec>(w,key,g,tiles,boxes,fit.Course,m.Faces,m.P);
    };
    {
        // Same signed fit and ticket, different selected geometry.
        const int spacing=tiles[0].SpacingM;
        tiles[0].SpacingM=3-spacing;
        const auto alternate=build(ticket,rights,exclusions);
        tiles[0].SpacingM=spacing;
        assert(alternate && alternate->Identity.Layout!=id.Layout);
        assert(!alternate->Current(ticket,id) && !result->Current(ticket,alternate->Identity));
        assert(!alternate->Preserved(ticket,id,exclusions[0]));
        assert(!s.SampleCm(alternate->Identity,1800.,0.));
    }
    assert(!result->Preserved(ticket,id,S::Cover::Rib(12.,16.,{})));
    assert(result->Preserved(ticket,id,S::Cover::Rib(14.,18.,{0.,1.,1.,1.})));
    assert(!build(stale,rights,exclusions));
    stale=ticket;
    ++stale.Footprints;
    assert(!build(stale,rights,exclusions));
    stale=ticket;
    ++stale.Base.Lifetime;
    assert(!build(stale,rights,exclusions));
    assert(!build(ticket,rights,{}) && !build(ticket,rights,std::span<const S::Box>{}));
    for (int missing=0;missing<6;++missing)
    {
        auto g=rights;
        bool* flags[]={&g.Generation.FreshUnedited,&g.Generation.BeforePlacement,&g.Generation.AllExclusions,
            &g.StockAssets,&g.ConfirmedSwashLimit,&g.NoOtherWater};
        *flags[missing]=false;
        assert(!build(ticket,g,exclusions));
    }
    auto bad=exclusions;
    bad[1].MaxY=-12.;
    assert(!build(ticket,rights,bad));
    bad[1]={-512.,-512.,512.,512.};
    assert(!build(ticket,rights,bad));
    auto& river=fit.Course;
    const auto last=river.Count-1;
    const double wide=river.Width[last];
    river.Width[last]=wide+.01;
    assert(!build(ticket,rights,exclusions));
    river.Width[last]=wide;
    --river.Count;
    assert(!build(ticket,rights,exclusions));
    ++river.Count;
    const auto stone=fit.Rocks[0];
    fit.Rocks[0].Top+=.001;
    assert(!build(ticket,rights,exclusions));
    fit.Rocks[0]=stone;
    const auto begin=Clock::now();
    const auto second=build(ticket,rights,exclusions);
    assert(second && second->Identity==id && second->Floor.Stats().Shape==st.Shape);
    std::printf("replay %.3f ms\n",Elapsed(begin));
    const auto& other=second->Floor;
    assert(std::equal(s.Positions().begin(),s.Positions().end(),other.Positions().begin(),other.Positions().end()));
    assert(std::equal(s.Indices().begin(),s.Indices().end(),other.Indices().begin(),other.Indices().end()));
}

#include "HeadwallSight.inl"
#include "TorSight.inl"

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Raster();
    const auto till=V::Till::Generate({204,512.,84.});
    Coverage(till);
    const auto corries=V::Corries::Generate({232,512.,84.});
    Coverage(corries);
    Headwall(corries);
    Ridge(till,false);
    Ridge(till,true);
}
