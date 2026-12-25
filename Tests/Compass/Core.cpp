#include "../../Source/UnwrittenLands/Compass/Registry.h"
#include "../../Source/UnwrittenLands/Compass/Settings.h"
#include "../../Source/UnwrittenLands/Compass/Persistence.h"
#include "../../Source/UnwrittenLands/Compass/Presets.h"
#include <cassert>
#include <iostream>

using namespace Compass;
Definition Bool(std::string id,std::string owner="Local"){
    Definition d;d.Id=std::move(id);d.Owner=std::move(owner);d.Category="Gameplay";d.Label=d.Id;d.Description="Choose the current behavior.";
    d.Increase="Enable";d.Decrease="Disable";d.Recommendation="Use the original behavior.";d.Cost="No performance measurement";return d;
}
Definition Number(std::string id){
    auto d=Bool(std::move(id));d.Type=Kind::Number;d.Default=1.;d.Limits=Range{.1,10.,.1,2};d.StorageUnit="m";d.Unit="ft";return d;
}
struct FakeOwner {
    Values Active,Desired;
    unsigned Writes=0;bool RejectPrepare=false,RejectCommit=false,FailReadback=false,Restart=false,RejectRollback=false;
    Adapter Hooks(){
        Adapter a;
        a.Read=[this](const Id& id)->std::optional<Value>{auto i=Active.find(id);return i==Active.end()?std::nullopt:std::optional<Value>{i->second};};
        a.Requested=[this](const Id& id)->std::optional<Value>{auto i=Desired.find(id);return i==Desired.end()?std::nullopt:std::optional<Value>{i->second};};
        a.Prepare=[this](const Values&){return RejectPrepare?Result::Reject("Preparation failed"):Result::Success();};
        a.Commit=[this](const Values& edits){++Writes;for(const auto& p:edits){Desired[p.first]=p.second;if(!Restart&&!FailReadback)Active[p.first]=p.second;}return RejectCommit?Result::Reject("partial commit failed"):Result::Success();};
        a.Rollback=[this](const Values& prior){if(RejectRollback)return Result::Reject("rollback failed");for(const auto& p:prior){Desired[p.first]=p.second;if(!Restart)Active[p.first]=p.second;}return Result::Success();};
        return a;
    }
};
int main(){
    Registry invalid;
    auto malformed=Number("Test.Bad");malformed.Unit="psi";assert(!invalid.Add(malformed));assert(!invalid.Add(Bool("Bad")));
    auto a=Bool("Test.A");a.Dependencies.push_back({"Test.B",Value(true)});assert(invalid.Add(a));assert(!invalid.Add(a));assert(!invalid.Seal());
    auto b=Bool("Test.B");b.Dependencies.push_back({"Test.A",Value(true)});assert(invalid.Add(b));assert(!invalid.Seal());

    Registry r;
    auto nav=Bool("Gameplay.Navigation.Assist");nav.Label="Manual navigation";nav.Aliases={"manual sextant sight","sailing chart"};nav.Visibility=Depth::Expert;
    auto sail=Bool("Gameplay.Sailing.Assist");sail.Default=true;
    auto motion=Bool("Graphics.MotionBlur","Video");motion.Category="Graphics";motion.Aliases={"grass looks blurry","trees smear when moving"};motion.Default=true;
    auto restart=Bool("Graphics.Hardware.RayTracing","Restart");restart.Activation=Timing::Restart;restart.Category="Graphics";
    auto rev=Bool("Gameplay.Dependent");rev.Dependencies={{nav.Id,Value(true)}};
    auto unavailable=Bool("Gameplay.NotConnected","Missing");unavailable.RequiredCapability="test.missing";
    auto privateConsent=Bool("Privacy.Pairing");privateConsent.Classification=Privacy::Consent;privateConsent.Portable=false;privateConsent.PresetEligible=false;privateConsent.LockEligible=false;
    auto measurement=Number("Units.Length");measurement.MigrationAliases={"Units.OldLength"};
    auto device=Bool("Graphics.Device.Quality","Video");device.Category="Graphics";device.Storage=Scope::Device;device.Classification=Privacy::LocalOnly;device.Portable=false;
    assert(r.Add(nav));assert(r.Add(sail));assert(r.Add(motion));assert(r.Add(restart));assert(r.Add(rev));assert(r.Add(unavailable));assert(r.Add(privateConsent));assert(r.Add(measurement));assert(r.Add(device));assert(r.Seal());
    assert(r.Canonical("Units.OldLength")=="Units.Length");auto hits=r.Search("grass looks blurry");assert(!hits.empty()&&hits.front().Setting==motion.Id);
    auto phrase=r.Search("how do I make grass looks blurry");assert(!phrase.empty()&&phrase.front().Setting==motion.Id);
    auto hidden=r.Search("manual sextant sight");assert(!hidden.empty()&&hidden[0].BeyondView);
    FakeOwner local,video,restartOwner;local.Active={{nav.Id,false},{sail.Id,true},{rev.Id,false},{privateConsent.Id,false},{measurement.Id,1.}};local.Desired=local.Active;
    video.Active={{motion.Id,true},{device.Id,false}};video.Desired=video.Active;
    restartOwner.Active={{restart.Id,false}};restartOwner.Desired=restartOwner.Active;restartOwner.Restart=true;
    Adapters adapters={{"Local",local.Hooks()},{"Video",video.Hooks()},{"Restart",restartOwner.Hooks()}};
    Profile p;p.Key="p1";p.Label="Explorer";Context context;context.ProfileId=p.Key;
    Session s(r,adapters,p,context);
    assert(!s.Current(unavailable.Id).Available);assert(!s.Current(rev.Id).Available);
    assert(s.EditMany({{nav.Id,true},{rev.Id,true}}));assert(local.Writes==0&&s.Dirty());assert(s.Undo()&&!s.Dirty());assert(s.Redo()&&s.Dirty());
    s.SetDepth(Depth::Expert);assert(s.Pending().size()==2);
    auto applied=s.Apply("nav1");assert(applied&&p.Revision==1&&local.Writes==1);assert(std::get<bool>(local.Active.at(sail.Id)));
    assert(s.Apply("nav1").Replayed);assert(local.Writes==1);
    assert(s.Edit(nav.Id,false));assert(!s.Apply("nav1"));s.Discard();
    assert(s.Edit(motion.Id,false));video.RejectCommit=true;auto failed=s.Apply("fail");assert(!failed&&!failed.RecoveryRequired&&std::get<bool>(video.Active.at(motion.Id)));video.RejectCommit=false;s.Discard();
    assert(s.Edit(restart.Id,true));auto deferred=s.Apply("restart");assert(deferred&&deferred.Deferred.count(restart.Id)&&deferred.RestartRequired.count(restart.Id)&&s.Current(restart.Id).RestartPending);
    // An owner can admit a saved/effective mismatch without claiming that a restart
    // will cure an inactive quality/method or externally held hardware master.
    adapters.at("Restart").RestartPending=[](const Id&)->std::optional<bool>{return false;};
    assert(!s.Current(restart.Id).RestartPending&&s.Current(restart.Id).Requested==Value(true)&&s.Current(restart.Id).Effective==Value(false));
    assert(s.Edit(restart.Id,false)&&s.Apply("classify-match"));
    assert(s.Edit(restart.Id,true));auto inactive=s.Apply("quality-inactive");
    assert(inactive&&inactive.Deferred.count(restart.Id)&&inactive.RestartRequired.empty()&&!s.Current(restart.Id).RestartPending);
    assert(s.Apply("quality-inactive").Replayed&&s.Apply("quality-inactive").RestartRequired.empty());
    adapters.at("Restart").RestartPending=[](const Id&)->std::optional<bool>{return std::nullopt;};
    assert(s.Current(restart.Id).RestartPending); // unspecified owner behavior retains legacy semantics
    adapters.at("Restart").RestartPending=[](const Id&)->std::optional<bool>{return true;};
    assert(s.Current(restart.Id).RestartPending);
    assert(!OwnerRestartPending(motion,&adapters.at("Restart"),Value(false),Value(true)));
    assert(!OwnerRestartPending(restart,&adapters.at("Restart"),Value(true),Value(true)));
    assert(s.Edit(motion.Id,false));video.Active[motion.Id]=false;video.Desired[motion.Id]=false;assert(!s.Apply("stale-owner"));s.Discard();
    video.Active[motion.Id]=true;video.Desired[motion.Id]=true;
    assert(s.Pin(motion.Id));assert(s.Lock(motion.Id,true));assert(!s.Pin(privateConsent.Id));
    assert(s.Lock(device.Id,true));assert(IsLocalPresetEligible(device)&&!IsPublicPortable(device));
    assert(s.Edit(motion.Id,false));assert(s.Edit(restart.Id,false));assert(s.PendingGroups().size()==2);
    assert(!s.Apply("mixed-timing"));assert(s.Pending().size()==2);
    auto immediate=s.ApplySelected("only-motion",{motion.Id});assert(immediate&&s.Pending().size()==1&&s.Pending().count(restart.Id));
    assert(s.Apply("restart-next")&&s.Pending().empty());

    // Explicit factory override and inherited reset are not synonymous.
    assert(s.Reset(sail.Id,false)&&s.Dirty());assert(s.Apply("explicit-factory")&&!s.Current(sail.Id).Inherited);
    assert(s.Reset(sail.Id,true)&&s.Dirty());assert(s.Apply("inherit-factory")&&s.Current(sail.Id).Inherited);
    const auto revisionBeforeReplay=p.Revision;const auto writesBeforeReplay=local.Writes;
    assert(s.Reset(sail.Id,false)&&s.Dirty()); // same raw value, different metadata intent
    const auto wrongIntent=s.Apply("inherit-factory");
    assert(!wrongIntent&&!wrongIntent.Replayed&&s.Dirty()&&s.Current(sail.Id).Inherited);
    const auto selectedReplay=s.ApplySelected("explicit-factory",{sail.Id});
    assert(selectedReplay&&selectedReplay.Replayed&&s.Dirty()&&s.Pending().count(sail.Id));
    assert(p.Revision==revisionBeforeReplay&&local.Writes==writesBeforeReplay);
    assert(s.ApplySelected("explicit-factory-new",{sail.Id})&&!s.Dirty()&&!s.Current(sail.Id).Inherited);
    assert(s.Reset(sail.Id,true)&&s.Apply("inherit-factory-new")&&s.Current(sail.Id).Inherited);
    auto changedContext=context;changedContext.WorldId="another-world";s.UpdateContext(changedContext);
    assert(!s.Apply("inherit-factory-new")&&!s.Dirty());s.UpdateContext(context);
    changedContext=context;changedContext.AuthorityCheck=[](const Definition&){return false;};s.UpdateContext(changedContext);
    assert(!s.Apply("inherit-factory-new"));s.UpdateContext(context);
    assert(s.Apply("inherit-factory-new").Replayed);
    assert(s.SetPinGroup("Travel",{nav.Id,sail.Id}));assert(!s.SetPinGroup("Bad",{privateConsent.Id}));assert(!s.SetPinGroup("Bad",{nav.Id,nav.Id}));
    assert(s.RemovePinGroup("Travel"));
    const auto reset=s.PreviewReset("Gameplay");assert(std::any_of(reset.Rows.begin(),reset.Rows.end(),[&](const auto& row){return row.Field==nav.Id&&row.Eligible;}));
    assert(s.StageRestore(reset,{nav.Id}));assert(s.Undo());assert(!s.Dirty());
    assert(s.Edit(device.Id,true));assert(s.Apply("device-local"));assert(p.History.back().After.count(device.Id)&&!p.Overrides.count(device.Id));
    const auto past=s.PreviewHistory(p.Revision);assert(!past.Rows.empty()&&!past.Rows.front().Eligible); // protected device
    assert(!s.EditMany({{privateConsent.Id,true}}));
    p.Overrides[measurement.Id]=1.25;
    auto record=Storage::EncodeProfile(p,1,&r);assert(record);
    auto decoded=Storage::DecodeProfile(*record,&r,p.Key,Scope::Profile);assert(decoded&&decoded->Record.Overrides==p.Overrides&&decoded->Generation==1&&decoded->Record.Pins==p.Pins);
    auto broken=*record;broken[2]='x';assert(!Storage::DecodeProfile(broken,&r));
    std::array<std::optional<std::string>,2> slots;bool interrupt=false;
    Storage::Slots store{[&](unsigned i){return slots[i];},[&](unsigned i,std::string_view data){
        if(interrupt){slots[i]=std::string(data.substr(0,data.size()/2));return false;}
        slots[i]=std::string(data);return true;}};
    assert(Storage::Save(store,&r,p,0));assert(!Storage::Save(store,&r,p,0));interrupt=true;p.Revision++;assert(!Storage::Save(store,&r,p));
    auto recovered=Storage::Recover(store,&r,p.Key,Scope::Profile);assert(recovered.Data&&recovered.InvalidSlot&&recovered.Data->Record.Revision+1==p.Revision);
    auto old=p;old.Overrides.erase(measurement.Id);old.Overrides["Units.OldLength"]=2.;auto oldData=Storage::EncodeProfile(old,2);
    auto migration=Storage::DecodeProfile(*oldData,&r,p.Key,Scope::Profile);assert(migration&&migration->Record.Overrides.count(measurement.Id)&&!migration->Notices.empty());
    // Independent profile migration and units never round simulation state.
    auto metres=Units::Convert(20.,"mm","in");assert(metres&&std::abs(*metres-.7874015748)<1e-8);
    assert(!Units::Convert(1.,"J","Nm"));assert(!Units::Convert(1.,"C","dF"));
    auto freezing=Units::Convert(32.,"F","C");assert(freezing&&std::abs(*freezing)<1e-9);
    Units::QuantityEdit field{"m","in",.02,"0.7874",false};assert(field.Interpret()==.02);
    field.Changed=true;field.Buffer="1 3/8 in";auto interpreted=field.Interpret();assert(interpreted&&std::abs(*interpreted-.034925)<1e-8);
    field.Buffer="5 ft 3 in";assert(field.Interpret()&&std::abs(*field.Interpret()-1.6002)<1e-8);
    field.Buffer="1/0 in";assert(!field.Interpret());
    Presets::Module first{"Preset.Expedition","Expedition","Profile",Scope::Profile,1,{{nav.Id,false},{sail.Id,true}}};
    Presets::Module second{"Preset.Manual","Manual","Profile",Scope::Profile,1,{{nav.Id,true}}};
    Presets::Module localDevice{"Preset.Device","Device","Local only",Scope::Device,1,{{device.Id,true}}};
    assert(Presets::Validate(r,localDevice)&&!Presets::Export(r,localDevice));
    auto exported=Presets::Export(r,first);assert(exported&&Presets::Import(r,*exported));
    auto tampered=first;tampered.Fields[privateConsent.Id]=true;assert(!Presets::Export(r,tampered));
    Presets::Library library(r);assert(library.Save(first));assert(library.Rename(first.Key,"Renamed"));assert(library.Find(first.Key,1)->Label=="Expedition");
    assert(library.Duplicate(first.Key,"Preset.Copy","Copy"));assert(library.Remove(first.Key));assert(!library.Find(first.Key)&&library.Find(first.Key,1));
    auto localLibrary=Presets::EncodeLocal(r,library);assert(localLibrary);
    auto recoveredLibrary=Presets::DecodeLocal(r,*localLibrary);assert(recoveredLibrary&&recoveredLibrary->Find(first.Key,1)&&!recoveredLibrary->Find(first.Key)&&recoveredLibrary->Find("Preset.Copy"));
    auto corruptLibrary=*localLibrary;corruptLibrary[0]='?';assert(!Presets::DecodeLocal(r,corruptLibrary));

    Presets::Selection selection;selection.KeepOverrides=false;
    auto compare=Presets::Compare(r,s,{first,second},selection);assert(!compare.Ready);
    compare=Presets::Compare(r,s,{first,second},selection,{{nav.Id,true}});assert(compare.Ready);
    Presets::Profiles profiles;assert(profiles.Add(p));assert(profiles.Duplicate(r,p.Key,"p2","Second"));assert(profiles.Find("p2")->Key=="p2");
    std::cout<<"Compass registry, unit, settings transaction, storage recovery and preset core portable PASS\n";
}
