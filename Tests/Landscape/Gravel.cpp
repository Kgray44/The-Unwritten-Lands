// Replay fitted bed triangles and the two bank toes. Deliberately omit
// live boulders, tree clearance and non-shale flora. This measures the
// composition of surviving runs before those native exclusions.
#include "../../Source/UnwrittenLands/Landscape/Riffle.h"
#include "../../Source/UnwrittenLands/Landscape/RootedPatch.h"
#include "../../Source/UnwrittenLands/CoastRill.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>

namespace
{
using namespace Mosaic;
struct Shape
{
    int Attempts=0,Seated=0,NearPairs=0,Ford=0,Groups=0;
    double Span=0.;
};

struct Point
{
    double X,Y,Scale;
};

void Replay(const Coast::Field& f,Shape (&out)[2])
{
    std::vector<double> grid(257*257);
    for (int i=0;i<257*257;++i)
        grid[i]=100.*Coast::TerrainHeight(f,7,(i%257-128)*4.,(i/257-128)*4.);
    const auto height=[&](int i){return grid[i];};
    Coast::Rill creek;
    creek.Build(f,Coast::TraceCreek(f,7,true,height),height,true,true,true);
    if (!creek.Count) return;
    creek.FocusRapids();
    std::map<std::pair<int,int>,double> saved;
    const auto bed=[&](int x,int y)
    {
        auto [it,fresh]=saved.try_emplace({x,y});
        if (fresh)
        {
            const auto t=Coast::RillFace(double(x)/creek.Divisions,double(y)/creek.Divisions);
            const int k=t.X+128+(t.Y+128)*257;
            const double bare=t.At(grid[k],grid[k+t.Step],grid[k+t.Step*257])*.01;
            it->second=creek.Vertex(f,x*creek.Pitch,y*creek.Pitch,bare).Bed;
        }
        return it->second;
    };
    const auto ground=[&](double x,double y)
    {
        const auto t=Coast::RillFace(x/creek.Pitch,y/creek.Pitch);
        return t.At(bed(t.X,t.Y),bed(t.X+t.Step,t.Y),bed(t.X,t.Y+t.Step));
    };
    const auto station=[&](int i){
        const auto p=creek.Path[i];
        return Station{p.X,p.Y,p.Z,ground(p.X,p.Y)};
    };
    const auto flood=[&](double x,double y,double z)
    {
        for (int i=1;i<creek.Count;++i)
        {
            const auto a=creek.Path[i-1],b=creek.Path[i];
            const double dx=b.X-a.X,dy=b.Y-a.Y;
            const double t=Sat(((x-a.X)*dx+(y-a.Y)*dy)/std::max(.0001,dx*dx+dy*dy));
            if (std::hypot(x-a.X-dx*t,y-a.Y-dy*t)<4.35 && z<Mix(a.Z,b.Z,t)+.07) return true;
        }
        return false;
    };
    std::vector<Point> accepted[2];
    for (int i=3;i+3<creek.Count;++i)
    {
        const auto p=station(i),a=station(i-1),b=station(i+1);
        const auto r=Profile(station(i-3),p,station(i+3));
        const double len=std::hypot(b.X-a.X,b.Y-a.Y);
        if (!r.Valid || len<.01) continue;
        const double dx=(b.X-a.X)/len,dy=(b.Y-a.Y)/len;
        for (int side:{-1,1})
        {
            const auto roll=[&](int n){return Unit(f.Seed,i,side*6000,911+n);};
            if (BankSpecies(r,side,roll(6),Herb::Fern)!=Herb::Shale) continue;
            double d=.65;
            while (d<=5.5 && ground(p.X-side*dy*d,p.Y+side*dx*d)<p.Level+.07) d+=.32;
            if (d>5.5) continue;
            const double x=p.X-side*dy*d,y=p.Y+side*dx*d;
            if (std::hypot(ground(x+1,y)-ground(x-1,y),ground(x,y+1)-ground(x,y-1))>1.52) continue;
            const int count=3+int(6.*roll(4));
            const double shoulder=DryShoulder(x,y,ground(x,y),-dy*side,dx*side,ground,flood);
            for (int mode=0;mode<2;++mode)
            {
                Shape& s=out[mode];
                double low=100.,high=-100.;
                for (int j=0;j<count;++j)
                {
                    ++s.Attempts;
                    const int n=8+j*5;
                    const double radius=.64*std::sqrt(roll(n)),angle=roll(n+1)*6.283185307;
                    const auto g=GravelTongue(r,side,j,count,roll(n),roll(n+1),roll(n+2),roll(n+3));
                    const double u=x+(mode ? dx*g.Along-side*dy*(g.Out+shoulder) : radius*std::cos(angle));
                    const double v=y+(mode ? dy*g.Along+side*dx*(g.Out+shoulder) : radius*std::sin(angle));
                    const double z=ground(u,v),scale=mode ? g.Scale : .69+.59*roll(n+2);
                    if (u*u+v*v<25. || (u>0. && std::abs(v)<1.45) || z<.25 || flood(u,v,z)) continue;
                    if (mode && (z<ground(x,y)-.08 || z>ground(x,y)+.48)) continue;
                    const double tall=scale*(.88+.28*roll(n+4));
                    const auto seat=mode ? ShingleSeat(u,v,z,scale,tall,ground) :
                        Seat(u,v,z,.38*scale,.61,.009*tall,true,ground);
                    if (!seat) continue;
                    ++s.Seated;
                    if (std::hypot(u+5.84,v+16.98)<15.) ++s.Ford;
                    const double along=dx*(u-x)+dy*(v-y);
                    low=std::min(low,along);
                    high=std::max(high,along);
                    for (const auto q:accepted[mode])
                        if (std::hypot(q.X-u,q.Y-v)<.15*(q.Scale+scale)) ++s.NearPairs;
                    accepted[mode].push_back({u,v,scale});
                }
                if (high>low) { ++s.Groups; s.Span+=high-low; }
            }
        }
    }
}
}

int main(int argc,char** argv)
{
    const Reach run{1.,.15,.35,.8,.4,.28,.65,true};
    assert(GravelTongue({},1,0,3,.5,.5,.5,.5)==Gravel{});
    assert(GravelTongue(run,0,0,3,.5,.5,.5,.5)==Gravel{});
    assert(GravelTongue(run,1,3,3,.5,.5,.5,.5)==Gravel{});
    assert(GravelTongue(run,1,0,3,NAN,.5,.5,.5)==Gravel{});
    for (int n=3;n<=8;++n)
    for (int j=0;j<128;++j)
    {
        auto reversed=run;
        reversed.Bend=-run.Bend;
        double previous=-10.;
        for (int k=0;k<n;++k)
        {
            auto g=GravelTongue(run,1,k,n,Unit(7,j,k,1),Unit(7,j,k,2),.5,.5);
            auto h=GravelTongue(reversed,-1,k,n,Unit(7,j,k,1),Unit(7,j,k,2),.5,.5);
            assert(g.Along==h.Along && g.Out==h.Out && g.Yaw==-h.Yaw);
            assert(g.Scale==h.Scale && g.Scale>=.54 && g.Scale<=1.28);
            assert(g.Along>previous && std::hypot(g.Along,g.Out)<2.3);
            previous=g.Along;
        }
    }
    const auto shelf=[](double x,double y){return 2.+.1*x-.12*y;};
    const auto slope=ShingleSeat(0.,0.,2.,.95,.87,shelf);
    assert(slope && std::abs(slope.East-.10)<1.e-12 && std::abs(slope.North+.12)<1.e-12);
    const auto wet=[](double x,double,double){return x<.82;};
    assert(std::abs(DryShoulder(0.,0.,2.,1.,0.,shelf,wet)-.9)<1.e-12);
    const auto wall=[](double x,double){return x>0. ? 4. : 2.;};
    assert(!ShingleSeat(0.,0.,2.,1.,1.,wall));
    assert(DryShoulder(0.,0.,2.,1.,0.,wall,wet)==0.);
    assert(!ShingleSeat(0.,0.,2.,1.,1.,[](double,double){return -100.;}));
    Shape views[2];
    for (unsigned k=0;k<(argc==2 ? 1u : 8u);++k)
        Replay({argc==2 ? unsigned(std::strtoul(argv[1],nullptr,10)) : 31u+97u*k,512.,84.},views);
    assert(views[0].Attempts==views[1].Attempts);
    for (const auto& v:views)
        std::printf("attempts %d seated %d near_pairs %d multi %d mean_span_m %.3f ford_near %d\n",
            v.Attempts,v.Seated,v.NearPairs,v.Groups,v.Span/std::max(1,v.Groups),v.Ford);
    std::fflush(stdout);
    if (argc==1)
    {
        const auto& old=views[0];
        const auto& now=views[1];
        assert(now.Groups>old.Groups && now.Span>old.Span);
        assert(now.NearPairs*10<now.Seated);
    }
}
