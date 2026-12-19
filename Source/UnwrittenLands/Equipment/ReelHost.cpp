#include "ReelHost.h"
#include "../Horizon.h"
#include "../Engineering/WindwardWorkshop.h"
#include "../Tether/RefitTable.h"
#include "ReelStorage.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace ReelHost
{
struct FSession
{
    Tether::FRefitTable Bench;
    uint64 Binding=0,Key=0,Owner=0,Device=0;
    Offer Pending;
    bool Swap=false;
    ~FSession() { Bench.Clear(); }

    static UWindwardWorkshop* Station(AHorizonController* PC,uint64 Binding,bool CheckReach)
    {
        if (!IsInGameThread() || !IsValid(PC) || !Binding || !PC->HasAuthority() ||
            !PC->IsLocalController() || PC->GetNetMode()!=NM_Standalone || PC->GrappleInHand() ||
            PC->CoveDestination || PC->ReturningForest || !PC->GetWorld()) return nullptr;
        auto* H=PC->GetWorld()->GetSubsystem<UWindwardWorkshop>();
        if (!H || !H->Active(*PC) || H->Read().Seen.Binding!=Binding ||
            H->Read().Write.Status!=Ingenuity::Forge::Spatial::Result::Available ||
            (CheckReach && !H->RefitRoot(*PC,Binding))) return nullptr;
        return H;
    }
    static FSession* Resolve(AHorizonController* PC,uint64 Binding,uint64 Key,bool CheckReach)
    {
        auto* S=PC ? PC->Refit.Get() : nullptr;
        if (!S || !Key || S->Key!=Key || S->Binding!=Binding || PC->ReelEquipment.Device!=S->Device ||
            PC->ReelEquipment.OwnerId!=S->Owner || !Station(PC,Binding,CheckReach)) return nullptr;
        return S;
    }
    Access Here() const { return {Owner,Binding,Key,true}; }
    FView View(const Kit& Source) const
    {
        FView Out;
        Out.Installed=Source.Installed;
        Out.Session=Key;
        Out.Revision=Source.Installed.Revision;
        Out.MinLoadN=Out.MaxLoadN=Out.LoadN=R::TrialN;
        Out.TravelM=R::TrialM;
        const auto Parts=Source.Items();
        for (auto P:Parts)
        {
            if (!P.Instance) continue;
            FOption& V=Out.Parts.AddDefaulted_GetRef();
            V.Item=P;
            V.Label=UTF8_TO_TCHAR(R::Label(P.Definition));
            if (P.Definition==18 || P.Definition==30)
            {
                V.Roles=1;
                for (auto Other:Parts)
                    if (Other.Definition==90-P.Definition) V.Mate=Other.Instance;
                if (!V.Mate) V.Block=TEXT("Matching wheel missing");
            }
            else if (P.Definition==60 || P.Definition==72) V.Roles=2;
            else V.Roles=(P.Definition==10 || P.Definition==11) ? 4 : 8;
        }
        return Out;
    }
    static FReply Apply(APlayerController& Base,uint64 Binding,uint64 Key,uint64 Token,bool Fit)
    {
        FReply Out;
        auto* PC=Cast<AHorizonController>(&Base);
        auto* S=Resolve(PC,Binding,Key,true);
        Kit K;
        if (!S || !Unpack(PC->ReelEquipment,K)) return Out;
        Out.View=S->View(K);
        Out.Reason=TEXT("This offer expired");
        if (S->Swap!=Fit) return Out;
        if (Fit)
        {
            if (!S->Pending.Fit(S->Here(),Token,K)) return Out;
            Out.Quote.After=R::Inspect(R::Field(),K.Installed);
            Out.Reason=TEXT("Parts fitted");
        }
        else
        {
            const auto Run=S->Pending.Pull(S->Here(),Token,K);
            if (Run.State==R::Result::Invalid) return Out;
            Out.Quote.Before=Run;
            Out.Seconds=Run.Seconds;
            Out.TravelM=Run.DistanceM;
            Out.Reason=UTF8_TO_TCHAR(Run.Why);
        }
        // No yields or world mutation between permission and publication.
        if (!Pack(K,PC->ReelEquipment)) return Out;
        Out.Accepted=true;
        if (!Fit) S->Bench.Trial(Out.Quote.Before);
        Out.View=S->View(K);
        PC->ForceNetUpdate();
        const auto& B=K.Installed;
        UE_LOG(LogTemp,Display,TEXT("REEL_BENCH fit=%d device=%llu revision=%llu driver=%llu driven=%llu drum=%llu cord=%llu load=%.2f travel=%.5f input=%.5f remaining=%.5f reason=%s"),
            int(Fit),B.Device,B.Revision,B.Driver.Definition,B.Driven.Definition,B.Spool.Definition,
            B.Line.Definition,R::TrialN,Out.TravelM,Out.Quote.Before.InputJ,B.EnergyJ,*Out.Reason);
        return Out;
    }
};

bool FAccess::Open(APlayerController& Base,uint64 Binding,FView& Out)
{
    Out={};
    auto* PC=Cast<AHorizonController>(&Base);
    auto* H=FSession::Station(PC,Binding,true);
    Kit K;
    if (!H || PC->Refit || !PC->EnsureReel() || !Unpack(PC->ReelEquipment,K))
    {
        Out.Reason=TEXT("Stow the grapple and stop the workbench first");
        return false;
    }
    auto S=MakeShared<FSession>();
    S->Key=Fresh();
    S->Binding=Binding;
    S->Owner=K.Installed.Owner;
    S->Device=K.Installed.Device;
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
    if (!S->Key || !Finish || !S->Bench.Build(H->RefitRoot(Base,Binding),Finish,H->Frame(),
            R::Inspect(R::Field(),K.Installed))) return false;
    Out=S->View(K);
    PC->Refit=S;
    UE_LOG(LogTemp,Display,TEXT("REEL_OPEN device=%llu revision=%llu energy=%.5f"),S->Device,Out.Revision,K.Installed.EnergyJ);
    return true;
}

bool FAccess::Current(APlayerController& Base,uint64 Binding,uint64 Key,uint64 Revision)
{
    auto* PC=Cast<AHorizonController>(&Base);
    return FSession::Resolve(PC,Binding,Key,false) && PC->ReelEquipment.Revision==Revision;
}
void FAccess::Close(APlayerController& Base,uint64 Binding,uint64 Key)
{
    auto* PC=Cast<AHorizonController>(&Base);
    if (PC && PC->Refit && PC->Refit->Key==Key && PC->Refit->Binding==Binding) PC->Refit.Reset();
}
Tether::FRefitTable* FAccess::Table(APlayerController& Base,uint64 Binding,uint64 Key)
{
    auto* S=FSession::Resolve(Cast<AHorizonController>(&Base),Binding,Key,false);
    return S ? &S->Bench : nullptr;
}

FQuote FAccess::Quote(APlayerController& Base,uint64 Binding,const FDraft& Draft)
{
    FQuote Out;
    auto* PC=Cast<AHorizonController>(&Base);
    auto* S=FSession::Resolve(PC,Binding,Draft.Session,true);
    if (!S) return Out;
    S->Pending={};
    Kit K,Next;
    if (Draft.LoadN!=R::TrialN || Draft.TravelM!=R::TrialM ||
        !Unpack(PC->ReelEquipment,K) || K.Installed.Revision!=Draft.Revision) return Out;
    const auto& B=K.Installed;
    Out.Before=R::Inspect(R::Field(),B,R::TrialN,R::TrialM);
    Order Pick{Draft.Driver,Draft.Driven,Draft.Spool,Draft.Line};
    S->Swap=Pick.Driver!=B.Driver.Instance || Pick.Driven!=B.Driven.Instance ||
        Pick.Spool!=B.Spool.Instance || Pick.Line!=B.Line.Instance;
    if (S->Swap)
    {
        const auto Checked=Exchange(K,Pick,Next);
        if (Checked.State!=R::Result::Ready)
        {
            Out.Reason=UTF8_TO_TCHAR(Checked.Why);
            return Out;
        }
        Out.After=R::Inspect(R::Field(),Next.Installed,R::TrialN,R::TrialM);
    }
    else Out.After=Out.Before;
    Out.Token=Fresh();
    S->Pending={S->Here(),Out.Token,K,Pick};
    Out.CanFit=Out.Token && S->Swap;
    Out.CanTry=Out.Token && !S->Swap;
    Out.Reason=UTF8_TO_TCHAR(Out.After.Why);
    return Out;
}
FReply FAccess::Commit(APlayerController& PC,uint64 Binding,uint64 Key,uint64 Token)
{
    return FSession::Apply(PC,Binding,Key,Token,true);
}
FReply FAccess::TryLoad(APlayerController& PC,uint64 Binding,uint64 Key,uint64 Token)
{
    return FSession::Apply(PC,Binding,Key,Token,false);
}
}
