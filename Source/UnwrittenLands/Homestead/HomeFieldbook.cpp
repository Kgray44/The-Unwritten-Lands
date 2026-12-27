#include "HomeRepair.h"
#include "HomeFrame.h"
#include "../Architect/MillFieldbook.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"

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
        Latest.Site.HomeSerial!=uint64(L.Serial) || !HomeRepair::Check(L,Latest,false,true))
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
    const auto* Base=L.Find(HomeRepair::Guid(S.Masonry));
    const auto At=HomeRepair::Vector(S.Datum.Member({S.Stock}));
    if (Tool.Book.Bypass() && !Tool.Manual && Base)
    {
        const auto V=FRotator(0,15.*S.Datum.Turn,0).UnrotateVector(Draft.Aim-At);
        if (!V.ContainsNaN() && V.GetAbsMax()<=500.)
        {
            // Pull the right end while keeping the left datum, then slide across.
            const int32 Length=FMath::Clamp(FMath::RoundToInt(S.Stock.Length*.5-V.Y*10.),1,S.Stock.Length);
            const auto Previous=Tool.Book.View().Draft;
            Tool.Book.Drag(FMath::RoundToInt(V.X*10.),(S.Stock.Length-Length)/2,Length);
            if (Tool.Book.View().Draft!=Previous) ++Session;
        }
    }
    const auto I=Tool.Book.View();
    const auto& Pose=I.Draft;
    auto Requested=Latest;
    Requested.AcrossMm=Pose.X;
    const auto Why=H->CheckRepair(*PC,Requested,Tool.Candidate);
    Tool.View=Architect::Inspect(I,S,15,[&](HomeSpan::Pose P)
    {
        if (P.Y || P.Size!=S.Stock) return HomeSpan::Block::Clear;
        if (P.X!=Pose.X)
        {
            FHomePiece Alternative;
            auto Centred=Latest;
            Centred.AcrossMm=0;
            return H->CheckRepair(*PC,Centred,Alternative).IsEmpty() ?
                HomeSpan::Block::Clear : HomeSpan::Block::Collision;
        }
        return Why.IsEmpty() ? HomeSpan::Block::Clear : HomeSpan::Block::Collision;
    });
    Good=Tool.View.Fit.Ready() && Why.IsEmpty();
    const auto Reason=Tool.View.Fit.Reason;
    Guidance=Reason==HomeSpan::Block::Collision && !Why.IsEmpty() ? Why :
        FString(UTF8_TO_TCHAR(Architect::Reason(Reason)));
    Tool.Message=Guidance;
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
