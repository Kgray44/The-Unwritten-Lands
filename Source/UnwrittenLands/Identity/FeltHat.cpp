#include "IdentityFitting.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
// Original spun felt profiles in centimetres, from bound edge to crown.
// The rolled lip, ribbon and pinched top share one two-sided wool section.
struct FRing
{
    double Radius, Height, Shade;
    bool Ribbon=false;
};

void CutFelt(UProceduralMeshComponent& Mesh,uint8 Style)
{
    const bool Wide=Style==1, Rain=Style==3, Reed=Style==4;
    const double Edge=Rain ? 21.2 : Reed ? 19.6 : Wide ? 22.5 : 17.3;
    const FRing Pattern[]={
        {Edge-.5,8.4,.46},{Edge,8.7,.71},{Edge-.1,9.,1.},{Edge-.55,8.98,.88},
        {Edge-.82,8.84,.55},{14.3,9.62,.84},{14.15,9.87,.45},
        {14.3,10.,.9,true},{14.,12.5,.92,true},{13.72,12.62,.54},
        {13.35,15.,.87},{12.6,17.6,.98},{11.7,19.52,1.},
        {10.4,20.36,.97},{8.9,20.62,1.},{7.6,20.25,.95},
        {6.,19.68,.86},{4.,19.42,.76},{.01,19.32,.8}};
    constexpr int Sides=48;
    TArray<FVector> Points,Normals;
    TArray<int32> Faces;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Tint;
    constexpr int VertexCount=(Sides+1)*UE_ARRAY_COUNT(Pattern);
    Points.Reserve(VertexCount);
    Normals.Reserve(VertexCount);
    UV.Reserve(VertexCount);
    Tint.Reserve(VertexCount);
    Faces.Reserve(Sides*(UE_ARRAY_COUNT(Pattern)-1)*6);
    auto Point=[&](int Row,double A){
        const FRing P=Pattern[Row];
        const double X=FMath::Cos(A),Y=FMath::Sin(A);
        const double Brim=FMath::Max(0.,(P.Radius-14.3)/(Edge-14.3));
        // Rain sheds toward the nape. Reed has one sharply turned side
        // and a rounder crown. Keep Wren's inner band and temple clearance.
        const double Curl=Rain ? -1.65+1.05*X : Reed ? .32+3.8*FMath::Square(FMath::Max(0.,Y)) :
            Wide ? 1.1*Y*Y-.46*X : 1.8*Y*Y+.45*X;
        const double Rise=Reed && Row>=14 ? .38*(Row-13) : 0.;
        const double Dent=Wide ? .12*FMath::SmoothStep(13.,19.,P.Height)*FMath::Max(0.,X)*FMath::Square(FMath::Sin(2.*A)) : 0.;
        const double Radius=P.Radius*(1.-Dent);
        return FVector(X*Radius*1.04-.32,Y*Radius*.934,
            P.Height+Rise+Curl*Brim+.26*Y+.35*FMath::Sin(3.*A)*Brim);
    };
    for (int R=0; R<int(UE_ARRAY_COUNT(Pattern)); ++R)
    {
        for (int S=0; S<=Sides; ++S)
        {
            const double A=2.*UE_DOUBLE_PI*S/Sides;
            Points.Add(Point(R,A));
            const auto Along=Point(R,A+.001)-Point(R,A-.001);
            const auto Across=Point(FMath::Min(R+1,int(UE_ARRAY_COUNT(Pattern))-1),A)-Point(FMath::Max(R-1,0),A);
            Normals.Add(FVector::CrossProduct(Along,Across).GetSafeNormal());
            UV.Add(FVector2D(.10+.80*S/Sides,.1+R*.031));
            const auto P=Pattern[R];
            Tint.Add(FLinearColor(0.f,float(P.Shade),P.Ribbon ? .76f : 0.f,1.f));
            if (!S || !R) continue;
            const int I=Points.Num()-1;
            Faces.Append({I-Sides-2,I-1,I, I-Sides-2,I,I-Sides-1});
        }
    }
    Mesh.CreateMeshSection_LinearColor(0,Points,Faces,Normals,UV,Tint,{},false,false);
}

}

#if WITH_EDITOR
namespace Identity::Cards
{
void BuildFelt(UProceduralMeshComponent& Mesh,uint8 Style)
{
    CutFelt(Mesh,Style);
}
}
#endif

void UIdentityFitting::Millinery(uint8 Style)
{
    if (Style==HatStyle) return;
    if (!Style)
    {
        SetComponentTickEnabled(false);
        if (Headwear) Headwear->DestroyComponent();
        Felt=nullptr;
        Headwear=nullptr;
        HatStyle=0;
        return;
    }
    if (!Headwear)
    {
        Headwear=NewObject<UProceduralMeshComponent>(GetOwner(),NAME_None,RF_Transient);
        Headwear->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Headwear->SetCanEverAffectNavigation(false);
        Headwear->SetGenerateOverlapEvents(false);
        Headwear->SetOwnerNoSee(Dress->Portrait->bOwnerNoSee);
        Headwear->SetCastHiddenShadow(true);
        Headwear->SetCullDistance(HatCullDistance);
        Headwear->SetupAttachment(Dress->Portrait);
        Headwear->RegisterComponent();
        Felt=Headwear->CreateDynamicMaterialInstance(0,Dress->Wool);
    }
    if (Felt) Felt->SetVectorParameterValue(TEXT("Patinated brass"),Style==1 ?
        FLinearColor(.012f,.006f,.003f) : FLinearColor(.19f,.103f,.038f));
    CutFelt(*Headwear,Style);
    HatStyle=Style;
    LastWet=-1;
    DampFelt();
    SetComponentTickEnabled(true);
}

void UIdentityFitting::DampFelt()
{
    if (!Felt || !HatStyle) return;
    const int Wet=FMath::RoundToInt(64.f*Dress->HairWetness);
    if (Wet==LastWet) return;
    LastWet=Wet;
    const auto Dye=Identity::Options(Identity::Hat)[HatStyle].Tint*(1.f-.47f*Wet/64.f);
    Felt->SetVectorParameterValue(TEXT("Juniper"),Dye);
    Felt->SetVectorParameterValue(TEXT("Lining"),Dye*.79f);
}

void UIdentityFitting::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Type,Tick);
    if (!IsValid(Headwear) || !Ready()) return;
    if (Headwear->bOwnerNoSee!=Dress->Portrait->bOwnerNoSee)
        Headwear->SetOwnerNoSee(Dress->Portrait->bOwnerNoSee);
    if (Headwear->WasRecentlyRendered(.5f)) DampFelt();
}
