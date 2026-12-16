// Standalone geometry diagnostic for L_Windward. Compare the analytic query
// with displaced triangle centroids. This does not execute GPU shader code.
#include "../Source/UnwrittenLands/CoastSwell.h"
#include "../Source/UnwrittenLands/ShoreGrid.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace
{
constexpr Coast::Field Field{1166,512.,84.};
constexpr int Width = 257;
constexpr double Cell = Field.Radius / 128.;
double Depth[Width * Width];

// WaterAt uses the land triangles even when the water mesh is subdivided.
double BottomDepth(double x, double y)
{
    const double a=x/Cell+128., b=y/Cell+128.;
    const int i=int(a), j=int(b);
    assert(i>=0 && i<256 && j>=0 && j<256);
    const double u=a-i, v=b-j;
    const double* d=Depth+j*Width+i;
    return u+v<=1. ? d[0]*(1.-u-v)+d[1]*u+d[Width]*v
                   : d[Width+1]*(u+v-1.)+d[1]*(1.-v)+d[Width]*(1.-u);
}

struct Stats
{
    std::vector<double> Errors;
    void Report(const char* region)
    {
        assert(!Errors.empty());
        std::sort(Errors.begin(),Errors.end());
        std::printf(" %s n=%zu p95_cm=%.3f max_cm=%.3f\n",region,Errors.size(),
                    Errors[(95*Errors.size()-1)/100],Errors.back());
    }
};

struct Vertex { double X,Y,Z; };

void Measure(double step, double gain, double chop, bool adaptive=false)
{
    Stats shallow, deep;
    // Stay inside WaterAt's domain, where vertex blue is 1. Keep the
    // stretched horizon skirt and its attenuation out of this comparison.
    const int n=int(120.*Cell/step);
    std::vector<Vertex> previous(2*n+1), row(2*n+1);
    std::vector<Vertex> input;
    std::vector<int> triangles;
    if (adaptive)
    {
        std::vector<int> original,cache(3*Width*Width,-1);
        for (int j=0;j<Width;++j)
        for (int i=0;i<Width;++i)
        {
            const int k=j*Width+i;
            input.push_back({(i-128)*Cell,(j-128)*Cell,Depth[k]});
            if(i<256 && j<256)
                original.insert(original.end(),{k,k+Width,k+1,k+1,k+Width,k+Width+1});
        }
        Coast::ShoreGrid<Width>(original.data(),int(original.size()),5.,cache.data(),
            [](int i){return Depth[i];},
            [&](int i,int j,double d){
                input.push_back({(input[i].X+input[j].X)*.5,(input[i].Y+input[j].Y)*.5,d});
                return int(input.size())-1;},
            [&](int a,int b,int c){triangles.insert(triangles.end(),{a,b,c});});
    }
    for (int frame=0; frame<8; ++frame)
    {
        const double t=frame*1.37;
        auto sample=[&](Vertex a,Vertex b,Vertex c)
        {
            // Sample in world space AFTER horizontal displacement.
            const double x=(a.X+b.X+c.X)/3., y=(a.Y+b.Y+c.Y)/3.;
            if (std::max(std::abs(x),std::abs(y))>=120.*Cell) return;
            const double depth=BottomDepth(x,y);
            if (depth<=0.) return;
            const auto water=Coast::AtPoint(x,y,t,depth,gain,chop);
            const double error=100.*std::abs(water.Height-(a.Z+b.Z+c.Z)/3.);
            assert(water.Wet && std::isfinite(error));
            (depth<4. ? shallow : deep).Errors.push_back(error);
        };
        auto displace=[&](double x,double y,double bottom)
        {
            // CreateMeshSection_LinearColor stores linear UNORM8.
            const float red=float(std::clamp(bottom/8.,0.,1.));
            const double depth=8.*int(red*255.f+.5f)/255.;
            const auto w=Coast::Surface(x,y,t,depth,gain,chop);
            return Vertex{x+w.OffsetX,y+w.OffsetY,w.Height};
        };
        if (adaptive)
        {
            std::vector<Vertex> displaced;
            for(auto v:input) displaced.push_back(displace(v.X,v.Y,v.Z));
            for(size_t i=0;i<triangles.size();i+=3)
                sample(displaced[triangles[i]],displaced[triangles[i+1]],displaced[triangles[i+2]]);
            continue;
        }
        for (int j=-n;j<=n;++j)
        {
            for (int i=0;i<=2*n;++i)
            {
                const double x=(i-n)*step, y=j*step;
                row[i]=displace(x,y,BottomDepth(x,y));
                if (i && j>-n)
                {
                    sample(previous[i-1],row[i-1],previous[i]);
                    sample(previous[i],row[i-1],row[i]);
                }
            }
            previous.swap(row);
        }
    }
    std::printf("spacing_m=%g gain=%g chop=%g adaptive=%d\n",step,gain,chop,adaptive);
    shallow.Report("shallow");
    deep.Report("deep");
}
}

int main()
{
    for (int j=0;j<Width;++j)
    for (int i=0;i<Width;++i)
        Depth[j*Width+i]=-Field.Height((i-128)*Cell,(j-128)*Cell);
    assert(std::abs(BottomDepth(160.,0.)-6.62)<1.e-6);
    Measure(Cell,1.,.65);
    Measure(Cell,2.,1.);
    Measure(Cell/2.,1.,.65); // Hypothetical denser water mesh only.
    Measure(Cell,1.,.65,true);
    Measure(Cell,2.,1.,true);
}
