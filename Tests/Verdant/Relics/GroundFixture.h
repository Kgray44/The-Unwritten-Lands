#pragma once
#include <cassert>
#include <cmath>
#include <map>
#include <vector>

struct Rights
{
    struct Disc {double X,Y,R;};
    std::map<std::pair<int,int>,std::vector<Disc>> Cells;
    void Add(double x,double y,double r)
    {
        assert(r>0. && r<14.);
        Cells[{int(std::floor(x/16.)),int(std::floor(y/16.))}].push_back({x,y,r});
    }
    bool operator()(double x,double y,double r) const
    {
        for (int j=int(std::floor((y-r-14.)/16.));j<=int(std::floor((y+r+14.)/16.));++j)
        for (int i=int(std::floor((x-r-14.)/16.));i<=int(std::floor((x+r+14.)/16.));++i)
        {
            auto it=Cells.find({i,j});
            if (it==Cells.end()) continue;
            for (const auto& q:it->second)
                if ((q.X-x)*(q.X-x)+(q.Y-y)*(q.Y-y)<(r+q.R)*(r+q.R)) return false;
        }
        return true;
    }
};
