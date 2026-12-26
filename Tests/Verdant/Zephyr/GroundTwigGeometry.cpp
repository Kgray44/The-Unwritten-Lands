#include "Verdant/Zephyr/GroundTwigGeometry.h"
#include <cassert>
#include <cmath>
#include <iterator>
#include <iostream>
using namespace Verdant::Zephyr::TwigGeometry;
template<size_t N,size_t M>
void Check(const Vertex (&v)[N],const int (&i)[M],double cut,int side)
{
    assert(N>100 && M%3==0);
    unsigned caps=0,valid=0;
    for (auto& p:v)
    {
        assert((p.X-cut)*side>=-1e-4);
        if (std::abs(p.X-cut)<1e-4 && p.NX==-side && p.NY==0 && p.NZ==0) ++caps;
    }
    assert(caps>=8);
    for (unsigned k=0;k<M;k+=3)
    {
        for (unsigned j=0;j<3;++j) assert(i[k+j]>=0 && size_t(i[k+j])<N);
        const auto& a=v[i[k]];const auto& b=v[i[k+1]];const auto& c=v[i[k+2]];
        const double x=(b.Y-a.Y)*(c.Z-a.Z)-(b.Z-a.Z)*(c.Y-a.Y);
        const double y=(b.Z-a.Z)*(c.X-a.X)-(b.X-a.X)*(c.Z-a.Z);
        const double z=(b.X-a.X)*(c.Y-a.Y)-(b.Y-a.Y)*(c.X-a.X);
        if (x*x+y*y+z*z>1.e-12) ++valid;
    }
    assert(valid*100>=(M/3)*99);
    std::cout<<"cap vertices="<<caps<<" triangles="<<M/3<<" valid="<<valid<<"\n";
}
int main()
{
    Check(ForkedTwigLeft,ForkedTwigLeftIndices,-8.305,-1);
    Check(ForkedTwigRight,ForkedTwigRightIndices,-8.305,1);
    Check(StormStickLeft,StormStickLeftIndices,-12.265,-1);
    Check(StormStickRight,StormStickRightIndices,-12.265,1);
    assert(ForkedTwigSourceTriangles==466 && StormStickSourceTriangles>ForkedTwigSourceTriangles);
}
