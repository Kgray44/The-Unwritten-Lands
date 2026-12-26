#pragma once
#include "PNMeadowConnectedBladeInfill.h"
// No source approval in public checkout. Private post-transfer exact native
// receipt/header generated separately; actual world GPU motion remains a gate.
namespace WildwoodStudio::PNConnectedBladeApproved{
struct Seal{const TCHAR* File;const TCHAR* SHA1;};
inline constexpr unsigned SealCount=0;inline constexpr const TCHAR* ReceiptSHA1=TEXT("");
inline constexpr Seal Seals[1]={{nullptr,nullptr}};
struct Row{PNMeadowConnectedBlade::Source Seat;const TCHAR* Mesh=nullptr;const TCHAR* Material=nullptr;};
inline std::vector<Row> Sources(){return {};}
}
