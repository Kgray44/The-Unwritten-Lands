#include "../../../Source/UnwrittenLands/Verdant/Terra/CoveBoundary.h"
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include "../../../Source/UnwrittenLands/Performance/Ground/BedLayout.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <map>
#include <numbers>
#include <string_view>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace V=Terra::Valley;
namespace C=V::Cove;
using Clock=std::chrono::steady_clock;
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
    Coast::Rill River;
    std::vector<std::pair<int,int>> Wet;

    // Repeat the fresh trial's coarse order, actual RillPatch subdivisions
    // and deferred FBedLayout seams. Match the tidal tail, near-mouth
    // minimum fall and per-cell projection ranges from BuildCreek.
    // Flow-only rock diversion and discharge do not modify RillVertex::Bed.
    explicit Mesh(const V::World& w)
    {
        for (int k=0;k<V::Count;++k)
        {
            P.push_back({V::X(k)*100.,V::Y(k)*100.,w.HeightCm(k)});
            if (w.HeightCm(k)<=0. && std::abs(V::X(k)-72)<96 && std::abs(V::Y(k)-24)<96)
                Wet.emplace_back(V::X(k),V::Y(k));
        }
        auto& r=River;
        r.Build(w.Field,w.Course,[&](int k){return w.HeightCm(k);},true,true,true);
        r.FocusRapids();
        const int mouth=r.Count-1,d=r.Divisions;
        const auto a=r.Path[mouth],b=r.Path[mouth-3];
        const double len=std::hypot(a.X-b.X,a.Y-b.Y);
        for (int j=1;j<=24 && r.Count<Coast::BendCapacity;++j)
        {
            const double run=j*1.25,x=a.X+run*(a.X-b.X)/len,y=a.Y+run*(a.Y-b.Y)/len;
            const double z=w.At(x,y)->ElevationM;
            if (z>.02 || z< -1.65) break;
            const int i=r.Count++;
            r.Path[i]={x,y,-.012*run,a.Along+run};
            r.Width[i]=std::min(Coast::Rill::MaxWidth-.09,r.Width[mouth]+.042*run);
            r.Stone[i]=r.Stone[mouth];
            r.Apron[i]=r.Apron[mouth];
        }
        for (int i=mouth-1;i>=0 && r.Path[i].Z<.69;--i)
            r.Path[i].Z=std::max(r.Path[i].Z,r.Path[i+1].Z+.002);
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
        auto node=[&](int i,int j,const std::pair<int,int>& range,bool){
            auto [it,created]=ids.try_emplace({i,j},int(P.size()));
            if (created)
            {
                const double x=i*r.Pitch,y=j*r.Pitch;
                const auto f=Coast::RillFace(double(i)/d,double(j)/d);
                const int k=V::Index(f.X+128,f.Y+128);
                const double cm=f.At(w.HeightCm(k),w.HeightCm(k+f.Step),w.HeightCm(k+257*f.Step));
                const auto v=r.Vertex(w.Field,x,y,.01*cm,range.first,range.second);
                P.push_back({100.*x,100.*y,100.*v.Bed});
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
        assert(P.size()==129673 && Faces.size()==257700*3);
    }

    Terra::Boundary Sample(const V::World& w,int x,int y) const
    {
        // Lower bound to any connected shoreline triangle by subtracting
        // a full cell diagonal from distance to its first wet corner.
        double sea=64.*64.,course=1.e9;
        for (auto [u,v]:Wet) sea=std::min(sea,double((x-u)*(x-u)+(y-v)*(y-v)));
        sea=std::max(0.,std::sqrt(sea)-std::sqrt(32.));
        for (int i=1;i<River.Count;++i)
        {
            const auto a=River.Path[i-1],b=River.Path[i];
            const double u=b.X-a.X,v=b.Y-a.Y;
            const double t=std::clamp(((x-a.X)*u+(y-a.Y)*v)/(u*u+v*v),0.,1.);
            const double dx=x-a.X-t*u,dy=y-a.Y-t*v;
            course=std::min(course,dx*dx+dy*dy);
        }
        course=std::sqrt(course)-Coast::Rill::Margin;
        assert(course>16.);
        return {w.At(x,y)->ElevationM,true,true,sea,course,std::min(sea,course)};
    }
};

static void Verify(const V::World& w,const Mesh& mesh,const C::Change& change,
                   const std::vector<C::Exclusion>& areas)
{
    const auto& id=change.Id;
    std::map<std::pair<int,int>,std::pair<int,int>> edges;
    std::map<int,Vec> points;
    std::vector<bool> visited(change.Points.size());
    const auto vertex=[&](int k)->Vec{
        if (k<V::Count) return mesh.P.at(k);
        return points.at(k);
    };
    int added=0;
    for (auto p:change.Points)
    {
        Vec pos{100.*p.X,100.*p.Y,p.Zcm};
        if (p.Index<id.Vertices)
        {
            const auto v=mesh.P.at(p.Index);
            assert(v.X==pos.X && v.Y==pos.Y && v.Z==pos.Z);
        }
        else
        {
            assert(p.Index==id.Vertices+added && (p.X%4 || p.Y%4));
            assert(points.emplace(p.Index,pos).second);
            ++added;
        }
    }
    assert(added==change.Added);
    auto edge=[&](int a,int b){
        auto& e=edges[std::minmax(a,b)];
        ++e.first;
        e.second+=a<b?1:-1;
    };
    int replaced=0,first=0,changed=0,samples=0;
    double maxError=0.,maxAngle=0.,meanAngle=0.,before=0.,after=0.;
    for (int h=0;h<C::Parents;++h)
    {
        const auto& group=change.Map[h];
        const int slot=group.Slot;
        const int x=C::West+4*(h/2%C::Cells),y=C::South+4*(h/2/C::Cells);
        const int u=mesh.Faces.at(slot),v=mesh.Faces.at(slot+1),t=mesh.Faces.at(slot+2);
        if (!group.Count)
        {
            edge(u,v);edge(v,t);edge(t,u);
            continue;
        }
        for (auto box:areas)
            assert(box.MaxX<x || box.MinX>x+4 || box.MaxY<y || box.MinY>y+4);
        assert(group.First==first);
        first+=group.Count;
        ++replaced;
        const double original=std::tan(w.At(x+1+2*(h%2),y+1+2*(h%2))->SlopeRad);
        int area=0;
        for (int n=group.First;n<group.First+group.Count;n+=3)
        {
            auto point=[&](int j){
                const int k=change.Indices.at(j);
                visited.at(k)=true;
                const auto p=change.Points.at(k);
                assert(p.X>=x && p.X<=x+4 && p.Y>=y && p.Y<=y+4);
                assert(h%2?p.X+p.Y>=x+y+4:p.X+p.Y<=x+y+4);
                return p;
            };
            const auto a=point(n),b=point(n+1),c=point(n+2);
            edge(a.Index,b.Index);edge(b.Index,c.Index);edge(c.Index,a.Index);
            const int bx=b.X-a.X,by=b.Y-a.Y,cx=c.X-a.X,cy=c.Y-a.Y;
            const int twice=by*cx-bx*cy;
            assert(twice>0);
            area+=twice;
            const double bz=.01*(b.Zcm-a.Zcm),cz=.01*(c.Zcm-a.Zcm);
            const double grade=std::hypot(by*cz-cy*bz,cx*bz-bx*cz)/twice;
            assert((grade<=id.Key.WalkGrade)==(original<=id.Key.WalkGrade));
            const double angle=std::abs(std::atan(grade)-std::atan(original))*180./std::numbers::pi;
            maxAngle=std::max(maxAngle,angle);
            meanAngle+=angle*twice;
            before=std::max(before,original);
            after=std::max(after,grade);
            changed+=angle>1.e-7;
            for (int q=0;q<=4;++q)
            for (int s=0;s<=4-q;++s)
            {
                const int l=4-q-s;
                const double px=(a.X*q+b.X*s+c.X*l)*.25,py=(a.Y*q+b.Y*s+c.Y*l)*.25;
                const auto f=change.FloorM(id,px,py);
                const double actual=f.value_or(w.At(px,py)->ElevationM);
                if (!f) assert(std::fmod(px,4.)==0. || std::fmod(py,4.)==0.);
                const double expected=.0025*(a.Zcm*q+b.Zcm*s+c.Zcm*l);
                maxError=std::max(maxError,std::abs(actual-expected));
                ++samples;
            }
        }
        assert(area==16);
    }
    int exterior=0;
    for (const auto& [e,stats]:edges)
    {
        if (stats.first==2) {assert(stats.second==0);continue;}
        const auto a=vertex(e.first),b=vertex(e.second);
        assert(stats.first==1);
        assert((a.X==b.X && (a.X==4800. || a.X==9600.)) ||
               (a.Y==b.Y && (a.Y==0. || a.Y==4800.)));
        assert(std::abs(a.X-b.X)+std::abs(a.Y-b.Y)==400.);
        ++exterior;
    }
    assert(first==int(change.Indices.size()) && exterior==48 && maxError<1.e-10 && changed>0);
    assert(std::all_of(visited.begin(),visited.end(),[](bool v){return v;}));
    std::printf("replace=%d/%d faces=%zu delta=%d slope_changed=%d max_deg=%.4f->%.4f "
        "mean_abs_deg=%.4f peak_abs_deg=%.4f samples=%d error_m=%.4g\n",replaced,C::Parents,
        change.Indices.size()/3,int(change.Indices.size()/3)-replaced,changed,
        std::atan(before)*180./std::numbers::pi,std::atan(after)*180./std::numbers::pi,
        meanAngle/(replaced*16),maxAngle,samples,maxError);
}

using Candidate=C::Surface<Vec>;
static void Camera(const V::World& w,const C::Change& change,const Candidate& s)
{
    const auto floor=[&](double x,double y){
        const auto z=s.SampleCm(change.Id,x*100.,y*100.);
        assert(z);
        const double reference=change.FloorM(change.Id,x,y).value_or(w.At(x,y)->ElevationM);
        assert(std::abs(reference-z->HeightCm*.01)<1.e-10);
        return z->HeightCm*.01;
    };
    const double aim=floor(57.,40.);
    double clearance=100.,sight=100.,direct=100.,low=100.,high=0.;
    const double control=w.At(57.,40.)->ElevationM;
    const double focus=std::max(control,aim)+.01;
    assert(std::abs(aim-w.At(57.,40.)->ElevationM)>.16);
    std::vector<double> forward;
    int matched=0;
    for (int step=0;step<98;++step)
    {
        const int i=step<=48?step:97-step;
        const double eyeX=56.+2.*i/48.;
        // Project each actual surface with a fixed eye, aim and 83° horizontal lens.
        const double range=std::hypot(eyeX-57.,2.);
        const auto project=[&](double h){
            return 640.*std::tan(std::atan2(h-38.9,range)-std::atan2(focus-38.9,range))/
                std::tan(41.5*std::numbers::pi/180.);
        };
        const double separation=std::abs(project(control)-project(aim));
        low=std::min(low,separation);
        high=std::max(high,separation);
        for (int n=0;n<=128;++n)
        {
            const double t=n/128.,x=std::lerp(eyeX,57.,t),y=38.+2.*t;
            const double z=std::lerp(38.9,focus,t);
            const double a=w.At(x,y)->ElevationM,b=floor(x,y);
            if (step<=48) forward.push_back(b);
            else {assert(forward.at(i*129+n)==b);++matched;}
            if (!n) clearance=std::min(clearance,z-std::max(a,b));
            if (n<128) direct=std::min({direct,std::lerp(38.9,control,t)-a,std::lerp(38.9,aim,t)-b});
            sight=std::min({sight,z-a,z-b});
        }
    }
    assert(matched==49*129);
    std::printf("staged forward and reverse matched=%d\n",matched);
    std::printf("actual sight gap %.6f m projected separation %.3f..%.3f px\n",direct,low,high);
    assert(clearance>1.5 && sight>0. && direct>0. && low>20.);
    std::printf("aim=%.4f control=%.4f clearance=%.4f line=%.6f\n",
        aim,w.At(57.,40.)->ElevationM,clearance,sight);
}

// Independent reconstruction from the original buffer plus the compact
// proposal. Audit even the skirt indices that SampleGround must reject.
static void CheckSurface(const Candidate& s,const Mesh& m,const C::Change& change)
{
    const auto& p=change.Id;
    const auto pos=s.Positions();
    const auto faces=s.Indices();
    const auto offsets=s.CellOffsets();
    assert(s.Current(p) && offsets.size()==65537 && offsets.front()==0 && offsets.back()==int(faces.size()));
    assert(pos.size()==m.P.size()+change.Added && std::equal(m.P.begin(),m.P.end(),pos.begin()));
    assert(!s.Final(-3) && !s.Final(1) && !s.Final(p.Indices));
    assert(!s.Parent(-3) && !s.Parent(2) && !s.Parent(int(faces.size())));
    for (auto v:change.Points) assert((pos[v.Index]==Vec{100.*v.X,100.*v.Y,v.Zcm}));
    std::map<int,C::Range> splices;
    for (auto r:change.Map) if (r.Count) assert(splices.emplace(r.Slot,r).second);
    assert(splices.size()==s.Replacements().size());
    int to=0,kept=0,protectedBed=0;
    for (int slot=0;slot<p.Indices;slot+=3)
    {
        const auto it=splices.find(slot);
        const bool keep=it==splices.end();
        const int count=keep?3:it->second.Count;
        assert((s.Final(slot)==C::Range{slot,to,count}));
        if (keep)
        {
            ++kept;
            if (m.Faces[slot]>=V::Count) ++protectedBed;
        }
        for (int i=0;i<count;++i)
        {
            const int original=keep?m.Faces[slot+i]:
                change.Points.at(change.Indices.at(it->second.First+i)).Index;
            assert(faces[to+i]==original);
            if (i%3==0) assert((s.Parent(to+i)==C::Range{slot,to,count}));
        }
        to+=count;
    }
    assert(to==int(faces.size()) && protectedBed>120000);
    int probes=0,regular=0,transition=0,dense=0,fans=0,dry=0,skirt=0;
    double err=0.,angle=0.;
    for (int k=0;k<65536;++k)
    {
        const int i=k%256,j=k/256;
        const bool out=i<8 || i>=248 || j<8 || j>=248;
        assert(offsets[k]<offsets[k+1]);
        for (int n=offsets[k];n<offsets[k+1];n+=3)
        {
            const Vec a=pos[faces[n]],b=pos[faces[n+1]],c=pos[faces[n+2]];
            const double x=(a.X+b.X+c.X)/3.,y=(a.Y+b.Y+c.Y)/3.;
            assert(int(x/400.+128.)==i && int(y/400.+128.)==j);
            const auto hit=s.SampleCm(p,x,y);
            if (out) {assert(!hit);++skirt;continue;}
            const auto r=*s.Parent(n);
            assert(hit && hit->Slot==n && hit->SourceSlot==r.Slot && hit->Refined==(r.Count!=3));
            assert(std::abs(hit->U-1./3.)<1.e-11 && std::abs(hit->V-1./3.)<1.e-11);
            const auto& h=*hit;
            const auto normal=[&](Vec v)
            {
                return std::abs(h.NX*(v.X-a.X)+h.NY*(v.Y-a.Y)+h.NZ*(v.Z-a.Z));
            };
            angle=std::max({angle,normal(b),normal(c)});
            assert(h.NZ>0. && std::abs(h.NX*h.NX+h.NY*h.NY+h.NZ*h.NZ-1.)<1.e-12);
            err=std::max(err,std::abs(h.HeightCm-(a.Z+b.Z+c.Z)/3.));
            ++probes;
            if (h.Refined)
            {
                const double area=(c.X-a.X)*(b.Y-a.Y)-(b.X-a.X)*(c.Y-a.Y);
                if (area==10000.) ++regular; else ++transition;
            }
            else if (offsets[k+1]-offsets[k]==1536) ++dense;
            else if (offsets[k+1]-offsets[k]>6) ++fans;
            else ++dry;
            // Long boundary joins, shared diagonals and creek-centroid fans.
            const Vec corners[]={a,b,c};
            for (int edge=0;edge<6;++edge)
            {
                const auto& v=corners[edge%3];
                const auto& other=corners[(edge+int(edge>=3))%3];
                const double u=(v.X+other.X)/2.,t=(v.Y+other.Y)/2.;
                const auto z=s.SampleCm(p,u,t);
                if (u>=48000. || t>=48000.) {assert(!z);continue;}
                assert(z);
                err=std::max(err,std::abs(z->HeightCm-(other.Z+v.Z)/2.));
                ++probes;
            }
        }
    }
    std::printf("complete verts=%zu tris=%zu kept=%d protected=%d fine=%d transition=%d "
        "creek=%d fan_zone=%d coarse=%d cutoff=%d probes=%d max_cm=%.3g normal_dot=%.3g bytes=%zu\n",
        pos.size(),faces.size()/3,kept,protectedBed,regular,transition,dense,fans,dry,skirt,probes,
        err,angle,s.Bytes());
    assert(err<1.e-8 && angle<1.e-9 && dense && fans && dry && regular && transition && skirt);
    for (double t:{-48000.01,-48000.,47999.99,48000.,51000.,double(NAN),double(INFINITY)})
    {
        const bool valid=t>=-48000. && t<48000.;
        assert(bool(s.SampleCm(p,t,40.))==valid && bool(s.SampleCm(p,40.,t))==valid);
    }
}

template<class Read>
static void Complete(const V::World& w,Mesh& m,const C::Change& change,
                     const std::vector<C::Exclusion>& masks,const Read& read,bool mixed)
{
    const auto& p=change.Id;
    const auto begin=Clock::now();
    const auto stage=[&](const C::Permit& permit)
    {
        return Candidate::Stage(w,permit,m.Faces,m.P,masks,read);
    };
    const auto s=stage(p);
    const auto elapsed=[](auto t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();};
    const double first=elapsed(begin);
    assert(s);
    CheckSurface(*s,m,change);
    const auto hit=s->SampleCm(p,5700.,4000.);
    assert(hit && hit->Refined!=mixed && std::abs(hit->HeightCm-(mixed?3725.5:3709.))<1.e-8);
    if (mixed)
    {
        for (auto q:{Vec{5700.,4006.,0.},Vec{5410.,3804.,0.},Vec{6200.,3800.,0.}})
        {
            const auto z=s->SampleCm(p,q.X,q.Y);
            assert(z && !z->Refined);
            assert(std::abs(z->HeightCm-100.*w.At(q.X*.01,q.Y*.01)->ElevationM)<1.e-9);
        }
        return;
    }
    Camera(w,change,*s);
    auto stale=p;
    ++stale.GeometryRevision;
    assert(!s->Current(stale) && !s->SampleCm(stale,5700.,4000.));
    stale=p; ++stale.Key.Exclusions;
    assert(!s->Current(stale));
    stale=p; stale.Key.Patch.Version=7;
    assert(!stage(stale) && !s->SampleCm(stale,5700.,4000.));
    stale=p; ++stale.Key.Patch.Digest;
    assert(!stage(stale));
    stale=p; stale.SurveyComplete=false;
    assert(!stage(stale));
    assert(!Candidate::Stage(w,p,s->Indices(),s->Positions(),masks,read));
    const double saved=m.P[V::Count].Z;
    m.P[V::Count].Z=NAN;
    assert(!stage(p));
    m.P[V::Count].Z=saved;
    std::swap(m.Faces[1],m.Faces[2]);
    assert(!stage(p));
    std::swap(m.Faces[1],m.Faces[2]);
    // Duplicate a fan triangle in place of its equal-area neighbour.
    bool fan=false;
    for (int n=0;n+6<=p.Indices;n+=3)
    {
        if (m.Faces[n]<V::Count || m.Faces[n]!=m.Faces[n+3] ||
            m.Faces[n+1]<V::Count || m.Faces[n+2]<V::Count || m.Faces[n+5]<V::Count) continue;
        const int b=m.Faces[n+4],c=m.Faces[n+5];
        m.Faces[n+4]=m.Faces[n+1];
        m.Faces[n+5]=m.Faces[n+2];
        assert(!stage(p));
        m.Faces[n+4]=b;
        m.Faces[n+5]=c;
        fan=true;
        break;
    }
    assert(fan);
    assert(s->Positions()[V::Count].Z==saved && s->Indices()[1]==m.Faces[1]);
    assert(w.Digest==C::Trial.Digest && w.Producer==C::Trial.Producer);
    std::vector<double> ms;
    auto same=[](auto a,auto b){return std::equal(a.begin(),a.end(),b.begin(),b.end());};
    std::vector<C::Exclusion> reversed(masks.rbegin(),masks.rend());
    for (int pass=0;pass<20;++pass)
    {
        const auto t=Clock::now();
        const auto result=Candidate::Stage(w,p,m.Faces,m.P,reversed,read);
        ms.push_back(elapsed(t));
        assert(result && same(result->Indices(),s->Indices()) && same(result->Positions(),s->Positions()));
        assert(same(result->CellOffsets(),s->CellOffsets()) && same(result->Replacements(),s->Replacements()));
    }
    std::sort(ms.begin(),ms.end());
    const auto t=Clock::now();
    double checksum=0.;
    for (int n=0;n<100000;++n)
    {
        const auto h=s->SampleCm(p,4800.+(n*137%4800),n*173%4800);
        assert(h);
        checksum+=h->HeightCm;
    }
    std::printf("full stage first/p50/p95/max_ms=%.4f/%.4f/%.4f/%.4f 100k_patch_ms=%.4f sum=%.6f\n",
        first,ms[9],ms[18],ms.back(),elapsed(t),checksum);
}

#include "CoveBoundary.inl"
#include "CoveSwash.inl"

int main(int argc,char** argv)
{
    const bool swash=argc==3 && std::string_view(argv[2])=="--swash";
    assert(argc==2 || swash || (argc==3 && std::string_view(argv[2])=="--survey"));
    const auto w=V::GenerateCove({1166,512.,84.});
    assert(w.Valid() && w.Digest==C::Trial.Digest);
    Mesh mesh(w);
    std::ifstream input(argv[1]);
    std::vector<C::Exclusion> areas;
    std::array<int,5> totals{};
    int type;
    double x,y,r;
    while (input>>type>>x>>y>>r)
    {
        assert(r>0.);
        ++totals.at(type);
        areas.push_back({x-r,y-r,x+r,y+r});
    }
    assert(input.eof() && (totals==std::array<int,5>{8,60,368,8,299}));
    const C::Permit id{{C::Trial,{9,7,3,1},1,1,V::DetailRevision,.95},1,
                       int(mesh.P.size()),mesh.Faces.Num(),true,true};
    if (argc==3)
    {
        if (swash) SwashChecks(w,mesh,id,areas);
        else BoundaryChecks(w,mesh,id,areas);
        return 0;
    }
    const std::span<const Vec> pos(mesh.P);
    constexpr int side=C::Size+2*V::Detail::Collar;
    std::vector<Terra::Boundary> snapshot;
    const auto start=Clock::now();
    for (int j=-4;j<=52;++j)
    for (int i=-4;i<=52;++i) snapshot.push_back(mesh.Sample(w,C::West+i,C::South+j));
    auto read=[&](int i,int j){return snapshot.at((j+4-C::South)*side+i+4-C::West);};
    auto stage=[&](const C::Permit& p){return C::Prepare(w,p,mesh.Faces,pos,areas,read);};
    const auto finish=Clock::now();
    auto out=stage(id);
    std::printf("survey_ms=%.4f prepared=%d\n",std::chrono::duration<double,std::milli>(finish-start).count(),int(bool(out)));
    assert(out && out->Current(id));
    const auto& change=*out;
    int moved=0;
    double peak=0.;
    for (auto p:change.Points)
    {
        const double delta=std::abs(p.Zcm-.25*std::round(400.*w.At(p.X,p.Y)->ElevationM));
        if (delta>1.e-6) ++moved;
        if (delta>peak) { peak=delta; std::printf("peak %.3f cm at %d %d z=%.3f\n",peak,p.X,p.Y,p.Zcm*.01); }
    }
    std::printf("added=%d moved=%d points=%zu triangles=%zu bytes=%zu\n",change.Added,moved,
        change.Points.size(),change.Indices.size()/3,change.Bytes());
    Verify(w,mesh,change,areas);
    Complete(w,mesh,change,areas,read,false);
    BoundaryChecks(w,mesh,id,areas);

    assert(moved>200 && change.Added<1000 && peak<=16.5001);
    auto stale=id;
    ++stale.GeometryRevision;
    assert(!change.Current(stale) && !change.FloorM(stale,57.,40.));
    stale=id; ++stale.Key.Exclusions;
    assert(!change.Current(stale));
    stale=id; ++stale.Key.Overlay;
    assert(!change.Current(stale));
    stale=id; ++stale.Key.WorldId[1];
    assert(!change.Current(stale));
    stale=id; stale.Key.Patch.X=0;
    assert(!stage(stale));
    stale=id; stale.Key.Patch.Version=7;
    assert(!stage(stale));
    stale=id; stale.Approved=false;
    assert(!stage(stale));
    stale=id; stale.SurveyComplete=false;
    assert(!stage(stale));
    assert(!change.FloorM(id,47.,16.) && !change.FloorM(id,NAN,40.));
    assert(!C::Prepare(w,id,mesh.Faces,pos.first(5),areas,read));
    assert(!C::Prepare(w,id,mesh.Faces,pos.first(pos.size()-1),areas,read));
    assert(!C::Prepare(w,id,mesh.Faces,pos,areas,[](int,int){return Terra::Boundary{};}));
    const int k=C::Adapter::First+7*257+3;
    mesh.P.at(k).Z+=.1; // stale edited anchor, even if untouched
    assert(!stage(id));
    mesh.P.at(k).Z=w.HeightCm(k);
    const int slot=change.Map[0].Slot;
    const int previous=mesh.Faces[slot];
    mesh.Faces[slot]=V::Count; // Index of the first replacement bed node
    assert(!stage(id));
    mesh.Faces[slot]=previous;
    // All three vertices outside the window, triangle cuts through it.
    const int lower=V::Index(136,126);
    mesh.Faces.Append({lower,lower+17*257,lower+28});
    auto crossing=id;
    crossing.Indices+=3;
    assert(!stage(crossing));
    mesh.Faces.resize(id.Indices);

    // One thin road between sample rows, one isolated edit and one
    // unknown water mask. Keep the whole intersected support cells.
    areas.push_back({50.,40.05,76.,40.12});
    areas.push_back({54.05,38.02,54.13,38.09});
    auto masked=id;
    ++masked.Key.Exclusions;
    auto withheld=read(62,38);
    snapshot[(38+4)*side+62+4-C::West].WaterM.reset();
    const auto guarded=stage(masked);
    assert(guarded && !guarded->FloorM(masked,57.,40.06) && !guarded->FloorM(masked,54.1,38.04));
    assert(!guarded->FloorM(masked,62.,38.));
    Verify(w,mesh,*guarded,areas);
    Complete(w,mesh,*guarded,areas,read,true);
    snapshot[(38+4)*side+62+4-C::West]=withheld;
    areas.pop_back();areas.pop_back();
    std::reverse(areas.begin(),areas.end());
    std::vector<double> ms;
    for (int t=0;t<20;++t)
    {
        const auto begin=Clock::now();
        const auto replay=stage(id);
        ms.push_back(std::chrono::duration<double,std::milli>(Clock::now()-begin).count());
        assert(replay && replay->Indices==change.Indices && replay->Added==change.Added);
        assert(replay->Points==change.Points && replay->Map==change.Map);
    }
    std::sort(ms.begin(),ms.end());
    std::printf("stage snapshot p50/95/worst_ms=%.4f/%.4f/%.4f scratch=%zu snapshot=%zu\n",
        ms[9],ms[18],ms.back(),sizeof(Terra::Boundary)*C::Size*C::Size+
        sizeof(V::Detail::Fine)*V::Detail::Stride*V::Detail::Stride+sizeof(std::int16_t)*C::Size*C::Size,
        snapshot.size()*sizeof(Terra::Boundary)+areas.size()*sizeof(C::Exclusion));
    std::puts("PASS cove replacement, reconstructed creek, mesh lookup, fit, mask, stale denial, seam, CPU hit and 4 m exterior");
}
