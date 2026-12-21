#pragma once
#include "ProceduralMeshComponent.h"
#include "SurveyRebound.h"
#include "../../Verdant/Zephyr/FallThreads.h"
#include "../../Verdant/Terra/ProvinceLanding.h"
#include "../../Horizon.h"

namespace WayfinderII::SurveyHost
{
// Use surface tracks on the original film or a detached curtain over a
// verified receiving pool. Neither mode grants navigation or buoyancy.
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
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    uint32 SourceSeed=0;
    int32 Observations=0,CrestSamples=0;
    int32 ThreadDense=0,ThreadThin=0,ThreadMoving=0;
    uint8 PreviousAlpha[FSurveyPlunge::Streams+1]{};
    double Started=0.;
    FVector Midstream=FVector::ZeroVector;
    double Motion=0.;
    double Residual=0.;
#endif
    FSurveyPlunge Jet;
    FSurveyRebound Rebound;
    bool SolidCrest=false;
    using FThreads=Verdant::Zephyr::FallThreads::Profile;
    TOptional<FThreads> Threads;
    TArray<FThreads::Launch> Emitted;
    // One immutable triplet for each streak or bubble. The two angular
    // factors displace a streak or aim a splash, depending on its slot.
    struct FLaunch { double Wobble,X,Y; };
    TArray<FLaunch> Launches;
    TArray<FVector> SheetPoints;
    TArray<FColor> SheetTints;
    TArray<FVector2D> SheetUV;
    TArray<int32> SheetFaces;

    struct FStream { double U,Distance,Core; };
    struct FSample { FVector P; double Ripple,Break; };
    TArray<FStream> Streams;

    // Use the same surface function at the frame time and at the
    // fractional release time so the two paths cannot drift apart.
    FSample StreamPoint(int32 I,double T,double When) const
    {
        const auto& S=Streams[I];
        const double Clock=When-T*Jet.Flight;
        const double Ripple=FMath::Sin(Clock*10.+S.U*23.)+.5*FMath::Sin(Clock*19.-S.U*41.);
        const double Break=FMath::Sin(67.*S.U+Ripple+T*5.);
        FVector P=Jet.Air(S.U,T,S.Distance);
        P+=Jet.Forward*((4.*Ripple+3.*Break)*T);
        P+=Jet.Across*(T*(4.*S.Core+1.4*Ripple));
        if (T==1.) P.Z=Jet.Receiving(P)-18.;
        return {P,Ripple,Break};
    }

    void ShapeSheet(float Light,bool Create)
    {
        // Translucent spray material with a continuous middle under the
        // breaking strands. No sky reflection plane between lip and pool.
        constexpr int32 N=FSurveyPlunge::Streams,H=FSurveyPlunge::Steps;
        SheetPoints.Reset((N+1)*(H+1));
        SheetTints.Reset((N+1)*(H+1));
        for (int32 I=0;I<=N;++I)
        {
            const double Core=Streams[I].Core;
            const double Edge=FMath::Min(1.,double(FMath::Min(I,N-I))*.53);
            for (int32 J=0;J<=H;++J)
            {
                const double T=double(J)/H;
                const auto [P,Ripple,Break]=StreamPoint(I,T,Time);
                float Head=float(.64+.23*Core+.18*Break+.12*Ripple);
                double Coverage=FMath::Clamp(.82+.20*Core+.14*Break-.25*T+.39*FMath::Max(0.,1.-T*6.),.18,.98);
                // Keep the thick upper flow continuous against the sky.
                // Taper at different heights as each stream breaks apart.
                if (Threads)
                {
                    const auto Body=Threads->Read(I,Time-T*Jet.Flight);
                    const auto Shade=FThreads::Shade(Body,T,Core,Break,Ripple);
                    Head=float(Shade.White);
                    Coverage=Shade.Coverage;
                }
                else if (SolidCrest && J<=15)
                {
                    const double End=.55+.055*Core+.025*Break;
                    const double Fade=FMath::Clamp((T-.34)/(End-.34),0.,1.);
                    Coverage=FMath::Lerp(1.,Coverage,Fade*Fade*(3.-2.*Fade));
                }
                // The streamlets and impact spray overlap at the foot. Keep the
                // crest bright and let the gaps between threads read below.
                const float White=Light*(.021f+(.057f+.063f*float(T))*FMath::Max(.04f,Head));
                const float Density=float(Edge*Coverage);
                SheetPoints.Add(P);
                SheetTints.Add(FLinearColor(.57f*White,.83f*White,White,Density).ToFColor(false));
                if (!Create) continue;
                SheetUV.Add(FVector2D(.5,.5));
                if (I && J)
                {
                    const int K=SheetPoints.Num()-1;
                    SheetFaces.Append({K-H-2,K-H-1,K-1,K-1,K-H-1,K});
                }
            }
        }
    }

    void SubmitSheet(UProceduralMeshComponent& Water,bool Create)
    {
        if (Create)
        {
            Water.SetMaterial(1,Water.GetMaterial(0));
            Water.CreateMeshSection(1,SheetPoints,SheetFaces,{},SheetUV,SheetTints,{},false);
        }
        else Water.UpdateMeshSection(1,SheetPoints,{},SheetUV,SheetTints,{});
    }

    // At half a stream's width, the last strip crosses its diagonal
    // halfway down. Intersect the two rendered triangles, in order,
    // with the receiving surface, rather than launching at the buried hem.
    FVector Impact(int32 I) const
    {
        constexpr int32 Stride=FSurveyPlunge::Steps+1;
        const int32 B=(I+1)*Stride-1,D=B+Stride;
        return Waterline(SheetPoints[B-1],SheetPoints[B],SheetPoints[D-1],SheetPoints[D]);
    }

    // Evaluate just the last two triangles at the instant of emission,
    // including fractional frames and packets already in flight on arrival.
    FVector ReleasedAt(int32 I,double When) const
    {
        const auto At=[&](int32 K,double T){return StreamPoint(K,T,When).P;};
        constexpr double Penultimate=double(FSurveyPlunge::Steps-1)/FSurveyPlunge::Steps;
        return Waterline(At(I,Penultimate),At(I,1.),At(I+1,Penultimate),At(I+1,1.));
    }

    FVector Waterline(FVector UpperA,FVector LowerA,FVector UpperB,FVector LowerB) const
    {
        const FVector Diagonal=(LowerA+UpperB)*.5;
        const bool Last=Diagonal.Z>Jet.Receiving(Diagonal);
        FVector A=Last ? Diagonal : (UpperA+UpperB)*.5;
        FVector C=Last ? (LowerA+LowerB)*.5 : Diagonal;
        for (int32 J=0;J<10;++J)
        {
            const FVector P=(A+C)*.5;
            if (P.Z>Jet.Receiving(P)) A=P;
            else C=P;
        }
        return (A+C)*.5;
    }

    void DrawJet(float Light)
    {
        // New packets sample their own release times. Only the legacy
        // spray and the short editor audit use the current waterline.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        const bool Audit=Observations<48 && FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage"));
#else
        constexpr bool Audit=false;
#endif
        const bool LiveStrike=!Rebound.Enabled() || Audit;
        // Each stream crosses the brink, accelerates, and terminates in
        // the water. A separate population rebounds and drifts outward.
        for (int32 I=0;I<Tracks.Num();++I)
        {
            const auto& T=Tracks[I];
            const double U=(I+.5)/Tracks.Num();
            const double Fringe=FMath::Min(1.,FMath::Min(U,1.-U)*14.);
            const double Width=T.Width*(.33+.67*Fringe);
            const FVector Strike=LiveStrike ? Impact(I) : FVector::ZeroVector;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Audit) Residual=FMath::Max(Residual,FMath::Abs(Strike.Z-Jet.Receiving(Strike)));
#endif
            const double Flow=.64+.36*FMath::Sin(U*39.+1.4*FMath::Sin(U*22.));
            const double Fall=Jet.Flight,Distance=Jet.Throw(U);
            const auto AtTime=[&](double S){
                if (S<0.) return Jet.Air(U,0.,Distance)+Jet.Forward*(Distance*S/Fall);
                return Jet.Air(U,S/Fall,Distance);
            };
            for (int32 J=0;J<T.Bubbles;++J)
            {
                const double Phase=T.Phase+J*.61803398875;
                const auto& Launch=Launches[I*T.Bubbles+J];
                const double Wobble=Launch.Wobble;
                FVector Centre,Axis,W;
                double Density,Bright;
                if (J<FSurveyRebound::First)
                {
                    const double S=FMath::Fmod(Time+Phase*(Fall+.30),Fall+.30)-.30;
                    const double Factor=FMath::Clamp(S/Fall,0.,1.);
                    const auto Body=Threads ? Emitted[I*FSurveyRebound::First+J].Sample(
                        *Threads,I+.5,Time-S,Phase,Fall+.30) : FThreads::Flow{};
                    const double Radius=Threads ? (.042+.015*Wobble)*(.75+.39*Body.Thick) : .048+.016*Wobble;
                    const auto A=AtTime(S-Radius),B=AtTime(FMath::Min(Fall+.015,S+Radius));
                    Centre=(A+B)*.5;
                    Centre.Z+=3.;
                    Centre+=Jet.Forward*(Factor*(11.+9.*Launch.X));
                    Centre+=Jet.Across*(Width*(.39+.51*Factor)*Wobble);
                    Axis=(B-A)*.5;
                    W=Jet.Across*(Width*(.32+.10*Launch.Y+.18*Factor));
                    Density=FMath::Clamp((S+.30)*5.,0.,1.)*(.40+.14*Wobble)*Fringe;
                    Bright=.088+.07*Factor+.046*Wobble;
                    if (Threads)
                    {
                        // Individual streamlets fan out in the air. Taper
                        // lateral excursion before the measured pool hit.
                        const double Bend=Width*Fringe*(1.32*Body.Drift+.56*Launch.Y);
                        // Offset both ends independently so a streak spanning
                        // the lip or pool cannot snap when its centre crosses.
                        const auto Bow=[&](double Age){
                            const double T01=FMath::Clamp(Age/Fall,0.,1.);
                            return 4.*T01*(1.-T01)*Bend;
                        };
                        const double NearEnd=Bow(S-Radius),FarEnd=Bow(S+Radius);
                        Centre+=Jet.Across*(.5*(NearEnd+FarEnd));
                        Axis+=Jet.Across*(.5*(FarEnd-NearEnd));
                        W*=.50+.48*Body.Thick;
                        // Merge the tail into the impact before the phase
                        // wraps. The main curtain stays immersed throughout.
                        Density*=(.34+.90*Body.Thick)*Verdant::Zephyr::FallThreads::Ease((Fall-S)/Radius);
                        Bright*=.82+.31*Body.Thick;
                    }
                }
                else if (Rebound.Rolling && J>=FSurveyRebound::Fine && J<=FSurveyRebound::MistIndex)
                {
                    Rebound.Spray(I,J,Jet,Phase,Wobble,[this](int32 K,double When){return ReleasedAt(K,When);},
                        Centre,Axis,W,Density,Bright);
                }
                else
                {
                    const FVector Radial=Jet.Forward*Launch.X+Jet.Across*Launch.Y;
                    const bool Spray=J<29;
                    const bool Mist=Rebound.Enabled() && J==FSurveyRebound::MistIndex;
                    const double Period=Mist ? .89+.14*Wobble :
                        (Spray ? .42+.16*Wobble+.25*Flow : 1.5+.38*Wobble);
                    const double T0=FMath::Fmod(Time/Period+Phase,1.);
                    const FVector Start=Rebound.Enabled() ? Rebound.Release(I,J,T0*Period,Jet,
                        [this](int32 K,double When){return ReleasedAt(K,When);}) : Strike;
                    Centre=Start+Radial*((Spray ? 88. : 120.)*T0);
                    Centre+=Jet.Forward*(T0*(Spray ? 26. : 132.));
                    const double Size=(Spray ? 9.+T0*38. : 29.+T0*42.)*(.65+.4*Flow+.21*Wobble);
                    // Receiving reads XY only. Reuse the centre depth
                    // after the vertical spray or foam offset below.
                    double CentreDepth=0.;
                    Centre.Z=Jet.Receiving(Centre,(!Spray || (Rebound.Enabled() && !Mist)) ? &CentreDepth : nullptr);
                    Centre.Z+=Spray ? .5*Jet.Gravity*Period*Period*T0*(1.-T0) : 3.+T0;
                    Axis=Spray ? (FVector::UpVector+Radial*.55)*Size :
                        (Radial*.46+Jet.Forward)*Size*.57;
                    W=Jet.Across*(Spray ? Size*.53 : Size);
                    Density=(Spray ? .29 : .51)*(1.-T0*T0)*(.47+.53*Flow);
                    if (Rebound.Enabled() && Spray && !Mist)
                        Density*=FMath::Clamp((CentreDepth-3.)/27.,0.,1.);
                    if (Mist) Rebound.Puff(I,Jet,Start,T0*Period,Phase,Centre,Axis,W,Density);
                    if (!Spray)
                    {
                        // Cover the four corners too. A pool patch may
                        // drift into a bank even if its centre stays wet.
                        double Margin=FMath::Min(200.,CentreDepth);
                        for(const auto& Sample:{Centre+Axis+W,Centre+Axis-W,Centre-Axis+W,Centre-Axis-W})
                        {
                            double Depth=0.;
                            Jet.Receiving(Sample,&Depth);
                            Margin=FMath::Min(Margin,Depth);
                        }
                        Density*=FMath::Clamp((Margin-3.)/27.,0.,1.);
                    }
                    // A missing impact cannot start a packet even if it
                    // would subsequently drift over an intact wet face.
                    if (Rebound.Enabled() && !Rebound.Supported(I,J)) Density=0.;
                    Bright=.114+.045*Wobble+.038*Flow;
                }
                // Fade just the diffuse plume. Keep the individual droplets,
                // contact foam and the shoreline depth mask intact.
                if (J==FSurveyRebound::MistIndex && Rebound.Enabled())
                {
                    Density*=.76;
                    Bright*=.84;
                }
                const float L=float(Bright*Light);
                const auto Tint=FLinearColor(.76f*L,.92f*L,L,float(Density)).ToFColor(false);
                Vertices.Append({Centre-Axis-W,Centre-Axis+W,Centre+Axis-W,Centre+Axis+W});
                for(int K=0;K<4;++K) Colours.Add(Tint);
            }
        }
    }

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
        Jet=Map.Jet;
        if (Jet.Active)
        {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            SourceSeed=Ground.Seed();
#endif
            SolidCrest=!FParse::Param(FCommandLine::Get(),TEXT("NoProvinceCrest"));
            if (!FParse::Param(FCommandLine::Get(),TEXT("NoProvinceBreakup")))
                Rebound.Columns.SetNum(FSurveyPlunge::Streams);
            if (SolidCrest && Rebound.Enabled() && FParse::Param(FCommandLine::Get(),TEXT("ProvinceThreads")))
            {
                Threads.Emplace(FThreads{uint32(Site.Layout)^uint32(Site.Layout>>32)});
                Emitted.SetNum(FSurveyPlunge::Streams*FSurveyRebound::First);
            }
            Streams.Reset(FSurveyPlunge::Streams+1);
            for (int32 I=0;I<=FSurveyPlunge::Streams;++I)
            {
                const double U=double(I)/FSurveyPlunge::Streams;
                Streams.Add(FStream{U,Jet.Throw(U),FMath::Sin(43.*U+1.8*FMath::Cos(17.*U))});
            }
            constexpr int32 PerStream=34;
            Launches.Reset(PerStream*FSurveyPlunge::Streams);
            for(int I=0;I<FSurveyPlunge::Streams;++I)
            {
                FTrack T;
                T.Width=Random.FRandRange(9.f,26.f);
                T.Phase=Random.FRand();
                T.Bubbles=PerStream;
                for (int32 J=0;J<PerStream;++J)
                {
                    const double Spin=(T.Phase+J*.61803398875)*6.2831853;
                    const double Angle=Spin*1.73;
                    Launches.Add(FLaunch{FMath::Sin(Spin*3.3),
                        J<22 ? FMath::Cos(Spin) : FMath::Cos(Angle),
                        J<22 ? FMath::Cos(Spin*2.) : FMath::Sin(Angle)});
                }
                Capacity+=4*T.Bubbles;
                Tracks.Add(MoveTemp(T));
            }
        }
        else for (int Row=0;Row<56;++Row)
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

    void Draw(AActor& Host,AIsland& Island,FVector Origin,double Dt,bool Visible,const FVector2D* SharedWind=nullptr,
              bool SurveyProximity=true)
    {
        if (!Capacity || !Island.SprayMaterial) return;
        Time+=Dt;
        auto* Water=Film.Get();
        if (SurveyProximity && !Visible && Jet.Active && FVector::DistSquared(Host.GetActorLocation(),Origin+Jet.Lip)<FMath::Square(15000.)) Visible=true;
        if (!Visible)
        {
            if (Water && Water->IsVisible()) Water->SetVisibility(false);
            return;
        }
        Vertices.Reset(Capacity);
        Colours.Reset(Capacity);
        const float Light=Island.HasFace() ? FMath::Clamp(Island.ClimateAt(Host.GetWorld()->GetTimeSeconds()).Light/8.f,.04f,1.f) : 1.f;
        if (Jet.Active)
        {
            ShapeSheet(Light,!Water);
            if (Rebound.Enabled())
            {
                const double Now=Host.GetWorld()->GetTimeSeconds();
                const FVector ContactCentre=Origin+Impact(FSurveyPlunge::Streams/2);
                Rebound.View(Host.GetWorld(),Origin);
                Rebound.Begin(Time,Dt,SharedWind ? *SharedWind : Island.WindAt(Now),Island.GustAt(ContactCentre,Now,.15f),Island.SprayDensity);
            }
            DrawJet(Light);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Rebound.Rolling && Rebound.Frames==47)
                UE_LOG(LogTemp,Display,TEXT("PROVINCE_BILLOW seed=%u frames=48 fine=%d highest_cm=%.3f"),
                    SourceSeed,Rebound.Beads,Rebound.Highest);
            if (Rebound.Enabled() && Rebound.Frames<48 && ++Rebound.Frames==48)
                UE_LOG(LogTemp,Display,TEXT("PROVINCE_BREAKUP seed=%u frames=48 start=%d keep=%d wet_cm=%.5f depth_cm=%.3f visible=%d retired=%d travel_cm=%.4f wind=%.3f,%.3f"),
                    SourceSeed,Rebound.Released,Rebound.Held,Rebound.Error,Rebound.Least,Rebound.Visible,Rebound.Retired,
                    Rebound.Travel,Rebound.Wind.X,Rebound.Wind.Y);
#endif
        }
        else for (const auto& T:Tracks)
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
            if (Jet.Active) SubmitSheet(*Water,true);
            Water->RegisterComponent();
            Film=Water;
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_FOAM paths=%d vertices=%d registered=%d"),
                Tracks.Num(),Capacity,int(Water->IsRegistered()));
        }
        else
        {
            if (!Water->IsVisible()) Water->SetVisibility(true);
            Water->UpdateMeshSection(0,Vertices,{},{},Colours,{});
            if (Jet.Active) SubmitSheet(*Water,false);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Jet.Active && Observations<48 && FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")))
            {
                // Keep checking after the first upload. Read the actual
                // updated section for two seconds on the 24 Hz route.
                const auto* LiveSheet=Water->GetProcMeshSection(1);
                constexpr int32 Stride=FSurveyPlunge::Steps+1,Count=FSurveyPlunge::Streams+1;
                if (!LiveSheet || LiveSheet->ProcVertexBuffer.Num()!=Count*Stride ||
                    Water->GetMaterial(1)!=Island.SprayMaterial.Get()) return;
                const auto& LiveVertices=LiveSheet->ProcVertexBuffer;
                for (int32 I=0;I<Count;++I)
                {
                    const FVector Top=LiveVertices[I*Stride].Position;
                    const FVector Base=LiveVertices[(I+1)*Stride-1].Position;
                    if (!Top.Equals(Jet.Air(double(I)/(Count-1),0.,0.),.001) ||
                        FMath::Abs(Base.Z-Jet.Receiving(Base)+18.)>.001) return;
                    if (SolidCrest && I>=2 && I<Count-2)
                    {
                        for (int32 J=0;J<=8;++J)
                        {
                            const auto& V=LiveVertices[I*Stride+J];
                            if (V.Color.A!=255 || V.UV0!=FVector2D(.5,.5)) return;
                            ++CrestSamples;
                        }
                    }
                    if (Threads && I>=2 && I<Count-2)
                    {
                        const auto Alpha=LiveVertices[I*Stride+18].Color.A;
                        ThreadThin+=int32(Alpha<72);
                        ThreadDense+=int32(Alpha>180);
                        if (Observations>0 && FMath::Abs(int32(Alpha)-int32(PreviousAlpha[I]))>8)
                            ++ThreadMoving;
                        PreviousAlpha[I]=Alpha;
                    }
                    for (int32 J=1;J<Stride;++J)
                    {
                        const int32 K=I*Stride+J;
                        if (!(LiveVertices[K-1].Position.Z>LiveVertices[K].Position.Z)) return;
                    }
                }
                const FVector Mid=LiveVertices[(Count/2)*Stride+Stride/2].Position;
                if (Observations==0) { Started=Time; Midstream=Mid; }
                Motion=FMath::Max(Motion,FVector::Dist(Mid,Midstream));
                if (++Observations==48 && SolidCrest)
                    UE_LOG(LogTemp,Display,TEXT("PROVINCE_CREST seed=%u samples=%d"),SourceSeed,CrestSamples);
                if (Observations==48 && Threads)
                    UE_LOG(LogTemp,Display,TEXT("PROVINCE_THREADS seed=%u thin=%d dense=%d changed=%d"),
                        SourceSeed,ThreadThin,ThreadDense,ThreadMoving);
                if (Observations==48)
                    UE_LOG(LogTemp,Display,TEXT("PROVINCE_FLIGHT updates=%d elapsed=%.6f motion_cm=%.4f impact_cm=%.5f"),
                        Observations,Time-Started,Motion,Residual);
            }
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
                if (Jet.Active)
                {
                    const auto* Air=Water->GetProcMeshSection(1);
                    if (!Air || Air->ProcVertexBuffer.Num()!=SheetPoints.Num() ||
                        Air->ProcIndexBuffer.Num()!=SheetFaces.Num() || Air->bEnableCollision) return;
                    for (int I=0;I<SheetPoints.Num();++I)
                        if (SheetPoints[I].ContainsNaN() || Air->ProcVertexBuffer[I].Position!=SheetPoints[I]) return;
                    UE_LOG(LogTemp,Display,TEXT("PROVINCE_PLUNGE streams=%d nodes=%d faces=%d replaced=%d"),
                        Tracks.Num(),SheetPoints.Num(),SheetFaces.Num()/3,Jet.Replaced);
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
