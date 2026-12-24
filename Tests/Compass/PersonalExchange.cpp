#include "../../Source/UnwrittenLands/Compass/PersonalExchange.h"
#include <cassert>
#include <cstdio>
using namespace Compass;
namespace {
Definition Flag(std::string Id,std::string Owner="Local"){
    Definition D;D.Id=std::move(Id);D.Owner=std::move(Owner);D.Category="Personal";D.Label=D.Id;D.Description="Actual preference";
    D.Increase="Enable";D.Decrease="Disable";D.Recommendation="Original";D.Cost="No measurement";D.Storage=Scope::LocalPlayer;return D;
}
std::string Row(std::string_view Id,std::string_view Unit,const Value& V){return "F\t"+Storage::Hex(Id)+"\t"+Storage::Hex(Unit)+"\t"+*Storage::EncodeValue(V)+"\n";}
std::string Record(std::string Rows,std::string Scope="LocalPlayer",std::string Version="COMPASS-PERSONAL1"){
    auto Out=Version+"\nS\t"+Scope+"\n"+Rows;return Out+"Z\t"+std::to_string(Storage::Checksum(Out))+"\n";
}
struct FakeOwner {
    Values Current;bool Fail=false;unsigned Commits=0,Rollbacks=0;
    Adapter Hooks(){Adapter A;
        A.Read=[this](const Id& K)->std::optional<Value>{auto I=Current.find(K);return I==Current.end()?std::nullopt:std::optional<Value>(I->second);};A.Requested=A.Read;
        A.Prepare=[](const Values&){return Result::Success();};
        A.Commit=[this](const Values& V){++Commits;for(const auto& P:V)Current[P.first]=P.second;return Fail?Result::Reject("partial owner write"):Result::Success();};
        A.Rollback=[this](const Values& V){++Rollbacks;for(const auto& P:V)Current[P.first]=P.second;return Result::Success();};return A;
    }
};
}
int main(){
    Registry R;auto a=Flag("Camera.Local", "Camera"),b=Flag("Flight.Local", "Flight");a.MigrationAliases={"Camera.Former"};
    auto e=Flag("Units.Choice");e.Type=Kind::Enumeration;e.Choices={"m/s","mph","knots"};e.Default=std::string("m/s");
    auto n=Flag("Camera.Distance");n.Type=Kind::Number;n.Default=1.;n.Limits=Range{.1,10.,.1,1};n.StorageUnit=n.Unit="m";
    auto device=Flag("Display.Device");device.Storage=Scope::Device;device.Classification=Privacy::LocalOnly;device.Portable=false;
    auto input=Flag("Input.Mapping");input.Storage=Scope::InputDevice;input.Portable=false;
    auto binding=Flag("Controls.Binding");binding.Type=Kind::Binding;binding.Default=Binding{"Keyboard","Walk","W",""};binding.Storage=Scope::InputDevice;binding.Portable=false;
    auto world=Flag("World.Gravity");world.Storage=Scope::World;world.Permission=Authority::WorldAdmin;world.Portable=false;
    auto consent=Flag("Privacy.Consent");consent.Classification=Privacy::Consent;consent.Portable=false;consent.PresetEligible=false;consent.LockEligible=false;
    auto text=Flag("Local.Note");text.Type=Kind::Text;text.Default=std::string("original");
    auto deferred=Flag("Local.Restart");deferred.Activation=Timing::Restart;
    auto privateField=Flag("Local.PrivateDevice");privateField.Classification=Privacy::LocalOnly;privateField.Portable=false;
    for(auto D:{a,b,e,n,device,input,binding,world,consent,text,deferred,privateField})assert(R.Add(D));assert(R.Seal());
    for(const auto* D:{&a,&b,&e,&n})assert(PersonalExchange::Eligible(*D));
    for(const auto* D:{&device,&input,&binding,&world,&consent,&text,&deferred,&privateField})assert(!PersonalExchange::Eligible(*D));
    LocalProfiles::Record Archive;Archive.Personal.Key="Snapshot_PrivateSource";Archive.Personal.Label="private label";Archive.Personal.Storage=Scope::LocalPlayer;
    Archive.Personal.Overrides={{a.Id,true},{b.Id,true},{e.Id,std::string("knots")},{n.Id,2.5},{device.Id,true},{input.Id,true},{text.Id,std::string("personal text")}};
    Archive.Personal.Unknown={{"Unknown.Old",std::string("private history")}};Archive.Personal.Locks.insert(a.Id);
    auto Exchange=PersonalExchange::Export(R,Archive,{a.Id,b.Id,e.Id,n.Id});assert(Exchange);
    for(const auto* Hidden:{"Snapshot_PrivateSource","private label","private history","personal text","Display.Device","Input.Mapping"}){
        assert(Exchange->find(Hidden)==std::string::npos);assert(Exchange->find(Storage::Hex(Hidden))==std::string::npos);}
    assert(!PersonalExchange::Export(R,Archive,{a.Id,a.Id}));assert(!PersonalExchange::Export(R,Archive,{}));
    assert(!PersonalExchange::Export(R,Archive,{a.Id,device.Id}));assert(!PersonalExchange::Export(R,Archive,{text.Id}));
    auto Copy=PersonalExchange::Import(R,*Exchange);assert(Copy&&Copy->Fields.size()==4&&Copy->Quarantined.empty());
    std::string WindowsCopy;for(const char C:*Exchange){if(C=='\n')WindowsCopy+='\r';WindowsCopy+=C;}
    const auto Windows=PersonalExchange::Import(R,WindowsCopy);assert(Windows&&Windows->Fields==Copy->Fields);
    auto Bare=*Exchange;Bare.insert(3,1,'\r');assert(!PersonalExchange::Import(R,Bare));
    for(const auto* D:{&a,&b,&e,&n})assert(SameValue(Copy->Fields.at(D->Id),Archive.Personal.Overrides.at(D->Id)));
    auto New=PersonalExchange::ArchiveCopy(R,*Copy,"Snapshot_New","New local label",{a.Id,b.Id});assert(New&&New->Personal.Overrides.size()==2&&New->Personal.Unknown.empty()&&New->Personal.Locks.empty()&&New->Calibration.empty());
    assert(!PersonalExchange::ArchiveCopy(R,*Copy,"Snapshot_New","New local label",{a.Id,a.Id}));
    assert(!PersonalExchange::ArchiveCopy(R,*Copy,"Snapshot_New","",{a.Id}));
    LocalProfiles::Library Local(R,"LocalPlayer_0");assert(Local.AddExisting(*New));
    auto Future=PersonalExchange::Import(R,Record(Row("Future.Preference","",std::string("opaque private payload"))+Row("Camera.Former","",true)));
    assert(Future&&Future->Fields.size()==1&&Future->Fields.count(a.Id)&&Future->Quarantined==std::vector<Id>{"Future.Preference"});
    auto ImportNew=PersonalExchange::ArchiveCopy(R,*Future,"Snapshot_Future","Future supported subset",{a.Id});
    assert(ImportNew&&ImportNew->Personal.Unknown.empty()&&ImportNew->Personal.Overrides.size()==1);
    assert(!PersonalExchange::ArchiveCopy(R,*Future,"Snapshot_Future","Future supported subset",{"Future.Preference"}));
    for(const auto* D:{&device,&input,&world,&consent,&privateField,&deferred})assert(!PersonalExchange::Import(R,Record(Row(a.Id,"",true)+Row(D->Id,"",true))));
    assert(!PersonalExchange::Import(R,Record(Row(binding.Id,"",binding.Default))));
    assert(!PersonalExchange::Import(R,Record(Row(text.Id,"",std::string("arbitrary text")))));
    assert(!PersonalExchange::Import(R,Record(Row(n.Id,"ft",2.5))));assert(!PersonalExchange::Import(R,Record(Row(n.Id,"m",20.))));
    assert(!PersonalExchange::Import(R,Record(Row(e.Id,"",std::string("invalid enum")))));
    assert(!PersonalExchange::Import(R,Record(Row(a.Id,"",true)+Row("Camera.Former","",true))));
    assert(!PersonalExchange::Import(R,Record(Row(a.Id,"",true)+Row(a.Id,"",true))));
    assert(!PersonalExchange::Import(R,Record(Row(a.Id,"",true),"Device")));
    assert(!PersonalExchange::Import(R,Record(Row(a.Id,"",true),"LocalPlayer","COMPASS-PERSONAL2")));
    auto Tampered=*Exchange;Tampered[3]='X';assert(!PersonalExchange::Import(R,Tampered));
    assert(!PersonalExchange::Import(R,Exchange->substr(0,Exchange->size()-1)));
    assert(!PersonalExchange::Import(R,std::string(PersonalExchange::MaxBytes+1,'x')));
    // Reviewed import does not touch any owner. Apply only selected existing
    // LocalPlayer values through the normal core multi-owner transaction.
    FakeOwner Camera,Flight,Other;Camera.Current={{a.Id,false}};Flight.Current={{b.Id,false}};Other.Current={{device.Id,false},{input.Id,false}};
    Profile Active;Active.Key="Current_Player";Context C;C.ProfileId=Active.Key;
    Adapters Owners={{"Camera",Camera.Hooks()},{"Flight",Flight.Hooks()},{"Local",Other.Hooks()}};
    Session Editing(R,Owners,Active,C);
    assert(Camera.Commits==0&&Flight.Commits==0);assert(Editing.EditMany(New->Personal.Overrides));
    Flight.Fail=true;const auto Failed=Editing.Apply("archive-restore-failure","Personal archive");
    assert(!Failed&&!Failed.RecoveryRequired&&Camera.Current.at(a.Id)==Value(false)&&Flight.Current.at(b.Id)==Value(false)&&Camera.Rollbacks==1&&Flight.Rollbacks==1);
    Flight.Fail=false;const auto Applied=Editing.Apply("archive-restore-confirmed","Personal archive");
    assert(Applied&&Camera.Current.at(a.Id)==Value(true)&&Flight.Current.at(b.Id)==Value(true)&&Other.Commits==0&&Other.Current.at(device.Id)==Value(false));
    assert(Active.Key=="Current_Player"&&!Active.History.empty()&&Active.History.back().Before.at(a.Id)==Value(false)&&Active.History.back().After.at(a.Id)==Value(true));
    std::puts("Personal snapshot exchange PASS: scopes, canonical units, selected data only, unknown quarantine, malformed/replayed review, multi-owner rollback and actual-value restoration contract");
}
