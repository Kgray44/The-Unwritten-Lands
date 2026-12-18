#pragma once
#include <map>
#include <vector>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include "../../Source/UnwrittenLands/CoastDischarge.h"

namespace Confluence
{
// Transform the section normal instead of every interpolated velocity.
// The rim operator I - w*n*n^T is symmetric, so either gives the same flux.
struct SectionAxis
{
    double X,Y;
    bool Project(const Coast::ChannelRock& rock,double x,double y,double level,double pitch)
    {
        return rock.Waterline(x,y,level,pitch,[&](double nx,double ny,double weight){
            const double normal=weight*(X*nx+Y*ny);
            X-=normal*nx;
            Y-=normal*ny;
        });
    }
};

// Offline experiment. Integrate signed velocity on the same triangle
// interpolation as the query. One multiplier per mesh vertex preserves
// direction and the ratio between downstream and lateral velocity.
struct GridFit
{
    using Key=std::pair<int,int>;
    struct Vertex { double Gain=1., Upper=1.; };
    struct Row
    {
        std::map<Key,double> Flux;
        double Norm2=0.;
    };
    std::map<Key,Vertex> Vertices;
    std::vector<Row> Rows;

    double Scale(int x,int y) const
    {
        auto it=Vertices.find({x,y});
        return it==Vertices.end() ? 1. : it->second.Gain;
    }

    template<class Nodes>
    void Fit(const Coast::Rill& r,const Coast::Discharge& d,const Nodes& node,int multiple,
             bool projectRim=false)
    {
        Vertices.clear();
        Rows.clear();
        if (r.Rocks.size()!=1 || d.Rate<=0. || multiple<=0)
            throw std::invalid_argument("Expected one measured rock and a fitted stream");
        const auto& rock=r.Rocks.front();
        for (int i=0;i<d.End;++i)
        {
            const auto& a=r.Path[i];
            const auto& b=r.Path[i+1];
            const double dx=(b.X-a.X)/(b.Along-a.Along),dy=(b.Y-a.Y)/(b.Along-a.Along);
            const int samples=multiple*Coast::Discharge::Subdivisions;
            for (int j=0;j<samples;++j)
            {
                const double t=double(j)/samples;
                const double x=Coast::Mix(a.X,b.X,t),y=Coast::Mix(a.Y,b.Y,t);
                if (std::hypot(x-rock.X,y-rock.Y)>4.) continue;
                const double half=Coast::Mix(r.Width[i],r.Width[i+1],t)+.1;
                const double pitch=2.*half/Coast::Discharge::Strips;
                Row& row=Rows.emplace_back();
                for (int k=0;k<Coast::Discharge::Strips;++k)
                {
                    const double off=(k+.5)*pitch-half;
                    const double u=x-dy*off,v=y+dx*off;
                    const auto f=Coast::RillFace(u/r.Pitch,v/r.Pitch);
                    const auto A=node(f.X,f.Y),B=node(f.X+f.Step,f.Y),C=node(f.X,f.Y+f.Step);
                    const double depth=f.At(A[0],B[0],C[0]);
                    if (depth<=0.) continue;
                    SectionAxis axis{dx,dy};
                    if (projectRim && !axis.Project(rock,u,v,f.At(A[5],B[5],C[5]),r.Pitch)) continue;
                    const auto add=[&](const auto& v,Key key,double weight){
                        if (weight<=0. || v[0]<=0.) return;
                        const double speed=std::hypot(v[1],v[2]);
                        if (speed<1.e-8) return;
                        Vertices[key].Upper=std::clamp(Coast::Discharge::Cap/speed,1.,1.35);
                        row.Flux[key]+=pitch*depth*weight*(axis.X*v[1]+axis.Y*v[2])/d.Rate;
                    };
                    add(A,{f.X,f.Y},1.-f.U-f.V);
                    add(B,{f.X+f.Step,f.Y},f.U);
                    add(C,{f.X,f.Y+f.Step},f.V);
                }
                for (const auto& v:row.Flux) row.Norm2+=v.second*v.second;
            }
        }
        // Alternate sweep direction to avoid always giving the downstream
        // control the last adjustment. Clamp after each relaxed projection.
        for (int pass=0;pass<4;++pass)
        {
            std::reverse(Rows.begin(),Rows.end());
            for (const auto& row:Rows)
            {
                if (row.Norm2<1.e-12) continue;
                double error=1.;
                for (const auto& [key,flux]:row.Flux) error-=flux*Vertices.at(key).Gain;
                for (const auto& [key,flux]:row.Flux)
                {
                    auto& v=Vertices.at(key);
                    v.Gain=std::clamp(v.Gain+.55*error*flux/row.Norm2,.75,v.Upper);
                }
            }
        }
    }
};
}
