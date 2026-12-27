#pragma once
#include "VendorGrassSources.h"
#if __has_include("VendorGrassWideLowPrivate.h")
#include "VendorGrassWideLowPrivate.h"
#else
namespace WildwoodStudio::VendorGrassWideLowApproved {
using Seal=VendorGrassApproved::Seal;
using NativeSource=VendorGrassApproved::NativeSource;
inline constexpr bool Enabled=false,NativeWindOpticalQualified=false;
inline constexpr unsigned SealCount=0;
inline constexpr TCHAR ReceiptSHA1[]=TEXT("");
inline constexpr Seal Seals[]={{nullptr,nullptr}};
inline std::vector<NativeSource> Sources(){return {};}
}
#endif
