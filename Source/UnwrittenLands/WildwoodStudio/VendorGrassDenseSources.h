#pragma once
#include "VendorGrassSources.h"
namespace WildwoodStudio::VendorGrassDenseApproved
{
using NativeSource=VendorGrassApproved::NativeSource;
using Seal=VendorGrassApproved::Seal;
// Public/source-only default denies independently reviewed dense original assets.
inline constexpr unsigned SealCount=0;
inline constexpr Seal Seals[1]={};
inline constexpr TCHAR ReceiptSHA1[]=TEXT("");
inline constexpr TCHAR ReceiptSHA256[]=TEXT("");
inline std::vector<NativeSource> Sources(){return {};}
}
