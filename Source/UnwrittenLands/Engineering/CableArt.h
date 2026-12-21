#pragma once
#include "CablePath.h"
#include "CableEnds.h"
#include "StrandMesh.h"
#include "Millwright.h"

namespace Ingenuity::Forge::Cable
{
// Game thread. Positions and gauge are world cm. The root owns lifetime
// only. The host supplies the single live jacket simulation for each span.
struct Art final
{
    using Point=Flex::Point;
    using Trace=std::array<Point,11>;
    using Geometry=Millwright::FJoinery;
    Art()=default;
    Art(const Art&)=delete;
    Art& operator=(const Art&)=delete;
    ~Art() { Clear(); }

    // Side 0 is the first support. Numbers run from one to the core count.
    // The point used for picking is the actual end of the copper stub.
    static Point Tip(const Path& Route,int Side,int Number)
    {
        Trace P{};
        if (Route.Socket() && Number==1 && (Side==0 || Side==1))
            return Route.Pins[Side].At;
        return Fan(Route,Side,Number,P) ? P[5] : Point{};
    }
    // The owner can sweep these same ten edges before accepting a jumper.
    // The arch leaves the saddle on its exposed side. A post can face any
    // direction in the world, so there is no assumed board-local +X here.
    static bool TraceTail(const Path& Route,int Side,int Number,Point Post,Trace& Out)
    {
        if (!Flex::ContactDetail::FiniteCm(Post) || !Fan(Route,Side,Number,Out)) return false;
        const auto& Pin=Route.Pins[Side ? Route.Count : 0];
        const auto Delta=Post-Out[5];
        const double Reach=std::min(9.,.20*Delta.Size());
        const auto Bend=(Out[5]-Out[4])*(Reach*.5)+Pin.Hit.Normal*Reach;
        for (int I=1;I<5;++I)
        {
            const double T=I*.2;
            Out[5+I]=Out[5]+Delta*T+Bend*(4.*T*(1.-T));
            if (!Flex::ContactDetail::FiniteCm(Out[5+I])) return false;
        }
        Out[10]=Post;
        return true;
    }
    static double TailCm(const Path& Route,int Side,int Number,Point Post)
    {
        Trace P{};
        if (!TraceTail(Route,Side,Number,Post,P)) return 0.;
        double Length=0.;
        for (int I=1;I<=10;++I) Length+=(P[I]-P[I-1]).Size();
        return Length;
    }
    void Clear()
    {
        for (auto& Tube:Tubes) if (Tube) {Tube->Clear();Tube.Reset();}
        if (auto* Mesh=Fittings.Get()) Mesh->DestroyComponent();
        Fittings.Reset();
        Parent.Reset();
        Coating.Reset();
        Last={};
        Seen={};
    }
    // A single click leaves a visible boot or clip even before a second
    // point exists. It remains part of this draft until cut or cancelled.
    bool Start(USceneComponent* Root,UMaterialInterface* Finish,const Path& Route)
    {
        Clear();
        if (!IsValid(Root) || !IsValid(Finish) || !Route.Ticket || Route.Count ||
            Route.RadiusCm()<=0.) return false;
        Geometry Fixed;
        Saddle(Fixed,Route,0);
        auto* Mesh=Fixed.FinishOn(Root,Finish);
        Fittings=Mesh;
        if (!IsValid(Mesh) || !Mesh->IsRegistered()) {Clear();return false;}
        Mesh->SetAbsolute(true,true,true);
        Parent=Root; Coating=Finish; Last=Route;
        return true;
    }
    bool RetainsSpan(const Path& Route,int I) const {return Last.SameSpan(Route,I);}
    bool Draw(USceneComponent* Root,UMaterialInterface* Finish,const Path& Route,
              const std::array<Flex::Span<Path::Links>,Path::Max>& Bodies,const Ends* Terminated=nullptr)
    {
        if (!IsInGameThread()) return false;
        auto Reject=[this](){Clear();return false;};
        if (!IsValid(Root) || !Root->IsRegistered() || !IsValid(Root->GetOwner()) ||
            !IsValid(Finish) || !Route.Valid()) return Reject();
        if (Parent.Get()!=Root || Coating.Get()!=Finish || Last.Stock!=Route.Stock) Clear();
        Parent=Root;
        Coating=Finish;
        const auto Mark=Terminated ? Terminated->Seen() : Stamp{};
        if (Terminated && (!Mark.Id || !Mark.Revision || Terminated->Count()!=Cores(Route) ||
            (Terminated->Routed() && *Terminated->Routed()!=Route))) return Reject();
        // A change of slack alone does not move any fasteners.
        if (!Fittings.IsValid() || !Fittings->IsRegistered() || Last.Count!=Route.Count ||
            Last.Pins!=Route.Pins || Mark!=Seen || Last.Ticket!=Route.Ticket)
        {
            Geometry Fixed;
            if (!Details(Fixed,Route,Terminated)) return Reject();
            auto* Mesh=Fittings.Get();
            if (!Mesh || !Mesh->IsRegistered())
            {
                if (Mesh) Mesh->DestroyComponent();
                Mesh=Fixed.FinishOn(Root,Finish);
                Fittings=Mesh;
                if (!IsValid(Mesh) || !Mesh->IsRegistered()) return Reject();
                Mesh->SetAbsolute(true,true,true);
            }
            else Mesh->CreateMeshSection_LinearColor(0,Fixed.Points,Fixed.Faces,Fixed.Normals,
                {},{},{},{},Fixed.Colors,{},false,false);
        }
        const bool Bundle=std::holds_alternative<Recipe>(Route.Stock);
        std::array<FVector,Path::Max+1> Bends;
        Bends.fill(FVector::ZeroVector);
        for (int I=1;I<Route.Count;++I) if (Route.Plain(I))
        {
            const Point At=Route.Pins[I].At;
            const auto A=V(At-Bodies[I-1].Nodes[Path::Links-1]).GetSafeNormal();
            const auto B=V(Bodies[I].Nodes[1]-At).GetSafeNormal();
            Bends[I]=(A+B).GetSafeNormal();
            if (Bends[I].IsNearlyZero()) Bends[I]=A;
        }
        for (int I=0;I<Path::Max;++I)
        {
            auto& Tube=Tubes[I];
            if (I>=Route.Count)
            {
                if (Tube) {Tube->Clear();Tube.Reset();}
                continue;
            }
            const auto& Nodes=Bodies[I].Nodes;
            if (Nodes.front()!=Route.Pins[I].At || Nodes.back()!=Route.Pins[I+1].At) return Reject();
            for (auto P:Nodes) if (!Flex::ContactDetail::FiniteCm(P)) return Reject();
            if (!Tube) Tube=MakeUnique<FStrandMesh>();
            auto* Mesh=Tube->LiveMesh();
            const bool New=!Mesh || !Mesh->IsRegistered();
            if (New)
            {
                Tube->Build(Root,Finish,Route.RadiusCm(),Bundle ? Rubber() : Jacket(Route));
                Mesh=Tube->LiveMesh();
                if (!Mesh) return Reject();
                Mesh->SetAbsolute(true,true,true);
            }
            if (New || Tube->Body.Nodes!=Nodes || Bends[I]!=Previous[I] || Bends[I+1]!=Previous[I+1])
            {
                Tube->Body.Nodes=Nodes;
                if (!Tube->PublishGround(Bends[I],Bends[I+1])) return Reject();
            }
        }
        Previous=Bends;
        Last=Route;
        Seen=Mark;
        return true;
    }
public:
    static bool FreshEnd(const Path& Route,int Side,int Number,Trace& Out)
    {
        return Fan(Route,Side,Number,Out);
    }
private:
    std::array<TUniquePtr<FStrandMesh>,Path::Max> Tubes{};
    std::array<FVector,Path::Max+1> Previous{};
    TWeakObjectPtr<UProceduralMeshComponent> Fittings;
    TWeakObjectPtr<USceneComponent> Parent;
    TWeakObjectPtr<UMaterialInterface> Coating;
    Path Last{};
    Stamp Seen{};

    static FVector V(Point P) {return FVector(P.X,P.Y,P.Z);}
    static Point Cm(FVector P) {return {P.X,P.Y,P.Z};}
    static FLinearColor Jacket(const Path& Route)
    {
        const auto* Post=Route.Socket();
        return !Post ? Dye(Colour::Orange) : Post->Signal ?
            FLinearColor(.39f,.036f,.019f,.69f) : FLinearColor(.019f,.136f,.318f,.70f);
    }
    static FLinearColor Rubber() {return {.027f,.055f,.061f,.66f};}
    static FLinearColor Dye(Colour Color)
    {
        static const FLinearColor Pigment[]={
            {.65f,.027f,.014f,.56f},{.016f,.155f,.68f,.63f},{.023f,.42f,.108f,.61f},
            {.94f,.59f,.016f,.63f},{.016f,.019f,.026f,.74f},{.87f,.86f,.77f,.69f},
            {.89f,.199f,.022f,.6f},{.31f,.042f,.56f,.62f}};
        return Pigment[static_cast<unsigned>(Color)];
    }
    static FVector Along(FVector D,FVector N)
    {
        auto U=D-N*(D|N);
        if (U.IsNearlyZero())
        {
            const auto F=FMath::Abs(N.Z)<.9 ? FVector::UpVector : FVector::ForwardVector;
            U=F-N*(F|N);
        }
        return U.GetSafeNormal();
    }
    static int Cores(const Path& Route)
    {
        const auto* Set=std::get_if<Recipe>(&Route.Stock);
        return Set ? Set->Count : 1;
    }
    static bool Fan(const Path& Route,int Side,int Number,Trace& P)
    {
        if (Side<0 || Side>1 || Number<1 || Number>Cores(Route) || !Route.Valid()) return false;
        const auto& Pin=Route.Pins[Side ? Route.Count : 0];
        const auto Other=Route.Pins[Side ? Route.Count-1 : 1].At;
        const auto N=V(Pin.Hit.Normal).GetSafeNormal();
        const auto D=Along(V(Route.Exit[Side]==Point{} ? Pin.At-Other : Route.Exit[Side]),N);
        const auto Spread=(N^D)*(3.2*(Number-.5*(Cores(Route)+1)));
        P[0]=Pin.At;
        P[1]=P[0]+Cm(D*1.9+N*.61+Spread*.16);
        P[2]=P[0]+Cm(D*4.+N*1.8+Spread*.55);
        P[3]=P[0]+Cm(D*7.+N*3.6+Spread);
        P[4]=P[0]+Cm(D*10.+N*4.+Spread);
        P[5]=P[0]+Cm(D*12.+N*4.+Spread);
        for (int I=1;I<=5;++I) if (!Flex::ContactDetail::FiniteCm(P[I])) return false;
        return true;
    }

    // Turn a part about an arbitrary world axis. Pair cap triangles into
    // quads so neither winding nor normals depend on a preferred view.
    static void Turn(Geometry& G,FVector A,FVector B,double R,FLinearColor Finish,int Sides=10)
    {
        const auto D=(B-A).GetSafeNormal();
        if (D.IsNearlyZero()) return;
        const auto U=Along(FVector::UpVector,D),V0=D^U;
        auto Around=[&](int I)
        {
            const double T=I*(2.*UE_DOUBLE_PI/Sides);
            return (U*FMath::Cos(T)+V0*FMath::Sin(T))*R;
        };
        for (int I=0;I<Sides;I+=2)
        {
            const auto P=Around(I),Q=Around(I+1),S=Around(I+2);
            G.Quad(A+P,B+P,B+Q,A+Q,P+Q,Finish);
            G.Quad(A+Q,B+Q,B+S,A+S,Q+S,Finish);
            G.Quad(A,A+P,A+Q,A+S,-D,Finish);
            G.Quad(B,B+P,B+Q,B+S,D,Finish);
        }
    }
    static void Saddle(Geometry& G,const Path& Route,int I)
    {
        const auto& Pin=Route.Pins[I];
        const auto C=V(Pin.At),N=V(Pin.Hit.Normal).GetSafeNormal();
        const auto Before=I ? V(Route.Pins[I-1].At) : C;
        const auto After=I<Route.Count ? V(Route.Pins[I+1].At) : C;
        const auto D=Along(After-Before,N),Across=D^N;
        const double R=Route.RadiusCm();
        const bool End=I==0 || I==Route.Count;
        const auto Sleeve=std::holds_alternative<Recipe>(Route.Stock) ? Rubber() : Dye(Colour::Orange);
        // Through points on the ground are lengths of one continuous jacket.
        if (!End && !Pin.Clip) return;
        Turn(G,C-D*.59,C+D*.59,R+.035,Sleeve,14);
        if (Pin.Clip)
        {
            const auto Base=V(Pin.Hit.Mount.At)+N*.16;
            G.Rail(Base-Across*(R+1.39),Base+Across*(R+1.39),.32,1.58,Millwright::Gunmetal,N);
            G.Rail(Base,C-N*(R+.11),1.12,1.26,Millwright::Gunmetal,D);
            Turn(G,C-D*.51,C+D*.51,R+.27,Millwright::Bronze,16);
            for (int Sign:{-1,1})
            {
                const auto Bolt=Base+Across*(Sign*(R+.84));
                Turn(G,Bolt+N*.14,Bolt+N*.43,.37,Millwright::Gunmetal,6);
                const auto Slot=Bolt+N*.434;
                G.Rail(Slot-Across*.24,Slot+Across*.24,.026,.094,Rubber(),N);
            }
        }
        if (End)
        {
            const auto Heading=Route.Exit[I ? 1 : 0];
            const auto Exit=Heading==Point{} ? (I ? D : -D) : Along(V(Heading),N);
            Turn(G,C+Exit*.55,C+Exit*1.67,R+.15,Millwright::Gunmetal,16);
            Turn(G,C+Exit*1.12,C+Exit*1.46,R+.22,Millwright::Bronze,16);
        }
    }
    static void NumberTag(Geometry& G,int Number,FVector C,FVector D,FVector N)
    {
        // Small enamel ferrule with raised digits, readable without hue.
        const auto X=N^D;
        G.Rail(C-D*1.12,C+D*1.12,1.72,.29,Millwright::Cream,X);
        constexpr int Mask[]={0,6,91,79,102,109,125};
        const auto Face=C+N*.157;
        const FVector2D Grid[]={{-.4,.72},{.4,.72},{.4,0.},{.4,-.72},{-.4,-.72},{-.4,0.}};
        auto At=[&](int I){return Face+X*Grid[I].X+D*Grid[I].Y;};
        for (int I=0;I<7;++I) if (Mask[Number]&(1<<I))
        {
            const auto A=At(I<6 ? I : 5),B=At(I<6 ? (I+1)%6 : 2);
            G.Rail(A,B,.046,.143,Rubber(),N);
        }
    }
    static bool Breakout(Geometry& G,const Path& Route,int Side,int Number,const Tail* Attached)
    {
        const auto* Set=std::get_if<Recipe>(&Route.Stock);
        const auto Color=Set ? Dye(Set->Cores[Number-1].Color) : Jacket(Route);
        const auto Gauge=Set ? Set->Cores[Number-1].Gauge : std::get<Copper::Grade>(Route.Stock);
        const auto Grade=Copper::StockFor(Gauge);
        const double R=Grade.RadiusCm(),Bare=.1*FMath::Sqrt(Grade.AreaMM2/UE_DOUBLE_PI);
        Trace P{};
        const bool Live=Attached && Attached->PartId;
        if (Live)
        {
            if (!TraceTail(Route,Side,Number,Attached->Post,P)) return false;
            double Length=0.;
            for (int I=1;I<=10;++I) Length+=(P[I]-P[I-1]).Size();
            if (!Flex::ContactDetail::FiniteCm(Attached->LengthCm) ||
                std::abs(Length-Attached->LengthCm)>1.e-6) return false;
        }
        else if (!Fan(Route,Side,Number,P)) return false;
        const auto N=V(Route.Pins[Side ? Route.Count : 0].Hit.Normal).GetSafeNormal();
        const auto D=V(P[5]-P[4]).GetSafeNormal();
        for (int I=1;I<=4;++I)
        {
            const auto A=V(P[I-1]),B=V(P[I]);
            const auto T=(B-A).GetSafeNormal();
            Turn(G,A-T*.045,B+T*.045,R,Color);
        }
        NumberTag(G,Number,V(P[4])-D*1.53+N*(R-.16),D,N);
        const auto Shoulder=V(P[4]),TipAt=V(P[5]);
        Turn(G,Shoulder-D*.23,Shoulder+D*.17,R+.054,Millwright::Bronze);
        if (!Live)
        {
            Turn(G,Shoulder+D*.15,Shoulder+D*.86,.63*R,Millwright::Copper);
            Turn(G,Shoulder+D*.84,TipAt,Bare,Millwright::Copper,8);
            return true;
        }
        if (IsJoint(Attached->PartId))
        {
            // Each leg has its own ferrule, converging on the same point.
            const auto Hub=V(Attached->Post);
            const auto Leg=(V(P[9])-Hub).GetSafeNormal();
            Turn(G,Hub-Leg*.12,Hub+Leg*1.2,.83,Millwright::Copper,12);
            Turn(G,Hub+Leg*.83,Hub+Leg*1.08,.88,Millwright::Gunmetal,12);
        }
        // Connected cores carry insulation through the fan to a copper
        // lug seated on the measured post. Only the small crimp is bare.
        Turn(G,Shoulder+D*.16,TipAt,R,Color);
        Turn(G,TipAt-D*.53,TipAt+D*.05,R+.08,Millwright::Gunmetal);
        for (int I=6;I<=10;++I)
        {
            const auto A=V(P[I-1]),B=V(P[I]);
            const auto T=(B-A).GetSafeNormal();
            if (I<10) Turn(G,A-T*.05,B+T*.05,R,Color);
            else
            {
                const auto SeatAt=B-T*FMath::Min(1.26,(B-A).Size()*.65);
                Turn(G,A-T*.05,SeatAt,R,Color);
                Turn(G,SeatAt-T*.09,B,R+.13,Millwright::Copper);
            }
        }
        return true;
    }
    static bool Details(Geometry& G,const Path& Route,const Ends* Terminated)
    {
        if (const auto* Post=Route.Socket())
        {
            // The severed jumper has no made-up saddle, clip or 12 cm
            // breakout. Put the lug and exposed copper on the paid length.
            const int Free=Route.Pins[0].Stud ? 1 : 0;
            const auto End=V(Route.Pins[Free].At),Start=V(Post->At);
            const auto D=(End-Start).GetSafeNormal();
            const double R=Route.RadiusCm();
            const double Grip=FMath::Min(1.5,FVector::Dist(Start,End)*.28);
            const auto Seat=V(Post->Hit.Mount.At);
            Turn(G,Seat,Start,R,Jacket(Route),12);
            Turn(G,Seat,Seat+V(Post->Hit.Normal)*.9,R+.12,Millwright::Bronze,12);
            Turn(G,Start-D*.12,Start+D*Grip,R+.11,Millwright::Gunmetal,12);
            Turn(G,Start+D*(.6*Grip),Start+D*(.82*Grip),R+.16,Millwright::Bronze,12);
            if (!Terminated) return false;
            const auto* TailAt=Terminated->Read(Free,1);
            if (!TailAt) return false;
            if (TailAt->PartId) return Breakout(G,Route,Free,1,TailAt);
            Turn(G,End-D*(Grip*.44),End,R+.018,Millwright::Copper,12);
            return true;
        }
        for (int I=0;I<=Route.Count;++I) Saddle(G,Route,I);
        for (int Side=0;Side<2;++Side)
        {
            const auto* Bank=Terminated ? Terminated->Bank(Side) : nullptr;
            if (Terminated && (!Bank || Bank->At!=Route.Pins[Side ? Route.Count : 0].At)) return false;
            for (int Number=1;Number<=Cores(Route);++Number)
            {
                const auto* Connection=Terminated ? Terminated->Read(Side,Number) : nullptr;
                if ((Terminated && !Connection) || !Breakout(G,Route,Side,Number,Connection)) return false;
            }
        }
        return true;
    }
};
}
