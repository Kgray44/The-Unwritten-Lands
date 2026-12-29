#pragma once
#ifdef __linux__
#include "Aether/Reach.h"
#include <cstring>
#include <iostream>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

// One short-lived paper exchange. The peer never operates this journal.
// Only display validated names. The score itself uses the normal import.
inline bool visitScore(const std::string& path,Aether::Reach& recipient){
    const auto& s=recipient.model;
    if(!s.host||!s.awake||!s.assistance||!s.sketch||!s.safeRules()||s.score.library.size()>=12)return false;
    sockaddr_un addr{};
    addr.sun_family=AF_UNIX;
    if(path.empty()||path.size()>=sizeof(addr.sun_path)||path.find('\0')!=std::string::npos)return false;
    std::strcpy(addr.sun_path,path.c_str());
    struct Connection {
        int fd=socket(AF_UNIX,SOCK_SEQPACKET|SOCK_NONBLOCK,0);
        ~Connection(){if(fd>=0)close(fd);}
        std::string read()const{
            pollfd p{fd,POLLIN,0};
            if(poll(&p,1,30000)!=1)return {};
            char buf[128];
            const auto n=recv(fd,buf,sizeof(buf),MSG_TRUNC);
            return n>0&&n<128?std::string(buf,n):std::string{};
        }
    } link;
    if(link.fd<0||connect(link.fd,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))||
       link.read()!="connected")return false;
    std::cout<<"Connected. Ask the author to offer score within 30 s."<<std::endl;
    auto packet=link.read();
    std::istringstream row(packet);
    std::string kind,name;
    Aether::Id grant;
    if(!(row>>kind>>grant>>name)||!grant||kind!="lesson"||!Aether::Pattern{name}.valid()||
       packet!="lesson "+std::to_string(grant)+" "+name)return false;
    std::cout<<name<<" offered. Type copy or decline. No charge, automatic selection or activation."<<std::endl;
    std::string answer;
    if(!std::getline(std::cin,answer))return false;
    auto message=std::to_string(grant)+" 1 "+(answer=="copy"?"copy":"release");
    if(send(link.fd,message.data(),message.size(),MSG_NOSIGNAL)!=ssize_t(message.size()))return false;
    auto data=link.read();
    if(answer!="copy")return false;
    return (data.starts_with("score1 "+name+" ")||data.starts_with("score2 "+name+" "))&&recipient.command("learn "+data);
}
#endif
