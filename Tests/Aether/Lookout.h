#pragma once
#ifdef __linux__
#include "Aether/Reach.h"
#include <iostream>
#include <poll.h>
#include <random>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

// One invitation in a trusted private directory, no durable peer seat.
// A second reader can withhold assent. Only Walk owns the actual move.
inline bool lookout(const Aether::Session& m,const std::string& path){
    const auto& a=m.arch;
    sockaddr_un address{};
    if(!m.assistance||!m.links||!m.equipped||!a.intact(m.stock)||a.wait||
       path.empty()||path.size()>=sizeof(address.sun_path)||path.find('\0')!=std::string::npos)return false;
    address.sun_family=AF_UNIX;
    path.copy(address.sun_path,path.size());
    struct Invitation {
        int server=socket(AF_UNIX,SOCK_SEQPACKET|SOCK_NONBLOCK,0),peer=-1;
        const char* file=nullptr;
        ~Invitation(){
            if(peer>=0)close(peer);
            if(server>=0)close(server);
            if(file)unlink(file);
        }
        bool readable(int fd){
            pollfd p{fd,POLLIN,0};
            return poll(&p,1,30000)==1&&p.revents==POLLIN;
        }
        bool exchange(std::string prompt,std::string response){
            if(send(peer,prompt.data(),prompt.size(),MSG_NOSIGNAL)!=ssize_t(prompt.size())||!readable(peer))return false;
            char bytes[96];
            const auto n=recv(peer,bytes,sizeof(bytes),MSG_TRUNC);
            return n==ssize_t(response.size())&&std::string_view(bytes,response.size())==response;
        }
    } offer;
    if(offer.server<0||bind(offer.server,reinterpret_cast<sockaddr*>(&address),sizeof(address)))return false;
    offer.file=path.c_str();
    if(listen(offer.server,1))return false;
    std::cout<<"Lookout invited. Waiting up to 30 seconds."<<std::endl;
    if(!offer.readable(offer.server)||(offer.peer=accept(offer.server,nullptr,nullptr))<0)return false;
    std::random_device entropy;
    auto token=[&](){return std::to_string((Aether::Id(entropy())<<32)|entropy());};
    const auto first=token();
    const std::string terms="watch "+first+" "+std::to_string(a.to.z-a.from.z)+" "+
        std::to_string(a.trips?a.exit:a.entry)+" "+std::to_string(a.trips?0:a.exit);
    if(!offer.exchange(terms,first+" accept"))return false;
    std::cout<<"Lookout ready. Type confirm to request clearance or cancel."<<std::endl;
    std::string choice;
    if(!std::getline(std::cin,choice)||choice!="confirm")return false;
    const auto last=token();
    return offer.exchange("ready "+last,last+" clear");
}
#endif
