#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cstdio>
#include <cassert>

int main()
{
    using namespace ExplorerDrape;
    int blocked=0,frames=0,touched=0,held=0;
    float closest=1.e5f,peak=0.f,stockPeak=0.f;
    for (bool pack:{false,true})
    for (float wet:{0.f,.95f})
    for (float theta:{-.3616f,0.f,.3616f})
    for (float breeze:{-220.f,0.f,230.f})
    {
        // H01 ChairB neck and pelvis relative to the seat, reflected yaw
        // and a simple fitted shirt envelope. Centimetres.
        Cloth cape,stock;
        cape.Fit(112.f,83.f,wet);
        stock=cape;
        Frame f;
        f.Wind={breeze,50,0};
        f.Pack=pack;
        f.Gust=.35f; f.HemGust=.5f;
        f.Floor=-66.5f;
        const float c=std::cos(theta),s=std::sin(theta);
        f.Hips=Point{-10.54f,-1.57f,-52.f}.Turn(c,s);
        f.Knees[0]={24,-9,-52};f.Knees[1]={24,9,-52};
        f.Ankles[0]={47,-12,-100};f.Ankles[1]={47,12,-100};
        Tunic shirt;
        shirt.Clear();
        for (int y=-18;y<=18;y+=2)
            for (int z=-57;z<-7;z+=2)
                shirt.Include((-10.54f-9.f+s*y)/c,float(y),float(z),false);
        shirt.Finish();
        f.Shirt=&shirt;
        f.ChairX=(-10.54f-17.25f)/c;
        f.ChairSlope=s/c;
        for (int step=0;step<100;++step)
        {
            f.Chair=false;
            stock.Advance(f,step==0);
            f.Chair=step>=5 && step<94;
            cape.Advance(f,step==0);
            if (step<5)
                for (int i=0;i<Cloth::N;++i)
                    assert((cape.Position[i]-stock.Position[i]).Square()==0.f);
            if (!f.Chair) continue;
            ++frames;
            Cloth::Grid display;
            cape.BetweenSteps(f,display);
            for (int i=Cloth::W;i<Cloth::N;++i)
            {
                const Point p=stock.Position[i];
                if (p.z<=-20.f && std::abs(1.57f+s*p.x+c*p.y)<26.5f &&
                    10.54f+c*p.x-s*p.y<-18.5f) ++blocked;
                for (Point q:{cape.Position[i],display[i]})
                {
                    assert(std::isfinite(q.x+q.y+q.z));
                    assert(q.x<=f.BackLimit(q.y,q.z)+.002f);
                    assert(q.z>=f.Floor+1.999f);
                    if (q.z<=-20.f && std::abs(1.57f+s*q.x+c*q.y)<26.5f)
                    {
                        ++touched;
                        const float d=10.54f+c*q.x-s*q.y+18.5f;
                        closest=std::min(closest,d);
                        if (d<0.f) ++held;
                    }
                }
                if (step>=6)
                {
                    stockPeak=std::max(stockPeak,std::sqrt((stock.Position[i]-stock.Previous[i]).Square()));
                    peak=std::max(peak,std::sqrt((cape.Position[i]-cape.Previous[i]).Square()));
                }
            }
        }
    }
    std::printf("frames %d stock low/back %d submitted+simulated low %d beyond %d clearance %.3f cm peak residual %.2f cm\n",
        frames,blocked,touched,held,closest,peak);
    assert(peak<=stockPeak);
    assert(blocked>100 && touched>500 && !held && closest>1.f);
}
#endif
