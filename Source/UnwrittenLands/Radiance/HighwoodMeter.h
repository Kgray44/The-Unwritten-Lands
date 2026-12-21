#pragma once

#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "HighwoodMeter.generated.h"

// Transient data on this island's registered carrier. A smooth estimate of
// nearby crown cover for the eye, never a second shadow map or light source.
UCLASS(Transient)
class UHighwoodMeter final : public UAssetUserData
{
    GENERATED_BODY()
    static constexpr int32 Side=513;
    TArray<FVector2f> Field;

public:
    void Grow(const TArray<FTransform>& Rows,bool Upper)
    {
        if (Field.IsEmpty()) Field.SetNumZeroed(Side*Side);
        for (const auto& Pose:Rows)
        {
            const FVector M=Pose.GetLocation()*.01;
            const double X=256.+M.X*.5,Y=256.+M.Y*.5;
            // Include the surrounding stand, with a smaller second contribution
            // for the extension of an existing crown. No view direction input.
            const double Radius=2.5+1.45*FMath::Clamp(Pose.GetScale3D().X,.5,1.6);
            const double Inv=1./(Radius*Radius);
            for (int32 J=FMath::Max(0,FMath::CeilToInt(Y-Radius));J<Side && J<=Y+Radius;++J)
            for (int32 I=FMath::Max(0,FMath::CeilToInt(X-Radius));I<Side && I<=X+Radius;++I)
            {
                const double D=1.-(FMath::Square(I-X)+FMath::Square(J-Y))*Inv;
                if (D<=0.) continue;
                const float W=float(D*D*(Upper ? .35 : .65));
                Field[J*Side+I]+=FVector2f(W,W*float(M.Z));
            }
        }
    }

    float At(const FVector& LocalCm) const
    {
        const double X=256.+LocalCm.X*.005,Y=256.+LocalCm.Y*.005;
        if (Field.IsEmpty() || !(X>=0. && Y>=0. && X<Side-1 && Y<Side-1)) return 0.f;
        const int32 I=int32(X),J=int32(Y),K=J*Side+I;
        const FVector2f Cover=FMath::Lerp(
            FMath::Lerp(Field[K],Field[K+1],float(X-I)),
            FMath::Lerp(Field[K+Side],Field[K+Side+1],float(X-I)),float(Y-J));
        if (Cover.X<=.18f) return 0.f;
        // Let go as a climber rises above the understory.
        const float Height=float(LocalCm.Z*.01)-Cover.Y/Cover.X;
        return FMath::SmoothStep(.18f,1.38f,Cover.X)*(1.f-FMath::SmoothStep(3.f,13.f,Height));
    }
};
