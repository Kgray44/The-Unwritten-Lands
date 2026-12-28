#pragma once
#include "IndividualRecipe.h"
namespace Artisan
{
struct IndividualRecipeReceipt{
    std::uint64_t World=0,Transaction=0,Recipe=0;
    std::size_t Count=0;
    std::array<Quartermaster::MemberSelection,MaxRecipeStacks> Used{};
    std::array<Quartermaster::MemberStack,MaxRecipeStacks> Remaining{};
    Quartermaster::ItemHistory Output{};
};
inline bool ValidIndividualRecipeReceipt(const IndividualRecipeReceipt& R){
    using namespace Quartermaster;
    if(!R.World||!R.Transaction||!R.Recipe||!R.Count||R.Count>MaxRecipeStacks||
       !ValidItemHistory(R.Output)||R.Output.World!=R.World||R.Output.Context!=R.Recipe||R.Output.Kind!=HistoryKind::Crafted)return false;
    std::size_t Inputs=0;
    for(std::size_t I=0;I<R.Count;++I){
        const auto& S=R.Used[I];const auto& G=R.Remaining[I];
        if(!ValidMemberSelection(S)||!ValidMemberStack(G)||S.World!=R.World||G.World!=R.World||
           S.Stack!=G.Id||S.Material!=G.Material||S.Revision==UINT64_MAX||G.Revision!=S.Revision+1||
           S.Count>R.Output.Count-Inputs)return false;
        for(std::size_t J=0;J<I;++J)if(R.Used[J].Stack==S.Stack)return false;
        for(std::size_t J=0;J<S.Count;++J){
            const auto Ref=S.Items[J];if(R.Output.Parents[Inputs++]!=Ref)return false;
            for(std::size_t K=0;K<R.Count;++K)
                for(std::size_t L=0;L<R.Remaining[K].Count&&L<MaxStackMembers;++L)
                    if(R.Remaining[K].Members[L].Ref.Item==Ref.Item||R.Remaining[K].Members[L].Ref.History==Ref.History)return false;
        }
        for(std::size_t J=0;J<G.Count;++J){
            const auto M=G.Members[J].Ref;
            if(M.Item==R.Output.Item||M.History==R.Output.History)return false;
            for(std::size_t K=0;K<I;++K)
                for(std::size_t L=0;L<R.Remaining[K].Count;++L)
                    if(R.Remaining[K].Members[L].Ref.Item==M.Item||R.Remaining[K].Members[L].Ref.History==M.History)return false;
        }
    }
    return Inputs==R.Output.Count;
}
inline IndividualRecipeReceipt MakeIndividualRecipeReceipt(const IndividualRecipePlan& Plan,const RecipeSpec& Recipe,
    std::span<const CraftStackInput> Inputs,std::uint64_t Transaction,bool OwnerAuthorized){
    using namespace Quartermaster;
    auto Result=std::make_unique<IndividualRecipeReceipt>();
    auto& R=*Result;
    const auto Build=[&]()->bool
    {
        if(!OwnerAuthorized||Plan.Status!=PackResult::Ready||Inputs.size()!=Plan.Count||Inputs.size()>MaxRecipeStacks)return false;
        R.World=Recipe.World;R.Transaction=Transaction;R.Recipe=Recipe.Recipe;R.Count=Inputs.size();R.Output=Plan.History;
        for(std::size_t I=0;I<R.Count;++I){
            if(!Inputs[I].Stack||!Inputs[I].LocalAllowed)return false;
            const auto Outcome=ConsumeMembers(*Inputs[I].Stack,Inputs[I].Selection,true);
            if(Outcome.Status!=PackResult::Ready||Outcome.Remaining!=Plan.Remaining[I])return false;
            R.Used[I]=Outcome.Used;R.Remaining[I]=Outcome.Remaining;
        }
        return ValidIndividualRecipeReceipt(R);
    };
    if(!Build())Result=std::make_unique<IndividualRecipeReceipt>();
    return *Result;
}
// Compact *current transaction* image, proportional to participating stacks.
// Immutable output history stays archived; old snapshots need not be retained.
inline std::vector<std::uint8_t> EncodeIndividualRecipeReceipt(const IndividualRecipeReceipt& R){
    using namespace Quartermaster;
    if(!ValidIndividualRecipeReceipt(R))return {};
    std::vector<std::uint8_t> B;B.reserve(36+R.Count*(MemberSelectionBytes+MemberStackBytes)+ItemHistoryBytes);
    const auto Put=[&](std::uint64_t V,unsigned N=8){for(unsigned I=0;I<N;++I)B.push_back(static_cast<std::uint8_t>(V>>(8*I)));};
    Put(0x31524341,4);Put(R.World);Put(R.Transaction);Put(R.Recipe);Put(R.Count);
    for(std::size_t I=0;I<R.Count;++I){
        const auto Selection=EncodeMemberSelection(R.Used[I]);const auto Stack=EncodeMemberStack(R.Remaining[I]);
        B.insert(B.end(),Selection.begin(),Selection.end());B.insert(B.end(),Stack.begin(),Stack.end());
    }
    const auto Event=EncodeItemHistory(R.Output);B.insert(B.end(),Event.begin(),Event.end());return B;
}
inline bool DecodeIndividualRecipeReceipt(std::span<const std::uint8_t> B,std::uint64_t World,IndividualRecipeReceipt& Out){
    using namespace Quartermaster;
    if(!World||B.size()<36+ItemHistoryBytes)return false;
    RecordDetail::Reader Q{B};IndividualRecipeReceipt R;
    if(Q.Get(4)!=0x31524341||Q.Get()!=World)return false;
    R.World=World;R.Transaction=Q.Get();R.Recipe=Q.Get();const auto N=Q.Get();
    if(!N||N>MaxRecipeStacks||B.size()!=36+N*(MemberSelectionBytes+MemberStackBytes)+ItemHistoryBytes)return false;
    R.Count=static_cast<std::size_t>(N);
    for(std::size_t I=0;I<R.Count;++I){
        if(!DecodeMemberSelection(B.subspan(Q.At,MemberSelectionBytes),World,R.Used[I]))return false;
        Q.At+=MemberSelectionBytes;
        if(!DecodeMemberStack(B.subspan(Q.At,MemberStackBytes),World,R.Remaining[I]))return false;
        Q.At+=MemberStackBytes;
    }
    if(!DecodeItemHistory(B.subspan(Q.At,ItemHistoryBytes),World,R.Output))return false;
    Q.At+=ItemHistoryBytes;
    if(!Q.Finish()||!ValidIndividualRecipeReceipt(R))return false;
    Out=R;return true;
}
}
