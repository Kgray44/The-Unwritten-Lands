#pragma once
#include "Custody.h"
namespace Aether {
// The first regulator has separate offcuts. No energy is assigned to
// them at discovery. Only an accepted exposure or fitting charges one.
struct Keepsake {
    Id maker=0,source=0,batch=0;
    std::string dedication;
    int pendantJ=0,petals=0,inkG=0,residueG=0,inkJ=0,pageG=0;
    bool written=false,gifted=false,replaced=false;
    static void kit(Quartermaster::PackGraph& g){
        using namespace Quartermaster;
        const PackLimits small{50,100,{60,60,60},{80,80,80}};
        for(Id root:{410,411,412})g.Nodes[g.Count++]={root,0,{100,200,{100,100,100}},small,true};
        g.Nodes[g.Count++]={413,0,{100,100,{100,100,100}},{13,14,{60,60,60},{80,80,80}},true};
        g.Nodes[g.Count++]={414,32,{5,50,{40,40,40}},small,true};
        g.Nodes[g.Count++]={415,30,{2,1,{10,10,10}}};
        g.Nodes[g.Count++]={416,32,{8,3,{30,30,30}}};
        g.Nodes[g.Count++]={417,10,{9,3,{30,30,30}}};
        for(Id lot:{420,424}){
            g.Nodes[g.Count++]={lot,410,{10,10,{20,20,25}}};
            g.Nodes[g.Count++]={lot+1,410,{2,2,{10,10,20}}};
            for(Id i:{2,3})g.Nodes[g.Count++]={lot+i,30,{1,1,{10,10,10}}};
        }
    }
    // Mutates only the session's unpublished proposal image.
    int craft(const std::string& c,bool guest,Custody& stock,int& heat){
        if(guest){
            if(!gifted||stock.parent(414)!=10)return -1;
            if(c=="petals"&&stock.parent(415)==414&&pendantJ>=5&&!petals){
                pendantJ-=5;petals=5;return 0;
            }
            if(c=="chain"&&!replaced&&stock.move(416,414,10)&&stock.move(417,10,414)){
                replaced=true;return 0;
            }
            if(c=="remove gem"&&!petals&&stock.move(415,414,10))return 0;
            if(c=="refit gem"&&stock.move(415,10,414))return 0;
            return -1;
        }
        if(!stock.sources[0].event.History)return -1;
        if(c=="pendant"&&!maker&&stock.move(414,32,9)&&stock.move(415,30,414)&&stock.move(416,32,414)){
            maker=9;source=stock.sources[0].natural;pendantJ=20;return 20;
        }
        if(c.starts_with("dedicate ")&&maker&&!gifted&&c.size()>9&&c.size()<=57){
            for(unsigned char b:c)if(b<32||b>126)return -1;
            dedication=c.substr(9);return 0;
        }
        if(c=="gift"&&maker&&!gifted&&stock.move(414,9,10)){gifted=true;return 0;}
        if(c=="mix"&&!inkJ&&!inkG&&batch<2){
            const Id lot=420+4*batch;
            if(!stock.move(lot,410,413)||!stock.move(lot+1,410,413)||
               !stock.move(lot+2,30,413)||!stock.move(lot+3,30,411))return -1;
            ++batch;inkG=13;++residueG;return 0;
        }
        if(c=="expose"&&inkG&&inkJ<=16){inkJ+=8;heat+=2;return 10;}
        if(c=="write"&&inkG&&inkJ){
            const Id lot=420+4*(batch-1);
            for(Id item=lot;item<lot+3;++item)if(!stock.move(item,413,412))return -1;
            pageG+=inkG;inkG=0;written=true;return 0;
        }
        return -1;
    }
};
}
