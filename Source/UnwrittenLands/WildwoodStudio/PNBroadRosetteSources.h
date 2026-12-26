#pragma once
#include "HanamiPNBroadRosettePlan.h"
namespace WildwoodStudio::PNBroadRosetteApproved {
struct Seal {const TCHAR* File;const TCHAR* SHA1;};
struct Row {HanamiWildGrass::Source Source;const TCHAR* Mesh=nullptr;const TCHAR* Material=nullptr;};
// Future private header must independently seal the exact 14-package form05-only or 18-package both-form actual
// broad-only closure, original geometry/UV/appearance, rooted native raster,
// exact physical source endpoints and original shared PN wind proof. No
// public private-source endpoints, package hashes or approval are fabricated.
}
#if __has_include("StudioPNBroadRosettePrivate.h")
#include "StudioPNBroadRosettePrivate.h"
#else
namespace WildwoodStudio::PNBroadRosetteApproved {
inline constexpr unsigned SealCount=0,QualifiedVariantMask=0;
inline constexpr const TCHAR* ReceiptSHA1=TEXT("");
inline constexpr bool NativeRootOpticalPassed=false,ExactSharedWindGraph=false;
inline constexpr Seal Seals[1]={{nullptr,nullptr}};
inline std::vector<Row> Sources(){return {};}
}
#endif
