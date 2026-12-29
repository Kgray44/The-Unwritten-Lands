// Linux-only transport exercise. Each accepted Unix stream gets a new
#include <random>
#include <utility>
#include <cstring>
// generation. Only the host can drive the rig, clock or journal.
#include "Aether/DeckCrew.h"
#include "Aether/Reach.h"
#include "Aether/Unloading.h"
#include "Tandem.h"
#include "Aether/StudyPartner.h"
#include "Course.h"
#include "SurveyBoots.h"
#include "Aether/WingPartner.h"
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    const bool shore=argc==4&&std::string(argv[3])=="--shore";
    if(argc!=3&&!shore)return 2;
    const std::string path=argv[2];
    Reach reach;
    SurveyBoots::Point feet;
    auto& s=reach.model;
    // Ephemeral handles are never reconstructed from the journal. A
    // restored log may issue the same action serial in a different run.
    std::random_device entropy;
    const Id generation=(Id(entropy())<<32)|entropy()|1;
    Orbit orbit(generation);
    auto handle=[&](Id serial){return serial+generation;};
    std::optional<Orbit::Ticket> offer;
    Unloading pad;
    Tandem tandem;
    StudyPartner partner;
    WingPartner wings;
    Id lesson=0;
    Id unloadId=0,expected=1;
    auto status=[&]{return shore||s.yard.step!=Slipway::Empty?s.status():s.deck.status(s.lift.source);};
    if(std::filesystem::exists(path)){
        std::ifstream file(path,std::ios::binary);
        std::string bytes{std::istreambuf_iterator<char>(file),{}};
        const bool tracked=shore&&bytes.starts_with("FEET1 ");
        if(shore&&!SurveyBoots::split(bytes,feet))return 3;
        if(shore&&!reach.read(bytes,31,32,33,34)){
            if((!reach.read(bytes,1166,32,35,34)&&!reach.read(bytes,1166,32,36,34))||(!s.fall.complete()&&!s.score.selected))return 3;
            Course course;
            if(!course.matches(reach)||tracked!=bool(s.arch.core)||(tracked&&!SurveyBoots::valid(feet,course,reach)))return 3;
        }
        if(!shore&&(!s.restore(bytes)||s.host))return 3;
    }else if(shore&&!reach.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}))return 3;
    sockaddr_un addr{};addr.sun_family=AF_UNIX;
    if(std::strlen(argv[1])>=sizeof(addr.sun_path))return 4;
    std::strcpy(addr.sun_path,argv[1]);
    const int server=socket(AF_UNIX,SOCK_SEQPACKET,0);
    if(server<0||bind(server,(sockaddr*)&addr,sizeof(addr))||listen(server,1))return 5;
    DeckCrew crew;
    Id visible=0;
    Seat guest{10,1};
    pollfd fds[]={{0,POLLIN,0},{server,POLLIN,0},{-1,POLLIN,0}};
    auto& fd=fds[2].fd;
    auto release=[&]{
        if(!shore)return crew.leave(s,guest);
        const bool released=pad.active()||tandem.handle||partner.nonce||wings.nonce||lesson;
        lesson=0;
        wings={};
        partner={};
        pad.cancel();tandem.clear();
        offer.reset();
        return orbit.disconnect(s,guest)||released;
    };
    std::cout<<"ready "<<status()<<std::endl;
    std::string line;
    while(poll(fds,3,-1)>0){
        if(fds[1].revents&POLLIN){
            int incoming=accept(server,nullptr,nullptr);
            if(fd>=0)close(incoming);
            else if(incoming>=0){
                fd=incoming;++guest.connection;
                send(fd,"connected",9,MSG_NOSIGNAL);
            }
        }
        if(fds[2].revents){
            char bytes[128];
            auto n=recv(fd,bytes,sizeof(bytes),MSG_TRUNC);
            if(n<=0){
                release();visible=0;close(fd);fd=-1;
                std::cout<<"disconnect "<<status()<<std::endl;
            }else{
                Id grant,serial;std::string action;
                std::istringstream in(std::string(bytes,std::min<size_t>(n,sizeof(bytes))));
                const bool parsed=n<128&&(in>>grant>>serial)&&std::getline(in>>std::ws,action)&&in.eof();
                if(shore){
                    if(reach.terrain>=35){
                        if(lesson){
                            const bool ok=parsed&&grant==lesson&&serial==1&&(action=="copy"||action=="release");
                            const auto response=!ok?std::string("refused lesson"):action=="release"?
                                std::string("ok released"):s.score.live().code();
                            if(ok)lesson=0;
                            send(fd,response.data(),response.size(),MSG_NOSIGNAL);continue;
                        }
                        if(parsed&&wings.nonce){
                            const bool ok=wings.answer(s,guest,grant,serial,action);
                            const std::string response=!ok?"refused wing":action=="release"?"ok released":"ok wing offered";
                            send(fd,response.data(),response.size(),MSG_NOSIGNAL);continue;
                        }
                        const bool ok=parsed&&partner.answer(s,guest,grant,serial,action);
                        const std::string response=!ok?"refused study":action=="release"?"ok released":
                            s.fall.learned?"ok pattern learned":"ok hypothesis crossed out";
                        send(fd,response.data(),response.size(),MSG_NOSIGNAL);continue;
                    }
                    if(parsed&&grant&&grant==tandem.handle){
                        const bool ok=(action=="accept stern"||action=="release")&&
                            tandem.answer(s,guest.connection,grant,serial,action=="accept stern");
                        const std::string result=!ok?"refused stern grant":tandem.handle?"ok assist permitted":"ok released";
                        send(fd,result.data(),result.size(),MSG_NOSIGNAL);continue;
                    }
                    if(parsed&&action=="release"&&serial==1&&pad.decline(guest,grant)){
                        send(fd,"ok released",11,MSG_NOSIGNAL);continue;
                    }
                    if(parsed&&(action=="receive parcel"||action=="dock core")){
                        const bool ok=serial==1&&pad.accept(s,guest,grant,{},action=="dock core");
                        const std::string result=ok?(action=="dock core"?"ok core in regulator":"ok parcel at far pad"):"refused check pad grant";
                        send(fd,result.data(),result.size(),MSG_NOSIGNAL);
                        continue;
                    }
                    const bool read=action=="look";
                    bool ok=parsed&&offer&&grant==handle(offer->serial)&&serial==expected;
                    if(ok){
                        if(read)ok=orbit.recipient(s)==guest;
                        else if(action=="accept light")ok=orbit.reply(s,guest,*offer,Orbit::Reply::Accept);
                        else if(action=="release")ok=release();
                        else ok=false;
                    }
                    if(ok&&!read)++expected;
                    const std::string result=!ok?"refused check current invitation":
                        orbit.recipient(s)==guest?"ok light circling":"ok released";
                    send(fd,result.data(),result.size(),MSG_NOSIGNAL);
                    continue;
                }
                const bool look=parsed&&action=="look"&&grant==visible&&visible&&s.deck.guest;
                const bool ok=look||(parsed&&crew.reply(s,guest,grant-generation,serial,action));
                if(ok&&action=="accept deck")visible=grant;
                if(!s.deck.guest)visible=0;
                const std::string result=!ok?"refused check consent, grant and footing":
                    visible?"ok "+s.deck.status(s.lift.source):"ok released";
                send(fd,result.data(),result.size(),MSG_NOSIGNAL);
            }
        }
        if(!fds[0].revents)continue;
        char ch;
        if(read(0,&ch,1)!=1)break;
        if(ch!='\n'){line+=ch;continue;}
        auto c=std::exchange(line,{});
        if(c=="quit")break;
        bool ok=false;
        // Survey journals are opened here for page review only. World
        // actions stay with Walk's terrain, weather and intake checks.
        if(shore&&reach.terrain>=35&&c!="save"&&c!="dismiss"){
            const auto token=handle(++unloadId);
            if(c=="offer score"&&fd>=0&&token&&!lesson&&!partner.nonce&&!wings.nonce&&s.sketch&&
               s.awake&&s.assistance&&s.safeRules()&&s.score.selected){
                const auto text="lesson "+std::to_string(token)+" "+s.score.live().name;
                ok=send(fd,text.data(),text.size(),MSG_NOSIGNAL)>0;
                if(ok)lesson=token;
            }else if(!lesson&&c=="offer wing"&&fd>=0&&!partner.nonce&&wings.offer(s,{9,1},guest,token)){
                std::string text="invite "+std::to_string(token)+" "+s.pool.copy();
                ok=send(fd,text.data(),text.size(),MSG_NOSIGNAL)>0;
                if(!ok)wings={};
            }else if(c=="review wing"&&wings.current(s)&&!wings.sketch.empty()){
                std::cout<<"ok "<<wings.sketch<<std::endl;continue;
            }else if(c=="keep wing"&&fd>=0)ok=wings.keep(s,guest);
            else if(!lesson&&c=="offer study"&&!wings.nonce&&fd>=0&&partner.offer(s,{9,1},guest,token)){
                std::string text="invite "+std::to_string(token)+" mJ slow/even/quick";
                for(auto v:partner.marks)text+=" "+std::to_string(v);
                ok=send(fd,text.data(),text.size(),MSG_NOSIGNAL)>0;
                if(!ok)partner={};
            }
        }else if(shore&&c=="offer stern"){
            const Id ticket=handle((Id(1)<<61)+ ++unloadId);
            if(fd>=0&&!pad.active()&&!offer&&tandem.invite(s,guest.connection,generation,ticket)){
                const auto text="invite "+std::to_string(ticket);
                ok=send(fd,text.data(),text.size(),MSG_NOSIGNAL)>0;
                if(!ok)tandem.clear();
            }
        }else if(shore&&(c=="stern second"||c=="stern shallow"||c=="stern blocked")){
            const double wall=c=="stern blocked"?tandem.body.keel.x+Driftwood::HalfLength+.01:12.;
            ok=tandem.run(reach,c=="stern shallow"?-.3:-2.,wall);
            if(ok){
                std::cout<<"ok tow tank "<<tandem.impulse<<" Ns, "<<tandem.work<<" J, "
                         <<tandem.body.keel.x<<" m | "<<status()<<std::endl;
                continue;
            }
        }else if(shore&&(c=="offer parcel"||c=="offer core")){
            const Id ticket=handle((Id(1)<<62)+ ++unloadId);
            if(fd>=0&&!tandem.handle&&!offer&&pad.offer(s,{9,1},guest,ticket,{},c=="offer core")){
                const auto text="invite "+std::to_string(ticket);
                ok=send(fd,text.data(),text.size(),MSG_NOSIGNAL)>0;
                if(!ok)pad.cancel();
            }
        }else if(shore&&c=="invite"){
            if(fd>=0&&!pad.active()&&!tandem.handle){
                const Seat maker{9,1};
                if(auto fresh=orbit.invite(s,maker,maker,guest,{})){
                    offer=fresh;expected=1;
                    const auto text="invite "+std::to_string(handle(fresh->serial));
                    ok=send(fd,text.data(),text.size(),MSG_NOSIGNAL)>0;
                    if(!ok)release();
                }
            }
        }else if(!shore&&c=="invite aboard"){
            if(fd>=0)if(auto id=crew.invite(s,{9,1},guest)){
                const auto text="invite "+std::to_string(handle(id));
                ok=send(fd,text.data(),text.size(),MSG_NOSIGNAL)>0;
                if(!ok)crew.leave(s,guest);
            }
        }else if(c=="save"){
            auto data=shore?reach.bytes():s.save();
            if(!data.empty()){
                if(shore&&s.arch.core)data=SurveyBoots::wrap(feet,data);
                std::ofstream out(path+".new",std::ios::binary);
                out<<data;out.close();
                if(out)ok=!std::rename((path+".new").c_str(),path.c_str());
            }
        }else if(c=="dismiss")ok=release();
        else if(shore)ok=reach.command(c);
        else ok=s.submit(s.log.size()+1,c).ok;
        std::cout<<(ok?"ok ":"refused ")<<status()<<std::endl;
    }
    if(fd>=0)release();
    unlink(argv[1]);
}
