#pragma once
#include "CoreMinimal.h"
#include "BermudaMicroPatch.h"
namespace WildwoodStudio::BermudaMicroApproved
{
// Public default denies the separate private micro-placement experiment.
inline constexpr TCHAR ReceiptSHA1[]=TEXT("");
inline constexpr TCHAR ReceiptSHA256[]=TEXT("");
inline constexpr unsigned SealCount=0;
struct Seal {const TCHAR* File;const TCHAR* SHA1;};
inline constexpr Seal Seals[1]={};
inline Ecology::BermudaMicroPatch::Source Source(){return {};}
}
