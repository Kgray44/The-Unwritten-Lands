#include "Homestead.h"
#include "HomeRules.h"
#include "HearthShape.h"
#include "../Horizon.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

AHomeAssembly::AHomeAssembly()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Footprint")));
    PrimaryActorTick.bCanEverTick=false;
    bReplicates=false; // The island replicates the ledger. Geometry is a local realization.
}

void AHomeAssembly::Make(UHomestead& Homes,const FHomePiece& P,bool Preview,bool Valid)
{
    using namespace HomeRules;
    Piece=P;
    SetActorLocationAndRotation(Homes.Island().GetActorLocation()+P.At,P.Facing());
    if (!Preview) GetRootComponent()->SetMobility(EComponentMobility::Static);
    const K V=P.Kind;
    const auto B=Bounds(P);
    const FColor Oak(134,87,54),Dark(73,48,37),Stone(100,107,110),Copper(179,104,61),Metal(48,61,62),
        Canvas(217,199,158),Gold(232,176,83),Moss(82,108,82);
    const FColor Wood=P.Finish==1 ? FColor(160,122,84) : P.Finish==2 ? FColor(87,70,54) : Oak;
    const FColor Heart(uint8(Wood.R*.93),uint8(Wood.G*.9),uint8(Wood.B*.88));
    const FColor Grain=FColor(uint8(Wood.R*.8),uint8(Wood.G*.78),uint8(Wood.B*.78));
    const FColor Cloth=P.Finish==1 ? FColor(136,76,54) : P.Finish==2 ? Moss : FColor(45,93,100);
    TMap<uint64,UInstancedStaticMeshComponent*> Groups;
    auto Shape=[&](FColor Tone,FVector Centre,FVector Size,FRotator R=FRotator::ZeroRotator,bool Round=false)
    {
        if (GetNetMode()==NM_DedicatedServer) return;
        if (Preview) Tone=Valid ? FColor(74,211,177) : FColor(250,99,72);
        // A regular mesh can switch to the emissive surface in place.
        // That material does not have an instanced mesh shader.
        if (V==K::Lantern && Round && !Preview)
        {
            Globe=NewObject<UStaticMeshComponent>(this);
            Globe->SetMobility(EComponentMobility::Static);
            Globe->SetupAttachment(GetRootComponent());
            Globe->SetStaticMesh(Homes.Round);
            Globe->SetMaterial(0,P.Active ? Homes.LanternGlass() : Homes.Finish(Stone));
            Globe->SetRelativeTransform(FTransform(R,Centre,Size/100.));
            Globe->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Globe->SetCanEverAffectNavigation(false);
            Globe->SetCastShadow(!P.Active);
            Globe->RegisterComponent();
            return;
        }
        const uint64 Key=uint64(Tone.ToPackedARGB())+(uint64(Round)<<32);
        auto& Mesh=Groups.FindOrAdd(Key);
        if (!Mesh)
        {
            Mesh=NewObject<UInstancedStaticMeshComponent>(this);
            if (!Preview) Mesh->SetMobility(EComponentMobility::Static);
            Mesh->SetupAttachment(GetRootComponent());
            Mesh->SetStaticMesh(Round ? Homes.Round : Homes.Timber);
            Mesh->SetMaterial(0,Homes.Finish(Tone));
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(!Preview);
        }
        Mesh->AddInstance(FTransform(R,Centre,Size/100.));
    };
    auto Solid=[&](FVector C,FVector Size,FRotator R=FRotator::ZeroRotator)
    {
        if (Preview) return;
        auto* Box=NewObject<UBoxComponent>(this);
        Box->SetMobility(EComponentMobility::Static);
        Box->SetupAttachment(GetRootComponent());
        Box->InitBoxExtent(Size*.5);
        Box->SetRelativeLocationAndRotation(C,R);
        Box->SetCanEverAffectNavigation(false);
        Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetGenerateOverlapEvents(false);
        Box->RegisterComponent();
    };
    auto Legs=[&](double X,double Y,double H,double Width)
    {
        for (double I : {-X,X}) for (double J : {-Y,Y}) Shape(Dark,{I,J,H*.5},{Width,Width,H});
    };
    auto PanelBoards=[&](double Y,double W,double Low,double H)
    {
        const int N=FMath::CeilToInt32(W/20.);
        // Recess the joint behind each board. Keep both openings clear.
        Shape(Dark,{0,Y,Low+H*.5},{7,W,H});
        for (int I=0;I<N;++I)
        {
            const double Centre=Y-W*.5+W*(I+.5)/N;
            Shape(I%4==2 ? Heart : Wood,{0,Centre,Low+H*.5},{10,W/N-.35,H});
            if (H<60. || W/N<6.) continue;
            for (double Side : {-1.,1.})
            {
                const double T=.18+.11*((I*7+P.Socket)%6);
                const double D=Centre+(I%3-1)*W/N*.24;
                const double Knot=Low+T*H;
                const double GrainX=Side*5.04;
                if (I%5==2)
                {
                    Shape(Grain,{GrainX,D,Knot},{.24,1.7,4.6},FRotator::ZeroRotator,true);
                    for (double Arc : {-1.,1.})
                        Shape(Grain,{GrainX,D+1.15,Knot+Arc*6.},{.12,.32,12.2},{0,0,Arc*-6.});
                }
                else Shape(Grain,{GrainX,D,Knot},{.12,.38,H*.23});
                Shape(Grain,{GrainX,D+1.6,Low+(.78-T*.62)*H},{.12,.25,H*.32});
            }
        }
        Solid({0,Y,Low+H*.5},{14,W,H});
    };
    auto Orb=[&](FColor C,FVector At,FVector Size){Shape(C,At,Size,FRotator::ZeroRotator,true);};
    if (Preview && V==K::Tent)
    {
        const double E=HomePhysics::TentEave,R=HomePhysics::TentRidge,Y=HomePhysics::TentRun;
        for (double Sign : {-1.,1.})
        {
            for (double Z : {0.,E}) Shape(Cloth,{0,Sign*Y,Z},{2*B.X,2.6,2.6});
            Shape(Cloth,{Sign*B.X,0,0},{2.5,2*Y,2.5});
            for (double X : {-B.X,B.X})
            {
                Shape(Cloth,{X,Sign*Y,E*.5},{2.6,2.6,E});
                Shape(Cloth,{X,Sign*Y*.5,(E+R)*.5},{2.6,FMath::Sqrt(Y*Y+(R-E)*(R-E)),2.6},
                    {0,0,Sign*FMath::RadiansToDegrees(FMath::Atan2(R-E,Y))});
            }
            // A short arrow points in through each open gable.
            Shape(Cloth,{Sign*(B.X-31.),0,6},{62,5,3});
            for (double Side : {-1.,1.})
                Shape(Cloth,{Sign*(B.X-51.),Side*9.,6},{31,5,3},{0,Sign*Side*38.,0});
        }
        Shape(Cloth,{0,0,R},{2*B.X,3,3});
    }
    else if (Preview)
    {
        const double Z=(B.High+B.Low)*.5,Height=B.High-B.Low;
        for (double X : {-B.X,B.X}) for (double Y : {-B.Y,B.Y})
            Shape(Cloth,{X,Y,Z},{2.,2.,Height});
        for (double Level : {B.Low,B.High})
        {
            for (double X : {-B.X,B.X}) Shape(Cloth,{X,0,Level},{2.,B.Y*2,2.});
            for (double Y : {-B.Y,B.Y}) Shape(Cloth,{0,Y,Level},{B.X*2,2.,2.});
        }
        Shape(Cloth,{B.X*.7,0,B.High},{B.X*.6,4,3});
        for (double Side : {-1.,1.}) Shape(Cloth,{B.X*.9,Side*B.X*.08,B.High},{B.X*.24,3,3},{0,-Side*38,0});
    }
    else if (Deck(V))
    {
        Shape(Dark,{0,0,-4},{359,359,2});
        for (int I=0;I<20;++I)
        {
            Shape(I%5==3 ? Heart : Wood,{0,-171.+I*18.,-3.},{359.6,17.45,6});
            Shape(Grain,{-92.+(I*41)%185,-175.+18.*I+I%8,.03},{98.+(I*29)%65,.4,.08});
        }
        for (double Y : {-168.,0.,168.}) Shape(Dark,{0,Y,-11},{359,15,10});
        Solid({0,0,-8},{360,360,16});
        if (!Preview && Post(V)) for (double X : {-157.,157.}) for (double Y : {-157.,157.})
        {
            const auto S=Homes.Island().SampleEnvironment(GetActorTransform().TransformPosition({X,Y,0}));
            const double Length=S.bValid ? FMath::Clamp(GetActorLocation().Z-S.FloorZ,16.,240.) : 16.;
            Shape(V==K::Foundation ? Stone : Dark,{X,Y,-Length*.5-5},{25,25,Length});
            Shape(Metal,{X,Y,-13},{27,27,6});
            if (Length>28.) Solid({X,Y,-Length*.5},{25,25,Length});
        }
    }
    else if (Panel(V))
    {
        // One L return per clockwise joint. A separately placed structural column
        // still owns the centre of the joint and carries beam loads.
        Shape(Dark,{0,170,130},{16,18,260});
        for (double Y : {-155.,155.}) Shape(Dark,{0,Y,130},{17,12,260});
        Shape(Dark,{0,0,251},{18,322,18});
        if (V==K::Wall) PanelBoards(0,322,0,246);
        else
        {
            const double Half=V==K::Door ? HomePhysics::DoorHalf : 102.;
            for (double Side : {-1.,1.}) PanelBoards(Side*(161+Half)*.5,161-Half,0,246);
            PanelBoards(0,Half*2,222,38);
            if (V==K::Door)
            {
                // Exterior guide and pulls keep an open doorway findable from
                // the approach. The existing jamb boxes still take the aim ray.
                Shape(Dark,{6,0,231},{2,296,12});
                Shape(Gold,{7.25,0,228},{1,291,1.5});
                for (double Side : {-1.,1.})
                {
                    const double Y=Side*HomePhysics::LeafY(P.Active);
                    const double Pull=-Side*HomePhysics::HandleY(P.Active);
                    constexpr double ZGrip=HomePhysics::PullHeight;
                    Shape(Cloth,{-6,Y,110},{5,68,220});
                    for (double Z : {12.,202.}) Shape(Dark,{-9,Y,Z},{3,68,9});
                    Shape(Gold,{-11,Pull,ZGrip},{4,3,21});
                    Shape(Dark,{6,Side*(Half+3.),111},{2,6,222});
                    Shape(Dark,{7.5,Side*143.,231},{2,4,15});
                    // The closed face sits further inside than the jamb.
                    const double Face=P.Active ? 5. : -3.5;
                    Shape(Dark,{Face+.55,Pull,ZGrip},{1.2,8,31});
                    for (double Z : {ZGrip-10.,ZGrip+10.})
                        Shape(Gold,{(Face+8.)*.5,Pull,Z},{8.-Face,3.5,3.5});
                    Shape(Gold,{7.75,Pull,ZGrip},{2.5,2.5,22});
                }
                if (!P.Active) Solid({0,0,HomePhysics::DoorTop*.5},{18,Half*2,HomePhysics::DoorTop});
            }
            else
            {
                PanelBoards(0,204,0,94);
                Shape(Dark,{0,0,94},{21,218,7});
                for (double Y : {-97.,0.,97.}) Shape(Dark,{0,Y,158},{9,5,130});
                Shape(Wood,{0,0,174},{9,202,4});
                if (P.Active)
                    for (int I=0;I<12;++I)
                        Shape(Cloth,{-7,0,101.+10.*I},{3,204,10.5},{12,0,0});
                Solid({0,0,158},{5,204,128});
            }
        }
    }
    else if (V==K::Roof && P.CurbMm)
    {
        // Cut the heads on the pitch. One small mesh carries all four
        // uprights and their exact query surface through the mitre.
        TArray<FVector> Vertices,Normals;
        TArray<int32> Faces;
        const auto Face=[&](FVector A,FVector B0,FVector D,FVector E)
        {
            const int32 I=Vertices.Num();
            const FVector N=((B0-A)^(D-A)).GetSafeNormal();
            Vertices.Append({A,B0,D,E});
            Faces.Append({I,I+2,I+1,I,I+3,I+2});
            for (int K0=0;K0<4;++K0) Normals.Add(N);
        };
        for (const auto& Part : HomeSpan::Patch(P.CurbMm))
        {
            if (Part.Rake>0.)
            {
                FVector Foot[4],Head[4];
                for (int I=0;I<4;++I)
                {
                    const double X=(I==0 || I==3 ? -.5 : .5)*Part.Width;
                    const double Y=(I<2 ? -.5 : .5)*Part.Length;
                    Foot[I]={Part.X+X,Part.Y+Y,Part.Z-.5*Part.Depth};
                    Head[I]={Part.X+X,Part.Y+Y,Part.Top(Y)};
                }
                Face(Head[0],Head[1],Head[2],Head[3]);
                Face(Foot[3],Foot[2],Foot[1],Foot[0]);
                for (int I=0;I<4;++I)
                {
                    const int J=(I+1)%4;
                    Face(Foot[I],Foot[J],Head[J],Head[I]);
                }
                continue;
            }
            const FVector C(Part.X,Part.Y,Part.Z),Size(Part.Width,Part.Length,Part.Depth);
            const FRotator Slope(0.,0.,-FMath::RadiansToDegrees(FMath::Atan(Part.Slope)));
            const bool Sheet=Part.Slope>0.;
            Shape(Sheet ? Metal : Part.Length>300. ? Dark : Wood,C,Size,Slope);
            Solid(C,Size,Slope);
            if (Sheet)
            {
                // Raised copper seams and folded downhill edge.
                for (int I=-4;I<=4;++I)
                    Shape(Copper,C+Slope.RotateVector({I*44.,0.,4.}),{2.,Part.Length,1.5},Slope);
                Shape(Copper,C+Slope.RotateVector({0.,-Part.Length*.5,0.}),{Part.Width,2.,9.},Slope);
            }
        }
        auto* Uprights=NewObject<UProceduralMeshComponent>(this);
        Uprights->SetMobility(Preview ? EComponentMobility::Movable : EComponentMobility::Static);
        Uprights->SetupAttachment(GetRootComponent());
        Uprights->SetCanEverAffectNavigation(false);
        Uprights->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Uprights->SetCollisionEnabled(Preview ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
        Uprights->SetGenerateOverlapEvents(false);
        Uprights->SetCastShadow(!Preview);
        Uprights->bUseComplexAsSimpleCollision=true;
        Uprights->CreateMeshSection(0,Vertices,Faces,Normals,TArray<FVector2D>{},TArray<FColor>{},TArray<FProcMeshTangent>{},!Preview);
        if (GetNetMode()!=NM_DedicatedServer)
            Uprights->SetMaterial(0,Homes.Finish(Preview ? (Valid ? FColor(74,211,177) : FColor(250,99,72)) : Wood));
        Uprights->RegisterComponent();
    }
    else if (V==K::Roof || V==K::Tent)
    {
        const bool Tent=V==K::Tent;
        const double Eave=Tent ? HomePhysics::TentEave : 0.;
        const double Rise=Tent ? HomePhysics::TentRidge-Eave : 72.,Run=Tent ? HomePhysics::TentRun : 186.;
        if (Tent && GetNetMode()!=NM_DedicatedServer)
        {
            // Fixed poles and a taut ridge. Let the unsupported cloth belly fall
            // between the hems. Collision stays on the original pitched planes.
            auto* Fabric=NewObject<UProceduralMeshComponent>(this);
            Fabric->SetMobility(EComponentMobility::Static);
            Fabric->SetupAttachment(GetRootComponent());
            Fabric->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Fabric->SetCanEverAffectNavigation(false);
            Fabric->RegisterComponent();
            TArray<FVector> Vertices,Normals;
            TArray<FVector2D> UV;
            TArray<int32> Indices;
            constexpr int Across=12,Down=8;
            for (double Side : {-1.,1.})
            {
                auto Point=[&](double U,double T)
                {
                    const double Slack=(1.-U*U)*3.5*FMath::Sin(UE_PI*T);
                    return FVector(U*B.X,Side*Run*T,Eave+Rise*(1.-T)-Slack);
                };
                for (double Face : {-1.,1.})
                {
                    const int Offset=Vertices.Num();
                    for (int I=0;I<=Across;++I) for (int J=0;J<=Down;++J)
                    {
                        const double U=2.*I/Across-1.,T=double(J)/Down;
                        Vertices.Add(Point(U,T));
                        UV.Emplace(I/double(Across),T);
                        const auto Along=Point(U+.001,T)-Point(U-.001,T);
                        const auto Fall=Point(U,T+.001)-Point(U,T-.001);
                        Normals.Add((Along^Fall).GetSafeNormal()*(Side*Face));
                        if (!I || !J) continue;
                        const int A=Offset+(I-1)*(Down+1)+J-1,D=A+Down+2;
                        if (Side==Face) Indices.Append({A,A+1,D,A,D,D-1});
                        else Indices.Append({A,D,A+1,A,D-1,D});
                    }
                }
                auto Hem=[&](FVector From,FVector To)
                {
                    const auto Line=To-From;
                    Shape(Canvas,(From+To)*.5,{Line.Size()+.15,1.6,1.6},Line.Rotation());
                };
                for (int I=0;I<Across;++I)
                    Hem(Point(2.*I/Across-1.,1.),Point(2.*(I+1)/Across-1.,1.));
                for (double U : {-1.,-.5,0.,.5,1.})
                    for (int J=0;J<Down;++J)
                        Hem(Point(U,double(J)/Down),Point(U,double(J+1)/Down));
            }
            Fabric->CreateMeshSection(0,Vertices,Indices,Normals,UV,TArray<FColor>{},TArray<FProcMeshTangent>{},false);
            Fabric->SetMaterial(0,Homes.Finish(Cloth));
        }
        const double Angle=FMath::RadiansToDegrees(FMath::Atan2(Rise,Run));
        const double Length=FMath::Sqrt(Rise*Rise+Run*Run);
        for (double Side : {-1.,1.})
        {
            const FRotator Slope(0.,0.,Side*Angle);
            const FVector C(0,Side*Run*.5,Eave+Rise*.5);
            if (!Tent)
            {
                Shape(Metal,C,{B.X*2,Length,7.},Slope);
                for (int I=-4;I<=4;++I) Shape(Copper,C+FVector(I*B.X*.24,0,4.),{2,Length,3},Slope);
            }
            Solid(C,{B.X*2,Length,5},Slope);
        }
        Shape(Dark,{0,0,Eave+Rise},{B.X*2,9,9});
        if (Tent)
        {
            for (double Y : {-Run,Run})
            {
                Shape(Cloth,{0,Y,Eave*.5},{267,3,Eave});
                Solid({0,Y,Eave*.5},{267,5,Eave});
                for (double X : {-131.,131.}) Shape(Oak,{X,Y,Eave*.5},{6,6,Eave+5.});
            }
            Shape(Canvas,{0,0,1},{267,246,2});
        }
        else for (int I=0;I<7;++I) for (double X : {-176.,176.})
            Shape(Wood,{X,0,Eave+5.+I*10.},{8,350.-I*50.,9.75});
    }
    else if (V==K::Stairs)
    {
        for (int I=0;I<6;++I)
        {
            FVector C(-75.+30.*I,0,-10.-I*20.);
            Shape(Wood,C,{30,152,20});
            Solid(C,{30,152,20});
        }
    }
    else if (V==K::Rail)
    {
        for (int I=-4;I<=4;++I) Shape(Dark,{0,I*39.,48},{9,7,96});
        Shape(Wood,{0,0,93},{14,322,10});
        Shape(Wood,{0,0,20},{8,320,7});
        Solid({0,0,49},{14,322,98});
    }
    else
    {
        Solid({0,0,B.High*.5},{B.X*2,B.Y*2,B.High});
        if (V==K::Column || V==K::Beam)
        {
            Shape(Wood,{0,0,B.High*.5},{2*B.X,2*B.Y,B.High});
            if (V==K::Column) for (double Z : {16.,243.}) Shape(Metal,{0,0,Z},{19,19,7});
        }
        else if (V==K::Lantern)
        {
            Shape(Metal,{0,0,4},{24,24,8});
            Shape(Copper,{0,0,34},{26,26,6});
            Orb(P.Active ? Gold : Stone,{0,0,20},{19,19,26});
            for (double X : {-9.,9.}) for (double Y : {-9.,9.}) Shape(Metal,{X,Y,20},{2,2,28});
            for (double Y : {-7.,7.}) Shape(Metal,{0,Y,41},{2,2,11});
            Shape(Copper,{0,0,47},{3,16,3});
        }
        else if (V==K::Fire)
        {
            for (int I=0;I<HearthShape::Stones;++I)
            {
                const auto R=HearthShape::Rock(P.Id.A,I);
                const FRotator A(0.,360.*I/HearthShape::Stones,0.);
                Shape(I%3 ? Stone : FColor(77,80,83),A.RotateVector({R.Radius,0,R.Height*.5-1.}),
                    {R.Depth,R.Width,R.Height},{0,A.Yaw+R.Twist,0},true);
            }
            Orb(Metal,{0,0,1},{72,72,4});
            for (double Side : {-1.,1.})
            {
                Shape(Dark,{Side*2.,Side*14.,5.},{61,10,10},{0,Side*5.,0});
                Shape(Grain,{Side*15.,-Side*3.,14.},{55,9,8},{0,88.+Side*8.,0});
            }
            if (P.Active && GetNetMode()!=NM_DedicatedServer) Kindle(Homes);
        }
        else if (V==K::Mat || V==K::Bed)
        {
            const double H=B.High;
            if (V==K::Bed) { Legs(90,44,32,11); Shape(Wood,{0,0,27},{208,108,12}); }
            Shape(Cloth,{0,0,H*.75},{B.X*2,B.Y*2,H*.5});
            for (double X : {-77.,-72.,72.,77.}) Shape(Canvas,{X,0,H},{3,2*B.Y,.6});
            if (V==K::Bed) Orb(Canvas,{-79,0,H},{43,80,14});
        }
        else if (Table(V) || V==K::Chair)
        {
            const double H=V==K::Chair ? 46. : B.High;
            Legs(B.X-7,B.Y-7,H-4,7);
            if (V==K::Table)
            {
                // Four planks and a continuous recessed underside. Surface and
                // support sockets remain exactly at the height of the boards.
                Shape(Dark,{0,0,H-4.5},{123,79,3});
                for (int I=0;I<4;++I)
                {
                    const double Y=-30.+20.*I;
                    Shape(I==2 ? Heart : Wood,{0,Y,H-2},{124,19.72,4});
                    Shape(Grain,{-17.+(I*23)%38,Y-6.+I,H+.03},{56.+I*3.,.22,.08});
                    Shape(Grain,{28.-I*15.,Y+5.,H+.03},{37.+I*6.,.28,.08});
                    for (double End : {-52.,52.})
                        Shape(Dark,{End,Y,H+.03},{1.45,1.45,.18},FRotator::ZeroRotator,true);
                }
                Shape(Grain,{-39.,-9.,H+.03},{4.8,1.75,.14},FRotator::ZeroRotator,true);
            }
            else Shape(Wood,{0,0,H-3},{B.X*2,B.Y*2,6});
            if (V==K::Chair)
            {
                Shape(Cloth,{-23,0,74},{6,53,37});
                for (double Y : {-21.,21.}) Shape(Dark,{-22,Y,67},{7,7,51});
            }
            if (V==K::Bench) Shape(Metal,{60,0,87},{12,84,3});
        }
        else if (V==K::Shelf)
        {
            Legs(18,56,158,7);
            for (double Z : {11.,58.,105.,155.}) Shape(Wood,{0,0,Z},{44,120,5});
        }
        else if (V==K::Chest)
        {
            Shape(Wood,{0,0,22},{60,106,44});
            Shape(Dark,{0,0,49},{59,106,9});
            if (P.Active) Shape(Cloth,{5,0,54},{48,24,2});
            for (double Y : {-39.,39.}) Shape(Metal,{0,Y,22},{62,6,45});
            Shape(Gold,{30,0,37},{5,9,13});
        }
        else if (V==K::Frame)
        {
            Shape(Dark,{0,0,21},{5,52,38});
            Shape(Canvas,{3,0,21},{1,46,32});
            Shape(Cloth,{4,0,21},{1,42,28});
            Shape(Gold,{5,0,17},{1,42,2});
            Orb(Canvas,{5,11,26},{1,9,9});
            Shape(Wood,{0,0,2},{20,44,4});
        }
        else if (V==K::Kettle)
        {
            Orb(Copper,{0,0,10},{24,25,21});
            Shape(Metal,{0,0,21},{15,15,3});
            Shape(Copper,{11,0,13},{13,6,6},{45,0,0});
            Shape(Dark,{0,0,27},{5,18,4});
        }
        else
        {
            Orb(Cloth,{0,0,10},{20,20,21});
            for (int I=-2;I<=2;++I)
            {
                Shape(Moss,{0,I*2.,27},{1,1,26},{0,0,I*10.});
                Orb(I%2 ? Gold : Canvas,{0,I*4.,39.-I*I},{6,6,5});
            }
        }
    }
    for (const auto& Pair : Groups) Pair.Value->RegisterComponent();
    if (!Preview && Light(V) && P.Active && GetNetMode()!=NM_DedicatedServer) AddLight();
}

void AHomeAssembly::Kindle(UHomestead& Homes)
{
    // Two shared materials. Build the taper once and move the entire flame
    // around the ember bed on the same weather sample as the sound and light.
    Flames=NewObject<UProceduralMeshComponent>(this);
    Flames->SetupAttachment(GetRootComponent());
    Flames->SetRelativeLocation({0,0,HearthShape::BaseZ});
    Flames->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Flames->SetCanEverAffectNavigation(false);
    Flames->SetCastShadow(false);
    Flames->RegisterComponent();
    constexpr int Ring=HearthShape::Sides;
    for (int Section=0;Section<2;++Section)
    {
        TArray<FVector> Points,Normals;
        TArray<FVector2D> UV;
        TArray<int32> Faces;
        const int End=Section ? HearthShape::Count : HearthShape::Outer;
        for (int I=Section ? HearthShape::Outer : 0;I<End;++I)
        {
            const auto& F=HearthShape::Tongues[I];
            const int Start=Points.Num();
            for (int J=0;J<HearthShape::Layers;++J) for (int K=0;K<Ring;++K)
            {
                const auto V=HearthShape::Vertex(F,J,K);
                Points.Emplace(V.X,V.Y,V.Z);
                const double Phase=K*2.*UE_PI/Ring;
                Normals.Add(FVector(FMath::Cos(Phase),FMath::Sin(Phase),.15*J).GetSafeNormal());
                UV.Emplace(double(K)/Ring,V.Z/F.Length);
            }
            const auto Tip=HearthShape::Vertex(F,HearthShape::Layers,0);
            Points.Emplace(Tip.X,Tip.Y,Tip.Z);
            Normals.Add(FVector::UpVector);
            UV.Emplace(.5,1.);
            HearthShape::Faces(Start,[&](int32 A,int32 B,int32 C){ Faces.Append({A,B,C}); });
        }
        Flames->CreateMeshSection(Section,Points,Faces,Normals,UV,TArray<FColor>{},TArray<FProcMeshTangent>{},false);
        Flames->SetMaterial(Section,Section ? Homes.LanternGlass() : Homes.Finish(FColor(255,103,23)));
    }
}

void AHomeAssembly::AddLight()
{
    const bool Fire=Piece.Kind==EHomeKind::Fire;
    Glow=NewObject<UPointLightComponent>(this);
    Glow->SetupAttachment(GetRootComponent());
    Glow->SetRelativeLocation({0,0,Fire ? 54. : 29.});
    Glow->SetLightColor(FLinearColor(1.f,Fire ? .34f : .73f,Fire ? .20f : .40f));
    Glow->SetAttenuationRadius(Fire ? 480.f : 375.f);
    Glow->SetCastShadows(false);
    Glow->RegisterComponent();
}

bool AHomeAssembly::SwitchLantern(UHomestead& Homes,const FHomePiece& Next)
{
    // Only an on/off change can reuse the assembly. Moving, packing, changing
    // support or restoring different geometry still follows ordinary retirement.
    if (Piece.Kind!=EHomeKind::Lantern || Piece.Active==Next.Active ||
        !IsValid(Globe.Get()) || !Globe->IsRegistered()) return false;
    FHomePiece Expected=Piece;
    Expected.Active=Next.Active;
    if (Expected!=Next || HomeRules::Packed(Next)) return false;
    if (Piece.Active && (!IsValid(Glow.Get()) || !Glow->IsRegistered())) return false;
    if (!Piece.Active && Glow) return false;
    Piece=Next;
    Globe->SetMaterial(0,Piece.Active ? Homes.LanternGlass() : Homes.Finish(FColor(100,107,110)));
    Globe->SetCastShadow(!Piece.Active);
    if (Piece.Active) AddLight();
    else
    {
        Glow->DestroyComponent();
        Glow=nullptr;
    }
    return true;
}

void AHomeAssembly::Weather(const AIsland& Island,float Cover)
{
    if (!Glow) return;
    if (Piece.Kind==EHomeKind::Lantern)
    {
        Glow->SetIntensity(float(650.*(1.+.07*Cover)));
        return;
    }
    const auto S=Island.SampleEnvironment(GetActorLocation());
    if (!S.bValid) return;
    const double Rain=S.Rain*(1.-Cover);
    Sound(Island,float(Rain));
    const double Flutter=(.04+.12*S.Gust*(1.-Cover))*FMath::Sin(S.ServerSeconds*8.2+Piece.Id.A%17);
    if (Flames)
    {
        const double Exposure=1.-Cover;
        const FVector Wind=GetActorTransform().InverseTransformVectorNoScale(FVector(S.Wind.X,S.Wind.Y,0.));
        const auto Motion=HearthShape::Weather(Rain,S.Gust*Exposure,Wind.Size()*Exposure,Flutter);
        const FVector Up=(FVector::UpVector+Wind.GetSafeNormal()*Motion.Lean).GetSafeNormal();
        Flames->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,Up));
        Flames->SetRelativeScale3D({1.,1.,Motion.Height});
    }
    Glow->SetIntensity(float(1800.*(1.-.85*Rain)*(1.+Flutter)));
}
