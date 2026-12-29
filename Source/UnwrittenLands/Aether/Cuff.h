#pragma once
#include "Custody.h"
#include "Winding.h"
#include <sstream>
#include <string_view>

namespace Aether {
// Isolated service jig. The two seam thresholds are fictional calibration.
// The catch cup sits inside the receiving basin at its free surface.
struct Cuff {
    Id shaft=0,history=0,origin=0,serial=0;
    int proofs=0,pulses=0;
    bool active=false,crossed=false,loose=false,washed=false,verified=false;
    double pressure=0,output=0;
    Winding::Trace trace{};
    bool sampled=false;
    static bool action(std::string_view c){
        return c=="strip grip"||c=="wash grip"||c=="probe grip"||c=="drain cuff"||
            c=="cross wrap"||c=="refit grip"||c=="cancel cuff";
    }
    template<class Model> bool matches(const Model& m)const{
        return shaft>=101&&shaft<=103&&shaft==m.shaft&&history&&origin&&
            history==m.bench.history[shaft-100].History&&origin==m.stock.sources[shaft-100].event.History;
    }
    template<class Model> std::string page(const Model& m)const{
        std::ostringstream o;
        const auto& w=m.works;
        o<<"Rainproof · ";
        if(!active){
            if(serial)o<<"last service #"<<serial<<" on shaft "<<shaft<<" · "<<proofs<<" verified · "
                <<(matches(m)?"same assembly":"historical")<<" · ";
            o<<"Stow, fit wheel, fill header, advance 1, strip grip.";
            return o.str();
        }
        o<<"shaft "<<shaft<<" · history "<<history<<" · leather 45 + insulation 46 at wheel stand 53\n"
            <<(crossed?"Cross wrap 55":"Single seam 12")<<" kPa · "<<w.headerMl<<" mL above · "
            <<w.basinMl<<" mL below · cup "<<w.cuffMl<<" mL · "<<m.stock.core.joules<<" J in 41\n";
        if(pressure)o<<"Last wash "<<pressure<<" kPa · ";
        if(sampled)o<<"4 J pulse · "<<output<<" J load · "<<4-output<<" J loss · "
            <<trace.phase<<" deg · falling sample "<<trace.falling<<" (-1 absent)\n";
        if(w.signal)o<<"Advance 1 before driving again. ";
        if(verified)o<<"Sound. Refit grip.";
        else if(w.cuffMl)o<<"Leak. Probe grip or drain cuff.";
        else if(loose)o<<"Joint shifted. Probe grip or cross wrap.";
        else if(washed)o<<"Dry. Probe grip (4 J).";
        else o<<"Wash grip (50 mL)"<<(crossed?".":" or cross wrap first.");
        o<<" Cancel cuff restores the original fit.";
        return o.str();
    }
    template<class Model> const char* change(Model& m,std::string_view c){
        auto& w=m.works;
        auto& s=m.stock;
        if(!m.awake||!m.alteration||!m.sketch||!w.installed||s.parent(52)!=53||
           s.parent(900)!=9||s.parent(41)!=900||s.parent(44)!=900||!w.balanced())
            return "Check the original staff, wheel and water stores.";
        if(c=="strip grip"){
            if(!m.safeRules()||m.spray.left||m.path.held()||m.twin.joined||m.leadCm||m.wingMounted||m.trail.armed||m.trail.seconds||
               !s.complete(m.shaft)||m.winding.fault()||m.shaft<101||m.shaft>103||
               !w.divertedMl||w.headerMl<50||w.basinMl>29950||w.signal||w.jam||!w.sensor)
                return "Stow a sound staff, disconnect loads, fill header and advance 1. Check brake and probe.";
            auto next=s;
            Cuff test;
            test.shaft=m.shaft;
            test.history=m.bench.history[m.shaft-100].History;
            test.origin=s.sources[m.shaft-100].event.History;
            if(!test.matches(m)||!next.move(45,900,53)||!next.move(46,900,53))return "Check grip provenance and room.";
            test.active=true;test.proofs=proofs;test.serial=m.log.size()+1;
            test.crossed=matches(m)&&installedCross;
            test.installedCross=test.crossed;
            s=next;*this=test;
            return nullptr;
        }
        if(!active||!matches(m)||s.parent(45)!=53||s.parent(46)!=53)return "Strip grip at the original stand first.";
        if(c=="refit grip"||c=="cancel cuff"){
            if(c=="refit grip"&&!verified)return "Wash then probe a dry, aligned joint or cancel cuff.";
            auto next=s;
            if(!next.move(45,53,900)||!next.move(46,53,900)||!next.complete(shaft))return "Restore the original staff.";
            if(c=="refit grip"){++proofs;installedCross=crossed;}
            drain(w);s=next;active=false;
            return nullptr;
        }
        if(c=="drain cuff"){
            if(!w.cuffMl)return "Cup already empty.";
            drain(w);sampled=false;
        }else if(c=="cross wrap"){
            if(w.cuffMl||crossed)return "Drain the cup first or inspect the existing cross wrap.";
            crossed=true;washed=verified=loose=sampled=false;
        }else if(c=="wash grip"){
            if(w.signal||w.jam||w.cuffMl||w.headerMl<50||w.basinMl>29950)
                return "Wait one second, drain cup or cancel cuff to refill.";
            // Mean head over a 50 mL transfer between two 1 m² stores.
            const double head=(w.fallMm-30)*.001+(w.headerMl-w.basinMl-50)*1.e-6;
            if(head<=0)return "Insufficient head.";
            pressure=head*w.gravity;
            w.cuffMl=pressure>(crossed?55.:12.)?2:0;
            w.basinMl+=50-w.cuffMl;w.headerMl-=50;++w.waterRevision;
            w.wasteJ+=.05*pressure;w.signal=1;w.turning=false;
            loose=loose||w.cuffMl;washed=true;verified=sampled=false;
        }else if(c=="probe grip"){
            if(w.signal||w.jam||!w.sensor||!washed||m.peak<8||s.core.joules<4)
                return "Wash first, advance 1 and check probe, 8 W peak and 4 J reserve.";
            Winding jig;
            jig.wet=w.cuffMl!=0;jig.loose=loose&&!jig.wet;
            trace=jig.sample(8);output=0;
            for(double watts:trace.output)output+=watts/32.;
            output=std::min(4.,output);
            // Matched dummy load and losses both terminate in the stand.
            s.core.joules-=4;w.wasteJ+=4;w.signal=1;w.turning=false;
            ++pulses;sampled=true;verified=output>3.99&&trace.phase==0;
        }else return "Unknown service action.";
        return nullptr;
    }
private:
    bool installedCross=false;
    template<class Stores> static void drain(Stores& w){
        if(w.cuffMl){w.basinMl+=w.cuffMl;w.cuffMl=0;++w.waterRevision;}
    }
};
}
