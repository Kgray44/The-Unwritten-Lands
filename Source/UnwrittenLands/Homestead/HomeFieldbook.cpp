#include "HomeRepair.h"
#include "HomeFrame.h"
#include "../Architect/MillFieldbook.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "GameFramework/Pawn.h"

void FHomeRepairTool::Close()
{
    if (Page && Player.IsValid() && Viewport.IsValid())
        Viewport->RemoveViewportWidgetForPlayer(Player.Get(),Page.ToSharedRef());
    Page.Reset();
    Book.Input(Architect::Action::Cancel);
}

bool UHomeBuilder::AdjustBeam(const FHomePreview& Seen,int32 LengthDeltaMm,int32 UndoDirection,bool BypassHeld)
{
    if (!Mill || !Mill->Book.Open() || !HomeIntent::SameDraft(Seen,Placement()) ||
        UndoDirection < -1 || UndoDirection>1 || (UndoDirection && LengthDeltaMm)) return false;
    using A=Architect::Action;
    if (UndoDirection && !Mill->Book.Input(UndoDirection>0 ? A::Redo : A::Undo)) return false;
    if (LengthDeltaMm && !Mill->Book.Input(A::Length,LengthDeltaMm)) return false;
    Mill->Book.Input(A::HoldFree,BypassHeld ? 1 : 0);
    Mill->Manual=UndoDirection || LengthDeltaMm;
    ++Session;
    UpdatePreview();
    return true;
}

void UHomeBuilder::PreviewRepair()
{
    auto* PC=CastChecked<AHorizonController>(GetOwner());
    auto* H=Domain.Get();
    if (!H || !PC->GetPawn()) { Cancel(); return; }
    auto& Tool=*Mill;
    const auto& L=H->State();
    Draft={};
    Draft.World=L.World;
    Draft.Serial=L.Serial;
    Draft.Kind=EHomeKind::Beam;
    Good=false;
    PreviewSupport.Invalidate();
    Guidance.Reset();
    FVector Hit;
    HomeFrame::Trace(*PC,Hit);
    Tool.Origin=H->Island().GetActorLocation();
    Draft.Aim=Hit-Tool.Origin;
    const auto Host=H->Repair;
    FHomeOffer Latest;
    const bool Picked=Tool.Book.Open();
    if (!Host || (Picked && Tool.Source.Pin()!=Host) ||
        !Host->Inspect(*PC,Draft.Aim,Picked ? &Tool.Offer : nullptr,Latest,Guidance) ||
        (Picked && Latest!=Tool.Offer) || Latest.World!=LastWorld || Latest.Builder!=Author ||
        Latest.Site.HomeSerial!=uint64(L.Serial) || !HomeRepair::Check(L,Latest,HomeRepair::EPhase::Preview))
    {
        if (Picked) { Cancel(); return; }
        HideGhost();
        if (Guidance.IsEmpty()) Guidance=TEXT("Find delivered timber at a surveyed bay");
        return;
    }
    if (!Picked)
    {
        Tool.Source=Host;
        Tool.Offer=Latest;
        Tool.Book.Select(Latest.Site);
        Alignment=EHomeAlignment::Auto;
        Tool.Player=PC->GetLocalPlayer();
        Tool.Viewport=GetWorld()->GetGameViewport();
        if (!Tool.Player.IsValid() || !Tool.Viewport.IsValid()) { Cancel(); return; }
        Tool.Page=SNew(SMillFieldbook,PC,Mill);
        Tool.Viewport->AddViewportWidgetForPlayer(Tool.Player.Get(),Tool.Page.ToSharedRef(),5);
        ++Session;
    }
    const auto& S=Latest.Site;
    bool OnPlane=true;
    if (Tool.Book.Bypass() && !Tool.Manual)
    {
        FVector Eye;
        FRotator Look;
        PC->GetPlayerViewPoint(Eye,Look);
        Eye-=Tool.Origin;
        const FVector Ray=Look.Vector();
        const auto Previous=Tool.Book.View().Draft;
        OnPlane=Tool.Book.Aim({Eye.X,Eye.Y,Eye.Z},{Ray.X,Ray.Y,Ray.Z});
        if (Tool.Book.View().Draft!=Previous) ++Session;
    }
    const auto I=Tool.Book.View();
    const auto& Pose=I.Draft;
    auto Requested=Latest;
    Requested.AcrossMm=Pose.X;
    Tool.Obstruction.Reset();
    const auto Why=H->CheckRepair(*PC,Requested,Tool.Candidate,&Tool.Obstruction);
    const auto PreviousView=Tool.View;
    Tool.View=Architect::Inspect(I,S,15,[&](HomeSpan::Pose P)
    {
        if (P.Y || P.Size!=S.Stock) return HomeSpan::Block::Clear;
        if (P.X!=Pose.X)
        {
            FHomePiece Alternative;
            auto Other=Latest;
            Other.AcrossMm=P.X;
            return H->CheckRepair(*PC,Other,Alternative).IsEmpty() ?
                HomeSpan::Block::Clear : HomeSpan::Block::Collision;
        }
        return Why.IsEmpty() ? HomeSpan::Block::Clear : HomeSpan::Block::Collision;
    },OnPlane);
    if (!OnPlane) Tool.View.Fit.Reason=HomeSpan::Block::Aim;
    if (Tool.View.CanAlign!=PreviousView.CanAlign ||
        (Tool.View.CanAlign && Tool.View.Alternative!=PreviousView.Alternative)) ++Session;
    Good=Tool.View.Fit.Ready() && Why.IsEmpty();
    const auto Reason=Tool.View.Fit.Reason;
    Guidance=Reason==HomeSpan::Block::Collision && !Why.IsEmpty() ? Why :
        FString(UTF8_TO_TCHAR(Architect::Reason(Reason)));
    // Resolve sight on the game thread, never during Slate paint. The
    // shoulder camera cannot see through a wall on the walker's behalf.
    FVector Camera;
    FRotator ViewAngle;
    PC->GetPlayerViewPoint(Camera,ViewAngle);
    const auto Body=PC->GetPawn()->GetPawnViewLocation();
    const auto Local=Camera-Tool.Origin;
    const HomeSpan::Point View{Local.X,Local.Y,Local.Z};
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(HomeSeatSight),false,PC->GetPawn());
    const auto Exposed=[&](FVector Point)
    {
        const FVector End=Tool.Origin+Point;
        const auto Clear=[&](FVector From)
        {
            if (From.ContainsNaN() || End.ContainsNaN()) return false;
            FHitResult Hit;
            return !GetWorld()->LineTraceSingleByChannel(Hit,From,End,ECC_Visibility,Params) ||
                (!Hit.bStartPenetrating && Hit.Distance+.25>=FVector::Dist(From,End));
        };
        return Clear(Camera) && (Body.Equals(Camera,.1) || Clear(Body));
    };
    Tool.View.Left=S.Datum.Lip(View,S.Seats.Left,1,Tool.View.Fit.Left);
    Tool.View.Right=S.Datum.Lip(View,S.Seats.Right,-1,Tool.View.Fit.Right);
    Tool.LeftVisible=Exposed(HomeRepair::Vector(Tool.View.Left));
    Tool.RightVisible=Exposed(HomeRepair::Vector(Tool.View.Right));
    if (Tool.Obstruction.IsSet() && !Exposed(Tool.Obstruction.GetValue())) Tool.Obstruction.Reset();
    Tool.Message=Good && (!Tool.LeftVisible || !Tool.RightVisible) ?
        FString(TEXT("Both ends seated    ·    Step around to see the contact")) : Guidance;
    FHomePiece Show=Tool.Candidate;
    Show.Kind=EHomeKind::Beam;
    Show.At=HomeRepair::Vector(Tool.View.Centre);
    Show.Turn=uint8((S.Datum.Turn+Pose.Turn)%24);
    Show.MemberMm=HomeRepair::Size(Pose.Size);
    PreviewSupport=HomeRepair::Guid(S.Masonry);
    PreviewSocket=uint8(S.Socket);
    Draft.Turn=Show.Turn;
    if (Ghost.IsValid() && WasGood!=Good) HideGhost();
    if (!Ghost.IsValid())
    {
        Ghost=GetWorld()->SpawnActor<AHomeAssembly>();
        if (Ghost.IsValid()) Ghost->Make(*H,Show,true,Good);
    }
    else
    {
        Ghost->SetActorLocationAndRotation(Tool.Origin+Show.At,Show.Facing());
        Ghost->SetActorScale3D(FVector(1.,double(Show.MemberMm.Y)/Ghost->Piece.MemberMm.Y,1.));
    }
    WasGood=Good;
}
