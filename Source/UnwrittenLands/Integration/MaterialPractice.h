#pragma once
#include "../Artisan/IndividualRecipe.h"

// Local bounded practice state for the temporary native test scene, not the
// persistent world inventory. Actual domain proposals are used unchanged.
struct FMaterialPracticeState
{
    Quartermaster::MemberStack Twigs{},Fiber{};
    std::array<Quartermaster::ItemHistory,128> Archive{};
    std::size_t Count=0;
    uint64 Selected=142,Seed=123,Next=0;
    Quartermaster::ItemHistory Latest{};
    FMaterialPracticeState(){ Reset(); }
    void Reset()
    {
        using namespace Quartermaster;
        Twigs={1,20,1,70,100};Fiber={1,21,1,71,10};Archive={};Count=110;Selected=142;Seed=123;Next=0;Latest={};
        for(std::size_t I=0;I<100;++I){
            Twigs.Members[I]={{100+I,1000+I},I==0,I==1};
            Archive[I]={1,1000+I,100+I,70,1+I,3000+I,4000+I,9,HistoryKind::Gathered};
            Archive[I].Facts={KnownMass|KnownLength|KnownMoisture|KnownCondition,10+I,180+I*2,90000+I*1700,990000-I*2000};
        }
        for(std::size_t I=0;I<10;++I){Fiber.Members[I]={{200+I,2000+I}};Archive[100+I]={1,2000+I,200+I,71,101+I,5000+I,6000+I,9,HistoryKind::Gathered};}
    }
    const Quartermaster::ItemHistory* Inspect() const
    {
        for(std::size_t I=0;I<Count;++I)if(Archive[I].Item==Selected)return &Archive[I];
        return nullptr;
    }
    void Step(int32 Direction)
    {
        if(!Twigs.Count)return;
        std::size_t I=0;while(I<Twigs.Count&&Twigs.Members[I].Ref.Item!=Selected)++I;
        I=I==Twigs.Count?0:(Direction<0?(I+Twigs.Count-1)%Twigs.Count:(I+1)%Twigs.Count);
        Selected=Twigs.Members[I].Ref.Item;
    }
    bool Craft(bool bRandom)
    {
        using namespace Quartermaster;using namespace Artisan;
        if(Count>=Archive.size()||!Twigs.Count||Fiber.Count<2)return false;
        const std::uint64_t Item=Selected;
        const auto Pick=bRandom?RandomMembers(Twigs,1,Seed,true):PickMembers(Twigs,{&Item,1},true);
        const RecipeSpec Recipe{1,50,80,2,{{{70,1},{71,2}}}};
        const std::array<CraftStackInput,2> Inputs{{{&Twigs,Pick,true},{&Fiber,RandomMembers(Fiber,2,Seed,true),true}}};
        const auto Result=PlanIndividualRecipe(Recipe,{1,900+Next,800+Next,111+Next,999,9},Inputs,{Archive.data(),Count},{true,true,true,true,true});
        if(Result.Status!=PackResult::Ready)return false;
        Twigs=Result.Remaining[0];Fiber=Result.Remaining[1];Latest=Result.History;Archive[Count++]=Latest;++Next;++Seed;
        if(Twigs.Count)Selected=Twigs.Members[0].Ref.Item;
        return true;
    }
};
