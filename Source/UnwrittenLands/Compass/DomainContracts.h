#pragma once
#include "Registry.h"
#include "Assistance.h"

namespace Compass::Contracts {
inline Definition Base(Id key,std::string owner,std::string category,std::string label,std::string description){
    Definition d;d.Id=std::move(key);d.Owner=std::move(owner);d.Category=std::move(category);d.Label=std::move(label);d.Description=std::move(description);
    d.LocalizationKey="Compass."+d.Id;d.Cost="Domain-dependent; native measurement not yet established";
    return d;
}
inline std::vector<Definition> CreationDefinitions(){
    std::vector<Definition> list;
    auto seed=Base("World.Creation.Seed","Genesis","World creation","Custom seed","A signed identifier for the existing deterministic FIslandRecipe. Equal supported recipe and generator revisions reproduce the same geography.");
    seed.Type=Kind::Integer;seed.Default=std::int64_t(31);seed.Limits=Range{-2147483648.,2147483647.,1.,0};
    seed.Increase="Choose a different deterministic world, not more difficulty";seed.Decrease=seed.Increase;
    seed.Recommendation="Use the normal random-seed arrival route unless reproducing a journey.";
    seed.Example="A preview uses only separate sample state, never a live unexplored save.";
    seed.Aliases={"seed","random world","reproduce map"};seed.Visibility=Depth::Advanced;list.push_back(std::move(seed));
    auto radius=Base("World.Creation.Radius","Genesis","World creation","Island radius","The supported procedural island radius in metres. Affects new-world geographical extent.");
    radius.Type=Kind::Number;radius.Default=512.;radius.Limits=Range{256.,1024.,1.,0};radius.StorageUnit=radius.Unit="m";
    radius.Increase="Larger generated area, possible loading and sampling cost.";radius.Decrease="Smaller island footprint.";
    radius.Recommendation="512 m preserves the existing default island recipe; use the normal preview before entry.";
    radius.Related={"World.Creation.Relief"};radius.Aliases={"world size","extent","radius","landscape"};list.push_back(std::move(radius));
    auto relief=Base("World.Creation.Relief","Genesis","World creation","Island relief","Height scale of the existing procedural island recipe. Changes new terrain, never occupied geography.");
    relief.Type=Kind::Number;relief.Default=84.;relief.Limits=Range{10.,150.,1.,0};relief.StorageUnit=relief.Unit="m";
    relief.Increase="Larger height scale and more pronounced landform relief.";relief.Decrease="Gentler elevation changes.";
    relief.Recommendation="84 m is the existing FIslandRecipe value.";relief.Related={"World.Creation.Radius"};relief.Aliases={"terrain","mountains","height","elevation"};list.push_back(std::move(relief));
    for(auto& d:list){d.Storage=Scope::World;d.Permission=Authority::WorldAdmin;d.Activation=Timing::CreationOnly;d.RequiredCapability="genesis.recipe.edit";d.Subcategory="Island recipe";}
    return list;
}
inline Result RegisterCreation(Registry& registry,const std::set<std::string>& capabilities){
    // The current game owns generator and preview; caller must attest a real
    // write adapter to the existing recipe. Merely having the docs is not enough.
    if(!capabilities.count("genesis.recipe.edit"))return Result::Reject("World recipe write adapter not admitted");
    for(auto d:CreationDefinitions())if(auto r=registry.Add(std::move(d));!r)return r;
    return Result::Success();
}
inline std::optional<Definition> ActivityDefinition(const Assistance::Category& category,std::string owner,
    std::string label,std::string description,std::string capability,const std::set<std::string>& admitted){
    if(!Assistance::Valid(category)||owner.empty()||capability.empty()||!admitted.count(capability))return std::nullopt;
    auto d=Base(category.Id,std::move(owner),"Gameplay depth",std::move(label),std::move(description));
    d.Type=Kind::Enumeration;d.Choices=category.Modes;d.Default=category.Default;d.Visibility=Depth::Advanced;d.RequiredCapability=std::move(capability);
    d.Increase="Choose more hands-on actions within the permitted activity.";d.Decrease="Delegate eligible steps to assistance.";
    d.Recommendation="Keep the domain default unless you prefer to perform more operations manually.";
    d.Example="Changing this activity does not alter another activity, personal units or physical laws.";
    d.Aliases={"difficulty","assistance","manual","gameplay depth"};
    return d;
}

struct PhysicalLaw {
    Id Setting;
    std::string Label,Owner,Unit,Description;
    double Earth;
    std::set<std::string> Consumers;
};
inline std::vector<PhysicalLaw> PhysicsCatalogue(){
    return {
        {"World.Physics.Gravity","Gravity","Equilibrium","m/s2","The shared gravitational acceleration magnitude, never a local glider multiplier.",Units::StandardGravity,
         {"Character","Kestrel","Tether","Ingenuity","Driftwood","Hydrology","Verdant","Wildlife","Quartermaster","Homestead","WorldPhysics"}},
        {"World.Physics.ReferenceAirDensity","Reference air density","Weatherglass","kg/m3","An explicit experimental departure from the reference dry atmosphere. Local temperature, altitude and wind remain separate.",1.225,
         {"Atmosphere","Kestrel","Driftwood","Ingenuity","Verdant","WorldPhysics"}},
        {"World.Physics.ReferenceWaterDensity","Reference water density","Hydrology","kg/m3","Shared reference fluid density for a declared material and state.",1000.,
         {"Hydrology","Driftwood","Ingenuity","Quartermaster","WorldPhysics"}},
        {"World.Physics.ContactFriction","Contact friction multiplier","Equilibrium","ratio","A coordinated contact-model multiplier, not an absolute friction coefficient for all materials.",1.,
         {"Character","Ingenuity","Driftwood","Tether","Homestead","WorldPhysics"}},
        {"World.Physics.AerodynamicDrag","Aerodynamic drag multiplier","Weatherglass","ratio","A common supported multiplier for relevant aerodynamic drag models rather than an arbitrary movement assist.",1.,
         {"Kestrel","Driftwood","Ingenuity","WorldPhysics"}},
        {"World.Physics.Elasticity","Material elasticity multiplier","Keystone","ratio","A coordinated change to the supported elastic constitutive models, preserving material definition and stored energy accounting.",1.,
         {"Keystone","Tether","Ingenuity","Homestead","WorldPhysics"}}
    };
}
struct ConsumerSupport {
    std::string Consumer;
    Id Field;
    std::string CanonicalUnit;
    std::uint32_t ModelVersion=0;
    Range Limits;
    bool AtomicSafeBoundary=false,Readback=false,EarthReset=false;
};
// A law is exposed only if all required actual consumers declare compatible
// canonical bounds, atomic transitions, readback and restoration support.
inline std::optional<Definition> AdmitLaw(const PhysicalLaw& law,const std::vector<ConsumerSupport>& supports){
    if(!Units::Find(law.Unit)||!std::isfinite(law.Earth)||law.Consumers.empty())return std::nullopt;
    double low=-std::numeric_limits<double>::max(),high=std::numeric_limits<double>::max(),step=0.;
    unsigned precision=0;std::set<std::string> present;
    for(const auto& s:supports){
        if(s.Field!=law.Setting||!law.Consumers.count(s.Consumer))continue;
        const auto& r=s.Limits;
        if(!present.insert(s.Consumer).second||s.CanonicalUnit!=law.Unit||!s.ModelVersion||
            !s.AtomicSafeBoundary||!s.Readback||!s.EarthReset||!std::isfinite(r.Minimum)||!std::isfinite(r.Maximum)||
            !std::isfinite(r.Step)||r.Minimum>=r.Maximum||r.Step<=0||r.Precision>9)return std::nullopt;
        low=std::max(low,r.Minimum);high=std::min(high,r.Maximum);step=std::max(step,r.Step);precision=std::max(precision,r.Precision);
    }
    if(present!=law.Consumers||low>=high||law.Earth<low||law.Earth>high||step>high-low)return std::nullopt;
    auto d=Base(law.Setting,law.Owner,"Experimental physics",law.Label,law.Description);
    d.Type=Kind::Number;d.Default=law.Earth;d.Realistic=Value(law.Earth);d.Recommended=d.Realistic;d.Limits=Range{low,high,step,precision};
    d.Storage=Scope::World;d.Permission=Authority::WorldAdmin;d.Activation=Timing::SafeTick;d.Visibility=Depth::Expert;
    d.Experimental=true;d.LockEligible=false;d.StorageUnit=d.Unit=law.Unit;d.Subcategory="Shared physical laws";
    d.Increase="Increase the admitted shared physical input; every consumer sees the same revised value.";
    d.Decrease="Decrease the admitted input within all consumer stability limits.";
    d.Recommendation="Earth Standard unless an explicitly authorized isolated experiment needs a different law.";
    d.Aliases={"science","physical laws","experiment","realistic physics"};d.RequiredCapability="physics.coordinated";
    d.Cost="Depends on supported solver response; no native measurement is implied.";
    return d;
}
struct ReferenceAir {
    double PressurePa=101325.,TemperatureK=288.15;
    std::optional<double> IndependentDensity;
};
inline std::optional<double> Density(const ReferenceAir& state,bool experiment){
    if(!std::isfinite(state.PressurePa)||!std::isfinite(state.TemperatureK)||state.PressurePa<=0||state.TemperatureK<=0)return std::nullopt;
    if(state.IndependentDensity){
        if(!experiment||!std::isfinite(*state.IndependentDensity)||*state.IndependentDensity<=0)return std::nullopt;
        return state.IndependentDensity;
    }
    // Standard dry-air specific gas constant in J/(kg K), analytic reference
    // only. Do not overwrite the shared atmosphere's actual measured density.
    constexpr double DryAirGasConstant=287.05287;
    auto density=state.PressurePa/(DryAirGasConstant*state.TemperatureK);
    return std::isfinite(density)&&density>0?std::optional<double>(density):std::nullopt;
}
}
