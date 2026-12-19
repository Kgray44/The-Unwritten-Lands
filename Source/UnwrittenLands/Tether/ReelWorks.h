#pragma once

#include "CoreMinimal.h"
#include "../Engineering/ReelMounts.h"
#include "../Engineering/Millwright.h"

namespace Tether
{
// Both views use the exact same removable train. Mesh coordinates are cm.
// Joinery turns rings about X. Rotating X to +Y maps -Y to the tooth datum +X.
struct FReelWorks
{
    using FMesh = UProceduralMeshComponent;
    using FPart = Ingenuity::Millwright::FJoinery;
    using FSpec = Ingenuity::Reel::Report;
    using FTooth = Ingenuity::Forge::Tooth;
    TWeakObjectPtr<FMesh> Driver, Driven, Drum, Coil, Cover, Feed;
    FVector Axle{}, DriveAxis{}, WheelAxis{}, Hinge{};
    double DriverZero=0., DrivenZero=0., Ratio=0., Radius=0., Half=0., Diameter=0., Stored=0.;
    FLinearColor Tint{};

    static FQuat Across() { return FQuat(FVector::UpVector,UE_DOUBLE_HALF_PI); }
    static FVector Ray(double Rad) { return {0.,-FMath::Cos(Rad),-FMath::Sin(Rad)}; }
    // Datum of each integral joint in the fairlead frame. Keyed shafts
    // and bushings look down +Y. The tool head and guide look down +X.
    static bool Seat(const FSpec& R, const Ingenuity::Reel::Mount& M, FTransform& Local)
    {
        using Ingenuity::Reel::Socket;
        if (!Ingenuity::Reel::Matches(R,M)) return false;
        const double H=50.*R.WidthM+.83;
        const FVector Output(-15.,0.,-100.*R.RadiusM);
        const FVector Input=Output-FVector(R.SpacingCm,0.,0.);
        const FVector End(0.,M.Index ? H : -H,0.);
        switch (M.Place)
        {
        case Socket::Drive: Local=FTransform(Across(),Input); break;
        case Socket::Brake: Local=FTransform(Across(),Output+FVector(0.,H+.39,0.)); break;
        case Socket::InputBearing: Local=FTransform(Across(),Input+End); break;
        case Socket::OutputBearing: Local=FTransform(Across(),Output+End); break;
        case Socket::Clutch: Local=FTransform(Across(),Input+FVector(0.,H+.71,0.)); break;
        case Socket::Fairlead: Local=FTransform(FVector(-1.35,0.,0.)); break;
        case Socket::Head: Local=FTransform(FVector(5.6,0.,0.)); break;
        default: return false;
        }
        return true;
    }

    static bool Bushings(FPart& Body, const FSpec& R)
    {
        using namespace Ingenuity::Millwright;
        using Ingenuity::Reel::Socket;
        auto Turn=[&](Socket Place,unsigned Index,double Outer,double Width,FLinearColor Metal)
        {
            const auto M=Ingenuity::Reel::Fixed(R,Place,Index);
            FTransform Joint;
            if (!Seat(R,M,Joint) || M.RadiusCm>=Outer) return false;
            const int32 First=Body.Points.Num();
            Body.Rim({},M.RadiusCm,Outer,Width,Metal,24);
            for (int32 I=First; I<Body.Points.Num(); ++I)
            {
                Body.Points[I]=Joint.TransformPosition(Body.Points[I]);
                Body.Normals[I]=Joint.TransformVectorNoScale(Body.Normals[I]);
            }
            return true;
        };
        for (unsigned Index : {0u,1u})
            if (!Turn(Socket::InputBearing,Index,1.38,.53,Bronze) ||
                !Turn(Socket::OutputBearing,Index,1.07,.53,Copper)) return false;
        return Turn(Socket::Brake,0,R.RimM*100.-.16,.23,Gunmetal) &&
            Turn(Socket::Clutch,0,1.64,.76,Enamel) && Turn(Socket::Fairlead,0,1.17,.48,Bronze);
    }
    static bool FitsView(const FSpec& R)
    {
        // Limit mesh allocation to the field chassis. Engineering owns fit.
        return R.Device && R.Revision && R.Driver.Count>=8 && R.Driver.Count<=96 &&
            R.Driven.Count>=8 && R.Driven.Count<=96 && R.SpacingCm>0. && R.SpacingCm<=12. &&
            R.Driver.Width>0. && R.Driver.Width<=4. && R.Driven.Width>0. && R.Driven.Width<=4. &&
            R.CoreM>.005 && R.CoreM<R.RadiusM && R.RadiusM<R.RimM && R.RimM<=.05 &&
            R.DiameterM>=.0005 && R.DiameterM<=.005 && R.LengthM>R.ReachM && R.ReachM>0. &&
            R.WidthM>.01 && R.WidthM<=.16 && R.Ratio<0. && R.Ratio>=-12. &&
            FMath::IsFinite(R.DriverRad) && FMath::IsFinite(R.DrivenRad) &&
            Ingenuity::Reel::Fixed(R,Ingenuity::Reel::Socket::Head).Device==R.Device;
    }

    // Use the existing spur model's pressure angle, module and pitch. The
    // flanks are sampled once per blank, never synthesized by the tick.
    static void Gear(FPart& Part, const FTooth& T, FLinearColor Finish)
    {
        using namespace Ingenuity::Millwright;
        const double Pitch=Ingenuity::Forge::Pitch(T);
        const double Root=Pitch-1.25*T.Module;
        const double Web=.72*Root;
        const double H=.5*T.Width;
        const FVector Side(H,0.,0.);
        Part.Rim({},Web,Root,T.Width,Finish,T.Count*2);
        Part.Rim({},.30,.78,T.Width+.26,Gunmetal,20);
        Part.Rim({-H-.17,0,0},.05,.51,.13,Bronze,6);
        Part.Rim({-H-.035,0,0},.81*Root,.88*Root,.075,Bronze,T.Count*2);
        const int Arms=T.Count>32 ? 6 : 4;
        for (int I=0; I<Arms; ++I)
        {
            const auto D=Ray(2.*UE_DOUBLE_PI*I/Arms);
            Part.Rail(D*.6,D*(Web+.1),H*1.48,FMath::Min(.66,Root*.23),Gunmetal);
            Part.Rail(D*.66-Side*.76,D*Web-Side*.76,.06,.14,I ? Finish : Vermilion);
        }
        const double Heights[]={Root,Pitch,Pitch+.5*T.Module,Pitch+T.Module};
        double Flank[4];
        for (int J=0; J<4; ++J) Flank[J]=Ingenuity::Forge::HalfTooth(T,Heights[J]);
        for (int I=0; I<T.Count; ++I)
        {
            const double Phase=I*2.*UE_DOUBLE_PI/T.Count;
            FVector Left=Ray(Phase-Flank[0])*Root, Right=Ray(Phase+Flank[0])*Root;
            const auto Metal=I ? Finish : Copper;
            for (int J=1; J<4; ++J)
            {
                const auto A=Ray(Phase-Flank[J])*Heights[J], B=Ray(Phase+Flank[J])*Heights[J];
                for (double Sign : {-1.,1.})
                {
                    const FVector X=Side*Sign;
                    Part.Quad(Left+X,Right+X,B+X,A+X,X,Metal);
                }
                Part.Quad(Left-Side,A-Side,A+Side,Left+Side,Left-Right,Metal);
                Part.Quad(Right-Side,B-Side,B+Side,Right+Side,Right-Left,Metal);
                Left=A;
                Right=B;
            }
            Part.Quad(Left-Side,Right-Side,Right+Side,Left+Side,Left+Right,I ? Metal : Cream);
        }
    }

    bool Valid() const
    {
        return Driver.IsValid() && Driven.IsValid() && Drum.IsValid() && Coil.IsValid() &&
            Cover.IsValid() && Feed.IsValid();
    }
    void Clear()
    {
        for (auto* Part : {&Cover,&Feed,&Driver,&Driven,&Coil,&Drum})
        {
            if (auto* Mesh=Part->Get()) Mesh->DestroyComponent();
            Part->Reset();
        }
    }

    bool Build(USceneComponent* Parent, UMaterialInterface* Finish, const FSpec& R)
    {
        using namespace Ingenuity::Millwright;
        if (!FitsView(R)) return false;
        Radius=R.RadiusM*100.;
        Half=R.WidthM*50.;
        Diameter=R.DiameterM*100.;
        Stored=R.LengthM*100.;
        DriverZero=R.DriverRad;
        DrivenZero=R.DrivenRad;
        Ratio=R.Ratio;
        Tint=R.Line.Definition==23 ? FLinearColor(.075f,.28f,.28f,.56f) :
            R.Line.Definition==21 ? Cream : FLinearColor(.73f,.56f,.32f,.78f);
        Axle={-15.,0.,-Radius};
        const double Face=.5*FMath::Max(R.Driver.Width,R.Driven.Width);
        WheelAxis=Axle-FVector(0.,Half+1.15+Face,0.);
        DriveAxis=WheelAxis-FVector(R.SpacingCm,0.,0.);
        Hinge=WheelAxis+FVector(7.85,-Face-.62,0.);

        FPart Pinion,Wheel,Barrel,Layer,Cheek,Guide;
        Gear(Pinion,R.Driver,Copper);
        Gear(Wheel,R.Driven,Bronze);
        const double Core=R.CoreM*100., Rim=R.RimM*100.;
        Barrel.Rim({},.31,Core,2.*Half,Heart,32);
        Barrel.Rim({-1.9,0,0},.025,.30,2.*Half+5.9,Gunmetal,16);
        for (double S : {-1.,1.})
        {
            const double At=S*(Half+.23);
            Barrel.Rim({At,0,0},.30,Rim,.46,Enamel,36);
            Barrel.Rim({At+S*.25,0,0},Rim-.35,Rim,.14,Bronze,36);
            Barrel.Rim({At+S*.35,0,0},.30,.83,.33,Gunmetal,18);
            for (int I=0; I<6; ++I)
            {
                const FVector D=Ray(I*UE_DOUBLE_PI/3.), C(At+S*.26,0.,0.);
                Barrel.Rail(C+D*.79,C+D*(Rim-.32),.1,.25,I ? Bronze : Vermilion);
            }
        }
        // Single wound layer. The sleeve shrinks axially as turns leave,
        // keeping the core and one retained turn visible at full extension.
        const double Total=Stored/(2.*UE_DOUBLE_PI*Radius);
        const int Grooves=FMath::Clamp(FMath::CeilToInt(Total),1,320);
        for (int I=0; I<Grooves; ++I)
        {
            const double Step=Total*Diameter/Grooves;
            Layer.Rim({(I+.5)*Step,0,0},Core,Core+Diameter,.97*Step,Grain(Tint,I),18);
        }
        Guide.Rail({0,0,0},{1,0,0},Diameter,Diameter,Tint);
        // A hinged steel guard, two inspection windows and a locking catch.
        const FLinearColor Blue(.044f,.084f,.103f,.35f);
        const double Span=R.SpacingCm+11.6;
        for (double S : {-1.,1.})
        {
            Cheek.Rail({0,0,7.7*S},{-Span,0,7.7*S},.48,.57,Blue);
            Cheek.Rail({-.2,-.27,7.7*S},{.2-Span,-.27,7.7*S},.11,.18,Bronze);
        }
        for (double X : {0.,-15.55,-Span})
            Cheek.Rail({X,0,-7.7},{X,0,7.7},.54,.47,Blue);
        Cheek.Rail({.2-Span,0.,0.},{-Span-1.,0.,0.},.8,2.,Bronze);
        Cheek.Rail({-Span-.9,0,-1.2},{-Span-.9,0,1.2},.47,.75,Vermilion);
        for (int I=0; I<4; ++I)
        {
            const double Z=-4.5+3.*I;
            Cheek.Rail({0.,0.,Z},{-15.55,0.,Z},.24,.66,Blue);
        }
        Cheek.Rail({-15.55,0.,0.},{-Span,0.,0.},.36,13.8,Blue);
        Cheek.Rail({-15.55,-.25,0.},{-Span,-.25,0.},.22,.85,Bronze);
        Driver=Pinion.FinishOn(Parent,Finish);
        Driven=Wheel.FinishOn(Parent,Finish);
        Drum=Barrel.FinishOn(Parent,Finish);
        Coil=Layer.FinishOn(Parent,Finish);
        Cover=Cheek.FinishOn(Parent,Finish);
        Feed=Guide.FinishOn(Parent,Finish);
        return Valid();
    }

    void Pose(double PaidM, double Lid)
    {
        const double Paid=FMath::Clamp(PaidM*100.,0.,Stored);
        const double Angle=Paid/Radius;
        auto Spin=[](double Rad) { return FQuat(FVector::RightVector,Rad)*Across(); };
        Driver->SetRelativeLocationAndRotation(DriveAxis,Spin(DriverZero+Angle/Ratio));
        Driven->SetRelativeLocationAndRotation(WheelAxis,Spin(DrivenZero+Angle));
        Drum->SetRelativeLocationAndRotation(Axle,Spin(Angle));
        const double Wound=(Stored-Paid)/(2.*UE_DOUBLE_PI*Radius)*Diameter;
        Coil->SetRelativeTransform(FTransform(Spin(Angle),Axle-FVector(0.,Half,0.),{(Stored-Paid)/Stored,1.,1.}));
        const FVector Exit(Axle.X,Wound-Half,0.);
        const FVector Lead=FVector(-1.35,0.,0.)-Exit;
        Feed->SetRelativeTransform(FTransform(Lead.ToOrientationQuat(),Exit,{Lead.Size(),1.,1.}));
        Cover->SetRelativeLocationAndRotation(Hinge,FQuat(FVector::UpVector,Lid*2.84));
    }
};
}
