#include "Fellowship/Channel.h"
#include <cstdio>
#include <cstdlib>

#define EXPECT(X) do { if (!(X)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

int main()
{
    using namespace Fellowship;
    const Descriptor Live{{{42,42,42,42},1,300},91,1,700,4,3};
    Visit Principal(6,7);
    const Link Owner{6,42,7};
    Grant Rights{91,7,4,500,true,true,true,false,false};
    Inbox Port;
    Request R{Action::Fit,1,3,500,11,100,1003,780};
    auto Send=[&]{return Port.Route(Principal,Owner,AddressOf(Owner),Live,Rights,R);};
    EXPECT(Send()==Path::Refuse);
    EXPECT(Principal.Begin(Owner,Live,Rights,11,30)==Admission::Waiting);
    EXPECT(Principal.Finish(Owner,Live,Live,Rights,12,true)==Admission::Ready);
    EXPECT(Send()==Path::Refuse);
    Rights.Fit=true;
    EXPECT(Send()==Path::Refuse);
    R.Sequence=3;
    EXPECT(Send()==Path::Refresh);
    R.Sequence=2;
    EXPECT(Port.Route(Principal,Owner,{5,42},Live,Rights,R)==Path::Refuse);
    EXPECT(Port.Route(Principal,Owner,{6,41},Live,Rights,R)==Path::Refuse);
    EXPECT(Send()==Path::Execute && Send()==Path::Recover);
    ++R.Item;
    EXPECT(Send()==Path::Conflict);
    --R.Item;
    R.Sequence=3; R.Generation=2;
    EXPECT(Send()==Path::Recover);
    R.Sequence=4; R.Generation=4;
    EXPECT(Send()==Path::Refresh);
    R.Sequence=5; R.Generation=3; R.What=Action(255);
    EXPECT(Send()==Path::Refuse);
    R.Sequence=6; R.What=Action::Accept; R.Operation=779; R.History=1001;
    EXPECT(Send()==Path::Refuse);
    R.Sequence=7; R.What=Action::Offer;
    EXPECT(Send()==Path::Execute);
    R.Sequence=8; R.What=Action::Observe;
    EXPECT(Send()==Path::Conflict);
    R={Action::Observe,9,3,500,11};
    EXPECT(Send()==Path::Inspect && Send()==Path::Inspect);
    R={Action::Recover,10,3,500,11,100,1003,780};
    EXPECT(Send()==Path::Recover);
    const Observation Installed{3,500,11,12,779,780,100,95,1001,1003,1004,9,5,{43}};
    Answer Report{Outcome::Committed,Installed};
    Outbox Client;
    Request Out{Action::Fit,0,2,500,11,100,1003,780};
    EXPECT(Client.Prepare(Out) && Out.Sequence==1);
    Request Next{Action::Observe,0,3,500,11};
    EXPECT(!Client.Prepare(Next));
    EXPECT(!Client.Receive(2,Report) && Client.Latest().Status==Outcome::Pending);
    EXPECT(Client.Prepare(Out) && Out.Sequence==1);
    EXPECT(Client.Receive(1,Report) && !Client.Receive(1,{}));
    EXPECT(Client.Latest().View==Installed && Client.Prepare(Next) && Next.Sequence==2);
    EXPECT(!Client.Receive(1,Report));
    auto Old=Report; --Old.View.Generation;
    EXPECT(!Client.Receive(2,Old) && Client.Latest().View==Observation{});
    EXPECT(Client.Prepare(Next) && Next.Sequence==3);
    EXPECT(Client.Receive(3,Report) && Client.Latest().View==Installed);
    auto Reply=[&]{return ProjectAnswer(Principal,Owner,Live,Rights,R,Report);};
    EXPECT(Reply().View==Installed);
    Rights.Observe=false;
    EXPECT(Send()==Path::Refuse && Reply().View==Observation{});
    Rights.Observe=true;
    Report.Status=Outcome::Pending;
    EXPECT(Reply().View==Observation{});
    Report.Status=Outcome::Committed;
    Report.View.Generation=2;
    EXPECT(Reply().Status==Outcome::Conflict);
    Report.View=Installed;
    R.History=1001; R.Operation=779;
    EXPECT(Reply().View==Installed);
    R.What=Action::Fit;
    EXPECT(Reply().Status==Outcome::Conflict);
    R.What=Action::Recover;
    ++R.Slot;
    EXPECT(Reply().View==Observation{});
    --R.Slot;
    EXPECT(Principal.End(Owner,[](Link){}));
    EXPECT(Reply().Status==Outcome::Denied && Send()==Path::Refuse);
    std::puts("PASS controller sequence, retry, role changes, source binding and private readback");
}
