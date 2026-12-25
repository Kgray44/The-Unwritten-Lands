#pragma once
#include "CoreMinimal.h"
#include "BermudaTerrainSeat.h"
namespace WildwoodStudio::BermudaTrialApproved
{
// Public/source-only default denies the private native trial. Generate only
// after independently reopened exact assets and explicit diagnostic approval.
inline constexpr TCHAR ReceiptSHA1[]=TEXT("");
inline constexpr TCHAR ReceiptSHA256[]=TEXT("");
inline constexpr unsigned SealCount=0;
struct Seal {const TCHAR* File;const TCHAR* SHA1;};
inline constexpr Seal Seals[1]={};
inline Ecology::BermudaSeat::RootSet Roots(){return {};}
}
