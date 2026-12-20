#pragma once
#include "ProvinceLanding.h"
#include <vector>

namespace Terra::Province::Survey
{
// Fine cells preserve the Ground diagonal. Coarse fans share the entire
// boundary with their fine neighbours, even at inside corners.
struct Grid
{
    static constexpr int B=16,N=2*Half/B;
    std::array<int,N*N> Base{};
    std::optional<Landing::Approach> Fall;
    int Fine=0;
    bool Dense(int i,int j) const
    {
        return i>=0 && j>=0 && i<N && j<N && Base[j*N+i]>=0;
    }
    void Select(const Ground& g,const Landing::Chart& chart)
    {
        Base.fill(-1);
        Fine=0;
        Fall.reset();
        for (int r:{1,2,0}) for (int hand:{1,-1})
        {
            const auto a=Landing::Inspect(g,chart,r,hand,1.61);
            if (a && a->Fits({a->Look.X,a->Look.Y},80.) &&
                (!Fall || a->StageFallM>Fall->StageFallM)) Fall=a;
        }
        const auto start=chart.Start;
        const double dx=Fall ? Fall->Look.X-start.X : 0.,dy=Fall ? Fall->Look.Y-start.Y : 0.;
        const double length2=dx*dx+dy*dy;
        for (int j=0;j<N;++j) for (int i=0;i<N;++i)
        {
            const double x=i*B-Half+8.-start.X,y=j*B-Half+8.-start.Y;
            const double t=length2>0. ? std::clamp((x*dx+y*dy)/length2,0.,1.) : 0.;
            if (std::max(std::abs(x),std::abs(y))<=168. ||
                (Fall && (std::max(std::abs(x-dx),std::abs(y-dy))<=120. ||
                          std::hypot(x-t*dx,y-t*dy)<=28.)))
            {
                Base[j*N+i]=0;
                ++Fine;
            }
        }
    }
    int Offset(int x,int y,int step) const
    {
        const int u=x+Half-(step<0),v=y+Half-(step<0);
        if (u<0 || v<0 || !Dense(u/B,v/B)) return -1;
        return Base[v/B*N+u/B]+6*(v%B*B+u%B)+3*(step<0);
    }
    template<class Emit,class Keep>
    bool Build(const Emit& triangle,const Keep& current)
    {
        int index=0;
        for (int j=0;j<N;++j)
        {
            if (!current()) return false;
            for (int i=0;i<N;++i)
            {
                const int x=i*B-Half,y=j*B-Half;
                const auto face=[&](int a,int b,int c,int d,int e,int f){
                    index+=3;
                    return triangle(x+a,y+b,x+c,y+d,x+e,y+f);
                };
                if (Dense(i,j))
                {
                    Base[j*N+i]=index;
                    for (int v=0;v<B;++v) for (int u=0;u<B;++u)
                        if (!face(u,v,u,v+1,u+1,v) || !face(u+1,v+1,u+1,v,u,v+1)) return false;
                    continue;
                }
                const auto fan=[&](int a,int b,int da,int db,bool split){
                    const int step=split ? 1 : B;
                    for (int n=0;n<B;n+=step)
                        if (!face(8,8,a+n*da,b+n*db,a+(n+step)*da,b+(n+step)*db)) return false;
                    return true;
                };
                if (!fan(0,0,0,1,Dense(i-1,j)) || !fan(0,B,1,0,Dense(i,j+1)) ||
                    !fan(B,B,0,-1,Dense(i+1,j)) || !fan(B,0,-1,0,Dense(i,j-1))) return false;
            }
        }
        return current();
    }
};

class Rows
{
    struct Cell {int Y=-Half-1,Index=-1;};
    static constexpr int Width=2*Half+1;
    std::vector<Cell> Buffer;
public:
    Rows():Buffer(Width*(Grid::B+1)){}
    int& At(int x,int y)
    {
        auto& row=Buffer[((y+Half)%(Grid::B+1))*Width+x+Half];
        if (row.Y!=y) row={y,-1};
        return row.Index;
    }
    void Free(){std::vector<Cell>().swap(Buffer);}
};
}
