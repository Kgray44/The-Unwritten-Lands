#include "Outing.h"
#include "Keepsake/BookControls.h"
#include "Keepsake/JournalLink.h"

using namespace Outing;

static void AudienceChecks(const Host& H)
{
    const auto& M = H.Saved;
    const auto& G = H.Receipt;
    const Capture Photo{1,2,3,4};
    const JournalPage LeafPage{Book,630,1,G.Root,Photo,PrintKind::Photograph};
    const Bookmark Ribbon{Book,630};
    EXPECT(Reopen(Ribbon,Book,Leaves) == 630);
    EXPECT(!Reopen(Ribbon,{91,8,2601,600},Leaves));
    EXPECT(!Reopen(Ribbon,Book,std::array<Id,2>{620,640}));
    const Reading Owner{7,6,1,true};
    Reading Guest{8,9,2,true};
    const Edition Mine{LeafPage,{Book,7,6,630,1,M.Revision,1,G.Root}};
    const Edition Shared{LeafPage,{Book,8,9,630,1,M.Revision,2,G.Root}};
    const Permission Private{Mine.For,true,false,false,500,7,Photo};
    Permission Invite{Shared.For,true,true,true,500,7,Photo};
    const auto Loaded = RequestFrame(Shared,Guest,Invite,M,G,H.View());
    const auto See = [&](const Edition& E,const Reading& R,const Permission& P,const FrameTicket& Frame)
    {
        return Project(E,R,P,M,G,H.View(),500,Frame);
    };
    const auto Solo = See(Mine,Owner,Private,RequestFrame(Mine,Owner,Private,M,G,H.View()));
    EXPECT(Solo.Own && Solo.GathererCredited && Solo.Print == Picture::Photograph);
    // Same selected photo and reader, wrong edition. The pending 620
    // decode cannot supply a single pixel to the newly mounted 630.
    auto PriorPage = Shared;
    PriorPage.Entry.Page = PriorPage.For.Page = 620;
    auto PreviousRights = Invite;
    PreviousRights.Scope = PriorPage.For;
    const auto Delayed = RequestFrame(PriorPage,Guest,PreviousRights,M,G,H.View());
    EXPECT(Delayed.Selected == PriorPage && See(Shared,Guest,Invite,Delayed).Print == Picture::Unavailable);
    auto OtherSubject = Invite;
    OtherSubject.Scope.Subject = {2302,3302};
    EXPECT(See(Shared,Guest,OtherSubject,Loaded) == PageView{});
    const auto Together = See(Shared,Guest,Invite,Loaded);
    EXPECT(Together.Open && !Together.Own && Together.Specimen == Mount::Original);
    EXPECT(Together.Print == Picture::Photograph && Together.Year == 1 && Together.Day == 1);
    EXPECT(Together.KnownMill && Together.When == Season::Spring && Together.GathererCredited);
    const Desk Visitor{Together,Stage::Mounted,true,true,true,true,true};
    EXPECT(Focus(Visitor,Intent::Work,0) == Intent::Leave);
    for (int I = 0; I < int(Intent::Leave); ++I) EXPECT(Command(Visitor,Intent(I)) == Choice::None);
    Desk Own{Solo,Stage::Mounted,true,true,true,true,true};
    EXPECT(Focus(Own,Intent::Work,0) == Intent::Next);
    EXPECT(Command(Own,Intent::Work) == Choice::None && Command(Own,Intent::Share) == Choice::Offer);
    EXPECT(Focus(Own,Intent::Next,1) == Intent::Share && Focus(Own,Intent::Previous,-1) == Intent::Leave);
    Own.Page.Specimen = Mount::Empty;
    EXPECT(Command(Own,Intent::Work) == Choice::MoveHere);
    Own.State = Stage::Paused;
    EXPECT(Command(Own,Intent::Work) == Choice::Resume && Command(Own,Intent::Alternate) == Choice::Release);
    Own.State = Stage::Pressing;
    EXPECT(Command(Own,Intent::Work) == Choice::MountHere);
    Own.Busy = true;
    EXPECT(Focus(Own,Intent::Next,1) == Intent::Leave);
    EXPECT(See(Shared,Guest,Invite,{}).Print == Picture::Unavailable);
    EXPECT(See(Shared,Guest,Invite,{}).Specimen == Mount::Original);
    EXPECT(See(Shared,Guest,Invite,Loaded) == Together);

    for (Id Page : {610,620,640})
    {
        auto Neighbor = Shared;
        Neighbor.For.Page = Neighbor.Entry.Page = Page;
        EXPECT(See(Neighbor,Guest,Invite,Loaded) == PageView{});
        EXPECT(RequestFrame(Neighbor,Guest,Invite,M,G,H.View()) == FrameTicket{});
    }
    auto Reference = Mine;
    Reference.For.Page = Reference.Entry.Page = 620;
    Reference.Entry.Picture = {};
    auto RefAccess = Private;
    RefAccess.Scope = Reference.For;
    EXPECT(See(Reference,Owner,RefAccess,{}).Specimen == Mount::Reference);
    // Deliberately select a distinct verified capture of the page as a copy.
    auto Copy = Reference;
    Copy.For.Page = Copy.Entry.Page = 640;
    Copy.Entry.Reference = {};
    Copy.Entry.Picture = {4,3,2,1};
    Copy.Entry.Treatment = PrintKind::Reproduction;
    RefAccess.Scope = Copy.For;
    RefAccess.PermittedPrint = Copy.Entry.Picture;
    const auto Print = See(Copy,Owner,RefAccess,RequestFrame(Copy,Owner,RefAccess,M,G,H.View()));
    EXPECT(Print.Specimen == Mount::Empty && Print.Print == Picture::Reproduction && !Print.Day);
    EXPECT(See(Copy,Guest,Invite,Loaded) == PageView{});
    EXPECT(See(Shared,{9,9,2,true},Invite,Loaded) == PageView{});
    EXPECT(See(Shared,{8,10,2,true},Invite,Loaded) == PageView{});
    auto Changed = Shared;
    ++Changed.Entry.Revision;
    EXPECT(See(Changed,Guest,Invite,Loaded) == PageView{});
    Changed = Shared;
    Changed.Entry.Picture = Copy.Entry.Picture;
    EXPECT(See(Changed,Guest,Invite,Loaded).Print == Picture::Unavailable);
    auto Restricted = Invite;
    Restricted.KnownPlace = 499;
    Restricted.CreditedActor = 0;
    Restricted.PermittedPrint = {};
    const auto Redacted = See(Shared,Guest,Restricted,Loaded);
    EXPECT(Redacted.Open && !Redacted.KnownMill && !Redacted.GathererCredited &&
           Redacted.Day == 1 && Redacted.Print == Picture::Unavailable);
    EXPECT(RequestFrame(Shared,Guest,Restricted,M,G,H.View()) == FrameTicket{});
    for (auto Field : {&Permission::Read,&Permission::Accepted,&Permission::SeatedTogether})
    {
        auto Denied = Invite;
        Denied.*Field = false;
        EXPECT(See(Shared,Guest,Denied,Loaded) == PageView{});
    }
    ++Invite.Scope.Epoch;
    EXPECT(See(Shared,Guest,Invite,Loaded) == PageView{});
    --Invite.Scope.Epoch;
    Guest.Leave();
    EXPECT(See(Shared,Guest,Invite,Loaded) == PageView{});
    EXPECT(See(Mine,Owner,Private,RequestFrame(Mine,Owner,Private,M,G,H.View())) == Solo);
    EXPECT(Reopen(Ribbon,Book,Leaves) == 630);
    std::puts("620 reference owner | 630 original + photo owner and seated guest | 640 reproduction owner");
    std::puts("guest left: no page | expired, declined, standing, stale, wrong profile: closed | owner still 630");
}

int main()
{
    Turn Motion;
    Motion.Begin(1,false);
    Motion.Advance(.10f);
    const float At = Motion.Edge();
    EXPECT(At > 0 && At < 1);
    Motion.Begin(-1,false);
    EXPECT(Motion.Edge() == At);
    Motion.Advance(.11f);
    EXPECT(!Motion.Moving() && Motion.Edge() == 1.f);
    Motion.Begin(1,true);
    EXPECT(!Motion.Moving());
    EXPECT(!PhotoId("gallery/path") && !PhotoId("00000000000000000000000000000000"));
    EXPECT(PhotoId("00000001000000020000000300000004") == Capture{1,2,3,4});
    Host H;
    H.Gather();
    const auto BeforePress = H.Stock;
    auto Cancel = H;
    Cancel.Step(1,Action::Start,600);
    Cancel.Step(2,Action::Cancel,610);
    EXPECT(Cancel.Stock.Count == 2 && !Cancel.Album.Count && Cancel.Find().Event->Item == 2301);
    Cancel.Step(3,Action::Start,630);
    EXPECT(Cancel.Stock.Count == 1 && Cancel.Find().Slot == 600);
    auto Bad = H.Ask(1,Action::Start);
    auto Denied = H.Admit(Bad,600);
    Denied.Work.Admitted = false;
    EXPECT(H.Apply(Bad,Denied) == Result::Denied);
    Bad.Actor = 8;
    EXPECT(H.Apply(Bad,H.Admit(Bad,600)) == Result::Denied);
    H.Step(1,Action::Start,600);
    EXPECT(H.Find().Slot == 600 && H.Stock.Count == 1 && H.Stock.Members[0].Ref.Item == 2302);
    H.Step(2,Action::Interrupt,610);
    const auto Repressed = Cancel.Image();
    auto Mixed = Repressed;
    const auto Old = Encode(H.Saved);
    std::copy(Old.begin(),Old.end(),Mixed.begin());
    EXPECT(!Cancel.Load(Mixed));
    EXPECT(Cancel.Image() == Repressed);
    auto Paused = H.Image();
    Host Restored;
    Restored.Receipt = H.Receipt;
    EXPECT(Restored.Load(Paused));
    EXPECT(Restored.Saved.State == Stage::Paused && Restored.Saved.Job == 801);
    Paused.pop_back();
    EXPECT(!Restored.Load(Paused) && Restored.Image() == H.Image());
    Restored.Step(3,Action::Resume,700);
    auto MountRequest = Restored.Ask(4,Action::Mount,620);
    EXPECT(Restored.Apply(MountRequest,Restored.Admit(MountRequest,719)) == Result::NotReady);
    Restored.Step(4,Action::Mount,720,620);
    // The private print selection belongs to the leaf, not to the moving
    // specimen. A link on 620 survives without making a second original.
    const Capture Selected{11,22,33,44};
    const JournalPage Pocket{Book,620,1,Restored.Receipt.Root,Selected};
    const auto AtPocket = [&]
    {
        const Edition E{Pocket,{Book,7,5,620,1,Restored.Saved.Revision,1,Restored.Receipt.Root}};
        const Reading Owner{7,5,1,true};
        const Permission Grant{E.For,true,false,false,500,7,Selected};
        const auto Frame = RequestFrame(E,Owner,Grant,Restored.Saved,Restored.Receipt,Restored.View());
        return Project(E,Owner,Grant,Restored.Saved,Restored.Receipt,Restored.View(),500,Frame);
    };
    EXPECT(AtPocket().Print == Picture::Photograph && AtPocket().Specimen == Mount::Original);
    auto First = Restored.Ask(5,Action::Move,630);
    auto Rival = Restored.Ask(6,Action::Move,640);
    auto A = Restored.Admit(First,730);
    Request ViaButton;
    EXPECT(WorkRequest(Choice::MoveHere,Restored.Saved,630,5,ViaButton) && ViaButton == First);
    EXPECT(!WorkRequest(Choice::Offer,Restored.Saved,630,5,ViaButton));
    auto Full = Restored;
    for (Id I=1; I<QM::MaxStackMembers; ++I) Full.Stock.Members[I] = {{9000+I,10000+I}};
    Full.Stock.Count = QM::MaxStackMembers;
    const auto FullImage = Full.Image();
    EXPECT(Full.Apply(First,A) == Result::NoSpace && Full.Image() == FullImage && Full.Find().Slot == 620);
    const auto Snapshot = Restored.Image();
    EXPECT(Restored.Apply(First,A,true) == Result::Interrupted);
    EXPECT(Snapshot == Restored.Image() && Restored.Find().Slot == 620);
    auto Broken = Restored.Ask(7,Action::Move,650);
    EXPECT(Restored.Apply(Broken,Restored.Admit(Broken,730)) == Result::Invalid);
    EXPECT(Restored.Apply(First,A) == Result::Ready);
    EXPECT(AtPocket().Print == Picture::Photograph && AtPocket().Specimen == Mount::Reference);
    EXPECT(Restored.Apply(Rival,Restored.Admit(Rival,730)) == Result::Conflict);
    Rival.Operation = 5;
    EXPECT(Restored.Apply(Rival,Restored.Admit(Rival,730)) == Result::Conflict);
    EXPECT(Restored.Apply(First,A) == Result::Replay);
    Host Winter;
    Winter.Receipt = H.Receipt;
    EXPECT(Winter.Load(Restored.Image()) && Winter.Apply(First,A) == Result::Replay);
    EXPECT(Winter.Stock.Count == 1 && Winter.Stock.Members[0].Ref.Item == 2302 &&
           Winter.Album.Count == 1 && Winter.Find().Slot == 630);
    auto Corrupt = Winter;
    Corrupt.Stock = BeforePress;
    EXPECT(!Winter.Load(Corrupt.Image()));
    Corrupt = Winter;
    Corrupt.Saved.Origin.First.Day = 2;
    EXPECT(!Winter.Load(Corrupt.Image()));
    Corrupt = Winter;
    Corrupt.Log.back().Parents[0].History = 3302;
    EXPECT(!Winter.Load(Corrupt.Image()));
    Corrupt = Winter;
    Corrupt.Log.pop_back();
    EXPECT(!Winter.Load(Corrupt.Image()));
    EXPECT(Winter.Image() == Restored.Image());
    const auto Trace = QM::TraceHistory(*Winter.Find().Event,Winter.Log,true);
    EXPECT(Trace.Events.size() == 6);
    std::printf("KP02 item 2301 variant %llu, histories",static_cast<unsigned long long>(H.Receipt.Variation));
    for (auto& E : Trace.Events) std::printf(" %llu",static_cast<unsigned long long>(E.History));
    std::printf(" | one original, loose twin 2302 | reference %zu bytes\n",PageRecord{}.size());
    AudienceChecks(Winter);
}
