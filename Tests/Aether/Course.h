#pragma once
#include "Aether/Channel.h"
#include "CoastDischarge.h"

// A real drainage fit feeding a test installation. No UE placements.
struct Course {
    Coast::Rill r;
    Coast::Discharge q;
    Course(){
        using namespace Coast;
        // Same v7 generation path as Tests/Confluence/ReachFields.
        const Field f{1166,512.,84.};
        std::vector<double> h(257*257);
        for (int k=0;k<257*257;k++) h[k]=100.*TerrainHeight(f,7,4.*(k%257-128),4.*(k/257-128));
        auto height=[&](int k){return h.at(k);};
        auto land=[&](double x,double y) {
            const auto q=RillFace(x*.25,y*.25);
            const int k=(q.Y+128)*257+q.X+128;
            return q.At(h.at(k),h.at(k+q.Step),h.at(k+257*q.Step))*.01;
        };
        const auto route=TraceCreek(f,7,true,height);
        Catchment basin;
        basin.Gather(route,height);
        r.Build(f,route,height,true,true,true);
        r.FocusRapids();
        q.Build(f,r,land,true,&route,&basin);
    }
    Confluence::Stroke steepest(const Confluence::RunOfRiver& book)const{
        Confluence::Stroke best;
        for(int i=0;i<q.End;++i)
            for(int j=i+1;j<q.End&&r.Path[j].Along-r.Path[i].Along<=12.;++j){
                auto s=book.propose(i,j,r.Path[i].Z-r.Path[j].Z);
                if(s.valid()&&s.dropMm>best.dropMm)best=s;
            }
        return best;
    }
    Confluence::Stroke first(const Confluence::RunOfRiver& book)const{
        Confluence::Stroke s;
        for(int i=0;i<q.End&&!s.valid();++i)
            for(int j=i+1;j<q.End&&r.Path[j].Along-r.Path[i].Along<=12.;++j){
                s=book.propose(i,j,r.Path[i].Z-r.Path[j].Z);
                if(s.valid())break;
            }
        return s;
    }
};
