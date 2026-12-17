// Isolated topology experiment. Keep the production shallow-water splits,
// phase coordinates and horizon. No renderer, tide or authority changes.
#include "CoastLandform.h"
#include "CoastSwell.h"
#include "ShoreGrid.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace
{
constexpr int W=257;
struct Point { double x,y,d; };
struct Face { int a,b,c; };

void Check(Coast::Field field, int version, double cameraX, double cameraY)
{
    const double pitch=field.Radius/128.;
    std::vector<Point> points;
    std::vector<int> base, compact, cache(3*W*W,-1);
    std::vector<Face> faces;
    std::vector<bool> taken(W*W), used(W*W);
    int medium=0, far=0;
    for (int j=0;j<W;++j)
    for (int i=0;i<W;++i)
    {
        const double x=(i-128)*pitch, y=(j-128)*pitch;
        points.push_back({i==0?-8000.:i==256?8000.:x, j==0?-8000.:j==256?8000.:y,
                          -Coast::TerrainHeight(field,version,x,y)});
    }
    // Coarsen whole deep blocks only. A full perimeter in canonical order
    // makes each edge conform even if the next block has a different size.
    for (int side : {8,4})
    for (int y=8;y+side<=248;y+=side)
    for (int x=8;x+side<=248;x+=side)
    {
        const int k=y*W+x, centre=k+(W+1)*(side/2);
        if (taken[k]) continue;
        const double range=side==8?350.:150.;
        bool eligible=true;
        for (int j=0;j<=side && eligible;++j)
        for (int i=0;i<=side;++i)
        {
            auto p=points[k+j*W+i];
            if (p.d<=9. || std::hypot(p.x-cameraX,p.y-cameraY)<range+pitch)
            {
                eligible=false;
                break;
            }
        }
        if (!eligible) continue;
        if (side==8) ++far;
        else ++medium;
        for (int j=0;j<side;++j)
        for (int i=0;i<side;++i) taken[k+j*W+i]=true;
        for (int i=0;i<side;++i)
        {
            const int l=k+i*W, r=l+side, t=k+i, b=t+side*W;
            faces.push_back({centre,l,l+W});
            faces.push_back({centre,b,b+1});
            faces.push_back({centre,r+W,r});
            faces.push_back({centre,t+1,t});
        }
    }
    const auto fans=faces.size();
    for (int y=0;y<256;++y)
    for (int x=0;x<256;++x)
    {
        int k=y*W+x;
        base.insert(base.end(),{k,k+W,k+1,k+1,k+W,k+W+1});
        if (!taken[k]) compact.insert(compact.end(),base.end()-6,base.end());
    }
    auto depth=[&](int i){return points[i].d;};
    int reference=0, vertices=W*W;
    Coast::ShoreGrid<W>(base.data(),int(base.size()),5.,cache.data(),depth,
        [&](int,int,double){return vertices++;},[&](int,int,int){++reference;});
    std::fill(cache.begin(),cache.end(),-1);
    Coast::ShoreGrid<W>(compact.data(),int(compact.size()),5.,cache.data(),depth,
        [&](int i,int j,double d){
            points.push_back({(points[i].x+points[j].x)/2.,(points[i].y+points[j].y)/2.,d});
            return int(points.size())-1;},
        [&](int i,int j,int k){faces.push_back({i,j,k});});
    assert(int(points.size())==vertices); // Every adaptive shallow split remains.
    used.resize(points.size());
    std::vector<std::uint64_t> edges;
    double area=0.;
    auto edge=[&](int i,int j){
        used[i]=true;
        edges.push_back((std::uint64_t(std::min(i,j))<<32)|std::max(i,j));};
    for (auto [i,j,k]:faces)
    {
        const auto a=points[i], b=points[j], c=points[k];
        const double twice=(b.y-a.y)*(c.x-a.x)-(b.x-a.x)*(c.y-a.y);
        assert(twice>0.);
        area+=twice*.5;
        edge(i,j); edge(j,k); edge(k,i);
    }
    assert(area==16000.*16000.);
    std::sort(edges.begin(),edges.end());
    int outside=0;
    for (std::size_t i=0;i<edges.size();)
    {
        const auto e=edges[i];
        std::size_t next=i+1;
        while (next<edges.size() && edges[next]==e) ++next;
        if (next==i+1)
        {
            const auto a=points[e>>32], b=points[int(e)];
            assert((a.x==b.x && std::abs(a.x)==8000.) || (a.y==b.y && std::abs(a.y)==8000.));
            ++outside;
        }
        else assert(next==i+2);
        i=next;
    }
    assert(outside==1024 && int(faces.size())<=reference);
    // Vertical interpolation error on the dropped lattice, same base
    // world coordinates and time. This is an analytic proxy for visual loss.
    double worst=0., square=0.;
    int observations=0;
    for (double seconds : {0.,1.5,6.,21.})
    {
        std::vector<double> z(W*W);
        std::vector<bool> visited(W*W);
        auto height=[&](int i){
            if (!visited[i])
            {
                const auto p=points[i];
                z[i]=Coast::Surface(p.x,p.y,seconds,p.d,1.,.65,true).Height;
                visited[i]=true;
            }
            return z[i];
        };
        // In each fan the outside edge spans one grid interval. Intersect
        // parallel rows between the edge and centre to test removed points.
        std::vector<bool> measured(W*W);
        for (std::size_t f=0;f<fans;++f)
        {
            const auto [i,j,k]=faces[f];
            const int ax=i%W, ay=i/W, bx=j%W, by=j/W, cx=k%W, cy=k/W;
            const int den=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy);
            for (int y=std::min({ay,by,cy});y<=std::max({ay,by,cy});++y)
            for (int x=std::min({ax,bx,cx});x<=std::max({ax,bx,cx});++x)
            {
                const int index=y*W+x;
                if (used[index] || measured[index]) continue;
                const double u=double((by-cy)*(x-cx)+(cx-bx)*(y-cy))/den;
                const double v=double((cy-ay)*(x-cx)+(ax-cx)*(y-cy))/den;
                if (u<0. || v<0. || u+v>1.) continue;
                measured[index]=true;
                const double error=std::abs(height(index)-u*height(i)-v*height(j)-(1.-u-v)*height(k));
                worst=std::max(worst,error);
                square+=error*error;
                ++observations;
            }
        }
    }
    const int skipped=int(std::count(used.begin(),used.end(),false));
    assert(observations==4*skipped && reference-int(faces.size())==2*skipped);
    std::printf("seed=%u v=%d eye=%.0f/%.0f blocks=%d/%d faces=%d/%zu omitted=%d rms_m=%.5f max_m=%.5f\n",
        field.Seed,version,cameraX,cameraY,medium,far,reference,faces.size(),skipped,
        observations?std::sqrt(square/observations):0.,worst);
}
}

int main()
{
    Check({1166u,512.,84.},3,0.,0.);
    Check({1166u,512.,84.},3,120.,-43.);
    Check({109u,512.,84.},2,79.,0.);
    Check({31u,256.,10.},1,0.,0.);
    Check({87651u,1024.,150.},3,-400.,-60.);
    std::puts("Offshore PASS");
}
