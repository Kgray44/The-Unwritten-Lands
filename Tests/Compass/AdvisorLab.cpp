#include "../../Source/UnwrittenLands/Compass/Advisor.h"
#include "../../Source/UnwrittenLands/Compass/Laboratory.h"
#include "../../Source/UnwrittenLands/Compass/DiagnosticReport.h"
#include <cassert>
#include <cmath>
#include <limits>
namespace A=Compass::Advisor;
namespace L=Compass::Laboratory;
namespace O=Unwritten::Observatory;
static O::FSummary Frame(double ms,double game,double render,double gpu,O::EClock clock=O::EClock::EngineEndFrame){
    O::FFrameWindow w;assert(w.Start(clock,1000./60.));
    for(int i=0;i<60;++i){O::FInterval f;f.Milliseconds=ms;f.GameMs=game;f.RenderMs=render;f.GpuMs=gpu;assert(w.Push(f));}
    assert(w.Observe(O::ECounter::LocalGpuUsedBytes,950));assert(w.Observe(O::ECounter::LocalGpuBudgetBytes,1000));
    return w.Snapshot();
}
static A::Snapshot Snap(double ms,double game,double render,double gpu){auto f=Frame(ms,game,render,gpu);return A::From(f,f.CapturedMs);}
struct SyntheticOwner final:L::Owner{
    L::Checkpoint Source{1,2,3,4,5,6};std::uint64_t Experiment=0,Tick=0,Revision=5;bool FailStep=false,InvalidSample=false,AfterCloseMismatch=false;unsigned CloseCalls=0;
    bool Prepare(const L::Admission& r)override{if(Experiment)return false;Experiment=r.Id.Experiment;return true;}
    bool SourceMatches(const L::Checkpoint& c)override{return Source==c;}
    bool Advance(std::uint64_t e,std::uint64_t tick,double dt,std::uint64_t revision,std::vector<L::Observation>& readings)override{
        if(FailStep||e!=Experiment||tick!=Tick+1||revision!=Revision||dt<=0.)return false;
        Tick=tick;readings.push_back({L::Channel::Airspeed,InvalidSample?L::Unit::Watts:L::Unit::MetresPerSecond,2.,L::Validity::Measured});return true;
    }
    bool ApplyRules(std::uint64_t e,std::uint64_t old,std::uint64_t next)override{if(e!=Experiment||old!=Revision)return false;Revision=next;return true;}
    bool RestoreFixture(std::uint64_t e,std::uint64_t old,std::uint64_t next)override{return ApplyRules(e,old,next);}
    bool Close(std::uint64_t e,bool)override{if(e!=Experiment)return false;Experiment=0;++CloseCalls;if(AfterCloseMismatch)++Source.Chronicle;return true;}
};
static L::Admission Admission(){L::Admission a;a.Id={99,7,8,10,11,12,13,L::Fixture::KestrelRidge};a.Parent={1,2,3,4,5,6};a.ParentStorage=9;a.AvailableBytes=1000;a.RequiredBytes=800;a.IndependentOwner=a.ParentReadOnly=a.SeparateWritableStorage=a.NoInheritedCredentials=a.NoSharedRewards=true;return a;}
int main(){
    // Actual owner frame-window math on synthetic inputs, not device results.
    const auto gpu=Snap(22.,8.,9.,20.);assert(gpu.EngineHz.Value&&!gpu.RenderedHz.Value&&!gpu.PresentedHz.Value);assert(gpu.P95Ms.Value==22.);
    const auto a=A::Evaluate(gpu,{60.,A::Rate::Engine,.95},{});assert(a.Bottleneck==A::Limit::Gpu&&a.VramFraction&&*a.VramFraction>.9);
    assert(A::Evaluate(Snap(22.,20.,9.,12.),{60.,A::Rate::Engine,.95},{}).Bottleneck==A::Limit::GameThread);
    assert(A::Evaluate(Snap(22.,8.,20.,12.),{60.,A::Rate::Engine,.95},{}).Bottleneck==A::Limit::RenderThread);
    assert(A::Evaluate(Snap(11.,8.,9.,10.),{60.,A::Rate::Engine,.95},{}).Bottleneck==A::Limit::WithinBudget);
    A::Context cap;cap.OutputMaxHz=60.;assert(A::Evaluate(gpu,{120.,A::Rate::Presented,.95},cap).Bottleneck==A::Limit::OutputLimit);
    assert(A::Evaluate(gpu,{60.,A::Rate::Presented,.95},{}).Bottleneck==A::Limit::Unknown);
    auto incomplete=gpu;incomplete.GpuMs={};assert(A::Evaluate(incomplete,{60.,A::Rate::Engine,.95},{}).Bottleneck==A::Limit::Unknown);
    auto st=Frame(22.,8.,9.,20.);auto stale=A::From(st,st.CapturedMs+5000.);assert(!stale.P95Ms.Value&&stale.P95Ms.Status==A::Quality::Stale&&!stale.LocalVramUsed.Value);
    assert(!A::Budget({std::numeric_limits<double>::infinity(),A::Rate::Engine,.95}));
    auto option=[](const char* id,A::Resource resource){return A::Candidate{id,"high","medium","bounded owner-provided option","less detail",resource,true,true,true,false};};
    const auto choices=A::Candidates(a,{option("gi",A::Resource::Gpu),option("shadow",A::Resource::Gpu),option("simulation",A::Resource::Game)}, {"gi"});assert(choices.size()==1&&choices[0].Id=="shadow");
    A::Route route{A::Segment::HighwoodEdge,1,1600,900,2,3,4,5,6,false};
    std::vector<A::Pass> passes{{route,Snap(22.,8.,9.,20.),false,true,1},{route,Snap(17.,8.,9.,15.),true,true,2},{route,Snap(18.,8.,9.,15.),true,true,3},{route,Snap(23.,8.,9.,20.),false,true,4}};
    assert(A::Compare(passes,{60.,A::Rate::Engine,.95}).Result==A::Comparison::Improved);
    auto mismatch=passes;mismatch[1].Where.Camera++;assert(A::Compare(mismatch,{60.,A::Rate::Engine,.95}).Result==A::Comparison::Invalid);
    mismatch=passes;mismatch[0].Warm=false;assert(A::Compare(mismatch,{60.,A::Rate::Engine,.95}).Result==A::Comparison::Invalid);
    passes[1].Readings=Snap(22.,8.,9.,20.);passes[2].Readings=Snap(23.,8.,9.,20.);assert(A::Compare(passes,{60.,A::Rate::Engine,.95}).Result==A::Comparison::Inconclusive);
    A::BoundedTuning tune;assert(!tune.Enable(false,3));assert(tune.Enable(true,3));assert(tune.Begin(5.,20.));assert(tune.Observe(6.,18.,false,16.)==A::Next::Wait);assert(tune.Observe(11.,24.,false,16.)==A::Next::Rollback);assert(tune.Observe(12.,16.,false,16.)==A::Next::Stop);
    Compass::Registry registry;
    auto descriptor=[](std::string id){Compass::Definition d;d.Id=std::move(id);d.Owner="Video";d.Category="Graphics";d.Label="Option";d.Description="Actual registered option";d.Increase="On";d.Decrease="Off";d.Recommendation="Original";d.Cost="Unknown";return d;};
    auto rays=descriptor("Graphics.Hardware.RayTracing");assert(registry.Add(rays));
    auto secret=descriptor("Graphics.Hardware.Mist");secret.Classification=Compass::Privacy::Consent;secret.Portable=false;secret.PresetEligible=false;secret.LockEligible=false;assert(registry.Add(secret));
    auto arbitrary=descriptor("Profile.SecretName");assert(registry.Add(arbitrary));assert(registry.Seal());
    A::DiagnosticInput info;info.BuildRevision=std::string(40,'a');info.Measurements=gpu;
    info.Settings={{rays.Id,Compass::Value(true),Compass::Value(false),A::SettingSource::Saved,true,true},{secret.Id,Compass::Value(true),{},A::SettingSource::Saved,true,false},{arbitrary.Id,Compass::Value(true),{},A::SettingSource::Saved,true,false}};
    assert(!A::RedactedReport(registry,info,false));auto report=A::RedactedReport(registry,info,true);
    assert(report&&report->find(rays.Id)!=std::string::npos&&report->find("\"requested\":true,\"effective\":false")!=std::string::npos&&report->find(secret.Id)==std::string::npos&&report->find(arbitrary.Id)==std::string::npos&&report->find("\"display\":null")!=std::string::npos);
    info.BuildRevision="D:/secret/world";assert(!A::RedactedReport(registry,info,true));
    // Reference calculations honor mass, gravity, density and units.
    const double g=Compass::Units::StandardGravity;const double v=std::sqrt(2.*g*1.28);
    auto earth=L::Jump(v,g,100.,100.);auto lunar=L::Jump(v,g/4.,100.,100.);assert(earth&&lunar&&std::abs(lunar->HeightM-5.12)<1e-9&&earth->HorizontalAcceleration==lunar->HorizontalAcceleration);assert(!L::Jump(v,0.,100.,100.));
    auto wing=L::Wing(100.,g,1.225,13.,1.5,12.,1.);auto alt=L::Wing(100.,g/4.,2*1.225,13.,1.5,12.,1.);assert(wing&&alt&&std::abs(alt->StallMs/wing->StallMs-std::sqrt(.125))<1e-9);
    auto motor=L::Motor(24.,5.,2.,480.);assert(motor&&std::abs(motor->ShaftW-100.5309649)<1e-6&&motor->Efficiency);assert(!L::Motor(24.,5.,5.,480.));assert(!L::Motor(0.,0.,0.,0.)->Efficiency);
    auto water=L::Hydraulic(1000.,g,4.,.01,3.,200.);assert(water&&std::abs(water->DisplacedM3-.03)<1e-9&&water->RemainingW>0.);assert(!L::Hydraulic(1000.,g,4.,.01,3.,500.));
    // Synthetic owner proves the contract, not a real world/Unreal copy.
    SyntheticOwner owner;L::Bench bench;auto req=Admission();auto denied=req;denied.Id.SeparateStorage=denied.ParentStorage;assert(!bench.Open(owner,denied,1./120.));
    assert(bench.Open(owner,req,1./120.));assert(bench.Status()==L::State::Paused&&bench.CurrentTick()==0);assert(!bench.Export(false));assert(bench.Record(1));assert(bench.Step());assert(bench.Resume());assert(!bench.ChangeRules(5,6,true));assert(bench.Advance(17)==0);assert(bench.Advance(2)==2);assert(bench.Pause());
    assert(!bench.ChangeRules(4,6,true));assert(!bench.ChangeRules(5,6,false));assert(bench.ChangeRules(5,6,true));assert(bench.Step());assert(bench.Samples().back().Marker==L::Event::RulesChanged);assert(bench.ResetFixture(6,7));assert(bench.Step());assert(bench.Samples().back().Marker==L::Event::Reset);assert(bench.CurrentTick()==5);
    auto csv=bench.Export(true);assert(csv&&csv->find("airspeed,m/s,2")!=std::string::npos&&csv->find("parent")==std::string::npos);assert(owner.Source==req.Parent);assert(bench.Close(true));assert(owner.Source==req.Parent&&owner.CloseCalls==1);
    SyntheticOwner broken;L::Bench bad;assert(bad.Open(broken,req,1./120.));broken.InvalidSample=true;assert(!bad.Step()&&bad.Status()==L::State::Blocked&&bad.CurrentTick()==1);assert(bad.Close(false));
    SyntheticOwner after;L::Bench safe;assert(safe.Open(after,req,1./120.));after.AfterCloseMismatch=true;assert(!safe.Close(true));assert(after.CloseCalls==1);assert(!safe.Close(true)&&after.CloseCalls==1);after.Source=req.Parent;assert(safe.Close(true)&&after.CloseCalls==1);
}
