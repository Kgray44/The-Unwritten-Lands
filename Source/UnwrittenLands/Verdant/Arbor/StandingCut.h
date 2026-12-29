#pragma once
#include "Stand.h"
#include "../../Artisan/MarkedTree.h"
#include <string_view>

namespace Verdant::Arbor {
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
            std::string_view(profile->Species)=="prunus_avium";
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
