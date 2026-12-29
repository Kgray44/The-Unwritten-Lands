#include "Aether/FirstLight.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace Aether;

int main(int argc,char** argv){
    if(argc!=2)return 2;
    Session s;
    auto act=[&](std::string c){return s.submit(s.log.size()+1,c,{},practiceActor(c));};
    std::string path=argv[1], c;
    Winding::Trace trace;bool frozen=false;int stride=1;
    bool writable=!std::filesystem::exists(path);
    std::cout<<"First Light | isolated practice | help, awakening, natural or resume\n";
    while(std::cout<<"> "&&std::getline(std::cin,c)){
        if(c=="quit")return 0;
        if(c=="help"){
            std::cout<<"awakening > prepared OR bank > inspect > sketch > recover > gather 101 or gather 102 > assemble\n"
                "equip > light > aim > cast > steer > bind > advance 20 > save > quit > resume\n"
                "invite, accept, decline, revoke (simulated), cancel, stow, unbind, recharge, disassemble, natural\n";
            std::cout<<"whispers, arcane, mythic, custom > peak 10, watts 5, unplug, connect, jam, repair, mill, overlap\n"
                "sketch > teach > edit Return 12 4 -1 > book > equip > autumn > advance 2 > sample\n"
                "whisper, gust, updraft, tailwind, still, vortex, cushion, tempest. Updraft lasts 20 s.\n";
            std::cout<<"Bench circuit: coil, bench lamp, move cell, reroute, disconnect, contact, sensor off/on, detune, overdrive, reset breaker, tune. Plant: shade, restore habitat, grow.\n";
            std::cout<<"Bench coupons: assay cherry natural light fresh 0 5. Replace assay with drive for a paid 1 s test.\n"
                "cherry/ash/willow/oak/maple/birch/yew, natural/lightning/mineral/gem/fossil/glass/shed/grown/composite, "
                "light/air/water/hold/coil, fresh/ancient/struck, grain 0..90 degrees, request 1..60 W.\n";
            std::cout<<"Cradle: load, unload, trim, hoist, dock. Linked parcel: invite link > sera board > clear > link. occupy, vacate, stream out, stream in, sera disconnect, cancel link.\n";
            std::cout<<"Test pan: permit > timber, pond, rain, windward or snow > kindle. dry > condense. cool > freeze > cross (500 g sled) > advance 22 > survey.\n";
            std::cout<<"Fixture receivers (survey to inspect): permit, protect, kindle, dry, sphere, return, freeze, cross, exit, earth, grow, coil, ring, ward, intercept, tower, clear, block, link\n"
                "invite beam > join > lift > sling > lift > turn beam, shift beam, align beam > install (or lower, sera leave), load, unload, mix > expose > write\n"
                "pendant > dedicate First Light > gift > sera chain > sera petals. sera remove gem, sera refit gem, sera inspect, bearing > seat > wire > turn ring or align > coil twice > aurora. jam gears, phase.\n";
            std::cout<<"Stow before detach core, seat core, remove focus, fit focus, gift staff or sera return staff. Use provenance to trace custody.\n";
            std::cout<<"After sketch: duplicate, inscribe Dusk 4 30, note Near the mill, pin, recall 1, favorite, book, teach.\n"
                "rules or preview custom. In custom: peak 1..60, complexity 1..144, weather/assist/links/alter 0 or 1.\n";
            std::cout<<"After gather: shape > mount > wind > grip > assemble or just assemble. cancel abandons staging.\n"
                "wet, dry shaft, crack, replace, loosen, tighten. scope, freeze scope, live scope, zoom.\n";
        }else if(s.awake&&s.shaft&&(c=="scope"||c=="freeze scope"||c=="live scope"||c=="zoom")){
            if(c=="live scope")frozen=false;
            if(!frozen)trace=s.winding.sample(s.stock.core.joules?s.book.light.watts:0);
            if(c=="freeze scope")frozen=true;
            if(c=="zoom")stride=stride==1?4:1;
            std::cout<<"Bench preview W. phase "<<trace.phase<<" degrees. Falling trigger "<<trace.falling<<" / 32.\n";
            for(int i=0;i<8;i++){
                int at=(std::max(0,trace.falling)+i*stride)%32;
                std::cout<<at<<"  "<<trace.input[at]<<" -> "<<trace.output[at]<<" W\n";
            }
        }else if(c.starts_with("assay ")&&s.sketch&&s.awake){
            Coupon preview;
            std::cout<<(preview.read(c.substr(6))?preview.report():"Invalid coupon")<<"\n";
        }else if(c=="rules")std::cout<<s.describeRules()<<"\n";
        else if(c.starts_with("preview ")){
            Session next=s;
            auto r=next.submit(s.log.size()+1,c.substr(8));
            std::cout<<s.describeRules()<<"\nProposed "<<(r.ok?next.describeRules():r.reason)<<"\n";
        }else if(c=="provenance"&&s.awake){
            for(const auto& source:s.stock.sources)if(source.item)
                std::cout<<"#"<<source.item<<" origin "<<source.natural<<" gather event "<<source.event.History
                    <<" support #"<<s.stock.parent(source.item)<<"\n";
            std::cout<<"Staff #900 held by #"<<s.stock.parent(900)<<" | stock v"<<s.stock.graph.Revision
                <<" | crystal v"<<s.stock.core.revision<<"\n";
        }else if(c=="sera inspect"&&s.site.gifted&&s.stock.parent(414)==10){
            std::cout<<"Maker #"<<s.site.maker<<" | "<<s.site.dedication<<" | gem at #"<<s.stock.parent(415)<<" | "<<s.site.pendantJ<<" J\n";
        }else if(c=="survey"&&s.awake){
            std::cout<<s.site.readout()<<"\n";
        }else if(c=="book"&&s.awake&&s.sketch){
            std::cout<<s.book.page(s.air.draft,s.stock.core.joules)<<"\n";
            auto show=[](const Pattern& p){std::cout<<p.name<<" v"<<p.revision<<" "<<p.radius<<" m / "<<p.duration<<" s spin "<<p.spin<<"\n";};
            if(s.air.shared){std::cout<<"Shared "<<s.sharedLight.name<<" v"<<s.sharedLight.revision<<" / ";show(s.air.copy);}
        }else if(c=="sample"&&s.awake){
            Kestrel::AirFacts facts{1,1,double(s.elapsed),{2,0,0},1,0,0,0,1};
            for(auto point:{Kestrel::Vec{6,0,1},{6,0,3},{0,0,20},{40,0,20}}){
                auto a=s.air.sample(facts,point,true);
                if(!a.Valid)std::cout<<"Unavailable\n";
                else std::cout<<point.x<<","<<point.z<<" m -> "<<a.Wind.x<<" "<<a.Wind.y<<" "<<a.Wind.z<<" m/s\n";
            }
        }else if(c=="save"){
            if(!writable){std::cout<<"Resume existing journal first, or choose a fresh path.\n";continue;}
            auto tmp=path+".part";
            if(std::filesystem::exists(tmp)){std::cerr<<"Partial file exists. Choose a fresh path.\n";return 1;}
            std::ofstream out(tmp,std::ios::binary);
            out<<s.save();out.close();
            if(!out||std::rename(tmp.c_str(),path.c_str())){std::cerr<<"Save failed\n";return 1;}
            std::cout<<"Saved\n";
        }else if(c=="resume"){
            std::ifstream in(path,std::ios::binary);
            if(!in||std::filesystem::file_size(path)>900000||!s.restore({std::istreambuf_iterator<char>(in),{}})){
                std::cerr<<"Invalid or missing journal. Original preserved.\n";return 1;
            }
            writable=true;
        }else{
            auto r=act(c);
            std::cout<<(r.ok?"":"Refused: ")<<r.reason<<"\n";
        }
        std::cout<<s.status()<<"\n";
    }
}
