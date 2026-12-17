#include "Spindrift.h"
#include "CoastRain.h"

void USpindrift::Rainfall(const FVector& Eye,const FVector& Forward,const FVector& Wind,
                          float Density,float Gust,float Illumination,float Delta)
{
    if (Density<.002f)
    {
        if (Raining) SetMeshSectionVisible(1,false);
        Raining=false;
        return;
    }

    // A second, bounded section uses the same translucent material as spray.
    // Keep a separate stream so a squall never changes crest emitter timing.
    constexpr int32 Capacity=2400;
    constexpr double Radius=1450.;
    if (Rain.IsEmpty())
    {
        FRandomStream Seed(18859);
        TArray<int32> Indices;
        TArray<FVector2D> UV;
        Rain.Reserve(Capacity);
        for (int32 I=0;I<Capacity;++I)
        {
            const int32 B=I*4;
            Indices.Append({B,B+2,B+1,B+1,B+2,B+3});
            UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(0,1),FVector2D(1,1)});
            const float Size=Seed.FRand();
            const FVector Offset{Seed.FRandRange(-1.f,1.f),Seed.FRandRange(-1.f,1.f),Seed.FRandRange(-1.f,1.f)};
            Rain.Add({Eye+Offset*Radius,500.f+Size*410.f,float(Seed.FRandRange(.42f,.85f)),
                      .42f+.55f*Size,float(Seed.FRandRange(.18f,.56f))});
        }
        RainVertices.Init(FVector::ZeroVector,Capacity*4);
        RainColors.Init(FColor::Transparent,Capacity*4);
        SetMaterial(1,GetMaterial(0));
        CreateMeshSection(1,RainVertices,Indices,{},UV,RainColors,{},false);
    }
    if (!Raining) SetMeshSectionVisible(1,true);
    Raining=true;
    const FVector Drift=Wind*(55.+45.*Gust);
    const FTransform& Local=GetComponentTransform();
    int32 Written=0;
    for (auto& Drop : Rain)
    {
        const FVector V=Drift*Drop.Carry-FVector::UpVector*Drop.Terminal;
        auto& P=Drop.Location;
        P+=V*Delta;
        P.X=Coast::NearEye(P.X,Eye.X,Radius);
        P.Y=Coast::NearEye(P.Y,Eye.Y,Radius);
        P.Z=Coast::NearEye(P.Z,Eye.Z,Radius);
        const FVector Offset=P-Eye;
        const double Along=Offset|Forward;
        const double R2=Offset.SizeSquared();
        if (Along<65. || R2>Radius*Radius) continue;
        const float Fade=FMath::SmoothStep(65.f,235.f,float(Along))*
                         (1.f-FMath::SmoothStep(.54f,1.f,float(R2/(Radius*Radius))));
        // Close streaks cover more pixels. Soften them while retaining
        // thinner, more distant streaks against both slopes and ocean.
        const float Alpha=Drop.Opacity*Density*Fade*(.38f+.55f*FMath::SmoothStep(250.f,850.f,float(Along)));
        if (Alpha<.004f) continue;
        // A short shutter interval gives foreshortening looking along the fall.
        const FVector Travel=V-Forward*(Forward|V);
        const FVector X=Local.InverseTransformVector(Travel*.011);
        const FVector Y=Local.InverseTransformVector((Forward ^ Travel).GetSafeNormal()*Drop.Size);
        const FVector Center=Local.InverseTransformPosition(P);
        const FColor Tint=FLinearColor(.74f*Illumination,.86f*Illumination,Illumination,Alpha).ToFColor(false);
        for (int J=0;J<4;++J)
        {
            RainVertices[Written]=Center+(J&1 ? X:-X)+(J&2 ? Y:-Y);
            RainColors[Written++]=Tint;
        }
    }
    const FVector Anchor=Local.InverseTransformPosition(Eye);
    for (int32 I=Written; I<RainVertices.Num(); ++I)
    {
        RainVertices[I]=Anchor;
        RainColors[I]=FColor::Transparent;
    }
    UpdateMeshSection(1,RainVertices,{}, {},RainColors,{});
}
