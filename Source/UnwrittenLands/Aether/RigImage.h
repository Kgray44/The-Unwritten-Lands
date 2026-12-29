#pragma once
#include "../Engineering/MachineRecord.h"
#include <sstream>
#include <string>

namespace Aether {
namespace MR=Ingenuity::Forge::MachineRecord;
// A pending installation belongs to one Waymark. Store the island-local
// mount in millimetres and yaw in millidegrees. Never encode a live grant.
struct RigImage {
    MR::Key key{};
    MR::Buffer bytes;
    int x=0,y=0,z=0,yaw=0;
    bool pending()const{return bytes.Size!=0;}
    bool capture(MR::Workbench& w,MR::Grant g,MR::Key id){
        if(pending()||!id.Ticket||!w.C.Power.ExportedJ||w.C.Power.HeightM)return false;
        if(!MR::Capture(w,g,id,bytes))return false;
        key=id;return true;
    }
    std::string pair(const std::string& trip)const{
        if(!pending())return trip;
        if(!trip.starts_with("BEND1 ")||bytes.Size>bytes.Capacity)return {};
        std::ostringstream header;
        header<<"JIG1 "<<x<<" "<<y<<" "<<z<<" "<<yaw<<" "<<key.Installation<<" "<<key.Ticket<<" "<<bytes.Size<<"\n";
        auto out=header.str();
        out.append(reinterpret_cast<const char*>(bytes.Data.data()),bytes.Size);
        out+=trip;
        return out.size()<=32748?out:std::string{};
    }
    bool mount(MR::Workbench& empty,MR::Grant right){
        if(!pending()||!MR::Restore(empty,right,key,bytes.View(),[&](const auto& expected,MR::Bytes data){
            return expected==key&&data.data()==bytes.Data.data()&&data.size()==bytes.Size;
        }))return false;
        *this={};return true;
    }
    bool split(std::string& data,std::uint64_t world,std::uint64_t host){
        if(pending()||!world||!host||data.size()>32748)return false;
        if(data.starts_with("BEND1 "))return true;
        const auto pos=data.find('\n');
        if(!data.starts_with("JIG1 ")||pos>150)return false;
        std::istringstream in(data.substr(5,pos-5));
        RigImage next;
        auto& k=next.key;k.World=world;k.Owner=host;
        auto& b=next.bytes;
        if(!(in>>next.x>>next.y>>next.z>>next.yaw>>k.Installation>>k.Ticket>>b.Size)||
           !b.Size||b.Size>b.Capacity||pos+1+b.Size>=data.size()||
           next.yaw< -180000||next.yaw>180000)return false;
        for(int v:{next.x,next.y,next.z})if(v< -20000000||v>20000000)return false;
        std::copy_n(data.data()+pos+1,b.Size,b.Data.data());
        const auto trip=data.substr(pos+1+b.Size);
        if(trip.empty()||next.pair(trip)!=data)return false;
        // Validate checksums, geometry, cell identity and ledger in a
        // disposable installation before the world transition can commit.
        auto dry=std::make_unique<MR::Workbench>();
        auto trial=next;
        for(MR::Serial binding:{1u,2u}){
            MR::Grant g{k.Installation,binding,Ingenuity::Forge::Spatial::Access::Edit};
            dry->Refresh(g);
            if(!trial.mount(*dry,g))continue;
            if(!(dry->C.Power.ExportedJ>0.)||dry->C.Power.HeightM)return false;
            *this=next;data=trip;return true;
        }
        return false;
    }
};
}
