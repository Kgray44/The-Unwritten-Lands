#pragma once
#if WITH_EDITOR
#include "WaterPlate.h"
#include "PipeArt.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/HUD.h"
#include "InputCoreTypes.h"

namespace Ingenuity::Fittings
{
struct FPlateView
{
    WaterPlate Rig;
    bool Detail=false;
    struct FMount
    {
        UProceduralMeshComponent* Body=nullptr;
        UProceduralMeshComponent* Liquid=nullptr;
        Piece Shape{};
        int64 Volume=-1;
        void Clear()
        {
            if (Body) Body->DestroyComponent();
            if (Liquid) Liquid->DestroyComponent();
            *this=FMount{};
        }
        void Fit(USceneComponent* Root,UMaterialInterface* Finish,const Piece& P,bool Ghost)
        {
            const bool Tank=P.Exits()==1;
            if (!Body || P.Type!=Shape.Type || P.Length!=Shape.Length ||
                P.Opening!=Shape.Opening || (Tank && P.Turn!=Shape.Turn))
            {
                Clear();
                Millwright::FJoinery Shell;
                DrawFitting(Shell,P);
                if (Ghost) for (auto& Tint:Shell.Colors)
                {
                    Tint.R=.12f+.38f*Tint.R; Tint.G=.37f+.42f*Tint.G; Tint.B=.43f+.38f*Tint.B;
                }
                Body=Shell.FinishOn(Root,Finish);
                if (Tank && !Ghost)
                {
                    Millwright::FJoinery Fill;
                    Fill.Rail({0.,0.,0.},{0.,0.,80.},48.,58.,FLinearColor(.026f,.32f,.51f,.13f));
                    Fill.Rail({0.,0.,78.5},{0.,0.,80.},48.1,58.1,FLinearColor(.26f,.85f,.92f,.10f));
                    Liquid=Fill.FinishOn(Root,Finish);
                }
            }
            Shape=P;
            const FVector Centre(0.,P.Pos.Y,P.Pos.Z);
            Body->SetRelativeLocationAndRotation(Centre,FQuat(FVector::ForwardVector,Tank ? 0. : P.Turn*.5*UE_DOUBLE_PI));
            if (Liquid) Liquid->SetRelativeLocation(Centre);
        }
    };
    FMount Parts[25];
    void Clear() { for (auto& Item:Parts) Item.Clear(); }
    void Present(USceneComponent* Root,UMaterialInterface* Finish,bool Dirty)
    {
        const auto& L=Rig.Built;
        if (Dirty)
        {
            for (int I=0;I<L.Count;++I)
            {
                auto& Model=Parts[I];
                const auto& P=L.Parts[I];
                if (!Model.Body || Model.Shape!=P) Model.Fit(Root,Finish,P,false);
                // Ghost is a proposal. Keep the real wet assembly visible.
                Model.Body->SetVisibility(!Rig.Held || P.Id!=Rig.Ghost.Id || P.Pos!=Rig.Ghost.Pos);
            }
            for (int I=L.Count;I<24;++I) Parts[I].Clear();
            if (Rig.Held) Parts[24].Fit(Root,Finish,Rig.Ghost,true);
            else Parts[24].Clear();
        }
        for (int I=0;I<L.Count;++I)
        {
            auto& Model=Parts[I];
            if (!Model.Liquid) continue;
            const auto& Tank=Rig.Vessel(L.Parts[I].Type);
            if (Model.Volume==Tank.VolumeUL) continue;
            Model.Volume=Tank.VolumeUL;
            Model.Liquid->SetVisibility(Model.Volume>0);
            if (Model.Volume>0)
                Model.Liquid->SetRelativeScale3D(FVector(1.,1.,double(Model.Volume)/double(Tank.CapacityUL)));
        }
    }
    bool Key(FKey K,bool Repeat)
    {
        const double D=Rig.Fine ? .1 : 10.;
        if (K==EKeys::Left) Rig.Shift(-D,0.);
        else if (K==EKeys::Right) Rig.Shift(D,0.);
        else if (K==EKeys::Down) Rig.Shift(0.,-D);
        else if (K==EKeys::Up) Rig.Shift(0.,D);
        else if (K==EKeys::Equals || K==EKeys::Add) Rig.Adjust(1);
        else if (K==EKeys::Hyphen || K==EKeys::Subtract) Rig.Adjust(-1);
        else if (Repeat) return false;
        else if (K==EKeys::One) Rig.Pick(Kind::TankA);
        else if (K==EKeys::Two) Rig.Pick(Kind::TankB);
        else if (K==EKeys::Three) Rig.Pick(Kind::Pipe);
        else if (K==EKeys::Four) Rig.Pick(Kind::Elbow);
        else if (K==EKeys::Five) Rig.Pick(Kind::Valve);
        else if (K==EKeys::Six) Rig.Pick(Kind::Check);
        else if (K==EKeys::Tab) Rig.Cycle();
        else if (K==EKeys::V) Rig.Edit();
        else if (K==EKeys::Delete) Rig.Remove();
        else if (K==EKeys::F) Rig.Fine=!Rig.Fine;
        else if (K==EKeys::S) {Rig.Snap=!Rig.Snap; Rig.Choice=0; Rig.Preview();}
        else if (K==EKeys::H) Detail=!Detail;
        else if (K==EKeys::R) Rig.Rotate();
        else if (K==EKeys::Enter || (K==EKeys::LeftMouseButton && Rig.Held)) Rig.Commit();
        else if (K==EKeys::BackSpace || K==EKeys::RightMouseButton) Rig.Cancel();
        else return false;
        return true;
    }
    void Draw(AHUD& Panel,UCanvas& Canvas) const
    {
        auto* Font=GEngine->GetMediumFont();
        if (!Font) return;
        const float S=FMath::Min(float(Canvas.SizeX)/1280.f,float(Canvas.SizeY)/720.f);
        const float X=float(Canvas.SizeX)/S-364.f,Y=(float(Canvas.SizeY)/S-700.f)*.5f;
        const FLinearColor Ink(.005f,.019f,.025f,.98f),Slate(.019f,.061f,.071f,.99f),
            Paper(.94f,.89f,.74f),Jade(.29f,.88f,.78f),Brass(1.f,.62f,.2f),
            Mist(.60f,.76f,.78f),Red(1.f,.24f,.15f),Blue(.28f,.86f,1.f);
        auto Print=[&](float U,float V,float Width,float Size,const FString& Text,FLinearColor Color)
        {
            float W=0.f,H=0.f;
            Panel.GetTextSize(Text,W,H,Font,1.f);
            const float Fit=FMath::Min(Size/FMath::Max(1.f,H),Width/FMath::Max(1.f,W));
            Panel.DrawText(Text,Color,U*S,V*S,Font,Fit*S,false);
        };
        auto Row=[&](float Z,const FString& Text,FLinearColor Color,float Size=17.f)
        {
            Print(X+17,Y+Z,320,Size,Text,Color);
        };
        auto Words=[](const char* Text){return FString(UTF8_TO_TCHAR(Text));};
        auto Map=[&](Point P){return Panel.Project(FVector(-7.,P.Y,P.Z))/double(S);};
        auto Bar=[&](float U,float V,float W,float H,FLinearColor Color){Panel.DrawRect(Color,U*S,V*S,W*S,H*S);};
        const auto& L=Rig.Built;
        const auto& M=Rig.Last;
        const auto& T=Rig.Path;
        const auto* P=Rig.Focus();
        const auto& A=Rig.Vessel(Kind::TankA);
        const auto& B=Rig.Vessel(Kind::TankB);
        // Inspection overlay. Each dash crosses the actual bends in path
        // order at the accepted bore speed. U is distance from the inlet.
        if (T.Valid && M.SignedUL)
        {
            double U=0.;
            for (int J=1;J<T.Count-1;++J)
            {
                const int I=M.SignedUL>0 ? J : T.Count-1-J;
                const auto& Part=L.Parts[T.Order[I]];
                const int Entry=M.SignedUL>0 ? T.Entry[I] : 1-T.Entry[I];
                for (double D=std::fmod(Rig.Distance-U,40.);D<Part.Length;D+=40.)
                {
                    if (D<0.) continue;
                    const auto Front=Map(FlowPoint(Part,Entry,D/Part.Length));
                    const auto Back=Map(FlowPoint(Part,Entry,(D-7.)/Part.Length));
                    Panel.DrawLine(float(Front.X)*S,float(Front.Y)*S,float(Back.X)*S,float(Back.Y)*S,Blue,3.f*S);
                    Bar(float(Front.X)-2,float(Front.Y)-2,4,4,Paper);
                }
                U+=Part.Length;
            }
        }
        Bar(X,Y,354,700,Ink);
        Bar(X+9,Y+9,336,43,Slate);
        Print(X+17,Y+16,198,25,TEXT("Waterworks"),Paper);
        Print(X+235,Y+21,100,16,TEXT("0   Gears"),Jade);
        Row(63,TEXT("1   Tank A       2   Tank B       3   Pipe"),Paper);
        Row(86,TEXT("4   Elbow        5   Gate          6   Check"),Paper);
        Row(117,FString::Printf(TEXT("S   Snap %s       F   %.1f cm       %d / 24"),
            Rig.Snap ? TEXT("on") : TEXT("off"),Rig.Fine ? .1 : 10.,L.Count),Mist,16);
        Bar(X+9,Y+145,336,149,Slate);
        Row(155,P ? FString::Printf(TEXT("%s    %s    %d deg"),*Words(Label(P->Type)),
            Rig.Held ? TEXT("preview") : TEXT("fitted"),90*P->Turn) : TEXT("Place a tank to begin"),Jade,19);
        if (P)
        {
            FString Size;
            if (P->Type==Kind::Valve) Size=FString::Printf(TEXT("    %d%% open"),25*P->Opening);
            if (P->Type==Kind::Pipe) Size=FString::Printf(TEXT("    %.0f cm pipe"),P->Length);
            Row(181,FString::Printf(TEXT("Y %.1f    Z %.1f cm%s"),P->Pos.Y,P->Pos.Z,*Size),Paper);
            int N=0;
            for (int I=0;I<L.Count;++I)
            {
                const auto& Hit=Rig.Neighbours[I];
                if (Hit.Status==Match::None) continue;
                const auto& Part=L.Parts[I];
                const bool Seal=Hit.Status==Match::Seal, Block=Hit.Status==Match::Block;
                const auto Tint=Block ? Red : Seal ? Jade : Brass;
                const auto* Tag=Block ? TEXT("BLOCK") : Seal ? TEXT("FIT") : TEXT("NEAR");
                const auto Pin=Map(Hit.B<0 ? Part.Pos : Part.Port(Hit.B));
                const float U=float(Pin.X),V=float(Pin.Y);
                Bar(U-4,V-4,8,8,Tint);
                const float Left=U-(Hit.A==0 ? 74.f : 0.f);
                Bar(Left,V-29,74,20,Ink);
                Print(Left+2,V-27,70,16,FString::Printf(TEXT("%s #%u"),Tag,Part.Id),Tint);
                if (N<2) Row(204+22.f*N,FString::Printf(TEXT("%s   #%u  %s    %s"),
                    Tag,Part.Id,*Words(Label(Part.Type)),*Words(Hit.Why)),Tint,16);
                ++N;
            }
            for (int J=0;J<P->Exits();++J)
            {
                const auto Pin=Map(P->Port(J));
                const float U=float(Pin.X),V=float(Pin.Y);
                for (float Side : {-1.f,1.f})
                {
                    Bar(U-7,V+Side*7,16,2,Paper);
                    Bar(U+Side*7,V-7,2,16,Paper);
                }
            }
            if (!N) Row(204,TEXT("No mating contacts"),Mist,16);
            if (Rig.Held && Rig.Snap && Rig.Targets) Row(248,FString::Printf(TEXT("Tab   Alignment %d of %d"),
                Rig.Choice%Rig.Targets+1,Rig.Targets),Brass,15);
        }
        Row(268,Words(Rig.Note),Rig.Held && !Rig.Allowed ? Red : Brass);
        Row(307,FString::Printf(TEXT("A    %7.3f L          B    %7.3f L"),double(A.VolumeUL)*1.e-6,double(B.VolumeUL)*1.e-6),Paper,19);
        Bar(X+17,Y+336,320,7,Blue);
        Bar(X+17,Y+336,320.f*float(double(A.VolumeUL)/240000000.),7,Brass);
        Row(357,FString::Printf(TEXT("%s     %+.3f L/s"),*Words(M.Valid ? M.Why : T.Why),M.FlowM3s*1000.),M.SignedUL ? Jade : Brass,19);
        if (M.Valid)
            Row(384,FString::Printf(TEXT("Head %+.3f m     %+.2f kPa equivalent"),M.HeadM,M.DropPa/1000.),Paper);
        else Row(384,TEXT("Disconnected ports seal automatically."),Mist,16);
        Row(408,TEXT("Primed pipe   /   80 mm bore   /   finite supply"),Mist,15);
        Bar(X+9,Y+440,336,204,Slate);
        Row(452,Detail ? TEXT("H   Controls") : TEXT("H   Hydraulic measurements"),Jade);
        if (Detail)
        {
            Row(483,FString::Printf(TEXT("Length %.2f m     Speed %.3f m/s"),M.LengthM,M.SpeedMs),Paper);
            Row(510,FString::Printf(TEXT("Lift %.2f J     Set down %.2f J"),Rig.LiftJ,Rig.SetDownJ),Paper);
            Row(537,FString::Printf(TEXT("Flow losses %.3f J"),Rig.HeatJ),Paper);
            Row(564,FString::Printf(TEXT("Balance %+.3g J"),Rig.Balance()),Paper);
            Row(591,TEXT("Positive flow runs from A to B."),Mist);
            Row(614,TEXT("Raising a tank costs external work."),Mist);
        }
        else
        {
            Row(482,TEXT("Tab    Select part or snap target"),Paper);
            Row(505,TEXT("Arrows   Move       R   Rotate or flip"),Paper);
            Row(528,TEXT("+ / -    Pipe length or gate opening"),Paper);
            Row(551,TEXT("V   Edit       Del   Remove       Q / E   Orbit"),Paper);
            Row(583,TEXT("Seal opposing collars within 0.5 mm."),Mist,16);
            Row(606,TEXT("Stowed tanks keep their contents."),Mist,16);
        }
        Row(655,TEXT("Enter   Fit         Backspace   Cancel"),Brass);
        Row(678,TEXT("Separate water plate    /    Session only"),Mist,14);
    }
};
}
#endif
