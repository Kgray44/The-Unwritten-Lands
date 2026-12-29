#pragma once
#include "Poolglass.h"

namespace Aether {
// The packet is the existing Poolglass reserve. Only its destination
// changes. Seconds on each leg round up, including the last lamp span.
struct Swallow {
    using Point=Afterrain::Mark;
    std::string wing;
    Id artist=0,flight=0,socket=0;
    int span=0,total=0,age=0,delivered=0;
    bool paired=false;
    bool flying()const{return age<total;}
    int rate()const{return paired?3:1;}
    int speed()const{return paired?200:100;}
    static bool send(std::string_view c){return c=="send swallow"||c=="send twins";}
    static int drawing(std::string_view c){
        if(c.size()!=8||!c.starts_with("wing "))return 0;
        return Poolglass::edition("stars1 s"+std::string(c.substr(5)));
    }
    static bool fits(const Poolglass& p,std::string_view c){
        const int mask=drawing(c);
        if(!mask||!p.owner||p.size()<3)return false;
        int joints=0;
        for(int i=0;i<9;++i)if(mask&(1<<i)){
            if(!p.site.cm[i])return false;
            if(p.selected(i))++joints;
        }
        return joints==1;
    }
    static int distance(Point a,Point b){
        return int(std::ceil(std::hypot(a.distance(b),double(a.z)-b.z)));
    }
    int leg(const Afterrain& path,int i)const{
        const int cm=i<0?span:distance(path.points[i],i?path.points[i-1]:Point{});
        return (cm+speed()-1)/speed();
    }
    int index(const Afterrain& path,int& local)const{
        local=age;
        for(int i=path.count-1;i>=0;--i){
            int seconds=leg(path,i);
            if(local<seconds)return i;
            local-=seconds;
        }
        return -1;
    }
    bool launch(const Afterrain& path,const Poolglass& p,int cm,bool pair,Id serial,Id binding,int room){
        if(flying()||!binding||!serial||path.count<3||path.held()||cm<1||cm>3000||
           path.points[path.count-1].distance(p.site.bank)>55||
           std::abs(path.points[path.count-1].z-p.site.bank.z)>20||
           (pair&&!fits(p,wing)))return false;
        auto next=*this;
        next.span=cm;next.paired=pair;next.total=0;next.age=0;next.delivered=0;
        for(int i=path.count-1;i>=-1;--i)next.total+=next.leg(path,i);
        const int gift=p.charge-next.total*next.rate();
        if(gift<=0||gift>room)return false;
        next.flight=serial;next.socket=binding;
        *this=next;
        return true;
    }
    std::string leaf(const Poolglass& p,const Afterrain& path)const{
        if(!p.owner)return {};
        std::ostringstream o;
        o<<"Swallow   /   ";
        if(flying()){
            int local;
            const int i=index(path,local);
            o<<(paired?"twins":"solo")<<"  "<<age<<"/"<<total<<" s  ·  "
             <<(i<0?"brass to lantern":"petal "+std::to_string(i+1)+" homeward")
             <<"  ·  "<<rate()<<" W  ·  due "<<p.charge-(total-age)*rate()<<" J at binding "<<socket<<"\n";
            o<<"Fold pool at the bank to cancel and recover the remainder.\n";
        }else if(delivered)o<<"Flight "<<flight<<" left "<<delivered<<" J at binding "<<socket<<".\n";
        else o<<"End three or more petals at this bank. Bind Light, leave room and light pool.\n";
        if(!wing.empty()){
            o<<(artist==Custody::Maker?"Own":"Guest")<<" "<<wing<<"  ·  + partner, # joint\n";
            for(int i=0;i<9;++i){
                const bool other=drawing(wing)&(1<<i);
                o<<(other?(p.selected(i)?" # ":" + "):p.selected(i)?" * ":" . ");
                if(i%3==2)o<<"\n";
            }
        }
        if(!flying())o<<"Send swallow at 1 m/s, 1 W. Send twins at 2 m/s, 3 W with a three-cell wing sharing one star.\n";
        return o.str();
    }
};
}
