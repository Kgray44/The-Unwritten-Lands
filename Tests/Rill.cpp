#include "../Source/UnwrittenLands/CoastRill.h"
#include "../Source/UnwrittenLands/CoastLandform.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
#include <utility>
#include <vector>
using namespace Coast;
using Key=std::pair<int,int>;

bool Trial(const Field& field)
{
    double step=field.Radius/128.;
    std::map<int,double> cache;
    auto z=[&](int k)
    {
        assert(k>=0 && k<257*257);
        auto h=cache.find(k);
        if (h!=cache.end()) return h->second;
        return cache[k]=TerrainHeight(field,3,(k%257-128)*step,(k/257-128)*step)*100.;
    };
    auto floorM=[&](double x,double y)
    {
        const auto f=RillFace(x/step,y/step);
        const int k=(f.Y+128)*257+128+f.X;
        return f.At(z(k),z(k+f.Step),z(k+257*f.Step))*.01;
    };
    const auto route=TraceCreek(field,3,true,z);
    Rill r;
    r.Build(field,route,z);
    assert(r.Count==0 || (r.Count>2 && r.Count<=BendCapacity && route.Count>=2));
    Rill bars;
    bars.Build(field,TraceCreek(field,4,true,z),z,true);
    assert(r.Count==bars.Count);
    using Unwritten::Reach::FTerms;
    using Unwritten::Reach::Same;
    std::vector<FTerms> legacy,modern;
    for (int i=1;i<r.Count;++i)
    {
        legacy.push_back(FTerms::Read(r,i));
        modern.push_back(FTerms::Read(bars,i));
    }
    int lowered=0,exposed=0;
    std::map<Key,RillVertex> nodes;
    std::map<Key,double> modifiedDepths;
    std::set<Key> cells;
    r.Cells([&](int i,int j)
    {
        if (!cells.emplace(i,j).second) return;
        for (int y=j;y<=j+1;++y)
        for (int x=i;x<=i+1;++x)
        {
            if (nodes.count({x,y})) continue;
            const double X=x*r.Pitch,Y=y*r.Pitch;
            const double ground=floorM(X,Y);
            auto v=r.Vertex(field,X,Y,ground);
            const auto shelf=bars.Vertex(field,X,Y,ground);
            assert(Same(v,r.Vertex(field,X,Y,ground,1,r.Count-1,legacy)));
            assert(Same(shelf,bars.Vertex(field,X,Y,ground,1,bars.Count-1,modern)));
            if (nodes.empty())
            {
                const auto partial=std::span<const FTerms>(modern).subspan(1);
                assert(Same(shelf,bars.Vertex(field,X,Y,ground,1,bars.Count-1,partial)));
            }
            assert(shelf.Bed<=v.Bed && v.Bed-shelf.Bed<.42);
            assert(shelf.Gravel>=v.Gravel && shelf.Gravel<=1. && shelf.Wet==v.Wet);
            if (shelf.Gravel!=v.Gravel)
            {
                assert(v.Depth<0. && v.Bed-shelf.Bed>=.03-1.e-8);
                exposed+=int(shelf.Gravel>v.Gravel+.08);
            }
            assert(shelf.VX==v.VX && shelf.VY==v.VY && shelf.Eddy==v.Eddy);
            assert((shelf.Depth>0.)==(v.Depth>0.));
            if (v.Depth>0.) assert(shelf.Depth==v.Depth && shelf.Bed==v.Bed);
            if (shelf.Bed<v.Bed)
            {
                assert(shelf.Depth<=-.03999 && shelf.Depth>=v.Depth);
                assert(std::hypot(X,Y)>6.);
                lowered+=int(v.Bed-shelf.Bed>.05);
                if (shelf.Depth!=v.Depth) modifiedDepths[{x,y}]=shelf.Depth;
            }
            assert(v.Depth>=-.130001 && v.Depth<=Rill::MaxDepth+1.e-6);
            assert(std::isfinite(v.Bed) && v.Gravel>=v.Wet && v.Gravel<=1.);
            assert(v.Bed<=floorM(X,Y)+1.e-8);
            if (std::hypot(X,Y)<=6.) assert(v.Bed==floorM(X,Y));
            if (v.Depth>0.) assert(v.Bed+v.Depth+.03<floorM(X,Y));
            assert(v.Eddy>=0. && v.Eddy<=1.);
            if (v.Depth>0.)
            {
                assert(std::hypot(v.VX,v.VY)<=1.980001);
                assert(v.Gravel==1. && v.Wet==1.);
            }
            nodes[{x,y}]=v;
        }
    });
    if (!r.Count) { assert(nodes.empty()); return false; }
    assert(cells.size()<330000);
    // A dry corner can still move a wet edge. Sample both triangles with
    // BedAt's signed centimetres and quantized runoff, outside the tide.
    int mixed=0,expanded=0;
    double largestChange=0.;
    for (auto [x,y]:cells)
    for (int direction : {1,-1})
    {
        const int i=x+(direction<0),j=y+(direction<0);
        const Key keys[]={{i,j},{i+direction,j},{i,j+direction}};
        double old[3],next[3],rise[3];
        int positive=0;
        bool tidal=false;
        for (int k=0;k<3;++k)
        {
            const auto& node=nodes.at(keys[k]);
            tidal|=node.Bed+node.Depth<.69;
            old[k]=float(node.Depth*100.);
            const auto changed=modifiedDepths.find(keys[k]);
            next[k]=changed==modifiedDepths.end()?old[k]:float(changed->second*100.);
            rise[k]=3.*std::round(std::clamp(float(old[k])/11.f,0.f,1.f)*255.f)/255.;
            positive+=int(old[k]>0.);
        }
        if (tidal || !positive || positive==3) continue;
        ++mixed;
        for (double wetness : {0.,1.})
        for (int a=1;a<8;++a)
        for (int b=1;a+b<8;++b)
        {
            const int weights[]={a,b,8-a-b};
            double before=0.,after=0.;
            for (int k=0;k<3;++k)
            {
                before+=weights[k]*(old[k]+wetness*rise[k])/8.;
                after+=weights[k]*(next[k]+wetness*rise[k])/8.;
            }
            assert(after>=before);
            expanded+=int(before<=0. && after>0.);
            largestChange=std::max(largestChange,after-before);
        }
    }
    printf("shelf exposed=%d mixed=%d expanded=%d peak_delta_cm=%.5f\n",exposed,mixed,expanded,largestChange);
    if (field.Seed==1166 && field.Radius==512.) assert(mixed>0);
    if (field.Seed==1166 && field.Radius==512.) assert(lowered>500 && exposed>0);
    const auto& src=r.Path[0];
    const auto& mouth=r.Path[r.Count-1];
    // Cross each inland join at walking scale. A hard change of segment
    // heading, grade or width gradient used to kick the current sideways.
    // Bound the shortest possible distance between adjacent bisectors
    // on either wet bank, including the full edge noise allowance.
    double shortest=1.e8;
    for (int i=1;i<r.Count;++i)
    {
        const double radius=std::max(r.Width[i-1],r.Width[i])+.083;
        for (double side : {-radius,radius})
        {
            const double run=r.Path[i].Along-r.Path[i-1].Along
                -std::max(0.,side*r.HalfTurnTangent[i-1])
                -std::max(0.,side*r.HalfTurnTangent[i]);
            shortest=std::min(shortest,run);
        }
    }
    assert(shortest>.01);
    double peakJump=0.,peakSide=0.;
    int joins=0,reverse=0,sides=0,wideSides=0;
    for (int i=1;i+1<r.Count;++i)
    {
        const auto& p=r.Path[i];
        if (p.Z<1.3) continue;
        const auto& a=r.Path[i-1];
        const auto& b=r.Path[i+1];
        const double ux=(p.X-a.X)/(p.Along-a.Along),uy=(p.Y-a.Y)/(p.Along-a.Along);
        const double vx=(b.X-p.X)/(b.Along-p.Along),vy=(b.Y-p.Y)/(b.Along-p.Along);
        auto sample=[&](double x,double y){return r.Vertex(field,x,y,floorM(x,y));};
        const auto in=sample(p.X-.01*ux,p.Y-.01*uy);
        const auto out=sample(p.X+.01*vx,p.Y+.01*vy);
        assert(in.VX*ux+in.VY*uy>0. && out.VX*vx+out.VY*vy>0.);
        const double jump=std::hypot(out.VX-in.VX,out.VY-in.VY);
        assert(jump<.1);
        peakJump=std::max(peakJump,jump);
        ++joins;
        // Probe the bisector on both banks, where the nearest-segment
        // switch no longer projects onto the original centreline join.
        const double norm=std::hypot(ux+vx,uy+vy);
        const double tx=(ux+vx)/norm,ty=(uy+vy)/norm;
        const double width=r.Width[i];
        for (double offset : {-2.,-1.,-.5,.5,1.,2.,-.9*width,-.8*width,.8*width,.9*width})
        {
            if (std::abs(offset)>.92*r.Width[i]) continue;
            const double x=p.X-ty*offset,y=p.Y+tx*offset;
            const auto before=sample(x-.01*tx,y-.01*ty);
            const auto after=sample(x+.01*tx,y+.01*ty);
            if (before.Depth<.04 || after.Depth<.04) continue;
            const double sideJump=std::hypot(before.VX-after.VX,before.VY-after.VY);
            assert(sideJump<.1);
            peakSide=std::max(peakSide,sideJump);
            ++sides;
            if (std::abs(offset)>2.) ++wideSides;
        }
        for (int k=-9;k<=9;++k)
        {
            const double side=.1*k*r.Width[i];
            const auto v=sample(p.X-side*vy,p.Y+side*vx);
            reverse+=v.VX*vx+v.VY*vy<-.01;
        }
    }
    printf("flow joins=%d peak_jump_m_s=%.5f reverse=%d sides=%d peak_side_m_s=%.5f wide=%d min_run=%.4f\n",
           joins,peakJump,reverse,sides,peakSide,wideSides,shortest);
    if (field.Seed==1166 && field.Radius==512.) assert(joins>100 && reverse>40 && sides>350 && wideSides>0);
    // Reject the deep straight-sided trench once cut by limiting every
    // downhill reach to the same maximum grade as a gentle approach.
    if (field.Seed==1166 && field.Radius==512.)
    {
        double narrow=10.,wide=0.;
        for (int i=0;i<r.Count;++i)
        {
            auto& p=r.Path[i];
            assert(floorM(p.X,p.Y)-p.Z<.85);
            if (i) assert(p.Z<=r.Path[i-1].Z);
            narrow=std::min(narrow,r.Width[i]);
            wide=std::max(wide,r.Width[i]);
        }
        assert(narrow<.8 && wide>2.5);
    }
    double minH=100.,dry=0.;
    double nearStart=1.e8;
    for (int i=1;i<r.Count;++i)
    {
        const auto& a=r.Path[i-1];
        const auto& b=r.Path[i];
        for (int j=0;j<=100;++j)
        {
            const double X=Mix(a.X,b.X,j*.01),Y=Mix(a.Y,b.Y,j*.01);
            nearStart=std::min(nearStart,std::hypot(X,Y));
            auto f=RillFace(X/r.Pitch,Y/r.Pitch);
            double H=f.At(nodes.at({f.X,f.Y}).Depth,nodes.at({f.X+f.Step,f.Y}).Depth,
                          nodes.at({f.X,f.Y+f.Step}).Depth);
            minH=std::min(minH,H);
            if (H<=0.) ++dry;
        }
    }
    int wet=0;
    for (auto& item:nodes)
    {
        if (item.second.Depth<=0.) continue;
        ++wet;
        int x=item.first.first,y=item.first.second;
        for (int i=x-1;i<=x;++i)
        for (int j=y-1;j<=y;++j)
            assert(cells.count({i,j}));
    }
    assert(std::abs(mouth.Z)<.00001 && wet>0);
    printf("seed=%u r=%.0f n=%d start=%.0f/%.0f end=%.0f/%.0f length=%.1f closest=%.1f cells=%zu wet=%d minH=%.3f dry=%.0f\n",
            field.Seed,field.Radius,r.Count,src.X,src.Y,mouth.X,mouth.Y,mouth.Along,nearStart,cells.size(),wet,minH,dry);
    assert(minH>0. && nearStart>=10.5);
    return true;
}

int main()
{
    // A valid drainage line can cross the player recovery point. In that
    // case leave the water mesh absent without changing the terrain query.
    CreekRoute crossing;
    crossing.Count=2;
    crossing.Points[0]={128*257+127,1.,0.};
    crossing.Points[1]={128*257+128,1.,4.};
    Rill stopped;
    stopped.Build({31u,512.,84.},crossing,[](int k){return 160.-(k%257);});
    assert(stopped.Count==0);
    const auto upper=RillFace(-.25,-.4);
    assert(upper.X==0 && upper.Y==0 && upper.Step==-1);
    assert(std::abs(upper.At(0.,4.,10.)-5.)<.00001);
    const auto lower=RillFace(-1.75,.5);
    assert(lower.X==-2 && lower.Y==0 && lower.Step==1);
    assert(std::abs(lower.At(0.,4.,10.)-6.)<.00001);
    int valid=0;
    setvbuf(stdout,nullptr,_IONBF,0);
    for (double radius : {512.,256.,1024.})
    for (U32 seed : {31u,109u,781u,87651u,0u,4294967295u,57u,140u})
        valid+=Trial({seed,radius,84.});
    assert(Trial({1166u,512.,84.}));
    assert(valid>=10 && valid<24);
    printf("Rill PASS %d routes, %d dry\n",valid,24-valid);
}
