#pragma once
#if WITH_EDITOR
#include "Reeving.h"
#include "TackleArt.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/HUD.h"
#include "InputCoreTypes.h"

namespace Ingenuity::Rigging
{
struct FTackleView
{
    Hoist Kit;
    Geometry Path;
    bool Awake() const {return !Path.Resting;}
    struct FItem
    {
        UProceduralMeshComponent* Frame=nullptr;
        UProceduralMeshComponent* Spool=nullptr;
        bool Double=false;
        void Clear()
        {
            if (Frame) Frame->DestroyComponent();
            if (Spool) Spool->DestroyComponent();
            *this=FItem{};
        }
    };
    FItem Items[5];
    UProceduralMeshComponent* Rope=nullptr;
    UProceduralMeshComponent* Cradle=nullptr;
    TArray<FVector> Points,Normals;
    TArray<FColor> Colors;
    int Count=0;
    bool Proposed=false;
    void Clear()
    {
        for (auto& Item:Items) Item.Clear();
        if (Cradle) Cradle->DestroyComponent();
        if (Rope) Rope->DestroyComponent();
        Cradle=Rope=nullptr;
        Count=0; Points.Reset(); Normals.Reset(); Colors.Reset(); Path={};
    }
    bool Key(FKey K,bool Repeat)
    {
        if (K==EKeys::Left) Kit.Move(-1,0);
        else if (K==EKeys::Right) Kit.Move(1,0);
        else if (K==EKeys::Up) Kit.Move(0,1);
        else if (K==EKeys::Down) Kit.Move(0,-1);
        else if (K==EKeys::Equals || K==EKeys::Add) Kit.Cargo(1);
        else if (K==EKeys::Hyphen || K==EKeys::Subtract) Kit.Cargo(-1);
        else if (Repeat) return false;
        else if (K==EKeys::One) Kit.Pick(Kind::Drum);
        else if (K==EKeys::Two) Kit.Pick(Kind::Guide);
        else if (K==EKeys::Three) Kit.Pick(Kind::Block);
        else if (K==EKeys::Four) Kit.Pick(Kind::Load);
        else if (K==EKeys::Five) Kit.Pick(Kind::Anchor);
        else if (K==EKeys::B) Kit.Line();
        else if (K==EKeys::R) Kit.Turn(1);
        else if (K==EKeys::T) Kit.Turn(-1);
        else if (K==EKeys::SpaceBar) Kit.Turn(0);
        else if (K==EKeys::F) Kit.Fine=!Kit.Fine;
        else if (K==EKeys::H) Kit.Detail=!Kit.Detail;
        else if (K==EKeys::Delete) Kit.Remove();
        else if (K==EKeys::Tab)
        {
            Kit.Active=Kind((int(Kit.Active)+1)%5);
            Kit.Cancel();
        }
        else if (K==EKeys::Enter || (K==EKeys::LeftMouseButton && Kit.Held)) Kit.Commit();
        else if (K==EKeys::BackSpace || K==EKeys::RightMouseButton) Kit.Cancel();
        else return false;
        return true;
    }
    void RenderLine(USceneComponent* Root,UMaterialInterface* Finish,const Rig& R,double Seconds)
    {
        Path.Trace(R,Kit.Preview,Seconds);
        const bool Preview=!R.Line;
        if ((Count!=Path.Count || Proposed!=Preview) && Rope) {Rope->DestroyComponent(); Rope=nullptr;}
        Count=Path.Count; Proposed=Preview;
        if (Count<2) return;
        // The circle count stays fixed through motion, so only stream the
        // new vertices and normals. All sheave wraps use the physical radii.
        constexpr int Sides=8;
        auto At=[&](int I)
        {
            const auto& V=Path.Points[I];
            return FVector(V.X,V.Y,V.Z);
        };
        Millwright::FJoinery Skin;
        int N=0;
        FVector Last[Sides]{};
        FVector Across=FVector::ForwardVector;
        FColor LastShade[2]{};
        double Paid=R.TravelCm;
        for (int I=0;I<Count;++I)
        {
            const auto Centre=At(I);
            const auto Before=(Centre-At(FMath::Max(0,I-1))).GetSafeNormal();
            const auto After=(At(FMath::Min(I+1,Count-1))-Centre).GetSafeNormal();
            auto Tangent=(Before+After).GetSafeNormal();
            if (Tangent.IsNearlyZero()) Tangent=Before;
            auto U=(Tangent^Across).GetSafeNormal();
            if (U.IsNearlyZero())
                U=(Tangent^(FMath::Abs(Tangent.Z)<.9 ? FVector::UpVector : FVector::RightVector)).GetSafeNormal();
            Across=U^Tangent;
            // The tracer travels with the line. The material coordinate
            // at the dead end stays fixed while the block rolls up it.
            if (I) Paid+=(Path.Points[I]-Path.Points[I-1]).Size();
            const double Phase=.5+.5*FMath::Cos(Paid*(2.*UE_DOUBLE_PI/54.));
            const float Dye=float(Phase*Phase*Phase*Phase);
            FLinearColor Shade[2]={FLinearColor(.48f,.26f,.092f,.84f),Millwright::Cream};
            for (auto& C:Shade)
                C=Preview ? FLinearColor(.16f,.79f,.86f,.63f) :
                    C*(1.f-Dye)+Millwright::Vermilion*Dye;
            const FColor Tint[2]={Shade[0].ToFColor(false),Shade[1].ToFColor(false)};
            FVector Ring[Sides];
            for(int J=0;J<Sides;++J)
            {
                const double A=J*(2.*UE_DOUBLE_PI/Sides);
                Ring[J]=Centre+.7*(U*FMath::Cos(A)-Across*FMath::Sin(A));
            }
            if (I) for(int J=0;J<Sides;++J)
            {
                const int K=(J+1)%Sides;
                const FVector Normal=(Ring[J]+Ring[K]-2.*Centre).GetSafeNormal();
                if (!Rope)
                {
                    Skin.Quad(Last[J],Last[K],Ring[K],Ring[J],Normal,Shade[J%2]);
                }
                else
                {
                    Points[N]=Last[J]; Points[N+1]=Last[K]; Points[N+2]=Ring[K]; Points[N+3]=Ring[J];
                    Colors[N]=Colors[N+1]=LastShade[J%2];
                    Colors[N+2]=Colors[N+3]=Tint[J%2];
                    for (int L=0;L<4;++L) Normals[N++]=Normal;
                }
            }
            for(int J=0;J<Sides;++J) Last[J]=Ring[J];
            LastShade[0]=Tint[0]; LastShade[1]=Tint[1];
        }
        if (Rope) Rope->UpdateMeshSection(0,Points,Normals,{},Colors,{});
        else
        {
            Rope=Skin.FinishOn(Root,Finish);
            Points=MoveTemp(Skin.Points); Normals=MoveTemp(Skin.Normals);
            Colors.SetNumUninitialized(Points.Num());
        }
    }
    void Present(USceneComponent* Root,UMaterialInterface* Finish,float Seconds=0.f)
    {
        const auto& R=Kit.Held && Kit.Allowed ? Kit.Trial : Kit.Installed;
        const bool Two=R.Get(Kind::Block).Id!=0;
        for (int I=0;I<5;++I)
        {
            const auto K=Kind(I);
            auto& Item=Items[I];
            const auto& Mounting=R.Get(K);
            if (!Mounting.Id) {Item.Clear();continue;}
            if (K==Kind::Load && Item.Double!=Two) Item.Clear();
            if (!Item.Frame)
            {
                Millwright::FJoinery Fixed;
                Hardware(Fixed,K,false,Two);
                Item.Frame=Fixed.FinishOn(Root,Finish);
                Item.Double=Two;
                if (K<=Kind::Block)
                {
                    Millwright::FJoinery Rotor;
                    Hardware(Rotor,K,true);
                    Item.Spool=Rotor.FinishOn(Root,Finish);
                }
            }
            const bool Lift=K==Kind::Load || K==Kind::Block;
            const FVector Centre(0.,Mounting.Y,Mounting.Z+(Lift ? R.LiftCm : 0.));
            Item.Frame->SetRelativeLocation(Centre);
            if (Item.Spool)
            {
                const double Wound=K==Kind::Block ? -R.LiftCm : K==Kind::Guide ? R.GuideTravelCm() : R.TravelCm;
                Item.Spool->SetRelativeLocationAndRotation(Centre,FQuat(FVector::ForwardVector,R.Side*Wound/10.));
            }
        }
        const auto& Cargo=R.Get(Kind::Load);
        if (Cargo.Id)
        {
            if (!Cradle)
            {
                Millwright::FJoinery Seat;
                Seat.Rail({0.,-17.,11.},{0.,17.,11.},22.,5.6,Millwright::Heart);
                for (double Side:{-11.,11.})
                    Seat.Rail({8.,Side,10.},{40.,Side,10.},4.,5.,Millwright::Gunmetal);
                Cradle=Seat.FinishOn(Root,Finish);
            }
            Cradle->SetRelativeLocation(FVector(0.,Cargo.Y,0.));
        }
        else if (Cradle) {Cradle->DestroyComponent();Cradle=nullptr;}
        RenderLine(Root,Finish,R,Seconds);
    }
    void Draw(AHUD& Panel,UCanvas& Canvas) const
    {
        auto* Font=GEngine->GetMediumFont();
        if (!Font) return;
        const auto& R=Kit.Installed;
        const auto& P=Kit.Preview;
        const float S=FMath::Min(float(Canvas.SizeX)/1280.f,float(Canvas.SizeY)/720.f);
        const float Left=float(Canvas.SizeX)/S-364.f,Top=(float(Canvas.SizeY)/S-700.f)*.5f;
        const FLinearColor Ink(.005f,.019f,.025f,.98f),Slate(.019f,.061f,.071f,.99f),
            Paper(.94f,.89f,.74f),Jade(.29f,.88f,.78f),Brass(1.f,.62f,.2f),
            Mist(.60f,.76f,.78f),Red(1.f,.24f,.15f),Blue(.28f,.86f,1.f);
        auto Row=[&](float V,const FString& Text,FLinearColor Color,float Size=17.f)
        {
            float W=0.f,H=0.f;
            Panel.GetTextSize(Text,W,H,Font,1.f);
            Panel.DrawText(Text,Color,(Left+17)*S,(Top+V)*S,Font,S*FMath::Min(Size/FMath::Max(1.f,H),320.f/FMath::Max(1.f,W)),false);
        };
        auto Words=[](const char* Text){return FString(UTF8_TO_TCHAR(Text));};
        const auto& Item=R.Get(Kit.Active);
        const auto Tint=Kit.Held && !Kit.Allowed ? Red : Kit.Held ? Blue : Jade;
        const double Offset=Kit.Active==Kind::Load || Kit.Active==Kind::Block ? R.LiftCm : 0.;
        const double Y=Kit.Held ? Kit.Y : Item.Y,Z=Kit.Held ? Kit.Z : Item.Z+Offset;
        if (Item.Id || Kit.Held)
        {
            const auto Centre=Panel.Project(FVector(-4.,Y,Z));
            for(float U:{-1.f,1.f}) for(float V:{-1.f,1.f})
            {
                const float X=float(Centre.X)+U*32*S,H=float(Centre.Y)+V*32*S;
                Panel.DrawLine(X,H,X-U*11*S,H,Tint,2*S);
                Panel.DrawLine(X,H,X,H-V*11*S,Tint,2*S);
            }
        }
        Panel.DrawRect(Ink,Left*S,Top*S,354*S,700*S);
        Panel.DrawRect(Slate,(Left+9)*S,(Top+139)*S,336*S,148*S);
        Row(16,TEXT("Block & tackle"),Paper,26);
        Row(57,TEXT("1   Winch      2   Fixed sheave"),Paper);
        Row(80,TEXT("3   Moving block       4   Cargo"),Paper);
        Row(103,TEXT("5   Dead end            0   Gears"),Paper);
        Row(151,FString::Printf(TEXT("%s    %s"),*Words(Name(Kit.Active)),
            Kit.Held ? Kit.Allowed ? TEXT("Preview") : TEXT("BLOCK") : Item.Id ? TEXT("Fitted") : TEXT("Not fitted")),Tint,19);
        if (Kit.Held || Item.Id) Row(178,FString::Printf(TEXT("Y %.1f    Z %.1f cm    Cargo %.0f kg"),Y,Z,R.MassKg),Paper);
        Row(205,Words(Kit.Note),R.Stalled ? Red : Tint);
        Row(234,P.Ready() ? FString::Printf(TEXT("%s   %d:1     %.2f m"),
            R.Line ? TEXT("Rope fitted") : TEXT("Preview"),P.Falls,(P.Length-R.TravelCm)*.01) : Words(P.Why),Brass);
        Row(258,R.Line ? R.Stalled ? TEXT("Stall   Space to release pull") :
            R.Motion ? TEXT("Space   Apply brake") : R.NeedsStep() ? TEXT("Braking") : TEXT("Brake locked") :
            P.Ready() ? TEXT("B   Fit this rope") : TEXT("Align the wheel tangents"),Mist,16);
        Row(308,FString::Printf(TEXT("Lift   %.1f cm       Slack   %.1f cm"),R.LiftCm,R.SlackCm),Paper,19);
        Row(339,FString::Printf(TEXT("Drum tension   %.1f N"),R.TensionN),Jade);
        if (P.Ready())
        {
            const double Pull=R.Line ? R.Demand() : Kit.Trial.GrossKg()*9.80665/(P.Falls*P.Efficiency);
            Row(366,FString::Printf(TEXT("%s   %.1f N   /   125 N"),
                R.Line ? TEXT("Lift needs") : TEXT("Estimated pull"),Pull),Pull>125. ? Red : Paper);
        }
        else Row(366,TEXT("Complete the path to estimate pull."),Mist);
        Row(393,FString::Printf(TEXT("Drum   %+.1f cm     %+.1f cm/s"),R.TravelCm,100.*R.SpeedMs),Paper);
        Row(434,Kit.Detail ? TEXT("H   Controls") : TEXT("H   Measurements"),Brass);
        if (Kit.Detail)
        {
            if (P.Ready()) Row(465,FString::Printf(TEXT("Gross %.1f kg    %.1f%% efficiency"),
                Kit.Trial.GrossKg(),100.*P.Efficiency),Paper);
            else Row(465,TEXT("No aligned rope path"),Mist);
            Row(493,FString::Printf(TEXT("Fall %.1f N    Return %.1f N"),R.FallN,R.ReturnN),Paper);
            Row(521,FString::Printf(TEXT("Work %.2f J    Loss %.2f J"),R.InputJ,R.HeatJ),Paper);
            Row(549,FString::Printf(TEXT("Motion %.2f J    Balance %+.2g J"),R.KineticJ(),R.Balance()),Mist);
            Row(583,FString::Printf(TEXT("Guide %.1f N    Cradle %.1f N"),R.GuideN,R.SupportN),Paper);
            Row(609,FString::Printf(TEXT("Rope torque %.2f Nm    %+.2f m/s^2"),.1*R.TensionN,R.AccelMs2),Mist,16);
        }
        else
        {
            Row(465,TEXT("Tab   Choose     Enter   Edit or fit"),Paper);
            Row(490,TEXT("Arrows   Move      F   Fine     Del   Remove"),Paper);
            Row(515,TEXT("+ / -   Mass      B   Fit or release rope"),Paper);
            Row(540,TEXT("R   Raise       T   Lower       Space   Stop"),Paper);
            Row(565,TEXT("Q / E   Orbit       Backspace   Cancel"),Paper);
            Row(596,TEXT("Try 1, 2, 3, 4, 5. Fit each with Enter."),Jade);
            Row(620,TEXT("Lower to the cradle before changing parts."),Mist,15);
        }
        Row(663,TEXT("Hand drive   /   Session only"),Mist,15);
    }
};
}
#endif
