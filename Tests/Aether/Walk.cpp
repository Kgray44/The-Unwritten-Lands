#include "Aether/FieldNotes.h"
#include "Course.h"
#include "Aether/MillLedge.h"
#include "Aether/Ribbons.h"
#include "Aether/FirstSteps.h"
#include "SurveyBoots.h"
#include "Lookout.h"
#include "ScoreVisit.h"
#include "LanternWalk.h"
#include "Aether/MillLeaf.h"
#include "Aether/BerthSurvey.h"
#include "Glide.h"
#include "WaterBench.h"
#include "Aether/WorkshopTap.h"
#include "Aether/Reach.h"
#include "Aether/Orbit.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace Aether;

int main(int argc,char** argv){
    const bool shore=argc==3&&std::string(argv[2])=="--shore";
    if(argc!=2&&!shore)return 2;
    Reach field;
    Afterrain::Mark feet{};
    std::optional<Course> course;
    std::optional<Confluence::RunOfRiver> ledger;
    Session& s=field.model;
    std::unique_ptr<MR::Workbench> board;
    MR::Grant g{57,203,Ingenuity::Forge::Spatial::Access::Edit};
    Orbit consent(1);
    std::optional<Exposure> weather=Exposure{0,0};
    std::optional<Probes> hold;
    bool trigger=false;
    int window=8;
    std::optional<Orbit::Ticket> ticket;
    const Seat maker{9,101},sera{10,102};
    auto act=[&](std::string c)->Result{
        if(!shore)return s.submit(s.log.size()+1,c,{},practiceActor(c));
        if(!s.host){
            if(c=="millbank"||c=="cascade"){
                if(!course)course.emplace();
                Confluence::RunOfRiver flow(course->q);
                auto placement=course->millBank(c=="cascade"?course->cascade(flow):course->first(flow));
                if(!placement||!field.open(1166,32,c=="cascade"?36:35,34,*placement))return {false,"No dry work surface near the inlet."};
                return {true,"Coast v7 · generated dry approach. Test lamp and bank stock. Inspect the brass. On cascade, try falls."};
            }
            if(c=="river")return {field.open(1166,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}),
                "Coast v7 seed 1166, test bank and wheel. Try stream survey."};
            if(c!="awakening")return {false,"Natural. Choose awakening or resume."};
            return {field.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}),"Surveyed test bank."};
        }
        if(Cuff::action(c)&&s.awake&&(field.terrain<35||!course))
            return {false,"Use a surveyed millbank or cascade journal."};
        if(field.terrain>=35&&course&&s.awake){
            LanternWalk walk{*course,field,feet};
            if(Cuff::action(c)&&(feet!=Afterrain::Mark{}||!SurveyBoots::valid(feet,*course,field)||!course->tray(field)))
                return {false,"Return to the dry wheel stand at the brass."};
            if(c=="dock pair"&&(!SurveyBoots::valid(feet,*course,field)||!course->tray(field)))
                return {false,"Need a level dry regulator tray."};
            if(c=="scout left"||c=="scout right"){
                const auto local=course->survey(field);
                if(!local||!MillLedge::authorized(field,Custody::Maker,*local)||
                   !SurveyBoots::valid(feet,*course,field))
                    return {false,"Stow, sight the cascade lip and stand on dry ground."};
                const auto bed=MillLedge::find(*local,c=="scout left",[&](int x,int y){return walk.ground(x,y);});
                return {true,bed.record(s,feet)};
            }
            if(c=="falls"||c=="sight lip"||c=="sight tail"||c=="prove wheel"){
                auto local=course->survey(field);
                if(!local)return {false,"No measured cascade on this route."};
                const bool dry=SurveyBoots::valid(feet,*course,field);
                if(c=="falls"){
                    std::ostringstream page;
                    page<<"Cascade · practice workshop · east,north cm from brass\nYou "<<feet.x<<","<<feet.y
                        <<" · lip "<<local->lip.x<<","<<local->lip.y<<" · sight lip / sight tail · scout left / scout right\n"
                        <<s.race.page()<<"\nCell "<<s.site.dc.cell.StoredJ<<" J · lamp "<<s.site.dc.light
                        <<" J · heat "<<s.site.dc.heat<<" J · bell "<<s.site.vibrationJ<<" J";
                    return {true,page.str()};
                }
                if(c!="prove wheel")return field.gauge(9,s.log.size()+1,*local,c=="sight tail",feet,{},dry);
                if(!dry||feet!=Afterrain::Mark{}||!course->tray(field))return {false,"Return to the dry workshop at the brass."};
                if(!ledger)ledger.emplace(course->q);
                auto next=field;
                if(!next.command("advance 1"))return {false,"Could not settle one second."};
                auto result=Turbine::prove(next,9,next.model.log.size()+1,*local,{},true,[&](auto take){
                    return ledger->turn(next.model.elapsed*1000,local->span,take);
                });
                if(result.ok)field=std::move(next);
                return result;
            }
#ifdef __linux__
            if(c.starts_with("paired step ")){
                if(!s.arch.active||feet!=s.arch.from||!lookout(s,c.substr(12)))
                    return {false,"Passage cancelled. No vote retained."};
                c="step through";
            }
#endif
            if(Wayfold::action(c)){
                auto result=field.passage(9,s.log.size()+1,{},feet,80000,c,
                    [&](int x,int y){return walk.ground(x,y);},[](auto,auto){return true;},
                    [&](auto destination){feet=destination;return true;});
                if(result.ok)result.reason+=walk.chart();
                return result;
            }
            if(c=="fold arch")return s.submit(s.log.size()+1,c);
            if(Swallow::send(c)||Swallow::drawing(c)||Poolglass::action(c)||c=="map"||c=="mark path"||c=="north"||c=="south"||c=="west"||c=="east")
                return walk.move(c);
            if((feet.x||feet.y)&&c!="equip"&&c!="stow"&&c!="cancel"&&!c.starts_with("advance "))
                return {false,"Walk back to the brass at L before working at the station."};
            if(c=="open path"&&!walk.intact())return {false,"Survey changed. Erase the marks at the lamp."};
        }
        if(field.terrain==35&&(Cuff::action(c)||FallStudy::action(c)||Kingfisher::action(c)||
            (c=="perform"&&s.score.selected&&s.score.live().hydraulic()))&&s.works.divertedMl){
            if(!course)return {false,"No inlet survey."};
            Confluence::RunOfRiver check(course->q);
            const auto local=course->first(check);
            if(local.inlet!=s.works.inlet||local.tail!=s.works.tail||local.dropMm!=s.works.fallMm)
                return {false,"This earlier trial stored remote water. Study a fresh local inlet."};
        }
        // Workshop actions settle a second inside their own transaction.
        // They may not move an in-flight load past the safety checks below.
        if(s.works.spar.remaining&&(c=="run stream"||c=="fill header"||c=="fill high"||
            c=="hold post"||c=="drive mill"))return {false,"Wait for touchdown or catch spar."};
        if(c.starts_with("survey berth ")){
            if(!s.awake||s.origin!=1166||s.equipped||!s.sketch)return {false,"Start river, inspect, sketch and stow."};
            int east,north;
            std::istringstream in(c.substr(13));
            if(!(in>>east>>north)||east< -508||east>508||north< -508||north>508||
               c!="survey berth "+std::to_string(east)+" "+std::to_string(north))
                return {false,"Use two whole metres within +/-508."};
            if(!course)course.emplace();
            const Coast::Field coast{1166,512.,84.};
            const auto fit=surveyBerth([&](int u,int v){
                const double x=east+.01*u,y=north+.01*v;
                const auto face=Coast::RillFace(x*.25,y*.25);
                const auto z=[&](int a,int b){return Coast::TerrainHeight(coast,7,4.*a,4.*b);};
                const auto h=face.At(z(face.X,face.Y),z(face.X+face.Step,face.Y),z(face.X,face.Y+face.Step));
                const auto p=course->r.Vertex(coast,x,y,h);
                return Footing{std::isfinite(p.Depth),p.Bed<=0||p.Depth>0,p.Bed*100};
            },[](double,double,double){return false;});
            if(fit==BerthFit::Grade)return {false,"Over 23 cm of fall."};
            if(fit==BerthFit::Water)return {false,"Water under the hull."};
            if(fit!=BerthFit::Clear)return {false,"Survey incomplete."};
            return {true,"Dry 4.8 m sample. Actor clearance unknown. No hull delivery or pad reservation."};
        }
        if(c=="drop test"||c=="short drop"){
            const bool taken=s.arrest(100,6,c=="short drop"?.04:.4,[](auto hit){
                std::cout<<"Boot bench 100 kg. Impulse "<<hit.impulse<<" N s, removed "<<hit.heat<<" J.\n";
                return true;
            });
            return {taken,taken?"Pad spent.":"No pad or insufficient clearance."};
        }
        if(c=="glide"||c=="glide rain"){
            if(!s.wingMounted)return {false,"Charge wing first."};
            auto r=Glide::pass(s,60,c=="glide"?0.:1.);
            std::ostringstream out;
            out<<"Two-second Kestrel pass, "<<r.kg<<" kg, "<<r.work<<" J output, "<<r.impulse<<" Ns wake, height "<<r.height<<" m";
            return {true,out.str()};
        }
        if(c=="fit cradle"||c=="hold post"||c=="drive mill"||c=="isolate mill"||c=="link mill"){
            using namespace Ingenuity::Forge::Spatial;
            using Ingenuity::Forge::Wire;
            if(!s.awake||!s.works.installed||s.origin!=1166||s.equipped)
                return {false,"Fit the wheel and stow first."};
            if(c=="link mill"){
                if(board){
                    if(board->C.Built.Wires)return {false,"Already wired."};
                    auto trial=std::make_unique<MR::Workbench>();
                    trial->C=board->C;trial->Refresh(g);
                    const auto gen=trial->C.Built.Parts[7].Id,pack=trial->C.Power.CellId;
                    for(auto wire:{Wire{0,gen,pack,1,0},Wire{0,pack,gen,1,0}}){
                        auto offer=trial->Preview(g,trial->View.Seen,wire);
                        if(offer.State.Status!=Ingenuity::Forge::Spatial::Result::Preview||
                           trial->Submit(g,offer.Key).Status!=Ingenuity::Forge::Spatial::Result::Committed)
                            return {false,"Lead clearance refused."};
                    }
                    board=std::move(trial);
                }else{
                    auto trial=std::make_unique<MR::Workbench>();
                    if(!fitMill(*trial,g))return {false,"Workshop placement failed."};
                    board=std::move(trial);
                }
                return {true,"Test installation wired. Flywheel, 40:20 gears, generator and battery."};
            }
            if(!board)return {false,"Use link mill first."};
            if(c=="fit cradle"){
                if(!fitCradle(*board,g))return {false,"Isolate the mill and check the lamp branch."};
                return {true,"Open switch and lamp wired to pack. Use hold post."};
            }
            if(c=="hold post"){
                auto next=s;
                if(!next.submit(next.log.size()+1,"advance 1").ok)return {false,"Cannot advance."};
                auto& p=board->C.Power;
                const auto i=board->C.Built.Index(p.CellId);
                if(i<0)return {false,"Battery missing."};
                const Ingenuity::Forge::Vec eye{-150,65,198};
                const auto axis=board->C.Built.Parts[i].Post(0)-eye;
                WorkshopTap tap;
                const auto before=p.ExportedJ;
                for(int k=0;k<=4;++k){
                    auto hit=WalkInstall::Aim(*board,g,eye,eye,axis*(1./axis.Norm()),{});
                    auto message=tap.hold(*board,g,hit,next,k*.25);
                    if(message&&!tap.contact.Item&&p.ExportedJ==before)return {false,message};
                }
                if(p.ExportedJ==before)return {false,"Check the selected post."};
                s=std::move(next);
                return {true,"8 J to staff. Pack "+std::to_string(p.StoredJ)+" J."};
            }
            if(c=="isolate mill"){
                while(board->C.Built.Wires){
                    auto id=board->C.Built.Cables[0].Id;
                    if(board->Act(g,board->View.Seen,Operation::Remove,id).Status!=Ingenuity::Forge::Spatial::Result::Committed)
                        return {false,"Check generator leads."};
                }
                return {true,"Generator unplugged. Ready to save."};
            }
            auto next=s;
            if(!next.submit(next.log.size()+1,"advance 1").ok||
               !WaterWorkshop::turn(*board,g,board->View.Seen,s.works.waterRevision,next))
                return {false,"Check 5000 mL header, receiving room, brake and workshop wiring."};
            s=std::move(next);
            return {true,"Installed pack "+std::to_string(board->C.Power.StoredJ)+" J"};
        }
        if(c=="stream survey"||c=="run stream"||c=="fill header"||c=="fill high"){
            if(!s.awake||s.origin!=1166)return {false,"Start a river journal first."};
            if(!course)course.emplace();
            if(!ledger)ledger.emplace(course->q);
            const bool store=c.starts_with("fill ");
            if(c=="fill high"&&field.terrain>=35)return {false,"Only the local inlet is connected. Use fill header."};
            auto flow=field.terrain==36?course->cascade(*ledger):
                c=="fill high"?course->steepest(*ledger):course->first(*ledger);
            if(!flow.valid())return {false,"Insufficient fall or spring flow."};
            if(c=="stream survey")return {true,std::to_string(ledger->base())+" mL/s spring, "+
                std::to_string(s.works.divertedMl?s.works.fallMm:flow.dropMm)+" mm fall, "+std::to_string(s.routedMl)+" mL returned so far."};
            auto next=field;
            if(!next.command("advance 1"))return {false,"Could not settle one second."};
            auto result=Turbine::run(next,{},[&](auto take){
                using Route=Confluence::RunOfRiver::Route;
                return ledger->turn(next.model.elapsed*1000,flow,take,store?Route::Store:Route::Return);
            },store);
            if(result.ok)field=std::move(next);
            return result;
        }
        if(c=="lamp bearing"){
            const auto a=field.bearing(s.host,s.binding,9,double(field.shore.lamp.x)-field.shore.crystal.x,
                double(field.shore.lamp.y)-field.shore.crystal.y,true);
            return {bool(a),a?"Lamp from workshop, "+std::to_string(*a)+" degrees from +X. Staff 2 J, lamp 1 J.":"Check signal, link and staff."};
        }
        if(c=="invite"){
            auto offer=consent.invite(s,maker,maker,sera,{});
            if(offer)ticket=offer;
            return {bool(offer),offer?"Awaiting Sera.":"No free mote."};
        }
        if(c=="accept"||c=="decline"||c=="revoke"||c=="disconnect"){
            bool ok=c=="disconnect"?consent.disconnect(s,sera):ticket&&consent.reply(s,sera,*ticket,
                c=="accept"?Orbit::Reply::Accept:c=="decline"?Orbit::Reply::Decline:Orbit::Reply::Revoke);
            return {ok,!ok?"No current invitation.":consent.recipient(s)?"Circling Sera.":"Free above water."};
        }
        if(c=="pack"){
            for(const auto& row:s.cherryCard(true).Rows)
                std::cout<<"#"<<row.Member.Ref.Item<<" tree "<<row.Tree<<(row.Member.Protected?" protected":" available")<<"\n";
            return {true,"Field inventory"};
        }
        for(std::string verb:{"keep ","choose ","release "})if(c.starts_with(verb)){
            const auto card=s.cherryCard(true);
            for(const auto& row:card.Rows)if(c==verb+std::to_string(row.Member.Ref.Item)){
                c+=" "+std::to_string(row.Member.Ref.History)+" "+std::to_string(card.Revision);break;
            }
        }
        if(c=="calm"||c=="showers"||c=="crosswind"||c=="unknown sky"){
            weather=c=="unknown sky"?std::nullopt:Exposure::measured(c=="crosswind"?9.:0.,c=="showers"?1.:0.);
            if(s.shelter(weather))return {true,"Garden ward diverted 1 g."};
            return {true,"Test weather selected."};
        }
        if(c.starts_with("exposure "))return {false,"Use a fixture weather sample."};
        if(field.terrain>=35&&(c=="cross span"||c.starts_with("mount ")||
               (s.works.spar.remaining&&c.starts_with("advance ")))){
            const bool clear=course&&courierFooting(field.shore,[&](auto p){return course->ground(p);})&&
                weather&&Incline::weather(0,weather->crossCmS*.01,weather->rainPermille*.001);
            if(!clear){
                if(s.works.spar.remaining&&field.command("catch spar"))return {false,"Caught at source. Check ground and weather."};
                return {false,"Dry support and shelter required."};
            }
        }
        if(c=="cross span"&&(!weather||!Incline::weather(0,weather->crossCmS*.01,weather->rainPermille*.001)))return {false,"Need a sheltered route and a weather reading."};
        if(weather&&c.starts_with("cinder "))c=weather->stamp(c.substr(7));
        if(c.starts_with("wire ")||c.starts_with("dormant "))return {false,"Use lay pair or unplug line."};
        if(c=="lay pair")c="wire "+std::to_string(field.separation());
        return s.submit(s.log.size()+1,c);
    };
    std::string path=argv[1], c;
    RibbonHand hand;
    int depth=1;
    Winding::Trace trace;bool cuffFrozen=false,frozen=false;int stride=1;
    bool writable=!std::filesystem::exists(path);
    std::cout<<(shore?"First Light | shore fixture, simulated seats":"First Light | isolated practice")<<" | help, awakening, natural or resume\n";
    while(std::cout<<"> "&&std::getline(std::cin,c)){
        if(c=="quit")return 0;
        if(shore&&s.awake&&(c=="lesson"||c=="next"||FirstSteps::edit(c))){
            hand.reset();
            if(c=="lesson"){
                std::cout<<FirstSteps::page(s)<<"Choose follow scarred, follow hand smooth or follow off. Use next for one step.\n";
            }else if(c=="next"){
                const auto step=FirstSteps::next(s);
                if(!s.first.branch)std::cout<<"Choose a route with lesson first.\n";
                else{
                    if(!step.action.empty()){
                        auto result=act(step.action);
                        std::cout<<step.action<<" · "<<(result.ok?"":"Refused: ")<<result.reason<<"\n";
                    }
                    std::cout<<FirstSteps::page(s);
                }
            }else{
                auto result=s.submit(s.log.size()+1,c);
                std::cout<<(result.ok?"":"Refused: ")<<result.reason<<"\n";
            }
            std::cout<<s.status()<<"\n";continue;
        }
        if(c=="help"&&shore&&s.awake)std::cout<<"Sketch, find wind, ribbon 1 whisper, ribbons, draw 1 or next ribbon, confirm to equip, confirm again. Use cancel or ribbon 1 clear.\n";
        if(c!="confirm"&&c!="ribbons"&&!c.starts_with("find "))hand.reset();
        if(shore&&s.awake&&s.sketch){
            if(c=="ribbons"||c.starts_with("find ")){
                std::cout<<Ribbons::page(s,c=="ribbons"?"":c.substr(5))<<"\n";continue;
            }
            if(c=="next ribbon"||c.starts_with("draw ")){
                int slot=c=="next ribbon"?Ribbons::next(s):c.size()==6?c[5]-'0':0;
                auto result=hand.pick(s,slot);
                std::cout<<(result.ok?"":"Refused: ")<<result.reason<<"\n";continue;
            }
            if(c=="confirm"){
                auto op=hand.intent(s);
                if(op.empty()){hand.reset();std::cout<<"Draw a ribbon again.\n";continue;}
                auto result=act(op);
                if(!result.ok||op!="equip")hand.reset();
                std::cout<<(result.ok?"":"Refused: ")<<result.reason<<"\n";
                if(!hand.op.empty())std::cout<<hand.label<<" · confirm again\n";
                std::cout<<s.status()<<"\n";continue;
            }
            if(Ribbons::edit(c)){
                auto result=s.submit(s.log.size()+1,c);
                std::cout<<(result.ok?"":"Refused: ")<<result.reason<<"\n";continue;
            }
        }
#ifdef __linux__
        if(shore&&c.starts_with("visit score ")){
            if(visitScore(c.substr(12),field))std::cout<<"Copied. Use select score "<<s.score.library.size()<<" after review.\n";
            else std::cout<<"No copy. Check the invitation, assistance, sketch and library room.\n";
            continue;
        }
#endif
        if(shore&&s.sketch&&c.starts_with("rehearse ")){
            std::cout<<s.rehearsal(c)<<"\n";continue;
        }
        if(shore&&s.sketch&&(c=="scores"||c=="simple"||c=="advanced"||c=="engineering"||c=="share score")){
            if(c=="share score"){
                std::cout<<(s.score.selected?s.score.live().code():"Select a sealed score first.")<<"\n";
            }else{
                if(c!="scores")depth=c=="simple"?0:c=="advanced"?1:2;
                std::cout<<s.score.page(s,depth,s.stock.core.joules)<<s.waterPage()<<s.atlasPage()<<s.arch.page();
            }
            continue;
        }
        if(c=="share pool"&&shore&&s.awake&&s.pool.owner){
            const auto code=s.pool.copy();
            std::cout<<(code.empty()?"Pick at least three stars.":code)<<"\n";
            continue;
        }else if(c=="share"&&s.awake&&s.sketch){
            std::cout<<s.book.share(s.air.draft)<<"\n";
        }else if(shore&&c=="help"){
            std::cout<<"Fresh start: millbank, lesson, follow hand scarred, next for each step. After cast, advance 2, stow, study 120.\n";
            std::cout<<"Wayfold: after Dew Stitch mark three dry places. Stand on either end, check arch, weave arch, advance until ready, step through. Return with step through or fold arch. Survey walker 80 kg plus pack. Use paired step PATH with Tests/Aether/Lookout.py PATH for a second vote.\n";
            std::cout<<"Sunprint: equip, north, sound pool, south. Bind a short wick and let it fade. Try meter Amber, scores, seal score, expose, end score or finish to file.\n";
            std::cout<<"Rainwright: after Dew Stitch, try cue 0 spire 8, cue 8 chime 1, cue 9 dew 1. Fan takes 200 mL/s. Check scores before performing.\n";
            std::cout<<"Lamp scores: arrange Dawn combines current Light and Autumn. Or score Dawn, cue 0 lamp 5 4, cue 0 ring 12 4 1, engineering, seal score. Equip and perform at a dark bound lamp. End score to recover.\n"
                        "Simple, advanced or engineering (lowercase). Try rehearse 2, undo cue, discard score, revise score 1, replace cue 2 0 ring 12 4 -1, select score 1, share score, learn score1 ...\n";
            std::cout<<"Swallow: finish three petals beside a pool. Try stars1 s2468, wing 125, light pool, send swallow or send twins. Fold pool recalls in flight.\nPoolglass: equip, walk to the water, sound pool, star 1 to star 9, ripple, advance 1, light pool, map, fold pool, clear pool. Use share pool or enter a shape like stars1 r2468 on a surveyed bank.\nKingfisher after Dew Stitch: book, spire spray or fan spray, advance 10, ring cup, stop spray, return spray.\nAfter Dew Stitch: map, north/east/south/west, mark path every 2 m, walk home, bind Light, open path, map, pour path or close path, erase path. Walking costs one second per metre. Resume at the brass.\n";
            std::cout<<"Try millbank or cascade, inspect, sketch, recover, gather 101, assemble, fit wheel, fill header, book. Pulse slow, even and quick with one second between. Sketch the strongest and try dew stitch.\n";
            std::cout<<"Use millbank for a generated work site. After powering the courier, detach core, sling core, cross span, advance 3, dock core, run stream, advance 1, charge dock. Sling and cross again, dock and seat core. Book has the return notes.\n";
            std::cout<<"For a new generated supply use river instead of awakening. Then inspect, sketch, survey berth -252 -228. Or assemble, fit wheel, stream survey, run stream. Each accepted turn takes one second.\n";
            std::cout<<"Crane: bank soil twice. At top slide hook or return hook, advance 1 per stroke. Workshop: fridge, warm plate, serve meal. Ring with bell, advance 4, sustain bell, damp bell. After binding use lamp bearing with staff equipped. After assembly try prime soles, short drop, drop test, shed rain, advance 15. Clear trail releases early.\n";
            std::cout<<"After assembly try charge wing, glide or glide rain, release wing. This is a 20 m flight bench.\n";
            std::cout<<"At the powered mill gather a spare branch. Use mount crane 102 with 1000 g banked soil or mount courier 102. Sling parcel, cross span, advance 3, receive parcel, cross span, advance 3, unlash. Use lowercase.\n";
            std::cout<<"Mill freight: fit wheel, equip, feed, advance 14, bank soil, fit track, stow, open breaker, rig cabin, load cart, trim cart, close breaker, raise cabin, advance 4. Lower cabin and advance 4 to unload.\n";
            std::cout<<"Storage: fit wheel > fill header (or fill high seven times) > link mill > drive mill > water garden > isolate mill > save. After resume use link mill before driving. For 10 J in the pack, isolate mill > fit cradle > hold post.\n";
            std::cout<<"Use share to print an edition. A second explorer can learn leaf1 ... then recall 1.\n";
            std::cout<<"Test weather: calm, showers, crosswind, unknown sky. Try cinder basin, cinder snow, cinder hearth, cinder dome.\n";
            std::cout<<"Shore works: fit wheel > equip > feed > advance 14 > bank soil > pump > gate > works. Stow or isolate stops charging.\n";
            for(auto cmd:Works::actions)std::cout<<cmd<<" | ";
            std::cout<<"\n";
            std::cout<<"Private index: leaves. Nightwatch: bind Light, test bright, advance 4, test low, advance 4, wick. Test a prediction, watch 120 or watch 240. Stop watch restores ordinary burn.\n";
            std::cout<<"Rainproof at millbank or cascade: fill header, advance 1, strip grip, wash grip, advance 1, probe grip, cuff.\n";
            std::cout<<"At brass: fit wheel, lay pair, dock pair, crank, regulator, trim coil / raise coil, turn coil / align coil, open lamp / close lamp, advance 1, release pair.\n";
            std::cout<<"DC probes: trace, trace hold, trace live, trace trigger, trace recent, trace zoom (8 or 32 active seconds).\n";
            std::cout<<"awakening > inspect > sketch > recover > gather 101 > pack > keep 101 > release 101 > choose 101 > assemble\n"
                "equip > light > aim > cast > invite > accept > revoke > steer > bind > stow > advance 20 > save > quit > resume\n"
                "advance 40 > unbind > lay pair > crank > advance 1 > unplug line > couple > crank > uncouple\n"
                "equip > gust > sample. Try the other winds, inscribe Dusk 4 30, edit East 8 4 -1, pin, favorite or natural.\n";
        }else if(shore&&s.awake&&(c=="trace"||c=="trace hold"||c=="trace live"||
                 c=="trace trigger"||c=="trace recent"||c=="trace zoom")){
            if(c=="trace hold")hold=s.site.dc.probes;
            if(c=="trace live")hold.reset();
            if(c=="trace trigger")trigger=true;
            if(c=="trace recent")trigger=false;
            if(c=="trace zoom")window=window==8?32:8;
            auto view=(hold?*hold:s.site.dc.probes).read(window,trigger);
            std::cout<<(hold?"Frozen":"Live")<<" DC / "<<window<<" active seconds / "
                <<(trigger?"charge to load":"recent")<<"\n";
            if(!view.count)std::cout<<"No matching samples. Turn the crank, then advance time.\n";
            for(int i=0;i<view.count;++i){
                const auto p=view.rows[i];
                std::cout<<(i==view.trigger?"* ":"  ")<<(p.charging?"shaft to cell":p.shared?"cell to lamp + core":"cell to lamp")
                    <<" / "<<p.seconds<<" s / "<<p.inW<<" W -> "<<p.outW<<" W / "<<p.inW-p.outW<<" W loss\n";
            }
        }else if(c=="help"){
            std::cout<<"awakening > prepared OR bank > inspect > sketch > recover > gather 101 or gather 102 > assemble\n"
                "equip > light > aim > cast > steer > bind > advance 20 > save > quit > resume\n"
                "invite, accept, decline, revoke (simulated), cancel, stow, unbind, recharge, disassemble, natural\n";
            std::cout<<"fairwind 90 > stow > advance 10 > sample > advance 10 (bearing 0..359, 200 J)\n";
            std::cout<<"whispers, arcane, mythic, custom > peak 10, watts 5, unplug, connect, jam, repair, mill, overlap\n"
                "sketch > teach > edit Return 12 4 -1 > book > equip > autumn > advance 2 > sample\n"
                "whisper, gust, updraft, tailwind, still, vortex, cushion, tempest. Updraft lasts 20 s.\n";
            std::cout<<"Bench circuit: coil, bench lamp, move cell, reroute, disconnect, contact, sensor off/on, detune, overdrive, reset breaker, tune. Plant: shade, restore habitat, grow.\n";
            std::cout<<"Bench coupons: assay cherry natural light fresh 0 5. Replace assay with drive for a paid 1 s test.\n"
                "cherry/ash/willow/oak/maple/birch/yew, natural/lightning/mineral/gem/fossil/glass/shed/grown/composite, "
                "light/air/water/hold/coil, fresh/ancient/struck, grain 0..90 degrees, request 1..60 W.\n";
            std::cout<<"Lift shop: replace survey log with loft log. Twice: clamp blank, turn form, turn form. Then wind port, wind starboard, lace sail, prove coils. Try reverse starboard instead, diagnose with book and swap leads. Pack hull before retire kit.\n";
            std::cout<<"Slipway (measured detached log fixture): after staff assembly, stow > survey log > sling log > land log > saw billet > carve light or carve stout > shape rudder > ridge hull. Then board deck 80. Return log while slung, or after landing leave deck, haul home, reset catches if tripped, pack hull. Book shows the cut list. Use lowercase.\n";
            std::cout<<"Use rig ridge instead of rig deck for Coast 1166. With sail use nose down/up, bank left/right, trim level. Altitude: climb, level, descend, approach then advance 10. With sail use free yaw, turn port or turn starboard, lock yaw. Free sail: rig deck, equip, fairwind 0, stow, board deck 80, launch ship, spread sail, turn port, advance 10, straight, turn starboard, snub rope within 2 m or reef sail, land ship. Practice ambient wind: breeze 400 0 in cm/s while sailing.\n";
            std::cout<<"Airship fixture: stow, rig deck, board deck 100, walk fore, launch ship, fly fore, advance 2, fly right, advance 2, land ship, leave deck. walk left/right/aft, fly aft/left, deck light, sun blind, open blind, charge rig then advance 10, isolate rig, lost footing.\n";
            std::cout<<"Cradle: load, unload, trim, hoist, set sail, port helm, fairwind 0, advance 10, starboard helm, advance 10, dock. Linked parcel: invite link > sera board > clear > link. occupy, vacate, stream out, stream in, sera disconnect, cancel link.\n";
            std::cout<<"Scribe mill: equip, folio, ink1 short or ink1 long. Repeat guide ink, advance 1 after each grind or charge. Or reserve ink, release ink, grind slow or grind fast, blend ink, charge ink, print ink, open folio, close folio.\n";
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
            if(shore&&(s.watch.history||s.bound))std::cout<<s.watch.page(s)<<"\n";
            if(shore&&s.cuff.active){
                if(!frozen||!cuffFrozen){
                    if(!s.cuff.sampled){std::cout<<"Probe grip first.\n";continue;}
                    trace=s.cuff.trace;frozen=c=="freeze scope";cuffFrozen=frozen;
                }
                if(c=="zoom")stride=stride==1?4:1;
                const int count=stride==1?8:32;
                const int first=count==32?0:std::max(0,trace.falling-4);
                std::cout<<(frozen?"Frozen":"Accepted")<<" grip pulse · "<<trace.phase<<" deg · 31.25 ms/sample\n";
                for(int i=first;i<std::min(32,first+count);++i)
                    std::cout<<(i==trace.falling?"* ":"  ")<<i<<"  "<<trace.input[i]<<" -> "<<trace.output[i]<<" W\n";
                continue;
            }
            if(cuffFrozen)frozen=cuffFrozen=false;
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
        }else if(!shore&&s.awake&&s.sketch&&c=="folio"){
            std::cout<<s.site.press.page(s.site)<<"\n";
        }else if(shore&&s.sketch&&c=="leaves"){
            std::cout<<fieldNotes(s);
        }else if(shore&&c=="wick"&&(s.watch.history||(s.awake&&s.sketch))){
            std::cout<<s.watch.page(s)<<"\n";
        }else if(shore&&s.awake&&c=="cuff"){
            std::cout<<s.cuff.page(s)<<"\n";
        }else if(shore&&s.awake&&c=="regulator"){
            std::cout<<s.regulator()<<"\n";
        }else if(shore&&s.awake&&c=="works"){
            std::cout<<s.works.report(s.site)<<"\n";
        }else if(c=="survey"&&s.awake){
            std::cout<<s.site.readout()<<"\n";
        }else if(c=="book"&&s.awake&&s.sketch){
            if(shore&&s.first.branch)std::cout<<FirstSteps::page(s);
            if(shore&&s.twin.joined)std::cout<<s.regulator()<<"\n";
            if(shore&&(s.watch.history||s.bound))std::cout<<s.watch.page(s)<<"\n";
            if(shore&&s.cuff.active)std::cout<<s.cuff.page(s)<<"\n";
            if(shore&&field.terrain>=35)std::cout<<field.skyPage();
            if(!shore&&(s.site.press.active()||s.site.press.pages))std::cout<<s.site.press.page(s.site)<<"\n";
            if(!shore)std::cout<<s.yard.report(s.stock)<<"\n";
            else if(s.fall.learned)std::cout<<s.spray.leaf(s.works,s.site,s.peak)<<s.path.leaf(s.guiding())<<"\n"<<s.fall.leaf(s.works,s.site)<<millLeaf(s)<<"\n";
            else std::cout<<s.fall.leaf(s.works,s.site)<<millLeaf(s)<<"\n";
            if(shore)std::cout<<s.score.page(s,depth,s.stock.core.joules)<<s.waterPage()<<s.atlasPage()<<s.arch.page();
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
            auto data=shore?field.bytes():s.save();
            if(s.deck.busy()||s.deck.charging){std::cout<<"Land, leave and isolate rig first.\n";continue;}
            if(data.empty()){std::cout<<"Stow, end the channel and wait for wind before saving.\n";continue;}
            if(shore&&s.waterBoard){
                RigImage image;
                if(!board||!image.capture(*board,g,{32,34,s.waterBoard,1})||(data=image.pair(data)).empty()){
                    std::cout<<"Use isolate mill before saving. Original kept.\n";continue;
                }
            }
            if(shore&&(s.arch.core||s.race.first))data=SurveyBoots::wrap(feet,data);
            auto tmp=path+".part";
            if(std::filesystem::exists(tmp)){std::cerr<<"Partial file exists. Choose a fresh path.\n";return 1;}
            std::ofstream out(tmp,std::ios::binary);
            out<<data;out.close();
            if(!out||std::rename(tmp.c_str(),path.c_str())){std::cerr<<"Save failed\n";return 1;}
            std::cout<<"Saved\n";
        }else if(c=="resume"){
            if(s.deck.busy()||s.deck.charging){std::cout<<"Land, leave and isolate rig first.\n";continue;}
            std::ifstream in(path,std::ios::binary);
            if(!in||std::filesystem::file_size(path)>900000)return 1;
            std::string data{std::istreambuf_iterator<char>(in),{}};
            RigImage image;
            const bool tracked=shore&&data.starts_with("FEET1 ");
            if(shore&&(!SurveyBoots::split(data,feet)||!image.split(data,32,34)))return 1;
            if(!(shore?(field.read(data,31,32,33,34)||field.read(data,1166,32,33,34)||field.read(data,1166,32,35,34)||field.read(data,1166,32,36,34)):s.restore(data)&&!s.host)){
                std::cerr<<"Invalid or missing journal. Original preserved.\n";return 1;
            }
            if(shore&&tracked!=bool(s.arch.core||s.race.first))return 1;
            if(shore&&field.terrain>=35){
                if(!course)course.emplace();

                if(field.model.works.spar.remaining){
                    weather.reset();
                    std::cout<<"Check the sky before resuming the crossing. Use calm, showers, crosswind or unknown sky.\n";
                }
                if(tracked&&!SurveyBoots::valid(feet,*course,field))return 1;
                if(!course->matches(field)){std::cerr<<"Mill site changed. Original preserved.\n";return 1;}
            }
            board.reset();
            if(shore&&s.waterBoard){
                if(s.waterBoard!=image.key.Installation)return 1;
                board=std::make_unique<MR::Workbench>();
                ++g.Binding;board->Refresh(g);
                if(!image.mount(*board,g)){
                    ++g.Binding;board->Refresh(g);
                    if(!image.mount(*board,g))return 1;
                }
                std::cout<<"Restored installation "<<s.waterBoard<<" pack "<<board->C.Power.StoredJ<<" J\n";
            }else if(image.pending())return 1;
            ledger.reset();hold.reset();ticket.reset();writable=true;frozen=cuffFrozen=false;
            if(shore&&s.first.branch)std::cout<<FirstSteps::page(s);
        }else{
            auto r=act(c);
            if(shore&&r.ok&&(c=="strip grip"||c=="refit grip"||c=="cancel cuff"))
                frozen=cuffFrozen=false;
            if(shore&&s.awake&&r.ok&&(c=="millbank"||c=="cascade"||c=="awakening"||c=="river"))
                std::cout<<"Read lesson for an optional first walk.\n";
            if(shore&&s.first.branch&&s.awake&&(c=="cancel"||c=="stow"||s.mote)){
                std::cout<<FirstSteps::page(s);
                if(FirstSteps::measured(s)&&!s.bound)std::cout<<"Stow and try study 120.\n";
            }
            std::cout<<(r.ok?"":"Refused: ")<<r.reason<<"\n";
        }
        std::cout<<s.status()<<"\n";
    }
}
