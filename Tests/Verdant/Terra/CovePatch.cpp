#include "../../../Source/UnwrittenLands/Verdant/Terra/CovePatch.h"
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include "../../../Source/UnwrittenLands/Performance/Ground/BedLayout.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <map>
#include <numbers>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace V=Terra::Valley;
namespace C=V::Cove;
using Clock=std::chrono::steady_clock;
struct Vec { double X,Y,Z; };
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
    // and deferred FBedLayout seams. Only the source XY topology and the
    // dry parent heights enter the adapter.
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
                layout.Include(i,j);
        }
        assert(layout.Finish(d));
        std::map<std::pair<int,int>,int> ids;
        Pending jobs;
        std::vector<int> scratch((d+1)*(d+1));
        auto node=[&](int i,int j,int,bool){
            auto [it,created]=ids.try_emplace({i,j},int(P.size()));
            if (created)
            {
                const double x=i*r.Pitch,y=j*r.Pitch;
                P.push_back({100.*x,100.*y,100.*r.Vertex(w.Field,x,y,w.At(x,y)->ElevationM).Bed});
            }
            return it->second;
        };
        for (int y=-128;y<128;++y)
        for (int x=-128;x<128;++x)
        {
            const int k=(y+128)*257+x+128;
            if (layout.IsPatch(k))
                Coast::RillPatch(x,y,d,scratch.data(),0,node,[&](int u,int v,int t){Faces.Append({u,v,t});});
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

static void Camera(const V::World& w,const C::Change& change)
{
    const auto floor=[&](double x,double y){
        return change.FloorM(change.Id,x,y).value_or(w.At(x,y)->ElevationM);
    };
    const double aim=floor(57.,40.);
    double clearance=100.,sight=100.,direct=100.,low=100.,high=0.;
    const double control=w.At(57.,40.)->ElevationM;
    const double focus=std::max(control,aim)+.01;
    assert(std::abs(aim-w.At(57.,40.)->ElevationM)>.16);
    for (int i=0;i<=48;++i)
    {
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
            if (!n) clearance=std::min(clearance,z-std::max(a,b));
            if (n<128) direct=std::min({direct,std::lerp(38.9,control,t)-a,std::lerp(38.9,aim,t)-b});
            sight=std::min({sight,z-a,z-b});
        }
    }
    std::printf("actual sight gap %.6f m projected separation %.3f..%.3f px\n",direct,low,high);
    assert(clearance>1.5 && sight>0. && direct>0. && low>20.);
    std::printf("aim=%.4f control=%.4f clearance=%.4f line=%.6f\n",
        aim,w.At(57.,40.)->ElevationM,clearance,sight);
}

int main(int argc,char** argv)
{
    assert(argc==2);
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
    Camera(w,change);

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
    std::puts("PASS cove patch, fit, mask, stale denial, seam, CPU hit and 4 m exterior");
}
