#include "CompassManual.h"
#include "WayfinderMenu.h"
#include "../Compass/Persistence.h"
#include "../Compass/Presets.h"
#include "../Compass/PresetJournal.h"
#include "../Compass/Inspector.h"
#include "../CompassNative/NativeSettings.h"
#include "Engine/LocalPlayer.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <memory>

namespace {
FString Wide(const std::string& V){return UTF8_TO_TCHAR(V.c_str());}
std::string Narrow(const FString& V){return TCHAR_TO_UTF8(*V);}
TArray<FString> List(const std::vector<Compass::Id>& V){TArray<FString> R;for(const auto& I:V)R.Add(Wide(I));return R;}
// The metadata journal owns only Compass annotations, presentation depth and
// transaction history. Never overwrite the native owners' original files or
// copy a local profile into a different player/world. Native readback wins.
FString PresetScope(Compass::Scope S){switch(S){
    case Compass::Scope::Device:return TEXT("Device");case Compass::Scope::LocalPlayer:return TEXT("Player");case Compass::Scope::Profile:return TEXT("Profile");
    case Compass::Scope::InputDevice:return TEXT("Input device");case Compass::Scope::Display:return TEXT("Display");case Compass::Scope::Installation:return TEXT("Installation");default:return TEXT("Local scope");
}}
FString ValueText(const Compass::Value& V){
    if(const auto* B=std::get_if<bool>(&V))return *B?TEXT("On"):TEXT("Off");
    if(const auto* I=std::get_if<std::int64_t>(&V))return FString::Printf(TEXT("%lld"),static_cast<long long>(*I));
    if(const auto* N=std::get_if<double>(&V))return FString::Printf(TEXT("%.3f"),*N);
    if(const auto* T=std::get_if<std::string>(&V))return Wide(*T);
    return TEXT("Structured value");
}
struct FCompassOwnerSession
{
    TWeakObjectPtr<UWayfinderPreferences> Preferences;
    FString Directory;
    CompassNative::FNativeSettings Native;
    Compass::Registry Registry;
    Compass::Adapters Adapters;
    Compass::Profile Profile;
    Compass::Storage::Slots Slots;
    std::unique_ptr<Compass::Session> Editing;
    std::map<FString,std::vector<Compass::Presets::Module>> PresetGroups;
    std::map<FString,Compass::Presets::Module> CaptureModules;
    std::optional<Compass::Presets::Library> LocalLibrary;
    Compass::Storage::Slots LibrarySlots;
    std::uint64_t LibraryGeneration=0;
    bool LibraryWritable=true;
    FString LibraryNote;
    std::vector<Compass::Presets::Module> StagedModules;
    Compass::Presets::Comparison StagedComparison;
    std::optional<Compass::Presets::Imported> Imported;
    FString ReviewedImport;

    bool MetadataWritable=true,DirtyMetadata=false;
    void BuildPresets(){
        std::map<std::pair<std::string,Compass::Scope>,Compass::Presets::Module> Modules;
        for(const auto& Pair:Registry.All()){
            const auto& D=Pair.second;
            if(!Compass::IsLocalPresetEligible(D)||Compass::IsWorld(D.Storage)||D.Permission!=Compass::Authority::Personal||D.Activation!=Compass::Timing::Immediate||D.Type==Compass::Kind::Binding||D.Experimental)continue;
            auto& M=Modules[{D.Category,D.Storage}];
            if(M.Key.empty())M.Key="Factory."+Compass::Storage::Hex(D.Category)+"."+std::to_string(static_cast<unsigned>(D.Storage));
            M.Label=D.Category+" defaults";M.Description="Registered factory settings, reviewed before staging.";M.Storage=D.Storage;M.Fields.emplace(D.Id,D.Default);
        }
        for(auto& Pair:Modules)if(Compass::Presets::Validate(Registry,Pair.second)){
            const auto K=Wide(Pair.second.Key);
            CaptureModules.emplace(K,Pair.second);
            PresetGroups[Wide(Pair.second.Label)].push_back(MoveTemp(Pair.second));
        }
    }

    FString MetadataNote;
    FCompassOwnerSession(FWayfinderSession& Wayfinder,bool DeveloperPage)
        :Preferences(Wayfinder.Preferences),Native(Wayfinder.PC.Get(),Wayfinder.Preferences.Get())
    {
        if(!Preferences.IsValid()||!Preferences->GetLocalPlayer())return;
        Directory=Preferences->Directory();
        Profile.Key=Narrow(FString::Printf(TEXT("LocalPlayer_%d"),Preferences->GetLocalPlayer()->GetLocalPlayerIndex()));
        Profile.Label="Local explorer";Profile.Storage=Compass::Scope::Profile;
        const auto Registered=Native.Register(Registry);
        if(!Registered){MetadataNote=Wide(Registered.Reason);return;}
        if(auto Sealed=Registry.Seal();!Sealed){MetadataNote=Wide(Sealed.Reason);return;}
        BuildPresets();
        Slots.Read=[this](unsigned Slot)->std::optional<std::string>{
            if(Slot>1||!CurrentProfile())return std::nullopt;
            const FString Path=PathFor(Slot);auto& Files=IFileManager::Get();if(!Files.FileExists(*Path))return std::nullopt;
            const int64 Bytes=Files.FileSize(*Path);if(Bytes<=0||Bytes>int64(Compass::Storage::MaxBytes))return std::string();
            TArray<uint8> Data;if(!FFileHelper::LoadFileToArray(Data,*Path)||Data.Num()!=Bytes)return std::string();
            return std::string(reinterpret_cast<const char*>(Data.GetData()),Data.Num());
        };
        Slots.WriteDurable=[this](unsigned Slot,std::string_view Blob){
            if(Slot>1||!MetadataWritable||!CurrentProfile()||Blob.empty()||Blob.size()>Compass::Storage::MaxBytes)return false;
            auto& Files=IFileManager::Get();if(!Files.MakeDirectory(*Directory,true))return false;
            const FString Path=PathFor(Slot),Temp=Path+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".part");
            // The other complete slot survives interruption. A flush plus
            // owner-directory replacement and exact readback confirm this write.
            auto& Platform=FPlatformFileManager::Get().GetPlatformFile();
            TUniquePtr<IFileHandle> File(Platform.OpenWrite(*Temp));if(!File)return false;
            const bool Written=File->Write(reinterpret_cast<const uint8*>(Blob.data()),int64(Blob.size()))&&File->Flush(true);File.Reset();
            return Written&&Files.Move(*Path,*Temp,true,false,false,true);
        };
        LibrarySlots.Read=[this](unsigned Slot){return ReadLibrarySlot(Slot);};
        LibrarySlots.WriteDurable=[this](unsigned Slot,std::string_view Blob){return WriteLibrarySlot(Slot,Blob);};
        auto LibraryRecovery=Compass::Presets::RecoverJournal(Registry,LibrarySlots);
        if(LibraryRecovery.Latest&&!LibraryRecovery.Ambiguous){
            LibraryGeneration=LibraryRecovery.Latest->Generation;LocalLibrary.emplace(MoveTemp(LibraryRecovery.Latest->Data));
        }else LocalLibrary.emplace(Registry);
        if(LibraryRecovery.Invalid||LibraryRecovery.Ambiguous){LibraryWritable=false;LibraryNote=TEXT("Local preset journal needs recovery; valid entries remain readable and originals are preserved.");}
        const auto Recovery=Compass::Storage::Recover(Slots,&Registry,Profile.Key,Profile.Storage);
        if(Recovery.Data&&!Recovery.Ambiguous)Profile=Recovery.Data->Record;
        // Damaged/ambiguous originals remain sealed, even if a valid other
        // slot was recovered. Explicit recovery can decide what to replace.
        if(Recovery.InvalidSlot||Recovery.Ambiguous){MetadataWritable=false;MetadataNote=TEXT("Compass annotation storage needs recovery. Original slots preserved; values still read from their native owners.");}
        Adapters=Native.MakeAdapters();Compass::Context Context;Context.ProfileId=Profile.Key;Context.ActiveScope=Compass::Scope::Profile;Context.Capabilities=Native.Capabilities();
#if !UE_BUILD_SHIPPING
        Context.Developer=DeveloperPage;
#else
        (void)DeveloperPage;
#endif
        Editing=std::make_unique<Compass::Session>(Registry,Adapters,Profile,std::move(Context));
    }
    ~FCompassOwnerSession(){if(DirtyMetadata&&MetadataWritable&&CurrentProfile())Save();}
    bool CurrentProfile()const{return Preferences.IsValid()&&Preferences->GetLocalPlayer()&&Preferences->Directory()==Directory;}
    FString LibraryPath(unsigned Slot)const{return FPaths::Combine(Directory,FString::Printf(TEXT("CompassPresetLibrary.%u"),Slot));}
    std::optional<std::string> ReadLibrarySlot(unsigned Slot)const{
        if(Slot>1||!CurrentProfile())return std::nullopt;
        const FString Path=LibraryPath(Slot);auto& Files=IFileManager::Get();if(!Files.FileExists(*Path))return std::nullopt;
        const int64 Bytes=Files.FileSize(*Path);if(Bytes<=0||Bytes>int64(Compass::Storage::MaxBytes))return std::string();
        TArray<uint8> Data;if(!FFileHelper::LoadFileToArray(Data,*Path)||Data.Num()!=Bytes)return std::string();
        return std::string(reinterpret_cast<const char*>(Data.GetData()),Data.Num());
    }
    bool WriteLibrarySlot(unsigned Slot,std::string_view Blob){
        if(Slot>1||!LibraryWritable||!CurrentProfile()||Blob.empty()||Blob.size()>Compass::Storage::MaxBytes)return false;
        auto& Files=IFileManager::Get();if(!Files.MakeDirectory(*Directory,true))return false;
        const FString Path=LibraryPath(Slot),Temp=Path+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".part");
        auto& Platform=FPlatformFileManager::Get().GetPlatformFile();
        TUniquePtr<IFileHandle> File(Platform.OpenWrite(*Temp));if(!File)return false;
        const bool Written=File->Write(reinterpret_cast<const uint8*>(Blob.data()),int64(Blob.size()))&&File->Flush(true);File.Reset();
        return Written&&Files.Move(*Path,*Temp,true,false,false,true);
    }
    Compass::Result StoreLibrary(Compass::Presets::Library Candidate){
        if(!LibraryWritable||!CurrentProfile())return Compass::Result::Reject("Local preset journal protected or profile changed");
        const auto R=Compass::Presets::SaveJournal(Registry,Candidate,LibrarySlots,LibraryGeneration);
        if(!R){LibraryNote=Wide(R.Reason);return R;}
        LocalLibrary.emplace(MoveTemp(Candidate));++LibraryGeneration;LibraryNote.Reset();return R;
    }
    std::vector<Compass::Presets::Module> Modules(const FString& Key)const{
        if(LocalLibrary)if(const auto* Custom=LocalLibrary->Find(Narrow(Key)))return {*Custom};
        const auto I=PresetGroups.find(Key);return I==PresetGroups.end()?std::vector<Compass::Presets::Module>{}:I->second;
    }
    static Compass::Id CustomKey(){return "Local."+Narrow(FGuid::NewGuid().ToString(EGuidFormats::Digits));}
    FString PathFor(unsigned Slot)const{return FPaths::Combine(Directory,FString::Printf(TEXT("CompassAnnotations.%u"),Slot));}
    Compass::Result Save(){
        if(!MetadataWritable||!CurrentProfile())return Compass::Result::Reject("Annotation storage protected or profile changed");
        auto Result=Compass::Storage::Save(Slots,&Registry,Profile);
        if(Result){DirtyMetadata=false;MetadataNote.Reset();}else MetadataNote=Wide(Result.Reason);return Result;
    }
    void Context(){if(!Editing)return;auto C=Editing->CurrentContext();C.Capabilities=CurrentProfile()?Native.Capabilities():std::set<std::string>{};if(!CurrentProfile())C.ProfileId.clear();Editing->UpdateContext(MoveTemp(C));}
    Compass::Result Apply(const std::vector<Compass::Id>* Fields=nullptr){
        if(!Editing||!CurrentProfile())return Compass::Result::Reject("Local player changed; reopen settings");
        Context();auto Result=Fields?Editing->ApplySelected(Narrow(FGuid::NewGuid().ToString()),*Fields,"Field Manual"):Editing->Apply(Narrow(FGuid::NewGuid().ToString()),"Field Manual");
        if(!Result)return Compass::Result::Reject(Result.Reason);
        if(!StagedModules.empty()){
            auto Confirmed=StagedComparison;
            for(auto& Row:Confirmed.Rows)if(!Result.Effective.count(Row.Key))Row.Selected=false;
            Compass::Presets::Confirm(Profile,Registry,StagedModules,Confirmed,Result);
            // Remaining grouped drafts stay reviewable; no stale inferred baselines.
            StagedModules.clear();StagedComparison={};
        }
        DirtyMetadata=true;const auto Meta=Save();
        // Owner commit may succeed even if annotation storage is protected.
        // Never claim that a failed metadata write rolled back owner values.
        if(!Meta)return {true,"Native owners applied; annotation history not saved: "+Meta.Reason};
        if(!Result.Deferred.empty())return {true,"Saved request; restart or reload before effective readback changes."};
        return Compass::Result::Success();
    }
};
}

TSharedRef<FCompassManualServices> CreateCompassManualServices(TSharedRef<FWayfinderSession> Session,bool DeveloperPage)
{
    const auto State=MakeShared<FCompassOwnerSession>(*Session,DeveloperPage);
    const auto Services=MakeShared<FCompassManualServices>();
    Services->Registry=&State->Registry;Services->InitialDepth=State->Profile.View;
    Services->Read=[State](const Compass::Id& Id){
        FCompassFieldValue Out;if(!State->Editing)return Out;State->Context();const auto R=State->Editing->Current(Id);
        if(R.DefinitionPtr&&(R.Source!="Factory"||R.Effective))Out.Requested=R.Requested;
        if(R.Effective)Out.Effective=*R.Effective;if(R.Pending)Out.Pending=*R.Pending;
        Out.Available=R.Available;Out.Modified=R.Modified;Out.Protected=R.Locked;Out.HasInherited=State->Profile.InheritedBaseline.count(Id)!=0;Out.Pinned=std::find(State->Profile.Pins.begin(),State->Profile.Pins.end(),Id)!=State->Profile.Pins.end();
        Out.Restriction=Wide(R.Reason);Out.Source=Wide(R.Source);if(R.RestartPending)Out.Source+=TEXT(" · saved request and active value differ; restart pending");
        if(Id.rfind("Graphics.Hardware.",0)==0)Out.Help=State->Native.ActualTracingStatus();
        if(!State->MetadataNote.IsEmpty()){if(!Out.Help.IsEmpty())Out.Help+=TEXT("\n");Out.Help+=State->MetadataNote;}
        return Out;
    };
    Services->Edit=[State](const Compass::Id& Id,Compass::Value Value){if(!State->Editing)return Compass::Result::Reject("Registry unavailable");State->Context();State->StagedModules.clear();return State->Editing->Edit(Id,MoveTemp(Value));};
    Services->Apply=[State]{return State->Apply();};
    Services->PendingGroups=[State]{TArray<FCompassPendingGroup> Out;if(State->Editing)for(const auto& G:State->Editing->PendingGroups())Out.Add({G.Activation,G.Permission,List(G.Fields)});return Out;};
    Services->ApplyGroup=[State](const TArray<FString>& Fields){std::vector<Compass::Id> Ids;for(const auto& F:Fields)Ids.emplace_back(Narrow(F));return State->Apply(&Ids);};
    Services->Discard=[State]{if(!State->Editing)return Compass::Result::Reject("No draft");State->Editing->Discard();State->StagedModules.clear();return Compass::Result::Success();};
    Services->Undo=[State]{State->StagedModules.clear();return State->Editing&&State->Editing->Undo()?Compass::Result::Success():Compass::Result::Reject("No earlier draft edit");};
    Services->Redo=[State]{State->StagedModules.clear();return State->Editing&&State->Editing->Redo()?Compass::Result::Success():Compass::Result::Reject("No later draft edit");};
    Services->Reset=[State](const Compass::Id& Id){State->StagedModules.clear();return State->Editing?State->Editing->Reset(Id):Compass::Result::Reject("No active settings session");};
    Services->ResetInherited=[State](const Compass::Id& Id){State->StagedModules.clear();return State->Editing?State->Editing->Reset(Id,true):Compass::Result::Reject("No active settings session");};
    Services->PendingCount=[State]{return State->Editing?static_cast<int32>(State->Editing->Pending().size()):0;};
    Services->SetDepth=[State](Compass::Depth D){if(State->Editing){State->Editing->SetDepth(D);State->DirtyMetadata=true;State->Save();}};
    Services->Visit=[State](const Compass::Id& Id){if(State->Editing){State->Editing->View(Id);State->DirtyMetadata=true;}};
    Services->Search=[State](const FString& Term){if(!State->Editing)return std::vector<Compass::SearchHit>{};return State->Editing->Search(Narrow(Term),false);};
    Services->Pins=[State]{return List(State->Profile.Pins);};
    Services->Recent=[State]{return List(State->Profile.Viewed);};
    Services->History=[State]{TArray<FString> Out;for(const auto& H:State->Profile.History)Out.Add(Wide(H.Source)+FString::Printf(TEXT(" • revision %llu • %d edits"),static_cast<unsigned long long>(H.Revision),int32(H.After.size())));return Out;};
    Services->ClearLocalHistory=[State]{if(!State->Editing||!State->MetadataWritable)return Compass::Result::Reject("Annotation storage protected");State->Editing->ClearPrivateHistory();State->DirtyMetadata=true;return State->Save();};
    Services->RememberSearch=[State](const FString& Term){if(State->Editing&&State->MetadataWritable&&!Term.IsEmpty()){State->Editing->Search(Narrow(Term),true);State->DirtyMetadata=true;State->Save();}};
#if !UE_BUILD_SHIPPING
    if(DeveloperPage)Services->Inspect=[State](const FString& Query){TArray<FString> Out;if(!State->Editing||!State->CurrentProfile())return Out;State->Context();
        const auto View=Compass::Inspection::Inspect(State->Registry,*State->Editing,Narrow(Query.Left(160)),true,200);
        if(!View.Authorized)return Out;Out.Add(FString::Printf(TEXT("Revision %llu / %d matching definitions / %d pending"),static_cast<unsigned long long>(View.Revision),int32(View.Matching),int32(View.Pending)));
        for(const auto& R:View.Rows){FString L=Wide(R.Key)+TEXT(" / ")+Wide(R.Owner)+FString::Printf(TEXT(" / schema %u"),R.Schema);
            if(R.Requested)L+=TEXT("\nRequested: ")+ValueText(*R.Requested);
            if(R.Effective)L+=TEXT(" / effective: ")+ValueText(*R.Effective);
            if(R.Pending)L+=TEXT(" / pending: ")+ValueText(*R.Pending);
            L+=TEXT("\n")+Wide(R.Reason);if(R.MissingLocalization)L+=TEXT(" / missing localization");if(R.IncompleteHelp)L+=TEXT(" / incomplete help");
            Out.Add(MoveTemp(L));}return Out;};
#endif
    Services->PresetNotice=[State]{return State->LibraryNote;};
    Services->PresetLabels=[State]{
        TArray<FCompassPresetChoice> Out;
        for(const auto& P:State->PresetGroups)Out.Add({P.first,P.first,TEXT("Factory modules"),false});
        if(State->LocalLibrary)for(const auto& Id:State->LocalLibrary->All())if(const auto* M=State->LocalLibrary->Find(Id))
            Out.Add({Wide(Id),Wide(M->Label),FString::Printf(TEXT("%s / revision %llu / %d fields"),*PresetScope(M->Storage),static_cast<unsigned long long>(M->Revision),int32(M->Fields.size())),true});
        return Out;
    };
    Services->CaptureSources=[State]{
        TArray<FCompassPresetChoice> Out;
        for(const auto& P:State->CaptureModules)Out.Add({P.first,Wide(P.second.Label).Replace(TEXT(" defaults"),TEXT("")),
            FString::Printf(TEXT("%s / %d eligible fields"),*PresetScope(P.second.Storage),int32(P.second.Fields.size())),false});
        return Out;
    };
    Services->CaptureFields=[State](const FString& Key,bool Draft){
        TArray<FCompassPresetRow> Out;if(!State->Editing)return Out;
        const auto I=State->CaptureModules.find(Key);if(I==State->CaptureModules.end())return Out;State->Context();
        for(const auto& P:I->second.Fields){
            const auto* D=State->Registry.Find(P.first);if(!D)continue;
            const auto V=State->Editing->Current(P.first);
            const auto Chosen=Draft?V.Pending.value_or(V.Requested):V.Requested;
            const bool Allowed=V.Available&&!V.Locked&&V.Effective.has_value()&&bool(State->Registry.ValidateValue(P.first,Chosen));
            Out.Add({Wide(P.first),Wide(D->Label),ValueText(V.Requested),ValueText(Chosen),
                V.Locked?TEXT("Protected"):!V.Available?Wide(V.Reason):(FString(Draft&&V.Pending?TEXT("Staged value"):TEXT("Saved request"))+TEXT(" / ")+(Compass::IsPublicPortable(*D)?TEXT("portable"):TEXT("local only"))),Allowed});
        }return Out;
    };
    Services->SavePreset=[State](const FString& Key,const FString& Name,bool Draft,const TArray<FString>& Fields){
        if(!State->Editing||!State->LocalLibrary||Fields.Num()==0)return Compass::Result::Reject("Select fields to capture");
        const auto I=State->CaptureModules.find(Key);if(I==State->CaptureModules.end())return Compass::Result::Reject("Unknown module scope");
        State->Context();Compass::Presets::Module M;M.Key=State->CustomKey();M.Label=Narrow(Name.TrimStartAndEnd());M.Description="Manually selected local settings snapshot";M.Storage=I->second.Storage;
        for(const auto& F:Fields){const auto Id=Narrow(F);
            if(!I->second.Fields.count(Id))return Compass::Result::Reject("Field belongs to a different capture scope");
            const auto V=State->Editing->Current(Id);if(!V.Available||V.Locked||!V.Effective)return Compass::Result::Reject("Field is now unavailable or protected");
            const auto Chosen=Draft?V.Pending.value_or(V.Requested):V.Requested;
            M.Fields.emplace(Id,Chosen);
        }
        auto Candidate=*State->LocalLibrary;const auto R=Candidate.Save(M);if(!R)return R;
        return State->StoreLibrary(MoveTemp(Candidate));
    };
    Services->RenameDuplicatePreset=[State](const FString& Key,const FString& Name,bool Duplicate){
        if(!State->LocalLibrary)return Compass::Result::Reject("Local library not available");
        auto Candidate=*State->LocalLibrary;const auto R=Duplicate?Candidate.Duplicate(Narrow(Key),State->CustomKey(),Narrow(Name.TrimStartAndEnd())):Candidate.Rename(Narrow(Key),Narrow(Name.TrimStartAndEnd()));
        return R?State->StoreLibrary(MoveTemp(Candidate)):R;
    };
    Services->RetirePreset=[State](const FString& Key){
        if(!State->LocalLibrary)return Compass::Result::Reject("Local library not available");
        auto Candidate=*State->LocalLibrary;const auto R=Candidate.Remove(Narrow(Key));
        return R?State->StoreLibrary(MoveTemp(Candidate)):R;
    };
    Services->PreviewPreset=[State](const FString& Key,bool Keep){
        TArray<FCompassPresetRow> Out;if(!State->Editing)return Out;State->Context();
        const auto Modules=State->Modules(Key);if(Modules.empty())return Out;
        Compass::Presets::Selection S;S.KeepOverrides=Keep;const auto C=Compass::Presets::Compare(State->Registry,*State->Editing,Modules,S);
        for(const auto& P:C.Rows){const auto* D=State->Registry.Find(P.Key);if(!D)continue;
            Out.Add({Wide(P.Key),Wide(D->Label),ValueText(P.Before),ValueText(P.After),Wide(P.Reason),!P.Protected&&!P.Conflicted&&!P.Unavailable&&!Compass::SameValue(P.Before,P.After)});}return Out;
    };
    Services->StagePreset=[State](const FString& Key,bool Keep,const TArray<FString>& Fields){
        if(!State->Editing||Fields.Num()==0)return Compass::Result::Reject("Choose at least one changed field");
        State->Context();const auto Modules=State->Modules(Key);if(Modules.empty())return Compass::Result::Reject("Unknown module");
        Compass::Presets::Selection S;S.KeepOverrides=Keep;for(const auto& F:Fields)S.Fields.insert(Narrow(F));
        const auto C=Compass::Presets::Compare(State->Registry,*State->Editing,Modules,S);
        if(std::none_of(C.Rows.begin(),C.Rows.end(),[](const auto& Row){return Row.Selected&&!Row.Protected&&!Row.Unavailable&&!Row.Conflicted&&!Compass::SameValue(Row.Before,Row.After);}))
            return Compass::Result::Reject("No selected changes remain admitted; review the module again");
        const auto R=Compass::Presets::Stage(*State->Editing,C);
        if(R){State->StagedModules=Modules;State->StagedComparison=C;}return R;
    };
    Services->ExportPreset=[State](const FString& Key)->FString{
        if(!State->LocalLibrary)return {};
        const auto* M=State->LocalLibrary->Find(Narrow(Key));if(!M)return {};
        const auto Encoded=Compass::Presets::Export(State->Registry,*M);
        return Encoded?Wide(*Encoded):FString();
    };
    Services->ReviewImport=[State](const FString& Text){
        FCompassPresetTransfer Out;State->Imported.reset();State->ReviewedImport.Reset();
        // Normalize Windows paste line endings only, preserving the checksummed payload.
        const FString Input=Text.Replace(TEXT("\r\n"),TEXT("\n"));
        auto Imported=Compass::Presets::Import(State->Registry,Narrow(Input));
        if(!Imported||Imported->Value.Fields.empty()){Out.Message=TEXT("Import rejected: invalid manifest or no admitted portable fields.");return Out;}
        for(const auto& P:Imported->Value.Fields){const auto* D=State->Registry.Find(P.first);if(D)Out.Rows.Add(Wide(D->Label)+TEXT(" = ")+ValueText(P.second));}
        for(const auto& Notice:Imported->Notices)Out.Rows.Add(Wide(Notice));
        Out.Message=Wide(Imported->Value.Label)+FString::Printf(TEXT(" / %d admitted / %d excluded. Save a new local copy; no settings are applied."),int32(Imported->Value.Fields.size()),int32(Imported->Quarantine.size()));
        Out.Ready=true;State->Imported.emplace(MoveTemp(*Imported));State->ReviewedImport=Text;return Out;
    };
    Services->ConfirmImport=[State](const FString& Text){
        if(!State->Imported||State->ReviewedImport!=Text||!State->LocalLibrary)return Compass::Result::Reject("Review this exact manifest before importing");
        auto M=State->Imported->Value;M.Key=State->CustomKey();M.Revision=1;
        auto Candidate=*State->LocalLibrary;const auto R=Candidate.Save(M);if(!R)return R;
        const auto Stored=State->StoreLibrary(MoveTemp(Candidate));if(Stored){State->Imported.reset();State->ReviewedImport.Reset();}return Stored;
    };
    Services->TogglePin=[State](const Compass::Id& Id){
        if(!State->Editing||!State->MetadataWritable)return Compass::Result::Reject("Annotation storage protected");
        const auto Old=State->Profile.Pins;auto R=State->Editing->Pin(Id,std::find(Old.begin(),Old.end(),Id)==Old.end());
        if(!R)return R;State->DirtyMetadata=true;const auto Stored=State->Save();if(!Stored)State->Profile.Pins=Old;return Stored;
    };
    Services->ToggleProtect=[State](const Compass::Id& Id){
        if(!State->Editing||!State->MetadataWritable)return Compass::Result::Reject("Annotation storage protected");
        const auto Old=State->Profile.Locks;auto R=State->Editing->Lock(Id,!Old.count(Id));if(!R)return R;
        State->DirtyMetadata=true;const auto Stored=State->Save();if(!Stored)State->Profile.Locks=Old;return Stored;
    };
    Services->Compare=[State](const Compass::Id& Id,bool Begin){
        if(!Begin)return State->Native.EndCompare();
        if(!State->Editing||!State->CurrentProfile())return Compass::Result::Reject("Local settings session changed");
        State->Context();const auto Value=State->Editing->Current(Id);
        if(!Value.DefinitionPtr||!Value.DefinitionPtr->Previewable||!Value.Pending)return Compass::Result::Reject("Stage a supported walking-lens setting before comparing");
        return State->Native.BeginCompare(Id,*Value.Pending);
    };
    Services->CompareActive=[State]{return State->Native.IsComparing();};
    return Services;
}
