#pragma once
#include "FirstPaddle.h"
#include "../Quartermaster/TimberPattern.h"
namespace Artisan
{
// Bounded full-stem section observations. Branches and each separately
// authored source remain distinct Verdant identities. No LOD or seed query.
struct StemSection{std::int32_t AtMm=0,AreaMm2=0;bool operator==(const StemSection&)const=default;};
struct TreeSurvey
{
    std::uint64_t World=0,Member=0,Generation=0,Revision=0;
    std::int64_t DryGrams=0,MoisturePpm=0;
    std::size_t Count=0;
    std::array<StemSection,32> Stations{};
    bool Harvestable=false;
    bool operator==(const TreeSurvey&) const=default;
};
struct HarvestOrder
{
    std::uint64_t World=0,Member=0,Generation=0,Revision=0;
    std::int32_t CutHeightMm=0,HeadingDegrees=0,KerfMm=0;
    bool operator==(const HarvestOrder&)const=default;
};
struct FallEvidence
{
    bool Authorized=false,KnownSound=false,ToolContact=false,CorridorClear=false,HabitatClear=false,SupportsReleased=false;
};
enum class HarvestStatus : std::uint8_t{Ready,Denied,Blocked,Held,Stale,Invalid};
struct HarvestProposal
{
    HarvestStatus Status=HarvestStatus::Invalid;
    HarvestOrder Order{};
    std::int64_t StumpDry=0,TrunkDry=0,ChipsDry=0,StumpWater=0,TrunkWater=0,ChipsWater=0;
    std::uint64_t DetachedId=0;
    bool operator==(const HarvestProposal&)const=default;
};
inline bool ValidTree(const TreeSurvey& S)
{
    if(!S.World||!S.Member||!S.Generation||!S.Revision||S.DryGrams<=0||S.DryGrams>50000000||
       !Quartermaster::MoisturePpmValid(S.MoisturePpm)||S.Count<2||S.Count>S.Stations.size())return false;
    for(std::size_t I=0;I<S.Count;++I){
        const auto& V=S.Stations[I];
        if(V.AtMm<0||V.AtMm>20000||V.AreaMm2<=0||V.AreaMm2>1000000||
            (I?V.AtMm<=S.Stations[I-1].AtMm:V.AtMm!=0))return false;
    }
    for(std::size_t I=S.Count;I<S.Stations.size();++I)if(S.Stations[I]!=StemSection{})return false;
    return true;
}
// Cumulative doubled volume (mm^3). Linear area interpolation, integer
// quantization at requested section only; partition by cumulative boundaries.
inline std::int64_t StemVolume2(const TreeSurvey& S,std::int32_t X)
{
    std::int64_t V=0;
    for(std::size_t I=1;I<S.Count;++I){
        const auto A=S.Stations[I-1],B=S.Stations[I];
        const auto L=std::clamp(X-A.AtMm,0,B.AtMm-A.AtMm);
        const auto End=std::int64_t(A.AreaMm2)+(std::int64_t(B.AreaMm2-A.AreaMm2)*L)/(B.AtMm-A.AtMm);
        V+=std::int64_t(L)*(A.AreaMm2+End);
        if(X<=B.AtMm)break;
    }
    return V;
}
inline HarvestProposal PreviewHarvest(const TreeSurvey& S,const HarvestOrder& R,FallEvidence E)
{
    if(!E.Authorized||!S.Harvestable)return {HarvestStatus::Denied};
    if(!ValidTree(S)||R.HeadingDegrees<0||R.HeadingDegrees>=360||R.KerfMm<=0||R.KerfMm>100)return {};
    if(R.World!=S.World||R.Member!=S.Member||R.Generation!=S.Generation||R.Revision!=S.Revision)return {HarvestStatus::Stale};
    if(!E.KnownSound||!E.ToolContact||!E.CorridorClear||!E.HabitatClear||!E.SupportsReleased)return {HarvestStatus::Blocked};
    const auto End=S.Stations[S.Count-1].AtMm;
    if(R.CutHeightMm<1||R.CutHeightMm>=End-R.KerfMm)return {};
    const auto Total=StemVolume2(S,End),Stump=StemVolume2(S,R.CutHeightMm),BeforeTrunk=StemVolume2(S,R.CutHeightMm+R.KerfMm);
    if(Total<=0||Stump<=0||BeforeTrunk<Stump||BeforeTrunk>=Total)return {};
    const auto Water=(S.DryGrams*S.MoisturePpm+500000)/1000000;
    auto P=HarvestProposal{HarvestStatus::Ready,R};
    P.StumpDry=S.DryGrams*Stump/Total;P.TrunkDry=S.DryGrams*(Total-BeforeTrunk)/Total;
    P.ChipsDry=S.DryGrams-P.StumpDry-P.TrunkDry;
    P.StumpWater=Water*Stump/Total;P.TrunkWater=Water*(Total-BeforeTrunk)/Total;
    P.ChipsWater=Water-P.StumpWater-P.TrunkWater;
    if(P.StumpDry<=0||P.TrunkDry<=0)return {};
    return P;
}
struct SettledEvidence
{
    std::uint64_t NewId=0,SourceRevision=0;
    bool HostAcceptedUnique=false,SettledSupport=false,HeldByQualifiedRig=false;
};
// Host must recheck permission and corridor before simulated release,
// validate the exact detached ID and real support, then atomically persist
// the Verdant delta with Quartermaster custody. This is not a fall solver.
inline HarvestProposal AcceptFall(const TreeSurvey& S,const HarvestOrder& R,const HarvestProposal& Before,SettledEvidence E)
{
    auto Now=PreviewHarvest(S,R,{true,true,true,true,true,true});
    if(Now.Status!=HarvestStatus::Ready)return Now;
    if(Now!=Before||E.SourceRevision!=S.Revision||!E.NewId||E.NewId==S.Member||
       !E.HostAcceptedUnique||E.SettledSupport==E.HeldByQualifiedRig)return {};
    Now.DetachedId=E.NewId;
    if(E.HeldByQualifiedRig)Now.Status=HarvestStatus::Held;
    return Now;
}
}
