#pragma once
#include "FirstLight.h"
#include <sstream>

namespace Aether {
// Solo owner's private index. Read the original observation or receipt.
// There is no second unlock list and no link to manuscript export.
inline std::string fieldNotes(const Session& m){
    if(!m.host||!m.sketch)return {};
    std::ostringstream out;
    out<<(m.awake?"Field leaves":"Dormant field leaves")<<" · private\n";
    if(!m.book.note.empty())out<<"In my hand · "<<m.book.note<<"\n";
    int copied=0;
    for(const auto& row:m.log)if(row.command.starts_with("learn leaf1 "))++copied;
    if(copied)out<<"Copied diagrams · "<<copied<<" · no personal trial credited\n";
    out<<"Observed · brass and crystal sketch";
    if(m.stock.sources[0].event.History)out<<" · crystal 41, gather #"<<m.stock.sources[0].event.History;
    out<<"\n";
    if(m.first.learned())out<<"Hand light · shaft "<<m.first.wood<<" · "<<m.first.paid<<" J in two seconds\n";
    if(m.race.first)out<<"Survey · lip #"<<m.race.first<<" · "<<m.race.site.span.dropMm
        <<" mm · "<<(m.race.proof?"wheel tested":m.race.second?"both banks sighted":"tail unseen")<<"\n";
    if(m.cuff.serial){
        out<<"Grip · shaft "<<m.cuff.shaft<<" · service #"<<m.cuff.serial<<" · "<<m.cuff.proofs<<" verified refits\n";
        if(m.cuff.pressure)out<<"Last wash · "<<m.cuff.pressure<<" kPa\n";
        if(m.cuff.sampled)out<<"Last pulse · "<<m.cuff.output<<" J of 4 J · "<<m.cuff.trace.phase<<" degrees\n";
    }
    if(m.fall.echo[0]||m.fall.echo[1]||m.fall.echo[2]){
        out<<"Water · "<<m.works.fallMm<<" mm drop\n";
        for(int i=0;i<3;i++)if(m.fall.echo[i]){
            out<<m.fall.bands[i]<<" · "<<m.fall.echo[i]<<" mJ";
            if(m.fall.missed&(1u<<i))out<<" · ruled out";
            out<<"\n";
        }
        if(m.fall.learned)out<<"Dew Stitch · "<<m.fall.bands[m.fall.strongest()]<<" · "
            <<m.fall.doses*100<<" mL sent to roots\n";
    }
    if(!m.atlas.album.empty()){
        const auto& leaf=m.atlas.album.back();
        out<<"Latest sunprint · "<<leaf.received()<<" mJ on paper · "<<leaf.legible()<<" clear squares\n";
    }
    if(m.watch.history)out<<m.watch.page(m)<<"\n";
    else if(m.awake&&m.bound)out<<"Try Nightwatch · test bright and test low at this lantern. Read wick.\n";
    return out.str();
}
}
