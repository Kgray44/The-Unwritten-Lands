#pragma once
#include "Afterrain.h"

namespace Aether {
// One private constellation per shore. The nine soundings are a dated
// sketch in cm, never a navigability promise or a withdrawal of water.
struct Poolglass {
    using Point=Afterrain::Mark;
    struct Sounding {
        Point bank{};
        int x=0,y=0;
        std::array<int,9> cm{};
        int count()const{return int(std::count_if(cm.begin(),cm.end(),[](int d){return d>0;}));}
        bool valid()const{
            if(!bank.valid()||bank.distance({})<100||std::abs(double(x))>2700||std::abs(double(y))>2700)return false;
            const double range=std::hypot(x-bank.x,y-bank.y);
            return range>=100&&range<=225&&count()>=3&&
                std::all_of(cm.begin(),cm.end(),[](int d){return d==0||(d>=3&&d<=500);});
        }
        int east(int i)const{return x+(i%3-1)*30;}
        int north(int i)const{return y+(1-i/3)*30;}
    } site;
    Id owner=0,identity=0,source=0,ready=0;
    int stars=0,charge=0,spent=0;
    bool ripple=false;
    bool selected(int i)const{return i>=0&&i<9&&(stars&(1<<i));}
    int size()const{
        int n=0;
        for(int i=0;i<9;++i)if(selected(i))++n;
        return n;
    }
    int watts()const{return size()+int(ripple);}
    int bright()const{
        if(!charge||!ripple)return -1;
        const int target=(spent/watts())%size();
        for(int i=0;i<9;++i)if(selected(i)){
            int rank=0;
            for(int j=0;j<9;++j)if(selected(j)&&
               (site.cm[j]<site.cm[i]||(site.cm[j]==site.cm[i]&&j<i)))++rank;
            if(rank==target)return i;
        }
        return -1;
    }
    void settle(Id seconds){
        if(!charge)return;
        const int use=int(std::min<Id>(charge,seconds*watts()));
        charge-=use;spent+=use;
    }
    // Public editions carry just the motion choice and sorted cell numbers.
    // Only apply a copy over a local survey, and never import a binding.
    static int edition(std::string_view code){
        if(code.size()<11||code.size()>14||!code.starts_with("stars1 ")||
           (code[7]!='r'&&code[7]!='s'))return 0;
        int mask=0;
        char last='0';
        for(char cell:code.substr(8)){
            if(cell<=last||cell>'9')return 0;
            mask|=1<<(cell-'1');last=cell;
        }
        return mask;
    }
    std::string copy()const{
        if(size()<3)return {};
        std::string code=ripple?"stars1 r":"stars1 s";
        for(int i=0;i<9;++i)if(selected(i))code+=char('1'+i);
        return code;
    }
    static bool action(std::string_view c){
        return edition(c)||c=="sound pool"||c=="ripple"||c=="light pool"||c=="fold pool"||c=="clear pool"||
            (c.size()==6&&c.starts_with("star ")&&c.back()>='1'&&c.back()<='9');
    }
    // Dry or unreadable cells are skipped. Prefer more usable cells,
    // then the nearer centre. Fixed iteration order resolves equal views.
    template<class Read>
    static Sounding find(Point bank,Read read){
        Sounding best;
        if(!bank.valid()||bank.distance({})<100)return best;
        for(int radius:{100,150,200})for(int d=0;d<8;++d){
            constexpr int dx[]={0,1,1,1,0,-1,-1,-1},dy[]={1,1,0,-1,-1,-1,0,1};
            const int step=d%2?radius*71/100:radius;
            Sounding s{bank,bank.x+step*dx[d],bank.y+step*dy[d],{}};
            for(int i=0;i<9;++i){
                const int depth=read(s.east(i),s.north(i));
                if(depth>=3&&depth<=500)s.cm[i]=depth;
            }
            if(s.count()>best.count())best=s;
            if(best.count()==9)return best;
        }
        return best;
    }
    std::string image()const{
        std::ostringstream o;
        for(int i=0;i<9;++i){
            o<<(i==bright()?" ✦ ":selected(i)?(charge?" ☆ ":" o "):" · ");
            if(i%3==2)o<<"\n";
        }
        return o.str();
    }
    std::string leaf()const{
        if(!owner)return "Poolglass   /   Walk at least one metre to a dry lip beside the stream. Equip and sound pool.";
        std::ostringstream o;
        o<<"Poolglass #"<<identity<<"   /   bank "<<site.bank.x*.01<<" m E, "<<site.bank.y*.01
         <<" m N of brass   ·   core #"<<source<<"\nNorth up   ·   measured depth in cm   ·   x unavailable\n";
        for(int i=0;i<9;++i){
            o<<(i==bright()?"✦":selected(i)?(charge?"*":"o"):"·")<<i+1<<" ["
             <<(site.cm[i]?std::to_string(site.cm[i]):"x")<<"]"<<(i%3==2?"\n":"    ");
        }
        o<<image();
        o<<(ripple?"Ripple":"Still")<<"   ·   "<<watts()<<" W   ·   "<<charge<<" J held   ·   "<<spent<<" J emitted\n";
        if(charge)o<<"Fold pool at the original bank to recover "<<charge<<" J.";
        else{
            o<<"Toggle star 1 to star 9. Pick 3 to 6. Ripple runs shallow to deep for 1 W extra. ";
            if(size()>=3)o<<"Light pool for 20 s costs "<<20*watts()<<" J. ";
            o<<"Clear pool releases this place.";
        }
        if(size()>=3)o<<"\nCopy just the shape   ·   "<<copy();
        return o.str();
    }
};
}
