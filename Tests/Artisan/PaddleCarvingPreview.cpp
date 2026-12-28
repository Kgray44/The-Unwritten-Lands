#include "../../Source/UnwrittenLands/Artisan/PaddleCarvingPreview.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace Artisan;
using namespace Artisan::PaddleCarvingPreview;
static void Check(bool ok,const char* why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
static std::int64_t Slice(const Surface& s,int x){
    std::int64_t v=0;
    for(size_t i=0;i<s.Count;++i){const auto& b=s.Parts[i];for(int q=b.X;q<b.X+b.Length&&q<x;++q)v+=std::int64_t(b.Width)*b.Depth;}
    return v;
}
int main(){
    int cases=0,frames=0;
    for(int len:{1100,1400,1800})for(int wide:{100,174,200,400})for(int deep:{25,40,75})
    for(bool turn:{false,true})for(auto edge:{0ULL,5000000ULL,1000000000000ULL}){
        const Billet b{1,10,4,len,wide,deep,std::int64_t(len)*wide*deep/2000,250000,true,{}};
        const auto original=b;const auto pattern=DefaultPaddle(b);const auto assessment=AssessPaddle(b,pattern,true);
        Check(assessment.Status==FitStatus::Ready,"test stock should fit");
        std::array<Surface,4> surfaces{};
        for(int stage=0;stage<=3;++stage){
            auto s=Pare(b,turn,stage,edge);Check(bool(s),"stage preview");surfaces[stage]=*s;
            Check(s->Solid+s->Removed==Volume(b)&&s->Dry+s->DryShavings==b.DryGrams&&s->Water+s->WetShavings==WaterGrams(b),"mass and volume conservation");
            std::int64_t volume=0;
            for(size_t i=0;i<s->Count;++i){const auto& p=s->Parts[i];
                Check(p.X>=0&&p.X+p.Length<=len&&p.Y>=0&&p.Y+p.Width<=wide&&p.Depth<=deep,"stock-fixed preview");
                volume+=std::int64_t(p.Length)*p.Width*p.Depth;
            }
            Check(volume==s->Solid,"exact solid volume");
            if(stage)Check(s->Removed>surfaces[stage-1].Removed,"strictly progressive stages");
            if(edge)Check(s->WearPpm==(std::uint64_t(s->Removed)*1000000+edge-1)/edge,"cumulative wear estimate");
        }
        Check(surfaces[3].DryShavings==assessment.DryWaste&&surfaces[3].WetShavings==assessment.WaterWaste,"final same as public assessment");
        for(int stage=1;stage<4;++stage){
            const auto& before=surfaces[stage-1];const auto& after=surfaces[stage];
            auto travel=KnifePass::Plan(b,turn,false,stage,edge,before,after);
            Check(bool(travel),"matched stage clock");
            auto first=travel->At(0);Check(!first.Ready&&!first.Distance&&!first.Removed,"no early ready");
            const int lo=stage==1?500:stage==2?0:400,hi=stage==1?len:stage==2?400:500;
            const int start=turn?len-hi:lo;int pastX=0;std::int64_t pastV=0;
            for(int i=1;i<=25;++i){
                const auto f=travel->At(travel->Seconds()*i/25.);
                Check(f.Distance>=pastX&&f.Removed>=pastV&&f.Removed<=travel->VolumeMm3(),"monotone preview");
                Check(f.Removed==Slice(before,start+f.Distance)-Slice(after,start+f.Distance),"independent per-mm volume");
                if(i<25)Check(!f.Ready,"not ready mid-clock");
                pastX=f.Distance;pastV=f.Removed;++frames;
            }
            auto final=travel->At(travel->Seconds()+1);Check(final.Ready&&final.Distance==travel->LengthMm()&&final.Removed==travel->VolumeMm3(),"exact final");
            auto invalid=before;invalid.Removed++;
            Check(!KnifePass::Plan(b,turn,false,stage,edge,invalid,after),"altered snapshot refuses");
            Check(!KnifePass::Plan(b,turn,true,stage,edge,before,after),"unsupported mirrored timing refuses");
            Check(!travel->At(std::numeric_limits<double>::quiet_NaN()).Ready,"nonfinite time refuses");
            ++cases;
        }
        auto finish=KnifePass::Finish(b,turn,false,edge,surfaces[1],surfaces[2],surfaces[3]);
        if(edge){
            Check(bool(finish)&&finish->BladeMm()==400&&finish->LengthMm()==500&&*finish->BladeFace()==surfaces[2],"two-part finish retains intermediate");
            const auto final=finish->At(finish->Seconds()+1);Check(final.Ready&&final.Removed==surfaces[3].Removed-surfaces[1].Removed,"finish endpoint");
            std::int64_t past=0;
            for(int i=1;i<25;++i){auto rt=finish->At(finish->Seconds()*i/25.);Check(!rt.Ready&&rt.Removed>=past,"combined monotone");past=rt.Removed;++frames;}
        }else Check(!finish,"no edge basis for combined owner preview");
        Check(b==original,"survey immutable");
    }
    Billet unknown{1,10,4,1400,200,40,5600,250000,false,{}};
    Check(!Pare(unknown,false,0,0),"unknown wood refused");
    unknown.InteriorKnown=true;Check(!Pare(unknown,false,4,0),"invalid stage");
    Check(!Pare(unknown,false,0,1000000000001ULL),"invalid edge model basis");
    unknown.Defects[0]={0,10,1,100};Check(!Pare(unknown,false,0,0),"defect refused");
    std::printf("PASS %d staged presentation clocks, %d exact progressive samples; mass/volume, snapshots, finish and malformed refusal\n",cases,frames);
}
