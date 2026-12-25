#pragma once
#include "StudioHanamiMaterialEvidence.h"
#include "Engine/Texture2D.h"
namespace WildwoodStudio::OakRuntimeMaterialEvidence {
inline constexpr TCHAR BarkObject[]=TEXT("/Game/Megaplant_Library/Tree_English_Oak/Materials/MI_English_Oak_Bark_01.MI_English_Oak_Bark_01");
inline constexpr TCHAR FoliageObject[]=TEXT("/Game/Megaplant_Library/Tree_English_Oak/Materials/MI_English_Oak_Foliage_01.MI_English_Oak_Foliage_01");
inline constexpr const TCHAR* ExpectedTextures[]={
 TEXT("/Game/Megaplant_Library/Tree_English_Oak/Textures/T_English_Oak_Bark_01_C.T_English_Oak_Bark_01_C"),
 TEXT("/Game/Megaplant_Library/Tree_English_Oak/Textures/T_English_Oak_Bark_01_NAH.T_English_Oak_Bark_01_NAH"),
 TEXT("/Game/Megaplant_Library/Tree_English_Oak/Textures/T_English_Oak_01_Foliage_CA.T_English_Oak_01_Foliage_CA"),
 TEXT("/Game/Megaplant_Library/Tree_English_Oak/Textures/T_English_Oak_01_Foliage_NT.T_English_Oak_01_Foliage_NT")};
inline bool ReadSurface(UMaterialInterface* Material,bool Bark,TMap<FString,UTexture2D*>& Out){
 if(!Material||Material->GetPathName()!=(Bark?BarkObject:FoliageObject))return false;
 // A named MI may survive a skipped plugin parent and render the checkerboard
 // fallback. Verify the actual real runtime parent/effective surface, not just
 // the instance path or package byte identity.
 HanamiMaterialEvidence::FSurface Surface;if(!HanamiMaterialEvidence::ReadRuntimeSurface(Material,Surface))return false;
 TArray<UTexture*> Used;Material->GetUsedTextures(Used);const int32 First=Bark?0:2;
 for(int32 I=First;I<First+2;++I){
  UTexture2D* Found=nullptr;
  for(UTexture* T:Used)if(auto* Tex=Cast<UTexture2D>(T);Tex&&Tex->GetPathName()==ExpectedTextures[I]){if(Found&&Found!=Tex)return false;Found=Tex;}
  if(!Found)return false;Out.FindOrAdd(Found->GetPathName())=Found;
 }
 return true;
}
inline bool ReadPair(UMaterialInterface* Bark,UMaterialInterface* Foliage,TMap<FString,UTexture2D*>& Out){
 return ReadSurface(Bark,true,Out)&&ReadSurface(Foliage,false,Out)&&Out.Num()==4;
}
}
