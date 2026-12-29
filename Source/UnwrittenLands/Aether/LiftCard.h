#pragma once
#include "Slipway.h"
#include <sstream>

namespace Aether {
// Read-only projection. Follow the exact physical item across fitting and
// removal. A removed blank is an ancestor, never a second selectable part.
inline constexpr std::array<Id,8> liftParts{805,826,827,823,824,825,828,829};
inline std::string liftCard(const Slipway& yard,const Custody& s,size_t index,bool local){
    if(!local||index>=liftParts.size()||!yard.shop.active())return {};
    if(!yard.intact(s))return "Check the workshop ledger.";
    auto id=liftParts[index];
    if((id==826||id==827)&&!s.parent(id))id-=5;
    if(!s.parent(id))return "Shavings stay on the rack after turning.";
    const auto& events=yard.shop.history;
    for(size_t i=events.size();i-->0;){
        const auto& current=events[i];
        if(current.Item!=id)continue;
        const auto trace=Quartermaster::TraceHistory(current,{events.data(),i},true);
        if(trace.Status!=Quartermaster::HistoryStatus::Complete||trace.Events.empty())break;
        const auto& source=trace.Events.front();
        int fittings=0,removals=0;
        for(const auto& entry:trace.Events){
            fittings+=entry.Kind==Quartermaster::HistoryKind::Installed;
            removals+=entry.Kind==Quartermaster::HistoryKind::Removed;
        }
        std::ostringstream out;
        out<<"#"<<id<<" · "<<current.Facts.MassGrams<<" g";
        if(id==805)out<<" shell + "<<Quartermaster::LoadOf(s.graph,id).Contents.MassGrams<<" g fitted";
        if(current.Facts.Known&Quartermaster::KnownLength)out<<" · "<<current.Facts.LengthMm<<" mm";
        out<<" · "<<(s.parent(id)==805?"in cradle":s.parent(id)==820?"on lathe":
            s.parent(id)==804?"on frame":"on rack");
        out<<"\nFrom #"<<source.Item<<" · maker #"<<current.Actor<<" · fitted "<<fittings<<" · removed "<<removals;
        return out.str();
    }
    return "History unavailable.";
}
}
