#pragma once
#include "NaturalSourceRegistry.h"
#include "MaterialMoisture.h"

namespace Quartermaster {
// The actual Keystone owner must supply this independently admitted revision,
// evidence and density. These fields are not a catalogue or proof of approval.
// Density kg/m3 is numerically mg/cm3. No density defaults or species mapping.
enum class TwigDensityBasis : std::uint8_t {Unknown,OvenDrySameReferenceVolume};
struct TwigMaterialSpec {
    std::uint64_t Material=0,Revision=0,Qualification=0,VolumeBasisRevision=0,DensityKgM3=0;
    TwigDensityBasis Basis=TwigDensityBasis::Unknown;
    bool operator==(const TwigMaterialSpec&)const=default;
};
enum class TwigVolumeMethod : std::uint8_t {Unknown,MeasuredDryReferenceSolid};
// Exact independently resolved source observation. ShapeRevision pins the
// qualified authored geometry and its dry reference volume; History and
// Custodian point to existing authoritative records, not new allocations.
// Length and maximum transverse diameter bound the solid volume, not derive it.
struct TwigGeometry {
    NaturalSourceKey Key{};
    std::uint64_t SourceId=0,ItemId=0,SourceRevision=0,ShapeRevision=0,History=0,Custodian=0;
    std::uint64_t Material=0,MaterialRevision=0,VolumeBasisRevision=0,LengthMm=0,MaxDiameterMm=0,DryVolumeMm3=0,ConditionPpm=0;
    TwigVolumeMethod Method=TwigVolumeMethod::Unknown;
    bool operator==(const TwigGeometry&)const=default;
};
struct TwigMaterialExpectation {
    NaturalSourceKey Key{};
    std::uint64_t SourceId=0,ItemId=0,SourceRevision=0,ShapeRevision=0,History=0,Custodian=0;
    std::uint64_t MoistureRevision=0,WorldSeconds=0;
};
enum class TwigMaterialStatus : std::uint8_t {Invalid,Denied,Unrepresentable,Ready};
struct TwigMaterialEvidence {
    TwigMaterialStatus Status=TwigMaterialStatus::Invalid;
    NaturalSourceKey Key{};
    std::uint64_t SourceId=0,ItemId=0,DryMilligrams=0,WaterMilligrams=0,WetMilligrams=0;
    TwigMaterialSpec Material{};
    TwigGeometry Geometry{};
    MoistureState Moisture{};
};
// Read-only exact representability check. Authorized means the external
// owner has admitted the supplied spec, measured reference volume, history,
// current custodian and passive exposure interval, and independently resolved
// the expected record. This function cannot confer any of those authorities.
// The existing whole-gram moisture law is reused; fractional dry grams or
// water milligrams fail closed until an approved higher-resolution model exists.
inline TwigMaterialEvidence ReadNaturalTwigMaterial(const NaturalSourceRegistry& R,const TwigMaterialSpec& M,
    const TwigGeometry& G,const MoistureState& S,const TwigMaterialExpectation& E,bool Authorized)
{
    using T=TwigMaterialStatus;
    if(!Authorized)return {T::Denied};
    const auto L=ResolveNaturalSource(R,E.Key,true);
    if(L.Status!=NaturalSourceLookupStatus::Ready||G.Key!=E.Key||G.SourceId!=L.SourceId||G.ItemId!=L.ItemId||
       E.SourceId!=L.SourceId||E.ItemId!=L.ItemId||!G.SourceRevision||G.SourceRevision!=E.SourceRevision||
       !G.ShapeRevision||G.ShapeRevision!=E.ShapeRevision||!G.History||G.History!=E.History||
       !G.Custodian||G.Custodian!=E.Custodian||!M.Material||!M.Revision||!M.Qualification||!M.VolumeBasisRevision||
       G.Material!=M.Material||G.MaterialRevision!=M.Revision||G.VolumeBasisRevision!=M.VolumeBasisRevision||
       M.Basis!=TwigDensityBasis::OvenDrySameReferenceVolume||G.Method!=TwigVolumeMethod::MeasuredDryReferenceSolid||
       !M.DensityKgM3||M.DensityKgM3>1000000||!G.LengthMm||G.LengthMm>1000000||
       !G.MaxDiameterMm||G.MaxDiameterMm>G.LengthMm||!G.DryVolumeMm3||G.DryVolumeMm3>1000000000000ull||
       G.DryVolumeMm3>G.LengthMm*G.MaxDiameterMm*G.MaxDiameterMm||G.ConditionPpm>1000000||
       !ValidMoisture(S)||S.World!=E.Key.Context.DomainWorld||S.Item!=E.ItemId||
       !S.Revision||S.Revision!=E.MoistureRevision||S.Time!=E.WorldSeconds||
       S.Last.KilnWatts||S.LastEnergyJ||S.Last.EnergyBudgetJ||S.Last.ControlSafe)return {};
    // Product fits uint64_t by the explicit bounds above (<=10^18).
    // density kg/m3 * mm3 / 1000 = mg; require exact whole grams to
    // match the existing MoistureState's dry-gram representation.
    const auto N=M.DensityKgM3*G.DryVolumeMm3;
    if(N%1000000)return {T::Unrepresentable};
    const auto Dry=N/1000;
    if(!Dry||Dry>1000000000000ull||Dry/1000!=static_cast<std::uint64_t>(S.DryGrams))return {};
    // ValidMoisture caps Ppm at 2e6; product max 2e18.
    const auto W=Dry*static_cast<std::uint64_t>(S.Ppm);
    if(W%1000000)return {T::Unrepresentable};
    TwigMaterialEvidence V;
    V.Status=T::Ready;V.Key=E.Key;V.SourceId=E.SourceId;V.ItemId=E.ItemId;
    V.DryMilligrams=Dry;V.WaterMilligrams=W/1000000;V.WetMilligrams=Dry+V.WaterMilligrams;
    V.Material=M;V.Geometry=G;V.Moisture=S;return V;
}
}
