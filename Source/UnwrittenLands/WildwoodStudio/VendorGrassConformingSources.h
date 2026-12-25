#pragma once
#include "CoreMinimal.h"
#include "VendorGrassSources.h"
namespace WildwoodStudio::VendorGrassConformingApproved
{
using Seal=VendorGrassApproved::Seal;
struct Row {uint64 SourceId=0;const TCHAR* Mesh=nullptr;const TCHAR* Material=nullptr;unsigned SourceTriangles=0,RootCount=0;TArray<FVector> TipsCm;};
// Private generated from exact author/fresh derivative and original root
// partition receipt. Public source cannot admit unreviewed vendor assets.
inline constexpr unsigned SealCount=0;
inline constexpr Seal Seals[1]={};
inline constexpr TCHAR ReceiptSHA1[]=TEXT("");
inline constexpr TCHAR ReceiptSHA256[]=TEXT("");
inline std::vector<Row> Sources(){return {};}
}
