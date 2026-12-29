// Linux-only transport exercise. Each accepted Unix stream gets a new
#include <utility>
#include <cstring>
// generation. Only the host can drive the rig, clock or journal.
#include "Aether/DeckCrew.h"
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    if(argc!=3)return 2;
    const std::string path=argv[2];
    Session s;
    if(std::filesystem::exists(path)){
        std::ifstream file(path,std::ios::binary);
        if(!s.restore({std::istreambuf_iterator<char>(file),{}})||s.host)return 3;
    }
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
    std::cout<<"ready "<<s.deck.status(s.lift.source)<<std::endl;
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
                crew.leave(s,guest);visible=0;close(fd);fd=-1;
                std::cout<<"disconnect "<<s.deck.status(s.lift.source)<<std::endl;
            }else{
                Id grant,serial;std::string action;
                std::istringstream in(std::string(bytes,std::min<size_t>(n,sizeof(bytes))));
                const bool parsed=n<128&&(in>>grant>>serial)&&std::getline(in>>std::ws,action)&&in.eof();
                const bool look=parsed&&action=="look"&&grant==visible&&visible&&s.deck.guest;
                const bool ok=look||(parsed&&crew.reply(s,guest,grant,serial,action));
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
        if(c=="invite aboard"){
            if(fd>=0)if(auto id=crew.invite(s,{9,1},guest)){
                const auto text="invite "+std::to_string(id);
                ok=send(fd,text.data(),text.size(),MSG_NOSIGNAL)>0;
                if(!ok)crew.leave(s,guest);
            }
        }else if(c=="save"){
            auto data=s.save();
            if(!data.empty()){
                std::ofstream out(path+".new",std::ios::binary);
                out<<data;out.close();
                if(out)ok=!std::rename((path+".new").c_str(),path.c_str());
            }
        }else if(c=="dismiss")ok=crew.leave(s,guest);
        else ok=s.submit(s.log.size()+1,c).ok;
        std::cout<<(ok?"ok ":"refused ")<<s.deck.status(s.lift.source)<<std::endl;
    }
    if(fd>=0)crew.leave(s,guest);
    unlink(argv[1]);
}
