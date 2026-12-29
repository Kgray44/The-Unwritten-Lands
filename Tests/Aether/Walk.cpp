#include "Aether/FirstLight.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace Aether;

int main(int argc,char** argv){
    if(argc!=2)return 2;
    Session s;
    auto act=[&](std::string c){return s.submit(s.log.size()+1,c);};
    std::string path=argv[1], c;
    std::cout<<"First Light | isolated practice | help, awakening, natural or resume\n";
    while(std::cout<<"> "&&std::getline(std::cin,c)){
        if(c=="quit")return 0;
        if(c=="help"){
            std::cout<<"awakening > prepared OR bank > inspect > sketch > recover > gather 101 or gather 102 > assemble\n"
                "equip > light > aim > cast > steer > bind > advance 20 > save > quit > resume\n"
                "invite, accept, decline, revoke (simulated), cancel, stow, unbind, recharge, disassemble, natural\n";
        }else if(c=="save"){
            auto tmp=path+".part";
            std::ofstream out(tmp,std::ios::binary);
            out<<s.save();out.close();
            if(!out||std::rename(tmp.c_str(),path.c_str())){std::cerr<<"Save failed\n";return 1;}
            std::cout<<"Saved\n";
        }else if(c=="resume"){
            std::ifstream in(path,std::ios::binary);
            if(!in||std::filesystem::file_size(path)>900000||!s.restore({std::istreambuf_iterator<char>(in),{}})){
                std::cerr<<"Invalid or missing journal. Original preserved.\n";return 1;
            }
        }else{
            auto r=act(c);
            std::cout<<(r.ok?"":"Refused: ")<<r.reason<<"\n";
        }
        std::cout<<s.status()<<"\n";
    }
}
