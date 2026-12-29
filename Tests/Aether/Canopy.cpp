#include "Verdant/Journey.h"
#include "Verdant/Arbor/CanopyCut.h"
#include <cassert>
#include <iostream>

int main(){
    using namespace Verdant;
    using Arbor::TimberSpecies;
    assert(!Arbor::hasStandingCherry());
    assert(Arbor::registeredSpecies(101)==TimberSpecies::RedSpruce);
    assert(Arbor::registeredSpecies(202)==TimberSpecies::SugarMaple);
    assert(Arbor::registeredSpecies(302)==TimberSpecies::PaperBirch);
    for(auto code:{0u,1u,2u,4u,999u})assert(Arbor::registeredSpecies(code)==TimberSpecies::Unknown);
    namespace V=Verdant::CoveSelection;
    auto land=V::ForestFor({204,512.,84.},V::Wildwood.Digest);
    assert(land.Valid());
    Biosphere::Woodland::Canopy trees;
    // A generator study without scenery vetoes. This is not a playable
    // island population or authority to fell any of its members.
    for(int i=-Wildwood::Limit;i<Wildwood::Limit;++i)
        for(int j=-Wildwood::Limit;j<Wildwood::Limit;++j){
            auto stem=Wildwood::Grow(land,i,j,.64,[](double,double,double){return true;});
            if(stem)assert(trees.Add(*stem));
        }
    assert(trees.Count()>0&&trees.Freeze(land)&&trees.Current(land));
    const auto key=trees.Snapshot();
    std::size_t eligible=0;
    for(std::size_t i=0;i<trees.Count();++i){
        const auto parent=trees.Parent(i);
        assert(parent);
        const auto* form=Arbor::publishedForm(land,trees,key,parent->Id,parent->Form);
        assert(form);
        if(std::string_view(form->Species)=="prunus_avium")++eligible;
        assert(!Arbor::publishedForm(land,trees,key+1,parent->Id,parent->Form));
        assert(!Arbor::publishedForm(land,trees,key,parent->Id,parent->Form+1));
        Artisan::TreeSurvey survey{22,parent->Id,1,2,755,29139,2,{{{0,800},{1510,800}}},true};
        Arbor::StandingCut source{survey,23,77,parent->Form,{},true,key};
        assert(!Arbor::currentCut(source,land,trees,23,77,survey));
    }
    assert(!eligible&&!Arbor::publishedForm(land,trees,key,9721,101));
    std::cout<<"PASS generated canopy "<<trees.Count()<<" parents, "<<eligible<<" registered sweet cherries\n";
}
