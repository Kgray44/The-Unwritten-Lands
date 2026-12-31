#pragma once
#include "../Quartermaster/IndividualHistory.h"
#include <memory>
namespace Artisan
{
constexpr std::size_t MaxRecipeStacks=8;
struct RecipeRequirement{std::uint64_t Material=0;std::size_t Count=0;};
struct RecipeSpec{
    std::uint64_t World=0,Recipe=0,OutputMaterial=0;
    std::size_t Count=0;
    std::array<RecipeRequirement,MaxRecipeStacks> Inputs{};
};
struct CraftStackInput{
    const Quartermaster::MemberStack* Stack=nullptr;
    Quartermaster::MemberSelection Selection{};
    bool LocalAllowed=false;
};
struct CraftIdentity{std::uint64_t World=0,History=0,Item=0,Sequence=0,Place=0,Actor=0;};
struct CraftStackAccess{bool RecipeApproved=false,ToolReady=false,LocalSupported=false,OutputFresh=false,HistoryFresh=false;};
struct IndividualRecipePlan{
    Quartermaster::PackResult Status=Quartermaster::PackResult::Invalid;
    std::size_t Count=0;
    std::array<Quartermaster::MemberStack,MaxRecipeStacks> Remaining{};
    Quartermaster::ItemHistory History{};
};
// Actual source members are frozen before this proposal. The recipe owner
// supplies the approved recipe, fresh identities, verified archive and local
// permissions; the Core owner commits every member revision and output
// history together or neither. No stock or physical object is spawned.
inline IndividualRecipePlan PlanIndividualRecipe(const RecipeSpec& R,CraftIdentity I,
    std::span<const CraftStackInput> Inputs,std::span<const Quartermaster::ItemHistory> Archive,CraftStackAccess A)
{
    using namespace Quartermaster;
    // This aggregate contains eight full MemberStacks. A by-value refusal
    // at each branch can reserve multiple large temporaries simultaneously
    // in unoptimized builds. Build once on the heap and return only once.
    auto Result=std::make_unique<IndividualRecipePlan>();
    auto& P=*Result;
    const auto Build=[&]()->PackResult
    {
        if(!A.RecipeApproved||!A.ToolReady||!A.LocalSupported||!A.OutputFresh||!A.HistoryFresh)return PackResult::Denied;
        if(!R.World||R.World!=I.World||!R.Recipe||!R.OutputMaterial||!R.Count||R.Count>R.Inputs.size()||
           Inputs.empty()||Inputs.size()>MaxRecipeStacks||Archive.size()>4096||!I.Item||!I.History)return PackResult::Invalid;
        for(const auto& H:Archive)if(H.World==I.World&&(H.Item==I.Item||H.History==I.History))return PackResult::Invalid;
        std::size_t Total=0;
        for(std::size_t J=0;J<R.Count;++J){
            const auto Q=R.Inputs[J];if(!Q.Material||!Q.Count||Q.Count>MaxHistoryInputs-Total)return PackResult::Invalid;
            Total+=Q.Count;
            for(std::size_t K=0;K<J;++K)if(R.Inputs[K].Material==Q.Material)return PackResult::Invalid;
        }
        std::array<std::size_t,MaxRecipeStacks> Counts{};
        P.Count=Inputs.size();
        ItemHistory H{I.World,I.History,I.Item,R.OutputMaterial,I.Sequence,I.Place,0,I.Actor,HistoryKind::Crafted};
        H.Context=R.Recipe;
        for(std::size_t J=0;J<Inputs.size();++J){
            const auto& Input=Inputs[J];if(!Input.Stack||!Input.LocalAllowed)return PackResult::Denied;
            if(Input.Stack->World!=I.World||!ValidMemberStack(*Input.Stack))return PackResult::Invalid;
            for(std::size_t K=0;K<J;++K)if(Inputs[K].Stack->Id==Input.Stack->Id)return PackResult::Invalid;
            std::size_t Q=0;
            while(Q<R.Count&&R.Inputs[Q].Material!=Input.Stack->Material)++Q;
            if(Q==R.Count||Input.Selection.Count>R.Inputs[Q].Count-Counts[Q])return PackResult::Invalid;
            const auto Selection=ConsumeMembers(*Input.Stack,Input.Selection,true);
            if(Selection.Status!=PackResult::Ready)return Selection.Status;
            P.Remaining[J]=Selection.Remaining;Counts[Q]+=Selection.Used.Count;
            for(std::size_t K=0;K<Selection.Used.Count;++K){
                const auto Ref=Selection.Used.Items[K];
                const ItemHistory* Parent=nullptr;
                for(const auto& Candidate:Archive)if(Candidate.History==Ref.History){
                    if(Parent)return PackResult::Invalid;
                    Parent=&Candidate;
                }
                if(!Parent||Parent->World!=I.World||Parent->Item!=Ref.Item||Parent->Material!=Input.Stack->Material||
                   !ValidItemHistory(*Parent))return PackResult::Invalid;
                // The exact stack revision is necessary but not sufficient:
                // a recovered shelf image can predate a committed transfer,
                // installation or destructive craft recorded in the archive.
                // Only a current loose terminal event may be consumed. A
                // Removed event is deliberately eligible after retrieval.
                if(Parent->Kind==HistoryKind::Installed)return PackResult::Stale;
                for(const auto& Later:Archive){
                    if(Later.World!=I.World||&Later==Parent)continue;
                    if(Later.Count>Later.Parents.size())return PackResult::Invalid;
                    if(Later.Item==Ref.Item&&Later.Sequence>=Parent->Sequence)return PackResult::Stale;
                    for(std::size_t L=0;L<Later.Count;++L){
                        const auto Edge=Later.Parents[L];
                        if(Edge.History!=Ref.History)continue;
                        if(Edge.Item!=Ref.Item||!ValidItemHistory(Later)||
                           Later.Sequence<=Parent->Sequence)return PackResult::Invalid;
                        return PackResult::Stale;
                    }
                }
                H.Parents[H.Count++]=Ref;
            }
        }
        for(std::size_t J=0;J<R.Count;++J)if(Counts[J]!=R.Inputs[J].Count)return PackResult::Invalid;
        if(H.Count!=Total||!ValidItemHistory(H)||TraceOrigins(H,Archive,true).Status!=HistoryStatus::Complete)return PackResult::Invalid;
        P.History=H;return PackResult::Ready;
    };
    const auto Status=Build();
    // All failures preserve the original completely empty refusal payload.
    if(Status!=PackResult::Ready)Result=std::make_unique<IndividualRecipePlan>();
    Result->Status=Status;
    return *Result;
}
}
