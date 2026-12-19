#include "InitialFloor.h"
#include "ValeContacts.h"
#include "Verdant/Biosphere/Regeneration.h"
#include "Verdant/Biosphere/BankPockets.h"
#if defined(_MSC_VER)
// Terra's standalone diagnostics also define unused static test entry points.
#pragma warning(push)
#pragma warning(disable:4505)
#endif
#include "../Terra/CragProof.h"
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
#include "Verdant/Terra/Benches.h"
using River=TerrainCheck::River;
namespace Bench=V::Benches;

static void Compare(const InitialFloor& first,const InitialFloor& next)
{
    using Root=std::pair<double,double>;
    std::map<Root,std::pair<int,double>> poses;
    const auto enumerate=[](const InitialFloor& s,const auto& use){
        const auto rows=[&](const auto& group,int code){
            for (const auto& p:group) use(p.Location.X*.01,p.Location.Y*.01,p.Location.Z*.01,code);
        };
        rows(s.Blooms.Stems,1000);
        for (int k=0;k<31;++k) rows(s.Plants[k],k);
        for (int k=0;k<18;++k) rows(s.ValePlants[k],501+k);
    };
    enumerate(first,[&](double x,double y,double z,int kind){
        assert(poses.emplace(Root{x,y},std::pair{kind,z}).second);
    });
    int born=0,moved=0,tilted=0,changed=0,offBed=0;
    double maxZ=0.,maxSlope=0.;
    enumerate(next,[&](double x,double y,double z,int kind){
        const auto it=poses.find({x,y});
        if (it==poses.end()){++born;return;}
        const auto& [old,height]=it->second;
        changed+=old!=kind;
        const double dz=std::abs(height-z);
        maxZ=std::max(maxZ,dz);
        moved+=dz>.00001;
        const auto delta=[&](double dx,double dy){
            const double prev=first.Ground(x+dx,y+dy)-first.Ground(x-dx,y-dy);
            const double now=next.Ground(x+dx,y+dy)-next.Ground(x-dx,y-dy);
            return (now-prev)/.4;
        };
        if (next.Land.Source->At(x,y)->ChannelM<15.)
        {
            const double tilt=std::hypot(delta(.2,0.),delta(0.,.2));
            tilted+=tilt>.0001;
            maxSlope=std::max(maxSlope,tilt);
        }
        else offBed+=dz>.00001;
        poses.erase(it);
    });
    assert(!offBed);
    std::printf("new=%d removed=%zu switched=%d moved=%d max_dz=%.6f near_grade=%d max_delta=%.6f\n",
        born,poses.size(),changed,moved,maxZ,tilted,maxSlope);
}

namespace P=W::Bank;
struct BedView
{
    const W::World& Source;
    const River& Stream;
    std::uint64_t Token;
    bool Current(const W::World& w,std::uint64_t token) const
    {
        return token==Token && w.Producer==Source.Producer && w.Digest==Source.Digest &&
            w.Field.Seed==Source.Field.Seed;
    }
    std::optional<P::Node> operator()(int i,int j) const
    {
        auto it=Stream.Nodes.find({i,j});
        if (it==Stream.Nodes.end()) return {};
        const auto& p=it->second;
        return P::Node{float(100.*(p.Bed+p.Depth)),float(100.*p.Depth),p.Gravel,p.Wet};
    }
};

static std::vector<P::Pocket> Banks(const InitialFloor& s,const BedView& bed,const BedView& other)
{
    const auto& w=bed.Source;
    W::Canopy canopy;
    std::multimap<double,StockFixture::Rock> occupied;
    const auto add=[&](double x,double y,double r){occupied.emplace(x,StockFixture::Rock{x,y,r});};
    for (const auto& tree:s.Parents)
    {
        assert(canopy.Add(tree));
        add(tree.X,tree.Y,Art::Find(tree.Form)->RootM*tree.Scale);
    }
    assert(canopy.Freeze(w));
    W::Regeneration under;
    const auto token=bed.Token;
    assert(under.Begin(canopy,w,token,s.Prior.size()));
    for (const auto& p:s.Prior)
    {
        assert(under.Keep(p.X,p.Y,p.R));
        add(p.X,p.Y,p.R);
    }
    while (!under.Ready()) assert(under.Step(canopy,w,token,16));
    const auto earlier=under.Resolve(canopy,w,token);
    assert(earlier);
    for (const auto& p:*earlier) add(p.X,p.Y,p.RadiusM);
    std::vector<P::Station> stations;
    for (int k=0;k<s.Course.Num();++k)
    {
        const auto& p=bed.Stream.Course.Path[k];
        stations.push_back({{p.X,p.Y,p.Z,s.Ground(p.X,p.Y)},p.Along});
    }
    assert(!P::Propose(w,canopy,stations,7,token+1,bed));
    assert(!P::Propose(w,canopy,stations,7,other.Token,other));
    std::vector<P::Pocket> raw,result;
    std::set<std::uint64_t> ids;
    const auto start=Clock::now();
    int missing=0,contact=0,blocked=0;
    for (int k=3;k+3<int(stations.size());++k)
    {
        const auto row=P::Propose(w,canopy,stations,k,token,bed);
        if (!row){++missing;continue;}
        for (int i=0;i<row->Count;++i)
        {
            const auto& q=row->Pockets[i];
            const auto& p=q.Plant;
            assert(ids.insert(p.Id).second);
            raw.push_back(q);
            const auto veto=[&](double x,double y){
                return s.Floodplain(x,y,s.Ground(x,y)) || !s.Clear(x,y,.05,false);
            };
            // Keep an entire low, open crossing six metres around the
            // centre station in this fixture. Live reservations are external.
            const auto& ford=stations[stations.size()/2].Point;
            bool clear=std::hypot(p.X-ford.X,p.Y-ford.Y)>=6.+p.RadiusM &&
                s.Clear(p.X,p.Y,p.RadiusM,false) && !veto(p.X,p.Y);
            for (int j=0;j<8 && clear;++j)
            {
                const double a=j*std::numbers::pi*.25;
                clear=!veto(p.X+p.RadiusM*std::cos(a),p.Y+p.RadiusM*std::sin(a));
            }
            if (!clear){++contact;continue;}
            for (auto it=occupied.lower_bound(p.X-4.);it!=occupied.end() && it->first<=p.X+4.;++it)
            {
                const auto& d=it->second;
                if (std::hypot(d.X-p.X,d.Y-p.Y)<d.R+p.RadiusM+.035){clear=false;break;}
            }
            if (!clear){++blocked;continue;}
            add(p.X,p.Y,p.RadiusM);
            result.push_back(q);
        }
    }
    const double ms=Milliseconds(start);
    for (int k=int(stations.size())-4;k>=3;--k)
    {
        const auto row=P::Propose(w,canopy,stations,k,token,bed);
        if (!row) continue;
        for (int i=row->Count-1;i>=0;--i)
        {
            assert(!raw.empty() && raw.back()==row->Pockets[i]);
            raw.pop_back();
        }
    }
    assert(raw.empty());
    std::map<unsigned,int> tally;
    double peak=0.;
    std::uint64_t hash=14695981039346656037ull;
    for (const auto& q:result)
    {
        const auto& p=q.Plant;
        assert(std::abs(q.Plane.Z-s.Ground(p.X,p.Y))<1.e-8);
        ++tally[p.Code];
        hash=((hash^p.Id)*1099511628211ull^p.Code)*1099511628211ull;
        for (int j=-4;j<=4;++j) for (int i=-4;i<=4;++i)
        {
            const double x=.25*i*p.SupportM,y=.25*j*p.SupportM;
            const double e=std::abs(s.Ground(p.X+x,p.Y+y)-q.Plane.Z-q.Plane.East*x-q.Plane.North*y);
            assert(e<=q.Plane.Residual+1.e-8);
            peak=std::max(peak,e);
        }
        for (double rain:{0.,1.})
        {
            const auto wet=[&](double x,double y){
                const auto face=Coast::RillFace(4.*x,4.*y);
                const auto depth=[&](int u,int v){
                    auto node=bed(u,v);
                    assert(node && node->StageCm>=69.);
                    const float d=node->DepthCm;
                    return d+rain*3.*std::round(std::clamp(d/11.f,0.f,1.f)*255.f)/255.;
                };
                return face.At(depth(face.X,face.Y),depth(face.X+face.Step,face.Y),depth(face.X,face.Y+face.Step))>0.;
            };
            assert(wet(q.ChannelX,q.ChannelY) && !wet(p.X,p.Y));
            for (int k=0;k<8;++k)
            {
                const double a=k*std::numbers::pi*.25;
                assert(!wet(p.X+p.RadiusM*std::cos(a),p.Y+p.RadiusM*std::sin(a)));
            }
        }
    }
    std::printf("%08x proposed=%zu missing=%d seats=%zu forms=%d/%d/%d veto=%d/%d ids=%016llx peak_err=%.6f ms=%.3f\n",
        w.Producer,ids.size(),missing,result.size(),tally[503],tally[516],tally[518],contact,blocked,hash,peak,ms);
    assert(missing==0 && !result.empty());
    return result;
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    const auto base=V::Spurs::Generate(f),w=Bench::Generate(f);
    assert(w.Digest==base.Digest && w.Producer!=base.Producer);
    River control(base),trial(w);
    control.Stock(base);
    auto plan=Bench::Plan::Prepare(f,8,w,trial.Course,trial.Budget,{true,true,true});
    assert(plan);
    Bench::Receipt receipt;
    trial.Build(w,[&](int i,int j,double z,auto& p){plan->Adjust(i,j,z,p,receipt);});
    assert(receipt.Complete());
    InitialFloor before(base,true,&control.Nodes),after(w,true,&trial.Nodes);
    assert(before.Identity==after.Identity && before.Heights.size()==61809 && after.Heights.size()==61809);
    Compare(before,after);
    Roots::Check(before);
    Roots::Check(after);
    const auto drum=V::Drumlins::Generate(f);
    const auto crag=V::Crags::Generate(f);
    Roots::Check(InitialFloor(drum,true));
    Roots::Check(InitialFloor(crag,true));
    const BedView one{base,control,23},two{w,trial,24};
    const auto first=Banks(before,one,two),second=Banks(after,two,one);
    assert(first!=second);
    W::Canopy canopy;
    for (const auto& p:before.Parents) assert(canopy.Add(p));
    assert(canopy.Freeze(base) && !canopy.Current(w));
}
