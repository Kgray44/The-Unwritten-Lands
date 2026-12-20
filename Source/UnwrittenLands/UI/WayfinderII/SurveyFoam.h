#pragma once
#include "ProceduralMeshComponent.h"
#include "../../Verdant/Terra/ProvinceLanding.h"
#include "../../Horizon.h"

namespace WayfinderII::SurveyHost
{
// Visual white water on the existing survey film. Only the actual submitted
// wet triangles can carry a streak. No new levels, flow queries or buoyancy.
struct FSurveyFoam
{
    struct FTrack
    {
        TArray<FVector> Path;
        TArray<float> Clock;
        float Width,Phase;
        int32 Bubbles;
    };
    TArray<FTrack> Tracks;
    TArray<FVector> Vertices;
    TArray<FColor> Colours;
    TWeakObjectPtr<UProceduralMeshComponent> Film;
    double Time=0.;
    int32 Capacity=0;
    bool Reported=false;

    template<class Relief>
    bool Prepare(const Relief& Map,const Terra::Province::Ground& Ground)
    {
        if (!Map.Grid.Fall) return false;
        const auto& Site=*Map.Grid.Fall;
        const auto Course=Ground.Course(Site.Reach);
        const auto& Upper=Course[Site.Drop.Upper];
        const auto& Lower=Course[Site.Drop.Lower];
        const FVector2D Top(Upper.X,Upper.Y),Toe(Lower.X,Lower.Y);
        const double Run=(Toe-Top).Size();
        if (Run<.2 || Run>12. || Site.Terrain!=Ground.Digest()) return false;
        const FVector2D Down=(Toe-Top)/Run,Side(-Down.Y,Down.X);
        // Barycentrics in the same winding as Grid.Build. Every point must
        // be wet on the visible mesh and above the retained bed.
        const auto Point=[&](FVector2D XY,FVector& Out)
        {
            const int X=FMath::FloorToInt(XY.X),Y=FMath::FloorToInt(XY.Y);
            const double U=XY.X-X,V=XY.Y-Y;
            const int D=int(U+V>1.);
            const int First=Map.Grid.Offset(X+D,Y+D,D ? -1 : 1);
            if (First<0) return false;
            const double B=D ? 1.-V : V,C=D ? 1.-U : U;
            const double Weights[3]={1.-B-C,B,C};
            double Z=0.,Bed=0.;
            for (int J=0;J<3;++J)
            {
                const auto K=Map.Rock.ProcIndexBuffer[First+J];
                Z+=Weights[J]*Map.Stage[K];
                Bed+=Weights[J]*Map.Points[K].Z;
            }
            Out=FVector(100.*XY.X,100.*XY.Y,Z);
            return Z-Bed>8.;
        };
        FRandomStream Random(static_cast<int32>(Site.Layout&0x7fffffff));
        for (int Row=0;Row<56;++Row)
        {
            const double Across=((Row+Random.FRand())/56.-.5)*1.74;
            const double Offset=Across*(Across<0. ? Upper.RightM : Upper.LeftM);
            FTrack T;
            T.Phase=Random.FRand();
            T.Width=Random.FRandRange(8.f,25.f);
            const double Lead=.65+Random.FRand(),Tail=.75+1.8*Random.FRand();
            double Speed=1.8;
            for (int J=0;J<=96;++J)
            {
                const double Along=(Run+Lead+Tail)*J/96.-Lead;
                const double Spread=1.+.12*FMath::Clamp(Along/Run,0.,1.);
                FVector P;
                if (!Point(Top+Down*Along+Side*(Offset*Spread),P)) break;
                if (J)
                {
                    const auto Delta=(P-T.Path.Last())*.01;
                    const double Length=Delta.Size();
                    if (Delta.Z>.035 || Length<.001) break;
                    // Head converted to tangential velocity, with drag and
                    // a much shorter relaxation distance in the plunge pool.
                    const double Drag=Along>Run && -Delta.Z<.4*Length ? 3. : .055;
                    const double Next=FMath::Sqrt(FMath::Max(.81,
                        (Speed*Speed-19.6133*Delta.Z)*FMath::Exp(-Drag*Length)));
                    T.Clock.Add(float(T.Clock.Last()+2.*Length/(Speed+Next)));
                    Speed=Next;
                }
                else T.Clock.Add(0.f);
                T.Path.Add(P);
            }
            if (T.Path.Num()!=97 || T.Path[0].Z-T.Path.Last().Z<70.*Site.StageFallM) continue;
            T.Bubbles=Random.RandRange(20,34);
            Capacity+=4*T.Bubbles;
            Tracks.Add(MoveTemp(T));
        }
        if (!Tracks.Num()) return false;
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_FALL terrain=%016llx reach=%d paths=%d head_m=%.4f"),
            Site.Terrain,Site.Reach,Tracks.Num(),Site.StageFallM);
        return true;
    }

    static FVector At(const FTrack& T,double Age)
    {
        int Lo=0,Hi=T.Clock.Num()-1;
        while (Hi-Lo>1)
        {
            const int Mid=(Hi+Lo)/2;
            if (T.Clock[Mid]>Age) Hi=Mid;
            else Lo=Mid;
        }
        return FMath::Lerp(T.Path[Lo],T.Path[Hi],FMath::Clamp((Age-T.Clock[Lo])/(T.Clock[Hi]-T.Clock[Lo]),0.,1.));
    }

    void Draw(AActor& Host,AIsland& Island,FVector Origin,double Dt,bool Visible)
    {
        if (!Capacity || !Island.SprayMaterial) return;
        Time+=Dt;
        auto* Water=Film.Get();
        if (!Visible)
        {
            if (Water && Water->IsVisible()) Water->SetVisibility(false);
            return;
        }
        Vertices.Reset(Capacity);
        Colours.Reset(Capacity);
        const float Light=Island.HasFace() ? FMath::Clamp(Island.ClimateAt(Host.GetWorld()->GetTimeSeconds()).Light/8.f,.04f,1.f) : 1.f;
        for (const auto& T:Tracks)
        {
            const double Span=T.Clock.Last();
            for (int32 J=0;J<T.Bubbles;++J)
            {
                // Stable but irregular spacing along each strand. Preserve
                // travel time and downstream order through the wrap.
                const double Offset=.4*FMath::Sin(32.*T.Phase+J*7.61);
                const double Age=FMath::Fmod(Time+(T.Phase+(J+.45+Offset)/T.Bubbles)*Span,Span);
                const double Fade=FMath::Clamp(FMath::Min(Age,Span-Age)/(.14*Span),0.,1.);
                const double Radius=.044+.021*FMath::Sin(J*19.+T.Phase*28.);
                const FVector A=At(T,Age-Radius),B=At(T,Age+Radius);
                const FVector Dir=(B-A).GetSafeNormal();
                const FVector Side=FVector::CrossProduct(FVector::UpVector,Dir).GetSafeNormal();
                const FVector W=Side*(T.Width*(.84+.27*FMath::Cos(J*2.61+Age*4.)));
                const FVector Up=FVector::CrossProduct(Dir,W).GetSafeNormal()*(3.+2.*FMath::Sin(32.*Age+J));
                const FVector Drift=Side*(.64*T.Width*FMath::Sin(Age*5.+T.Phase*23.));
                const auto Tint=FLinearColor(.21f*Light,.29f*Light,.33f*Light,float(Fade*(.36+Radius*4.))).ToFColor(false);
                Vertices.Append({A+Up+Drift-W,A+Up+Drift+W,B+Up+Drift-W,B+Up+Drift+W});
                for (int I=0;I<4;++I) Colours.Add(Tint);
            }
        }
        if (!Water)
        {
            Water=NewObject<UProceduralMeshComponent>(&Host,NAME_None,RF_Transient);
            Water->SetAbsolute(true,true,true);
            Water->SetWorldLocation(Origin);
            Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Water->SetGenerateOverlapEvents(false);
            Water->SetCanEverAffectNavigation(false);
            Water->SetCastShadow(false);
            Water->SetMaterial(0,Island.SprayMaterial.Get());
            TArray<int32> Indices;
            TArray<FVector2D> UV;
            for (int I=0;I<Capacity;I+=4)
            {
                Indices.Append({I,I+2,I+1,I+1,I+2,I+3});
                UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(0,1),FVector2D(1,1)});
            }
            Water->CreateMeshSection(0,Vertices,Indices,{},UV,Colours,{},false);
            Water->RegisterComponent();
            Film=Water;
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_FOAM paths=%d vertices=%d registered=%d"),
                Tracks.Num(),Capacity,int(Water->IsRegistered()));
        }
        else
        {
            if (!Water->IsVisible()) Water->SetVisibility(true);
            Water->UpdateMeshSection(0,Vertices,{},{},Colours,{});
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (!Reported && FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")))
            {
                const auto* Section=Water->GetProcMeshSection(0);
                if (!Water->IsRegistered() || !Section || Section->ProcVertexBuffer.Num()!=Capacity) return;
                int Live=0;
                for (int I=0;I<Capacity;++I)
                {
                    if (Section->ProcVertexBuffer[I].Position!=Vertices[I] || Vertices[I].ContainsNaN()) return;
                    Live+=int(Section->ProcVertexBuffer[I].Color.A>0);
                }
                if (Live>0)
                {
                    UE_LOG(LogTemp,Display,TEXT("PROVINCE_FROTH vertices=%d visible_alpha=%d collision=%d"),
                        Capacity,Live,int(Water->GetCollisionEnabled()!=ECollisionEnabled::NoCollision));
                    Reported=true;
                }
            }
#endif
        }
    }
};
}
