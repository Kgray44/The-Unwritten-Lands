#pragma once
#include "../Artisan/IndividualRecipe.h"
#include "../Quartermaster/HistoryCatalog.h"
#include <memory>

// Local bounded practice state for the temporary native test scene, not the
// persistent world inventory. Actual domain proposals are used unchanged.
struct FMaterialPracticeState
{
    Quartermaster::MemberStack Twigs{},Fiber{};
    std::array<Quartermaster::ItemHistory,128> Archive{};
    std::size_t Count=0,BasketFocus=0;
    std::uint64_t Selected=142,Seed=123,Next=0;
    Quartermaster::ItemHistory Latest{};
    std::array<bool,5> RandomModes{}, ManualFiberModes{};
    FMaterialPracticeState(){ Reset(); }
    void Reset()
    {
        using namespace Quartermaster;
        Twigs={1,20,1,70,100};Fiber={1,21,1,71,10};Archive={};Count=110;Selected=142;Seed=123;Next=0;Latest={};RandomModes={};ManualFiberModes={};BasketFocus=0;
        for(std::size_t I=0;I<100;++I){
            Twigs.Members[I]={{100+I,1000+I},I==0,I==1};
            Archive[I]={1,1000+I,100+I,70,1+I,3000+I,4000+I,9,HistoryKind::Gathered};
            Archive[I].Facts={KnownMass|KnownLength|KnownMoisture|KnownCondition,10+I,180+I*2,90000+I*1700,990000-I*2000};
        }
        for(std::size_t I=0;I<10;++I){Fiber.Members[I]={{200+I,2000+I}};Archive[100+I]={1,2000+I,200+I,71,101+I,5000+I,6000+I,9,HistoryKind::Gathered};}
    }
    enum class BrowseOrder : std::uint8_t { Identity,Driest,Longest,BestCondition };
    const Quartermaster::StackMember* MemberById(std::uint64_t Item) const
    {
        if(Twigs.Count>Twigs.Members.size())return nullptr;
        for(std::size_t I=0;I<Twigs.Count;++I)if(Twigs.Members[I].Ref.Item==Item)return &Twigs.Members[I];
        return nullptr;
    }
    const Quartermaster::StackMember* SelectedMember() const {return MemberById(Selected);}
    bool ChooseMember(std::uint64_t Item,bool OnlyAvailable)
    {
        if(!Quartermaster::ValidMemberStack(Twigs)||Count>Archive.size())return false;
        const auto* M=MemberById(Item);
        if(!M||!HistoryFor(M->Ref)||(OnlyAvailable&&(M->Protected||M->Reserved)))return false;
        Selected=Item;return true;
    }
    bool AvailableRecordedMember(const Quartermaster::MemberStack& Stack,Quartermaster::ItemRef Ref) const
    {
        using namespace Quartermaster;
        if(Count>Archive.size()||!ValidRef(Ref)||!ValidMemberStack(Stack)||Stack.World!=Twigs.World)return false;
        const auto* H=HistoryFor(Ref);
        if(!H||!ValidItemHistory(*H)||H->World!=Stack.World||H->Material!=Stack.Material)return false;
        return std::any_of(Stack.Members.begin(),Stack.Members.begin()+Stack.Count,[&](const auto& M){
            return M.Ref==Ref&&!M.Protected&&!M.Reserved;
        });
    }
    bool ChooseRecordedTwig(Quartermaster::ItemRef Ref)
    {
        if(!AvailableRecordedMember(Twigs,Ref))return false;
        return ChooseMember(Ref.Item,true);
    }
    bool CanChooseRecordedFiber(Quartermaster::ItemRef Ref) const
    {
        return AvailableRecordedMember(Fiber,Ref);
    }
    const Quartermaster::ItemHistory* HistoryFor(Quartermaster::ItemRef Ref) const
    {
        for(std::size_t I=0;I<Count;++I)if(Archive[I].Item==Ref.Item&&Archive[I].History==Ref.History)return &Archive[I];
        return nullptr;
    }
    const Quartermaster::ItemHistory* Inspect() const
    {
        const auto* Member=SelectedMember();return Member?HistoryFor(Member->Ref):nullptr;
    }
    std::vector<std::uint64_t> Browse(BrowseOrder Order,bool OnlyAvailable) const
    {
        using namespace Quartermaster;
        if(!ValidMemberStack(Twigs)||Count>Archive.size())return {};
        struct Entry{std::uint64_t Item=0,Value=0;bool Known=false;};
        std::vector<Entry> Entries;
        for(std::size_t I=0;I<Twigs.Count;++I){
            const auto& M=Twigs.Members[I];if(OnlyAvailable&&(M.Reserved||M.Protected))continue;
            const auto* H=HistoryFor(M.Ref);if(!H)return {};
            Entry E{M.Ref.Item,0,true};
            if(Order==BrowseOrder::Driest){E.Known=(H->Facts.Known&KnownMoisture)!=0;E.Value=H->Facts.MoisturePpm;}
            else if(Order==BrowseOrder::Longest){E.Known=(H->Facts.Known&KnownLength)!=0;E.Value=H->Facts.LengthMm;}
            else if(Order==BrowseOrder::BestCondition){E.Known=(H->Facts.Known&KnownCondition)!=0;E.Value=H->Facts.ConditionPpm;}
            Entries.push_back(E);
        }
        std::sort(Entries.begin(),Entries.end(),[&](const Entry& A,const Entry& B){
            if(A.Known!=B.Known)return A.Known;
            if(A.Known&&A.Value!=B.Value)return Order==BrowseOrder::Driest?A.Value<B.Value:A.Value>B.Value;
            return A.Item<B.Item;
        });
        std::vector<std::uint64_t> Items;Items.reserve(Entries.size());for(const auto& E:Entries)Items.push_back(E.Item);return Items;
    }
    struct StockPage {std::size_t Page=0,Pages=0;std::vector<std::uint64_t> Items;};
    StockPage BrowsePage(BrowseOrder Order,bool OnlyAvailable,std::size_t Page) const
    {
        constexpr std::size_t Size=8;
        const auto IDs=Browse(Order,OnlyAvailable);StockPage View;
        View.Pages=(IDs.size()+Size-1)/Size;if(!View.Pages)return View;
        View.Page=std::min(Page,View.Pages-1);
        const auto B=View.Page*Size,E=std::min(B+Size,IDs.size());
        View.Items.assign(IDs.begin()+B,IDs.begin()+E);
        return View;
    }
    void StepOrdered(std::int32_t Direction,BrowseOrder Order,bool OnlyAvailable)
    {
        const auto IDs=Browse(Order,OnlyAvailable);if(IDs.empty())return;
        const auto It=std::find(IDs.begin(),IDs.end(),Selected);
        if(It==IDs.end()){Selected=Direction<0?IDs.back():IDs.front();return;}
        const auto I=static_cast<std::size_t>(It-IDs.begin());
        Selected=IDs[Direction<0?(I+IDs.size()-1)%IDs.size():(I+1)%IDs.size()];
    }
    void Step(std::int32_t Direction)
    {
        if(!Twigs.Count)return;
        std::size_t I=0;while(I<Twigs.Count&&Twigs.Members[I].Ref.Item!=Selected)++I;
        I=I==Twigs.Count?0:(Direction<0?(I+Twigs.Count-1)%Twigs.Count:(I+1)%Twigs.Count);
        Selected=Twigs.Members[I].Ref.Item;
    }
    Quartermaster::CatalogPage HistoryCatalog(Quartermaster::CatalogQuery Query,bool Visible) const
    {
        using namespace Quartermaster;
        if(!Visible){CatalogPage R;R.Status=HistoryStatus::Denied;return R;}
        if(Count>Archive.size())return {};
        const std::array<const MemberStack*,2> Stock{&Twigs,&Fiber};
        return QueryHistoryCatalog(Twigs.World,{Archive.data(),Count},Stock,Query,true);
    }
    // Includes exactly the gathered members already consumed by this journal.
    // No inferred or anonymous stack count can produce a history row.
    std::vector<std::uint64_t> ConsumedOrigins() const
    {
        using namespace Quartermaster;
        if(Count>Archive.size()||Count<110||!ValidMemberStack(Twigs)||!ValidMemberStack(Fiber))return {};
        std::vector<std::uint64_t> Used;
        for(std::size_t I=0;I<110;++I){
            const auto& H=Archive[I];if(!ValidItemHistory(H)||H.Kind!=HistoryKind::Gathered)return {};
            const auto Live=[&](const MemberStack& S){return std::any_of(S.Members.begin(),S.Members.begin()+S.Count,[&](const auto& M){return M.Ref==ItemRef{H.Item,H.History};});};
            if(Live(Twigs)||Live(Fiber))continue;
            const auto Trace=TraceDescendants(H.World,{H.Item,H.History},{Archive.data(),Count},true);
            if(Trace.Status!=HistoryStatus::Complete||Trace.Events.size()<2)return {};
            Used.push_back(H.Item);
        }
        return Used;
    }
    Quartermaster::HistoryTrace TraceSource(std::uint64_t Item) const
    {
        using namespace Quartermaster;
        if(Count>Archive.size()||Count<110)return {};
        for(std::size_t I=0;I<110;++I){const auto& H=Archive[I];if(H.Item==Item&&H.Kind==HistoryKind::Gathered)return TraceDescendants(H.World,{H.Item,H.History},{Archive.data(),Count},true);}
        return {HistoryStatus::Missing,{}};
    }
    const Quartermaster::ItemHistory* InspectBasket() const
    {
        return Next&&BasketFocus<Next?&Archive[110+BasketFocus]:nullptr;
    }
    void StepBasket(std::int32_t Direction)
    {
        if(Next)BasketFocus=std::size_t(Direction<0?(BasketFocus+Next-1)%Next:(BasketFocus+1)%Next);
    }
    // Only the local game host can establish that the physical station is
    // present, within reach and clear. A rejected request changes no stock.
    bool CraftAtFieldBench(bool BenchAuthorized,bool Random,std::array<std::uint64_t,2> Fibers={})
    {
        return BenchAuthorized&&Craft(Random,Fibers);
    }
    bool Craft(bool bRandom,std::array<std::uint64_t,2> Fibers={})
    {
        using namespace Quartermaster;using namespace Artisan;
        if(Next>=RandomModes.size()||Count>=Archive.size()||!Twigs.Count||Fiber.Count<2)return false;
        const std::uint64_t Item=Selected;
        const auto Pick=bRandom?RandomMembers(Twigs,1,Seed,true):PickMembers(Twigs,{&Item,1},true);
        const RecipeSpec Recipe{1,50,80,2,{{{70,1},{71,2}}}};
        const bool Manual=Fibers[0]!=0||Fibers[1]!=0;
        const auto FiberPick=Manual?PickMembers(Fiber,Fibers,true):RandomMembers(Fiber,2,Seed,true);
        const std::array<CraftStackInput,2> Inputs{{{&Twigs,Pick,true},{&Fiber,FiberPick,true}}};
        const auto Result=PlanIndividualRecipe(Recipe,{1,900+Next,800+Next,111+Next,999,9},Inputs,{Archive.data(),Count},{true,true,true,true,true});
        if(Result.Status!=PackResult::Ready)return false;
        Twigs=Result.Remaining[0];Fiber=Result.Remaining[1];Latest=Result.History;Archive[Count++]=Latest;RandomModes[Next]=bRandom;ManualFiberModes[Next]=Manual;BasketFocus=std::size_t(Next);++Next;++Seed;
        if(Twigs.Count){const auto Eligible=Browse(BrowseOrder::Identity,true);Selected=Eligible.empty()?Twigs.Members[0].Ref.Item:Eligible.front();}
        return true;
    }
    // Bounded exercise journal. Store exact output events, never raw C++ memory.
    // Restore only by replaying the authorized recipe from the versioned sample
    // stock and comparing every original input and output event. No world saves.
    std::vector<std::uint8_t> Encode() const
    {
        using namespace Quartermaster;
        if(Next>RandomModes.size()||Count!=110+Next)return {};
        std::vector<std::uint8_t> B;
        const auto Put=[&](std::uint64_t V,unsigned N=8){for(unsigned I=0;I<N;++I)B.push_back(static_cast<std::uint8_t>(V>>(8*I)));};
        Put(0x32504d46,4);Put(Next,1);Put(Selected);
        for(std::size_t I=0;I<Next;++I){
            Put((RandomModes[I]?1u:0u)|(ManualFiberModes[I]?2u:0u),1);const auto Event=EncodeItemHistory(Archive[110+I]);
            B.insert(B.end(),Event.begin(),Event.end());
        }
        auto Check=std::make_unique<FMaterialPracticeState>();
        if(!Decode(B,*Check)||Check->Twigs!=Twigs||Check->Fiber!=Fiber||Check->Archive!=Archive||Check->Latest!=Latest||Check->Seed!=Seed||Check->RandomModes!=RandomModes||Check->ManualFiberModes!=ManualFiberModes)return {};
        return B;
    }
    static bool Decode(std::span<const std::uint8_t> B,FMaterialPracticeState& Out)
    {
        using namespace Quartermaster;
        if(B.size()<13)return false;
        RecordDetail::Reader R{B};const auto Version=R.Get(4);if(Version!=0x31504d46&&Version!=0x32504d46)return false;
        const auto N=R.Get(1),Picked=R.Get();
        auto Fresh=std::make_unique<FMaterialPracticeState>();
        if(N>Fresh->RandomModes.size()||B.size()!=13+N*(1+ItemHistoryBytes))return false;
        for(std::size_t I=0;I<N;++I){
            const auto Mode=R.Get(1);ItemHistory Saved;
            if(Mode>(Version==0x31504d46?1u:3u)||!DecodeItemHistory(B.subspan(R.At,ItemHistoryBytes),1,Saved)||Saved.Count!=3)return false;
            R.At+=ItemHistoryBytes;
            Fresh->Selected=Saved.Parents[0].Item;
            const std::array<std::uint64_t,2> Fibers=(Mode&2)?std::array<std::uint64_t,2>{Saved.Parents[1].Item,Saved.Parents[2].Item}:std::array<std::uint64_t,2>{};
            if(!Fresh->Craft((Mode&1)!=0,Fibers)||Fresh->Latest!=Saved)return false;
        }
        if(!R.Finish()||std::none_of(Fresh->Twigs.Members.begin(),Fresh->Twigs.Members.begin()+Fresh->Twigs.Count,
            [&](const auto& M){return M.Ref.Item==Picked;}))return false;
        Fresh->Selected=Picked;Out=std::move(*Fresh);return true;
    }
};
