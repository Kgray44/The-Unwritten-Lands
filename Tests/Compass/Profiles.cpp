#include "../../Source/UnwrittenLands/Compass/ProfileLibrary.h"
#include <cassert>
#include <iostream>
using namespace Compass;
using namespace Compass::LocalProfiles;
Definition Field(std::string key,Scope scope=Scope::Profile,Privacy privacy=Privacy::Ordinary){
    Definition d;d.Id=std::move(key);d.Owner="Test";d.Category="Test";d.Label=d.Id;d.Storage=scope;d.Classification=privacy;
    d.Description="Test owner";d.Increase="Enable";d.Decrease="Disable";d.Recommendation="Off";d.Cost="None";
    if(privacy!=Privacy::Ordinary)d.Portable=false;
    if(privacy==Privacy::Consent){d.PresetEligible=false;d.LockEligible=false;}
    return d;
}
int main(){
    Registry registry;auto assist=Field("Navigation.Assist");auto gpu=Field("Graphics.Quality",Scope::Device,Privacy::LocalOnly);
    auto consent=Field("Privacy.Consent",Scope::Profile,Privacy::Consent);auto native=Field("Controls.Steering",Scope::LocalPlayer);
    assert(registry.Add(assist)&&registry.Add(gpu)&&registry.Add(consent)&&registry.Add(native)&&registry.Seal());
    Library library(registry,"local_0");
    Record alpha;alpha.Personal.Key="alpha";alpha.Personal.Label="Explorer";alpha.Personal.Revision=4;
    alpha.Personal.Overrides[assist.Id]=true;alpha.Personal.Unknown["Legacy.Option"]=42ll;
    alpha.Personal.PinGroups["Travel"]={assist.Id};alpha.Personal.Pins={assist.Id};alpha.Personal.Locks={assist.Id};
    alpha.Personal.History.push_back({"op","Manual",4,{{assist.Id,false}},{{assist.Id,true}}});alpha.Personal.SearchHistory={"private search"};
    Profile calibration;calibration.Key="deviceA";calibration.Label="Monitor";calibration.Storage=Scope::Device;calibration.Overrides[gpu.Id]=true;
    alpha.Calibration[calibration.Key]=calibration;
    assert(library.AddExisting(alpha));assert(library.LastConfirmed().empty());
    assert(!library.Create("alpha","Other"));assert(!library.Create("gamma"," explorer "));
    assert(library.Duplicate("alpha","beta","Travel"));assert(library.Find("beta")->Personal.Unknown==alpha.Personal.Unknown);
    assert(library.Find("beta")->Personal.History.empty()&&library.Find("beta")->Personal.SearchHistory.empty()&&library.Find("beta")->Calibration.empty());
    assert(library.Find("beta")->Personal.PinGroups==alpha.Personal.PinGroups&&library.Find("alpha")->Personal.History.size()==1);
    DuplicateOptions opts;opts.ApprovedCalibrationCopies={"deviceA"};
    assert(library.Duplicate("alpha","gamma","Device copy",opts));assert(library.Find("gamma")->Calibration.size()==1);
    auto compare=library.Compare("alpha","beta");assert(compare&&compare->Fields.empty()&&compare->DeviceOnlyLeft.size()==1);
    auto b=*library.Find("beta");b.Personal.Overrides[assist.Id]=false;b.Personal.Revision++;
    assert(!library.UpdateMetadata(b,0,0));assert(library.UpdateMetadata(b,library.GenerationRevision(),0));
    compare=library.Compare("alpha","beta");assert(compare&&compare->Fields.size()==1);
    auto invalid=b;invalid.Personal.Overrides[consent.Id]=true;assert(!library.UpdateMetadata(invalid,library.GenerationRevision(),b.Personal.Revision));
    assert(!library.Rename("beta","Explorer",library.GenerationRevision()));
    assert(library.Rename("beta","Travel revised",library.GenerationRevision()));
    Record archived;archived.Personal.Key="archive";archived.Personal.Label="Native archive";archived.Personal.Storage=Scope::LocalPlayer;
    archived.Personal.Overrides[native.Id]=true;assert(library.AddExisting(archived));
    assert(library.Duplicate("archive","archive2","Native copy"));assert(library.Find("archive2")->Personal.Storage==Scope::LocalPlayer);
    assert(library.Find("archive2")->Personal.Overrides.at(native.Id)==Value(true));
    assert(library.Compare("archive","archive2")&&!library.Compare("archive","alpha"));
    auto scopeChange=archived;scopeChange.Personal.Storage=Scope::Profile;scopeChange.Personal.Overrides.clear();
    assert(!library.UpdateMetadata(scopeChange,library.GenerationRevision(),0));
    assert(library.Create("archive3","Empty archive",Scope::LocalPlayer));
    std::optional<OwnerBinding> active=OwnerBinding{"local_0","alpha",4};
    unsigned select=0,rollback=0,persist=0;bool rejectPrepare=false,wrongReadback=false;
    Durability persistence=Durability::Committed;
    OwnerAdmission owner{
        [&](){return active;},
        [&](const OwnerBinding&,const Record&){return rejectPrepare?Result::Reject("Denied"):Result::Success();},
        [&](const Record& record){++select;active=OwnerBinding{"local_0",wrongReadback?"wrong":record.Personal.Key,record.Personal.Revision};return Result::Success();},
        [&](const OwnerBinding& prior){++rollback;active=prior;return Result::Success();},
        [&](const Library& candidate){++persist;assert(!candidate.LastConfirmed().empty());return persistence;}
    };
    Controller control(library,owner);assert(!control.Readback()&&select==0);assert(control.Reconcile());assert(!control.Preview("archive","archive-not-active"));
    auto ticket=control.Preview("beta","selection1");assert(ticket&&select==0);
    assert(!control.Select(*ticket,false)&&select==0);
    assert(control.Select(*ticket,true)&&select==1&&persist==1&&library.LastConfirmed()=="beta");
    assert(control.Select(*ticket,true)&&select==1);
    auto stale=control.Preview("alpha","stale");assert(library.Rename("alpha","Original",library.GenerationRevision()));assert(!control.Select(*stale,true));
    auto denied=control.Preview("alpha","denied");rejectPrepare=true;assert(!control.Select(*denied,true)&&select==1);rejectPrepare=false;
    auto fail=control.Preview("alpha","bad-read");wrongReadback=true;assert(!control.Select(*fail,true)&&rollback==1&&active->ProfileKey=="beta");wrongReadback=false;
    auto failPersist=control.Preview("alpha","bad-write");persistence=Durability::Rejected;assert(!control.Select(*failPersist,true)&&rollback==2&&active->ProfileKey=="beta");persistence=Durability::Committed;
    auto bytes=Manifest::Encode(library,1);assert(bytes);assert(!Manifest::Decode(registry,*bytes,"other_owner"));
    auto decoded=Manifest::Decode(registry,*bytes,"local_0");assert(decoded&&decoded->Generation==1&&decoded->Data.LastConfirmed()=="beta");
    assert(decoded->Data.Find("archive")->Personal.Storage==Scope::LocalPlayer&&decoded->Data.Find("archive")->Personal.Overrides.at(native.Id)==Value(true));
    assert(decoded->Data.Find("alpha")->Calibration.at("deviceA").Overrides.at(gpu.Id)==Value(true));
    assert(decoded->Data.Find("alpha")->Personal.Unknown==alpha.Personal.Unknown&&decoded->Data.Find("alpha")->Personal.History.size()==1);
    Controller reopened(decoded->Data,owner);auto calls=select;assert(!reopened.Readback()&&select==calls);assert(reopened.Reconcile()&&select==calls);
    std::array<std::optional<std::string>,2> slots;bool torn=false;
    Storage::Slots storage{[&](unsigned i){return slots[i];},[&](unsigned i,std::string_view data){slots[i]=std::string(torn?data.substr(0,data.size()/2):data);return !torn;}};
    assert(Save(storage,registry,library,0));assert(!Save(storage,registry,library,0));
    torn=true;assert(!Save(storage,registry,library,1));auto recovered=Recover(storage,registry,"local_0");assert(recovered.Data&&recovered.Data->Generation==1&&recovered.InvalidSlot);
    slots[0]="bad";assert(!Save(storage,registry,library));assert(slots[0]=="bad");
    auto unknown=control.Preview("alpha","unknown");persistence=Durability::Unknown;assert(!control.Select(*unknown,true)&&control.NeedsRecovery()&&active->ProfileKey=="alpha");
    assert(!control.Reconcile());assert(!control.Preview("beta","blocked"));
    std::cout<<"Compass local profile identity, duplicate/rename/compare, owner-admitted select and durable manifest PASS\n";
}
