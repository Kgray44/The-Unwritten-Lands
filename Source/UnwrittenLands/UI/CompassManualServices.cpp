#include "CompassManual.h"
#include "WayfinderMenu.h"
#include "../Compass/Persistence.h"
#include "../Compass/Presets.h"
#include "../Compass/PresetJournal.h"
#include "../Compass/ProfileLibrary.h"
#include "../Compass/PersonalExchange.h"
#include "../Compass/Inspector.h"
#include "../CompassNative/NativeSettings.h"
#include "Engine/LocalPlayer.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <memory>
#include <iterator>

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
    Compass::Storage::Slots LibrarySlots,ProfileSlots;
    std::optional<Compass::LocalProfiles::Library> ProfileLibrary;
    std::uint64_t ProfileGeneration=0;
    bool ProfileWritable=true;
    FString ProfileNote;
    std::uint64_t LibraryGeneration=0;
    bool LibraryWritable=true;
    FString LibraryNote;
    std::vector<Compass::Presets::Module> StagedModules;
    Compass::Presets::Comparison StagedComparison;
    std::optional<Compass::Presets::Imported> Imported;
    FString ReviewedImport,ReviewedRestore,ReviewedProfile;
    struct FProfileDifference { Compass::Value Requested,Effective,Target; };
    std::map<Compass::Id,FProfileDifference> ComparedProfileValues;
    std::uint64_t ReviewedProfileGeneration=0,ReviewedProfileRevision=0;
    Compass::Values ReviewedCaptureValues,ReviewedExportValues;
    bool ReviewedCaptureDraft=false;
    FString ReviewedProfileExport,ReviewedProfileImport;
    std::uint64_t ReviewedExportGeneration=0,ReviewedExportRevision=0;
    std::optional<Compass::PersonalExchange::Imported> ImportedProfile;
    std::optional<CompassNative::FBindingProposal> ReviewedBinding;
    Compass::Id ReviewedBindingId;FKey ReviewedPhysical;
    std::uint64_t ReviewedBindingRevision=0;
    std::string ReviewedBindingProfile,ReviewedBindingWorld;
    bool RestoreOption=false;
    std::optional<Compass::Session::RestorePlan> RestorePlan;

    bool MetadataWritable=true,DirtyMetadata=false;
    std::uint64_t MetadataGeneration=0;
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
        ProfileSlots.Read=[this](unsigned Slot){return ReadLocalSlot(Slot,TEXT("CompassProfileLibrary"));};
        ProfileSlots.WriteDurable=[this](unsigned Slot,std::string_view Blob){return ProfileWritable&&WriteLocalSlot(Slot,Blob,TEXT("CompassProfileLibrary"));};
        auto ProfileRecovery=Compass::LocalProfiles::Recover(ProfileSlots,Registry,Profile.Key);
        if(ProfileRecovery.Data&&!ProfileRecovery.Ambiguous){ProfileGeneration=ProfileRecovery.Data->Generation;ProfileLibrary.emplace(MoveTemp(ProfileRecovery.Data->Data));}
        else ProfileLibrary.emplace(Registry,Profile.Key);
        if(ProfileRecovery.InvalidSlot||ProfileRecovery.Ambiguous){ProfileWritable=false;ProfileNote=TEXT("Profile archive storage needs recovery. Valid records remain readable; damaged originals will not be overwritten.");}
        const auto Recovery=Compass::Storage::Recover(Slots,&Registry,Profile.Key,Profile.Storage);
        if(Recovery.Data&&!Recovery.Ambiguous){Profile=Recovery.Data->Record;MetadataGeneration=Recovery.Data->Generation;}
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
    FString LocalSlotPath(unsigned Slot,const TCHAR* Name)const{return FPaths::Combine(Directory,FString::Printf(TEXT("%s.%u"),Name,Slot));}
    std::optional<std::string> ReadLibrarySlot(unsigned Slot)const{return ReadLocalSlot(Slot,TEXT("CompassPresetLibrary"));}
    std::optional<std::string> ReadLocalSlot(unsigned Slot,const TCHAR* Name)const{
        if(Slot>1||!CurrentProfile())return std::nullopt;
        const FString Path=LocalSlotPath(Slot,Name);auto& Files=IFileManager::Get();if(!Files.FileExists(*Path))return std::nullopt;
        const int64 Bytes=Files.FileSize(*Path);if(Bytes<=0||Bytes>int64(Compass::Storage::MaxBytes))return std::string();
        TArray<uint8> Data;if(!FFileHelper::LoadFileToArray(Data,*Path)||Data.Num()!=Bytes)return std::string();
        return std::string(reinterpret_cast<const char*>(Data.GetData()),Data.Num());
    }
    bool WriteLibrarySlot(unsigned Slot,std::string_view Blob){return LibraryWritable&&WriteLocalSlot(Slot,Blob,TEXT("CompassPresetLibrary"));}
    bool WriteLocalSlot(unsigned Slot,std::string_view Blob,const TCHAR* Name){
        if(Slot>1||!CurrentProfile()||Blob.empty()||Blob.size()>Compass::Storage::MaxBytes)return false;
        auto& Files=IFileManager::Get();if(!Files.MakeDirectory(*Directory,true))return false;
        const FString Path=LocalSlotPath(Slot,Name),Temp=Path+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".part");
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
    Compass::Result StoreProfiles(Compass::LocalProfiles::Library Candidate){
        if(!ProfileWritable||!CurrentProfile())return Compass::Result::Reject("Profile archive protected or local player changed");
        const auto R=Compass::LocalProfiles::Save(ProfileSlots,Registry,Candidate,ProfileGeneration);
        if(!R){ProfileNote=Wide(R.Reason);return R;}
        ProfileLibrary.emplace(MoveTemp(Candidate));++ProfileGeneration;ProfileNote.Reset();return R;
    }
    static bool CanArchive(const Compass::Definition& D){return D.Storage==Compass::Scope::LocalPlayer&&D.Permission==Compass::Authority::Personal&&D.Classification==Compass::Privacy::Ordinary&&!D.Experimental&&D.Type!=Compass::Kind::Binding&&D.Activation==Compass::Timing::Immediate;}
    Compass::Result ReviewedProfileChanges(const FString& Key,const TArray<FString>& Fields,Compass::Values& Changes){
        if(!ProfileLibrary||!Editing||!CurrentProfile()||Fields.Num()==0||ReviewedProfile!=Key||ReviewedProfileGeneration!=ProfileGeneration)
            return Compass::Result::Reject("Choose fresh reviewed changes from this local archive");
        const auto* A=ProfileLibrary->Find(Narrow(Key));if(!A||A->Personal.Storage!=Compass::Scope::LocalPlayer||A->Personal.Revision!=ReviewedProfileRevision)
            return Compass::Result::Reject("Archive revision changed; refresh comparison");
        Context();std::set<Compass::Id> Selected;
        for(const auto& F:Fields){const auto Id=Narrow(F);const auto* D=Registry.Find(Id);const auto I=A->Personal.Overrides.find(Id);
            if(!Selected.insert(Id).second||!D||!CanArchive(*D)||I==A->Personal.Overrides.end())return Compass::Result::Reject("Archive field unavailable or repeated");
            const auto V=Editing->Current(Id);const auto Compared=ComparedProfileValues.find(Id);
            if(!V.Available||!V.Effective||V.Locked||V.Pending||Compared==ComparedProfileValues.end()||
                !Compass::SameValue(Compared->second.Requested,V.Requested)||!Compass::SameValue(Compared->second.Effective,*V.Effective)||
                !Compass::SameValue(Compared->second.Target,I->second))return Compass::Result::Reject("Reviewed owner readback changed or field protected; refresh comparison");
            if(!Compass::SameValue(V.Requested,I->second))Changes.emplace(Id,I->second);
        }
        return Changes.empty()?Compass::Result::Reject("No reviewed changes remain"):Compass::Result::Success();
    }
    static Compass::Id NewProfileKey(){return "Snapshot_"+Narrow(FGuid::NewGuid().ToString(EGuidFormats::Digits));}
    std::vector<Compass::Presets::Module> Modules(const FString& Key)const{
        if(LocalLibrary)if(const auto* Custom=LocalLibrary->Find(Narrow(Key)))return {*Custom};
        const auto I=PresetGroups.find(Key);return I==PresetGroups.end()?std::vector<Compass::Presets::Module>{}:I->second;
    }
    static Compass::Id CustomKey(){return "Local."+Narrow(FGuid::NewGuid().ToString(EGuidFormats::Digits));}
    FString PathFor(unsigned Slot)const{return FPaths::Combine(Directory,FString::Printf(TEXT("CompassAnnotations.%u"),Slot));}
    Compass::Result Save(){
        if(!MetadataWritable||!CurrentProfile())return Compass::Result::Reject("Annotation storage protected or profile changed");
        auto Result=Compass::Storage::Save(Slots,&Registry,Profile,MetadataGeneration);
        if(Result){++MetadataGeneration;DirtyMetadata=false;MetadataNote.Reset();}else MetadataNote=Wide(Result.Reason);return Result;
    }
    void Context(){if(!Editing)return;auto C=Editing->CurrentContext();C.Capabilities=CurrentProfile()?Native.Capabilities():std::set<std::string>{};if(!CurrentProfile())C.ProfileId.clear();Editing->UpdateContext(MoveTemp(C));}
    Compass::Result Apply(const std::vector<Compass::Id>* Fields=nullptr,const std::string& Source="Field Manual"){
        if(!Editing||!CurrentProfile())return Compass::Result::Reject("Local player changed; reopen settings");
        Context();auto Result=Fields?Editing->ApplySelected(Narrow(FGuid::NewGuid().ToString()),*Fields,Source):Editing->Apply(Narrow(FGuid::NewGuid().ToString()),Source);
        if(!Result)return Compass::Result::Reject(Result.Reason+(Result.RecoveryRequired?" Native owner rollback needs recovery; further edits are blocked.":""));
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
        if(!Result.RestartRequired.empty())return {true,"Saved request; restart or reload before effective readback changes."};
        if(!Result.Deferred.empty())return {true,"Saved request; inactive under current native owner conditions. Review actual status."};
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
    // Binding capture is a read-only owner review until the player explicitly
    // stages the described one-key change or reciprocal two-key swap.
    Services->CancelBinding=[State]{State->ReviewedBinding.reset();State->ReviewedBindingId.clear();State->ReviewedPhysical=FKey();};
    Services->ReviewBinding=[State](const Compass::Id& Id,FKey Physical){
        FCompassBindingView View;State->ReviewedBinding.reset();State->ReviewedBindingId.clear();State->ReviewedPhysical=FKey();
        if(!State->Editing||!State->CurrentProfile()){View.Message=TEXT("No active local settings session.");return View;}
        State->Context();
        for(const auto& P:State->Editing->Pending())if(const auto* D=State->Registry.Find(P.first);D&&D->Type==Compass::Kind::Binding){View.Message=TEXT("Apply or discard the existing keybinding draft first.");return View;}
        CompassNative::FBindingProposal Proposal;
        const auto Result=State->Native.ReviewBinding(Id,Physical,Proposal);
        if(!Result){View.Message=Wide(Result.Reason);return View;}
        if(Proposal.After.empty()){View.NoChange=true;View.Message=Proposal.Summary;return View;}
        for(const auto& P:Proposal.After){const auto Reading=State->Editing->Current(P.first);if(!Reading.Available||Reading.Locked){View.Message=TEXT("A reviewed action is protected or unavailable.");return View;}}
        State->ReviewedBinding.emplace(MoveTemp(Proposal));State->ReviewedBindingId=Id;State->ReviewedPhysical=Physical;State->ReviewedBindingRevision=State->Profile.Revision;
        State->ReviewedBindingProfile=State->Editing->CurrentContext().ProfileId;State->ReviewedBindingWorld=State->Editing->CurrentContext().WorldId;
        View.Ready=true;View.Summary=State->ReviewedBinding->Summary;View.Message=State->ReviewedBinding->After.size()==2?TEXT("This key belongs to another action. Both changes are listed below; neither has been written."):TEXT("Review the exact action and key. Nothing has been written.");return View;
    };
    Services->StageBinding=[State]{
        if(!State->Editing||!State->CurrentProfile()||!State->ReviewedBinding)return Compass::Result::Reject("Capture a key again before staging.");
        State->Context();auto Prior=MoveTemp(*State->ReviewedBinding);State->ReviewedBinding.reset();
        if(State->Profile.Revision!=State->ReviewedBindingRevision||State->Editing->CurrentContext().ProfileId!=State->ReviewedBindingProfile||State->Editing->CurrentContext().WorldId!=State->ReviewedBindingWorld)return Compass::Result::Reject("The local settings owner changed. Capture again.");
        for(const auto& P:State->Editing->Pending())if(const auto* D=State->Registry.Find(P.first);D&&D->Type==Compass::Kind::Binding)return Compass::Result::Reject("Another keybinding draft appeared. Capture again.");
        CompassNative::FBindingProposal Fresh;const auto Reviewed=State->Native.ReviewBinding(State->ReviewedBindingId,State->ReviewedPhysical,Fresh);
        const auto Same=[](const Compass::Values& A,const Compass::Values& B){if(A.size()!=B.size())return false;for(const auto& P:A){const auto I=B.find(P.first);if(I==B.end()||!Compass::SameValue(P.second,I->second))return false;}return true;};
        if(!Reviewed||!Prior.Controller.IsValid()||!Prior.World.IsValid()||Fresh.Controller.Get()!=Prior.Controller.Get()||Fresh.World.Get()!=Prior.World.Get()||!Same(Prior.Before,Fresh.Before)||!Same(Prior.After,Fresh.After))return Compass::Result::Reject("The live keymap changed after review. Nothing was staged; capture again.");
        for(const auto& P:Fresh.After){const auto Reading=State->Editing->Current(P.first);if(!Reading.Available||Reading.Locked)return Compass::Result::Reject("A reviewed binding became protected or unavailable.");}
        State->StagedModules.clear();return State->Editing->EditMany(Fresh.After);
    };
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
    Services->ProfileNotice=[State]{return State->ProfileNote;};
    Services->ProfileChoices=[State]{TArray<FCompassPresetChoice> Out;
        if(State->ProfileLibrary)for(const auto& Item:State->ProfileLibrary->All())if(Item.second.Personal.Storage==Compass::Scope::LocalPlayer)Out.Add({Wide(Item.first),Wide(Item.second.Personal.Label),
            FString::Printf(TEXT("%d recorded personal fields"),int32(Item.second.Personal.Overrides.size())),true});
        return Out;
    };
    Services->ProfileCaptureFields=[State](bool Draft){
        TArray<FCompassPresetRow> Out;State->ReviewedCaptureValues.clear();State->ReviewedCaptureDraft=Draft;
        if(!State->Editing||!State->CurrentProfile())return Out;State->Context();
        for(const auto& P:State->Registry.All()){
            const auto& D=P.second;if(!State->CanArchive(D))continue;const auto C=State->Editing->Current(D.Id);
            const auto Chosen=Draft?C.Pending.value_or(C.Requested):C.Requested;
            const bool Allowed=C.Available&&C.Effective.has_value()&&bool(State->Registry.ValidateValue(D.Id,Chosen));
            if(Allowed)State->ReviewedCaptureValues.emplace(D.Id,Chosen);
            Out.Add({Wide(D.Id),Wide(D.Label),ValueText(C.Requested),ValueText(Chosen),Allowed?TEXT("Personal snapshot only"):Wide(C.Reason),Allowed});
        }return Out;
    };
    Services->SaveProfileSnapshot=[State](const FString& Name,bool Draft,const TArray<FString>& Fields){
        if(!State->ProfileLibrary||!State->Editing||!State->CurrentProfile()||Fields.Num()==0||State->ReviewedCaptureDraft!=Draft)return Compass::Result::Reject("Choose freshly reviewed personal fields to archive");
        Compass::LocalProfiles::Record Record;auto& P=Record.Personal;
        P.Key=State->NewProfileKey();P.Label=Narrow(Name.TrimStartAndEnd());P.Storage=Compass::Scope::LocalPlayer;P.View=State->Profile.View;
        State->Context();
        for(const auto& F:Fields){const auto Id=Narrow(F);const auto* D=State->Registry.Find(Id);if(!D||!State->CanArchive(*D))return Compass::Result::Reject("Field is not eligible for a personal archive");
            const auto V=State->Editing->Current(Id);if(!V.Available||!V.Effective)return Compass::Result::Reject("Field readback is unavailable; review again");
            const auto Chosen=Draft?V.Pending.value_or(V.Requested):V.Requested;const auto Reviewed=State->ReviewedCaptureValues.find(Id);
            if(Reviewed==State->ReviewedCaptureValues.end()||!Compass::SameValue(Reviewed->second,Chosen)||!P.Overrides.emplace(Id,Chosen).second)
                return Compass::Result::Reject("Capture values changed or repeated; review again");}
        // Captured settings are an exact reviewed snapshot. Exclude consent,
        // device/display/input-device calibration, private history and unknowns.
        auto Candidate=*State->ProfileLibrary;const auto R=Candidate.AddExisting(MoveTemp(Record));return R?State->StoreProfiles(MoveTemp(Candidate)):R;
    };
    Services->RenameDuplicateProfile=[State](const FString& Key,const FString& Name,bool Duplicate){
        if(!State->ProfileLibrary)return Compass::Result::Reject("Profile archive unavailable");
        const auto* Existing=State->ProfileLibrary->Find(Narrow(Key));if(!Existing||Existing->Personal.Storage!=Compass::Scope::LocalPlayer)return Compass::Result::Reject("Unknown local-player archive");
        auto Candidate=*State->ProfileLibrary;Compass::LocalProfiles::DuplicateOptions Options;Options.CopyQuarantine=false;
        const auto R=Duplicate?Candidate.Duplicate(Narrow(Key),State->NewProfileKey(),Narrow(Name.TrimStartAndEnd()),Options):Candidate.Rename(Narrow(Key),Narrow(Name.TrimStartAndEnd()),Candidate.GenerationRevision());
        return R?State->StoreProfiles(MoveTemp(Candidate)):R;
    };
    Services->CompareProfiles=[State](const FString& Key,const FString& Other){
        TArray<FCompassPresetRow> Out;State->ComparedProfileValues.clear();State->ReviewedProfile.Reset();if(!State->ProfileLibrary||!State->Editing||!State->CurrentProfile())return Out;
        const auto* A=State->ProfileLibrary->Find(Narrow(Key));if(!A||A->Personal.Storage!=Compass::Scope::LocalPlayer)return Out;
        const bool Live=Other.IsEmpty();const auto* B=Live?nullptr:State->ProfileLibrary->Find(Narrow(Other));if(!Live&&(!B||B->Personal.Storage!=Compass::Scope::LocalPlayer))return Out;State->Context();
        // Archive values are observations, not default-filled active profiles.
        // Missing fields are not recorded; never infer a factory value.
        std::set<Compass::Id> Ids;for(const auto& P:A->Personal.Overrides)Ids.insert(P.first);if(B)for(const auto& P:B->Personal.Overrides)Ids.insert(P.first);
        for(const auto& Id:Ids){const auto* D=State->Registry.Find(Id);if(!D||!State->CanArchive(*D))continue;
            const auto i=A->Personal.Overrides.find(Id);const auto Target=i==A->Personal.Overrides.end()?std::optional<Compass::Value>{}:std::optional<Compass::Value>{i->second};
            std::optional<Compass::Value> Current,Effective;bool CanStage=false;FString Reason;
            if(Live){const auto C=State->Editing->Current(Id);if(C.Available&&C.Effective){Current=C.Requested;Effective=C.Effective;}
                CanStage=Current&&Target&&!C.Locked&&!C.Pending&&!Compass::SameValue(*Current,*Target);
                if(C.Locked)Reason=TEXT("Protected");else if(C.Pending)Reason=TEXT("Existing draft; review it first");else if(!Current)Reason=TEXT("Actual owner readback unavailable");}
            else{const auto j=B->Personal.Overrides.find(Id);if(j!=B->Personal.Overrides.end())Current=j->second;}
            if(Current&&Target&&Compass::SameValue(*Current,*Target))Reason=TEXT("Matches");
            if(!Target||!Current)Reason=TEXT("Not recorded on one side");
            if(CanStage)State->ComparedProfileValues.emplace(Id,FCompassOwnerSession::FProfileDifference{*Current,*Effective,*Target});
            Out.Add({Wide(Id),Wide(D->Label),Current?ValueText(*Current):TEXT("Not recorded"),Target?ValueText(*Target):TEXT("Not recorded"),Reason,CanStage});
        }if(Live){State->ReviewedProfile=Key;State->ReviewedProfileGeneration=State->ProfileGeneration;State->ReviewedProfileRevision=A->Personal.Revision;}return Out;
    };
    Services->StageProfileFields=[State](const FString& Key,const TArray<FString>& Fields){
        Compass::Values Changes;const auto Checked=State->ReviewedProfileChanges(Key,Fields,Changes);if(!Checked)return Checked;
        const auto R=State->Editing->EditMany(Changes);if(R){State->StagedModules.clear();State->StagedComparison={};}return R;
    };
    Services->ApplyProfileFields=[State](const FString& Key,const TArray<FString>& Fields){
        if(!State->Editing||State->Editing->Dirty())return Compass::Result::Reject("Finish or discard the other pending edits before a reviewed personal restore");
        if(!State->MetadataWritable)return Compass::Result::Reject("Personal change journal is protected; direct archive restore unavailable");
        Compass::Values Changes;const auto Checked=State->ReviewedProfileChanges(Key,Fields,Changes);if(!Checked)return Checked;
        const auto* Archive=State->ProfileLibrary->Find(Narrow(Key));
        const auto Staged=State->Editing->EditMany(Changes);if(!Staged)return Staged;
        State->StagedModules.clear();State->StagedComparison={};
        // Existing multi-owner transaction supplies atomic validation, readback,
        // reverse rollback and journal history; this does NOT change owner identity.
        const auto Source=Archive->Personal.Label.size()<=96?"Personal archive: "+Archive->Personal.Label:"Personal archive restore";
        const auto R=State->Apply(nullptr,Source);
        if(!R)return Compass::Result::Reject(R.Reason+" Reviewed draft remains; inspect before retry.");State->ReviewedProfile.Reset();State->ComparedProfileValues.clear();
        return R.Reason.empty()?Compass::Result{true,"Reviewed values applied to the current local player. Archive stays a snapshot; prior values are in the change journal."}:R;
    };
    Services->ReviewProfileExport=[State](const FString& Key){
        TArray<FCompassPresetRow> Out;State->ReviewedExportValues.clear();State->ReviewedProfileExport.Reset();
        if(!State->CurrentProfile()||!State->ProfileLibrary)return Out;
        const auto* Record=State->ProfileLibrary->Find(Narrow(Key));if(!Record||Record->Personal.Storage!=Compass::Scope::LocalPlayer)return Out;
        for(const auto& V:Record->Personal.Overrides){const auto* D=State->Registry.Find(V.first);
            const bool Allowed=D&&Compass::PersonalExchange::Eligible(*D)&&bool(State->Registry.ValidateValue(V.first,V.second));
            if(Allowed)State->ReviewedExportValues.emplace(V.first,V.second);
            Out.Add({Wide(V.first),D?Wide(D->Label):Wide(V.first),TEXT("Recorded"),Allowed?ValueText(V.second):TEXT("Excluded"),
                Allowed?TEXT("Portable personal value only"):TEXT("Not eligible for personal exchange"),Allowed});}
        State->ReviewedProfileExport=Key;State->ReviewedExportGeneration=State->ProfileGeneration;State->ReviewedExportRevision=Record->Personal.Revision;
        return Out;
    };
    Services->ExportProfile=[State](const FString& Key,const TArray<FString>& Fields,FString& Text){
        Text.Reset();if(!State->CurrentProfile()||!State->ProfileLibrary||Key!=State->ReviewedProfileExport||State->ProfileGeneration!=State->ReviewedExportGeneration)
            return Compass::Result::Reject("Review the same archive before export");
        const auto* Record=State->ProfileLibrary->Find(Narrow(Key));if(!Record||Record->Personal.Revision!=State->ReviewedExportRevision)return Compass::Result::Reject("Archive revision changed");
        std::vector<Compass::Id> Selected;
        for(const auto& F:Fields){const auto Id=Narrow(F);const auto Before=State->ReviewedExportValues.find(Id);const auto Now=Record->Personal.Overrides.find(Id);
            if(Before==State->ReviewedExportValues.end()||Now==Record->Personal.Overrides.end()||!Compass::SameValue(Before->second,Now->second))return Compass::Result::Reject("Export selection changed; review again");
            Selected.push_back(Id);}
        const auto Encoded=Compass::PersonalExchange::Export(State->Registry,*Record,Selected);if(!Encoded)return Compass::Result::Reject("No valid portable personal fields selected");
        Text=Wide(*Encoded);return Compass::Result::Success();
    };
    Services->ReviewProfileImport=[State](const FString& Text){
        FCompassProfileTransfer Out;State->ImportedProfile.reset();State->ReviewedProfileImport.Reset();
        if(!State->CurrentProfile()||!State->ProfileLibrary||!State->ProfileWritable||Text.Len()>int32(Compass::PersonalExchange::MaxInputBytes)){
            Out.Message=TEXT("Archive protected or manifest exceeds the bounded size.");return Out;}
        auto Parsed=Compass::PersonalExchange::Import(State->Registry,Narrow(Text));if(!Parsed){Out.Message=TEXT("Invalid personal manifest, scope, value, unit, version or checksum. Nothing imported.");return Out;}
        for(const auto& V:Parsed->Fields){const auto* D=State->Registry.Find(V.first);
            Out.Fields.Add({Wide(V.first),Wide(D->Label),TEXT("New local archive"),ValueText(V.second),TEXT("Not applied; review and choose"),true});}
        for(const auto& Id:Parsed->Quarantined)Out.Notices.Add(TEXT("Unknown field excluded: ")+Wide(Id));
        Out.Ready=!Parsed->Fields.empty();Out.Message=Out.Ready?TEXT("Choose supported values and name a new local archive. Unknown values are not retained; the actual owner is unchanged."):TEXT("No supported personal fields found. Nothing imported.");
        State->ImportedProfile=MoveTemp(Parsed);State->ReviewedProfileImport=Text;return Out;
    };
    Services->ConfirmProfileImport=[State](const FString& Text,const FString& Name,const TArray<FString>& Fields){
        if(!State->ProfileLibrary||!State->ImportedProfile||Text!=State->ReviewedProfileImport||!State->CurrentProfile()||!State->ProfileWritable)
            return Compass::Result::Reject("Review this exact personal manifest again");
        std::vector<Compass::Id> Selected;for(const auto& F:Fields)Selected.push_back(Narrow(F));
        const auto Parsed=Compass::PersonalExchange::Import(State->Registry,Narrow(Text));
        if(!Parsed||Parsed->Fields!=State->ImportedProfile->Fields||Parsed->Quarantined!=State->ImportedProfile->Quarantined)
            return Compass::Result::Reject("Manifest review changed; nothing imported");
        auto Record=Compass::PersonalExchange::ArchiveCopy(State->Registry,*Parsed,State->NewProfileKey(),Narrow(Name.TrimStartAndEnd()),Selected);
        if(!Record)return Compass::Result::Reject("Choose eligible fields and a new archive name");
        auto Candidate=*State->ProfileLibrary;const auto Added=Candidate.AddExisting(MoveTemp(*Record));
        const auto R=Added?State->StoreProfiles(MoveTemp(Candidate)):Added;
        if(R){State->ImportedProfile.reset();State->ReviewedProfileImport.Reset();}return R;
    };
    Services->PinGroupNames=[State]{TArray<FString> Out;for(const auto& G:State->Profile.PinGroups)Out.Add(Wide(G.first));return Out;};
    Services->PinGroupFields=[State](const FString& Name){const auto I=State->Profile.PinGroups.find(Narrow(Name));return I==State->Profile.PinGroups.end()?TArray<FString>{}:List(I->second);};
    Services->SaveCategoryPins=[State](const FString& Category,const FString& Name){
        if(!State->Editing||!State->MetadataWritable)return Compass::Result::Reject("Annotation storage protected");
        std::vector<Compass::Id> Fields;for(const auto& Id:State->Profile.Pins){const auto* D=State->Registry.Find(Id);if(D&&Wide(D->Category)==Category)Fields.push_back(Id);}
        const auto Old=State->Profile.PinGroups;const auto R=State->Editing->SetPinGroup(Narrow(Name),Fields);if(!R)return R;
        State->DirtyMetadata=true;const auto Stored=State->Save();if(!Stored)State->Profile.PinGroups=Old;return Stored;
    };
    Services->MovePin=[State](const Compass::Id& Id,int32 Direction){
        if(!State->Editing||!State->MetadataWritable||FMath::Abs(Direction)!=1)return Compass::Result::Reject("Bookmark order unavailable");
        const auto Old=State->Profile.Pins;auto Order=Old;const auto I=std::find(Order.begin(),Order.end(),Id);
        if(I==Order.end())return Compass::Result::Reject("Bookmark no longer exists");
        const auto Offset=std::distance(Order.begin(),I),Target=Offset+Direction;
        if(Target<0||Target>=static_cast<std::ptrdiff_t>(Order.size()))return Compass::Result::Reject("Bookmark already at the end");
        std::iter_swap(I,Order.begin()+Target);const auto R=State->Editing->OrderPins(Order);if(!R)return R;
        State->DirtyMetadata=true;const auto Stored=State->Save();if(!Stored)State->Profile.Pins=Old;return Stored;
    };
    Services->RemovePinGroup=[State](const FString& Name){
        if(!State->Editing||!State->MetadataWritable)return Compass::Result::Reject("Annotation storage protected");
        const auto Old=State->Profile.PinGroups;const auto R=State->Editing->RemovePinGroup(Narrow(Name));if(!R)return R;
        State->DirtyMetadata=true;const auto Stored=State->Save();if(!Stored)State->Profile.PinGroups=Old;return Stored;
    };
    Services->RestoreChoices=[State]{
        TArray<FCompassPresetChoice> Out;std::set<std::string> Categories;
        for(const auto& P:State->Registry.All())if(!Compass::IsWorld(P.second.Storage)&&P.second.Permission==Compass::Authority::Personal)Categories.insert(P.second.Category);
        for(const auto& C:Categories)Out.Add({TEXT("category:")+Wide(C),TEXT("Reset ")+Wide(C),TEXT("Category reset preview"),false});
        for(const auto& H:State->Profile.History)Out.Add({TEXT("history:")+Wide(std::to_string(H.Revision)),
            FString::Printf(TEXT("Revision %llu"),static_cast<unsigned long long>(H.Revision)),Wide(H.Source),true});
        return Out;
    };
    Services->PreviewRestore=[State](const FString& Key,bool Option){
        TArray<FCompassPresetRow> Out;if(!State->Editing)return Out;State->Context();State->RestorePlan.reset();
        if(Key.StartsWith(TEXT("category:")))State->RestorePlan.emplace(State->Editing->PreviewReset(Narrow(Key.Mid(9)),Option));
        else if(Key.StartsWith(TEXT("history:"))){const auto Revision=Compass::Storage::Integer<std::uint64_t>(Narrow(Key.Mid(8)));if(Revision)State->RestorePlan.emplace(State->Editing->PreviewHistory(*Revision,Option));}
        if(!State->RestorePlan)return Out;State->ReviewedRestore=Key;State->RestoreOption=Option;
        for(auto& R:State->RestorePlan->Rows){const auto* D=State->Registry.Find(R.Field);if(!D)continue;
            const auto Actual=State->Editing->Current(R.Field);
            if(D->Activation==Compass::Timing::ConfirmedPreview||D->Type==Compass::Kind::Binding||D->Permission!=Compass::Authority::Personal){R.Eligible=false;R.Reason="Use the individual native owner route";}
            if(Actual.Pending){R.Eligible=false;R.Reason="Existing draft; review it first";}
            Out.Add({Wide(R.Field),Wide(D->Label),ValueText(R.Before),ValueText(R.After),Wide(R.Reason),R.Eligible});}
        return Out;
    };
    Services->StageRestore=[State](const FString& Key,bool Option,const TArray<FString>& Fields){
        if(!State->RestorePlan||State->ReviewedRestore!=Key||State->RestoreOption!=Option||!State->Editing)return Compass::Result::Reject("Preview exact changes first");
        std::set<Compass::Id> Ids;for(const auto& F:Fields)Ids.insert(Narrow(F));
        State->Context();State->StagedModules.clear();const auto R=State->Editing->StageRestore(*State->RestorePlan,Ids);State->RestorePlan.reset();return R;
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
