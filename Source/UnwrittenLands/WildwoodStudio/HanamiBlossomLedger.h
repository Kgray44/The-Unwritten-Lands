#pragma once
#include "HanamiContinuity.h"
#include <map>
#include <tuple>
namespace Unwritten::Hanami
{
// Finite physical blossom stock and handoff to the existing Zephyr owner.
// Counts are physical detached petals, not visual particles or inventory.
// The caller supplies actual authored source counts and actual source points;
// this contract cannot invent a petal appearance or a branch location.
struct CohortKey
{
    std::uint64_t Tree=0;std::uint32_t Season=0;
    bool operator<(const CohortKey& b)const{return std::tie(Tree,Season)<std::tie(b.Tree,b.Season);}
};
struct CrownStock
{
    unsigned Initial=0,Remaining=0,Released=0;
    std::uint64_t SourceIdentity=0,AppearanceIdentity=0;bool Active=true;
};
enum class ContactStage:unsigned char {Air,Ground,Afloat,Retired};
struct ContactRecord {CohortKey Owner{};unsigned Count=0;ContactStage Stage=ContactStage::Air;std::uint64_t LastOwnerSequence=0;};
struct PhysicalSource
{
    std::uint64_t AppearanceIdentity=0,GeometryIdentity=0;
    std::uint32_t Count=0;
    bool LicensedExact=false,ActualPetalSurface=false,ActualPhysicalCount=false,ActualBranchPoint=false,ActualInheritedVelocity=false;
    bool Ready()const{return AppearanceIdentity&&GeometryIdentity&&Count&&LicensedExact&&ActualPetalSurface&&ActualPhysicalCount&&ActualBranchPoint&&ActualInheritedVelocity;}
};
class BlossomLedger
{
    std::map<CohortKey,CrownStock> Crowns;
    std::map<std::uint64_t,ContactRecord> Contacts;
    std::uint64_t Capacity=0,Released=0;
    static constexpr unsigned MaxCohorts=4096;
    static constexpr unsigned MaxEvents=65536;
public:
    // Authoritative season owner calls once for the same stable world tree;
    // loading, moving, or registering a render tile never adds new reserve.
    bool Admit(CohortKey Key,const PhysicalSource& Source)
    {
        if(!Key.Tree||!Key.Season||!Source.Ready())return false;
        const auto Existing=Crowns.find(Key);
        if(Existing!=Crowns.end())return Existing->second.SourceIdentity==Source.GeometryIdentity&&Existing->second.AppearanceIdentity==Source.AppearanceIdentity&&Existing->second.Initial==Source.Count;
        if(Crowns.size()>=MaxCohorts)return false;
        Crowns.emplace(Key,CrownStock{Source.Count,Source.Count,0,Source.GeometryIdentity,Source.AppearanceIdentity,true});Capacity+=Source.Count;return true;
    }
    // Existing owner supplies the same persisted world/recipe identities.
    // A first observed cohort may be admitted, but an additional cohort for
    // this tree needs the earlier owner observation and a true new stock
    // admission. A fixed spring or renderer restart cannot add another one.
    bool AdmitObserved(CohortKey Key,const PhysicalSource& Source,const OwnerBloomObservation& Next,
        const OwnerBloomObservation* Previous,bool ActualNewPhysicalStock,
        std::uint64_t World,std::uint64_t Recipe)
    {
        if(!Valid(Next)||!Next.PhysicalCohortPresent||Next.World!=World||Next.Recipe!=Recipe||Next.Season!=Key.Season)return false;
        if(Stock(Key))return Admit(Key,Source);
        const auto I=Crowns.lower_bound(CohortKey{Key.Tree,0});
        if(I!=Crowns.end()&&I->first.Tree==Key.Tree)
        {
            auto Latest=I;
            for(auto J=I;J!=Crowns.end()&&J->first.Tree==Key.Tree;++J)Latest=J;
            if(!Previous||Previous->Season!=Latest->first.Season||!Latest->second.Active||
               !CanAdmitNextSeason(*Previous,Next,ActualNewPhysicalStock))return false;
        }
        else if(!ActualNewPhysicalStock)return false;
        return Admit(Key,Source);
    }
    // Zephyr reserves one actual existing batch event BEFORE committing;
    // a missing/failed physical owner reservation cannot consume blossom.
    ShedGrant Commit(CohortKey Key,ShedOpportunity Opportunity,bool ActualZephyrAccepted)
    {
        const auto It=Crowns.find(Key);if(!ActualZephyrAccepted||It==Crowns.end()||!It->second.Active||Opportunity.TreeId!=Key.Tree||Opportunity.Cohort!=Key.Season||Contacts.size()>=MaxEvents)return {};
        auto& Stock=It->second;Opportunity.Remaining=Stock.Remaining;
        const auto Grant=PotentialRelease(Opportunity);if(!Grant.ReleaseId||!Grant.Count||Contacts.count(Grant.ReleaseId))return {};
        Contacts.emplace(Grant.ReleaseId,ContactRecord{Key,Grant.Count,ContactStage::Air,0});
        Stock.Remaining-=Grant.Count;Stock.Released+=Grant.Count;Released+=Grant.Count;return Grant;
    }
private:
    bool Contact(std::uint64_t Event,ContactStage From,ContactStage To,bool ActualContact)
    {
        const auto It=Contacts.find(Event);if(!ActualContact||It==Contacts.end()||It->second.Stage!=From||From==ContactStage::Retired||From==To||unsigned(To)>unsigned(ContactStage::Retired))return false;
        It->second.Stage=To;return true;
    }
public:
    // Calls belong to the existing world/Zephyr owner. Sequence numbers
    // survive tile residency and must advance with actual physical contacts.
    bool ContactOnce(std::uint64_t Event,ContactStage From,ContactStage To,
        std::uint64_t OwnerSequence,bool ActualContact)
    {
        const auto It=Contacts.find(Event);
        if(It==Contacts.end()||!OwnerSequence||OwnerSequence<=It->second.LastOwnerSequence||
           !Contact(Event,From,To,ActualContact))return false;
        It->second.LastOwnerSequence=OwnerSequence;return true;
    }
    ShedGrant CommitObserved(CohortKey Key,ShedOpportunity Opportunity,
        const OwnerBloomObservation& Observation,bool ActualZephyrAccepted,
        std::uint64_t World,std::uint64_t Recipe)
    {
        if(!CanShed(Observation)||Observation.World!=World||Observation.Recipe!=Recipe||Observation.Season!=Key.Season)return {};
        Opportunity.Ripe=Observation.Ripe;Opportunity.Wetness=Observation.Wetness;
        return Commit(Key,Opportunity,ActualZephyrAccepted);
    }
    bool DisturbGround(const DepositContactObservation& Observation,
        std::uint64_t World,std::uint64_t Recipe,std::uint32_t TerrainRevision,std::uint32_t WaterRevision)
    {
        const auto D=Disturbance(Observation,World,Recipe,TerrainRevision,WaterRevision);
        if(D==DepositDisposition::Hold)return false;
        return ContactOnce(Observation.Event,ContactStage::Ground,
            D==DepositDisposition::Lift?ContactStage::Air:ContactStage::Afloat,
            Observation.Sequence,true);
    }
    void Fell(CohortKey Key){const auto I=Crowns.find(Key);if(I!=Crowns.end())I->second.Active=false;}
    const CrownStock* Stock(CohortKey Key)const{const auto I=Crowns.find(Key);return I==Crowns.end()?nullptr:&I->second;}
    std::uint64_t TotalCapacity()const{return Capacity;}
    std::uint64_t TotalReleased()const{return Released;}
    std::uint64_t Count(ContactStage Stage)const{std::uint64_t N=0;for(const auto& Pair:Contacts)if(Pair.second.Stage==Stage)N+=Pair.second.Count;return N;}
    bool Balanced()const
    {
        std::uint64_t Supply=0,Detached=0;for(const auto& Pair:Crowns){const auto& S=Pair.second;if(S.Initial!=S.Remaining+S.Released)return false;Supply+=S.Initial;Detached+=S.Released;}
        return Supply==Capacity&&Detached==Released&&Released==Count(ContactStage::Air)+Count(ContactStage::Ground)+Count(ContactStage::Afloat)+Count(ContactStage::Retired);
    }
};
}
