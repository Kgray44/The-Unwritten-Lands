// C++20 /I Source/UnwrittenLands. Supply Live133B/Offers.csv.
// Uses actual host mouth rows and simulated body metadata. Real mesh,
// collision, command input, travel and camera require ShelterWalk.py in UE.
#include "Wildlife/WildShelter.h"
#include "Wildlife/WildAwareness.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace Wilds;
namespace W=Wilds::Warren;

static void Check(bool value,const char* reason)
{
    if (!value) throw std::runtime_error(reason);
}

struct Body
{
    std::uint64_t Event,Tree,Token,Receipt,SourceToken;
    std::uint32_t Key;
    double WidthM=.42,HeightM=.44,DepthM=.82,TurnRadiusM=.23;
};
struct Batch
{
    unsigned Version,Seed,Digest,Groups,Parts;
    std::uint64_t Snapshot,Expected;
};

static void Visit(const W::Mouth& m)
{
    using W::Step;
    const W::XY axis{m.OutX,m.OutY};
    const auto p=axis.Scale(W::Reach),door=axis.Scale(W::Threshold),home=axis.Scale(-W::Pocket);
    const std::array<W::XY,0> clear{};
    const std::array<W::XY,1> foot{axis.Scale(4.)};
    const std::array<W::XY,1> rear{axis.Scale(-2.)};
    const std::array<W::XY,2> both{foot[0],rear[0]};
    Check(W::ClearInstallation(p,p,axis) && W::ClearInstallation(p,axis.Scale(3.),axis),"free feed");
    Check(!W::ClearInstallation(p,home,axis) && !W::ClearInstallation(home,home,axis) &&
          !W::ClearInstallation(axis.Scale(-1.3),p,axis),"occupied approach");
    const W::XY side{-axis.Y,axis.X};
    Check(!W::ClearInstallation(side,side.Scale(-1.),axis) && W::ClearInstallation(side,side,axis),
          "lateral crossing");
    const auto sensor=Notice(Rabbit,{16.,-.17,1.4,0.},false);
    Check(sensor==Cue::Sight && !Perceived(sensor,true),"static sight");
    Check(W::Route(Step::Free,p,axis,Perceived(sensor,true),foot,0.,0.).Action==Step::Free,"through wall");
    auto toDoor=W::Route(Step::Free,p,axis,Perceived(sensor,false),foot,0.,0.);
    Check(toDoor.Action==Step::Approach && std::abs(toDoor.Delta.Dot(axis)+1.05)<1.e-8,"to lip");
    const auto enter=W::Route(Step::Approach,door,axis,true,foot,.3,0.);
    Check(enter.Action==Step::Enter && std::abs(enter.Delta.Dot(axis)+1.07)<1.e-8,"to chamber");
    Check(W::Route(Step::Enter,home,axis,false,both,10.,2.).Action==Step::Wait,"guarded");
    const auto exit=W::Route(Step::Wait,home,axis,false,clear,10.,9.);
    Check(exit.Action==Step::Leave && std::abs(exit.Delta.Dot(axis)-1.07)<1.e-8,"clear");
    const auto forward=axis.Scale(8.97);
    const std::array<W::XY,2> late{forward,axis.Scale(-9.)};
    const std::array<W::XY,2> safe{axis.Scale(9.37),axis.Scale(-9.)};
    const W::XY tangent{.535*axis.X+7.995*side.X,.535*axis.Y+7.995*side.Y};
    const std::array<W::XY,1> rearFar{axis.Scale(-9.)};
    Check(!W::ExitSafe(-.52,forward,exit.Delta) &&
          !W::ExitSafe(-.52,tangent,exit.Delta) &&
          !W::ExitSafe(-.52,rear[0],exit.Delta) &&
          W::ExitSafe(.01,rear[0],axis.Scale(.54)) &&
          W::ExitSafe(-.52,safe[0],exit.Delta),"projected departure");
    Check(W::Route(Step::Wait,home,axis,false,late,10.,2.).Action==Step::Wait &&
          W::Route(Step::Wait,home,axis,false,safe,10.,2.).Action==Step::Leave,
          "static witness inside final clearance");
    // A rear visitor denies an inward hop even from beyond the guard.
    // Stay low until quiet, then permit only a fresh, checked outward leg.
    Check(W::Route(Step::Retry,{},axis,false,rearFar,10.,11.).Action==Step::Retry &&
          W::Route(Step::Retry,{},axis,true,rearFar,12.,11.).Action==Step::Retry &&
          W::Route(Step::Retry,{},axis,false,rear,12.,11.).Action==Step::Retry &&
          W::Route(Step::Retry,side.Scale(.002),axis,false,rearFar,12.,11.).Action==Step::Retry &&
          W::Route(Step::Retry,{},axis,false,rearFar,12.,11.).Action==Step::Leave,
          "enclosed by distant observer");
    for (int hz:{20,24,29,30,37,45,50,59,60,72,90,120,144})
        for (double pace:{.86,1.37,2.73,4.51})
            for (int leadMs:{1,4,9,13,17,25,34,41,62,87,116})
            {
                const auto crossing=.69-.001*leadMs;
                bool stopped=false;
                for (int tick=1;tick<=std::ceil(.69*hz);++tick)
                {
                    const double now=double(tick)/hz,previous=double(tick-1)/hz;
                    const auto along=-.52+1.07*Hare::Bound(previous-.26,.43,0.).Travel;
                    const auto visitor=axis.Scale(8.55+pace*(crossing-now)-along);
                    if (W::ExitSafe(along,visitor,axis.Scale(.55-along))) continue;
                    Check(previous<=crossing+1.e-8 && now>=crossing-1.e-8 && along<.55,
                          "late emergence or premature hold");
                    stopped=true;
                    break;
                }
                Check(stopped,"last step crossed");
            }
    Check(!W::MayAdvance(Step::Leave,-W::Pocket,false,true,rear,exit.Delta),"rear approach");
    Check(W::Route(Step::Retry,home,axis,true,rear,11.,12.).Action==Step::Wait,"turn stopped");
    Check(W::Route(Step::Leave,{},axis,true,both,11.,12.).Action==Step::Retry,"flanked");
    Check(W::Route(Step::Retry,{},axis,true,foot,12.,14.).Action==Step::Enter,"return");
    Check(W::Route(Step::Enter,home,axis,false,clear,13.,14.).Action==Step::Wait,"new quiet time");
    // Two visitors are not interchangeable with two cameras on one
    // pawn. The order of the host's player list must never grant passage.
    const std::array<W::XY,2> swapped{rear[0],foot[0]};
    const std::array<W::XY,2> guarded{axis.Scale(11.),side.Scale(4.)};
    const std::array<W::XY,2> gone{axis.Scale(11.),side.Scale(8.01)};
    const double lead=W::ListenBeforeFlight(m.Key,true,false,guarded);
    Check(lead>.09 && lead<=.24 && !W::ListenBeforeFlight(m.Key,true,false,swapped) &&
          !W::ListenBeforeFlight(m.Key,true,true,guarded) &&
          !W::ListenBeforeFlight(m.Key,false,false,guarded),"startle");
    for (const auto& flanked:{both,swapped})
    {
        Check(W::Route(Step::Free,p,axis,true,flanked,1.,0.).Action==Step::Free,"second at lip");
        Check(W::Route(Step::Leave,{},axis,true,flanked,1.,0.).Action==Step::Retry,"blocked both ways");
        Check(!W::MayAdvance(Step::Enter,.1,true,true,flanked,enter.Delta),"unsafe continuation");
    }
    for (int visit=0;visit<6;++visit)
    {
        const double t=visit*30.,quiet=t+W::Rest(m.Key,visit);
        Check(W::Route(Step::Wait,home,axis,false,guarded,t+9.,quiet).Action==Step::Wait,"bystander");
        Check(W::Route(Step::Wait,home,axis,false,gone,quiet-.001,quiet).Action==Step::Wait,"early");
        Check(W::Route(Step::Wait,home,axis,false,gone,quiet+.01,quiet).Action==Step::Leave,"withdrawn pair");
        Check(W::Route(Step::Wait,home,axis,false,clear,quiet+.01,quiet).Action==Step::Leave,"no observers");
    }
    using W::Obstruction;
    Check(W::Blocked(Step::Free,Step::Approach,true)==Obstruction::Escape &&
          W::Blocked(Step::Approach,Step::Enter,false)==Obstruction::Escape,"blocked outward approach");
    Check(W::Blocked(Step::Wait,Step::Leave,false)==Obstruction::Wait &&
          W::Blocked(Step::Retry,Step::Enter,false)==Obstruction::Wait &&
          W::Blocked(Step::Leave,Step::Enter,true)==Obstruction::Stop,"blocked refuge");
    for (int tick=1;tick<=10;++tick)
    {
        const auto inFlight=Hare::Bound(tick/24.,.46,0.);
        const auto resume=Hare::Bound(0.,.26,inFlight.Lift);
        Check(!resume.Travel && resume.Lift==inFlight.Lift,"interrupt grazing in place");
    }
    const auto leadIn=W::FoldLead(true,false,true,0.);
    Check(leadIn==.12 && W::Duck(leadIn,.43,0.,true,false)==1. &&
        W::Duck(0.,.43,0.,true,false)==0.,"fold at threshold before moving");
    Check(W::FoldLead(false,false,true,0.)==0. && W::FoldLead(true,true,true,0.)==0. &&
        W::FoldLead(true,false,true,1.)==0. && W::FoldLead(true,false,false,.5)==0.,"no repeated delay");
    Check(W::Pivot(true,false,true,180.)==.26 && W::Pivot(true,true,true,0.)==.26 &&
        W::Pivot(false,false,true,90.)==0. && W::Pivot(true,false,false,120.)==0. &&
        W::Pivot(true,false,true,0.)==0.,"grounded shelter turns only");
    for (int a=-180;a<=180;++a)
    {
        const double window=W::Pivot(true,false,true,double(a));
        for (int i=0;i<=48;++i)
        {
            const double age=window*(i/48.-1.);
            Check(Hare::Bound(age,.43,0.).Travel==0. && W::LowLift(age,.43,0.)==0.,
                "pivot drift");
            Check(W::Duck(.12+window+age,.43,0.,true,false)>.999999,"unfolded turn");
            Check(!a || std::abs(W::Facing(age,window)-W::Facing(.15*i/48.,0.))<1.e-7,
                "yaw timing");
        }
        Check(!a || W::Facing(0.,window)==1.,"facing at departure");
    }
    const auto nearLip=axis.Scale(.251);
    Check(W::Route(Step::Free,nearLip,axis,true,foot,.3,0.).Action==Step::Enter,"short direct entry");
    const auto sum=[](W::XY a,W::XY b){return W::XY{a.X+b.X,a.Y+b.Y};};
    for (double sign:{-1.,1.})
    {
        const auto offset=side.Scale(sign*.07);
        for (double distance:{.251,.4,.55})
        {
            const auto at=sum(axis.Scale(distance),offset);
            Check(W::Route(Step::Free,at,axis,true,foot,.3,0.).Action==Step::Free,"off-axis lip");
        }
        const auto tiny=side.Scale(sign*.0009);
        Check(W::Route(Step::Free,sum(nearLip,tiny),axis,true,foot,.3,0.).Action==Step::Enter,"survey tolerance");
        const auto outside=side.Scale(sign*.0011);
        Check(W::Route(Step::Free,sum(nearLip,outside),axis,true,foot,.3,0.).Action==Step::Free,"outside tolerance");
        const auto far=sum(axis.Scale(.62),offset);
        const auto approach=W::Route(Step::Free,far,axis,true,foot,.3,0.);
        Check(approach.Action==Step::Approach && sum(sum(far,approach.Delta),door.Scale(-1.)).Size2()<1.e-9,"centre first");
        Check(W::Route(Step::Approach,sum(far,approach.Delta),axis,true,foot,.6,0.).Action==Step::Enter,
              "realigned entry");
    }
    for (int i=0;i<=96;++i)
    {
        const double height=W::LowLift(.43*i/96.,.43,0.);
        Check(W::LowLift(-leadIn,.43,height)==height && W::LowLift(.43,.43,height)==0.,
              "preserve cut height and land");
        for (int j=0;j<=96;++j)
        {
            const double h=W::LowLift(.43*j/96.,.43,height);
            Check(h>=0. && h<=W::LowCeilingCm+1.e-8,"low interruption does not stack");
        }
    }
    int probes=0;
    const auto blocked=[&](){++probes;return false;};
    for (const auto phase:{Step::Leave,Step::Enter,Step::Approach})
    {
        Check(!W::Recheck(phase,exit.Delta,blocked),"fresh obstruction");
        Check(W::Recheck(phase,exit.Delta,[](){return true;}),"clear passage");
        Check(W::Recheck(phase,{},blocked),"settle");
    }
    for (const auto phase:{Step::Wait,Step::Retry,Step::Free})
        Check(W::Recheck(phase,exit.Delta,blocked),"no motion");
    Check(probes==3,"unexpected repeat probe");
    W::Resident member{m,Step::Enter,14.,12.};
    W::Revoke(member);
    Check(member.Phase==Step::Free && member.Home.Id==m.Id &&
        member.RetryAt==0. && member.QuietUntil==0.,"withdrawal");
}

int main(int argc,char** argv)
{
    try
    {
        Check(argc==2,"expected Offers.csv");
        std::ifstream file(argv[1]);
        std::string line;
        std::getline(file,line);
        unsigned mask[2]{},n=0;
        while (std::getline(file,line))
        {
            std::replace(line.begin(),line.end(),',',' ');
            std::istringstream row(line);
            std::string name;
            W::Mouth m{};
            Check(bool(row>>name>>m.Id>>m.TreeId>>m.Key>>m.X>>m.Y>>m.Z>>m.OutX>>m.OutY),"bad row");
            const auto digest=name=="Wildwood"?0x845b1ddbu:name=="Ridge"?0xcdc194a5u:name=="Corrie"?0x996ef6ceu:0u;
            Check(m.Id && W::Offer(2,digest,m.TreeId,m.Key,m.X,m.Y,m.Z,m.OutX,m.OutY).Id==m.Id,"receipt");
            ++n;
            const unsigned i=name=="Ridge"?1u:0u;
            const auto& f=W::Forests[i];
            Body den{m.Id,m.TreeId,42,f.Receipt,41,m.Key};
            const bool accept=W::FitsBody(f,m,den,41,42,mask[i]);
            const bool wanted=name=="Wildwood" ?
                (m.Key==2712963596u || m.Key==1941026589u || m.Key==1394687182u) :
                name=="Ridge" && m.Key==2388174875u;
            Check(accept==wanted,"wrong site");
            if (!wanted) continue;
            Check(!W::FitsBody(f,m,den,41,42,mask[i]),"duplicate instance");
            const auto reject=[&](Body b){
                unsigned bits=0;
                Check(!W::FitsBody(f,m,b,41,42,bits) && !bits,"invalid proof");
            };
            auto bad=den; ++bad.Tree; reject(bad);
            bad=den; ++bad.Event; reject(bad);
            bad=den; ++bad.Token; reject(bad);
            bad=den; ++bad.SourceToken; reject(bad);
            bad=den; ++bad.Receipt; reject(bad);
            bad=den; bad.WidthM=.39; reject(bad);
            bad=den; bad.TurnRadiusM=.21; reject(bad);
            bad=den; bad.DepthM=.6; reject(bad);
            bad=den; bad.HeightM=NAN; reject(bad);
            Visit(m);
        }
        Check(n==53 && mask[0]==7 && mask[1]==1,"incomplete current survey");
        W::Lease lease;
        for (const auto& f:W::Forests)
        {
            Batch batch{3,204,f.Digest,f.Groups,f.Parts,f.Snapshot,f.Receipt};
            Check(W::Eligible(batch,f.Digest,f.Snapshot)==&f,"missing edition");
            Check(!W::Eligible(batch,f.Digest^1,f.Snapshot),"travel");
            Check(!W::Eligible(batch,f.Digest,f.Snapshot+1),"stand replaced");
            batch.Version=2;
            Check(!W::Eligible(batch,f.Digest,f.Snapshot),"ordinary v2");
            batch.Version=3; ++batch.Expected;
            Check(!W::Eligible(batch,f.Digest,f.Snapshot),"changed geometry");
        }
        Check(!lease.Begin(0,1) && !lease.Begin(7,7) && lease.Begin(7,8),"early order");
        Check(!lease.End(6) && !lease.Begin(9,10) && lease.Active==8,"late teardown");
        Check(lease.End(8) && !lease.End(8) && !lease.Begin(7,8) && !lease.Begin(7,10),"stale re-entry");
        Check(lease.Begin(10,11) && !lease.End(8) && lease.End(11),"re-admission");
        std::cout<<"53 host offers, four eligible residents, approach, blocked paths, observer pairs, no observers, interruptions and stale generation controls PASS\n";
    }
    catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
