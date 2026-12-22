#include "../../Source/UnwrittenLands/Artisan/IndividualRecipe.h"
#include "../../Source/UnwrittenLands/Quartermaster/InstalledMembers.h"
#include <charconv>
#include <iostream>
#include <string_view>
using namespace Artisan;
using namespace Quartermaster;
static bool Number(std::string_view Text,std::uint64_t& Out){
    const auto R=std::from_chars(Text.data(),Text.data()+Text.size(),Out);
    return R.ec==std::errc{}&&R.ptr==Text.data()+Text.size();
}
static void Show(const ItemHistory& H){
    std::cout<<"{\"id\":"<<H.Item<<",\"history\":"<<H.History<<",\"material\":"<<H.Material
        <<",\"sequence\":"<<H.Sequence<<",\"place\":"<<H.Place<<",\"source\":"<<H.NaturalSource
        <<",\"context\":"<<H.Context<<",\"actor\":"<<H.Actor<<",\"kind\":"<<static_cast<unsigned>(H.Kind)<<",\"known\":"<<H.Facts.Known
        <<",\"mass\":"<<H.Facts.MassGrams<<",\"length\":"<<H.Facts.LengthMm<<",\"moisture\":"<<H.Facts.MoisturePpm
        <<",\"condition\":"<<H.Facts.ConditionPpm<<",\"parents\":[";
    for(std::size_t I=0;I<H.Count;++I){if(I)std::cout<<',';std::cout<<H.Parents[I].Item;}
    std::cout<<"]}";
}
int main(int Argc,char** Argv){
    if(Argc!=4&&Argc!=5)return 2;
    const std::string_view Operation=Argc==5?Argv[4]:"consume";
    if(Operation!="consume"&&Operation!="recover")return 2;
    const std::string_view Mode=Argv[1];std::uint64_t Twig=0,Seed=0;
    if((Mode!="manual"&&Mode!="random")||!Number(Argv[2],Twig)||!Number(Argv[3],Seed)||
       Twig<100||Twig>199||!Seed||Seed>1000000000)return 2;
    MemberStack Twigs{1,20,1,70,100},Fiber{1,21,1,71,10};
    std::array<ItemHistory,112> Archive{};
    for(std::size_t I=0;I<100;++I){
        Twigs.Members[I]={{100+I,1000+I},I==0,I==1};
        Archive[I]={1,1000+I,100+I,70,1+I,3000+I,4000+I,9,HistoryKind::Gathered};
        Archive[I].Facts={KnownMass|KnownLength|KnownMoisture|KnownCondition,10+I,180+I*2,90000+I*1700,990000-I*2000};
    }
    for(std::size_t I=0;I<10;++I){
        Fiber.Members[I]={{200+I,2000+I}};
        Archive[100+I]={1,2000+I,200+I,71,101+I,5000+I,6000+I,9,HistoryKind::Gathered};
        Archive[100+I].Facts={KnownMass|KnownLength,5+I,400+I*50,0,0};
    }
    auto Selected=Mode=="manual"?PickMembers(Twigs,{&Twig,1},true):RandomMembers(Twigs,1,Seed,true);
    RecipeSpec Basket{1,50,80,2,{{{70,1},{71,2}}}};
    std::array<CraftStackInput,2> Inputs{{{&Twigs,Selected,true},{&Fiber,RandomMembers(Fiber,2,Seed,true),true}}};
    CraftStackAccess Access{true,true,true,true,true};
    const auto Made=PlanIndividualRecipe(Basket,{1,900,800,111,999,9},Inputs,{Archive.data(),110},Access);
    if(Made.Status!=PackResult::Ready)return 3;
    Archive[110]=Made.History;
    MemberStack BasketStack{1,22,1,80,1};BasketStack.Members[0]={{800,900}};
    const std::uint64_t BasketId=800;
    const std::array<CraftStackInput,1> Next{{{&BasketStack,PickMembers(BasketStack,{&BasketId,1},true),true}}};
    // Second-generation use of the actual basket in a larger storage assembly.
    RecipeSpec Shelf{1,51,81,1,{{{80,1}}}};
    ItemHistory Final;std::size_t ArchiveCount=111;
    if(Operation=="consume"){
        const auto Finished=PlanIndividualRecipe(Shelf,{1,901,801,112,1000,9},Next,{Archive.data(),111},Access);
        if(Finished.Status!=PackResult::Ready)return 3;
        Final=Finished.History;
    }else{
        InstalledSet Furniture{1,801,1};
        const auto Installed=InstallMember(BasketStack,Furniture,Next[0].Selection,Made.History,
            {1,801,1,1,1,901,112,1000,9},{true,true,true,true});
        if(Installed.Status!=PackResult::Ready)return 3;
        const auto Removed=RemoveMember(Installed.Stack,Installed.Assembly,Installed.Event,
            {1,801,2,2,1,902,113,1000,9},{true,true,true,true});
        if(Removed.Status!=PackResult::Ready||Removed.Stack.Members[0].Ref.Item!=800)return 3;
        Archive[111]=Installed.Event;ArchiveCount=112;Final=Removed.Event;
    }
    const auto Timeline=TraceHistory(Final,{Archive.data(),ArchiveCount},true);
    if(Timeline.Status!=HistoryStatus::Complete)return 3;
    std::cout<<"{\"twigCount\":"<<Made.Remaining[0].Count<<",\"fiberCount\":"<<Made.Remaining[1].Count
        <<",\"operation\":\""<<Operation<<"\""<<",\"seed\":"<<Seed<<",\"selected\":"<<Selected.Items[0].Item<<",\"catalog\":[";
    for(std::size_t I=0;I<110;++I){if(I)std::cout<<',';Show(Archive[I]);}
    std::cout<<"],\"basket\":";Show(Made.History);std::cout<<",\"assembly\":";Show(Final);
    std::cout<<",\"timeline\":[";
    for(std::size_t I=0;I<Timeline.Events.size();++I){if(I)std::cout<<',';Show(Timeline.Events[I]);}
    std::cout<<"]}\n";
}
