// Inside FFieldSpool. Both display and submit resolve the actual tips.
// No junction or electrical edit is created by hovering.
struct FJoinAim
{
    uint64 Peer=0,Revision=0;
    int Side=-1,Core=0;
    uint32 Joint=0;
    FieldCableTool::P Hub{};
    bool operator==(const FJoinAim&) const=default;
};
FJoinAim Target{};
uint32 FreshJoint() const
{
    namespace F=Ingenuity::Forge;
    bool Taken[F::JointSlots]{};
    for (const auto& R:Runs) if (R->Closed)
        for (int Side=0;Side<2;++Side) for (int N=1;N<=R->Count();++N)
        {
            const auto Item=R->Terminals.Read(Side,N)->PartId;
            if (F::IsJoint(Item)) Taken[Item-F::JointBase-1]=true;
        }
    for (int I=0;I<F::JointSlots;++I) if (!Taken[I]) return F::JointBase+1+I;
    return 0;
}

View OfferJoint(Run& R,const TSharedPtr<FGroundMachine>& Rig)
{
    using namespace FieldCableTool;
    Target={};
    auto V=R.Read();
    if (!R.Closed || !R.Editing || R.Selected<0 || !V.OriginCm.IsSet() || R.Post>=0) return V;
    const auto& From=*R.Terminals.Read(R.Selected,R.Number);
    if (From.PartId && !F::IsJoint(From.PartId)) return V;
    FVector Eye,Dir;
    if (!R.Ray(Eye,Dir) || !R.Sight(Eye,V.OriginCm.GetValue())) return V;
    // The six-core fan extends less than 16 cm beyond each saddle.
    const FVector PawnEye=R.Walker->GetPawnViewLocation();
    const double MaxBankDistance=FieldDeviceDetail::Reach+24.;
    Run* Best=nullptr;
    for (const auto& Ptr:Runs)
    {
        auto& Other=*Ptr;
        if (&Other==&R || !Other.Closed || !Other.Valid() || Other.Driver!=R.Driver || Other.Land!=R.Land) continue;
        if (FVector::DistSquared(PawnEye,World(Other.Terminals.Bank(0)->At))>MaxBankDistance*MaxBankDistance &&
            FVector::DistSquared(PawnEye,World(Other.Terminals.Bank(1)->At))>MaxBankDistance*MaxBankDistance) continue;
        Other.Ground=Rig;
        int N=1;
        const int End=Other.BankAt(Eye,Dir,N);
        if (End<0 || (Best && (Other.BankGap>Best->BankGap ||
            (Other.BankGap==Best->BankGap && Other.BankDepth>=Best->BankDepth)))) continue;
        Best=&Other;
        Target={Other.Id,Other.Terminals.Seen().Revision,End,N};
    }
    if (!Best) return V;
    auto& Other=*Best;
    const auto& To=*Other.Terminals.Read(Target.Side,Target.Core);
    const auto Tip=C::Art::Tip(Other.Route(),Target.Side,Target.Core);
    V.Subject=Other.Id;
    V.AimCm=World(Tip);
    V.Allowed=false;
    V.Verb.Reset();
    V.Reason=TEXT("Choose a free tip or an existing joint");
    if (From.PartId && From.PartId==To.PartId)
    {
        V.Reason=FString::Printf(TEXT("Joined at %u   Aim at a free tip to branch"),From.PartId-F::JointBase);
        return V;
    }
    if ((To.PartId && !F::IsJoint(To.PartId)) || (To.PartId && From.PartId)) return V;
    if (!Other.Sight(Eye,V.AimCm) || !Other.Anchored()) return V;
    R.LayoutSeen=Rig ? Rig->Group.Bench.View.Seen : S::Stamp{};
    if (Rig && (!Rig->Valid() || Rig->Mode!=Phase::Idle ||
        Rig->Group.Editing(R.LayoutSeen).Status!=S::Result::Available))
    {
        V.Reason=TEXT("Stop the rig before joining cables");
        return V;
    }
    const bool Branch=From.PartId || To.PartId;
    const auto& Pivot=Other.Route().Pins[Target.Side ? Other.Route().Count : 0];
    Target.Joint=From.PartId ? From.PartId : To.PartId ? To.PartId : FreshJoint();
    Target.Hub=From.PartId ? From.Post : To.PartId ? To.Post : Tip+Pivot.Hit.Normal*2.;
    V.Reason=TEXT("Move closer or clear the path between the ends");
    if (!Target.Joint || !Other.Sight(Eye,World(Target.Hub)) ||
        (!From.PartId && R.SpliceCm(R.Selected,R.Number,Target.Hub)<=0.) ||
        (!To.PartId && Other.SpliceCm(Target.Side,Target.Core,Target.Hub)<=0.)) return V;
    Run::Allow(V,TEXT("Join"));
    V.Verb=FString::Printf(TEXT("%s %s%d to %s%d   Joint %u"),
        Branch ? TEXT("Branch") : TEXT("Join"),R.Selected ? TEXT("B") : TEXT("A"),R.Number,
        Target.Side ? TEXT("B") : TEXT("A"),Target.Core,Target.Joint-F::JointBase);
    return V;
}

Answer EditJoint(Run& R,const TSharedPtr<FGroundMachine>& Rig,bool Remove)
{
    using namespace FieldCableTool;
    if (Rig && Rig->Group.Editing(Rig->Group.Bench.View.Seen).Status!=S::Result::Available)
        return Denied(TEXT("Stop the rig before editing a joint"));
    FVector Eye,Dir;
    const auto& Source=*R.Terminals.Read(R.Selected,R.Number);
    if (!R.Ray(Eye,Dir) || !R.Sight(Eye,World(C::Art::Tip(R.Route(),R.Selected,R.Number))))
        return Denied(TEXT("Keep the selected tip in reach"));
    const uint32 Joint=Remove ? Source.PartId : Target.Joint;
    if (!F::IsJoint(Joint)) return Denied(TEXT("Aim at a cable end"));
    Run* Peer=nullptr;
    int Side=Target.Side,Number=Target.Core;
    if (Remove)
    {
        if (!R.Sight(Eye,World(Source.Post))) return Denied(TEXT("Keep the joint in reach"));
        int OtherEnds=0;
        for (const auto& Ptr:Runs) if (Ptr->Closed)
            for (int End=0;End<2;++End) for (int N=1;N<=Ptr->Count();++N)
            {
                if ((Ptr.Get()==&R && R.Selected==End && R.Number==N) ||
                    Ptr->Terminals.Read(End,N)->PartId!=Joint) continue;
                ++OtherEnds;
                Peer=Ptr.Get();Side=End;Number=N;
            }
        // Undo the last pair together. A larger junction keeps its other legs.
        if (OtherEnds!=1) Peer=nullptr;
    }
    else
    {
        for (const auto& Ptr:Runs) if (Ptr->Id==Target.Peer) Peer=Ptr.Get();
        if (!Peer || Peer==&R || Peer->Terminals.Seen().Revision!=Target.Revision)
            return Denied(TEXT("Cable changed. Aim again"));
    }
    if (Peer && (!Peer->Valid() || Peer->Driver!=R.Driver || !Peer->Anchored()))
        return Denied(TEXT("The other cable moved"));
    const F::Layout Empty{};
    const auto& L=Rig ? Rig->Group.Bench.C.Built : Empty;
    auto Edit=[&](Run& Wire,int End,int N)
    {
        auto& E=Wire.Terminals;
        if (Remove) return E.Set(E.Seen(),L,End,N,0,0,Wire);
        const auto* Old=E.Read(End,N);
        return Old && (Old->PartId ? Old->PartId==Joint && Old->Post==Target.Hub :
            E.Join(E.Seen(),End,N,Joint,Target.Hub,Wire));
    };
    const auto Before=R.Terminals;
    const auto OtherBefore=Peer ? Peer->Terminals : C::Ends{};
    if (Edit(R,R.Selected,R.Number) && (!Peer || Edit(*Peer,Side,Number)) &&
        R.Refit(R.Route()) && (!Peer || Peer->Refit(Peer->Route())) && (!Rig || Apply(*Rig)))
    {
        if (Peer) Peer->Last={};
        Target={};
        return {true,Remove ? TEXT("Disconnected") : TEXT("Joined. Aim at a third tip and press E to branch")};
    }
    R.Terminals=Before;
    R.Refit(R.Route());
    if (Peer) {Peer->Terminals=OtherBefore;Peer->Refit(Peer->Route());}
    return Denied(TEXT("Joint unchanged. Check the path and circuit capacity"));
}
