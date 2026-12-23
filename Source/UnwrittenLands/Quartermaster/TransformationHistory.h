#pragma once
#include "IndividualHistory.h"
#include "PackTransformation.h"
namespace Quartermaster
{
struct OutputHistorySpec{
    std::uint64_t Item=0,History=0,Material=0;
    HistoryFacts Observed{};
};
struct TransformationHistoryOrder{
    std::uint64_t World=0,Recipe=0,Sequence=0,Place=0,Actor=0;
};
struct TransformationHistoryPlan{
    bool Ready=false;
    std::size_t Count=0;
    std::array<ItemHistory,8> Events{};
};
// Bind actual physical source replacement, not arbitrary output names, to a
// shared ancestor. The authoritative owner separately verifies material
// composition and commits the graph, claims and immutable events together.
inline TransformationHistoryPlan BindTransformationHistory(const PackGraph& Before,const PackGraph& After,
    const PackTransform& Transform,const ItemHistory& Source,const TransformationHistoryOrder& R,
    std::span<const OutputHistorySpec> Outputs,bool ReceiptAuthorized,bool FreshHistoryIds)
{
    if(!ReceiptAuthorized||!FreshHistoryIds||!ValidItemHistory(Source)||Source.World!=Before.World||
       R.World!=Before.World||Source.Item!=Transform.Source||R.Sequence<=Source.Sequence||!R.Recipe||
       !R.Place||!R.Actor||Outputs.size()!=Transform.Count||!Transform.Count||Transform.Count>Transform.Outputs.size())return {};
    const auto Recomputed=PlanPackTransform(Before,Transform,{true,true,true,true});
    if(Recomputed.Status!=PackResult::Ready||Recomputed.Graph!=After)return {};
    TransformationHistoryPlan P;P.Count=Outputs.size();
    for(std::size_t I=0;I<Outputs.size();++I){
        const auto& S=Outputs[I];const auto& N=Transform.Outputs[I];
        if(S.Item!=N.Id||!S.History||S.History==Source.History||!S.Material||!ValidHistoryFacts(S.Observed))return {};
        for(std::size_t J=0;J<I;++J)if(Outputs[J].History==S.History)return {};
        auto Facts=S.Observed;
        if((Facts.Known&KnownMass)&&Facts.MassGrams!=static_cast<std::uint64_t>(N.Shell.MassGrams))return {};
        Facts.Known|=KnownMass;Facts.MassGrams=static_cast<std::uint64_t>(N.Shell.MassGrams);
        if((Facts.Known&KnownLength)&&Facts.LengthMm>static_cast<std::uint64_t>(*std::max_element(N.Shell.EnvelopeMm.begin(),N.Shell.EnvelopeMm.end())))return {};
        auto& E=P.Events[I];
        E={R.World,S.History,S.Item,S.Material,R.Sequence,R.Place,0,R.Actor,HistoryKind::Crafted,1};
        E.Parents[0]={Source.Item,Source.History};E.Facts=Facts;E.Context=R.Recipe;
        if(!ValidItemHistory(E))return {};
    }
    P.Ready=true;return P;
}
// Scalable resolver for a large world. It requests only the exact ancestor
// records from the owner's indexed archive, not every item on the server.
// Missing/bounded results are explicit; authorization is supplied per lookup
// by the owner and never inferred from the requesting player.
struct ResolvedHistory{
    HistoryStatus Status=HistoryStatus::Missing;
    ItemHistory Event{};
};
template<class Resolver>
HistoryTrace TraceHistoryResolved(const ItemHistory& Root,Resolver Lookup,bool Authorized,std::size_t Budget=MaxHistoryTrace)
{
    const auto Refuse=[](HistoryStatus S){HistoryTrace R;R.Status=S;return R;};
    if(!Authorized)return Refuse(HistoryStatus::Denied);
    if(!ValidItemHistory(Root)||!Budget||Budget>MaxHistoryTrace)return Refuse(HistoryStatus::Invalid);
    HistoryTrace Out;Out.Events.reserve(Budget);Out.Events.push_back(Root);
    for(std::size_t I=0;I<Out.Events.size();++I){
        const auto H=Out.Events[I];
        for(std::size_t J=0;J<H.Count;++J){
            const auto Ref=H.Parents[J];
            const auto Existing=std::find_if(Out.Events.begin(),Out.Events.end(),[&](const auto& E){return E.History==Ref.History;});
            if(Existing!=Out.Events.end()){
                if(Existing->Item!=Ref.Item||Existing->Sequence>=H.Sequence)return Refuse(HistoryStatus::Invalid);
                continue;
            }
            if(Out.Events.size()>=Budget)return Refuse(HistoryStatus::Limit);
            const auto Read=Lookup(Root.World,Ref);
            if(Read.Status!=HistoryStatus::Complete)return Refuse(Read.Status);
            const auto& E=Read.Event;
            if(!ValidItemHistory(E)||E.World!=Root.World||E.Item!=Ref.Item||E.History!=Ref.History||E.Sequence>=H.Sequence)
                return Refuse(HistoryStatus::Invalid);
            Out.Events.push_back(E);
        }
    }
    std::sort(Out.Events.begin(),Out.Events.end(),[](const auto& A,const auto& B){
        return A.Sequence<B.Sequence||(A.Sequence==B.Sequence&&A.History<B.History);
    });
    Out.Status=HistoryStatus::Complete;return Out;
}
}
