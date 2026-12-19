#include "Verdant/Terra/CorriesFloor.h"
#include "Verdant/Biosphere/Woodland.h"
#include "Verdant/Arbor/Broadleaf.h"
#include "CoastRoots.h"
namespace Bridge
{
template<class Item>
struct Array:std::vector<Item>
{
    using std::vector<Item>::vector;
    int Num() const {return int(this->size());}
    void Add(Item item){this->push_back(item);}
    void Emplace(Vec d,bool){this->push_back(d);}
    const Item* GetData() const{return this->data();}
    void Reset(int n){this->clear();this->reserve(n);}
    void Append(const Item* p,int n){this->insert(this->end(),p,p+n);}
};
using Floor=T::CorriesFloor<Vec>;

static void Streams(const Mesh& m,const Floor& ready)
{
    Array<Vec> bed(m.P.begin(),m.P.end()),normals(m.P.size()),tangents(m.P.size());
    Array<int> faces(m.Faces.begin(),m.Faces.end());
    Array<double> uv,bank,geo,deposit,color;
    for (const auto& p:m.P)
    {
        uv.Add(p.X);bank.Add(p.Y);geo.Add(p.Z);deposit.Add(p.X+p.Y);color.Add(.77);
    }
    assert(ready.Append(bed,faces,normals,uv,bank,geo,deposit,color,tangents,
        [](T::Blend b,double a,double u,double v){return b.Mix(a,u,v);}));
    assert(!ready.Append(bed,faces,normals,uv,bank,geo,deposit,color,tangents,
        [](T::Blend b,double a,double u,double v){return b.Mix(a,u,v);}));
    for(size_t k=m.P.size();k<bed.size();++k)
    {
        assert(uv[k]==bed[k].X && bank[k]==bed[k].Y && deposit[k]==uv[k]+bank[k]);
        assert(std::abs(geo[k]-bed[k].Z)<=68.00001 && std::abs(color[k]-.77)<1.e-10);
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
    std::printf("appended points=%d indices=%d\n",bed.Num(),faces.Num());
}

struct Axis
{
    double X,Y,Z;
    Axis operator*(double k) const {return {X*k,Y*k,Z*k};}
    Axis operator+(Axis v) const {return {X+v.X,Y+v.Y,Z+v.Z};}
    Vec Value() const {return {X,Y,Z};}
};
static void Seats(const Floor& ready)
{
    int count=0,different=0;
    double peak=0.;
    const auto height=[&](double x,double y){return ready.SampleCm(x,y)->HeightCm;};
    for(int j=0;j<72;++j)
    for(int i=0;i<144;++i)
    {
        const double x=71.*i+17.,y=67.*j-930.,angle=Coast::Unit(232,i,j,4321)*6.28;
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
    assert(count>2000 && different>0);
    std::printf("root hulls=%d missed by 1 m lattice=%d peak=%.5f cm\n",count,different,peak);
}

static void Population(const V::World& w,const TerrainCheck::River& fit,const std::shared_ptr<const Floor>& ready)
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
        int bodies=0,onNew=0;
        for(int j=-F::Limit;j<F::Limit;++j)
        for(int i=-F::Limit;i<F::Limit;++i)
        {
            const auto p=F::Grow(land,i,j,.64f,clear);
            if (!p) continue;
            assert(canopy.Add(*p));
            const auto* shape=A::Find(p->Form);
            bodies+=shape->Intent==A::Collision::ExistingProxy;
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
        if (!trial) assert(canopy.Count()==1008 && bodies==932 && signature==0xb87cdc07da1d1bcbull);
        else assert(onNew>0);
        return canopy;
    };
    auto active=w;
    active.TrialFloor=ready;
    const auto old=grow(w,false);
    const auto young=grow(active,true);
    assert(!old.Current(active) && !young.Current(w));
}

static void Check(const V::World& w,const T::Stock::Ticket& key,T::Stock::Rights rights,
    const std::vector<T::Stock::Tile>& tiles,const Mesh& m,const TerrainCheck::River& fit)
{
    T::CorriesJob<Vec> job;
    job.Input=key;job.Rights=rights;job.Selected=key.Base;
    job.Selected.Layout=0x8d90676au;
    job.Tiles=tiles;
    job.Boxes.emplace();
    TerrainCheck::River signedFit(w);
    const auto report=job.Capture(w,signedFit.Course,signedFit.Budget);
    assert(report && report->Route.OutletM3s==signedFit.Budget.Rate && report->MaxFluxErrorM3s<.0001);
    assert(job.Stage(w,fit.Course,m.Faces,m.P));
    assert(!job.Stage(w,fit.Course,m.Faces,m.P));
    Streams(m,*job.Ready);
    Seats(*job.Ready);
    Population(w,fit,job.Ready);
}
}
