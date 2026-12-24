import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[2]
SRC=ROOT/'Source/UnwrittenLands'
read=lambda name:(SRC/name).read_text(encoding='utf8')
class IslandCreationSource(unittest.TestCase):
    def test_default_path_and_existing_owner_travel_preserved(self):
        menu=read('UI/WayfinderMenu.cpp');owner=read('Waymark.cpp')
        self.assertIn('Add(TEXT("Begin New Journey"), [this]{ RunVisit(EWayfinderVisit::New); });',menu)
        legacy=owner.split('void AHorizonController::NewIsland()')[1].split('bool AHorizonController::CompassIslandSource')[0]
        self.assertIn('Mark->WorldId=FGuid::NewGuid()',legacy)
        self.assertIn('Store(Mark,LastSlot)',legacy)
        self.assertIn('Island->Visit(*Mark,GetCharacter(),Fallback)',legacy)
    def test_actual_creation_admission_and_no_overwrite(self):
        owner=read('Waymark.cpp');gate=owner.split('bool AHorizonController::CompassIslandSource')[1].split('bool AHorizonController::CompassIslandReceipt')[0]
        for check in ('GetNumLocalPlayers()!=1','SoloIsland(this)','HasAuthority()','Homes->NeedsSave()','CoveDestination','ExplorerCrouch::Lowered','Cast<ADugout>'):
            self.assertIn(check,gate)
        store=owner.split('bool StoreSlot(')[1].split('bool Store(')[0]
        for check in ('DoesSaveGameExist(Slot,0)','SaveGameToMemory(Mark,Data)','Data.Num()>65536','SaveDataToSlot(Data,Slot,0)','LoadDataFromSlot(Check,Slot,0)','Check!=Data'):
            self.assertIn(check,store)
        create=owner.split('bool AHorizonController::CreateCompassIsland')[1].split('void AHorizonController::ContinueWalk')[0]
        for check in ('CurrentSource!=Source','Arrival==Source','Data.Version!=Version','CompassArrivalSlot(Arrival,Stamp)','DoesSaveGameExist(Expected,0)','AIsland::RecipeDigest(Data)!=Terrain','Mark->WorldId=Arrival','Mark->Recipe=Data','StoreSlot(Mark,Expected,Written)','CompassIslandReceipt(Arrival,Stamp,Data,Terrain,Slot)','Island->Visit(*Mark,GetCharacter(),Fallback)'):
            self.assertIn(check,create)
        self.assertLess(create.index('StoreSlot(Mark,Expected,Written)'),create.index('Island->Visit(*Mark,GetCharacter(),Fallback)'))
        self.assertNotIn('DeleteGameInSlot',create)
        self.assertNotIn('LastSlot=',create.split('if(Entered)')[0])
        receipt=owner.split('bool AHorizonController::CompassIslandReceipt')[1].split('bool AHorizonController::CreateCompassIsland')[0]
        for check in ('Size>65536','LoadGameFromMemory(Bytes)','Record->Schema!=1','Record->WorldId!=Arrival','Record->TerrainDigest!=Terrain','AuthoredRevision!=Land->AuthoredRevision','Record->HomeData.IsEmpty()','Record->LocalPosition.IsZero()','ExactRecipe('):
            self.assertIn(check,receipt)
    def test_reviewed_coarse_sample_before_confirmation(self):
        flow=read('CompassNative/IslandCreation.cpp');preview=read('CompassNative/IslandSketch.h');ui=read('UI/WayfinderCreation.cpp')
        self.assertIn('Coast::TerrainHeight(F,R.Version,X,Y)',preview)
        self.assertIn('AIsland::RecipeDigest(IslandHost::NativeRecipe(Input.Recipe))',flow)
        self.assertIn('Input=Draft()',flow)
        self.assertIn('PC->GetWorld()==SourceWorld.Get()',flow)
        self.assertIn('Land==SourceActor.Get()',flow)
        self.assertIn('PC->GetPawn()==Pawn.Get()',flow)
        self.assertIn('Flow->Attach(std::move(P))',flow)
        self.assertIn('SketchWorker.exchange(true)',flow)
        self.assertIn('P.LayoutDigest!=Picture->Signature',flow)
        self.assertIn('Actual->Signature!=P.LayoutDigest',flow)
        self.assertIn('PC->CompassIslandReceipt',flow)
        self.assertIn('Flow->Create(Operation)',flow)
        self.assertIn('HasPreview()',ui)
        self.assertIn('Ask(TEXT("Create exactly the reviewed',ui)
        self.assertIn('ReviewedDraft->Create(Note,Entered)',ui)
        self.assertIn('const TArray<FString> PresetNames',ui)
        self.assertIn('const auto ReviewedDraft=IslandDraft',ui)
        self.assertIn('OpenOwner(TEXT("Island creation"))',read('UI/CompassManual.cpp'))
        self.assertIn('Self->OpenIslandCreation()',read('UI/CompassManualRoute.cpp'))
        self.assertNotIn('SetGravityZ',flow)
        self.assertNotIn('SetWorldGravity',flow)
        self.assertNotIn('UGameplayStatics::SaveGame',flow)
if __name__=='__main__':unittest.main()
