#pragma once
#include "CoreMinimal.h"
#include "BermudaFeatheredBeds.h"
namespace WildwoodStudio::BermudaFeatheredApproved
{
// Public default has no private native assets or admission authority.
inline constexpr TCHAR ReceiptSHA1[]=TEXT("");
inline constexpr TCHAR ReceiptSHA256[]=TEXT("");
inline constexpr unsigned SealCount=0;
struct Seal {const TCHAR* File;const TCHAR* SHA1;};
inline constexpr Seal Seals[1]={};
inline Ecology::BermudaFeatheredBeds::Source Source(){return {};}
}
