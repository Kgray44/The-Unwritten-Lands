#pragma once
#include "Verdant/Relics/Afterstorm.h"
#include "NurseTest.h"

namespace StormDebris=Verdant::Relics::Afterstorm;
static void DriftFloor(const V::World& w,const std::string& name,const W::Canopy& canopy,
                       const F::Candidates& sites,const Rights& fixed,const std::string& folder,
                       const std::vector<Deadwood::Item>& physical,const W::CanopyLayer& early)
{
    Rights floor,other;
    std::vector<Nurse::Growth> realized;
    for (std::size_t i=0;i<canopy.Count();++i)
    {
        const auto t=*canopy.Parent(i);
        floor.Add(t.X,t.Y,t.Scale*Art::Find(t.Form)->CrownM);
    }
    std::ifstream inventory(folder+"/"+name+"MixedPreviewBounds.csv");
    std::string line,kind;
    assert(std::getline(inventory,line));
    unsigned events=0;
    while (std::getline(inventory,line))
    {
        std::uint64_t id;
        unsigned form,ordinal;
        double x,y,r;
        assert(Row(line)>>kind>>id>>form>>ordinal>>x>>y>>r);
        if (kind=="event")
        {
            const auto& part=sites.Parts.at(events++);
            assert(id==part.Event && form==part.Form && ordinal==part.Ordinal &&
                   x==part.X && y==part.Y && r==part.RadiusM);
        }
        if (kind!="event" || id!=Nurse::Treefall) other.Add(x,y,r);
        if (kind=="regrowth" && (form==503 || form==412))
        {
            unsigned active;
            assert(Row(line)>>kind>>id>>form>>ordinal>>x>>y>>r>>active);
            if (active) realized.push_back({id,form,x,y,r});
        }
        floor.Add(x,y,r);
    }
    assert(events==sites.Parts.size());
    CommunityTest(w,canopy,sites,physical,fixed,other,realized,early);
    const auto clear=[&](double x,double y,double r){
        return floor(x,y,r) && fixed(x,y,r);
    };
    const auto mask=[&](const StormDebris::ContactMask& m,std::uint64_t token){
        const auto& f=m.Piece;
        return token==Token+1 && m.LowM<f.Pose.Origin.Z && f.Pose.Origin.Z<m.HighM &&
               m.SupportM>0. && m.SupportM<f.RadiusM && clear(f.Pose.Origin.X,f.Pose.Origin.Y,f.RadiusM);
    };
    const auto result=StormDebris::FitAll(w,canopy,Token+1,sites,clear,mask);
    assert(result && result->Pieces.size()==(name=="Ridge" ? 33u : name=="Corrie" ? 47u : 4u));
    assert(!StormDebris::FitAll(w,canopy,Token,sites,clear,mask));
    auto denyLast=[&](const StormDebris::ContactMask& m,std::uint64_t)->std::optional<bool>{
        if (m.Piece==result->Pieces.back().Piece) return {};
        return true;
    };
    assert(!StormDebris::FitAll(w,canopy,Token+1,sites,clear,denyLast));
    const auto& point=result->Pieces.back().Piece.Pose.Origin;
    floor.Add(point.X,point.Y,.01);
    assert(!StormDebris::FitAll(w,canopy,Token+1,sites,clear,mask));
    std::cout<<name<<" grounded litter "<<result->Pieces.size()<<" stamp="<<std::hex
             <<result->Receipt<<std::dec<<" PASS\n";
}
