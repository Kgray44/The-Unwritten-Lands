#pragma once
#include "VendorGrassSources.h"
namespace WildwoodStudio::VendorGrassTallApproved {
using Seal=VendorGrassApproved::Seal;
using Root=Ecology::AuthoredGrassFamily::Root;
struct NativeSource{VendorGrassApproved::NativeSource Native;std::vector<Root> Emergence;};
// Public fail-closed: only exact private original donor receipt can supply.
inline constexpr unsigned SealCount=0;
inline constexpr TCHAR ReceiptSHA1[]=TEXT("");
inline constexpr TCHAR ReceiptSHA256[]=TEXT("");
inline constexpr Seal Seals[1]={};
inline std::vector<NativeSource> Sources(){return {};}
}
