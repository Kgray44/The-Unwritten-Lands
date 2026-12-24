#pragma once
namespace Verdant::Lantern::MaterialAdmission
{
// A source scan owns its own authored material. Stock procedural variants
// keep the shared weather material, never use an unrelated scan as fallback.
constexpr bool NeedsStock(bool sourceScan) {return !sourceScan;}
constexpr bool Accept(bool sourceScan,bool actualBound,bool sourceMaterialMatches,bool stockMaterialMatches)
{
    return actualBound && (sourceScan ? sourceMaterialMatches : stockMaterialMatches);
}
}
