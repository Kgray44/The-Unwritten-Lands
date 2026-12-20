#pragma once
#include "ProvinceCrag.h"

// A static rockfall deposit attached to an existing cut. Never sample a
// second terrain or treat a loose fragment as a grappling anchor.
namespace Terra::Province::Crag
{
// The footprint supplies exact extrema over the intersected terrain
// triangles. Protect every potential water vertex, even on a diagonal.
template<class Bed,class Clear,class Add>
void Fragments(const Bed& ground,const Survey::Grid& grid,const Block& parent,
               const Clear& clear,const Add& add)
{
    if (!grid.Fall || parent.Height<4.) return;
    Random draw{parent.Key^0x41bf30d5u};
    int count=0;
    double firstX=0.,firstY=0.,firstRadius=0.;
    for (int j=0;j<12 && count<3;++j)
    {
        const double beta=(draw.Next()-.5)*.68;
        const double u=parent.AxisX*std::cos(beta)-parent.AxisY*std::sin(beta);
        const double v=parent.AxisY*std::cos(beta)+parent.AxisX*std::sin(beta);
        const double r=count ? firstRadius*(.24+.32*draw.Next()) : .36+.49*draw.Next();
        const double travel=count ? firstRadius+r+.36*draw.Next() : parent.HalfLength+r+.12+2.4*draw.Next();
        const double turn=count ? (draw.Next()-.5)*4.6 : 0.;
        const double x=(count ? firstX : parent.Centre.X)+(u*std::cos(turn)-v*std::sin(turn))*travel;
        const double y=(count ? firstY : parent.Centre.Y)+(v*std::cos(turn)+u*std::sin(turn))*travel;
        const auto seat=ground.Footprint(x,y,r);
        if (!seat || seat->MinBankM<=1.42 || seat->MinCoastM<=1. || seat->MaxGrade>.60 ||
            seat->ElevationM+seat->RiseM>parent.Centre.Z+parent.Height*.48 ||
            seat->ElevationM-seat->DropM<7.1) continue;
        const double height=r*(.72+.66*draw.Next());
        const double low=seat->ElevationM-seat->DropM-.07;
        const Block b{{x,y,low},u,v,.78*r,.60*r,height+seat->ElevationM-low,draw.State,parent.Side};
        bool ok=true;
        for (int a=int(std::floor(x-r))-1;ok && a<=int(std::ceil(x+r))+1;++a)
        for (int c=int(std::floor(y-r))-1;ok && c<=int(std::ceil(y+r))+1;++c)
        {
            if (!Touches(b,a,c,1.42)) continue;
            const auto h=ground.At(a,c);
            ok=h && grid.Offset(a,c,1)>=0 && h->ElevationM>1. &&
                (h->BankM>0. || h->ElevationM>=h->StageM+.05);
        }
        for (int k=0;k<=grid.Fall->Intervals && ok;++k)
        {
            const auto p=grid.Fall->At(k);
            ok=!Touches(b,p.X,p.Y,1.6);
        }
        if (!ok || !clear(b)) continue;
        add(b);
        if (!count) {firstX=x; firstY=y; firstRadius=r;}
        ++count;
    }
}

template<class Emit>
void Shard(const Block& b,const Emit& emit)
{
    Random rng{b.Key};
    const auto p=[&](double a,double c,double z){
        const double x=a*b.HalfLength,y=c*b.HalfWidth;
        return Point{b.Centre.X+x*b.AxisX-y*b.AxisY,b.Centre.Y+y*b.AxisX+x*b.AxisY,b.Centre.Z+z*b.Height};
    };
    constexpr int N=7;
    Point low[N],ridge[N],cap[N];
    for (int i=0;i<N;++i)
    {
        const double turn=(i+.26*rng.Next())*(6.283185307179586/N);
        const double a=std::cos(turn),c=std::sin(turn);
        const double scale=.41+.39*rng.Next();
        low[i]=p(a*.87,c*.87,0.);
        ridge[i]=p(a,c,.52+.14*rng.Next());
        cap[i]=p(a*scale-.09,c*scale,.81-.12*a+.06*rng.Next());
    }
    for (int i=0;i<N;++i)
    {
        const auto j=(i+1)%N;
        emit(p(0.,0.,0.),low[j],low[i],.6);
        emit(low[i],low[j],ridge[j],.73);
        emit(low[i],ridge[j],ridge[i],.82);
        emit(ridge[i],ridge[j],cap[i],.93);
        emit(ridge[j],cap[j],cap[i],.96);
        emit(p(-.09,0.,1.),cap[i],cap[j],1.);
    }
}
}
