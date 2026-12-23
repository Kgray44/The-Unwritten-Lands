#include "Verdant/Terra/Cuesta.h"
#include "CragProof.h"

struct Eye {double X,Y,Z,Pitch;};
struct Hit {double X,Y,Depth;};
// Logged 0080b3d3 and 22c8600d RIDGE_EYE, yaw 0, horizontal FOV 90. Advance to
// the next +X, +Y or diagonal edge. Only the positive X,Y quadrant
// at the lower dry tread is tested. All distances in island metres.
static Hit First(const V::World& w,const Eye& e,double px,double py)
{
    const double pitch=e.Pitch*std::numbers::pi/180.;
    const double t=(360.-py)/640.;
    const double dx=std::cos(pitch)-t*std::sin(pitch);
    const double dy=(px-640.)/640.,dz=std::sin(pitch)+t*std::cos(pitch);
    double d=0.,h=e.Z-w.At(e.X,e.Y)->ElevationM;
    while (d<120.)
    {
        const auto edge=[&](double start,double rate){
            return (4.*(1.+std::floor(.25*(start+rate*(d+1.e-7))))-start)/rate;};
        const double b=std::min({edge(e.X,dx),edge(e.Y,dy),edge(e.X+e.Y,dx+dy)});
        const auto g=w.At(e.X+b*dx,e.Y+b*dy);
        assert(g && g->ChannelM>20. && h>0. && b>d);
        const double gap=e.Z+b*dz-g->ElevationM;
        if (gap<=0.)
        {
            const double l=d+(b-d)*h/(h-gap);
            return {e.X+l*dx,e.Y+l*dy,l};
        }
        d=b;h=gap;
    }
    return {};
}
static int Test(const V::World& w,const Eye& e)
{
    std::map<std::pair<int,int>,int> cells;
    std::vector<double> deltas;
    for (int x=842;x<=1201;++x)
    {
        Hit prior=First(w,e,x+.5,240.5);
        for (int y=241;y<=359;++y)
        {
            const auto p=First(w,e,x+.5,y+.5);
            if (p.Depth>0. && prior.Depth-p.Depth>.5)
            {
                ++cells[{int(std::floor(.25*p.X))*4,int(std::floor(.25*p.Y))*4}];
                deltas.push_back(prior.Depth-p.Depth);
                if (x%45==10) std::printf(" x=%d y=%d near %.3f %.3f far %.3f %.3f jump %.3f\n",
                    x,y,p.X,p.Y,prior.X,prior.Y,prior.Depth-p.Depth);
                break;
            }
            prior=p;
        }
    }
    std::sort(deltas.begin(),deltas.end());
    std::printf("%08x %.4f jump=%zu median=%.2f",w.Digest,e.X,deltas.size(),deltas.empty()?0.:deltas[deltas.size()/2]);
    for (const auto& [ij,n]:cells) std::printf(" (%d,%d)=%d",ij.first,ij.second,n);
    std::puts("");
    return int(deltas.size());
}

#if defined(TERRA_FELLS)
#include "Fells.inl"
#else
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const Coast::Field f{204,512.,84.};
    const auto base=V::Aretes::Generate(f),trial=V::Cuesta::Generate(f);
    constexpr Eye eyes[]={{35.7300,.0003,10.2728,.163},{39.4950,.0173,9.6410,-.420},{43.2575,.0190,9.4311,-.083}};
    for (const auto& e:eyes)
    {
        assert(Test(base,e)==0);
        assert(Test(trial,e)>200);
    }
    for (int y=8;y<=20;y+=4) for (int x=56;x<=88;x+=4)
    {
        const auto k=V::Index(128+x/4,128+y/4);
        const auto& a=base.Nodes[k];
        const auto& b=trial.Nodes[k];
        std::printf(" (%d,%d) z=%.2f delta=%d talus=%.3f bedrock=%.2f\n",x,y,.01*b.Cm,b.Cm-a.Cm,b.TalusM,b.Bedrock);
    }
}
#endif
