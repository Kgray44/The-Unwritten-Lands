#pragma once
#include "Stand.h"
#include "../../Artisan/MarkedTree.h"
#include <string_view>

namespace Verdant::Arbor {
// Resolve through the admitted material table only. A scenery role,
// proxy, localization string or claimed species is never an input.
enum class TimberSpecies {Unknown,RedSpruce,SugarMaple,PaperBirch,SweetCherry};
constexpr TimberSpecies registeredSpecies(std::uint32_t code){
    const auto* form=Stand::Find(code);
    if(!form||!form->Species)return TimberSpecies::Unknown;
    const std::string_view name=form->Species;
    if(name=="picea_rubens")return TimberSpecies::RedSpruce;
    if(name=="acer_saccharum")return TimberSpecies::SugarMaple;
    if(name=="betula_papyrifera")return TimberSpecies::PaperBirch;
    if(name=="prunus_avium")return TimberSpecies::SweetCherry;
    return TimberSpecies::Unknown;
}
constexpr bool hasStandingCherry(){
    for(const auto& form:Stand::Forms)
        if(form.Class!=Stand::Age::Fallen&&form.Intent!=Stand::Collision::Decorative&&
           registeredSpecies(form.Code)==TimberSpecies::SweetCherry)return true;
    return false;
}
// World-owner handoff for a measured standing member. Neither a loose
// branch, a mesh nor the caller's material choice can supply its species.
struct StandingCut {
    Artisan::TreeSurvey survey{};
    std::uint64_t terrain=0,epoch=0;
    std::uint32_t form=0;
    Artisan::HarvestProposal retired{};
    bool exclusive=false;
    std::uint64_t snapshot=0;

    bool admitsCherry(std::uint64_t digest,std::uint64_t lease,const Artisan::TreeSurvey& live)const{
        const auto* profile=Stand::Find(form);
        return exclusive&&epoch&&epoch==lease&&terrain&&terrain==digest&&
            !retired.DetachedId&&survey==live&&Artisan::ValidTree(survey)&&survey.Harvestable&&
            profile&&profile->Class!=Stand::Age::Fallen&&profile->Intent!=Stand::Collision::Decorative&&
            registeredSpecies(form)==TimberSpecies::SweetCherry;
    }
    // Stage the retirement next to the destination bytes. The caller
    // serializes owner access and commits both images in the same save.
    template<class Publish>
    bool retire(std::uint64_t digest,std::uint64_t lease,const Artisan::TreeSurvey& live,
                const Artisan::HarvestProposal& accepted,const Artisan::HarvestProposal& preview,
                Artisan::SettledEvidence support,Publish publish){
        if(!admitsCherry(digest,lease,live)||survey.Revision==UINT64_MAX||
           accepted.Status!=Artisan::HarvestStatus::Ready||!accepted.DetachedId||
           Artisan::AcceptFall(survey,preview.Order,preview,support)!=accepted)return false;
        auto next=*this;
        next.retired=accepted;next.survey.Harvestable=false;++next.survey.Revision;
        next.exclusive=false;
        if(!publish(next))return false;
        *this=next;return true;
    }
};
}
