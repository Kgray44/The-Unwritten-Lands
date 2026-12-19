#pragma once
#include "WindwardFixture.h"
#include "CoastObstacle.h"
#include "CoastShingle.h"
#include <algorithm>

// Private math replay of Island::Populate and FWindwardStand at 7b30ca9c.
// All coordinates in island metres. No instance data or runtime writes.
struct StockFixture:Fixture
{
    struct Trunk { int I,J; double X,Y,Z,Roll,SX,SY,SZ; };
    struct Rock { double X,Y,R; };
    std::vector<Trunk> Trees;
    std::vector<Rock> Stones;
    double BankDistance(double x,double y) const
    {
        double best=1000.;
        for (int k=1;k<River.Count;++k)
        {
            const auto& a=River.Path[k-1];
            const auto& b=River.Path[k];
            const double u=b.X-a.X,v=b.Y-a.Y;
            const double t=Mosaic::Sat(((x-a.X)*u+(y-a.Y)*v)/(u*u+v*v));
            best=std::min(best,std::hypot(x-a.X-t*u,y-a.Y-t*v));
        }
        return best;
    }
    // A full passage replay fits the bed before growing any stock.
    struct TerrainOnly {};
    template<class World>
    StockFixture(TerrainOnly,const World& world):Fixture(world,8) {}
    StockFixture():Fixture(1166)
    {
        auto hash=Coast::Scramble(Field.Seed^7u);
        for (double z:Grid) hash=Coast::Scramble(hash^unsigned(int(std::lround(z))));
        assert(hash==0x84a44bd3u && River.Count==151);
        Stock(false,[](const auto&,const auto&){return true;});
    }
    template<class World,class Keep>
    StockFixture(const World& world,const Keep& keep,bool west=false):Fixture(world,8) {Stock(true,keep,west);}
    template<class Keep>
    void Stock(bool wide,const Keep& keep,bool west=false)
    {
        for (int j=wide ? -25 : -11;j<=30;++j)
        for (int i=west ? -44 : -15;i<=(wide ? 53 : 28);++i)
        {
            auto roll=[&](int n){return Coast::Unit(Field.Seed,i,j,16+n);};
            const double x=(i+.12+.76*roll(0))*3.65,y=(j+.12+.76*roll(1))*3.65;
            if (x*x+y*y<36. || (x>0. && std::abs(y)<3.)) continue;
            const double z=Base(x,y);
            if (z<4.2) continue;
            const int k=int(x*.25+128.)+257*int(y*.25+128.);
            const double slope=std::max(std::abs(Grid[k+1]-Grid[k]),std::abs(Grid[k+257]-Grid[k]))/400.;
            const auto patch=Coast::HabitatAt(Field,x,y,z,slope);
            if (slope>.58 || roll(2)>.64f*(.014+.16*(1.-patch.Meadow)+1.26*patch.Woods)) continue;
            const double scale=(.87+.31*patch.Woods)*(roll(9)<.16 ? .56 : 1.)*(.64+.78*roll(3));
            if (BankDistance(x,y)<1.96+1.28*scale) continue;
            Trees.push_back({i,j,x,y,z-.02*scale,6.*(roll(5)-.5),scale,scale*(.83+.34*roll(6)),scale*(.78+.44*roll(7))});
        }
        // LOD0 bounding box from Tools/GroveArt._boulder. Native bounds still win.
        constexpr double ex=1.10209408043,ey=.83479100236,ez=.87637257005;
        const double radius=std::hypot(ex,ey,ez);
        for (int j=wide ? -18 : -9;j<=20;++j)
        for (int i=west ? -30 : -10;i<=(wide ? 36 : 19);++i)
        {
            Coast::StoneSite s;
            const auto z=[&](int n){return Grid[n];};
            if (!Coast::BoulderAt(Field,i,j,true,z,s) || !keep(s,z)) continue;
            const double yaw=s.Yaw*.017453292519943295,roll=s.Roll*.017453292519943295;
            const double u=-.02214940038*s.Scale;
            const double v=-.07550971073*s.ScaleY*std::cos(roll)+.09458623008*s.ScaleZ*std::sin(roll);
            Stones.push_back({s.X+u*std::cos(yaw)-v*std::sin(yaw),s.Y+u*std::sin(yaw)+v*std::cos(yaw),
                              radius*std::max({s.Scale,s.ScaleY,s.ScaleZ})});
        }
        Coast::ScatterShingle(Field,River,[&](const Coast::Shingle& s){
            if (wide || (s.X>=-55. && s.X<=110. && s.Y>=-48. && s.Y<=110.))
                Stones.push_back({s.X,s.Y,radius*.5*std::max({s.Length/ex,s.Width/ey,s.Height/ez})});
        });
    }
    bool OnStone(double x,double y,double pad) const
    {
        for (const auto& s:Stones)
            if ((s.X-x)*(s.X-x)+(s.Y-y)*(s.Y-y)<(s.R+pad)*(s.R+pad)) return true;
        return false;
    }
    double Cover(double x,double y,double& nearRoot) const
    {
        nearRoot=1000.;
        double shade=0.;
        for (const auto& t:Trees)
        {
            if (std::abs(t.X-x)>11. || std::abs(t.Y-y)>11.) continue;
            const double d=std::hypot(t.X-x,t.Y-y);
            shade+=.56*(1.-Coast::Ramp(1.,6.6,d));
            nearRoot=std::min(nearRoot,d);
        }
        return Mosaic::Sat(shade);
    }
    bool Floodplain(double x,double y,double z) const
    {
        for (int k=1;k<River.Count;++k)
        {
            const auto& a=River.Path[k-1];
            const auto& b=River.Path[k];
            if (z>=std::max(a.Z,b.Z)+.07) continue;
            const double u=b.X-a.X,v=b.Y-a.Y;
            const double t=Mosaic::Sat(((x-a.X)*u+(y-a.Y)*v)/(u*u+v*v));
            if (std::hypot(x-a.X-t*u,y-a.Y-t*v)<4.35 && z<a.Z+(b.Z-a.Z)*t+.07) return true;
        }
        return false;
    }
    std::optional<B::Distances> DistancesAt(double x,double y) const
    {
        return B::Distances{BankDistance(x,y)-B::Bank::Radius,{}};
    }
};
