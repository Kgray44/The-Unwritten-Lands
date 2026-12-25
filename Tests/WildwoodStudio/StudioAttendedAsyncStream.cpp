#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAttendedAsyncStream.h"
#include <cassert>
#include <set>
#include <utility>
#include <vector>
#include <cstdio>
using namespace WildwoodStudio::AttendedAsyncStream;
int main()
{
    static_assert(NearJobs==2&&CanopyJobs==1&&NearCache==36&&CanopyCache==64);
    const int B=32;
    const Key F{0,0},Ahead=Predict(F,15.,8.,7.8,0.,B);
    assert((Ahead==Key{1,0}));assert((Predict(F,15.,8.,0.,0.,B)==F));
    assert((Predict({31,31},511.,511.,100.,100.,B)==Key{31,31}));
    assert(!Wanted({32,0},F,Ahead,14,B));
    std::set<std::pair<int,int>> Resident,Queue;
    for(int Y=-4;Y<=4;++Y)for(int X=-4;X<=4;++X)Resident.emplace(X,Y);
    auto Free=[&](Key K){return !Resident.contains({K.X,K.Y})&&!Queue.contains({K.X,K.Y});};
    // Full current ring, predicted strip: nine exact new tiles, no repeats.
    for(int I=0;I<9;++I){const auto K=Next(F,Ahead,4,B,Free);assert(K&&K->X==5&&K->Y==I-4);Queue.emplace(K->X,K->Y);}
    assert(!Next(F,Ahead,4,B,Free));
    // Abrupt reverse: prior speculative keys may now be dropped; never register
    // stale entries or duplicate a real resident and never exceed bounded queue.
    const Key Back=Predict(F,.1,8.,-7.8,0.,B);assert((Back==Key{-1,0}));
    for(auto J=Queue.begin();J!=Queue.end();){if(!Wanted({J->first,J->second},F,Back,4,B))J=Queue.erase(J);else ++J;}
    assert(Queue.empty());
    const auto New=Next(F,Back,4,B,Free);assert(New&&New->X==-5&&New->Y==-4);
    // Move through straight then diagonal actual tile crossings. Model
    // deterministic 233ms worker worst burst for 2 independent near slots.
    // Existing 25ms registration cadence; no synchronous fallback. At max
    // ordinary walking speed, show radius2 collision coverage maintained in
    // this *synthetic scheduler trace*, not native performance.
    struct Job{Key K;int End;};std::vector<Job> Jobs;Queue.clear();
    int WorstMissing2=0,Peak=0,Registered=0;
    for(int T=0;T<2400;++T){
        const double Elapsed=T*.025;
        const double XM=8.+7.8*Elapsed,YM=8.+(Elapsed>25.?5.5*(Elapsed-25.):0.);
        const Key Here{int(std::floor(XM/16.)),int(std::floor(YM/16.))};
        const Key Forward=Predict(Here,XM,YM,7.8,Elapsed>25.?5.5:0.,B);
        if(!InWorld(Here,B))break;
        for(auto I=Jobs.begin();I!=Jobs.end();){
            if(I->End<=T){if(Wanted(I->K,Here,Forward,4,B))Queue.emplace(I->K.X,I->K.Y);I=Jobs.erase(I);}else ++I;
        }
        for(auto I=Queue.begin();I!=Queue.end();){if(!Wanted({I->first,I->second},Here,Forward,4,B))I=Queue.erase(I);else ++I;}
        const auto Eligible=[&](Key K){return Free(K)&&std::none_of(Jobs.begin(),Jobs.end(),[&](const Job& J){return J.K==K;});};
        while(Jobs.size()<NearJobs&&Queue.size()+Jobs.size()<NearCache){
            auto K=Next(Here,Forward,NearSafe,B,Eligible);if(!K)K=Next(Here,Forward,NearFull,B,Eligible);
            if(!K)break;
            Jobs.push_back({*K,T+10});
        }
        if(auto K=Pick(Here,NearFull,B,[&](Key A){return Resident.size()<169&&Queue.contains({A.X,A.Y});})){
            assert(!Resident.contains({K->X,K->Y}));Resident.emplace(K->X,K->Y);Queue.erase({K->X,K->Y});++Registered;
        }else for(auto I=Resident.begin();I!=Resident.end();++I)if(Distance({I->first,I->second},Here)>NearFull+2){Resident.erase(I);break;}
        int Missing=0;for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){Key K{Here.X+X,Here.Y+Y};Missing+=InWorld(K,B)&&!Resident.contains({K.X,K.Y});}
        WorstMissing2=std::max(WorstMissing2,Missing);Peak=std::max(Peak,int(Queue.size()+Jobs.size()));
        assert(Resident.size()<=169&&Queue.size()+Jobs.size()<=NearCache&&Jobs.size()<=NearJobs);
    }
    assert(Registered>200&&WorstMissing2==0&&Peak<=NearCache);
    std::printf("Synthetic constant 250ms planning: registered=%d near_inner_missing_max=%d bounded_peak=%d\n",Registered,WorstMissing2,Peak);
}
