#pragma once
#if WITH_EDITOR
#include "ForgeStation.h"
namespace Ingenuity::Forge
{
inline bool FStation::Record(bool Saving)
{
    if (C.Holding || C.Draft.Count || C.Lead.A || (Saving && SwitchMotion.Pending)) return false;
    std::vector<uint8> Data;
    if (Saving && !Save(C.Built,C.Power,OwnerId,SiteId,Data)) return false;
    if (Automated)
    {
        FString Dir;
        const TCHAR* Args=FCommandLine::Get();
        if (!FParse::Param(Args,TEXT("SaveToUserDir")) ||
            !FParse::Value(Args,TEXT("UserDir="),Dir) || Dir.IsEmpty() || FPaths::IsRelative(Dir)) return false;
        FPaths::NormalizeDirectoryName(Dir);
        const FString Leaf=FPaths::GetCleanFilename(Dir);
        if (Leaf.Len()!=27 || !Leaf.StartsWith(TEXT("IGE03-Forge-")) || Leaf[20]!='-') return false;
        for(int I=12;I<27;++I) if (I!=20 && !FChar::IsDigit(Leaf[I])) return false;
        const auto File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Assembly.igf"));
        if (!FPaths::IsUnderDirectory(File,Dir)) return false;
        auto& Files=IFileManager::Get();
        if (Saving)
        {
            if (Restart || Files.FileExists(*File) || Data.size()>65536 ||
                !FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Data.data(),int64(Data.size())),*File,
                    &Files,FILEWRITE_NoReplaceExisting) || Files.FileSize(*File)!=int64(Data.size())) return false;
        }
        else
        {
            TArray<uint8> Buffer;
            auto Handle=TUniquePtr<FArchive>(Files.CreateFileReader(*File));
            const int64 Total=Handle ? Handle->TotalSize() : -1;
            if (Total<=0 || Total>int64(RecordDetail::Maximum)) return false;
            Buffer.SetNumUninitialized(int32(Total));
            Handle->Serialize(Buffer.GetData(),Buffer.Num());
            if (Handle->IsError() || Handle->Tell()!=Total || Handle->TotalSize()!=Total) return false;
            Data.assign(Buffer.GetData(),Buffer.GetData()+Buffer.Num());
            if (!Restart && Data!=Stored) return false;
        }
        UE_LOG(LogTemp,Display,TEXT("INGENUITY FORGE file %s size=%d"),Saving ? TEXT("write") : TEXT("read"),int32(Data.size()));
    }
    else if (!Saving) Data=Stored;
    if (Saving) { Stored=MoveTemp(Data); return true; }
    Layout Next;
    Motion Run;
    Train Graph;
    if (!Load(Data,OwnerId,SiteId,Next,Run,Graph)) return false;
    if (Restart)
    {
        // The first load in a new process must reproduce the exact rig,
        // including its identity, mounting positions, angles and topology.
        std::vector<uint8> Canonical;
        if (C.Built.Count!=0 || !Save(Next,Run,OwnerId,SiteId,Canonical) || Canonical!=Data) return false;
        Stored=MoveTemp(Canonical);
    }
    C.Change(Next,Next.Count-1);
    C.Network=Graph; C.Power=Run;
    SwitchMotion={};
    return true;
}
inline bool FStation::Key(APlayerController& PC,const FInputKeyEventArgs& Event)
{
    const auto K=Event.Key;
    if (Event.Event!=IE_Pressed && Event.Event!=IE_Repeat) return false;
    if (K==EKeys::Zero || (K==EKeys::A && !WaterMode))
    {
        if (Event.Event==IE_Repeat) return true;
        if (WaterMode)
        {
            if (Water.Rig.Held) Water.Rig.Cancel();
            Water.Clear();
            WaterMode=false;
        }
        else if (TackleMode)
        {
            Swap(Look,TackleLook);
            View(PC);
            if (Tackle.Kit.Held) Tackle.Kit.Cancel();
            Tackle.Clear();
            TackleMode=false;
        }
        else
        {
            if (C.Holding || C.Lead.A || C.Draft.Count) C.Cancel();
            Follow=false;
            for (auto& Model:Bodies) Model.Clear();
            for (auto& Path:Paths) Path.Clear();
            for (int I=0;I<=MaxWires;++I) LeadView(I,nullptr);
            Shown=MovingId=0;
            WaterMode=K==EKeys::Zero;
            TackleMode=!WaterMode;
            if (TackleMode) {Swap(Look,TackleLook);View(PC);}
        }
        Dirty=true;
        return true;
    }
    if ((WaterMode || TackleMode) && K!=EKeys::Q && K!=EKeys::E)
    {
        const bool Used=WaterMode ? Water.Key(K,Event.Event==IE_Repeat) : Tackle.Key(K,Event.Event==IE_Repeat);
        Dirty|=Used;
        return Used;
    }
    if (C.Power.Turning && C.Power.Debt>=1./120. && K!=EKeys::SpaceBar &&
        K!=EKeys::Q && K!=EKeys::E && K!=EKeys::H)
    {
        C.Note="Catching up   Space to brake";
        return true;
    }
    const bool Repeat=Event.Event==IE_Repeat;
    const int Sign=PC.IsInputKeyDown(EKeys::LeftShift) || PC.IsInputKeyDown(EKeys::RightShift) ? -1 : 1;
    const double Step=C.Fine ? .1 : 10.;
    const double Depth=C.Fine ? .1 : 1.;
    bool Handled=true;
    if (K==EKeys::Left) C.Translate({0.,-Step,0.});
    else if (K==EKeys::Right) C.Translate({0.,Step,0.});
    else if (K==EKeys::Down) C.Translate({0.,0.,-Step});
    else if (K==EKeys::Up) C.Translate({0.,0.,Step});
    else if (K==EKeys::PageUp) C.Translate({Depth,0.,0.});
    else if (K==EKeys::PageDown) C.Translate({-Depth,0.,0.});
    else if (K==EKeys::Equals || K==EKeys::Add) C.Variant(1);
    else if (K==EKeys::Hyphen || K==EKeys::Subtract) C.Variant(-1);
    else if (K==EKeys::Q || K==EKeys::E)
    {
        Look=FMath::Clamp(Look+(K==EKeys::E ? .16 : -.16),-.64,.64);
        View(PC);
    }
    else if (K==EKeys::X || K==EKeys::Y || K==EKeys::Z || K==EKeys::J)
    {
        if (!C.Holding) C.Edit();
        if (C.Holding)
        {
            double& Angle=K==EKeys::Y ? C.Raw.Tilt : K==EKeys::Z ? C.Raw.Yaw : C.Raw.Spin;
            const double Amount=K==EKeys::J ? .5/C.Raw.Teeth.Count : (C.Fine ? .1 : 5.)/360.;
            Angle=std::remainder(Angle+Sign*Tau*Amount,Tau);
            C.PlacePreview();
        }
    }
    else if (Repeat) return false;
    else if (K==EKeys::One) C.Pick(Kind::Gear);
    else if (K==EKeys::Two) C.Pick(Kind::Shaft);
    else if (K==EKeys::Three) C.Pick(Kind::Bearing);
    else if (K==EKeys::Four) C.Pick(Kind::Crank);
    else if (K==EKeys::Five) C.Pick(Kind::Generator);
    else if (K==EKeys::Six) C.Pick(Kind::Flywheel);
    else if (K==EKeys::Seven) C.Pick(Kind::Brake);
    else if (K==EKeys::Eight) C.Pick(Kind::Sprocket);
    else if (K==EKeys::Nine) C.Pick(Kind::Pulley);
    else if (K==EKeys::Comma) C.Pick(Kind::Lamp);
    else if (K==EKeys::Period) C.Pick(Kind::Switch);
    else if (K==EKeys::Slash) SwitchMotion.Press(C);
    else if (K==EKeys::MiddleMouseButton && !C.Holding && !C.Lead.A && !C.Draft.Count)
    {
        // Pick the closest visible cable segment in viewport pixels.
        float X=0.f,Y=0.f;
        if (!PC.GetMousePosition(X,Y)) return false;
        const FVector2D Cursor(X,Y);
        double Best=18.*18.;
        int Hit=INDEX_NONE;
        for (int I=0;I<C.Built.Wires;++I)
        {
            auto& Cord=Cords[I].Span;
            if (!IsValid(Cord.Mesh) || !Cord.Mesh->IsVisible()) continue;
            FVector2D Previous{};
            bool Prior=false;
            for (const auto& P:Cord.Body.Nodes)
            {
                FVector2D Pt;
                const bool Valid=PC.ProjectWorldLocationToScreen(
                    Root->GetComponentTransform().TransformPosition(FVector(P.X,P.Y,P.Z)),Pt);
                if (Valid && Prior)
                {
                    const FVector2D Axis=Pt-Previous;
                    const double Along=FMath::Clamp(FVector2D::DotProduct(Cursor-Previous,Axis)/
                        FMath::Max(.0001,Axis.SizeSquared()),0.,1.);
                    const double Gap=(Cursor-Previous-Along*Axis).SizeSquared();
                    if (Gap<Best) {Best=Gap;Hit=I;}
                }
                Prior=Valid;
                if (Valid) Previous=Pt;
            }
        }
        if (Hit!=INDEX_NONE) Cords[Hit].Span.Kick({-160.,0.,120.});
        C.Note=Hit==INDEX_NONE ? "Point at a fitted cable" : "Released cable";
    }
    else if (K==EKeys::LeftBracket || K==EKeys::RightBracket) C.Contact(K==EKeys::LeftBracket ? 0 : 1);
    else if (K==EKeys::Tab) C.Cycle(Sign);
    else if (K==EKeys::V) C.Edit();
    else if (K==EKeys::D) C.Edit(true);
    else if (K==EKeys::Delete) C.Remove();
    else if (K==EKeys::BackSpace || K==EKeys::RightMouseButton) {C.Cancel(); Follow=false;}
    else if (K==EKeys::R && !C.Power.Turning) C.Turn();
    else if (K==EKeys::SpaceBar || K==EKeys::R)
    {
        if (C.Power.Turning) {C.Power.Brake(); C.Note="Braking";}
        else {C.Halt(); C.Note="Braked";}
    }
    else if (K==EKeys::U) C.History(false);
    else if (K==EKeys::I) C.History(true);
    else if (K==EKeys::B) C.RouteWheel();
    else if (K==EKeys::N) C.Tension(Sign);
    else if (K==EKeys::K)
    {
        if (C.Power.Turning && C.Power.Omega>0. && C.Network.Generator>0. && C.Power.OutputW==0.)
        {
            SaveAfterStep=true;
            C.Note="Saving after switch settles";
        }
        else C.Note=Record(true) ? "Assembly retained" : "Finish editing before saving";
    }
    else if (K==EKeys::L) C.Note=Record(false) ? "Assembly restored" : "No valid saved assembly";
    else if (K==EKeys::H) C.Detail=!C.Detail;
    else if (K==EKeys::F) C.Fine=!C.Fine;
    else if (K==EKeys::T) C.Local=!C.Local;
    else if (K==EKeys::W) Follow=!Follow;
    else if (K==EKeys::S) {C.Magnet=!C.Magnet; C.Target=0; C.PlacePreview();}
    else if (K==EKeys::G) {C.Grid=!C.Grid; C.PlacePreview();}
    else if (K==EKeys::P) {C.Surface=!C.Surface; C.PlacePreview();}
    else if (K==EKeys::O) {C.Angular=!C.Angular; C.PlacePreview();}
    else if (K==EKeys::M && C.Holding && C.Raw.Type==Kind::Gear)
    {
        C.Raw.Teeth.Module=C.Raw.Teeth.Module==2. ? 1.5 : 2.;
        C.Raw.Size(); C.PlacePreview();
    }
    else if (K==EKeys::Enter || (K==EKeys::LeftMouseButton && C.Holding)) C.Commit();
    else if (K==EKeys::LeftMouseButton)
    {
        float MX=0.f,MY=0.f;
        if (PC.GetMousePosition(MX,MY))
        {
            double Best=1.1;
            int Pick=-1,Post=-1;
            for(int I=0;I<C.Built.Count;++I)
            {
                const auto& P=C.Built.Parts[I];
                if (C.Lead.A && !P.Terminal()) continue;
                if (P.Terminal())
                {
                    for (int End=0;End<2;++End)
                    {
                        FVector2D Screen;
                        if (!PC.ProjectWorldLocationToScreen(World(P.Post(End)),Screen)) continue;
                        const double D=(FVector2D(MX,MY)-Screen).Size();
                        if (D<10. && D/10.-1.<Best) {Best=D/10.-1.; Pick=I; Post=End;}
                    }
                }
                FVector2D Centre,Edge;
                if (!PC.ProjectWorldLocationToScreen(World(P.Pos),Centre) ||
                    !PC.ProjectWorldLocationToScreen(World(P.Pos)+FVector(0,P.Outside(),0),Edge)) continue;
                const double D=(FVector2D(MX,MY)-Centre).Size()/FMath::Max(12.,(Edge-Centre).Size());
                if (D<Best) { Best=D; Pick=I; }
            }
            C.Select(Pick);
            if (Post>=0) C.Contact(Post);
        }
    }
    else Handled=false;
    if (Handled && K!=EKeys::Q && K!=EKeys::E && K!=EKeys::H) Dirty=true;
    return Handled;
}
inline void FStation::Tick(APlayerController& PC,float Seconds)
{
    if (Follow && C.Holding)
    {
        FVector Origin,Ray;
        if (PC.DeprojectMousePositionToWorld(Origin,Ray) && Ray.X>.1)
        {
            const auto P=Origin+Ray*((C.Raw.Pos.X-Origin.X)/Ray.X);
            if (P.Y!=C.Raw.Pos.Y || P.Z!=C.Raw.Pos.Z)
            {
                C.Raw.Pos.Y=P.Y; C.Raw.Pos.Z=P.Z;
                C.PlacePreview(); Dirty=true;
            }
        }
    }
    const bool Contact=SwitchMotion.Advance(C,Seconds);
    const bool Moving=C.Power.Turning;
    const double Pending=C.Power.Debt+Seconds;
    if (Moving)
    {
        if (!C.Power.Advance(C.Built,C.Network,Seconds)) {C.Halt(); C.Note="Clock limit reached";}
        if (C.Power.Trip) C.Note="Load exceeded drive capacity";
        else if (!C.Power.Turning) C.Note="Braked";
    }
    if (SaveAfterStep && (!C.Power.Turning || C.Power.OutputW>0. || C.Network.Generator==0.))
    {
        SaveAfterStep=false;
        C.Note=Record(true) ? "Assembly retained" : "Save interrupted by edit";
    }
    // Switching plates changes rendering and interaction only.
    if (!Water.Rig.Advance(Seconds)) {Water.Rig.Note="Water transfer refused"; Failed=true;}
    const bool Winding=Tackle.Kit.Installed.NeedsStep();
    if (Winding && !Tackle.Kit.Advance(Seconds)) Failed=true;
    if (Automated) Review(PC);
    if (WaterMode) Water.Present(Root,Finish,Dirty,Seconds);
    else if (TackleMode)
    {
        if (Dirty || Winding || Tackle.Awake()) Tackle.Present(Root,Finish,Seconds);
    }
    else
    {
        if (Dirty) PreviewPath();
        const double Elapsed=Moving ? FMath::Max(0.,Pending-C.Power.Debt) : double(Seconds);
        if (Dirty || Moving || Contact || Awake()) Present(Seconds,Elapsed);
    }
    Dirty=false;
}
}
#endif
