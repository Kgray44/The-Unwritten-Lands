#pragma once
#include "CoreMinimal.h"
#include "AuthoredGrassFamily.h"
namespace WildwoodStudio::VendorGrassApproved
{
struct NativeSource {Ecology::AuthoredGrassFamily::Source Data;const TCHAR* Mesh=nullptr;const TCHAR* Material=nullptr;unsigned FallbackTriangles=0;};
struct Seal {const TCHAR* File;const TCHAR* SHA1;};
// Explicit private generated exact source bytes only. Public default denies.
inline constexpr unsigned SealCount=0;
inline constexpr Seal Seals[1]={};
inline constexpr TCHAR ReceiptSHA1[]=TEXT("");
inline constexpr TCHAR ReceiptSHA256[]=TEXT("");
inline std::vector<NativeSource> Sources(){return {};}
}
