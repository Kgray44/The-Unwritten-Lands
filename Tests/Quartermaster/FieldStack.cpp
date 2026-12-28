#include "../../Source/UnwrittenLands/Integration/MaterialPractice.h"
#include "../../Source/UnwrittenLands/Quartermaster/FieldStack.h"
#include <cassert>
#include <cstdio>

using namespace Quartermaster;

static FieldCursor BrowseAndMove(FMaterialPracticeState* Kit)
{
    auto& S=Kit->Twigs;
    const auto History=std::span<const ItemHistory>(Kit->Archive.data(),Kit->Count);
    const auto Before=S;
    const auto Card=InspectFieldStack(S,History,true,[](ItemRef Ref)->std::optional<double> {
        if (Ref.Item==142) return 13.5; // fixture survey
        return {};
    });
    assert(Card.Summary.Valid && Card.Summary.Total==100 && Card.Summary.Available==98);
    assert(Card.Summary.Protected==1 && Card.Summary.Reserved==1);
    for (std::size_t I=0; I<100; ++I)
    {
        const auto& R=Card.Rows.at(I);
        assert(R.Member.Ref.Item==100+I && R.Tree==4000+I && R.Origin==3000+I);
        assert(R.Facts.ConditionPpm==990000-I*2000 && R.Eligible()==(I>=2));
    }
    assert(!Card.Rows.front().GrainDegrees && Card.Rows[42].GrainDegrees==13.5);
    assert(InspectFieldStack(S,History,false).Rows.empty());
    assert(InspectFieldStack(S,History.first(99),true).Rows.empty());
    assert(InspectFieldStack(S,History,true,[](ItemRef){return 91.;}).Rows.empty());

    const auto Quick=ChooseFieldMember(Card,S,true,FieldChoice::Quick);
    assert(Quick.Selection.Items[0].Item==102);
    assert(!ChooseFieldMember(Card,S,false,FieldChoice::Quick).Selection.Count);
    for (auto Ref : {ItemRef{100,1000},ItemRef{101,1001},ItemRef{142,1003}})
        assert(!ChooseFieldMember(Card,S,true,FieldChoice::Exact,Ref).Selection.Count);
    std::array<bool,100> Seen{};
    for (unsigned Seed=1; Seed<=1024; ++Seed)
    {
        const auto Pick=ChooseFieldMember(Card,S,true,FieldChoice::Random,{},Seed);
        assert(CheckFieldPick(S,Pick,true)==PackResult::Ready);
        Seen.at(Pick.Selection.Items[0].Item-100)=true;
    }
    assert(!Seen[0] && !Seen[1] && std::count(Seen.begin(),Seen.end(),true)==98);
    const auto Draw=ChooseFieldMember(Card,S,true,FieldChoice::Random,{},77);
    FieldPick Retry{{},Draw.SeenCount};
    assert(DecodeMemberSelection(EncodeMemberSelection(Draw.Selection),S.World,Retry.Selection));
    assert(Draw==Retry && S==Before);

    // A restricted row is not authority to alter the underlying specimen or
    // change a deterministic random draw into a different item.
    auto Restricted=Card;
    Restricted.Rows[2].Restriction=FieldRestriction::OtherOwner;
    assert(ChooseFieldMember(Restricted,S,true,FieldChoice::Quick).Selection.Items[0].Item==103);
    assert(!ChooseFieldMember(Restricted,S,true,FieldChoice::Exact,Restricted.Rows[2].Member.Ref).Selection.Count);
    auto RestrictedDraw=Card;
    RestrictedDraw.Rows[Draw.Selection.Items[0].Item-100].Restriction=FieldRestriction::Unsuitable;
    assert(!ChooseFieldMember(RestrictedDraw,S,true,FieldChoice::Random,{},77).Selection.Count);
    auto Malformed=Card; Malformed.Rows[2].Member.Ref=Malformed.Rows[3].Member.Ref;
    assert(!ChooseFieldMember(Malformed,S,true,FieldChoice::Quick).Selection.Count);
    auto ProtectedCopy=S;
    assert(SetFieldFavorite(ProtectedCopy,Restricted,Restricted.Rows[2].Member.Ref,true,true)==PackResult::Denied);
    assert(ProtectedCopy==S);
    const FieldIntent Ask{73,9,Card.Group,S.Revision,S.Count,FieldChoice::Random};
    ResolvedFieldPick Pending;
    assert(ResolveFieldPick(Ask,Card,S,9,true,77,Pending)==Result::Applied && Pending.Pick==Draw);
    assert(ResolveFieldPick(Ask,Card,S,9,true,999,Pending)==Result::Replay && Pending.Pick==Draw);
    assert(ResolveFieldPick(Ask,RestrictedDraw,S,9,true,999,Pending)==Result::Stale && Pending.Pick==Draw);
    auto Changed=Ask; Changed.Choice=FieldChoice::Quick;
    assert(ResolveFieldPick(Changed,Card,S,9,true,0,Pending)==Result::Conflict);
    assert(ResolveFieldPick(Ask,Card,S,8,true,77,Pending)==Result::Denied);
    auto Claimed=S; Claimed.Members[Draw.Selection.Items[0].Item-100].Reserved=true;
    assert(ResolveFieldPick(Ask,Card,Claimed,9,true,77,Pending)==Result::Stale && Pending.Pick==Draw);

    FieldCursor Cursor;
    Cursor.Refresh(Card,8);
    assert(!Cursor.Expanded && Cursor.Group==GroupOf(S));
    Cursor.Expanded=true;
    for (int I=0; I<100; ++I) Cursor.Step(Card,1,8);
    assert(Cursor.Focus.Item==199 && Cursor.First==92);
    Cursor.Refresh(Card,2); // only two rows fit after text enlargement
    assert(Cursor.Focus.Item==199 && Cursor.First==98);
    for (int I=0; I<57; ++I) Cursor.Step(Card,-1,2);
    const auto Exact=ChooseFieldMember(Card,S,true,FieldChoice::Exact,Cursor.Focus);
    Cursor.Selected=Exact.Selection.Items[0];
    assert(Cursor.Selected.Item==142);

    MemberStack Pouch{1,24,1,70};
    const std::array<std::uint64_t,3> Ids{103,111,141};
    const auto Portion=PickMembers(S,Ids,true);
    const auto Split=MoveMembers(S,Pouch,Portion,1,true,true,true);
    assert(Split.Status==PackResult::Ready && Split.Source.Count==97 && Split.Destination.Count==3);
    assert(S==Before && Pouch.Count==0); // drop staged plan before commit
    assert(CheckFieldPick(Split.Source,Retry,true)==PackResult::Stale);
    assert(!ChooseFieldMember(Card,Split.Source,true,FieldChoice::Quick).Selection.Count);
    auto Wrong=Card;
    --Wrong.Summary.Total;
    assert(!ChooseFieldMember(Wrong,S,true,FieldChoice::Quick).Selection.Count);
    Cursor.Refresh(InspectFieldStack(Split.Source,History,true),2);
    assert(Cursor.Selected.Item==142 && Cursor.Focus==Cursor.Selected && Cursor.Index==39);
    const auto Join=MoveMembers(Split.Destination,Split.Source,PickMembers(Split.Destination,Ids,true),
                                Split.Source.Revision,true,true,true);
    assert(Join.Status==PackResult::Ready && !Join.Source.Count && Join.Destination.Members==S.Members);
    Cursor.Refresh(InspectFieldStack(Join.Destination,History,true),1);
    assert(Cursor.Index==42 && Cursor.First==42 && Cursor.Focus.Item==142 && Cursor.Expanded);
    assert(CheckFieldPick(Join.Destination,Retry,true)==PackResult::Stale);

    MemberStack Full{1,24,1,70,MaxStackMembers};
    for (std::size_t I=0; I<Full.Count; ++I) Full.Members[I]={{300+I,3000+I}};
    const auto Fail=MoveMembers(S,Full,Retry.Selection,1,true,true,true);
    assert(Fail.Status!=PackResult::Ready && Fail.Source==Before && Fail.Destination==Full);
    auto Copy=S;
    assert(SetFieldFavorite(Copy,Card,Cursor.Focus,true,false)==PackResult::Denied && Copy==S);
    assert(SetFieldFavorite(Copy,Card,{101,1001},true,true)==PackResult::Denied && Copy==S);
    assert(SetFieldFavorite(Copy,Card,Cursor.Focus,true,true)==PackResult::Ready);
    assert(CheckFieldPick(Copy,Exact,true)==PackResult::Stale);
    MemberStack Reload;
    assert(DecodeMemberStack(EncodeMemberStack(Copy),1,Reload) && Reload==Copy);
    auto Marked=InspectFieldStack(Reload,History,true);
    assert(!ChooseFieldMember(Marked,Reload,true,FieldChoice::Exact,Cursor.Focus).Selection.Count);
    assert(SetFieldFavorite(Reload,Marked,Cursor.Focus,false,true)==PackResult::Ready);
    for (std::size_t I=0; I<Reload.Count; ++I) Reload.Members[I].Protected=true;
    auto None=InspectFieldStack(Reload,History,true);
    assert(!ChooseFieldMember(None,Reload,true,FieldChoice::Quick).Selection.Count);
    assert(!ChooseFieldMember(None,Reload,true,FieldChoice::Random,{},17).Selection.Count);

    return Cursor;
}

int main()
{
    auto Kit=std::make_unique<FMaterialPracticeState>();
    auto Cursor=BrowseAndMove(Kit.get());
    const auto Before=Kit->Twigs;
    assert(Kit->ChooseRecordedTwig(Cursor.Selected));
    assert(!Kit->CraftAtFieldBench(false,false,{203,209}) && Kit->Twigs==Before);
    assert(Kit->CraftAtFieldBench(true,false,{203,209}));
    assert(Kit->Latest.Item==800 && Kit->Latest.Parents[0]==Cursor.Selected &&
           Kit->Latest.Parents[1].Item==203 && Kit->Latest.Parents[2].Item==209);
    assert(!InspectFieldStack(Before,{Kit->Archive.data(),Kit->Count},true).Summary.Valid);
    auto Cold=std::make_unique<FMaterialPracticeState>();
    assert(FMaterialPracticeState::Decode(Kit->Encode(),*Cold));
    assert(Cold->Latest==Kit->Latest && Cold->Twigs.Count==99 && Cold->Fiber.Count==8);
    Cursor.Refresh(InspectFieldStack(Cold->Twigs,{Cold->Archive.data(),Cold->Count},true),2);
    assert(!ValidRef(Cursor.Selected) && Cursor.Focus.Item==143 && Cursor.Group==GroupOf(Before));
    std::puts("PASS field 100/98, 1024 draws, 97+3, focus 8/2/1 rows, stale/full, 142+203+209 -> 800, left 99/8");
}
