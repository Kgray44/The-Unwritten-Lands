#include "../../Source/UnwrittenLands/Artisan/PaddleRip.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
using namespace Artisan::PaddleRip;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
static RipGuide Oracle(const Billet& raw,bool turn,bool edge){
    auto local=raw;
    for(auto& d:local.Defects)if(d!=Defect{}){
        if(turn){auto x=d.BeginMm;d.BeginMm=raw.LengthMm-d.EndMm;d.EndMm=raw.LengthMm-x;}
        if(turn!=edge){auto y=d.LeftMm;d.LeftMm=raw.WidthMm-d.RightMm;d.RightMm=raw.WidthMm-y;}
    }
    auto p=DefaultPaddle(local);
    if(!p.Count||AssessPaddle(local,p,true).Status!=FitStatus::Ready)return {};
    RipGuide result{0,0,true};
    int begin=0;
    for(int x=0;x<=raw.LengthMm;++x){
        bool blocked=x==raw.LengthMm;
        for(const auto& d:raw.Defects)if(d!=Defect{}&&d.BeginMm<=x&&x<d.EndMm){
            if(turn!=edge?d.LeftMm<p.StripMm:d.RightMm>raw.WidthMm-p.StripMm)blocked=true;
        }
        if(blocked){if(x-begin>result.Length())result={begin,x,true};begin=x+1;}
    }
    return result;
}
int main(){
    int n=0,ready=0,denied=0;
    for(int width:{100,101,173,174,200,999,1000})for(bool turn:{false,true})for(bool edge:{false,true})
    for(int x:{0,29,99,100,399,400,499,500,619,620,899,900,1299,1300,1399})
    for(int y:{0,1,3,7,11,15,19,23,29,39,59,79,99,149,159,179,199,599,899,998,999}){
        if(y>=width)continue;
        Billet b{1,10,4,1400,width,40,1400*width*40*500LL/1000000,250000,true,{}};
        b.Defects[0]={x,x+1,y,y+1};
        auto copy=b; auto g=ReadRip(b,turn,edge),o=Oracle(b,turn,edge);
        Check(g.Begin==o.Begin&&g.End==o.End&&g.ClearCut==o.ClearCut,"original-axis strip oracle");
        Check(Orient(Orient(b,turn,edge),turn,edge)==b&&b==copy,"involutive orientation and immutable survey");
        ++n;g.ClearCut?++ready:++denied;
    }
    Billet b{1,10,4,1400,200,40,5600,250000,true,{}};
    Check(!PreferFarEnd(b)&&!PreferOtherEdge(b,false),"stable near blade and edge tie");
    b.Defects[0]={700,760,158,160};b.Defects[1]={500,600,158,159};b.Defects[2]={530,690,159,166};b.Defects[3]={690,710,180,181};
    auto g=ReadRip(b,false,false);
    Check(g.ClearCut&&g.Begin==760&&g.End==1400,"overlapping unsorted defects union");
    b.Defects={};b.Defects[0]={620,780,158,160};g=ReadRip(b,false,false);
    Check(g.ClearCut&&g.Begin==0&&g.End==620,"equal run retains first");
    b.Defects[0]={0,1400,158,200};g=ReadRip(b,false,false);
    Check(g.ClearCut&&g.Length()==0,"no sound strip not promoted into usable length");
    b.Defects[0]={0,1400,70,130};Check(!ReadRip(b,false,false).ClearCut,"blade defect refuses");
    b.Defects={};b.InteriorKnown=false;Check(!ReadRip(b,false,false).ClearCut,"unknown refuses");
    b.InteriorKnown=true;b.Defects[0]={1,1401,0,10};Check(!ReadRip(b,false,false).ClearCut,"malformed survey refuses");
    std::printf("PASS %d original-axis strip comparisons: %d valid / %d rejected; overlapping and tied runs, no spare, unknown and malformed refusal\n",n,ready,denied);
}
