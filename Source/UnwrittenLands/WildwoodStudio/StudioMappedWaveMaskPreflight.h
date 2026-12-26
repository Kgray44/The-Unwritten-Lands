#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
namespace WildwoodStudio::MappedWaveNative {
// Early actual PNG gate before enabling the physical wind series. Pixel-centre
// convex containment; final independent two-mask PIL raster gate stays unchanged.
inline bool ValidateStartMask(const FString& Path,const FVector2D (&Polygons)[3][4])
{
    TArray<uint8> Bytes;FImage Image;
    if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()<45||Bytes.Num()>32*1024*1024||
       !FImageUtils::DecompressImage(Bytes.GetData(),Bytes.Num(),Image)||Image.SizeX!=1280||Image.SizeY!=720||
       Image.Format!=ERawImageFormat::BGRA8||Image.RawData.Num()!=int64(1280)*720*4)return false;
    const auto* Pixels=reinterpret_cast<const FColor*>(Image.RawData.GetData());
    bool All=true;
    for(int32 Station=0;Station<3;++Station){
        const auto& P=Polygons[Station];double XMin=1280.,YMin=720.,XMax=0.,YMax=0.;
        for(const FVector2D& V:P){XMin=FMath::Min(XMin,V.X);YMin=FMath::Min(YMin,V.Y);XMax=FMath::Max(XMax,V.X);YMax=FMath::Max(YMax,V.Y);}
        if(XMin<8.||YMin<8.||XMax>1272.||YMax>712.)return false;
        const auto Inside=[&](int32 X,int32 Y){
            bool Positive=false,Negative=false;const FVector2D Q(X+.5,Y+.5);
            for(int32 J=0;J<4;++J){const FVector2D A=P[J],B=P[(J+1)%4];const double Cross=(B.X-A.X)*(Q.Y-A.Y)-(B.Y-A.Y)*(Q.X-A.X);Positive|=Cross>1.e-9;Negative|=Cross<-1.e-9;}
            return !(Positive&&Negative);
        };
        const auto Water=[&](int32 X,int32 Y){const FColor C=Pixels[Y*1280+X];return Inside(X,Y)&&C.R==186&&C.G==186&&C.B==255;};
        int32 Whole=0,Interior=0;
        for(int32 Y=int32(FMath::FloorToDouble(YMin));Y<=int32(FMath::CeilToDouble(YMax));++Y)
            for(int32 X=int32(FMath::FloorToDouble(XMin));X<=int32(FMath::CeilToDouble(XMax));++X)if(Inside(X,Y)){
                ++Whole;Interior+=int32(Water(X,Y)&&Water(X-1,Y)&&Water(X+1,Y)&&Water(X,Y-1)&&Water(X,Y+1));}
        const double Fraction=Whole>0?double(Interior)/Whole:0.;const bool Pass=Interior>=24&&Fraction>=.70;All&=Pass;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_MAPPED_WAVE_START_MASK_PREFLIGHT station=%d polygon_pixels=%d water_interior=%d fraction=%.9f pass=%d actual_png=1 release=0"),Station,Whole,Interior,Fraction,int32(Pass));
    }
    return All;
}
}
#endif
