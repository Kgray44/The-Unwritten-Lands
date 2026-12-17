#pragma once

#include <algorithm>

namespace Coast
{
// Emit only when at least one edge is split. Both refinement passes use
// the same winding and the same transition triangles.
template<class Emit>
bool ShoreFan(const int* v,const int* m,Emit&& emit)
{
    const int splits=(m[0]>=0)+(m[1]>=0)+(m[2]>=0);
    if (!splits) return false;
    if (splits==3)
    {
        emit(v[0],m[0],m[2]);
        emit(v[1],m[1],m[0]);
        emit(v[2],m[2],m[1]);
        emit(m[0],m[1],m[2]);
    }
    else
    {
        // Rotate so the split edge comes first, with any other split next.
        int j=0;
        while (m[j]<0 || (splits==2 && m[(j+1)%3]<0)) ++j;
        const int k=(j+1)%3, c=v[(j+2)%3];
        emit(v[j],m[j],c);
        if (splits==1) emit(m[j],v[k],c);
        else
        {
            emit(m[j],v[k],m[k]);
            emit(m[j],m[k],c);
        }
    }
    return true;
}

// Each original edge has one owner, indexed by its smaller endpoint and
// orientation. Adjacent triangles therefore share both topology and phase.
// Provide 3 * Width * Width cache entries initialized to -1.
template<int Width, class DepthAt, class Insert, class Emit>
void ShoreGrid(const int* indices, int count, double limit, int* cache,
               DepthAt depth, Insert insert, Emit emit)
{
    auto edge=[&](int a,int b)
    {
        if (a>b) std::swap(a,b);
        int& mid=cache[3*a+(b-a==1 ? 0 : b-a==Width ? 1 : 2)];
        if (mid==-1)
        {
            const double x=depth(a), y=depth(b);
            // Leave the stretched horizon ring and its falloff untouched.
            const auto interior=[](int i)
            {
                const int u=i%Width, v=i/Width;
                return std::min({u,v,Width-1-u,Width-1-v})>=8;
            };
            mid=std::max(x,y)>-1.2 && std::min(x,y)<limit && interior(a) && interior(b)
                ? insert(a,b,(x+y)*.5) : -2;
        }
        return mid;
    };
    for (int i=0;i<count;i+=3)
    {
        const int* v=indices+i;
        const int m[]={edge(v[0],v[1]),edge(v[1],v[2]),edge(v[2],v[0])};
        if (!ShoreFan(v,m,emit)) emit(v[0],v[1],v[2]);
    }
}
}
