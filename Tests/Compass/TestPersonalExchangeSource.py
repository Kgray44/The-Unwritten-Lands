import pathlib,unittest
ROOT=pathlib.Path(__file__).resolve().parents[2]
SRC=ROOT/'Source/UnwrittenLands'
read=lambda name:(SRC/name).read_text(encoding='utf8')
class PersonalExchangeSource(unittest.TestCase):
    def test_personal_only_format_has_no_other_scope_or_metadata(self):
        codec=read('Compass/PersonalExchange.h')
        for guard in ('Scope::LocalPlayer','Authority::Personal','Timing::Immediate','Privacy::Ordinary','IsPublicPortable(d)','!d.Experimental'):
            self.assertIn(guard,codec)
        export=codec.split('inline std::optional<std::string> Export(')[1].split('inline std::optional<Imported> Import(')[0]
        for field in ('Personal.Overrides.find(id)','catalog.ValidateValue','def->StorageUnit','Storage::Checksum','COMPASS-PERSONAL1'):
            self.assertIn(field,export)
        for excluded in ('Personal.Key','Personal.Label','Calibration','History','Unknown','Locks','Storage::EncodeProfile'):
            self.assertNotIn(excluded,export)
        imported=codec.split('inline std::optional<Imported> Import(')[1].split('ArchiveCopy(')[0]
        for check in ('MaxInputBytes','MaxBytes','Storage::Checksum','!Eligible(*def)','*unit!=def->StorageUnit','!catalog.ValidateValue','out.Quarantined.push_back(*id)'):
            self.assertIn(check,imported)
        copy=codec.split('ArchiveCopy(')[1]
        for excluded in ('p.Unknown','p.Locks','p.History','result.Calibration'):
            self.assertNotIn(excluded,copy)
    def test_review_is_exact_and_import_does_not_apply(self):
        bridge=read('UI/CompassManualServices.cpp')
        review=bridge.split('Services->ReviewProfileImport=')[1].split('Services->ConfirmProfileImport=')[0]
        confirm=bridge.split('Services->ConfirmProfileImport=')[1].split('Services->PinGroupNames=')[0]
        self.assertIn('State->ReviewedProfileImport=Text',review)
        self.assertIn('Text!=State->ReviewedProfileImport',confirm)
        self.assertIn('Parsed->Fields!=State->ImportedProfile->Fields',confirm)
        self.assertIn('Parsed->Quarantined!=State->ImportedProfile->Quarantined',confirm)
        self.assertIn('ArchiveCopy(State->Registry,*Parsed,State->NewProfileKey()',confirm)
        self.assertIn('State->StoreProfiles',confirm)
        for excluded in ('Editing->Apply','Editing->EditMany','Native.MakeAdapters','Clipboard'):
            self.assertNotIn(excluded,confirm)
        export=bridge.split('Services->ExportProfile=')[1].split('Services->ReviewProfileImport=')[0]
        for proof in ('ReviewedProfileExport','ReviewedExportGeneration','ReviewedExportRevision','ReviewedExportValues','SameValue(Before->second,Now->second)','PersonalExchange::Export'):
            self.assertIn(proof,export)
    def test_native_profile_restore_reuses_real_transaction_and_rollback(self):
        bridge=read('UI/CompassManualServices.cpp');pages=read('UI/CompassManualPages.cpp')
        review=bridge.split('Compass::Result ReviewedProfileChanges(')[1].split('static Compass::Id NewProfileKey')[0]
        for proof in ('CurrentProfile()','ReviewedProfileGeneration!=ProfileGeneration','A->Personal.Revision!=ReviewedProfileRevision','!CanArchive(*D)','V.Locked','V.Pending','Compared->second.Requested,V.Requested','Compared->second.Effective,*V.Effective','Compared->second.Target,I->second'):
            self.assertIn(proof,review)
        capture=bridge.split('Services->SaveProfileSnapshot=')[1].split('Services->RenameDuplicateProfile=')[0]
        self.assertIn('ReviewedCaptureDraft!=Draft',capture)
        self.assertIn('ReviewedCaptureValues.find(Id)',capture)
        self.assertIn('SameValue(Reviewed->second,Chosen)',capture)
        apply=bridge.split('Services->ApplyProfileFields=')[1].split('Services->ReviewProfileExport=')[0]
        for proof in ('Editing->Dirty()','MetadataWritable','ReviewedProfileChanges','Editing->EditMany(Changes)','State->Apply(nullptr,Source)','Reviewed draft remains'):
            self.assertIn(proof,apply)
        self.assertNotIn('Profile.Key=',apply)
        self.assertNotIn('Controller::Select',apply)
        self.assertIn('Native owner rollback needs recovery',bridge)
        self.assertIn('Apply reviewed fields to current player',pages)
        self.assertIn('Confirm apply',pages)
        self.assertIn('Save reviewed selection as new archive',pages)
        self.assertIn('Copy the text yourself',pages)
        self.assertNotIn('ClipboardCopy',pages)
        self.assertIn('InputDevice',read('CompassNative/NativeSettings.cpp'))
        self.assertIn('BindLocalKey',read('Keybinds.cpp'))
        self.assertIn('UWayfinderPreferences::Directory()',read('UI/WayfinderPreferences.cpp'))
if __name__=='__main__':unittest.main()
