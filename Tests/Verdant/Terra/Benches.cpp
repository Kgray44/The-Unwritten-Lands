#include "CragProof.h"
#include <tuple>
#include "Verdant/Terra/Benches.h"

namespace Bench=V::Benches;
using R=TerrainCheck::River;
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    const auto w=Bench::Generate(f);
    assert(w.Valid() && Bench::Matches(f,8,w.Producer,w.Digest));
    assert(!Bench::Matches(f,7,w.Producer,w.Digest) && !Bench::Generate({205,512.,84.}).Valid());
    assert(!Bench::Matches(f,8,V::Spurs::Producer,w.Digest));
    R control(w),trial(w);
    const auto first=Clock::now();
    const auto plan=Bench::Plan::Prepare(f,8,w,trial.Course,trial.Budget,{true,true,true});
    assert(plan);
    const double prep=Elapsed(first);
    auto reject=[&](Bench::Grant grant){
        assert(!Bench::Plan::Prepare(f,8,w,trial.Course,trial.Budget,grant));};
    reject({false,true,true}); reject({true,false,true}); reject({true,true,false});
    auto& apron=trial.Course.Apron[52];
    const auto saved=apron;
    apron+=.05;
    reject({true,true,true});
    apron=saved;
    assert(plan->Proof.MaxFluxErrorM3s<.0001 && trial.Budget.Supply.size()==675);
    Bench::Receipt stamp,replay;
    assert(!stamp.Complete());
    control.Stock(w);
    trial.Build(w,[&](int i,int j,double z,auto& p){plan->Adjust(i,j,z,p,stamp);});
    assert(stamp.Complete());
    std::printf("receipt=%08x count=%u\n",stamp.Shape,stamp.Changed);
    assert(trial.Nodes.size()==61809 && trial.Nodes.size()==control.Nodes.size());
    int newpits=0,steeper=0,edge=0,n=0,raise=0,mixed=0,strong=0,worse=0,missing=0,faces=0;
    double gain=0.,loss=0.,peak=0.,deep=0.,worst=0.,grade=0.;
    unsigned geom=0;
    std::vector<std::tuple<int,int,double,Coast::RillVertex>> rows;
    rows.reserve(control.Nodes.size());
    for (const auto& [k,a]:control.Nodes)
    {
        auto [i,j]=k;
        auto b=trial.Nodes.at(k);
        const double z=w.At(i*.25,j*.25)->ElevationM;
        rows.emplace_back(i,j,z,a);
        auto check=a;
        plan->Adjust(i,j,z,check,replay);
        assert(Unwritten::Reach::Same(check,b));
        if (a.Bed!=b.Bed)
        {
            assert(a.Depth<=-.13 && a.Wet==0.);
            const double d=b.Bed-a.Bed;
            assert(i*.25>=-90. && i*.25<=135. && j*.25<=-30. && j*.25>=-75.);
            assert(b.Bed<=z && b.Bed>1.6 && b.Gravel>=a.Gravel && b.Gravel<=1.);
            geom=Coast::Scramble(geom^unsigned(i*10000+j));
            geom=Coast::Scramble(geom^unsigned(int(std::round(d*1000.))));
            ++n;
            bool was=false,now=false;
            for(auto [u,v]:{R::Key{1,0},{-1,0},{0,1},{0,-1},{-1,1},{1,-1}})
            {
                const auto& ac=control.Nodes.at({i+u,j+v});
                const auto& bc=trial.Nodes.at({i+u,j+v});
                was|=ac.Bed<a.Bed; now|=bc.Bed<b.Bed;
                edge+=bc.Wet>0.;
            }
            newpits+=was&&!now;
            gain+=std::max(0.,d)/16.; loss-=std::min(0.,d)/16.;
            raise+=d>0.; strong+=std::abs(d)>.04;
            peak=std::max(peak,d);deep=std::min(deep,d);
            b.Bed=a.Bed;b.Gravel=a.Gravel;
        }
        assert(Unwritten::Reach::Same(a,b));
        for(int step:{-1,1})
        {
            auto l=trial.Nodes.find({i+step,j}),m=trial.Nodes.find({i,j+step});
            const auto& p=trial.Nodes.at(k);
            if(l==trial.Nodes.end() || m==trial.Nodes.end()){missing+=a.Bed!=p.Bed;continue;}
            const auto& u=l->second;
            const auto& v=m->second;
            const auto& x=control.Nodes.at(l->first);
            const auto& y=control.Nodes.at(m->first);
            if(a.Bed==p.Bed && x.Bed==u.Bed && y.Bed==v.Bed) continue;
            ++faces;
            mixed+=std::max({p.Depth,u.Depth,v.Depth})>0.;
            const double prior=4.*std::hypot(a.Bed-x.Bed,a.Bed-y.Bed);
            const double after=4.*std::hypot(p.Bed-u.Bed,p.Bed-v.Bed);
            worse+=prior<.7 && after>=.7;
            const auto packed=[](const auto& q){return .01*double(float((q.Bed+q.Depth)*100.)-float(q.Depth*100.));};
            for(auto* e:{&u,&v,&p}) assert(std::abs(packed(*e)-e->Bed)<.00001);
            const double h=trial.Ground(w,(i+step/3.)*.25,(j+step/3.)*.25);
            assert(std::abs(h-(u.Bed+v.Bed+p.Bed)/3.)<.00001);
            steeper+=after>.70 && after>prior;
            worst=std::max(worst,after-prior);
            grade=std::max(grade,after);
        }
    }
    assert(replay.Complete());
    --replay.Changed;
    assert(!replay.Complete());
    // Independent all-island query. No changed dry face enters a stone's
    // support disk even if that boulder was not a flow obstacle.
    int supported=0,nearby=0;
    const auto zcm=[&](int k){return w.HeightCm(k);};
    for (int j=-93;j<93;++j)
    for (int i=-93;i<93;++i)
    {
        Coast::StoneSite s;
        if (!Coast::BoulderAt(f,i,j,true,zcm,s) || !V::BoulderSupported(8,s,zcm)) continue;
        ++supported;
        const double radius=std::hypot(1.125*s.Scale,.911*s.ScaleY,.972*s.ScaleZ)+.36;
        if (s.X< -100. || s.X>145. || s.Y> -20. || s.Y< -85.) continue;
        ++nearby;
        for (int y=int(std::floor(4.*(s.Y-radius)));y<=4.*(s.Y+radius);++y)
        for (int x=int(std::floor(4.*(s.X-radius)));x<=4.*(s.X+radius);++x)
        {
            if (std::hypot(.25*x-s.X,.25*y-s.Y)>radius) continue;
            const auto a=control.Nodes.find({x,y});
            if (a!=control.Nodes.end()) assert(Unwritten::Reach::Same(a->second,trial.Nodes.at(a->first)));
        }
    }
    assert(supported==1841 && nearby>2);
    std::printf("supported=%d nearby=%d\n",supported,nearby);
    assert(geom==0xf25c0f46u && n==5053 && raise==2182 && faces==12653 && strong>900);
    assert(!mixed && !edge && !missing && !newpits && !worse && !steeper && grade<.68);
    assert(loss>gain && gain>2.9 && deep>=-.092 && peak<=.124);
    for(const auto& site:trial.Sites) assert(Seated(w,trial.Course,site)>.015);
    for(auto [x,y]:{R::Key{47,-50},{45,-51},{49,-50},{49,-53},{49,-61},{45,-61},{49,-62}})
        std::printf("x=%d y=%d z=%.4f change=%+.3f\n",x,y,trial.Ground(w,x,y),trial.Ground(w,x,y)-control.Ground(w,x,y));
    // One fixed dry eye, sighting both banks. Ground line of sight only.
    const double eye=trial.Ground(w,47.,-50.)+1.72;
    assert(eye==control.Ground(w,47.,-50.)+1.72);
    for (double end:{-53.,-60.25})
    {
        const double target=trial.Ground(w,49.,end);
        for (int k=1;k<256;++k)
        {
            const double t=k/256.;
            assert(Coast::Mix(eye,target,t)>trial.Ground(w,47.+2.*t,Coast::Mix(-50.,end,t)));
        }
    }
    std::printf("sea=%.2f q=%.8f err=%g\n",Waterline(w),trial.Budget.Rate,plan->Proof.MaxFluxErrorM3s);
    Fields(w); Seams(w);
    double ms[11]{};
    for (double& time:ms)
    {
        const auto s=Clock::now();
        int changed=0;
        Bench::Receipt verified;
        for(auto& [i,j,z,a]:rows)
        {
            auto p=a;
            plan->Adjust(i,j,z,p,verified);
            changed+=p.Bed!=a.Bed;
        }
        time=Elapsed(s);
        assert(changed==n && verified.Changed==stamp.Changed && verified.Shape==stamp.Shape);
    }
    std::sort(ms,ms+11);
    std::printf("curve=%08x shape=%08x retained=%zu repeat %.3f %.3f ms\n",plan->CurveDigest,geom,plan->Bytes(),ms[5],ms[10]);
    std::printf("steeper=%d pits=%d edgeWet=%d\n",steeper,newpits,edge);
    std::printf("prep=%.4f n=%d faces=%d raise=%d strong=%d gain/lose m3=%.3f/%.3f min/max=%.4f..%.4f missing=%d mixed=%d grade=%.3f diff=%.3f worsened=%d\n",
        prep,n,faces,raise,strong,gain,loss,deep,peak,missing,mixed,grade,worst,worse);
    std::puts("PASS dry banks and sole signed course");
}
