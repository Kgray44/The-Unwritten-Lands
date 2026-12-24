#pragma once
#include "WorldRules.h"

namespace Compass::Creation {
// Source-bound projection of the existing FIslandRecipe, not a second world
// generator. The world owner supplies the actual admitted version and checks.
struct IslandRecipe {
    std::int32_t Seed=31;
    double RadiusM=512.,ReliefM=84.;
    std::int32_t Version=1,ForestVersion=0,BankEdition=0;
    bool operator==(const IslandRecipe&)const=default;
};
struct Draft {
    std::string Name;
    IslandRecipe Recipe;
    Values Rules;
    bool CustomSeed=false;
    bool operator==(const Draft&)const=default;
};
struct Preview {
    std::uint64_t Ticket=0;
    Draft Inputs;
    std::uint64_t TerrainDigest=0,LayoutDigest=0;
    std::string Summary;
    bool RevealsLiveWorld=false;
};
struct Created {
    std::string Operation,WorldId;
    Draft Inputs;
    std::uint64_t TerrainDigest=0,LayoutDigest=0;
    bool IsNewIdentity=false,Durable=false;
};
struct Owner {
    std::function<Result(const Draft&)> Validate;
    std::function<std::optional<Preview>(std::uint64_t,const Draft&)> MakePreview;
    // Existing world owner creates exactly this admitted recipe once, writes
    // durable state and returns identity. No save adoption from a preview.
    std::function<std::optional<Created>(std::string_view,const Draft&,const Preview&)> Create;
    std::function<std::optional<Created>(std::string_view)> Lookup;
};
class Session {
    Owner Domain;
    const Registry& Catalog;
    Draft Working;
    std::optional<Preview> CurrentPreview;
    std::optional<Created> ResultValue;
    std::string Uncertain;
    std::uint64_t Ticket=0;
    static bool ValidShape(const Draft& d){
        return !d.Name.empty()&&BoundedText(d.Name,96)&&std::isfinite(d.Recipe.RadiusM)&&std::isfinite(d.Recipe.ReliefM)&&
            d.Recipe.RadiusM>=256&&d.Recipe.RadiusM<=1024&&d.Recipe.ReliefM>=10&&d.Recipe.ReliefM<=150&&
            d.Recipe.Version>=1&&d.Recipe.ForestVersion>=0&&d.Recipe.BankEdition>=0&&d.Rules.size()<=1024;
    }
    Result Validate(const Draft& d)const{
        if(!ValidShape(d)||!Domain.Validate)return Result::Reject("Unsupported or malformed world recipe");
        for(const auto& p:d.Rules){
            const auto* def=Catalog.Find(p.first);
            if(!def||!IsWorld(def->Storage)||def->Classification!=Privacy::Ordinary||!Catalog.ValidateValue(p.first,p.second))
                return Result::Reject("World recipe cannot include unsupported or personal values: "+p.first);
        }
        return Domain.Validate(d);
    }
public:
    Session(const Registry& registry,Owner owner,Draft initial):Domain(std::move(owner)),Catalog(registry),Working(std::move(initial)){}
    const Draft& Pending()const{return Working;}
    const std::optional<Preview>& Sample()const{return CurrentPreview;}
    const std::optional<Created>& Done()const{return ResultValue;}
    Result Edit(Draft next){
        if(ResultValue||!Uncertain.empty())return Result::Reject("Creation already committed or awaiting durable reconciliation");
        if(auto valid=Validate(next);!valid)return valid;
        if(Ticket==std::numeric_limits<std::uint64_t>::max())return Result::Reject("Preview ticket exhausted");
        Working=std::move(next);CurrentPreview.reset();++Ticket;return Result::Success();
    }
    std::optional<std::uint64_t> BeginPreview(){
        if(ResultValue||!Uncertain.empty()||Ticket==std::numeric_limits<std::uint64_t>::max()||!Validate(Working))return std::nullopt;
        CurrentPreview.reset();return ++Ticket;
    }
    Result Attach(Preview sample){
        if(sample.Ticket==0||sample.Ticket!=Ticket||sample.Inputs!=Working||sample.TerrainDigest==0||sample.LayoutDigest==0||
           sample.RevealsLiveWorld||!BoundedText(sample.Summary,1024))return Result::Reject("Stale or nonisolated preview");
        CurrentPreview=std::move(sample);return Result::Success();
    }
    Result PreviewNow(){
        auto ticket=BeginPreview();if(!ticket||!Domain.MakePreview)return Result::Reject("Preview owner unavailable");
        auto sample=Domain.MakePreview(*ticket,Working);if(!sample)return Result::Reject("Actual sample generation unavailable");
        return Attach(std::move(*sample));
    }
    Result Create(std::string operation){
        if(operation.empty()||!BoundedText(operation,128)||!Domain.Create)return Result::Reject("Creation operation/owner unavailable");
        if(ResultValue)return ResultValue->Operation==operation&&ResultValue->Inputs==Working?Result::Success():Result::Reject("Session already created a world");
        if(!Uncertain.empty()&&Uncertain!=operation)return Result::Reject("Earlier creation may have committed; reconcile before retry");
        if(auto valid=Validate(Working);!valid)return valid;
        if(!CurrentPreview||CurrentPreview->Inputs!=Working)return Result::Reject("Generate and accept the exact current recipe sample first");
        auto found=Domain.Lookup?Domain.Lookup(operation):std::optional<Created>{};
        if(!found){
            if(!Uncertain.empty())return Result::Reject("Waiting for durable operation outcome; do not create twice");
            found=Domain.Create(operation,Working,*CurrentPreview);
            if(!found){Uncertain=operation;return Result::Reject("Creation outcome unconfirmed; query owner before retry");}
        }
        if(found->Operation!=operation||found->Inputs!=Working||found->WorldId.empty()||!found->IsNewIdentity||!found->Durable||
           found->TerrainDigest!=CurrentPreview->TerrainDigest||found->LayoutDigest!=CurrentPreview->LayoutDigest){
            Uncertain=operation;return Result::Reject("World owner did not attest matching new durable recipe");
        }
        ResultValue=std::move(found);Uncertain.clear();return Result::Success();
    }
    void CancelPreview(){CurrentPreview.reset();if(Ticket<std::numeric_limits<std::uint64_t>::max())++Ticket;}
};
}
