#include "Wake.h"
#include "Dugout.h"
#include "../Hydrology/WaterQuery.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

UMaterialInterface* ADugout::SurfaceLight(UMaterialInterface* Spray)
{
    // One local instance for both contact meshes. Never alter the coast
    // or another canoe, and preserve the precision of dark vertex colours.
    if (!ReflectedSpray)
    {
        auto* LocalSpray=UMaterialInstanceDynamic::Create(Spray,this);
        LocalSpray->SetScalarParameterValue(TEXT("Brightness"),ReflectionBrightness);
        ReflectedSpray=LocalSpray;
    }
    return ReflectedSpray.Get();
}

void ADugout::RefreshWake()
{
    namespace W=Driftwood::Wake;
    using Driftwood::V;
    const auto* Coast=Island();
    const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
    const FVector OriginCm=GetActorLocation();
    if (!FApp::CanEverRender() || !Coast || Coast->WorldId!=Identity || !Coast->Ready ||
        !Camera || !Coast->SprayMaterial || Coast->SprayDensity<=0.f || WakeContrast<=0.f ||
        FVector::DistSquared(Camera->GetCameraLocation(),OriginCm)>4500.*4500.)
    {
        if (Ripples->IsVisible()) Ripples->SetVisibility(false);
        if (Foam.started) Foam={};
        return;
    }
    // Schedule cosmetic updates on local game time. Stroke phase and
    // every water reading use the shared server time. No simulation writes.
    const double Local=GetWorld()->GetTimeSeconds();
    if (Local<LastWake+W::Interval) return;
    LastWake=Local;
    TRACE_CPUPROFILER_EVENT_SCOPE(Driftwood_SurfaceTrail);
    const double Now=Clock();
    const auto ToV=[](const FVector& P){return V{P.X*.01,P.Y*.01,P.Z*.01};};
    const auto Cm=[](V P){return FVector(P.x*100.,P.y*100.,P.z*100.);};
    W::Surface WakeSurface;
    Foam.place(WakeSurface);
    WakeSurface.origin=ToV(OriginCm);
    WakeSurface.forward=ToV(GetActorForwardVector())*100.;
    WakeSurface.right=ToV(GetActorRightVector())*100.;
    // Twelve cosmetic water readings maximum, including both paddles.
    // Reuse the sheet for every expanding crest, leaving all twelve
    // authority stations and the two blade force samples unchanged.
    for (int I=0;I<W::Surface::StationsX;++I)
    for (int J=0;J<W::Surface::StationsY;++J)
    {
        const auto Q=Confluence::At(*Coast,Cm(WakeSurface.site(I,J)));
        if (Q.World!=Identity || Q.ServerSeconds!=Now || !Q.SurfaceM || !Q.CombinedParticleMps ||
            Q.DepthM<=.015) continue;
        auto& Cell=WakeSurface.cells[I][J];
        Cell.wet=true;
        Cell.level=*Q.SurfaceM;
        if (Q.Normal && Q.Normal->Z>.5)
            Cell.gradient={-Q.Normal->X/Q.Normal->Z,-Q.Normal->Y/Q.Normal->Z,0.};
        Cell.depth=Q.DepthM;
        const auto& Flow=*Q.CombinedParticleMps;
        Cell.flow={Flow.X,Flow.Y,0.};
        if (Q.SurfaceDriftEstimateMps)
            Cell.drift={Q.SurfaceDriftEstimateMps->X,Q.SurfaceDriftEstimateMps->Y,0.};
    }
    Foam.travel(WakeSurface,Now);
    const auto& Frame=Timber->GetComponentTransform();
    for (int I=0;I<2;++I)
    {
        const auto S=Stroke(I,Now);
        // Board, leave and centre-bench changes can happen between two
        // cosmetic updates. Keep existing water marks at their old sites.
        if (WakeRider[I].Get()!=Seats[I].Rider.Get() || WakeBench[I]!=S.seat)
        {
            Foam.blade[I]={};
            WakeRider[I]=Seats[I].Rider.Get();
            WakeBench[I]=S.seat;
        }
        const auto BeforeIn=Foam.entries,BeforeOut=Foam.exits;
        const V Blade=ToV(Frame.TransformPosition(Cm(S.blade())));
        const V Axis=ToV(Frame.TransformVectorNoScale(Cm(S.shaft())));
        // Keep observing a wet tip until it breaks free on recovery.
        const bool ObserveBlade=S.riding && (!S.changing() || S.time()>=-.12);
        Foam.dip(WakeSurface,I,ObserveBlade,Blade,Axis,S.side,S.speed(),S.active() && !S.changing());
        if (bReport && (BeforeIn!=Foam.entries || BeforeOut!=Foam.exits))
            UE_LOG(LogTemp,Display,TEXT("DRIFT splash seat=%d side=%d edge=%s age=%.3f stroke=%.3f"),
                I,S.side,BeforeIn!=Foam.entries ? TEXT("in"):TEXT("out"),S.time(),Seats[I].Start);
    }
    ++WakeFrames;
    const bool First=Crests.IsEmpty();
    if (First)
    {
        Crests.SetNumZeroed(W::Vertices);
        Reflections.SetNumZeroed(W::Vertices);
    }
    // Never bridge the end of a wake to the mesh origin. Collapse unused
    // rows of each fixed strip and make their end faces fully transparent.
    bool Used[W::Strips*W::Rows]{};
    const float Light=FMath::Clamp(Coast->DaylightWeight(),.025f,1.f);
    const float Amount=WakeContrast*FMath::Min(1.f,Coast->SprayDensity);
    int VisibleCrests=0;
    W::draw(WakeSurface,Foam,[&](int K,const W::Vertex& P)
    {
        const float Alpha=Amount*float(P.alpha);
        const float Shine=float(P.light)*Light;
        Crests[K]=Cm(P.point)-OriginCm;
        Reflections[K]=FLinearColor(.006f+.49f*Shine,.018f+.63f*Shine,
                                     .022f+.67f*Shine,Alpha).ToFColor(false);
        // Keep zero-alpha end rows on the water. Collapsing those onto
        // their neighbours would cut the last lit row off squarely.
        if (P.wet) Used[K/W::Lanes]=true;
        if (Reflections[K].A>1) ++VisibleCrests;
    });
    for (int S=0;S<W::Strips;++S)
    for (int I=0;I<W::Rows;++I)
    {
        const int Row=S*W::Rows+I;
        if (Used[Row]) continue;
        const int Adjacent=I>0 && Used[Row-1] ? Row-1 : I+1<W::Rows && Used[Row+1] ? Row+1:-1;
        // A lone missing row collapses towards its predecessor. The
        // edge from there to the next wet row still spans the dry gap.
        // Make both ends of that edge transparent, including the copied
        // first/last sample on a closed ring. Two dry rows already do this.
        if (I>0 && I+1<W::Rows && Used[Row-1] && Used[Row+1])
        {
            auto Cap=[&](int R)
            {
                for (int J=0;J<W::Lanes;++J)
                {
                    auto& Colour=Reflections[R*W::Lanes+J];
                    if (Colour.A>1) --VisibleCrests;
                    Colour.A=0;
                }
            };
            Cap(Row+1);
            if (S<W::Rings*2 && I+1==W::Rows-1) Cap(S*W::Rows);
        }
        for (int J=0;J<W::Lanes;++J)
        {
            Crests[Row*W::Lanes+J]=Adjacent>=0 ? Crests[Adjacent*W::Lanes+J]:FVector::ZeroVector;
            Reflections[Row*W::Lanes+J]=FColor::Transparent;
        }
    }
    PeakCrest=FMath::Max(PeakCrest,VisibleCrests);
    Ripples->SetWorldLocation(OriginCm);
    if (First)
    {
        TArray<FVector2D> UV;
        UV.Reserve(W::Vertices);
        for (int K=0;K<W::Vertices;++K)
            UV.Emplace(.5+.18*(K%W::Lanes-2),.5);
        TArray<int32> Index;
        Index.Reserve(W::Strips*W::Sectors*(W::Lanes-1)*6);
        for (int S=0;S<W::Strips;++S)
        for (int I=1;I<W::Rows;++I)
        for (int J=1;J<W::Lanes;++J)
        {
            const int A=(S*W::Rows+I-1)*W::Lanes+J-1,B=A+W::Lanes;
            Index.Append({A,B,B+1,A,B+1,A+1});
        }
        Ripples->SetMaterial(0,SurfaceLight(Coast->SprayMaterial));
        Ripples->CreateMeshSection(0,Crests,Index,{},UV,Reflections,{},false);
    }
    else if (VisibleCrests) Ripples->UpdateMeshSection(0,Crests,{},{},Reflections,{});
    if (Ripples->IsVisible()!=(VisibleCrests>0)) Ripples->SetVisibility(VisibleCrests>0);
}
