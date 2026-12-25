#include "../../Source/UnwrittenLands/WildwoodStudio/StudioPreviewV2Contract.h"
#include <array>
#include <cassert>
#include <iostream>
using namespace WildwoodStudio::ReviewedPreview;
int main(){
    constexpr auto Source="1234567890abcdef1234567890abcdef12345678";
    constexpr auto A="aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
    constexpr auto B="bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";
    constexpr auto C="cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc";
    constexpr Identity Exact{Source,A,B,C};
    constexpr Mask Features=Bit(Feature::GroundAccents)|Bit(Feature::AccentMotion)|Bit(Feature::WaterOptics);
    const Candidate Selected{Exact,Features};
    const Request Owner{Scope::OwnerV2,true,false,false,true,true,false,false};
    const Request Fixture{Scope::DisposableV2,true,false,false,true,true,true,true};
    const std::array Proofs{FeatureReceipt{Feature::GroundAccents,Exact,A,true},FeatureReceipt{Feature::AccentMotion,Exact,B,true},FeatureReceipt{Feature::WaterOptics,Exact,C,true}};
    const Qualification Qualified{Exact,Features,A,B,C,true,true,true,true,8,Proofs};
    assert(AdmitFixture(Selected,Fixture));assert(!AdmitFixture(Selected,Owner));
    assert(AdmitOwner(Selected,Owner,Qualified)==Features);assert(!AdmitOwner(Selected,Fixture,Qualified));
    assert(!AdmitOwner(Candidate{Exact,PublicDefault},Owner,Qualified));
    auto Wrong=Qualified;Wrong.Exact.DLL=B;assert(!AdmitOwner(Selected,Owner,Wrong));
    Wrong=Qualified;Wrong.Exact.Assets=A;assert(!AdmitOwner(Selected,Owner,Wrong));
    Wrong=Qualified;Wrong.Features|=Bit(Feature::SteepSlope);assert(!AdmitOwner(Selected,Owner,Wrong));
    Wrong=Qualified;Wrong.PhysicalRegions=7;assert(!AdmitOwner(Selected,Owner,Wrong));
    Wrong=Qualified;Wrong.OwnerVisualAccepted=false;assert(!AdmitOwner(Selected,Owner,Wrong));
    Wrong=Qualified;Wrong.NoJourneyWrites=false;assert(!AdmitOwner(Selected,Owner,Wrong));
    Wrong=Qualified;Wrong.FeatureProofs=std::span(Proofs).first(2);assert(!AdmitOwner(Selected,Owner,Wrong));
    auto Dup=Proofs;Dup[2]=Dup[0];Wrong=Qualified;Wrong.FeatureProofs=Dup;assert(!AdmitOwner(Selected,Owner,Wrong));
    Dup=Proofs;Dup[1].ActualNativePass=false;Wrong.FeatureProofs=Dup;assert(!AdmitOwner(Selected,Owner,Wrong));
    Dup=Proofs;Dup[1].Exact.Copy=C;Wrong.FeatureProofs=Dup;assert(!AdmitOwner(Selected,Owner,Wrong));
    auto ScopeError=Owner;ScopeError.NamedV1=true;assert(!AdmitOwner(Selected,ScopeError,Qualified));
    ScopeError=Owner;ScopeError.TrialFlags=true;assert(!AdmitOwner(Selected,ScopeError,Qualified));
    ScopeError=Owner;ScopeError.SeparateSaveDir=false;assert(!AdmitOwner(Selected,ScopeError,Qualified));
    assert(!AdmitFixture(Candidate{Exact,Bit(Feature::AccentMotion)},Fixture));
    assert(!AdmitFixture(Candidate{Exact,1u<<30},Fixture));
    std::cout<<"Studio reviewed V2 portable admission PASS; current native owner route intentionally dormant\n";
}
