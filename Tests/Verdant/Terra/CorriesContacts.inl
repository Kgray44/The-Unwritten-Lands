#include "Verdant/Terra/CorriesFloor.h"
#include "Verdant/Biosphere/Woodland.h"
#include "Verdant/Arbor/Broadleaf.h"
#include "CoastRoots.h"
#include "Verdant/Aesthetica/Catchment.h"
namespace Bridge
{
template<class Item>
struct Array:std::vector<Item>
{
    using std::vector<Item>::vector;
    int Num() const {return int(this->size());}
    int Requested=0;
    void Reserve(int n){this->reserve(n);Requested=n;}
    void Add(Item item){assert(!Requested || this->size()<this->capacity());this->push_back(item);}
    void Emplace(Vec d,bool){assert(this->size()<this->capacity());this->push_back(d);}
    const Item* GetData() const{return this->data();}
    void Reset(int n){this->clear();this->reserve(n);}
    void Append(const Item* p,int n){this->insert(this->end(),p,p+n);}
};
using Floor=T::CorriesFloor<Vec>;

static void Streams(const Mesh& m,const Floor& ready,bool high,bool tors)
{
    Array<Vec> bed(m.P.begin(),m.P.end()),normals(m.P.size()),tangents(m.P.size());
    Array<int> faces(m.Faces.begin(),m.Faces.end());
    Array<double> uv,bank,geo,deposit,color;
    for (const auto& p:m.P)
    {
        uv.Add(p.X);bank.Add(p.Y);geo.Add(p.Z);deposit.Add(p.X+p.Y);color.Add(.77);
    }
    auto append=[&]{return ready.Append(bed,faces,normals,uv,bank,geo,deposit,color,tangents,
        [](T::Blend b,double a,double u,double v){return b.Mix(a,u,v);});};
    const auto near=tors?ready.SampleCm(8414.,2023.):ready.SampleCm(14.,23.);
    assert(near && near->Refined);
    for (int k:{0,near->SourceSlot,faces.Num()-3})
    {
        std::swap(faces[k],faces[k+1]);
        assert(!append() && bed.size()==m.P.size() && faces.size()==m.Faces.size());
        std::swap(faces[k],faces[k+1]);
    }
    faces.pop_back();
    assert(!append());
    faces.push_back(m.Faces.back());
    const auto start=Clock::now();
    assert(append());
    const double elapsed=Elapsed(start);
    assert(!append());
    for(int requested:{bed.Requested,normals.Requested,tangents.Requested,uv.Requested,
        bank.Requested,geo.Requested,deposit.Requested,color.Requested}) assert(requested==bed.Num());
    for(size_t k=m.P.size();k<bed.size();++k)
    {
        assert(uv[k]==bed[k].X && bank[k]==bed[k].Y && deposit[k]==uv[k]+bank[k]);
        assert(std::abs(geo[k]-bed[k].Z)<=(high?180.00001:68.00001) && std::abs(color[k]-.77)<1.e-10);
        assert(normals[k].Z>0. && tangents[k].X>0.);
    }
    for(int k=0;k<faces.Num();k+=3)
    {
        const auto& a=bed[faces[k]];const auto& b=bed[faces[k+1]];const auto& c=bed[faces[k+2]];
        const auto x=(a.X+b.X+c.X)/3.,y=(a.Y+b.Y+c.Y)/3.;
        if (std::max(std::abs(x),std::abs(y))>=48000.) continue;
        const auto hit=ready.SampleCm(x,y);
        assert(hit && hit->Slot==k && std::abs(hit->HeightCm-(a.Z+b.Z+c.Z)/3.)<1.e-5);
    }
    std::printf("appended points=%d indices=%d scalar streams ms=%.3f\n",bed.Num(),faces.Num(),elapsed);
}

// Reuse the native pre-displacement habitat and mineral samplers.
// Water vertices stay in place. An added dry vertex must inherit zero
// bank weights and all other weights from its own coarse parent.
struct Pair
{
    double X,Y;
    Pair operator*(double t) const {return {t*X,t*Y};}
    Pair operator+(Pair other) const {return {X+other.X,Y+other.Y};}
};
struct Channels: Array<Pair>
{
    void Reset(){clear();}
    void Emplace(double x,double y){push_back({x,y});}
};

static void Materials(const V::World& w,const Mesh& m,const Floor& ready)
{
    Array<Vec> bed(m.P.begin(),m.P.end()),normals(m.P.size()),tangents(m.P.size());
    Array<int> faces(m.Faces.begin(),m.Faces.end());
    Channels habitat,bank,mineral,deposit;
    assert(Verdant::Aesthetica::FillCatchment(w,bed,habitat,Verdant::Wildwood::Habitat));
    assert(Verdant::FillValleyFields(w,bed,mineral,deposit));
    Array<double> colour;
    for(int k=0;k<bed.Num();++k)
    {
        bank.Emplace(k<V::Count?0.:1.,0.);
        colour.Add(double((k*13)%256));
    }
    assert(ready.Append(bed,faces,normals,habitat,bank,mineral,deposit,colour,tangents,
        [](T::Blend b,double a,double u,double v){return b.Mix(a,u,v);}));
    int count=0;
    for(int k=int(m.P.size());k<bed.Num();++k)
    {
        const auto& p=bed[k];
        const auto t=Coast::RillFace(p.X/400.,p.Y/400.);
        const int a=V::Index(t.X+128,t.Y+128),b=a+t.Step,c=a+t.Step*V::Width;
        for(const auto* stream:{&habitat,&mineral,&deposit})
        {
            const auto& values=*stream;
            assert(std::abs(t.At(values[a].X,values[b].X,values[c].X)-values[k].X)<1.e-7);
            assert(std::abs(t.At(values[a].Y,values[b].Y,values[c].Y)-values[k].Y)<1.e-7);
        }
        assert(bank[k].X==0. && bank[k].Y==0.);
        assert(std::abs(t.At(colour[a],colour[b],colour[c])-colour[k])<1.e-7);
        const auto n=normals[k],u=tangents[k];
        assert(n.Z>0. && u.X>0. && std::abs(n.X*u.X+n.Y*u.Y+n.Z*u.Z)<1.e-8);
        ++count;
    }
    assert(count==ready.Stats().Added);
    std::printf("verified inherited UVs and frames %d\n",count);
}

struct Axis
{
    double X,Y,Z;
    Axis operator*(double k) const {return {X*k,Y*k,Z*k};}
    Axis operator+(Axis v) const {return {X+v.X,Y+v.Y,Z+v.Z};}
    Vec Value() const {return {X,Y,Z};}
};
static void Seats(const Floor& ready,bool tors)
{
    int count=0,different=0;
    double peak=0.;
    const auto height=[&](double x,double y){return ready.SampleCm(x,y)->HeightCm;};
    for(int j=0;j<72;++j)
    for(int i=0;i<144;++i)
    {
        const double x=71.*i+17.+(tors?4800.:0.),y=67.*j-930.;
        const double angle=Coast::Unit(tors?204:232,i,j,4321)*6.28;
        const auto hit=*ready.SampleCm(x,y);
        if (!hit.Refined) continue;
        const Axis base{x,y,hit.HeightCm};
        const double a=std::cos(angle),b=std::sin(angle);
        const Axis u{a,b,-(a*hit.NX+b*hit.NY)/hit.NZ},v{-b,a,(b*hit.NX-a*hit.NY)/hit.NZ};
        const double coarse=Coast::MarramSeat(base,u,v,100.,height);
        const auto gap=ready.Seat(base.Value(),u.Value(),v.Value());
        assert(gap && *gap+1.e-6>=coarse);
        different+=*gap>coarse+.001;
        peak=std::max(peak,*gap-coarse);
        const Vec seated{x,y,hit.HeightCm-*gap};
        assert(*ready.Seat(seated,u.Value(),v.Value())<1.e-6);
        ++count;
    }
    assert(count>(tors?500:2000) && different>0);
    std::printf("root hulls=%d missed by 1 m lattice=%d peak=%.5f cm\n",count,different,peak);
}

// Swept XY for a 44 cm pawn against rotated stock capsules and
// conservative stone spheres. Keep the signed water masks out of the
// obstacle list. Verify a continuous floor corridor by covering each
// <=20 cm step with overlapping 54 cm half-width boxes.
static void Passage(const V::World& land,const Floor& floor,const std::vector<StockFixture::Rock>& bodies)
{
    auto clearance=[&](double x,double y,double u,double v)
    {
        double best=500.;
        for (const auto& m:bodies)
        {
            const double t=std::clamp(((m.X-x)*u+(m.Y-y)*v)/std::max(1.e-15,u*u+v*v),0.,1.);
            best=std::min(best,std::hypot(m.X-x-u*t,m.Y-y-v*t)-m.R-.44);
        }
        return best;
    };
    double grade=0.;
    int probes=0,fine=0;
    auto path=[&](double x,double y,double u=0.,double v=0.)
    {
        const int steps=int(std::ceil(std::hypot(u,v)*5.));
        for (int i=0;i<=steps;++i)
        {
            const double t=steps?double(i)/steps:0.,a=x+t*u,b=y+t*v;
            const auto hit=floor.SampleCm(100.*a,100.*b);
            const auto site=land.At(a,b);
            assert(hit && site && hit->HeightCm>120. && std::abs(100.*site->ElevationM-hit->HeightCm)<1.e-6);
            if (hit->Refined)
            {
                assert(site->NormalX==hit->NX && site->NormalY==hit->NY && site->NormalZ==hit->NZ);
                ++fine;
            }
            // For the ordinary coarse comparison, prove that every
            // face touched by the swept support was retained verbatim.
            if (land.Producer==V::Aretes::Producer && !land.TrialFloor)
                assert(floor.Preserved(a,b,.54));
            assert(floor.Roots(a,b,.54,.99183330));
            grade=std::max(grade,std::hypot(hit->NX,hit->NY)/hit->NZ);
            ++probes;
        }
        const double gap=clearance(x,y,u,v);
        assert(gap>0.);
        return gap;
    };
    const double origin=path(0.,0.);
    double starts=500.;
    for (int i=0;i<8;++i)
        starts=std::min(starts,path(-2.5*(i/3),2.5*((i+1)%3-1)));
    const double forward=path(0.,0.,47.718,0.);
    const double across=path(47.718,0.,0.,3.463);
    const double resume=path(47.718,3.463,8.84,0.);
    // Regression witness. The same lateral offset applied too early
    // would hit a trunk. Do not silently promote a whole walking strip.
    const double early=clearance(0.,3.5,47.718,0.);
    if (land.Producer==V::Tors::Producer || land.Producer==V::Aretes::Producer) assert(fine==0);
    else assert(early<0. && fine>0);
    std::printf("swept gaps m %.4f %.4f %.4f %.4f %.4f early=%.4f slots=%d/%d maxGrade=%.5f\n",
        origin,starts,forward,across,resume,early,fine,probes,grade);
}

static void Population(const V::World& w,const TerrainCheck::River& fit,const std::shared_ptr<const Floor>& ready,bool high)
{
    namespace F=Verdant::Wildwood;
    namespace B=Verdant::Biosphere::Woodland;
    namespace A=Verdant::Arbor::Stand;
    // Same accepted channel and stone masks as PlantWildwood. Traverse
    // in signed cell order and rebuild independently on each surface.
    std::vector<StockFixture::Rock> masks;
    constexpr double ex=1.1020941162109375,ey=.834791030883789,ez=.8763725280761719;
    const double length=std::hypot(ex,ey,ez);
    for(int i=0;i<=fit.Mouth;++i)
        masks.push_back({fit.Course.Path[i].X,fit.Course.Path[i].Y,13.});
    Coast::ScatterShingle(w.Field,fit.Course,[&](const Coast::Shingle& s)
    {
        const auto h=Coast::RillFace(s.X*4.,s.Y*4.);
        if (fit.Nodes.contains({h.X,h.Y}) && fit.Nodes.contains({h.X+h.Step,h.Y}) &&
            fit.Nodes.contains({h.X,h.Y+h.Step}))
            masks.push_back({s.X,s.Y,.5*length*std::max({s.Length/ex,s.Width/ey,s.Height/ez})});
    });
    const auto z=[&](int k){return w.HeightCm(k);};
    for(int j=-93;j<93;++j)
    for(int i=-93;i<93;++i)
    {
        Coast::StoneSite s;
        if (!Coast::BoulderAt(w.Field,i,j,true,z,s) || !V::BoulderSupported(8,s,z)) continue;
        const double yaw=s.Yaw*std::numbers::pi/180.,roll=s.Roll*std::numbers::pi/180.;
        const double a=-.022149391174316406*s.Scale;
        const double b=-.07550971984863281*s.ScaleY*std::cos(roll)+.09458621978759766*s.ScaleZ*std::sin(roll);
        masks.push_back({s.X+a*std::cos(yaw)-b*std::sin(yaw),s.Y+a*std::sin(yaw)+b*std::cos(yaw),
            length*std::max({s.Scale,s.ScaleY,s.ScaleZ})});
    }
    auto clear=[&](double x,double y,double r){
        for (const auto& m:masks)
            if ((x-m.X)*(x-m.X)+(y-m.Y)*(y-m.Y)<(r+m.R)*(r+m.R)) return false;
        return true;
    };
    auto grow=[&](const V::World& land,bool trial)
    {
        std::uint64_t signature=14695981039346656037ull;
        B::Canopy canopy;
        std::vector<StockFixture::Rock> occupied(masks.begin()+fit.Mouth+1,masks.end());
        assert(occupied.size()==(land.Producer==V::Tors::Producer?1883+956:land.Producer==V::Aretes::Producer?1901+956:1537+1453));
        int bodies=0,onNew=0;
        for(int j=-F::Limit;j<F::Limit;++j)
        for(int i=-F::Limit;i<F::Limit;++i)
        {
            const auto p=F::Grow(land,i,j,.64f,clear);
            if (!p) continue;
            assert(canopy.Add(*p));
            const auto* shape=A::Find(p->Form);
            if (shape->Intent==A::Collision::ExistingProxy)
            {
                ++bodies;
                const double angle=p->Yaw*std::numbers::pi/180.;
                const double u=p->Scale*std::cos(angle),v=p->Scale*std::sin(angle);
                occupied.push_back({p->X+.04*u+.02*v,p->Y+.04*v-.02*u,shape->TrunkRadiusM*p->Scale});
            }
            const auto* crown=A::CrownFor(p->Form,p->Id);
            signature=((signature^p->Id)*1099511628211ull^(p->Form*4+(crown?crown->Slot:0u)))*1099511628211ull;
            if (!trial) continue;
            const auto h=ready->SampleCm(p->X*100.,p->Y*100.);
            assert(h && std::abs(.01*h->HeightCm-p->Z)<1.e-6);
            if (!ready->Preserved(p->X,p->Y,shape->RootM*p->Scale))
            {
                ++onNew;
                assert(ready->Roots(p->X,p->Y,shape->RootM*p->Scale,shape->ReliefM/shape->RootM));
            }
        }
        assert(canopy.Freeze(land) && canopy.Current(land));
        std::printf("trial=%d canopy=%zu bodies=%d refinedRoots=%d id=%llx\n",
            int(trial),canopy.Count(),bodies,onNew,static_cast<unsigned long long>(signature));
        if (land.Producer==V::Aretes::Producer)
        {
            assert(canopy.Snapshot()==(trial?0x4582a3e09e605875ull:0xb9fac58170fe6347ull));
            if (trial)
            {
                assert(canopy.Count()==1437 && bodies==1358 && signature==0x9d1649c3ad0c67aaull && onNew==14);
                Passage(land,*ready,occupied);
            }
            else
            {
                assert(!land.TrialFloor && canopy.Count()==1446 && bodies==1366 && signature==0x128116e085d8e493ull);
                Passage(land,*ready,occupied);
            }
        }
        else if (land.Producer==V::Tors::Producer)
        {
            if (trial)
            {
                assert(canopy.Count()==1451 && bodies==1372 && signature==0x7ed60788f0741e8cull && onNew==29);
                Passage(land,*ready,occupied);
            }
            else assert(canopy.Count()==1454 && bodies==1375 && signature==0xc47a2b5e285270eaull);
        }
        else if (!trial) assert(canopy.Count()==1008 && bodies==932 && signature==0xb87cdc07da1d1bcbull);
        else
        {
            if (high) assert(canopy.Count()==987 && bodies==911 && signature==0x6bb0b0e4bac0387cull && onNew==122);
            else assert(canopy.Count()==997 && bodies==921 && signature==0xd4d673b2d2660105ull && onNew==94);
            Passage(land,*ready,occupied);
        }
        return canopy;
    };
    auto active=w;
    active.TrialFloor=ready;
    const auto old=grow(w,false);
    const auto young=grow(active,true);
    assert(!old.Current(active) && !young.Current(w));
    // TerrainDigest is identical on the editor-only refined study.
    // A persisted 4 m destination must reject that floor explicitly.
    if (w.Producer==V::Aretes::Producer)
        assert(!w.TrialFloor && active.TrialFloor && w.Digest==active.Digest);
}

static void Check(const V::World& w,const T::Stock::Ticket& key,T::Stock::Rights rights,
    const std::vector<T::Stock::Tile>& tiles,const Mesh& m,const TerrainCheck::River& fit,Coast::U32 layout=0x8d90676au)
{
    T::CorriesJob<Vec> job;
    job.Input=key;job.Rights=rights;job.Selected=key.Base;
    job.Selected.Layout=layout;
    job.Tiles=tiles;
    job.Boxes.emplace();
    TerrainCheck::River signedFit(w);
    const auto report=job.Capture(w,signedFit.Course,signedFit.Budget);
    assert(report && report->Route.OutletM3s==signedFit.Budget.Rate && report->MaxFluxErrorM3s<.0001);
    assert(job.Stage(w,fit.Course,m.Faces,m.P));
    assert(!job.Stage(w,fit.Course,m.Faces,m.P));
    const bool high=key.Base.Version==T::HeadwallRevision;
    const bool tors=T::RockPlan(key.Base.Version);
    Streams(m,*job.Ready,high || tors,tors);
    if (high || tors) Materials(w,m,*job.Ready);
    Seats(*job.Ready,tors);
    Population(w,fit,job.Ready,high);
}
}
