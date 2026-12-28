#include "../../Source/UnwrittenLands/Keystone/RectangularBlank.h"
#include <cstdio>
#include <cstdlib>
using namespace Keystone::RectangularBlank;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
static Surface Box(Point lo,Point dims,bool split,bool seam){
    Surface s;
    std::map<Point,std::uint32_t> indices;
    auto index=[&](Point p){
        auto mi=indices.find(p);
        if(!seam&&mi!=indices.end())return mi->second;
        auto i=static_cast<std::uint32_t>(s.VertexUm.size());s.VertexUm.push_back(p);indices[p]=i;return i;
    };
    for(int axis=0;axis<3;++axis)for(int positive=0;positive<2;++positive){
        const int u=(axis+1)%3,w=(axis+2)%3;
        Point p=lo;p[axis]+=positive*dims[axis];
        Point q=p;q[u]+=dims[u];Point r=q;r[w]+=dims[w];Point t=p;t[w]+=dims[w];
        const auto a=index(p),b=index(q),c=index(r),d=index(t);
        auto tri=[&](std::uint32_t i,std::uint32_t j,std::uint32_t k){
            if(!positive)std::swap(j,k);
            s.Triangles.insert(s.Triangles.end(),{i,j,k});
        };
        if(split){
            Point mid=p;mid[u]+=dims[u]/2;mid[w]+=dims[w]/2;
            const auto m=index(mid);
            tri(a,b,m);tri(b,c,m);tri(c,d,m);tri(d,a,m);
        }else{tri(a,b,c);tri(a,c,d);}
    }
    return s;
}
int main(){
    int good=0,bad=0;
    for(int l:{1000,200000,2600000,4999000,5000000})for(int w:{1000,200000,701000,1000000})
    for(int d:{1000,250000,999000,1000000})for(int t:{-5000000,-1000,0,4000000})
    for(bool split:{false,true})for(bool seam:{false,true}){
        const Shape shape{l,w,d,1,false};const auto volume=std::uint64_t(l/1000)*(w/1000)*(d/1000);
        auto s=Box({t,t,t},{l,w,d},split,seam);
        Check(ClosedBlank(s,shape,volume),"translated prism with optional subdivisions/seams");++good;
        Check(!ClosedBlank(s,shape,volume+1),"wrong recorded volume");++bad;
        auto wrong=shape;wrong.Bend=true;Check(!ClosedBlank(s,wrong,volume),"bent stock refused");++bad;
        wrong=shape;wrong.Error=0;Check(!ClosedBlank(s,wrong,volume),"zero tolerance refused");++bad;
        wrong=shape;wrong.Error=1001;Check(!ClosedBlank(s,wrong,volume),"excess error refused");++bad;
        wrong=shape;wrong.Length+=1000;Check(!ClosedBlank(s,wrong,volume),"wrong dimensions refused");++bad;
        auto corrupt=s;corrupt.Triangles.resize(corrupt.Triangles.size()-3);
        Check(!ClosedBlank(corrupt,shape,volume),"missing triangle refused");++bad;
        corrupt=s;std::swap(corrupt.Triangles[0],corrupt.Triangles[1]);
        Check(!ClosedBlank(corrupt,shape,volume),"reversed face refused");++bad;
        corrupt=s;corrupt.Triangles[3]=corrupt.Triangles[0];corrupt.Triangles[4]=corrupt.Triangles[1];corrupt.Triangles[5]=corrupt.Triangles[2];
        Check(!ClosedBlank(corrupt,shape,volume),"duplicated triangle refused");++bad;
        corrupt=s;corrupt.Triangles[0]=static_cast<std::uint32_t>(corrupt.VertexUm.size());
        Check(!ClosedBlank(corrupt,shape,volume),"index outside vertices");++bad;
        corrupt=s;corrupt.VertexUm.push_back(corrupt.VertexUm[0]);
        Check(!ClosedBlank(corrupt,shape,volume),"unused vertex refused");++bad;
    }
    Shape shape{5000000,1000000,1000000,1000,false};
    const std::uint64_t volume=5000000000ULL;
    auto s=Box({5000001,0,0},{5000000,1000000,1000000},true,false);
    Check(!ClosedBlank(s,shape,volume),"coordinate upper bound refused");++bad;
    s=Box({0,0,0},{5000000,1000000,1000000},false,false);
    Check(ClosedBlank(s,shape,volume),"maximum stock avoids overflow");++good;
    auto s2=Box({0,0,0},{5000000,1000000,1000000},true,false);
    s.VertexUm.insert(s.VertexUm.end(),s2.VertexUm.begin(),s2.VertexUm.end());
    Check(!ClosedBlank(s,shape,volume),"unreferenced second surface");++bad;
    std::printf("PASS %d rectangular prisms, %d malformed/refused cases, exact bounded mm3\n",good,bad);
}
