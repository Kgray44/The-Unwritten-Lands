// Compile twice with MSVC /fp:fast (game) and /fp:precise (editor).
#include "../../Source/UnwrittenLands/Verdant/Terra/Valley.h"
#include "../../Source/UnwrittenLands/CoastRill.h"
#include <cstdio>
#include <vector>

int main()
{
    using Row=Unwritten::Reach::FTerms;
    const Coast::Field field{1166u,512.,84.};
    const auto world=Terra::Valley::GenerateCove(field);
    if (!world.Valid() || world.Digest!=0x13780f7cu) return 2;
    const auto z=[&](int k){return world.HeightCm(k);};
    Coast::Rill r;
    r.Build(field,world.Course,z,true,true,true);
    if (r.Count<120) return 3;
    std::vector<Row> rows;
    for (int i=1;i<r.Count;++i) rows.push_back(Row::Read(r,i));
    int n=0,diff=0;
    for (int i=1;i<r.Count;++i)
    for (int y=-14;y<=14;++y)
    for (int x=-14;x<=14;++x)
    {
        const double u=(std::floor(r.Path[i].X/r.Pitch)+x)*r.Pitch;
        const double v=(std::floor(r.Path[i].Y/r.Pitch)+y)*r.Pitch;
        const auto f=Coast::RillFace(u/4.,v/4.);
        const int k=(f.Y+128)*257+128+f.X;
        const double h=f.At(z(k),z(k+f.Step),z(k+257*f.Step))*.01;
        Coast::RockStrike a,b;
        const int lo=std::max(1,i-12),hi=std::min(r.Count-1,i+12);
        const auto fast=r.Vertex(field,u,v,h,lo,hi,rows,&a);
        const auto direct=r.Vertex(field,u,v,h,lo,hi,{},&b);
        ++n;
        if (!Unwritten::Reach::Same(fast,direct) || a.Index!=b.Index ||
            a.Energy!=b.Energy || a.NX!=b.NX || a.NY!=b.NY)
        {
            if (!diff) std::printf("first delta depth %.17g along %.17g cross %.17g vx %.17g vy %.17g bed %.17g\n",
                fast.Depth-direct.Depth,fast.Along-direct.Along,fast.Cross-direct.Cross,
                fast.VX-direct.VX,fast.VY-direct.VY,fast.Bed-direct.Bed);
            ++diff;
        }
    }
    std::printf("Cove reaches samples=%d differences=%d\n",n,diff);
    return diff!=0;
}
