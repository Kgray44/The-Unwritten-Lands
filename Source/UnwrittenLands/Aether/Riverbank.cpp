#include "Riverbank.h"
#include "Kismet/GameplayStatics.h"
#include "BerthSurvey.h"
#include "Reach.h"
#include "MillLedge.h"
#include "../Homestead/FieldSupport.h"
#include "Ribbons.h"
#include "FirstSteps.h"
#include "FieldNotes.h"
#include "RibbonGesture.h"
#include "MillLeaf.h"
#include "WorkshopTap.h"
#include "RigImage.h"
#include "BowLight.h"
#include "WingCell.h"
#include "../Character/ExplorerWardrobe.h"
#include "Components/CapsuleComponent.h"
#include "SternDrive.h"
#include "../Driftwood/Dugout.h"
#include "../Engineering/WindwardWorkshop.h"
#include "../Hydrology/ShaftPort.h"
#include "../Hydrology/WaterQuery.h"
#include "Channel.h"
#include "../Verdant/Arbor/CanopyCut.h"
#include <string_view>
#include "../Horizon.h"
#include "../Homestead/HomeRules.h"
#include "../Equipment/FieldAccess.h"
#include "../Kestrel/KestrelPractice.h"
#include "../Quartermaster/QuartermasterPracticeBank.h"
#include "../UI/WayfinderHUD.h"
#include "../UI/WayfinderPreferences.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Crc.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

struct FRiverbank {
    Aether::Reach Trip;
    Aether::WorkshopTap Tap;
    Ingenuity::Forge::Spatial::Stamp MillSeen{};
    uint64 TankRevision=0;
    Aether::BowLight Bow;
    Aether::WingCell Cell;
    Aether::SternDrive Jet;
    Aether::RigImage PendingBoard;
    bool Paired=false;
    TUniquePtr<Confluence::PortV1::FShaftPort> Outlet;
    uint64 Stroke=0;
    std::optional<Aether::Probes> Frozen;
    std::optional<Aether::Winding::Trace> HeldPulse;
    bool TraceOpen=false,Trigger=false;
    int Span=8;
    FGuid Lamp;
    TWeakObjectPtr<ACharacter> Reader;
    TArray<TWeakObjectPtr<USceneComponent>> Parts;
    TWeakObjectPtr<USceneComponent> Shaft,Stone,Scar,Smooth,Pebble,Mount,CrankArm,DockRing;
    TWeakObjectPtr<USceneComponent> SealStand,SealTie,Drip,Needle;
    TWeakObjectPtr<USceneComponent> StaffScar[2],StaffCore,StaffLens;
    TArray<TWeakObjectPtr<USceneComponent>> Ripples,Reeds;
    TWeakObjectPtr<UPointLightComponent> Spark,Pool;
    TWeakObjectPtr<USceneComponent> Leads[2];
    TWeakObjectPtr<USceneComponent> SparBeam,SparBand;
    TWeakObjectPtr<USceneComponent> Mast,Cabin,Rail,Cart,Cinder,Mill,Runner,Upper,Lower,Ice,Globe,Crop,Ballast,Parcel,Weight,Bell,Fire,Image,PlateGauge;
    FVector Column=FVector::ZeroVector;
    TWeakObjectPtr<USceneComponent> Gutter,Shutter,Header,Basin;
    double Fired=-1,NextWeather=0,EchoStart=-1,DewStart=-1;
    int32 StrengthMJ=0;
    TWeakObjectPtr<USceneComponent> DropBead,Cup,CupNeedle;
    TWeakObjectPtr<USceneComponent> SprayBeads[12],Stars[9],Shutters[3],Threshold[6];
    TWeakObjectPtr<UPointLightComponent> SkyLight;
    int32 StarCursor=1;
    int32 ScoreDepth=1;
    bool ScoreConnected=false;
    std::string StarEdition;
    bool Escort=false;
    FGuid NextLantern;
    double SearchAt=-1,GuidedAt=-1;
    void Untrack(){NextLantern.Invalidate();SearchAt=GuidedAt=-1;}
    double Last=-1,Drop=-1,Drive=-1;
    int32 Index=0,AfterEquip=INDEX_NONE,Editing=1,Browsing=0;
    Aether::RibbonGesture Gesture;
    Aether::RibbonHand Bookmark;
    bool FromPage=false,Following=false;
    uint64 SeenStock=0,SeenRules=0;
    int32 SeenEdition=0;
    double NextReading=0;
    FString LastReading;
    void Forget(){
        Gesture.reset();FromPage=false;
        if(Following||!Bookmark.op.empty()||AfterEquip!=INDEX_NONE)Index=0;
        Following=false;LastReading.Reset();NextReading=0;
        Bookmark.reset();AfterEquip=INDEX_NONE;
    }
    bool Wait=true;
    FKey Next=EKeys::Semicolon,Act=EKeys::Backslash,Back=EKeys::Apostrophe;
    void HideStars(){
        for(auto& Star:Stars)if(Star.IsValid())Star->SetVisibility(false);
        if(SkyLight.IsValid())SkyLight->SetVisibility(false,true);
    }
    void Clear(){
        HeldPulse.reset();StarEdition.clear();StarCursor=1;
        for(auto& Part:Parts)if(Part.IsValid())Part->DestroyComponent();
        Forget();Untrack();Escort=false;NextWeather=0;Tap.reset();Jet.reset();Bow.reset();Parts.Reset();Ripples.Reset();Reeds.Reset();Cell={};Reader.Reset();Wait=true;Drive=Fired=-1;
    }
    void Keys(){
        auto Read=[](const TCHAR* Name,FKey& Key){
            FString Text;
            if(GConfig->GetString(TEXT("AetherControls"),Name,Text,GGameUserSettingsIni)){
                FKey Candidate{FName(*Text)};
                if(Candidate.IsValid()&&!Candidate.IsAnalog())Key=Candidate;
            }
        };
        Read(TEXT("Next"),Next);Read(TEXT("Confirm"),Act);Read(TEXT("Cancel"),Back);
    }
};
namespace FirstLight {
static uint64 Identity(FGuid Id){
    return Aether::channel((uint64(Id.A)<<32)|Id.B,(uint64(Id.C)<<32)|Id.D,1);
}
static bool Live(const AIsland& Land){
    return Land.Ready&&Land.HasAuthority()&&Land.GetNetMode()==NM_Standalone&&Land.WorldId.IsValid()&&!Land.IsShowcase();
}
static FVector Position(const AIsland& Land,Aether::BankPoint P){
    return Land.GetActorLocation()+FVector(P.x,P.y,P.z);
}
static bool Current(const AIsland& Land){
    if(!Land.RiverLight||!Live(Land))return false;
    const auto& T=Land.RiverLight->Trip;
    return T.model.stock.graph.World==Identity(Land.WorldId)&&T.terrain==Land.Digest&&
        T.model.origin==uint32(Land.Recipe.Seed);
}
Aether::RigImage* StoredRig(AIsland& Land){
    if(!Current(Land)||!Land.RiverLight->PendingBoard.pending())return nullptr;
    return &Land.RiverLight->PendingBoard;
}
bool Active(const AIsland& Land){return Current(Land)&&Land.RiverLight->Trip.model.awake;}
FString FieldLeaves(const AIsland& Land){
    if(!Current(Land))return {};
    const auto Notes=Aether::fieldNotes(Land.RiverLight->Trip.model);
    return FString(UTF8_TO_TCHAR(Notes.c_str()));
}
void Interrupt(AIsland& Land){
    if(!Land.RiverLight)return;
    auto& R=*Land.RiverLight;
    R.Gesture.reset();
    if(!R.FromPage)R.Forget();
    if(R.Trip.model.equipped)R.Trip.command("stow");
    if(R.Trip.model.works.spar.remaining)R.Trip.command("catch spar");
    if(R.Trip.model.works.rail.direction)R.Trip.command("stop cart");
    R.Untrack();R.Tap.reset();R.Jet.reset();R.Bow.reset();R.Drive=-1;
    if(R.Shaft.IsValid())R.Shaft->SetVisibility(false,true);
    if(R.Spark.IsValid())R.Spark->SetVisibility(false,true);
    R.EchoStart=R.DewStart=-1;
    for(auto& Arc:R.Ripples)if(Arc.IsValid())Arc->SetVisibility(false);
    R.HideStars();
    for(auto& Part:R.Threshold)if(Part.IsValid())Part->SetVisibility(false);
    for(auto& Slit:R.Shutters)if(Slit.IsValid())Slit->SetVisibility(false);
    for(auto& Bead:R.SprayBeads)if(Bead.IsValid())Bead->SetVisibility(false);
    if(R.DropBead.IsValid())R.DropBead->SetVisibility(false);
    R.Wait=true;
}
bool Funded(const AIsland& Land,FGuid Id,bool Structural){
    return Current(Land)&&Land.RiverLight->Lamp==Id&&Land.RiverLight->Trip.holdsLantern(Structural);
}
void Release(AIsland& Land){
    if(Land.RiverLight)Land.RiverLight->Clear();
    Land.RiverLight.Reset();
}
void Commit(AIsland& Land,TSharedPtr<FRiverbank> Pending){
    if(auto* Board=Land.GetWorld()->GetSubsystem<UWindwardWorkshop>())Board->RetireCharged();
    Release(Land);
    if(Pending)Pending->Keys();
    Land.RiverLight=MoveTemp(Pending);
}
static bool Encode(TArray<uint8>& Bytes,FGuid Id,std::string Data){
    if(!Id.IsValid()||Data.empty()||Data.size()>32748)return false;
    Bytes.Reset();
    FMemoryWriter Out(Bytes);
    uint32 Sum=0;
    Out<<Sum<<Id;
    Out.Serialize(Data.data(),Data.size());
    if(Out.IsError()||Bytes.Num()>32768)return false;
    Sum=FCrc::MemCrc32(Bytes.GetData()+4,Bytes.Num()-4);
    Out.Seek(0);Out<<Sum;
    return !Out.IsError();
}
static std::string PairMachine(const AIsland& Land,const std::string& Data){
    const auto& R=*Land.RiverLight;
    auto Image=R.PendingBoard;
    if(auto* Board=Land.GetWorld()->GetSubsystem<UWindwardWorkshop>())
        if(!Board->CaptureCharged(Land,Identity(Land.WorldId),Identity(R.Lamp),Image))return {};
    if(R.Paired&&!Image.pending())return {};
    return Image.pair(Data);
}
bool Capture(const AIsland& Land,UWaymark& Record){
    if(!Land.RiverLight)return true;
    if(!Current(Land)||Record.WorldId!=Land.WorldId||Record.TerrainDigest!=Land.Digest)return false;
    auto Data=Land.RiverLight->Trip.bytes();
    if(Data.empty())return false;
    auto Id=Land.RiverLight->Lamp;
    const auto Together=PairMachine(Land,Data);
    if(!Encode(Record.RiverLight,Id,Together))return false;
    TSharedPtr<FRiverbank> Verify;
    return Decode(Record,Verify)&&Verify&&Verify->Trip.bytes()==Data&&Verify->PendingBoard.pair(Data)==Together;
}
bool Decode(const UWaymark& Record,TSharedPtr<FRiverbank>& Pending){
    const auto& Bytes=Record.RiverLight;
    if(Bytes.IsEmpty()){Pending.Reset();return true;}
    if(Bytes.Num()<32||Bytes.Num()>32768||!Record.WorldId.IsValid())return false;
    FMemoryReader In(Bytes);
    auto Candidate=MakeShared<FRiverbank>();
    uint32 Sum=0;
    In<<Sum<<Candidate->Lamp;
    if(In.IsError()||!Candidate->Lamp.IsValid()||Sum!=FCrc::MemCrc32(Bytes.GetData()+4,Bytes.Num()-4))return false;
    std::string Data(reinterpret_cast<const char*>(Bytes.GetData()+In.Tell()),Bytes.Num()-In.Tell());
    if(!Candidate->PendingBoard.split(Data,Identity(Record.WorldId),Identity(Candidate->Lamp)))return false;
    Candidate->Paired=Candidate->PendingBoard.pending();
    if(!Candidate->Trip.read(Data,uint32(Record.Recipe.Seed),Identity(Record.WorldId),
        Record.TerrainDigest,Identity(Candidate->Lamp)))return false;
    if(Candidate->Trip.model.waterBoard&&
       Candidate->Trip.model.waterBoard!=Candidate->PendingBoard.key.Installation)return false;
    Pending=MoveTemp(Candidate);return true;
}
// Verify the actual UObject serialization before creating a new slot. The
// original Capture checked only the inner journal, before SaveGame reflected it.
bool VerifySave(const UWaymark& Source,const TArray<uint8>& Bytes){
    if(Source.RiverLight.IsEmpty())return true;
    auto* Copy=Cast<UWaymark>(UGameplayStatics::LoadGameFromMemory(Bytes));
    TSharedPtr<FRiverbank> Pending;
    return Copy&&Copy->WorldId==Source.WorldId&&Copy->TerrainDigest==Source.TerrainDigest&&
        Copy->Recipe.Seed==Source.Recipe.Seed&&Copy->HomeData==Source.HomeData&&
        Copy->RiverLight==Source.RiverLight&&Decode(*Copy,Pending)&&Pending.IsValid();
}
// Requested only when opting in. Search the existing fitted channel,
// including the terrain owner's edits. No map spawn or placement grant.
static FString FindStream(AIsland& Land,const ACharacter& Player){
    const auto Course=Land.TraceCreekCourse();
    const auto Here=Player.GetActorLocation();
    double Best=TNumericLimits<double>::Max();
    FVector Toward=FVector::ZeroVector;
    int32 Segment=INDEX_NONE;
    for(int32 I=1;I<Course.Num();++I){
        const auto Point=(Course[I-1]+Course[I])*.5;
        const auto D=FVector::DistSquared2D(Point,Here);
        if(!FMath::IsFinite(D)||D>=Best)continue;
        const auto Q=Confluence::AtReach(Land,Point);
        if(Q.World!=Land.WorldId||Q.Body!=Confluence::EBody::Channel||
           !Q.Reach.IsSet()||!Q.DischargeM3s.IsSet()||!Q.AlongMps.IsSet()||!(Q.DepthM>.06))continue;
        Best=D;Toward=Point-Here;Segment=*Q.Reach;
    }
    if(Segment==INDEX_NONE)return TEXT("Build a lantern on dry ground by water. Switch it off and stand within 4 m.");
    const double Turn=FRotator::NormalizeAxis(Toward.Rotation().Yaw-Player.GetControlRotation().Yaw);
    return FString::Printf(TEXT("Stream %d · %.0f m · turn %.0f° %s. Build on a dry bank and switch off the lantern."),
        Segment,FMath::Sqrt(Best)*.01,FMath::Abs(Turn),Turn<0?TEXT("left"):TEXT("right"));
}
FString Enable(AIsland& Land,ACharacter& Player){
    auto* PC=Cast<AHorizonController>(Player.GetController());
    auto* Homes=Land.FindComponentByClass<UHomestead>();
    if(!Live(Land)||!PC||!PC->IsLocalController()||PC->GetPawn()!=&Player||!Homes||
       Player.GetWorld()!=Land.GetWorld()||!Player.GetCharacterMovement()->IsMovingOnGround())
        return TEXT("Stand on dry ground in your solo world.");
    if(AQuartermasterPracticeBank::Find(Player))return TEXT("Pack the practice bank away first.");
    if(Land.RiverLight){
        if(!Current(Land))return TEXT("Return to the original island.");
        auto& State=*Land.RiverLight;
        if(!State.Trip.model.works.rail.docked())
            return TEXT("Lower the freight cabin to its home latch first. Gravity return works with the breaker open.");
        if(!State.Trip.command(State.Trip.model.awake?"natural":"awakening"))
            return TEXT("Stow the staff and let the wind settle first.");
        State.Clear();State.Last=-1;
        return Active(Land)?TEXT("Awake. Return to the original lantern."):TEXT("Natural. Your work and residual charge are preserved.");
    }
    const FHomePiece* Near=nullptr;
    double Range=450.;
    for(const auto& Item:Homes->State().Pieces){
        if(Item.Kind!=EHomeKind::Lantern||Item.Active||HomeRules::Packed(Item)||!Homes->PlacedLantern(Item.Id))continue;
        const double D=FVector::Dist(Player.GetActorLocation(),Land.GetActorLocation()+Item.At);
        if(D<Range){Near=&Item;Range=D;}
    }
    if(!Near)return FindStream(Land,Player);
    auto Candidate=MakeShared<FRiverbank>();
    Candidate->Lamp=Near->Id;
    const auto Key=Identity(Near->Id);
    const auto Cm=[](double N){return int32(FMath::RoundToInt(N));};
    const Aether::BankPoint Lamp{Cm(Near->At.X),Cm(Near->At.Y),Cm(Near->At.Z)};
    const auto Sample=[&](Aether::BankPoint P){
        const FVector At=Position(Land,P);
        const auto S=Land.SampleEnvironment(At);
        if(!S.bValid)return Aether::SurveyPoint{};
        const bool Wet=S.Water.Valid&&S.Water.SurfaceZ>S.FloorZ+6.;
        const double Height=Wet?S.Water.SurfaceZ:S.FloorZ;
        if(!FMath::IsFinite(Height))return Aether::SurveyPoint{};
        if(!Wet){
            FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(ReachGround),false,&Player);
            FVector Ground(At.X,At.Y,Height);
            if(!Land.GetWorld()->LineTraceSingleByChannel(Hit,Ground+FVector(0,0,110),Ground-FVector(0,0,35),ECC_Visibility,Q)
                ||Hit.ImpactNormal.Z<.82||FMath::Abs(Hit.ImpactPoint.Z-Height)>8)return Aether::SurveyPoint{};
        }
        return Aether::SurveyPoint{true,Wet,Cm(Height-Land.GetActorLocation().Z)};
    };
    Aether::Shore Site;
    if(!Aether::survey(Lamp,Key,Sample,Site)||
       !Candidate->Trip.open(uint32(Land.Recipe.Seed),Identity(Land.WorldId),Land.Digest,Key,Site))
        return TEXT("No clear shore within 14 m. Try a flatter bank beside water.");
    Commit(Land,MoveTemp(Candidate));
    return TEXT("Awakening. Look for a suspended pebble near your lantern. Optional field notes in the Journal · Grimoire.");
}
FString Tune(AIsland& Land,FName Setting,int32 Direction){
    if(!Active(Land))return {};
    auto& T=Land.RiverLight->Trip;
    Aether::RuleSet Policy=T.model;
    const int D=FMath::Clamp(Direction,-1,1);
    if(Setting==TEXT("Profile")){
        if(!D)return FString(UTF8_TO_TCHAR(Policy.profile.c_str()));
        for(int I=1;I<6;++I)if(Policy.profile==Policy.names[I]){
            Policy.choose(Policy.names[1+(I-1+D+5)%5]);break;
        }
    }else if(Policy.profile=="custom"){
        if(Setting==TEXT("Peak")){
            if(!D)return FString::Printf(TEXT("%d W"),Policy.peak);
            Policy.peak=FMath::Clamp(Policy.peak+D,1,60);
        }else if(Setting==TEXT("Sweep")){
            if(!D)return FString::Printf(TEXT("%d m s"),Policy.complexity);
            Policy.complexity=FMath::Clamp(Policy.complexity+D,1,144);
        }else if(Setting==TEXT("Links")){
            if(!D)return Policy.links?TEXT("On"):TEXT("Off");
            Policy.links=!Policy.links;
        }else if(Setting==TEXT("Alter")){
            if(!D)return Policy.alteration?TEXT("On"):TEXT("Off");
            Policy.alteration=!Policy.alteration;
        }else if(Setting==TEXT("Weather")){
            if(!D)return Policy.weather?TEXT("On"):TEXT("Off");
            Policy.weather=!Policy.weather;
        }else return {};
    }else return {};
    Policy.tick=T.model.elapsed;
    if(!T.command(Policy.command()))return TEXT("World unchanged. Wait for active wind or light to settle.");
    return TEXT("World limit applied. Save a Waymark to retain it.");
}
bool Sketched(const AIsland& Land){return Active(Land)&&Land.RiverLight->Trip.model.sketch;}
TArray<FTwig> Twigs(const AIsland& Land){
    TArray<FTwig> Result;
    if(!Active(Land))return Result;
    const auto& M=Land.RiverLight->Trip.model;
    const auto Card=M.cherryCard(true);
    for(const auto& Row:Card.Rows){
        const auto Ref=Row.Member.Ref;
        Result.Add(FTwig{Card.Group.World,Ref.Item,Ref.History,Card.Revision,Row.Tree,
            Row.Member.Protected,M.picked==Ref.Item});
    }
    return Result;
}
FString Choose(AIsland& Land,FTwig Seen,bool Toggle){
    if(!Active(Land)||Land.RiverLight->Trip.model.stock.graph.World!=Seen.World)
        return TEXT("Return to the original world.");
    auto& M=Land.RiverLight->Trip.model;
    const std::string Verb=Toggle?(Seen.Protected?"release ":"keep "):"choose ";
    const auto R=M.submit(M.log.size()+1,Verb+std::to_string(Seen.Item)+" "+
        std::to_string(Seen.History)+" "+std::to_string(Seen.Revision));
    return FString(UTF8_TO_TCHAR(R.reason.c_str()));
}
// Called on the game thread by the settlement owner, never by a player RPC.
// Publish must persist the source retirement and the encoded Waymark field
// in one transaction. No standing tree is inferred from a foliage mesh.
bool SettleCherry(AIsland& Land,FGuid World,uint32 Terrain,Verdant::Arbor::StandingCut& Source,
    uint64 Lease,const Aether::CherryDelivery& Delivery,
    TFunctionRef<bool(const Verdant::Arbor::StandingCut&,const TArray<uint8>&)> Publish){
    if(!IsInGameThread()||!Active(Land)||World!=Land.WorldId||Terrain!=Land.Digest)return false;
    const auto* Valley=Land.ReadyValley();
    const auto* Trees=Land.ReadyCanopy();
    if(!Valley||!Trees||!Verdant::Arbor::currentCut(Source,*Valley,*Trees,Terrain,Lease,Delivery.tree))return false;
    auto& R=*Land.RiverLight;
    return R.Trip.settleTree(Terrain,Delivery,[&](const auto& Cut,const std::string& Data){
        TArray<uint8> Field;
        return Encode(Field,R.Lamp,PairMachine(Land,Data))&&Source.retire(Terrain,Lease,Delivery.tree,Cut,
            Delivery.preview,Delivery.settled,[&](const auto& Retired){return Publish(Retired,Field);});
    });
}
TOptional<FCoreCard> ReadCore(const AIsland& Land){
    if(!Active(Land))return {};
    const auto& M=Land.RiverLight->Trip.model;
    if(!M.shaft||M.equipped||!M.stock.held(41)||M.stock.parent(900)!=9)return {};
    return FCoreCard{M.stock.graph.World,M.host,M.stock.graph.Revision,M.stock.core.revision,
        M.bench.staff.Revision,M.stock.core.joules,M.stock.parent(41)==900};
}
FString MoveCore(AIsland& Land,FCoreCard Seen){
    const auto Card=ReadCore(Land);
    if(!Card.IsSet()||Card->World!=Seen.World||Card->Host!=Seen.Host||Card->Seated!=Seen.Seated)
        return TEXT("Return to the stowed staff.");
    auto& M=Land.RiverLight->Trip.model;
    const auto Result=M.submit(M.log.size()+1,Seen.Seated?"detach core":"seat core",
        {true,true,true,Seen.Staff,Seen.Revision,Seen.Stock});
    return FString(UTF8_TO_TCHAR(Result.reason.c_str()));
}
FString Pack(const AIsland& Land){
    if(!Active(Land))return {};
    const auto& M=Land.RiverLight->Trip.model;
    const auto Catalog=M.inventory(true);
    if(Catalog.Status!=Quartermaster::HistoryStatus::Complete)return TEXT("Stock history incomplete.");
    FString Result=FString::Printf(TEXT("World pack   ·   %d recorded changes\n"),int32(Catalog.Total));
    for(const auto& Source:M.stock.sources)if(Source.event.History)
        Result+=FString::Printf(TEXT("#%llu  %s  ·  %s\n"),uint64(Source.item),Source.item==41?TEXT("crystal"):
            Source.item==101?TEXT("scarred cherry"):Source.item==102?TEXT("smooth cherry"):TEXT("cut cherry"),
            M.stock.parent(Source.item)==900?TEXT("fitted"):M.stock.parent(Source.item)==48?TEXT("in regulator"):
            M.stock.parent(Source.item)==53&&Source.item==41?TEXT("in courier sling"):
            M.stock.parent(Source.item)==53?(M.works.spar.courier?TEXT("courier spar"):TEXT("crane jib")):TEXT("loose"));
    if(M.cuff.active)Result+=TEXT("Leather #45 and insulation #46 · on the wheel stand · cancel cuff to recover\n");
    if(M.cut.DetachedId)
        Result+=FString::Printf(TEXT("Source %llu · stump %lld g · chips %lld g (wet)\n"),
            uint64(M.cut.Order.Member),int64(M.cut.StumpDry+M.cut.StumpWater),int64(M.cut.ChipsDry+M.cut.ChipsWater));
    const auto Status=M.status();
    return Result+UTF8_TO_TCHAR(Status.c_str());
}
FTrace Scope(const AIsland& Land){
    FTrace Out;
    if(!Active(Land))return Out;
    const auto& R=*Land.RiverLight;
    const auto Notes=Aether::FirstSteps::page(R.Trip.model);
    Out.Lesson=UTF8_TO_TCHAR(Notes.c_str());
    Out.HasRoute=R.Trip.model.first.branch!=0;
    Out.CanStudy=Aether::FirstSteps::measured(R.Trip.model)&&!R.Trip.model.bound;
    Out.SharedCradle=R.Trip.model.twin.joined;
    Out.GripService=R.Trip.model.cuff.active;
    const auto& Trial=R.Trip.model;
    const auto& Watch=Trial.watch;
    if(Trial.bound||Watch.history){
        const auto PageText=Watch.page(Trial);
        Out.WatchPage=UTF8_TO_TCHAR(PageText.c_str());
        Out.WatchBound=Trial.bound;
        Out.WatchHeld=Watch.engaged();
        Out.WatchBright=Watch.bright;
        Out.WatchLow=Watch.low;
        Out.WatchPaired=Watch.same(Trial)&&Watch.bright&&Watch.low;
        Out.WatchLearned=Out.WatchPaired&&Watch.learned;
        if(Out.WatchLearned&&!Watch.remaining()){
            Out.WatchLead[0]=Watch.lead(Trial.lamp,120);
            Out.WatchLead[1]=Watch.lead(Trial.lamp,240);
        }
    }
    Out.HasStaff=R.Trip.model.shaft!=0;
    Out.HasSketch=R.Trip.model.sketch;
    Out.HasCore=R.Trip.model.stock.held(41);
    Out.DryFit=R.Trip.model.winding.stage;
    Out.TrialTicks=R.Trip.model.first.seconds;
    if(Out.CanStudy){
        Out.FirstWatts=R.Trip.model.first.paid/2;
        for(int I=0;I<3;++I)Out.Fuel[I]=Aether::FirstSteps::rate(R.Trip.model,I==0?60:I==1?120:300);
    }
    if(R.Trip.model.sketch){
        const auto& Model=R.Trip.model;
        const auto Text=Aether::Ribbons::page(Model);
        Out.RibbonPage=UTF8_TO_TCHAR(Text.c_str());
        Out.RibbonSlot=Model.ribbon;
        Out.Editing=R.Editing;
        const auto Browsing=Aether::Ribbons::label(Model,Aether::Ribbons::leaves[R.Browsing].name);
        Out.Browsing=UTF8_TO_TCHAR(Browsing.c_str());
        for(int I=0;I<3;++I){
            const auto& Tie=Model.ties[I];
            if(Tie.empty())continue;
            const auto Note=Aether::Ribbons::label(Model,Tie);
            Out.RibbonLabels[I]=UTF8_TO_TCHAR(Note.c_str());
            Out.RibbonKinds[I]=Tie=="light"||Tie=="perform"||Tie=="expose"?1:
                Tie.find("pool")!=std::string::npos||Tie.starts_with("pulse ")||Tie=="dew stitch"?2:
                Tie.ends_with(" arch")||Tie=="step through"||Tie=="mark path"?3:4;
        }
    }
    if(!R.TraceOpen){
        const auto& M=R.Trip.model;
        if(M.score.selected)Out.ScoreCode=UTF8_TO_TCHAR(M.score.live().code().c_str());
        if(R.ScoreDepth>0&&(M.score.selected||!M.score.draft.name.empty())){
            const bool Draft=!M.score.draft.name.empty()&&!M.score.running();
            const auto& Sheet=Draft?M.score.draft:M.score.live();
            Out.ScoreSpan=Sheet.duration;
            if(M.score.running())Out.ScoreCursor=M.score.age;
            for(int I=0;I<Sheet.duration;++I){
                int Light=0,Wind=0;
                using Mark=FTrace::EMark;
                auto WaterMark=Mark::Rest;
                for(const auto& Cue:Sheet.cues)if(Cue.on(I)){
                    if(Cue.optical())Light=Cue.watts();
                    else if(!Cue.water())Wind=Cue.watts();
                    else WaterMark=Cue.flow()==100?Mark::Spire:Cue.flow()==200?Mark::Fan:
                        Cue.kind=="dew"?Mark::Leaf:Mark::Bell;
                }
                Out.ScoreWater.Add(WaterMark);
                Out.ScoreLanes.Emplace(float(Light),float(Wind));
            }
        }
        if(M.atlas.mounted||!M.atlas.album.empty()){
            Out.HasStudy=true;
            const auto& Print=M.atlas.mounted?M.atlas.current:M.atlas.album.back();
            for(int I=0;I<9;++I){
                Out.StudyDose[I]=Print.dose[I];
                Out.StudyDepth[I]=Print.depth[I];
            }
        }
        Out.HasPool=M.pool.owner!=0;
        Out.StarCursor=R.StarCursor;
        Out.StarMask=M.pool.stars;
        Out.StarPulse=M.pool.bright();
        for(int I=0;I<9;++I)Out.PoolDepth[I]=M.pool.site.cm[I];
        Out.WaterStudy=M.works.divertedMl>0;
        Out.RootDoses=M.fall.doses;
        Out.KnowsPath=M.fall.learned;
        Out.FanCm=float(100.*Aether::Kingfisher::height(M.works,200));
        Out.SpireCm=float(100.*Aether::Kingfisher::height(M.works,100));
        Out.SpringJ=float(M.spray.springJ);
        Out.FlowMl=M.nozzle();
        if(M.arch.active)Out.Departure=M.arch.from==M.path.points[0]?0:M.path.count-1;
        Out.GuidingPetal=M.guiding()?M.path.lit():-1;
        for(int I=0;I<M.path.count;++I){
            const auto P=M.path.points[I];
            Out.Petals.Emplace(float(P.x),float(-P.y));
        }
        for(int32 I=0;I<3;++I)Out.EchoMJ[I]=M.fall.echo[I];
        return Out;
    }
    if(Out.GripService){
        const auto& Jig=R.Trip.model.cuff;
        if(!Jig.sampled&&!R.HeldPulse){
            Out.Reading=TEXT("Wash the wrap, wait one second and probe the grip.");
            return Out;
        }
        const auto& Pulse=R.HeldPulse?*R.HeldPulse:Jig.trace;
        const int Start=R.Trigger?FMath::Clamp(Pulse.falling-R.Span/2,0,32-R.Span):0;
        double WindowJ=0.;
        for(int I=0;I<R.Span;++I){
            const int At=Start+I;
            const float X=10.f+400.f*I/(R.Span-1);
            Out.Supply.Emplace(X,float(85.-35.*Pulse.input[At]/8.));
            Out.Load.Emplace(X,float(40.-35.*Pulse.output[At]/8.));
            WindowJ+=Pulse.output[At]/32.;
        }
        Out.Reading=FString::Printf(TEXT("%s grip · lower input / upper load · 8 W scale\n%d samples × 31.25 ms · %.3f J load in view\n%.0f deg · falling sample %d (-1 absent)"),
            R.HeldPulse?TEXT("Frozen"):TEXT("Last paid"),R.Span,WindowJ,Pulse.phase,Pulse.falling);
        return Out;
    }
    const auto& DC=R.Trip.model.site.dc;
    const auto View=(R.Frozen?*R.Frozen:DC.probes).read(R.Span,R.Trigger);
    if(!View.count){
        Out.Reading=R.Trigger?TEXT("Waiting for charge to load transition."):TEXT("No probe samples. Turn the crank.");
        return Out;
    }
    double Time=0;
    for(int I=0;I<View.count;++I){
        const auto P=View.rows[I];
        const auto X=[&](){return float(10.+400.*Time/View.seconds);};
        const float A=float(85.-35.*P.inW/View.maximum);
        const float B=float(40.-35.*P.outW/View.maximum);
        Out.Supply.Emplace(X(),A);Out.Load.Emplace(X(),B);
        Time+=P.seconds;
        Out.Supply.Emplace(X(),A);Out.Load.Emplace(X(),B);
    }
    const auto P=View.rows[View.count-1];
    Out.Reading=FString::Printf(TEXT("%s · %.2f active s · %.1f W scale\nLast %s · lower %.2f W in · upper %.2f W out\n%.2f W lost over %.3f s"),
        R.Frozen?TEXT("Frozen"):TEXT("Live"),View.seconds,View.maximum,
        P.charging?TEXT("shaft to cell"):P.shared?TEXT("cell to lamp + core"):TEXT("cell to lamp"),P.inW,P.outW,P.inW-P.outW,P.seconds);
    return Out;
}
FString Page(const AIsland& Land){
    if(!Active(Land))return {};
    const auto& R=*Land.RiverLight;
    const auto& M=R.Trip.model;
    FString Hint=FString::Printf(TEXT("%s next    %s confirm    %s cancel\n"),*R.Next.ToString(),*R.Act.ToString(),*R.Back.ToString());
    auto Trace=Scope(Land);
    if(R.PendingBoard.pending()&&R.Reader.IsValid()){
        const auto& B=R.PendingBoard;
        const auto Delta=Land.GetActorLocation()+FVector(B.x,B.y,B.z)*.1-R.Reader->GetActorLocation();
        const auto Turn=FRotator::NormalizeAxis(Delta.Rotation().Yaw-R.Reader->GetControlRotation().Yaw);
        Hint+=FString::Printf(TEXT("Workshop · %.1f m · turn %.0f° %s. Open the workshop at its original front.\n"),
            Delta.Size2D()*.01,FMath::Abs(Turn),Turn<0?TEXT("left"):TEXT("right"));
    }
    if(!Trace.Reading.IsEmpty())return Trace.Reading;
    if(!M.sketch)return Hint+TEXT("Near the water, inspect the brass and sketch its winding. The brass seat, grip, wire, lens and insulation are supplied.");
    if(M.cuff.active){
        const auto Service=M.cuff.page(M);
        return Hint+FString(UTF8_TO_TCHAR(Service.c_str()));
    }
    if(M.twin.joined){
        const auto Meter=M.regulator();
        Hint+=FString(UTF8_TO_TCHAR(Meter.c_str()))+TEXT("\n");
    }
    if(M.score.selected||!M.score.draft.name.empty()||!M.score.library.empty()){
        const auto Scores=M.score.page(M,R.ScoreDepth,M.stock.core.joules)+M.waterPage()+M.atlasPage();
        Hint+=FString(UTF8_TO_TCHAR(Scores.c_str()))+TEXT("\n");
    }
    if(M.arch.core){
        const auto Passage=M.arch.page();
        Hint+=FString(UTF8_TO_TCHAR(Passage.c_str()));
    }
    if(M.race.first){
        const auto MillNote=M.race.page();
        Hint+=FString(UTF8_TO_TCHAR(MillNote.c_str()))+TEXT("\n");
    }
    const auto StarPage=R.Trip.skyPage();
    Hint+=FString(UTF8_TO_TCHAR(StarPage.c_str()))+TEXT("\n");
    if(M.fall.learned){
        const auto SprayPage=M.spray.leaf(M.works,M.site,M.peak,false);
        Hint+=FString(UTF8_TO_TCHAR(SprayPage.c_str()))+TEXT("\n");
        const auto TrailPage=M.path.leaf(M.guiding());
        Hint+=FString(UTF8_TO_TCHAR(TrailPage.c_str()))+TEXT("\n");
    }
    if(M.works.divertedMl){
        const auto Leaf=M.fall.leaf(M.works,M.site);
        Hint+=FString(UTF8_TO_TCHAR(Leaf.c_str()))+TEXT("\n");
    }
    if(!M.shaft&&!Verdant::Arbor::hasStandingCherry())
        Hint+=TEXT("Cherry · choose a loose branch. No standing sweet cherry is registered here.\n");
    if(M.works.installed){
        if(!M.works.spar.member())Hint+=TEXT("Gather a second branch. Set a table near the mill. Mount a courier or bank 1 kg of soil for a crane.\n");
        else if(!M.works.spar.courier)Hint+=TEXT("Sling parcel, cross span, receive parcel. Return empty to unlash. Catch spar stops travel.\n");
    }
    if(M.works.installed&&(!M.works.spar.member()||M.works.spar.courier)){
        const auto Thread=Aether::millLeaf(M);
        Hint+=FString(UTF8_TO_TCHAR(Thread.c_str()))+TEXT("\n");
    }
    auto PageText=M.book.page(M.air.draft,M.stock.held(41)?M.stock.core.joules:0);
    return Hint+UTF8_TO_TCHAR(PageText.c_str())+TEXT("\n")+Pack(Land);
}
static constexpr const char* Actions[]={"inspect","sketch","recover","gather 101","assemble",
    "equip","light","aim","cast","steer","bind","stow","unbind","couple","crank","uncouple","equip","autumn","updraft","gust",
    "stow","lay pair","crank","unplug line","equip","whisper","tailwind","still","vortex","cushion","tempest",
    "stow","favorite","equip","light","aim","cast","steer","bind","stow","detach core","seat core","remove focus","fit focus","disassemble","gather 102","shape","mount","wind","grip","assemble","workshop charge","equip","fairwind","stow","test float","run stream","bow light","fill header","drive mill","enable jet","stern jet","disable jet","charge wing","release wing","shed rain","prime soles","clear trail","lamp bearing","survey berth",
    "equip","pulse slow","equip","pulse even","equip","pulse quick",
    "sketch slow","sketch even","sketch quick","equip","dew stitch",
    "equip","mark path","equip","open path","equip","pour path","close path","erase path",
    "equip","fan spray","equip","spire spray","stop spray","ring cup","equip","return spray",
    "equip","sound pool","equip","star 1","equip","star 2","equip","star 3","equip","star 4",
    "equip","star 5","equip","star 6","equip","star 7","equip","star 8","equip","star 9",
    "equip","ripple","equip","light pool","equip","fold pool","equip","clear pool","equip","copy pool",
    "equip","send swallow","equip","send twins","equip","perform","end score","equip","expose",
    "equip","check arch","equip","weave arch","equip","step through","fold arch",
    "read falls","sight lip","sight tail","prove wheel","scout left","scout right",
    "dock pair","trim coil","raise coil","turn coil","align coil","open lamp","close lamp","release pair",
    "strip grip","wash grip","probe grip","drain cuff","cross wrap","refit grip","cancel cuff",
    "test bright","test low","predict high","predict split","predict low","watch 120","watch 240","stop watch"};
static constexpr int32 WorkStart=UE_ARRAY_COUNT(Actions);
static constexpr int32 ActionCount=WorkStart+1+UE_ARRAY_COUNT(Aether::Works::actions);
static const char* ActionAt(int32 Index){
    if(Index<WorkStart)return Actions[Index];
    if(Index==WorkStart+1)return "equip";
    return Aether::Works::actions[Index-WorkStart-(Index>WorkStart?1:0)];
}
// Select a field action without executing it. The old linear cycle is
// still available, including all non-spell actions and manual recovery.
static int32 ActionIndex(std::string_view Name){
    for(int32 I=0;I<ActionCount;++I)if(Name==ActionAt(I))return I;
    return INDEX_NONE;
}
static FString FollowField(FRiverbank& R,bool Page){
    R.Forget();
    const auto& M=R.Trip.model;
    const auto Step=Aether::FirstSteps::next(M);
    const auto Index=ActionIndex(Step.action);
    if(M.first.branch&&Index!=INDEX_NONE){
        R.Index=Index;R.FromPage=Page;R.Following=true;R.Wait=true;
        R.SeenStock=M.stock.graph.Revision;R.SeenRules=M.revision;R.SeenEdition=M.book.light.revision;
        return FString::Printf(TEXT("%s · %s"),UTF8_TO_TCHAR(Step.action.c_str()),UTF8_TO_TCHAR(Step.reason.c_str()));
    }
    if(M.bound&&!M.equipped){R.Index=ActionIndex("unbind");R.Wait=true;}
    return UTF8_TO_TCHAR(Step.reason.c_str());
}
static bool StillFollowing(const FRiverbank& R){
    const auto& M=R.Trip.model;
    return R.Following&&M.first.branch&&R.SeenStock==M.stock.graph.Revision&&
        R.SeenRules==M.revision&&R.SeenEdition==M.book.light.revision&&
        Aether::FirstSteps::next(M).action==ActionAt(R.Index);
}
static void EquippedForLeaf(FRiverbank& R){
    R.Index=R.Bookmark.op.empty()?R.AfterEquip:ActionIndex(R.Bookmark.op);
    R.AfterEquip=INDEX_NONE;
    R.Wait=true;
    if(R.Index==INDEX_NONE){R.Forget();R.Index=0;}
}
static FString DrawRibbon(FRiverbank& R,int32 Slot,bool Page){
    R.Forget();
    auto& Model=R.Trip.model;
    const auto Pick=R.Bookmark.pick(Model,Slot);
    if(Pick.ok){
        R.Index=ActionIndex(R.Bookmark.intent(Model));
        if(R.Index==INDEX_NONE){R.Forget();return TEXT("No field control for this leaf.");}
        R.FromPage=Page;R.Wait=true;
    }
    return UTF8_TO_TCHAR(Pick.reason.c_str());
}
FString Share(const AIsland& Land){
    if(!Sketched(Land))return {};
    const auto& M=Land.RiverLight->Trip.model;
    const auto Code=M.book.share(M.air.draft);
    return FString(UTF8_TO_TCHAR(Code.c_str()));
}
FString Edit(AIsland& Land,const FString& Action,int D){
    if(!Active(Land))return TEXT("No active bank.");
    auto& T=Land.RiverLight->Trip;
    const auto& M=T.model;
    auto& R=*Land.RiverLight;
    if(Action==TEXT("field leaves"))return FieldLeaves(Land);
    R.Forget();
    if(Action==TEXT("continue lesson")&&M.first.branch)return FollowField(R,true);
    if(Action==TEXT("measure staff"))
        return Edit(Land,M.shaft==102?TEXT("follow smooth"):TEXT("follow scarred"),0);
    const std::string Lesson=TCHAR_TO_UTF8(*Action);
    if(Aether::FirstSteps::edit(Lesson)){
        const auto Changed=T.model.submit(M.log.size()+1,Lesson);
        if(!Changed.ok||!M.first.branch)return UTF8_TO_TCHAR(Changed.reason.c_str());
        return FollowField(R,true);
    }
    if(!M.sketch)return TEXT("Sketch the winding first.");
    if(Action==TEXT("choose tie")){
        R.Editing=R.Editing%3+1;
        return FString::Printf(TEXT("Editing ribbon %d. Turn to a field spell and tie it here."),R.Editing);
    }
    if(Action==TEXT("browse")){
        constexpr int32 Count=UE_ARRAY_COUNT(Aether::Ribbons::leaves);
        R.Browsing=(R.Browsing+Count+(D<0?-1:1))%Count;
        const auto Leaf=Aether::Ribbons::label(M,Aether::Ribbons::leaves[R.Browsing].name);
        return UTF8_TO_TCHAR(Leaf.c_str());
    }
    if(Action==TEXT("tie here")||Action==TEXT("untie")){
        const auto* Name=Action==TEXT("untie")?"clear":Aether::Ribbons::leaves[R.Browsing].name;
        return Edit(Land,FString::Printf(TEXT("ribbon %d %s"),R.Editing,UTF8_TO_TCHAR(Name)),0);
    }
    if(Action.StartsWith(TEXT("find "))){
        const auto Match=Aether::Ribbons::page(M,TCHAR_TO_UTF8(*Action.Mid(5)));
        return UTF8_TO_TCHAR(Match.c_str());
    }
    if(Action.StartsWith(TEXT("draw "))){
        if(Action.Len()!=6)return TEXT("Choose a ribbon from 1 to 3.");
        return DrawRibbon(R,Action[5]-'0',true);
    }
    if(Action.StartsWith(TEXT("ribbon "))){
        auto Result=T.model.submit(M.log.size()+1,TCHAR_TO_UTF8(*Action));
        return Result.ok?FString(TEXT("Ribbons updated. Draw one to take it outside.")):FString(UTF8_TO_TCHAR(Result.reason.c_str()));
    }
    if(Action==TEXT("score depth")){
        R.ScoreDepth=(R.ScoreDepth+1)%3;
        R.TraceOpen=false;
        return R.ScoreDepth==0?TEXT("Simple"):R.ScoreDepth==1?TEXT("Advanced"):TEXT("Engineering");
    }
    const std::string ScoreEdit=TCHAR_TO_UTF8(*Action);
    if(ScoreEdit.starts_with("rehearse ")){
        const auto Preview=M.rehearsal(ScoreEdit);
        return FString(UTF8_TO_TCHAR(Preview.c_str()));
    }
    if(ScoreEdit.starts_with("meter ")||Aether::SpellScore::editCommand(ScoreEdit)){
        R.TraceOpen=false;
        if(!T.command(ScoreEdit))return TEXT("Check draft, cue order, units and limits. Previous page kept.");
        if(ScoreEdit.starts_with("learn score1 ")||ScoreEdit.starts_with("learn score2 "))return FString::Printf(
            TEXT("Copied to %d. Review before /select score %d."),int32(M.score.library.size()),int32(M.score.library.size()));
        return TEXT("Page updated. Only sealed scores can be performed.");
    }
    if(Action.StartsWith(TEXT("stars1 "))||Action.StartsWith(TEXT("wing "))){
        const std::string Code=TCHAR_TO_UTF8(*Action);
        if((!Aether::Poolglass::edition(Code)&&!Aether::Swallow::fits(M.pool,Code))||!M.pool.owner||M.pool.charge)
            return TEXT("Fold first. Enter 3–6 measured stars or a wing of three sharing one star.");
        R.StarEdition=Code;
        return Edit(Land,TEXT("ready copy pool"),0);
    }
    if(Action==TEXT("pool cursor")){
        R.StarCursor=1+(R.StarCursor+8+(D<0?-1:1))%9;
        return FString::Printf(TEXT("Star %d · %d cm. Select Toggle to ready the staff."),
            R.StarCursor,M.pool.site.cm[R.StarCursor-1]);
    }
    if(Action==TEXT("escort")){
        R.Untrack();R.Escort=!R.Escort;R.Wait=true;
        for(int32 I=1;I<WorkStart;++I){
            if(std::string_view(ActionAt(I))=="light"&&std::string_view(ActionAt(I-1))=="equip"){
                R.Index=I-1;break;
            }
        }
        return R.Escort?TEXT("Equip, select Light, aim and cast. Walk past unlit lanterns. Steer ends following."):
            TEXT("Following off. Light stays on your aim.");
    }
    if(Action.StartsWith(TEXT("ready "))){
        const FString Which=Action.Mid(6);
        for(int32 I=0;I<ActionCount;++I)if(Which==UTF8_TO_TCHAR(ActionAt(I))){
            R.Index=I;
            const std::string Name=TCHAR_TO_UTF8(*Which);
            if(!M.equipped&&((Aether::Nightwatch::action(Name)&&Name!="stop watch")||
                Aether::Ribbons::lookup(Name)||(I>0&&std::string_view(ActionAt(I-1))=="equip"))){
                R.AfterEquip=I;R.Index=ActionIndex("equip");R.FromPage=true;
            }
            R.Wait=true;
            return FString::Printf(TEXT("Selected %s. Close the journal and confirm in the world."),*Which);
        }
        return TEXT("Unknown field action.");
    }
    if(Action==TEXT("station")){
        const auto Reading=M.works.report(M.site);
        const auto Water=Position(Land,T.shore.water);
        const auto Q=Confluence::AtReach(Land,Water);
        FString Gauge=TEXT("Channel unknown · float unavailable");
        if(Q.Body==Confluence::EBody::Channel&&Q.Reach.IsSet()&&Q.DischargeM3s.IsSet()&&Q.AlongMps.IsSet())
            Gauge=FString::Printf(TEXT("Creek %d · %.3f m³/s · %.2f m/s · %.2f m deep. Float trips in reverse, at 1.5 m/s or 0.5 m depth. Closed race."),
                *Q.Reach,*Q.DischargeM3s,*Q.AlongMps,Q.DepthM);
        if(M.routedMl)Gauge+=FString::Printf(TEXT("\nRunner %d → %d · %d mm · %llu mL returned total"),
            M.lastRun.inlet,M.lastRun.tail,M.lastRun.dropMm,uint64(M.routedMl));
        if(M.works.divertedMl)Gauge+=FString::Printf(TEXT("\nStored route %d → %d · %d mm · %.3f J to workshop"),
            M.works.inlet,M.works.tail,M.works.fallMm,double(M.millMicroJ)*1.e-6);
        if(M.race.first){
            const auto Note=M.race.page();
            Gauge+=FString::Printf(TEXT("\n%s\nCell %.2f J · lamp %.2f J · heat %.2f J"),
                UTF8_TO_TCHAR(Note.c_str()),M.site.dc.cell.StoredJ,M.site.dc.light,M.site.dc.heat);
        }
        if(M.twin.joined){
            const auto Split=M.regulator();
            Gauge+=FString::Printf(TEXT("\n%s"),UTF8_TO_TCHAR(Split.c_str()));
        }
        return Gauge+TEXT("\n")+UTF8_TO_TCHAR(Reading.c_str());
    }
    if(Action==TEXT("scope")||Action==TEXT("freeze")||Action==TEXT("zoom")||Action==TEXT("trigger")){
        R.TraceOpen=Action!=TEXT("scope")||!R.TraceOpen;
        if(M.cuff.active){
            if(Action==TEXT("freeze")){
                if(R.HeldPulse)R.HeldPulse.reset();
                else if(M.cuff.sampled)R.HeldPulse=M.cuff.trace;
                else return TEXT("Probe grip before freezing a trace.");
            }
            if(Action==TEXT("zoom"))R.Span=R.Span==8?32:8;
            if(Action==TEXT("trigger"))R.Trigger=!R.Trigger;
            return FString::Printf(TEXT("Grip · %d samples · %s"),R.Span,R.Trigger?TEXT("falling edge"):TEXT("start"));
        }
        if(Action==TEXT("freeze")){
            if(R.Frozen)R.Frozen.reset();else R.Frozen=M.site.dc.probes;
        }
        if(Action==TEXT("zoom"))R.Span=R.Span==8?32:8;
        if(Action==TEXT("trigger"))R.Trigger=!R.Trigger;
        return FString::Printf(TEXT("DC probes · %d active s · %s"),R.Span,
            R.Trigger?TEXT("charge to load"):TEXT("recent samples"));
    }
    const auto& L=M.book.light;const auto& P=M.air.draft;
    std::string Cmd;
    if(Action==TEXT("wick"))Cmd="inscribe Wick 1 1";
    else if(Action==TEXT("Power")||Action==TEXT("Time"))Cmd="inscribe "+L.name+" "+
        std::to_string(L.watts+(Action==TEXT("Power")?D:0))+" "+std::to_string(L.seconds+(Action==TEXT("Time")?5*D:0));
    else if(Action==TEXT("Radius")||Action==TEXT("Sweep")||Action==TEXT("Spin"))Cmd="edit "+P.name+" "+
        std::to_string(P.radius+(Action==TEXT("Radius")?D:0))+" "+std::to_string(P.duration+(Action==TEXT("Sweep")?D:0))+
        " "+std::to_string(Action==TEXT("Spin")?-P.spin:P.spin);
    else if(Action.StartsWith(TEXT("name ")))Cmd="inscribe "+std::string(TCHAR_TO_UTF8(*Action.Mid(5)))+
        " "+std::to_string(L.watts)+" "+std::to_string(L.seconds);
    else if(Action.StartsWith(TEXT("wind ")))Cmd="edit "+std::string(TCHAR_TO_UTF8(*Action.Mid(5)))+
        " "+std::to_string(P.radius)+" "+std::to_string(P.duration)+" "+std::to_string(P.spin);
    else if(Action==TEXT("pin")||Action==TEXT("favorite")||Action==TEXT("duplicate")||Action.StartsWith(TEXT("note "))||Action.StartsWith(TEXT("recall "))||Action.StartsWith(TEXT("learn ")))
        Cmd=TCHAR_TO_UTF8(*Action);
    if(!T.command(Cmd))return TEXT("Outside the safe range, or no free bookmark. Earlier edition retained.");
    if(Cmd.starts_with("learn "))return FString::Printf(TEXT("Copied to edition %d. Use /recall %d to equip its patterns."),
        int32(M.book.copies.size()),int32(M.book.copies.size()));
    return TEXT("Edition recorded. Bound lanterns keep their original settings.");
}
void Wind(const AIsland& Land,FVector Point,FIslandSample& Sample){
    if(!IsInGameThread()||!Active(Land))return;
    const auto& R=*Land.RiverLight;
    const auto& Air=R.Trip.model.air;
    if(!Air.left||!Sample.bValid||(R.Trip.model.score.running()&&!R.ScoreConnected))return;
    const FVector Offset=(Point-R.Column)*.01;
    if(Offset.SizeSquared2D()>900.)return;
    const auto* Homes=Land.FindComponentByClass<UHomestead>();
    const double Exposure=Homes?1.-Homes->CoverAt(Point):1.;
    // The ordinary horizontal sample remains intact. Apply local shelter
    // only to the disturbance and share it across water and wing queries.
    const auto Local=R.Trip.wind({Offset.X,Offset.Y,Offset.Z},{Sample.Wind.X,Sample.Wind.Y,0},
        Exposure,(Sample.FloorZ-R.Column.Z)*.01,Sample.ServerSeconds);
    if(!Local)return;
    Sample.Wind=FVector2D(Local->x,Local->y);
    Sample.LocalVerticalMps=Local->z;
}
static bool Build(AIsland& Land,FRiverbank& R,UHomestead& Homes){
    if(!Homes.Round||!Homes.Timber||!Land.GetRootComponent())return false;
    auto Place=[&](USceneComponent* Part,USceneComponent* Parent,FVector At){
        Land.AddInstanceComponent(Part);Part->SetMobility(EComponentMobility::Movable);
        Part->SetupAttachment(Parent);Part->SetRelativeLocation(At);
        Part->RegisterComponent();R.Parts.Add(Part);
    };
    auto Shape=[&](USceneComponent* Parent,FVector At,FVector Cm,FColor Colour,bool Round=true){
        auto* Part=NewObject<UStaticMeshComponent>(&Land,NAME_None,RF_Transient);
        Part->SetStaticMesh(Round?Homes.Round.Get():Homes.Timber.Get());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetRelativeScale3D(Cm/100.);
        Part->SetMaterial(0,Homes.Finish(Colour));Place(Part,Parent,At);
        return Part;
    };
    auto* Root=Land.GetRootComponent();
    auto* Shaft=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    Place(Shaft,Root,FVector::ZeroVector);R.Shaft=Shaft;
    const FColor Cherry(115,53,33),Copper(198,117,46);
    Shape(Shaft,{0,0,-22},{3.5,3.5,114},Cherry);
    Shape(Shaft,{2,0,47},{3,3,26},Cherry)->SetRelativeRotation(FRotator(10,0,0));
    Shape(Shaft,{0,0,1},{4,4,16},{63,42,32});
    for(int I=0;I<6;++I)Shape(Shaft,{0,0,25.+I*1.5},{4,4,.7},Copper);
    R.StaffCore=Shape(Shaft,{4,0,61},{5,5,6},{133,202,194});
    R.StaffLens=Shape(Shaft,{4,0,64},{3,3,1},{219,213,160});
    for(int I=0;I<2;++I){
        auto* Nick=Shape(Shaft,{I?.45:-.45,-1.62,14.+I*3.},{.8,.8,4.},{65,32,17},false);
        Nick->SetRelativeRotation(FRotator(I?17.:-17.,0,0));R.StaffScar[I]=Nick;
    }
    Shaft->SetVisibility(false,true);
    const auto& Site=R.Trip.shore;
    // A bench-scale closed race. Reserve one reusable scene root per
    // mechanical group and keep every visual out of collision and stock.
    auto* Mill=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    Place(Mill,Root,Position(Land,Site.crystal)-Land.GetActorLocation()+FVector(-32,0,0));
    R.Mill=Mill;
    Shape(Mill,{0,0,60},{5,5,120},Cherry,false);
    Shape(Mill,{0,0,110},{32,32,3},Cherry,false);
    R.Upper=Shape(Mill,{0,0,114},{31,31,5},{51,128,141},false);
    R.Lower=Shape(Mill,{0,0,3},{31,31,5},{51,128,141},false);
    R.Ice=Shape(Mill,{0,0,6},{31,31,1},{184,218,232},false);
    R.Globe=Shape(Mill,{0,0,103},{12,12,10},{73,152,193});
    R.Ballast=Shape(Mill,{0,-18,4},{35,9,8},{93,76,52},false);
    R.Weight=Shape(Mill,{8,-10,9},{10,10,12},Copper);
    R.Cup=Shape(Mill,{-23,4,24},{7,9,1},Copper);
    R.CupNeedle=Shape(Mill,{-28,4,24},{1,1,8},Copper,false);
    for(int I=0;I<12;++I){
        auto* Bead=Shape(Mill,{-23,0,4},{1.3,1.3,2},I%3?FColor(109,187,197):FColor(216,237,216));
        Bead->SetCastShadow(false);Bead->SetVisibility(false);
        R.SprayBeads[I]=Bead;
    }
    R.Bell=Shape(Mill,{7,9,79},{9,9,10},Copper);
    Shape(Mill,{9,-8,55},{17,13,2},Copper,false);
    Shape(Mill,{10,-8,57},{11,10,2},{198,176,128});
    R.PlateGauge=Shape(Mill,{17,-8,55},{1,1,1},{224,118,46},false);
    R.Cinder=Shape(Mill,{0,0,0},{3,3,3},{255,155,46});
    R.Fire=Shape(Mill,{-12,15,10},{6,6,9},{237,107,17});
    R.Gutter=Shape(Mill,{-12,-21,7},{12,4,2},{51,128,141},false);
    R.Shutter=Shape(Mill,{-12,-11,28},{13,16,1},Copper,false);
    R.Header=Shape(Mill,{-23,0,114},{9,20,6},{63,139,158},false);
    R.Basin=Shape(Mill,{-23,0,4},{9,20,6},{63,139,158},false);
    R.DropBead=Shape(Mill,{0,0,0},{2,2,3},{118,193,181});
    R.DropBead->SetVisibility(false);
    R.Crop=Shape(Mill,{-12,-10,13},{5,6,18},{87,130,49});
    auto* Track=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    Place(Track,Mill,{-17,0,8});R.Rail=Track;
    for(double Offset:{-5.,5.})for(double Side:{-1.,1.})
        Shape(Track,{Offset,Side*15.,10},{1.5,36,1.5},Copper,false)
            ->SetRelativeRotation(FRotator(0,0,Side*33.69));
    R.Cart=Shape(Track,{0,-30,2},{14,15,3},Cherry,false);
    auto* Mast=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    Place(Mast,Mill,{-17,-30,8});R.Mast=Mast;
    auto* Cabin=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    Place(Cabin,Mast,{0,0,2});R.Cabin=Cabin;
    for(double Side:{-1.,1.}){
        Shape(Mast,{Side*12,0,113},{1,1,226},Copper,false);
        Shape(Cabin,{Side*10,0,8},{1,14,16},Cherry,false);
    }
    Shape(Mast,{0,0,226},{26,3,3},Copper,false);
    Shape(Mast,{0,30,226},{4,60,3},Copper,false);
    for(double Side:{-12.,12.})Shape(Mast,{Side,60,113},{1,1,226},Copper,false);
    Shape(Mast,{0,60,226},{26,3,3},Copper,false);
    Shape(Cabin,{0,0,0},{22,16,2},Cherry,false);
    Shape(Cabin,{0,0,17},{23,17,2},Copper,false);
    R.SparBeam=Shape(Mill,{-32,0,60},{3.8,140,3.8},Cherry,false);
    R.SparBand=Shape(Mill,{-32,0,60},{5,7,5},Copper,false);
    R.Parcel=Shape(Mill,{10,0,10},{8,8,8},{189,166,119},false);
    auto* Wheel=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    Place(Wheel,Mill,{12,0,48});R.Runner=Wheel;
    for(int I=0;I<8;++I){
        const double A=I*UE_PI/4.;
        Shape(Wheel,{0,19.*FMath::Cos(A),19.*FMath::Sin(A)},{12,5,7},Copper,false)
            ->SetRelativeRotation(FRotator(0,0,-I*45.));
        if(I<4)Shape(Wheel,{},{3,38,2},Cherry,false)->SetRelativeRotation(FRotator(0,0,-I*45.));
    }
    auto* Ghost=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    Place(Ghost,Mill,{-30,0,0});R.Image=Ghost;
    Shape(Ghost,{0,0,32},{18,18,64},{98,139,169});
    Shape(Ghost,{0,0,66},{24,24,6},{144,190,193});
    for(int I=0;I<4;++I)Shape(Ghost,{I<2?8.:-8.,I%2?8.:-8.,72},{5,5,9},{144,190,193},false);
    Mill->SetVisibility(false,true);
    R.Mount=Shape(Root,Position(Land,Site.crystal)-Land.GetActorLocation()+FVector(0,0,5),{24,19,10},Copper,false);
    const auto From=Position(Land,Site.crystal)+FVector(0,0,15);
    const auto To=Position(Land,Site.lamp)+FVector(0,0,20);
    for(int I=0;I<2;++I){
        auto* Wire=Shape(Root,(From+To)*.5-Land.GetActorLocation()+FVector(0,0,I*1.5),
            {FVector::Distance(From,To),.65,.65},I?Copper:FColor(51,36,23),false);
        Wire->SetRelativeRotation((To-From).Rotation());
        R.Leads[I]=Wire;
    }
    R.Stone=Shape(Root,Position(Land,Site.crystal)-Land.GetActorLocation()+FVector(0,0,15),{8,9,14},{122,209,191});
    R.DockRing=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    Place(R.DockRing.Get(),Root,Position(Land,Site.crystal)-Land.GetActorLocation()+FVector(0,0,15));
    for(int I=0;I<12;++I){
        const double A=I*UE_PI/6.;
        Shape(R.DockRing.Get(),{7.*FMath::Cos(A),7.*FMath::Sin(A),0},{1.,3.9,1.},
            I==0?FColor(240,202,112):Copper,false)->SetRelativeRotation(FRotator(0,30.*I,0));
    }
    // The stand is a view of the two removed components. No item actor
    // and no local timer. Brass needle shows useful energy per pulse.
    auto* Stand=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    R.SealStand=Stand;
    Place(Stand,Root,From-Land.GetActorLocation());
    Shape(Stand,{0,0,-1},{16,4,4},{63,42,32});
    for(int Side:{-1,1}){
        Shape(Stand,{7.*Side,0,-2},{1,5,6},Copper,false);
        Shape(Stand,{4.*Side,0,-1},{1,4.2,4.2},{185,157,111});
    }
    Shape(Stand,{0,0,-1},{.7,4.4,4.4},{204,182,133})->SetRelativeRotation(FRotator(32,0,0));
    R.SealTie=Shape(Stand,{0,0,-1},{.7,4.4,4.4},{204,182,133});
    R.SealTie->SetRelativeRotation(FRotator(-32,0,0));
    Shape(Stand,{0,-5,-4},{5,5,1.8},Copper);
    R.Drip=Shape(Stand,{0,-5,-3.3},{4,4,1.1},{63,139,158});
    R.Needle=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    Place(R.Needle.Get(),Stand,{0,2,1});
    Shape(R.Needle.Get(),{0,0,3},{.4,.4,6},Copper,false);
    Shape(R.Needle.Get(),{0,0,6},{1,1,1},{244,210,119});
    Stand->SetVisibility(false,true);
    R.CrankArm=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
    Place(R.CrankArm.Get(),Root,Position(Land,Site.crystal)-Land.GetActorLocation()+FVector(15,0,14));
    Shape(R.CrankArm.Get(),{0,0,4},{2,2,10},Copper,false);
    Shape(R.CrankArm.Get(),{3,0,8},{3,3,8},Cherry)->SetRelativeRotation(FRotator(90,0,0));
    Shape(Root,Position(Land,Site.crystal)-Land.GetActorLocation()+FVector(12,0,10),{3,4,14},Copper,false);
    auto Branch=[&](double Side,FColor Tone){
        auto* Twig=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
        Place(Twig,Root,Position(Land,Site.twig)-Land.GetActorLocation()+FVector(Side,0,4));
        Shape(Twig,FVector::ZeroVector,{4,4,136},Tone);
        Twig->SetRelativeRotation(FRotator(0,0,90));return Twig;
    };
    R.Scar=Branch(-6,Cherry);R.Smooth=Branch(6,{154,97,62});
    // Split scar belongs to the branch. Hiding its parent hides both marks.
    for(int Side:{-1,1}){
        auto* Cut=Shape(R.Scar.Get(),{.5*Side,1.7,10.+Side*2.},{1.,1.,8.},{79,43,30},false);
        Cut->SetRelativeRotation(FRotator(17.*Side,0,0));
    }
    for(int I=0;I<6;++I){
        auto* Stem=NewObject<USceneComponent>(&Land,NAME_None,RF_Transient);
        Place(Stem,Root,Position(Land,Site.twig)-Land.GetActorLocation()+FVector(14.+I*1.8,I%2?3.:-3.,0));
        const double Tall=22.+(I*7)%15;
        Shape(Stem,{0,0,Tall*.5},{.8,.8,Tall},{91,104,47});
        Shape(Stem,{0,0,Tall},{1.7,1.7,6},{136,97,49});
        R.Reeds.Add(Stem);
    }
    R.Pebble=Shape(Root,FVector::ZeroVector,{9,7,6},{89,83,74});
    for(int I=0;I<10;++I){
        auto* Arc=Shape(Root,FVector::ZeroVector,{1,6,.3},{169,203,197},false);
        Arc->SetCastShadow(false);Arc->SetVisibility(false);R.Ripples.Add(Arc);
    }
    auto Glow=[&](){
        auto* Part=NewObject<UPointLightComponent>(&Land,NAME_None,RF_Transient);
        Part->SetLightColor(FLinearColor(1.f,.53f,.17f));Part->SetAttenuationRadius(320);
        Part->SetCastShadows(false);Place(Part,Root,FVector::ZeroVector);
        auto* Centre=Shape(Part,FVector::ZeroVector,{3,3,5},{250,194,87});
        Centre->SetMaterial(0,Homes.LanternGlass());
        Part->SetVisibility(false,true);return Part;
    };
    R.Spark=Glow();R.Pool=Glow();
    R.SkyLight=Glow();
    R.SkyLight->SetAttenuationRadius(135.f);
    R.SkyLight->SetLightColor(FLinearColor(.42f,.82f,1.f));
    for(auto& Seed:R.Threshold){
        auto* Bud=Shape(Root,FVector::ZeroVector,{3,3,5},{255,188,92});
        Bud->SetCastShadow(false);Bud->SetMaterial(0,Homes.LanternGlass());
        Bud->SetVisibility(false);Seed=Bud;
    }
    for(auto& Slit:R.Shutters){
        auto* Strip=Shape(Root,FVector::ZeroVector,{7,1,1},{253,201,112});
        Strip->SetCastShadow(false);
        Strip->SetMaterial(0,Homes.LanternGlass());
        Strip->SetVisibility(false);
        Slit=Strip;
    }
    for(auto& Star:R.Stars){
        auto* Dot=Shape(Root,FVector::ZeroVector,{4,4,2},{223,238,249});
        Dot->SetCastShadow(false);Dot->SetMaterial(0,Homes.LanternGlass());
        Dot->SetVisibility(false);Star=Dot;
    }
    return true;
}
static bool FreeKeys(const AHorizonController& PC,const FRiverbank& R){
    if(R.Act==R.Next||R.Back==R.Next||R.Back==R.Act)return false;
    for(const auto& Entry:AHorizonController::Bindings()){
        const auto Key=PC.BoundKey(Entry.Original);
        if(Key==R.Act||Key==R.Next||Key==R.Back)return false;
    }
    return true;
}
// A single aimed patch, never a search across the island on Tick. The
// heightfield alone cannot prove overhead rock or authorize construction.
static FString ScoutLedge(AIsland& Land,ACharacter& Walker,const Aether::Reach& Trip,
    const Aether::FallLine::Site& Site,FVector Eye,FRotator View,bool Left){
    using Bed=Aether::MillLedge;
    if(!Current(Land)||!Walker.HasAuthority()||Eye.ContainsNaN()||View.ContainsNaN()||
       !Bed::authorized(Trip,Aether::Custody::Maker,Site))return TEXT("Stow and sight the original lip first.");
    const auto Brass=Position(Land,Trip.shore.crystal);
    FCollisionQueryParams Filter(SCENE_QUERY_STAT(MillLedgeSurvey),false,&Walker);
    FHitResult Hit;
    auto* Scene=Land.GetWorld();
    if(!Scene||!Scene->LineTraceSingleByChannel(Hit,Eye,Eye+View.Vector()*650.,ECC_Visibility,Filter)||
       Hit.GetActor()!=&Land||!Hit.GetComponent()||!Hit.GetComponent()->IsA<UGenesisTerrain>()||
       Hit.ImpactPoint.ContainsNaN()||FVector::Dist(Brass,Hit.ImpactPoint)>900.)
        return TEXT("Aim down at exposed ground beside the inlet.");
    const auto Here=Hit.ImpactPoint-Brass;
    const auto Lip=Site.lip;
    const FVector2D Across(Here.X-Lip.x,Here.Y-Lip.y);
    const FVector2D Flow(Site.tail.x-Lip.x,Site.tail.y-Lip.y);
    // UE +Y is right when facing +X.
    const double Side=(Flow.X*Across.Y-Flow.Y*Across.X)/Flow.Size();
    if((Left?-Side:Side)<100.||Across.Size()>350.)
        return TEXT("Face downstream. Aim on the chosen bank, 1 to 3.5 m from the lip.");
    auto Ground=[&](int X,int Y)->Aether::SurveyPoint{
        const auto Sample=Land.SampleEnvironment(Brass+FVector(X,Y,0));
        const auto Water=Confluence::FromEnvironment(Land.WorldId,Sample);
        if(Water.Body==Confluence::EBody::Outside||FMath::Abs(Sample.FloorZ-Brass.Z)>900.)return {};
        return {true,Water.Body!=Confluence::EBody::Dry,FMath::RoundToInt(Sample.FloorZ-Brass.Z)};
    };
    const auto Feet=Walker.GetActorLocation()-FVector(0,0,Walker.GetCapsuleComponent()->GetScaledCapsuleHalfHeight())-Brass;
    if(Feet.ContainsNaN()||Feet.Size()>2400.)return TEXT("Stand on the service side.");
    const Bed::Point Stand{FMath::RoundToInt(Feet.X),FMath::RoundToInt(Feet.Y),FMath::RoundToInt(Feet.Z)};
    auto Patch=Bed::inspect(Lip,{FMath::RoundToInt(Here.X),FMath::RoundToInt(Here.Y),0},Ground);
    Patch.left=Left;Patch.checked=1;
    Patch.wet=Patch.stop==Bed::Stop::Wet;Patch.uneven=Patch.stop==Bed::Stop::Uneven;
    if(!Patch.near(Stand)){
        const auto Note=Patch.page(Stand);
        return UTF8_TO_TCHAR(Note.c_str());
    }
    const auto Dry=Ground(Stand.x,Stand.y);
    if(!Dry.valid||Dry.wet||FMath::Abs(Stand.z-Dry.height)>8)return TEXT("Stand on dry ground.");
    if(Patch.occupied(Trip.model))return TEXT("This footprint overlaps the practice mill.");
    HomeField::FRequest Request;
    Request.Aim=Hit.ImpactPoint;
    Request.Half=FVector2D(Bed::halfX,Bed::halfY);
    Request.Height=Bed::height;
    Request.Access=FVector(Stand.x<Patch.centre.x?-32.:32.,0.,60.);
    const auto Fit=HomeField::Query(Land,Walker,Request);
    if(!Fit.Valid())return Fit.Why();
    if(Fit.Bed!=HomeField::EBed::Ground||Fit.World!=Land.WorldId||Fit.Digest!=Land.Digest)
        return TEXT("Use one original ground surface.");
    const FVector Intake=Brass+FVector(Lip.x,Lip.y,Lip.z);
    const auto Feed=Fit.Sole+FVector(0,0,30);
    if(FVector::Dist(Feed,Intake)>350.||Scene->SweepTestByChannel(Feed,Intake+FVector(0,0,10),
        FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(4.f),Filter))
        return TEXT("The intake run is long or blocked.");
    // Re-read the channel from this support, never infer connectivity
    // from the practice mount. No turn or withdrawal during a survey.
    FVector Source,Outlet;
    uint64 When=0;
    Confluence::Stroke Span;
    if(!Land.ReadRunner(Land.WorldId,Land.Digest,Intake,Feed,true,Span,Source,Outlet,When)||
       Source.ContainsNaN()||Outlet.ContainsNaN()||FVector::Dist(Source,Intake)>1.||
       FVector::Dist(Outlet,Brass+FVector(Site.tail.x,Site.tail.y,Site.tail.z))>1.)
        return TEXT("No matching downstream return from this bed.");
    auto Candidate=Site;
    Candidate.span=Span;
    if(!Candidate.matches(Site)||!Trip.model.race.second)
        return TEXT("Sight the same downstream tail before checking for shelter.");
    // Reject generic scenery and player-built roofs. A collision witness
    // is only a clue, even when the roof and back are the same rock.
    FHitResult Roof,Back;
    const auto Head=Walker.GetActorLocation()-FVector(0,0,Walker.GetCapsuleComponent()->GetScaledCapsuleHalfHeight())+FVector(0,0,185);
    const auto Inward=(Head-Intake).GetSafeNormal2D();
    if(!Scene->LineTraceSingleByChannel(Roof,Head,Head+FVector(0,0,215),ECC_Pawn,Filter)||
       !Scene->LineTraceSingleByChannel(Back,Head,Head+Inward*180.,ECC_Pawn,Filter)||
       Roof.GetActor()!=&Land||Roof.GetComponent()!=Back.GetComponent()||Roof.Item<0||Roof.Item!=Back.Item||
       Roof.ImpactNormal.Z>-.35||FMath::Abs(Back.ImpactNormal.Z)>.65)
        return TEXT("Footing checks passed. No continuous overhanging rock and back wall here.");
    const auto* Rock=Cast<UInstancedStaticMeshComponent>(Roof.GetComponent());
    if(!Rock||!Land.Boulder||Rock->GetStaticMesh()!=Land.Boulder.Get()||Roof.Item>=Rock->GetInstanceCount())
        return TEXT("No registered natural overhang.");
    if(!Fit.SamePlacement(HomeField::Query(Land,Walker,Request)))return TEXT("Ground changed. Check again.");
    return FString::Printf(TEXT("Rock shelter candidate · %d mm to reach %d. Curtain and workshop rights unverified. Nothing placed."),
        Span.dropMm,Span.tail);
}
// Read-only siting. Sample the same 4.8 m swept footprint as the long
// hull. No object, entitlement or saved pad is created by this check.
static FString ReadBerth(AIsland& Land,ACharacter& Walker,const FRotator& View){
    if(View.ContainsNaN())return TEXT("Look toward the proposed berth.");
    const FRotator Yaw(0.,View.Yaw,0.);
    const FVector Center=Walker.GetActorLocation()+Yaw.Vector()*420.;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(AetherBerthSurvey),false,&Walker);
    const auto Ground=Land.SampleEnvironment(Center);
    if(!Ground.bValid||!FMath::IsFinite(Ground.FloorZ))return TEXT("Ground unavailable here.");
    const FVector Aim(Center.X,Center.Y,Ground.FloorZ+40.);
    if(Land.GetWorld()->LineTraceTestByChannel(Walker.GetPawnViewLocation(),Aim,ECC_Visibility,Query))
        return TEXT("Step around the obstruction and face the berth.");
    auto Sample=[&](int X,int Y){
        const auto Site=Land.SampleEnvironment(Center+Yaw.RotateVector(FVector(X,Y,0.)));
        if(!Site.bValid||(Site.Water.Valid&&!FMath::IsFinite(Site.Water.SurfaceZ)))return Aether::Footing{};
        return Aether::Footing{true,Site.Water.Valid&&Site.Water.SurfaceZ>Site.FloorZ,Site.FloorZ};
    };
    auto Occupied=[&](double Bottom,double Width,double Half){
        const FVector At(Center.X,Center.Y,Bottom+Half);
        const auto Box=FCollisionShape::MakeBox(FVector(Width,Width,Half));
        for(auto Channel:{ECC_Pawn,ECC_Visibility})
            if(Land.GetWorld()->OverlapBlockingTestByChannel(At,Yaw.Quaternion(),Channel,Box,Query))return true;
        return false;
    };
    switch(Aether::surveyBerth(Sample,Occupied)){
        case Aether::BerthFit::Water:return TEXT("Water under the hull. Step inland.");
        case Aether::BerthFit::Grade:return TEXT("More than 23 cm of fall. Try flatter ground.");
        case Aether::BerthFit::Blocked:return TEXT("Keep the 4.8 m sweep and overhead space clear.");
        case Aether::BerthFit::Clear:return TEXT("Dry and clear 4.2 m ahead. Survey only. No world hull delivery.");
        default:return TEXT("Ground samples missing. Try closer to the bank.");
    }
}
static bool FitsTray(AIsland& Land,const FRiverbank& R,ACharacter& Walker){
    const FVector Base=Position(Land,R.Trip.shore.crystal)+FVector(-32,0,0);
    for(const double X:{-19.,19.})for(const double Y:{-20.,20.}){
        const auto S=Land.SampleEnvironment(Base+FVector(X,Y,0));
        if(!S.bValid||FMath::Abs(S.FloorZ-Base.Z)>5.||(S.Water.Valid&&S.Water.SurfaceZ>S.FloorZ))return false;
    }
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ShoreMillFit),false,&Walker);
    return !Land.GetWorld()->OverlapBlockingTestByChannel(Base+FVector(0,0,66),FQuat::Identity,
        ECC_Visibility,FCollisionShape::MakeBox(FVector(20,24,59)),Query);
}
// The two pads belong to the same physically installed rig. Recheck
// collision on reservation and on arrival, even when a save held the mark.
static bool PadClear(AIsland& Land,const FRiverbank& R){
    const auto& S=R.Trip.model.site;
    const auto To=Position(Land,R.Trip.shore.crystal)+FVector(-49,S.away?-30.:30.,14);
    const auto Ground=Land.SampleEnvironment(To);
    if(!Ground.bValid||Ground.FloorZ>To.Z-5||
       (Ground.Water.Valid&&Ground.Water.SurfaceZ>To.Z-5))return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(AetherLanding),false);
    return !Land.GetWorld()->OverlapBlockingTestByChannel(To,FQuat::Identity,ECC_Visibility,
        FCollisionShape::MakeBox(FVector(5,5,5)),Query);
}
static Aether::Channel ChannelAt(const AIsland& Land,const FRiverbank& R){
    const auto Q=Confluence::AtReach(Land,Position(Land,R.Trip.shore.water));
    if(Q.World!=Land.WorldId||Q.Body!=Confluence::EBody::Channel||
       !Q.DischargeM3s.IsSet()||!Q.AlongMps.IsSet()||!Q.Reach.IsSet())return {};
    return {Identity(Q.World),Land.Digest,Identity(R.Lamp),*Q.Reach,
        *Q.DischargeM3s,*Q.AlongMps,Q.DepthM,true};
}
static bool TakeStroke(const FGuid& World,FRiverbank& R,double Joules){
    using namespace Confluence::PortV1;
    const auto& M=R.Trip.model;
    if(!World.IsValid()||M.stock.graph.World!=Identity(World)||M.host!=Identity(R.Lamp))return false;
    if(M.works.upperG!=5000||M.site.pondG!=0)return false;
    FGuid Tail=R.Lamp;Tail.D^=0x5a291a73;
    const uint64 Rev=uint64(M.works.cycles);
    FStore Upper{World,R.Lamp,Rev,5000000,5000000,Aether::Works::head,.1};
    FStore Lower{World,Tail,Rev,0,5000000,0.,.1};
    if(!R.Outlet)R.Outlet=MakeUnique<FShaftPort>(Upper,Lower);
    const auto Flow=R.Outlet->Advance(++R.Stroke,Upper,Lower,{World,Upper.Id,Lower.Id,Rev,Rev,1.,.005,.005,0.,.8});
    return Flow.IsSet()&&Flow->SignedUL==5000000&&Upper.VolumeUL==0&&Lower.VolumeUL==5000000&&
        FMath::Abs(Flow->AvailableJ-.8*Aether::Works::potential)<1.e-7&&
        R.Outlet->TakeJ(R.Stroke,M.host,Upper,Lower,Joules);
}
// One existing hand-paid emitter. Eligibility comes from the current
// Homestead ledger. This never writes an assembly or binds another socket.
static FVector EscortPoint(AIsland& Land,UHomestead& Homes,FRiverbank& R,ACharacter& Walker,
                           FVector Tip,double Time,bool Reduced)
{
    const FVector Forward=Walker.GetActorForwardVector(),Right=Walker.GetActorRightVector();
    const FVector Eye=Walker.GetPawnViewLocation();
    const auto Clear=[&](FVector A,FVector B){
        FCollisionQueryParams Trace(SCENE_QUERY_STAT(AetherEscort),false,&Walker);
        return !Land.GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(4.f),Trace);
    };
    const auto Point=[&](FGuid Id,FVector& Out){
        if(!Id.IsValid()||!Homes.HasLightRoom()||(Id==R.Lamp&&(R.Trip.model.bound||R.Trip.model.leadCm)))return false;
        auto* Lamp=Homes.PlacedLantern(Id);
        if(!Lamp||Lamp->Piece.Active||HomeRules::Packed(Lamp->Piece))return false;
        Out=Lamp->GetActorLocation()+FVector(0,0,38);
        return FVector::DistSquared(Tip,Out)<280.*280.&&
            FVector::DotProduct(Forward,Out-Eye)>-35.&&Clear(Tip,Out);
    };
    if(Time>=R.SearchAt||Time<R.GuidedAt){
        R.SearchAt=Time+.20;
        FGuid Chosen{};
        double Best=280.*280.;
        int32 Checks=0;
        for(const auto& Item:Homes.State().Pieces){
            if(Item.Kind!=EHomeKind::Lantern||Item.Active||HomeRules::Packed(Item)||
               FVector::DistSquared(Tip,Land.GetActorLocation()+Item.At)>325.*325.)continue;
            if(++Checks>12)break;
            FVector At;
            if(!Point(Item.Id,At))continue;
            // A small hysteresis keeps an equidistant pair from flickering.
            const double Cost=FVector::DistSquared(Tip,At)*(R.NextLantern==Item.Id ? .8 : 1.);
            if(Cost<Best){Best=Cost;Chosen=Item.Id;}
        }
        R.NextLantern=Chosen;
    }
    FVector Goal;
    if(!Point(R.NextLantern,Goal)){
        Goal=Tip;
        for(const double Side:{.45,-.45,1.,-1.}){
            const auto Test=Eye+Forward*(115.-55.*FMath::Abs(Side))+Right*(90.*Side)+FVector(0,0,12);
            if(Clear(Tip,Test)&&Clear(Eye,Test)){Goal=Test;break;}
        }
    }
    const double Dt=Time-R.GuidedAt;
    R.GuidedAt=Time;
    if(Reduced)return Goal;
    const auto Last=R.Spark->GetComponentLocation();
    const auto From=Dt>0.&&Dt<=.25&&FVector::DistSquared(Last,Tip)<300.*300.&&Clear(Tip,Last)?Last:Tip;
    const auto Step=From+(Goal-From).GetClampedToMaxSize(350.*FMath::Clamp(Dt,0.,.10));
    if(Clear(From,Step)&&Clear(Tip,Step))return Step;
    return From+(Tip-From).GetClampedToMaxSize(35.);
}
static Aether::Pilot PilotOf(ADugout& Boat,AController& Driver){
    return {Identity(Boat.WorldIdentity()),Identity(Boat.CraftIdentity()),Driver.GetUniqueID(),
        Boat.CrewGeneration(),Boat.Crew(),true,true};
}
float MantleRain(const AIsland& Land,const AActor* Wearer,float Rain){
    if(!Wearer||!Active(Land)||Land.RiverLight->Reader.Get()!=Wearer)return Rain;
    const auto& M=Land.RiverLight->Trip.model;
    return Rain-float(M.trail.runoff(Rain));
}
static void ApproachGround(AIsland& Land,ACharacter& Walker,Aether::Session& M){
    auto* Move=Walker.GetCharacterMovement();
    const auto* Clothes=Walker.FindComponentByClass<UExplorerAttire>();
    if(!Clothes||!(Clothes->Worn&2)||!Walker.HasAuthority()||!Move||!Move->IsFalling()||
       Move->Velocity.Z> -200.||Walker.IsPlayingRootMotion()||Walker.GetAttachParentActor())return;
    const auto Feet=Walker.GetActorLocation()-FVector(0,0,Walker.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(AetherSoles),false,&Walker);
    if(!Land.GetWorld()->LineTraceSingleByChannel(Hit,Feet,Feet-FVector(0,0,50),ECC_Pawn,Query)||
       Hit.bStartPenetrating||!Move->IsWalkable(Hit)||!Hit.GetComponent()||
       Hit.GetComponent()->IsSimulatingPhysics())return;
    // The generated Headland is a runtime procedural root. A movable
    // component flag alone does not tell us whether the terrain moves.
    if(Hit.GetComponent()==Land.GetRootComponent()){
        if(!Land.GetVelocity().IsNearlyZero())return;
    }else if(Hit.GetComponent()->Mobility!=EComponentMobility::Static)return;
    const auto Contact=Land.SampleEnvironment(Hit.ImpactPoint);
    if(!Contact.bValid||(Contact.Water.Valid&&Contact.Water.SurfaceZ>=Hit.ImpactPoint.Z))return;
    M.arrest(Move->Mass,-Move->Velocity.Z*.01,Hit.Distance*.01,[&](Aether::Trail::Arrest Pad){
        Move->AddImpulse(FVector(0,0,100.*Pad.impulse),false);
        return true;
    });
}
double HarnessKg(AIsland& Land,ACharacter& Player){
    if(!Active(Land)||Land.RiverLight->Reader.Get()!=&Player)return 0;
    return Aether::WingCell::payload(Land.RiverLight->Trip.model);
}
void CutWing(AIsland& Land,ACharacter& Player){
    if(Land.RiverLight&&Land.RiverLight->Reader.Get()==&Player)Land.RiverLight->Cell={};
}
FVector WingAssist(AIsland& Land,ACharacter& Player,const Kestrel::MovementProposal& Accepted,
        const Kestrel::FrameInput& Input,double MassKg,double Rain){
    if(!Active(Land)||Land.RiverLight->Reader.Get()!=&Player||Input.World!=Land.GetUniqueID()||
       Input.RigId!=Player.GetUniqueID()||!Player.HasAuthority())return FVector::ZeroVector;
    auto& R=*Land.RiverLight;
    auto* PC=Cast<AHorizonController>(Player.GetController());
    const auto* HUD=PC?Cast<AWayfinderHUD>(PC->GetHUD()):nullptr;
    if(!HUD||HUD->IsFieldMenuOpen()||HUD->GuideOpen||HUD->IsGestureWheelOpen()||
       HUD->DeviceActive()||HUD->ConstructionActive()||PC->bShowMouseCursor||!Player.InputEnabled()){
        R.Cell={};return FVector::ZeroVector;
    }
    const auto A=R.Cell.thrust(R.Trip.model,Accepted,Input,MassKg,Rain);
    return FVector(A.x,A.y,A.z);
}
double Stern(AIsland& Land,ADugout& Boat,double Now,double Dt,bool Wet){
    if(!Active(Land)||Boat.Island()!=&Land||!(Now>=0.&&Now<1.e15))return 0;
    auto& R=*Land.RiverLight;
    if(!R.Jet.pressing)return 0;
    auto* C=R.Reader.Get();
    auto* PC=C?Cast<AHorizonController>(C->GetController()):nullptr;
    auto* HUD=PC?Cast<AWayfinderHUD>(PC->GetHUD()):nullptr;
    FVector Socket;
    if(!HUD||HUD->IsFieldMenuOpen()||HUD->GuideOpen||HUD->IsGestureWheelOpen()||
       HUD->DeviceActive()||HUD->ConstructionActive()||PC->GetViewTarget()!=C||
       PC->IsPaused()||PC->bShowMouseCursor||!C->InputEnabled()||PC->IsInputKeyDown(R.Back)||
       !PC->IsInputKeyDown(R.Act)||!FreeKeys(*PC,R)||!Boat.SoloBow(*C,Socket)){
        R.Jet.reset();return 0;
    }
    return R.Jet.supply(R.Trip.model,PilotOf(Boat,*PC),uint64(Now*1000.),Dt,Wet);
}
void Step(AIsland& Land,double Time){
    if(!Current(Land)){Release(Land);return;}
    auto& R=*Land.RiverLight;
    auto& T=R.Trip;
    auto& M=T.model;
    if(!M.awake)return;
    auto* H=Land.FindComponentByClass<UHomestead>();
    if(!H||!(Time>=0.&&Time<1.e15)){Interrupt(Land);return;}
    auto* Lamp=H->PlacedLantern(R.Lamp);
    const bool Present=Lamp&&!HomeRules::Packed(Lamp->Piece);
    const FVector Delta=Present?Lamp->Piece.At-FVector(T.shore.lamp.x,T.shore.lamp.y,T.shore.lamp.z):FVector::ZeroVector;
    const bool Open=Present&&H->State().World==Land.WorldId&&Lamp->Piece.Id==R.Lamp&&
        T.liveSocket(Identity(Land.WorldId),Identity(R.Lamp),Present,!Lamp->Piece.Active,
            H->HasLightRoom(),H->CollisionReady(),Delta.X,Delta.Y,Delta.Z);
    auto PathClear=[&](){
        if(!Open||!Lamp->Piece.At.Equals(FVector(T.shore.lamp.x,T.shore.lamp.y,T.shore.lamp.z),1.))return false;
        FHitResult Hit;FCollisionQueryParams Query(SCENE_QUERY_STAT(ShoreWire),false,Lamp);
        return !Land.GetWorld()->LineTraceSingleByChannel(Hit,
            Position(Land,T.shore.crystal)+FVector(0,0,15),
            Position(Land,T.shore.lamp)+FVector(0,0,20),ECC_Visibility,Query);
    };
    auto FlightClear=[&](){
        if(!H->CollisionReady()||!PathClear())return false;
        const auto Origin=Position(Land,T.shore.crystal);
        const FVector Raise(0,0,85);
        FVector From=Origin;
        const auto* Viewer=Land.GetWorld()->GetFirstPlayerController();
        FCollisionQueryParams Query(SCENE_QUERY_STAT(SwallowWay),false,Viewer?Viewer->GetPawn():nullptr);
        for(int I=0;I<M.path.count;++I){
            const auto P=M.path.points[I];
            const auto To=Origin+FVector(P.x,P.y,P.z);
            const auto Site=Land.SampleEnvironment(To);
            if(!Site.bValid||!FMath::IsFinite(Site.FloorZ)||FMath::Abs(Site.FloorZ-To.Z)>8.||
               (Site.Water.Valid&&Site.Water.SurfaceZ>Site.FloorZ)||
               Land.GetWorld()->SweepTestByChannel(From+Raise,To+Raise,FQuat::Identity,
                   ECC_Visibility,FCollisionShape::MakeSphere(9.f),Query))return false;
            From=To;
        }
        Query.AddIgnoredActor(Lamp);
        return !Land.GetWorld()->SweepTestByChannel(Origin+Raise,Lamp->GetActorLocation()+FVector(0,0,20),
            FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(9.f),Query);
    };
    const bool Connected=M.bird.flying()?FlightClear():((M.leadCm||M.path.held())?PathClear():Open);
    // A restored score is fixed to the original lantern, never to the
    // viewer. Suppress the field while the host cannot validate contact.
    const bool SocketPresent=Open;
    // Stored water needs its own runner, even when no new flow is taken.
    const auto OriginalInlet=[&](){
        const auto Q=ChannelAt(Land,R);
        return Q.current&&Q.world==M.stock.graph.World&&Q.terrain==T.terrain&&
            Q.socket==M.host&&Q.segment==M.works.inlet;
    };
    R.ScoreConnected=SocketPresent&&(!M.watering()||OriginalInlet());
    if(M.score.running())R.Column=Position(Land,T.shore.lamp);
    // The bench is a work surface, never a timber grant. Require an
    // unobstructed long edge on a real, host-built piece for assembly.
    auto BenchReady=[&](const ACharacter& Worker){
        const auto& Ledger=H->State();
        if(Ledger.World!=Land.WorldId||!H->CollisionReady())return false;
        for(const auto& Piece:Ledger.Pieces){
            if(!HomeRules::Table(Piece.Kind)||!UHomeBuilder::Offers(Piece.Kind)||
               Piece.Builder!=UHomestead::Host()||!Piece.Id.IsValid())continue;
            // The camp table supports 124 cm. Leave at most ten cm
            // overhang at each end and check the entire 140 cm envelope.
            const auto Bounds=HomeRules::Bounds(Piece.Kind);
            if(Bounds.X<60.)continue;
            const FVector Work=Land.GetActorLocation()+Piece.Point(0,0,Bounds.High+6.);
            const FVector EyePoint=Worker.GetPawnViewLocation();
            if(FVector::DistSquared(Work,EyePoint)>300.*300.||
               FVector::DistSquared(Work,Position(Land,T.shore.crystal))>400.*400.)continue;
            FCollisionQueryParams Check(SCENE_QUERY_STAT(AetherBench),false,&Worker);
            if(Land.GetWorld()->LineTraceTestByChannel(EyePoint,Work,ECC_Visibility,Check))continue;
            if(!Land.GetWorld()->OverlapBlockingTestByChannel(Work,Piece.Facing().Quaternion(),
                ECC_Visibility,FCollisionShape::MakeBox(FVector(70,3,3)),Check))return true;
        }
        return false;
    };
    auto SparClear=[&](bool Unload){
        // A missing lantern stops new dispatch. Permit only a local
        // unload and empty return so the original member is recoverable.
        const bool Returning=M.works.spar.far&&!M.works.spar.loaded;
        if(!Unload&&!Returning&&(!Present||
            !Lamp->Piece.At.Equals(FVector(T.shore.lamp.x,T.shore.lamp.y,T.shore.lamp.z),1.)))return false;
        if(!Aether::courierFooting(T.shore,[&](Aether::BankPoint Point){
            const auto Sample=Land.SampleEnvironment(Position(Land,Point));
            if(!Sample.bValid||!FMath::IsFinite(Sample.FloorZ))return Aether::SurveyPoint{};
            return Aether::SurveyPoint{true,Sample.Water.Valid&&Sample.Water.SurfaceZ>Sample.FloorZ,
                FMath::RoundToInt(Sample.FloorZ-Land.GetActorLocation().Z)};
        }))return false;
        const FVector Base=Position(Land,T.shore.crystal)+FVector(-64,0,0);
        for(double End:{-30.,0.,30.}){
            const auto Sky=Land.SampleEnvironment(Base+FVector(0,End,60));
            if(!Sky.bValid||FMath::Abs(Sky.FloorZ-Base.Z)>5.||
               (Sky.Water.Valid&&Sky.Water.SurfaceZ>Sky.FloorZ)||
               !Aether::Incline::weather(Sky.Wind.X,Sky.Wind.Y,Sky.Rain))return false;
        }
        // All three legs fit in this volume, including both 70 cm tips.
        FCollisionQueryParams Check(SCENE_QUERY_STAT(AetherSpar),false);
        for(auto Channel:{ECC_Pawn,ECC_Visibility})
            if(Land.GetWorld()->OverlapBlockingTestByChannel(Base+FVector(0,0,37),
                FQuat::Identity,Channel,FCollisionShape::MakeBox(FVector(8,104,30)),Check))return false;
        for(double End:{-30.,30.}){
            const FVector At=Base+FVector(15,End,14);
            const auto Pad=Land.SampleEnvironment(At);
            if(!Pad.bValid||FMath::Abs(Pad.FloorZ-Base.Z)>5.||
                (Pad.Water.Valid&&Pad.Water.SurfaceZ>Pad.FloorZ))return false;
            for(auto Channel:{ECC_Pawn,ECC_Visibility})
                if(Land.GetWorld()->SweepTestByChannel(At,At+FVector(-15,0,40),FQuat::Identity,Channel,
                    FCollisionShape::MakeBox(FVector(6,6,6)),Check))return false;
        }
        return true;
    };
    auto HookClear=[&](int At,int Next){
        if(At<0||At>4||Next<0||Next>4)return false;
        const auto Base=Position(Land,T.shore.crystal)+FVector(-49,-30,18);
        const auto Sky=Land.SampleEnvironment(Base+FVector(0,15.*Next,200));
        if(!Sky.bValid||Sky.FloorZ>Base.Z-13||(Sky.Water.Valid&&Sky.Water.SurfaceZ>Base.Z-13)||
           !Aether::Incline::weather(Sky.Wind.X,Sky.Wind.Y,Sky.Rain))return false;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(AetherOverhead),false);
        const auto Box=FCollisionShape::MakeBox(FVector(14,11,16));
        for(auto Channel:{ECC_Pawn,ECC_Visibility})
            if(Land.GetWorld()->SweepTestByChannel(Base+FVector(0,15.*At,202),
                Base+FVector(0,15.*Next,202),FQuat::Identity,Channel,Box,Query))return false;
        return true;
    };
    auto CabinClear=[&](int From,int To,int Hook){
        const auto Base=Position(Land,T.shore.crystal)+FVector(-49,-30.+15.*Hook,18);
        const auto A=Base+FVector(0,0,50.*From);
        const auto B=Base+FVector(0,0,50.*To);
        const auto Sky=Land.SampleEnvironment(B);
        if(!Sky.bValid||Sky.FloorZ>Base.Z-13||(Sky.Water.Valid&&Sky.Water.SurfaceZ>Base.Z-13)||
           !Aether::Incline::weather(Sky.Wind.X,Sky.Wind.Y,Sky.Rain))return false;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(AetherCabin),false);
        const auto Box=FCollisionShape::MakeBox(FVector(14,11,12));
        for(auto Channel:{ECC_Pawn,ECC_Visibility})
            if(Land.GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,Channel,Box,Query))return false;
        return true;
    };
    auto SpanClear=[&](int From,int To){
        if(M.works.rail.vertical)return CabinClear(From,To,M.works.rail.hook);
        const auto Centre=[&](int Stop){
            return Position(Land,T.shore.crystal)+FVector(-49.,-30.+15.*Stop,13.+100.*Aether::Incline::height(Stop));
        };
        const FVector A=Centre(From),B=Centre(To);
        const auto Floor=Land.SampleEnvironment(B);
        if(!Floor.bValid||Floor.FloorZ>B.Z-7.||(Floor.Water.Valid&&Floor.Water.SurfaceZ>B.Z-7.))return false;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(AetherFreight),false);
        const auto Box=FCollisionShape::MakeBox(FVector(8,10,6));
        const auto Clear=[&](ECollisionChannel Channel){
            return !Land.GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,Channel,Box,Params);
        };
        return Clear(ECC_Visibility)&&Clear(ECC_Pawn);
    };
    if(M.works.spar.remaining&&!SparClear(false)&&!T.command("catch spar")){Interrupt(Land);return;}
    if(!T.interlock(SpanClear)){Interrupt(Land);return;}
    const double Now=Time*1000.;
    if(R.Last>=0&&(Now<R.Last||Now-R.Last>250.)){
        R.Drive=-1;R.Jet.reset();R.Bow.reset();R.Tap.reset();R.Wait=true;
    }
    if(R.Last<0||Now<R.Last)R.Last=Now;
    const auto Elapsed=uint64(FMath::Min(Now-R.Last,1.e12));
    const bool InTransit=M.bird.flying();
    const bool MeasuredBefore=M.first.learned();
    const auto EarlierDoses=M.fall.doses;
    const bool ContactOK=Connected&&((!M.twin.joined&&!M.watch.engaged())||(SocketPresent&&H->State().World==Land.WorldId));
    if(Elapsed&&!T.tick(Elapsed,M.score.running()?R.ScoreConnected:ContactOK)){R.Clear();return;}
    if(M.fall.doses>EarlierDoses)R.DewStart=Time;
    R.Last+=Elapsed;
    auto* PC=Cast<AHorizonController>(Land.GetWorld()->GetFirstPlayerController());
    auto* C=PC?PC->GetCharacter():nullptr;
    if(R.Reader.Get()!=C||R.Reader.IsStale()){
        R.Forget();R.HideStars();R.HeldPulse.reset();
        if(R.Reader.IsValid()||R.Reader.IsStale()){
            if(M.trail.armed||M.trail.seconds)T.command("clear trail");
            if(M.wingMounted)T.command("release wing");
        }
        if(M.equipped)T.command("stow");
        if(M.works.spar.remaining&&(R.Reader.IsValid()||R.Reader.IsStale()))T.command("catch spar");
        if(M.works.rail.direction)T.command("stop cart");
        R.Tap.reset();R.Jet.reset();R.Bow.reset();R.Drive=-1;R.Cell={};R.Reader=C;R.Wait=true;
    }
    if(R.Parts.IsEmpty()&&!Build(Land,R,*H))return;
    for(auto& Part:R.Parts)if(!Part.IsValid()){R.Clear();return;}
    const FVector Socket=Present?Lamp->GetActorLocation()+FVector(0,0,20):Position(Land,T.shore.lamp);
    R.SealStand->SetVisibility(M.cuff.active,true);
    if(M.cuff.active){
        R.SealTie->SetVisibility(M.cuff.crossed);
        R.Drip->SetVisibility(M.works.cuffMl>0);
        R.Needle->SetVisibility(M.cuff.sampled,true);
        R.Needle->SetRelativeRotation(FRotator(60.-30.*M.cuff.output,0.,0.));
    }
    R.DockRing->SetVisibility(M.twin.joined,true);
    R.DockRing->SetRelativeRotation(FRotator(M.twin.skew?60.:0.,0.,0.));
    for(auto& Wire:R.Leads)Wire->SetVisibility(M.leadCm&&ContactOK);
    if(!Connected||!M.pool.charge||!M.links||!M.alteration||M.peak<M.pool.watts()){
        if(R.SkyLight.IsValid()&&R.SkyLight->IsVisible())R.HideStars();
    }
    // Only the shutter position is visible at the socket. The private
    // sounding values belong on the local page. No second light source.
    for(int I=0;I<3;++I){
        const bool OpenRow=M.atlas.mounted&&R.ScoreConnected&&M.score.live().cues[I].on(M.score.age);
        R.Shutters[I]->SetVisibility(OpenRow);
        if(OpenRow)R.Shutters[I]->SetWorldLocation(Socket+FVector(0,0,9.-3.*I));
    }
    R.Pool->SetVisibility(!M.atlas.mounted&&(M.score.running()?R.ScoreConnected:ContactOK)&&((M.bound&&M.lamp>0&&!M.watch.closed())||M.lineLive()),true);
    if(!M.mote&&!R.Bow.craft&&(!M.guiding()||!Connected))R.Spark->SetVisibility(false,true);
    R.Pool->SetWorldLocation(Socket);R.Pool->SetIntensity(130.f*(M.leadCm?11:M.watch.draw(M.lampW)));
    R.Scar->SetVisibility(M.stock.parent(101)==Aether::Custody::Bank,true);
    R.Smooth->SetVisibility(M.stock.parent(102)==Aether::Custody::Bank,true);
    const bool Suspended=M.works.spar.carryingCore();
    R.Stone->SetVisibility(M.stock.parent(41)==Aether::Custody::Workshop||M.stock.parent(41)==48||Suspended);
    const bool InDock=M.works.spar.courier&&M.works.spar.far&&M.stock.parent(41)==48;
    if(!Suspended&&!InDock&&R.Stone->IsVisible())
        R.Stone->SetWorldLocation(Position(Land,T.shore.crystal)+FVector(0,0,15));
    if(!C||!PC->IsLocalController()){Interrupt(Land);return;}
    auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD());
    if(HUD&&InTransit&&!M.bird.flying()&&M.bird.delivered)
        HUD->Notify(FString::Printf(TEXT("Swallow landed · %d J delivered · lantern %d J"),M.bird.delivered,M.lamp));
    auto* Wing=C->FindComponentByClass<UKestrelPractice>();
    const auto Access=FFieldAccess::Read(*PC);
    auto* Pref=PC->GetLocalPlayer()?PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>():nullptr;
    const bool Still=Pref&&Pref->Options.ReducedMotion;
    if(HUD&&!MeasuredBefore&&M.first.learned()&&!HUD->IsFieldMenuOpen())
        HUD->Notify(FString::Printf(TEXT("Measured %d J in 2 s · %d W. Guide to the lantern or open the Grimoire to plan a burn."),
            M.first.paid,M.first.paid/2));
    if(R.Mill->IsVisible()!=M.works.installed)R.Mill->SetVisibility(M.works.installed,true);
    if(M.works.installed){
        R.Upper->SetVisibility(M.works.upperG>0);R.Lower->SetVisibility(M.site.pondG>0);
        R.Ballast->SetVisibility(M.site.bermG>0);R.Ice->SetVisibility(M.site.iceG>0);
        R.Globe->SetVisibility(M.site.sphereG>0);R.Image->SetVisibility(M.site.projection>0,true);
        R.Fire->SetVisibility(M.site.fireJ>0);
        if(M.works.watching&&M.works.sensor&&Time>=R.NextWeather){
            R.NextWeather=Time+1.;
            const auto Weather=Land.SampleEnvironment(R.Mount->GetComponentLocation());
            if(Weather.bValid&&M.shelter(Aether::Exposure::measured(Weather.Wind.Y,Weather.Rain))&&HUD)
                HUD->Notify(TEXT("Garden ward · 1 g in gutter. Rearm for another shower."));
        }
        R.Shutter->SetVisibility(M.works.watching&&M.works.sensor&&M.site.wardJ>=10);
        R.Gutter->SetVisibility(M.works.packet.divertedG>0);
        R.Header->SetVisibility(M.works.headerMl>0);
        R.Basin->SetVisibility(M.works.basinMl>0);
        R.Header->SetRelativeScale3D({.09,.20,.06*M.works.headerMl/30000.});
        R.Basin->SetRelativeScale3D({.09,.20,.06*M.works.basinMl/30000.});
        R.Cup->SetVisibility(M.fall.learned);
        R.CupNeedle->SetVisibility(M.fall.learned);
        R.CupNeedle->SetRelativeRotation(FRotator(0.,0.,-60.+20.*M.spray.springJ));
        const bool Spraying=(M.watering()?R.ScoreConnected:Connected)&&M.nozzle()>0&&M.works.sensor&&!M.works.jam;
        const double Apex=Spraying?100.*Aether::Kingfisher::height(M.works,M.nozzle()):0.;
        for(int I=0;I<12;++I){
            auto& Bead=R.SprayBeads[I];
            Bead->SetVisibility(Spraying);
            if(!Spraying)continue;
            const double Flight=FMath::Sqrt(8.*Apex/980.665);
            const double U=FMath::Fmod((I+.5)/12.+(Still?0.:Time/Flight),1.);
            const double Spread=M.nozzle()==200?3.*(I%3-1):0.;
            Bead->SetRelativeLocation({-23.+Spread*4.*U*(1.-U),-8.+16.*U,4.+4.*U*(1.-U)*Apex});
        }
        const double Phase=(Time-R.Fired)/.16;
        const bool Flying=!Still&&R.Fired>=0&&Phase>=0&&Phase<=1.;
        R.Cinder->SetVisibility(Flying);
        if(Flying)R.Cinder->SetRelativeLocation({-40.+80.*Phase,100.*M.works.packet.drift*Phase*Phase,18.});
        R.Runner->SetRelativeRotation(FRotator(0,0,Still||!M.works.turning||!M.works.signal?0.:360.*T.millis*.001));
        R.PlateGauge->SetVisibility(M.works.plateJ>0);
        R.PlateGauge->SetRelativeScale3D({.01,.006*M.works.plateJ,.01});
        R.Bell->SetRelativeRotation(FRotator(0,0,Still?0.:M.site.vibrationJ*FMath::Sin(Time*15)));
        const auto& Rail=M.works.rail;
        const bool TrackVisible=Rail.fitted&&!Rail.vertical;
        if(R.Rail->IsVisible()!=TrackVisible)R.Rail->SetVisibility(TrackVisible,true);
        if(R.Mast->IsVisible()!=Rail.vertical)R.Mast->SetVisibility(Rail.vertical,true);
        R.Cabin->SetRelativeLocation({0,15.*Rail.hook,2.+50.*Rail.stop});
        const auto Car=FVector(0,-30.+Rail.stop*15.,2.+Rail.height(Rail.stop)*100.);
        R.Cart->SetRelativeLocation(Car);
        const auto& Spar=M.works.spar;
        R.SparBeam->SetVisibility(Spar.member()!=0);
        R.SparBand->SetVisibility(Spar.member()!=0);
        const double Stroke=Spar.remaining&&!Still?3.-Spar.remaining+T.millis*.001:0.;
        const auto Ramp=[](double V){
            V=FMath::Clamp(V,0.,1.);
            return V<.5?2.*V*V:1.-2.*(1.-V)*(1.-V);
        };
        const double Along=(Spar.far?-1.:1.)*(60.*Ramp(Stroke-1.)-30.);
        const double Rise=40.*(Ramp(Stroke)-Ramp(Stroke-2.));
        if(Suspended||InDock)
            R.Stone->SetWorldLocation(R.Mill->GetComponentTransform().TransformPosition(
                Suspended?FVector(-32,Along,14.+Rise):FVector(-32,30,14)));
        R.SparBeam->SetRelativeLocation(Spar.courier?FVector(-32,Along,22.+Rise):FVector(-32,0,62));
        R.SparBand->SetRelativeLocation(FVector(-32,Along,Spar.courier?22.+Rise:62.));
        R.Parcel->SetRelativeLocation(Spar.loaded?FVector(-17.-15.*Rise/40.,Along,14.+Rise):M.stock.parent(307)==54?
            (Rail.vertical?FVector(-17.+(Rail.centered?0.:5.),-30.+15.*Rail.hook,16.+50.*Rail.stop):
                Car+FVector(-17,Rail.centered?0.:5.,14)):
            FVector(-17,M.site.away?30.:-30.,14));
        R.Weight->SetRelativeLocation({8,-10,M.works.weightJ?60.:9.});
        const double Fraction=Time-R.DewStart;
        const bool Dew=!Still&&R.DewStart>=0.&&Fraction>=0.&&Fraction<1.;
        R.DropBead->SetVisibility(Dew);
        if(Dew){
            const FVector Trail=FMath::Lerp(R.Header->GetComponentLocation(),R.Crop->GetComponentLocation(),Fraction);
            R.DropBead->SetWorldLocation(Trail+FVector(0,0,80.*Fraction*(1.-Fraction)));
        }
        R.Crop->SetRelativeScale3D({.05,.06,.018*M.site.plot.VolumeCm3});
    }
    const auto ReedSite=Position(Land,T.shore.twig);
    if(FVector::DistSquared(C->GetActorLocation(),ReedSite)<3000.*3000.){
        const auto Local=Land.SampleEnvironment(ReedSite);
        for(int I=0;I<R.Reeds.Num();++I){
            const auto Bend=Still||!Local.bValid?Kestrel::Vec{}:
                Aether::reedLean(Local.Wind.X,Local.Wind.Y,.58+.06*I);
            R.Reeds[I]->SetRelativeRotation(FRotator(-Bend.x-3.+I,0,Bend.y));
        }
    }
    const auto Water=Position(Land,T.shore.water);
    if(!M.inspected&&R.Drop<0&&FVector::DistSquared(C->GetActorLocation(),Water)<500.*500.)R.Drop=Time;
    const double Age=R.Drop<0?0.:FMath::Max(0.,Time-R.Drop-1.4);
    const double WaveTime=Time-R.EchoStart;
    const bool Echoing=!Still&&R.EchoStart>=0.&&WaveTime>=0.&&WaveTime<1.;
    const auto S=(Echoing||(!M.inspected&&Age<1.1))?Land.SampleEnvironment(Water):FIslandSample{};
    const bool Wet=S.bValid&&S.Water.Valid&&S.Water.SurfaceZ>S.FloorZ;
    R.Pebble->SetVisibility(!M.inspected&&Wet&&Age<.335);
    if(!M.inspected&&Wet&&Age<.335)
        R.Pebble->SetWorldLocation(FVector(Water.X,Water.Y,S.Water.SurfaceZ+55.-(Still?0.:490.5*Age*Age)));
    const bool Splash=Wet&&!Still&&(Echoing||(!M.inspected&&Age>=.335&&Age<1.1));
    for(int I=0;I<R.Ripples.Num();++I){
        auto& Arc=R.Ripples[I];
        Arc->SetVisibility(Splash);
        if(!Splash)continue;
        const double Angle=I*2.*UE_PI/R.Ripples.Num();
        const double Radius=Echoing?5.+(WaveTime<.5?55.*WaveTime:
            (1.-WaveTime)*(20.+35.*R.StrengthMJ/1600.)):5.+(Age-.335)*40.;
        Arc->SetWorldLocationAndRotation(FVector(Water.X+Radius*FMath::Cos(Angle),
            Water.Y+Radius*FMath::Sin(Angle),S.Water.SurfaceZ+.5),FRotator(0,FMath::RadiansToDegrees(Angle),0));
    }
    if(R.Drive>=0&&!Still)R.CrankArm->SetRelativeRotation(FRotator(0,0,360.*(Time-R.Drive)));
    const bool BowSelected=std::string_view(ActionAt(R.Index))=="bow light";
    const bool JetSelected=std::string_view(ActionAt(R.Index))=="stern jet";
    if((JetSelected||BowSelected)&&C->GetAttachParentActor()){
        auto* Boat=Cast<ADugout>(C->GetAttachParentActor());
        if(!Boat||Boat->Island()!=&Land||!HUD||HUD->IsFieldMenuOpen()||HUD->GuideOpen||
           HUD->IsGestureWheelOpen()||HUD->DeviceActive()||HUD->ConstructionActive()||
           PC->GrappleInHand()||PC->IsRefittingReel()||PC->IsPaused()||Access.BlocksNewInteraction()||
           PC->GetViewTarget()!=C||PC->bShowMouseCursor||(Wing&&Wing->Armed())||
           !C->InputEnabled()||!FreeKeys(*PC,R)||PC->IsInputKeyDown(R.Back)||M.equipped||
           M.works.rail.direction||M.works.feeding){Interrupt(Land);return;}
        FVector Bow;
        if(!Boat->SoloBow(*C,Bow)){Interrupt(Land);return;}
        R.HideStars();R.Tap.reset();R.Wait=true;R.Drive=-1;
        const Aether::Helm Seat{Identity(Boat->WorldIdentity()),Identity(Boat->CraftIdentity()),true,true,true,true};
        const bool Held=PC->IsInputKeyDown(R.Act);
        if(JetSelected){
            R.Spark->SetVisibility(false,true);
            const bool Allowed=R.Jet.control(M,PilotOf(*Boat,*PC),uint64(Now),Held);
            if(PC->WasInputKeyJustPressed(R.Act))
                HUD->Notify(Allowed?TEXT("Stern assist · 15 W in deep water. Release to stop."):
                    TEXT("Enable at the brass. Check charge and stow. Release to rearm."));
            return;
        }
        const bool On=R.Bow.light(M,Seat,uint64(Now),Held);
        if(On){
            R.Spark->SetWorldLocation(Bow);R.Spark->SetIntensity(475.f);
        }
        R.Spark->SetVisibility(On,true);
        if(PC->WasInputKeyJustPressed(R.Act))
            HUD->Notify(On?TEXT("Bow light · 5 W. Release to stop."):TEXT("Check stowed staff and charge. Release to rearm."));
        return;
    }
    R.Jet.reset();
    if(R.Bow.craft){R.Jet.reset();R.Bow.reset();R.Spark->SetVisibility(false,true);}
    const bool Available=HUD&&!HUD->IsFieldMenuOpen()&&!HUD->GuideOpen&&!HUD->IsGestureWheelOpen()&&
        !HUD->DeviceActive()&&!HUD->ConstructionActive()&&!PC->GrappleInHand()&&!PC->IsRefittingReel()&&
        C->GetCharacterMovement()->IsMovingOnGround()&&!C->GetAttachParentActor()&&
        (!Wing||!Wing->Armed())&&!Access.BlocksNewInteraction()&&PC->GetViewTarget()==C&&C->InputEnabled()&&!PC->IsMoveInputIgnored()&&!AQuartermasterPracticeBank::Find(*C)&&
        !H->Uses.ContainsByPredicate([&](const FHomeUse& Use){return Use.Player==C->GetPlayerState();});
    if(M.trail.armed&&HUD&&(!Wing||!Wing->Armed())&&!Access.BlocksNewInteraction()&&
       !PC->IsPaused()&&!PC->GrappleInHand()&&!HUD->IsFieldMenuOpen()&&!HUD->GuideOpen&&
       !HUD->DeviceActive()&&!HUD->ConstructionActive()&&!HUD->IsGestureWheelOpen()&&
       PC->GetViewTarget()==C&&C->InputEnabled())ApproachGround(Land,*C,M);
    if(!Available){
        // Only the explicit pick made inside the still-open field menu
        // may cross dismissal. Another interaction drops it.
        if(!HUD||!HUD->IsFieldMenuOpen())R.FromPage=false;
        Interrupt(Land);return;
    }
    FVector Eye;FRotator View;PC->GetPlayerViewPoint(Eye,View);
    const auto* Body=C->GetMesh();
    const auto Hand=Body&&Body->DoesSocketExist(TEXT("hand_r"))?Body->GetSocketLocation(TEXT("hand_r")):
        C->GetActorLocation()+C->GetActorRightVector()*26.+C->GetActorForwardVector()*30.;
    R.Shaft->SetWorldLocationAndRotation(Hand,C->GetActorRotation());
    const FVector Tip=R.Shaft->GetComponentTransform().TransformPosition({4,0,62});
    const FVector Free=Tip+View.Vector()*125.;
    auto Visible=[&](FVector From,FVector To,AActor* Target){
        FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(RiverLight),false,C);
        return !Land.GetWorld()->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,Q)||
            (Target&&Hit.GetActor()==Target);
    };
    const auto Brass=Position(Land,T.shore.crystal);
    using FPetal=Aether::Afterrain::Mark;
    auto PathPoint=[&](FPetal Mark){return Brass+FVector(Mark.x,Mark.y,Mark.z);};
    auto SurveyFloor=[&](int X,int Y){
        const auto At=Brass+FVector(X,Y,0);
        const auto Site=Land.SampleEnvironment(At);
        if(!Site.bValid||!FMath::IsFinite(Site.FloorZ)||FMath::Abs(Site.FloorZ-Brass.Z)>900.||
           (Site.Water.Valid&&(!FMath::IsFinite(Site.Water.SurfaceZ)||Site.Water.SurfaceZ>Site.FloorZ)))
            return Aether::SurveyPoint{};
        const FVector Ground(At.X,At.Y,Site.FloorZ);
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(AfterrainFloor),false,C);
        if(!Land.GetWorld()->LineTraceSingleByChannel(Hit,Ground+FVector(0,0,110),
           Ground-FVector(0,0,35),ECC_Visibility,Query)||Hit.ImpactNormal.Z<.82||
           FMath::Abs(Hit.ImpactPoint.Z-Site.FloorZ)>8.)return Aether::SurveyPoint{};
        return Aether::SurveyPoint{true,false,FMath::RoundToInt(Site.FloorZ-Brass.Z)};
    };
    auto WaterStar=[&](int X,int Y,FVector& At){
        At=Brass+FVector(X,Y,0);
        const auto Site=Land.SampleEnvironment(At);
        if(!Site.bValid||!Site.Water.Valid||!FMath::IsFinite(Site.Water.SurfaceZ)||
           !FMath::IsFinite(Site.FloorZ))return 0;
        const double Depth=Site.Water.SurfaceZ-Site.FloorZ;
        if(Depth<3.||Depth>500.)return 0;
        At.Z=Site.Water.SurfaceZ+7.;
        return int(FMath::RoundToInt(Depth));
    };
    auto ClearLeg=[&](FPetal From,FPetal To){
        FCollisionQueryParams Query(SCENE_QUERY_STAT(AfterrainWay),false,C);
        const FVector Raise(0,0,100);
        return !Land.GetWorld()->SweepTestByChannel(PathPoint(From)+Raise,PathPoint(To)+Raise,
            FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(20.f,75.f),Query);
    };
    auto RouteReady=[&](){
        if(!H->CollisionReady()||!PathClear())return false;
        FPetal From{};
        for(int I=0;I<M.path.count;++I){
            const auto To=M.path.points[I];
            if(!Aether::Afterrain::traverse(From,To,SurveyFloor)||!ClearLeg(From,To))return false;
            From=To;
        }
        return true;
    };
    auto DrawPool=[&](const std::string& Op)->Aether::Result{
        if(!Present||!H->CollisionReady()||H->State().World!=Land.WorldId)
            return {false,"Restore the shore and stand beside the stream."};
        const FVector Feet=C->GetActorLocation()-FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        const FVector Offset=Feet-Brass;
        if(Offset.ContainsNaN()||Offset.Size2D()>2400.)return {false,"Stay within 24 m of the fitting."};
        const int X=FMath::RoundToInt(Offset.X),Y=FMath::RoundToInt(Offset.Y);
        const auto Dry=SurveyFloor(X,Y);
        if(!Dry.valid||FMath::Abs(Dry.height-Offset.Z)>8.)return {false,"Find dry footing."};
        auto Read=[&](int DX,int DY){
            FVector At;
            const int Depth=WaterStar(DX,DY,At);
            return Depth&&FVector::Dist(Tip,At)<360.&&Visible(Tip,At,nullptr)&&
                FVector::DotProduct(View.Vector(),(At-Eye).GetSafeNormal())>.60?Depth:0;
        };
        const Aether::Focus Sight{Visible(Hand,Tip,nullptr),true,true};
        return T.weave(Aether::Custody::Maker,M.log.size()+1,Sight,{X,Y,Dry.height},Op,Read,
            Aether::Swallow::send(Op)&&RouteReady()&&FlightClear());
    };
    auto DrawPetal=[&]()->Aether::Result{
        if(!H->CollisionReady()||!Present||H->State().World!=Land.WorldId)
            return {false,"Restore the lamp and wait for solid ground."};
        const auto Feet=C->GetActorLocation()-FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        const auto Delta=Feet-Brass;
        if(Delta.ContainsNaN()||Delta.Size2D()>2400.)return {false,"Stay within 24 m of the brass."};
        const int X=FMath::RoundToInt(Delta.X),Y=FMath::RoundToInt(Delta.Y);
        const auto Hit=SurveyFloor(X,Y);
        if(!Hit.valid||FMath::Abs(Hit.height-Delta.Z)>8.)return {false,"Stand on dry, level ground."};
        const auto Goal=Feet+FVector(0,0,18);
        const Aether::Focus Sight{Visible(Hand,Tip,nullptr)&&Visible(Tip,Goal,nullptr),
            FVector::Dist(Tip,Goal)<250.,true};
        return T.petal(Aether::Custody::Maker,M.log.size()+1,Sight,X,Y,SurveyFloor,ClearLeg);
    };
    // The petal sketch is a route, never a movement grant. Check the
    // current pawn, complete capsule corridor and landing on each request.
    auto Passage=[&](const std::string& Op)->Aether::Result{
        auto* Movement=C->GetCharacterMovement();
        const auto* Capsule=C->GetCapsuleComponent();
        if(!SocketPresent||!H->CollisionReady()||H->State().World!=Land.WorldId||M.path.count<3||
           !C->HasAuthority()||C->GetController()!=PC||C->bIsCrouched||!Movement->IsMovingOnGround()||
           !Movement->Velocity.IsNearlyZero(1.)||!FMath::IsFinite(Movement->Mass)||
           Movement->Mass<30.f||Movement->Mass>200.f||!Capsule->IsQueryCollisionEnabled())
            return {false,"Stand still on a dry end mark. Check the lantern, footing and traveller."};
        const float Half=Capsule->GetScaledCapsuleHalfHeight(),Radius=Capsule->GetScaledCapsuleRadius();
        if(!(Radius>0&&Radius<=65&&Half>=Radius&&Half<=135))return {false,"Check capsule clearance."};
        const auto Feet=C->GetActorLocation()-FVector(0,0,Half);
        const FPetal Start=FVector::Dist2D(Feet,PathPoint(M.path.points[0]))<25.?
            M.path.points[0]:M.path.points[M.path.count-1];
        const auto Ground=PathPoint(Start);
        if(FVector::Dist2D(Feet,Ground)>25.||FMath::Abs(Feet.Z-Ground.Z)>6.)
            return {false,"Centre yourself over the first or last petal."};
        const Aether::Focus Sight{Visible(Hand,Tip,nullptr)&&Visible(Tip,Ground+FVector(0,0,20),nullptr),
            FVector::Dist(Tip,Ground)<250.,true};
        FCollisionQueryParams Query(SCENE_QUERY_STAT(Wayfold),false,C);
        const auto Shape=FCollisionShape::MakeCapsule(Radius,Half);
        auto Landing=[&](FPetal P){return PathPoint(P)+FVector(0,0,Half+2.2);};
        auto Room=[&](FPetal P){
            return !Land.GetWorld()->OverlapBlockingTestByChannel(Landing(P),FQuat::Identity,ECC_Pawn,Shape,Query);
        };
        auto Clear=[&](FPetal A,FPetal B){
            return Room(A)&&Room(B)&&ClearLeg(A,B)&&!Land.GetWorld()->SweepTestByChannel(
                Landing(A),Landing(B),FQuat::Identity,ECC_Pawn,Shape,Query);
        };
        return T.passage(Aether::Custody::Maker,M.log.size()+1,Sight,Start,
            FMath::RoundToInt(Movement->Mass*1000.f),Op,SurveyFloor,Clear,[&](FPetal Target){
                if(!Room(Target)||!C->TeleportTo(Landing(Target),C->GetActorRotation()))return false;
                Movement->StopMovementImmediately();
                return true;
            });
    };
    for(int I=0;I<6;++I){
        auto& Seed=R.Threshold[I];
        const bool Surveying=Current(Land)&&M.path.count>=3&&
            (M.arch.active||Aether::Wayfold::action(ActionAt(R.Index)));
        Seed->SetVisibility(false);
        if(!Surveying)continue;
        const auto Mark=M.path.points[I<3?0:M.path.count-1];
        const double Angle=(I%3)*2.*UE_PI/3.;
        const FVector At=PathPoint(Mark)+FVector(43.*FMath::Cos(Angle),43.*FMath::Sin(Angle),12.);
        Seed->SetVisibility(Visible(Eye,At,nullptr));
        Seed->SetWorldLocation(At);
        const double Height=M.arch.active&&M.arch.from==Mark?(M.arch.wait?.045:.11):.028;
        Seed->SetRelativeScale3D({.03,.03,Height});
    }
    auto ReadableFall=[&](){
        const auto Channel=ChannelAt(Land,R);
        if(!Channel.current||Channel.world!=M.stock.graph.World||Channel.terrain!=T.terrain||
           Channel.socket!=M.host||Channel.segment!=M.works.inlet||!(Channel.flow>0.&&Channel.flow<=100000.)||
           !(Channel.along>0.&&Channel.along<=100.)||!(Channel.depth>=.08&&Channel.depth<100.))return false;
        const auto At=R.Mount->GetComponentLocation()+FVector(0,0,30);
        const auto Sample=Land.SampleEnvironment(Water);
        if(!Sample.bValid||!Sample.Water.Valid||!FMath::IsFinite(Sample.Water.SurfaceZ))return false;
        const FVector Face(Water.X,Water.Y,Sample.Water.SurfaceZ);
        return FVector::Dist(At,Face)<=350.&&Visible(At,Face+FVector(0,0,10),nullptr);
    };
    if(M.works.feeding&&(!Visible(Tip,R.Mount->GetComponentLocation(),nullptr)||
        FVector::Dist(Tip,R.Mount->GetComponentLocation())>=350.))T.command("isolate");
    if(R.Wait){
        R.Gesture.reset();
        if(PC->IsInputKeyDown(R.Next)||PC->IsInputKeyDown(R.Act)||PC->IsInputKeyDown(R.Back))return;
        if(!FreeKeys(*PC,R)){
            R.Forget();
            HUD->Notify(TEXT("Staff key conflict. Check AetherControls."));R.Wait=false;return;
        }
        R.Wait=false;R.FromPage=false;
        if(R.Following){
            const auto Step=Aether::FirstSteps::next(M);
            R.NextReading=Time+1.;
            HUD->Notify(FString::Printf(TEXT("%s · %s   %s cancel\n%s"),
                *R.Act.ToString(),UTF8_TO_TCHAR(ActionAt(R.Index)),*R.Back.ToString(),
                UTF8_TO_TCHAR(Step.reason.c_str())));
            return;
        }
        if(!R.Bookmark.op.empty()){
            HUD->Notify(FString::Printf(TEXT("%s · %s %s · hold %s for next ribbon"),
                UTF8_TO_TCHAR(R.Bookmark.label.c_str()),*R.Act.ToString(),UTF8_TO_TCHAR(ActionAt(R.Index)),*R.Next.ToString()));
            return;
        }
        HUD->Notify(FString::Printf(TEXT("%s next   %s confirm   %s cancel    ·    %s"),
            *R.Next.ToString(),*R.Act.ToString(),*R.Back.ToString(),UTF8_TO_TCHAR(ActionAt(R.Index))));
        return;
    }
    // The field note is a projection only. Confirm recomputes the trace,
    // socket and actual transfer. Leave the measurement caption time to read.
    const bool OriginalSocket=SocketPresent&&H->State().World==Land.WorldId;
    if(!MeasuredBefore&&M.first.learned())R.NextReading=Time+3.;
    if(R.Following&&M.equipped&&(M.mote||M.aiming)&&Time>=R.NextReading){
        R.NextReading=Time+1.;
        const bool AtLamp=M.mote!=0;
        const auto Target=AtLamp?Socket:Free;
        const double Range=FVector::Dist(Tip,Target);
        const bool Facing=!AtLamp||FVector::DotProduct(View.Vector(),(Target-Eye).GetSafeNormal())>.965;
        const bool Sight=Visible(Hand,Tip,nullptr)&&Visible(Tip,Target,AtLamp?Lamp:nullptr);
        const TCHAR* State=AtLamp&&!OriginalSocket?TEXT("Restore the unlit lantern"):
            AtLamp&&Range>=480.?TEXT("Move within 4.8 m"):!Sight?TEXT("Tip blocked"):
            !Facing?TEXT("Face the lantern"):M.mote==2?TEXT("Bind"):AtLamp?TEXT("Steer"):TEXT("Release");
        const int32 Transfer=FMath::Min(300,FMath::Min(M.stock.core.joules,M.book.light.request()));
        const auto Reading=FString::Printf(TEXT("%s · %.1f m · %d W · %d J in core · up to %.1f s in socket"),
            State,Range*.01,M.book.light.watts,M.stock.core.joules,double(Transfer)/M.book.light.watts);
        if(Reading!=R.LastReading){HUD->Notify(Reading);R.LastReading=Reading;}
    }
    const bool NextPressed=PC->WasInputKeyJustPressed(R.Next);
    const bool Cancel=PC->WasInputKeyJustPressed(R.Back);
    const bool Both=PC->IsInputKeyDown(R.Act)||PC->IsInputKeyDown(R.Back)||PC->WasInputKeyJustPressed(R.Act)||Cancel;
    using ESelect=Aether::RibbonGesture::Event;
    const auto Selection=R.Gesture.sample(uint64(Now),(NextPressed||R.Gesture.held)&&M.sketch&&Aether::Ribbons::next(M)!=0,
        NextPressed,PC->IsInputKeyDown(R.Next),Both||((NextPressed||R.Gesture.held)&&!FreeKeys(*PC,R)));
    if(Selection!=ESelect::Idle){R.Drive=-1;R.Tap.reset();}
    if(Selection==ESelect::Blocked&&!Cancel){R.Wait=true;return;}
    if(Selection==ESelect::Choose){
        HUD->Notify(DrawRibbon(R,Aether::Ribbons::next(M),false));
        return;
    }
    // Waiting for release leaves the world and effect presentation running.
    const bool Cycle=Selection==ESelect::Cycle;
    const auto CurrentAction=std::string_view(ActionAt(R.Index));
    const bool Store=CurrentAction=="fill header";
    const bool Runner=Store||CurrentAction=="run stream"||CurrentAction=="prove wheel";
    if(CurrentAction=="drive mill"){
        auto* Board=Land.GetWorld()->GetSubsystem<UWindwardWorkshop>();
        if(!Cycle&&Board&&FreeKeys(*PC,R)&&!PC->IsInputKeyDown(R.Back)&&PC->IsInputKeyDown(R.Act)){
            const auto At=R.Mount->GetComponentLocation();
            const auto Seen=Board->MillPost(*PC,Land,At);
            if(!Seen.Binding||M.equipped){
                R.Drive=-1;R.Wait=true;
                HUD->Notify(TEXT("Stow and aim at battery post 0 within four metres of the brass."));
                return;
            }
            if(R.Drive<0||R.MillSeen!=Seen||R.TankRevision!=M.works.waterRevision){
                R.Drive=Time;R.MillSeen=Seen;R.TankRevision=M.works.waterRevision;
            }
            if(Time-R.Drive>=1.){
                const bool Applied=Board->DriveMill(*PC,Land,At,Seen,R.TankRevision,M);
                if(Applied)R.Paired=true;
                R.Drive=-1;R.Wait=true;
                HUD->Notify(Applied?TEXT("Five litres delivered. Unplug both generator leads before saving."):
                    TEXT("Check 5 L header, tail room, flywheel, gear mesh, wiring and brake."));
            }
            return;
        }
        R.Drive=-1;
    }
    const bool Crank=Runner||std::string_view(ActionAt(R.Index))=="crank";
    bool Confirm=PC->WasInputKeyJustPressed(R.Act);
    if(Crank&&PC->IsInputKeyDown(R.Act)&&!Cycle&&!PC->IsInputKeyDown(R.Back)&&FreeKeys(*PC,R)&&Visible(C->GetPawnViewLocation(),R.Mount->GetComponentLocation(),nullptr)&&
       FVector::Dist(C->GetActorLocation(),R.Mount->GetComponentLocation())<350.&&
       FVector::DotProduct(View.Vector(),(R.Mount->GetComponentLocation()-Eye).GetSafeNormal())>.965){
        if(R.Drive<0)R.Drive=Time;
        Confirm=Time-R.Drive>=1.;
        if(Confirm)R.Drive=Time;
    }else R.Drive=-1;
    if(Crank&&R.Drive<0)Confirm=false;
    if(!Cycle&&!Cancel&&PC->IsInputKeyDown(R.Act)&&FreeKeys(*PC,R)&&
       std::string_view(ActionAt(R.Index))=="workshop charge"){
        auto* Board=Land.GetWorld()->GetSubsystem<UWindwardWorkshop>();
        if(!Board){R.Tap.reset();return;}
        const bool Starting=!R.Tap.contact.Item;
        const auto Revision=M.stock.core.revision;
        const auto* TipText=Board->ChargeStaff(*PC,Land,R.Tap,M);
        if(Revision!=M.stock.core.revision)R.Paired=true;
        if(TipText&&(Starting||!R.Tap.contact.Item)){
            HUD->Notify(FString(UTF8_TO_TCHAR(TipText)));
            if(!R.Tap.contact.Item)R.Wait=true;
        }
        return;
    }
    R.Tap.reset();
    if((Cycle||Confirm||Cancel)&&FreeKeys(*PC,R)){
        FString Message;
        if(Cancel){
            R.Forget();
            const bool Caught=M.works.spar.remaining&&T.command("catch spar");
            if(M.works.rail.direction)T.command("stop cart");
            if(M.mote||M.aiming||M.winding.stage||M.air.left||M.works.feeding)T.command("cancel");
            Message=M.score.running()?TEXT("Anchored score continues. Choose End score to recover."):
                Caught?TEXT("Caught at the original pad. Paid energy dissipated."):TEXT("Released.");
        }
        else if(Cycle){
            const int32 Following=(R.Index+1)%ActionCount;
            R.Forget();R.Index=Following;
        }
        else{
            if(R.Following&&!StillFollowing(R)){
                R.Forget();R.Wait=true;
                HUD->Notify(TEXT("The kit or leaf changed. Continue from the Grimoire."));
                return;
            }
            const std::string Cmd=ActionAt(R.Index);
            if(!R.Bookmark.op.empty()&&Cmd!=R.Bookmark.intent(M)){
                R.Forget();R.Wait=true;
                HUD->Notify(TEXT("Staff or leaf changed. Draw a ribbon again."));
                return;
            }
            const bool FromRibbon=!R.Bookmark.op.empty();
            if(Cmd!="equip")R.Bookmark.reset();
            const bool SocketAction=Aether::Nightwatch::action(Cmd)||Cmd=="expose"||Cmd=="perform"||Cmd=="end score"||Cmd=="open path"||Cmd=="bind"||Cmd=="steer"||Cmd=="unbind";
            const bool Branch=Cmd=="gather 101"||Cmd=="gather 102";
            const bool Stone=Cmd=="inspect"||Cmd=="sketch"||Cmd=="recover";
            const bool Air=Cmd=="fairwind"||Cmd=="updraft"||Cmd=="gust"||Cmd=="autumn"||Cmd=="whisper"||Cmd=="tailwind"||
                Cmd=="still"||Cmd=="vortex"||Cmd=="cushion"||Cmd=="tempest";
            const bool Casting=Cmd=="cast"||Cmd=="aim"||Air;
            const bool Kit=Aether::Cuff::action(Cmd)||Aether::TwinLoad::action(Cmd)||Aether::Kingfisher::action(Cmd)||Cmd=="pour path"||Cmd=="close path"||Cmd=="erase path"||Aether::FallStudy::action(Cmd)||Cmd=="prime soles"||Cmd=="shed rain"||Cmd=="charge wing"||Cmd=="enable jet"||Cmd=="disable jet"||Runner||Cmd=="test float"||Aether::Works::recognizes(Cmd)||Crank||Cmd=="lay pair"||Cmd=="unplug line"||Cmd=="couple"||Cmd=="uncouple"||Cmd=="assemble"||Cmd=="shape"||Cmd=="mount"||Cmd=="wind"||Cmd=="grip";
            const bool Look=SocketAction||Branch||Stone||Kit;
            const FVector Goal=SocketAction?Socket:Branch?(Cmd=="gather 101"?R.Scar:R.Smooth)->GetComponentLocation():
                Stone||Kit?R.Mount->GetComponentLocation():Free;
            const FVector Start=M.equipped?Tip:C->GetPawnViewLocation();
            const bool Focus=!Look||FVector::DotProduct(View.Vector(),(Goal-Eye).GetSafeNormal())>.965;
            const bool Clear=(!Look&&!Casting)||(Visible(Start,Goal,SocketAction?Lamp:nullptr)&&
                (!M.equipped||Visible(Hand,Tip,nullptr)));
            const bool Near=!Look||FVector::Dist(Start,Goal)<(SocketAction?480.:350.);
            const auto* Clothes=C->FindComponentByClass<UExplorerAttire>();
            if(Cmd=="scout left"||Cmd=="scout right"||Cmd=="read falls"||Cmd=="sight lip"||Cmd=="sight tail"||Cmd=="prove wheel"){
                R.Drive=-1;R.Wait=true;
                const auto MountPoint=R.Mount->GetComponentLocation()+FVector(0,0,30);
                auto Survey=[&]()->FString{
                    if(!OriginalSocket||!H->CollisionReady()||M.equipped)
                        return TEXT("Stow and restore the original lamp on a clear shore.");
                    FVector Lip,Tail;
                    uint64 Stamp=0;
                    Confluence::Stroke Plan;
                    if(!Land.ReadRunner(Land.WorldId,Land.Digest,Water,MountPoint,true,Plan,Lip,Tail,Stamp)||
                       Lip.ContainsNaN()||Tail.ContainsNaN()||FVector::Dist(Brass,Tail)>1600.)
                        return TEXT("No connected, flowing race within 12 m. Check the intake.");
                    auto Local=[&](FVector At)->FPetal{
                        const auto D=At-Brass;
                        return {FMath::RoundToInt(D.X),FMath::RoundToInt(D.Y),FMath::RoundToInt(D.Z)};
                    };
                    const Aether::FallLine::Site Measured{Identity(Land.WorldId),Land.Digest,Identity(R.Lamp),
                        Plan,Local(Lip),Local(Tail)};
                    if(!Measured.valid())return TEXT("Seek a longer cascade with at least one metre of fall.");
                    if(M.race.first&&!Measured.matches(M.race.site))
                        return TEXT("The reach changed. The earlier survey cannot drive this wheel.");
                    if(Cmd=="scout left"||Cmd=="scout right")
                        return ScoutLedge(Land,*C,T,Measured,Eye,View,Cmd=="scout left");
                    if(Cmd=="prove wheel"){
                        if(M.race.proof)return TEXT("Stroke recorded. Read mill and garden for the remaining charge.");
                        if(!M.works.installed)return TEXT("Fit the supplied practice wheel at the brass.");
                        if(M.works.jam)return TEXT("Brake engaged. Release it at the brass.");
                        if(!M.works.sensor)return TEXT("Missing reading. Attach the probe first.");
                        if(M.leadCm)return TEXT("Unplug the lamp pair to isolate the test.");
                        if(!BenchReady(*C)||!FitsTray(Land,R,*C))
                            return TEXT("Clear the wheel tray and stand near your Homestead worktable.");
                        const auto Done=Aether::Turbine::prove(T,Aether::Custody::Maker,M.log.size()+1,
                            Measured,{Clear,Near,Focus},true,[&](auto Take){
                                return Land.DriveRunner(Land.WorldId,Land.Digest,Water,MountPoint,Take,false,true);
                            });
                        return UTF8_TO_TCHAR(Done.reason.c_str());
                    }
                    const bool Lower=Cmd=="sight tail"||(Cmd=="read falls"&&M.race.first);
                    const auto Surface=(Lower?Tail:Lip)+FVector(0,0,8);
                    const auto Delta=Surface-Eye;
                    if(Cmd=="read falls"){
                        if(M.race.second){
                            const auto Note=M.race.page();
                            return UTF8_TO_TCHAR(Note.c_str());
                        }
                        const double Turn=FRotator::NormalizeAxis(Delta.Rotation().Yaw-View.Yaw);
                        return FString::Printf(TEXT("%s · %.1f m across · %.0f° %s. Sight from dry ground within 2.25 m."),
                            Lower?TEXT("Tail"):TEXT("Lip"),Delta.Size2D()*.01,FMath::Abs(Turn),
                            Turn<0?TEXT("left"):TEXT("right"));
                    }
                    const auto Foot=C->GetActorLocation()-FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
                    if(Foot.ContainsNaN()||FVector::Dist(Foot,Brass)>2600.)return TEXT("Return to the bank.");
                    auto Stance=Local(Foot);
                    const auto Dry=SurveyFloor(Stance.x,Stance.y);
                    if(!Dry.valid||FMath::Abs(Dry.height-Stance.z)>8)return TEXT("Find dry, level footing.");
                    Stance.z=Dry.height;
                    const Aether::Focus LookAtWater{Visible(Eye,Surface,nullptr)&&Visible(C->GetPawnViewLocation(),Surface,nullptr),
                        true,FVector::DotProduct(View.Vector(),Delta.GetSafeNormal())>.94};
                    const auto Entry=T.gauge(Aether::Custody::Maker,M.log.size()+1,Measured,Lower,Stance,LookAtWater,true);
                    if(Entry.ok)R.Index=ActionIndex("read falls");
                    return UTF8_TO_TCHAR(Entry.reason.c_str());
                };
                Message=Survey();
            }
            else if(Aether::Swallow::send(Cmd)||Aether::Poolglass::action(Cmd)||Cmd=="copy pool"){
                const auto Drawn=Cmd=="copy pool"&&R.StarEdition.empty()?
                    Aether::Result{false,"Enter a stars1 shape in the Grimoire first."}:
                    DrawPool(Cmd=="copy pool"?R.StarEdition:Cmd);
                if(Drawn.ok&&(Cmd=="copy pool"||Cmd=="clear pool"))R.StarEdition.clear();
                if(!Drawn.ok)Message=UTF8_TO_TCHAR(Drawn.reason.c_str());
                else if(M.bird.flying()){
                    const auto Note=M.bird.leaf(M.pool,M.path);
                    Message=UTF8_TO_TCHAR(Note.c_str());
                }else if(!M.pool.owner)Message=TEXT("Pool cleared.");
                else Message=FString::Printf(TEXT("Poolglass · %d stars · %d W · %d J held. Read depths in the Grimoire."),
                    M.pool.size(),M.pool.watts(),M.pool.charge);
            }
            else if(Aether::Wayfold::action(Cmd)){
                const auto Travel=Passage(Cmd);
                Message=UTF8_TO_TCHAR(Travel.reason.c_str());
                if(Travel.ok&&Cmd=="weave arch"){
                    for(int32 I=0;I<WorkStart;++I)
                        if(std::string_view(ActionAt(I))=="step through"){R.Index=I;break;}
                }
                R.Wait=true;
            }
            else if(Cmd=="mark path"){
                const auto Drawn=DrawPetal();
                Message=UTF8_TO_TCHAR(Drawn.reason.c_str());
            }
            else if(Cmd=="open path"&&!RouteReady())
                Message=TEXT("Check lamp, water and clearance along each petal. Erase at the brass to redraw.");
            else if(Cmd=="survey berth"){
                if(!M.sketch||M.equipped)Message=TEXT("Sketch the fitting and stow your staff before surveying.");
                else if(!Present||H->State().World!=Land.WorldId||!H->CollisionReady())
                    Message=TEXT("Restore the shore lantern and wait for ground contact.");
                else Message=ReadBerth(Land,*C,View);
            }
            else if(Cmd=="lamp bearing"){
                const FVector Offset=Socket-Eye;
                const auto Angle=T.bearing(Identity(R.Lamp),M.binding,9,Offset.X,Offset.Y,Present);
                if(Angle){
                    const double Delta=FRotator::NormalizeAxis(*Angle-View.Yaw);
                    Message=FString::Printf(TEXT("Your lantern · %s %.0f degrees · staff 2 J, lamp 1 J"),
                        Delta<0?TEXT("left"):TEXT("right"),FMath::Abs(Delta));
                }else Message=TEXT("No signal. Equip staff, check the link and lit socket within 30 m. Wait one second.");
            }
            else if(Cmd=="prime soles"&&(!Clothes||!(Clothes->Worn&2)))Message=TEXT("Wear your boots first.");
            else if(Cmd=="shed rain"&&(!Clothes||!(Clothes->Worn&4)))Message=TEXT("Wear your cloak first.");
            else if(JetSelected)Message=TEXT("Board alone with stern assist enabled. Hold confirm in deep water.");
            else if(BowSelected)Message=TEXT("Board alone with a stowed staff. Release then hold confirm for a bow light.");
            else if((Cmd=="steer"||Cmd=="bind"||Aether::Nightwatch::action(Cmd))&&!OriginalSocket)
                Message=TEXT("Return the lantern to the original clear socket. Check the ordinary flame and light limit.");
            else if(SocketAction&&(!Present||(!Open&&Cmd!="unbind")))Message=TEXT("Replace the lantern or switch off its ordinary flame. Check the light limit.");
            else if(Cmd.starts_with("mount ")&&Aether::Spar::action(Cmd)&&!BenchReady(*C))
                Message=TEXT("Stand within 3 m of a clear Homestead table or bench near the brass.");
            else if(Aether::Spar::action(Cmd)&&Cmd!="catch spar"&&Cmd!="unlash"&&!SparClear(Cmd=="receive parcel"||Cmd=="dock core"||Cmd=="lower core"))
                Message=TEXT("Check the original lantern, dry pads, wind and both ends of the spar.");
            else if(Cmd=="rig cabin"&&(!CabinClear(0,4,0)||!CabinClear(0,4,4)||!HookClear(0,4)))
                Message=TEXT("Need two dry, sheltered pads and a clear overhead span.");
            else if((Cmd=="slide hook"||Cmd=="return hook")&&
                    !HookClear(M.works.rail.hook,M.works.rail.hook+(Cmd=="slide hook"?1:-1)))
                Message=TEXT("Check hook travel, supports, people and local wind.");
            else if((Cmd=="raise cabin"||Cmd=="lower cabin")&&!T.clearRoute(Cmd=="raise cabin"?1:-1,SpanClear))
                Message=TEXT("Check cabin stops, wind, rain and people along the guide.");
            else if((Cmd=="depart"||Cmd=="reverse cart")&&!T.clearRoute(Cmd=="depart"?1:-1,SpanClear))
                Message=TEXT("Check direction, water and people along the track.");
            else if((Cmd=="fan spray"||Cmd=="spire spray")&&(!Connected||!H->CollisionReady()))
                Message=TEXT("Wait for the shore and restore the original lantern.");
            else if(Cmd.starts_with("pulse ")&&!ReadableFall())
                Message=TEXT("The stream is unreadable. Wait for the channel to return.");
            else if(Cmd=="fit wheel"&&!FitsTray(Land,R,*C))Message=TEXT("The mill requires dry, level ground and overhead clearance.");
            else if((Cmd=="mark pad"||Cmd=="send parcel")&&!PadClear(Land,R))
                Message=TEXT("Destination blocked. Parcel stays on its original pad.");
            else if(Cmd=="perform"&&M.score.selected&&M.score.live().hydraulic()&&!OriginalInlet())
                Message=TEXT("Wait for the original channel and the fitted wheel.");
            else if((Cmd=="expose"||Cmd=="perform"||Cmd=="end score")&&!SocketPresent)
                Message=TEXT("Restore the original lantern and clear its socket.");
            else if(Aether::Cuff::action(Cmd)&&Cmd!="cancel cuff"&&
                    (!BenchReady(*C)||!FitsTray(Land,R,*C)||(Cmd=="wash grip"&&!OriginalInlet())))
                Message=TEXT("Check worktable, dry tray and original inlet. Cancel cuff recovers the parts at the brass.");
            else if(Cmd=="dock pair"&&(!OriginalSocket||!PathClear()||!FitsTray(Land,R,*C)))
                Message=TEXT("Check the original dark lamp, lead route and level dry cradle.");
            else if(Cmd=="lay pair"&&!PathClear())Message=TEXT("Original lamp missing, occupied or route obstructed.");
            else if(R.Following&&Look&&(!Near||!Focus)){
                const auto Delta=Goal-Eye;
                const double Turn=FRotator::NormalizeAxis(Delta.Rotation().Yaw-View.Yaw);
                Message=FString::Printf(TEXT("%s · %.1f m · %.0f° %s · look %s. Move within %.1f m."),
                    Branch?TEXT("Loose cherry"):SocketAction?TEXT("Lantern"):TEXT("Brass"),
                    Delta.Size()*.01,FMath::Abs(Turn),Turn<0?TEXT("left"):TEXT("right"),
                    Delta.Z<0?TEXT("down"):TEXT("up"),SocketAction?4.8:3.5);
            }
            else if(!Focus)Message=TEXT("Face the marked object.");
            else{
                auto Intent=Cmd=="lay pair"?"wire "+std::to_string(T.separation()):Cmd;
                if(Cmd=="fairwind"&&!View.ContainsNaN())
                    Intent="fairwind "+std::to_string((FMath::RoundToInt(FRotator::NormalizeAxis(View.Yaw))+360)%360);
                if(Cmd.starts_with("cinder ")){
                    const auto Weather=Land.SampleEnvironment(R.Mount->GetComponentLocation());
                    if(Weather.bValid){
                        const auto Reading=Aether::Exposure::measured(Weather.Wind.Y,Weather.Rain);
                        if(Reading)Intent=Reading->stamp(Cmd.substr(7));
                    }
                }
                const Aether::Focus Sight{Clear,Near,Focus};
                auto Result=Runner?Aether::Turbine::run(T,Sight,[&](auto Take){
                    return Land.DriveRunner(Land.WorldId,Land.Digest,Water,R.Mount->GetComponentLocation()+FVector(0,0,30),Take,Store);
                },Store):Cmd=="gate"?Aether::openRace(T,Sight,[&](double J){return TakeStroke(Land.WorldId,R,J);}):
                    Cmd=="test float"?ChannelAt(Land,R).test(T,Sight):M.submit(M.log.size()+1,Intent,Sight);
                Message=UTF8_TO_TCHAR(Result.reason.c_str());
                if(Result.ok){
                    if(Aether::Works::recognizes(Cmd)){
                        const auto& W=M.works;
                        Message=FString::Printf(TEXT("%s · bench %d J · cell %.1f J · upper %d g"),
                            UTF8_TO_TCHAR(Cmd.c_str()),W.buffer,M.site.dc.cell.StoredJ,W.upperG);
                        if(Cmd=="slide hook"||Cmd=="return hook")
                            Message=FString::Printf(TEXT("Hook %d cm · bearings %.1f and %.1f N · reserve %d J"),
                                W.rail.hook*15,W.rail.foot(W.rail.hook,false),W.rail.foot(W.rail.hook,true),W.buffer);
                        if(Cmd=="warm plate"||Cmd=="serve meal"||Cmd=="fridge")
                            Message=FString::Printf(TEXT("Food %d J · room %d J · plate %d J, losing 1 W"),W.foodHeat,W.heatRoom,W.plateJ);
                        if(Cmd=="bell"||Cmd=="sustain bell"||Cmd=="damp bell")
                            Message=FString::Printf(TEXT("Chime %d s · cell %.1f J · sustain at 1 to 6 s"),M.site.vibrationJ,M.site.dc.cell.StoredJ);
                    }
                    if(Cmd.starts_with("pulse ")){
                        R.EchoStart=Time;
                        R.StrengthMJ=M.fall.echo[Aether::FallStudy::index(Cmd)];
                    }
                    if(Cmd=="dew stitch"||Cmd=="pour path")R.DewStart=Time;
                    if(Cmd.starts_with("cinder ")&&Cmd!="cinder dome")R.Fired=Time;
                    if(Cmd=="perform")R.Column=Position(Land,T.shore.lamp);
                    if(Air){
                        R.Column=C->GetActorLocation();
                        R.Column.Z=Land.SampleEnvironment(R.Column).FloorZ;
                    }
                    if(Aether::Nightwatch::action(Cmd)){
                        R.Following=false;R.Wait=true;
                        R.Index=ActionIndex(M.watch.engaged()?"stop watch":"unbind");
                    }
                    else if(Aether::Cuff::action(Cmd)){
                        R.Following=false;R.Wait=true;R.TraceOpen=false;
                        if(!M.cuff.active||Cmd=="strip grip")R.HeldPulse.reset();
                        const char* Next=!M.cuff.active?"equip":M.cuff.verified?"refit grip":
                            M.works.cuffMl&&M.cuff.sampled?"drain cuff":
                            M.cuff.loose&&M.cuff.sampled?"cross wrap":M.cuff.washed?"probe grip":"wash grip";
                        R.Index=ActionIndex(Next);
                    }
                    else if(R.Following){
                        const auto Hint=FollowField(R,false);
                        if(!R.Following)Message=Hint;
                    }
                    else if(Cmd=="equip"&&(!R.Bookmark.op.empty()||R.AfterEquip!=INDEX_NONE)){
                        EquippedForLeaf(R);
                    }
                    else if(Aether::FallStudy::action(Cmd)){
                        const char* NextStudy=M.fall.learned?"dew stitch":
                            !M.fall.echo[0]?"pulse slow":!M.fall.echo[1]?"pulse even":
                            !M.fall.echo[2]?"pulse quick":"sketch slow";
                        for(int32 I=1;I<WorkStart;++I)
                            if(std::string_view(ActionAt(I))==NextStudy){
                                R.Index=I-((!M.equipped&&std::string_view(ActionAt(I-1))=="equip")?1:0);
                                break;
                            }
                    }
                    else if(Aether::Spar::action(Cmd)||(M.works.spar.courier&&
                       (Cmd=="detach core"||Cmd=="charge dock"||Cmd=="seat core"))){
                        const auto& Rig=M.works.spar;
                        const char* NextStep=!Rig.member()?"gather 102":
                            Rig.carryingCore()?(Rig.remaining||Rig.atDestination()?"dock core":"cross span"):
                            Cmd=="dock core"?(Rig.far?"charge dock":"seat core"):
                            Cmd=="seat core"?"unlash":
                            Rig.courier&&!Rig.loaded&&M.stock.parent(41)==(Rig.far?48:9)?"sling core":
                            Rig.remaining?(Rig.loaded?"receive parcel":"unlash"):
                            Rig.loaded||Rig.far?"cross span":"sling parcel";
                        for(int32 I=0;I<ActionCount;++I)
                            if(std::string_view(ActionAt(I))==NextStep){R.Index=I;break;}
                    }
                    else if(Cmd=="expose"){
                        for(int32 I=0;I<WorkStart;++I)
                            if(std::string_view(ActionAt(I))=="end score"){R.Index=I;break;}
                    }
                    else if(FromRibbon&&Air){
                        R.Index=ActionIndex("stow");R.Wait=true;
                    }
                    else if(Aether::TwinLoad::action(Cmd)){
                        R.Wait=true;
                        R.Index=ActionIndex(M.twin.joined?"crank":"equip");
                    }
                    else if(Cmd=="fit wheel"&&M.equipped)R.Index=WorkStart+2;
                    else if(!Aether::Kingfisher::action(Cmd)&&!Cmd.ends_with(" path")&&!Runner&&(!Crank||(!M.leadCm&&M.stock.core.joules==600)))R.Index=(R.Index+1)%ActionCount;
                }
            }
        }
        const auto Status=M.status();
        HUD->Notify(FString::Printf(TEXT("%s   ·   %s\n%s"),*Message,UTF8_TO_TCHAR(ActionAt(R.Index)),UTF8_TO_TCHAR(Status.c_str())));
    }
    // One light follows the shallow-to-deep accent. All other points
    // share the installation's glass and have no collision or custody.
    const bool Flying=M.bird.flying();
    const bool Project=Connected&&M.pool.charge&&M.links&&M.alteration&&
        M.peak>=(Flying?M.bird.rate():M.pool.watts());
    const int Accent=Still?-1:M.pool.bright();
    bool AnyStar=false;
    FVector Center=Brass,Along=FVector::ForwardVector,Across=FVector::RightVector;
    const int Second=Flying&&M.bird.paired?Aether::Swallow::drawing(M.bird.wing):0;
    if(Flying){
        int Local=0;
        const int I=M.bird.index(M.path,Local);
        const FVector High(0,0,85);
        const FVector From=(I<0?Brass:PathPoint(M.path.points[I]))+High;
        const FVector To=I<0?Socket:(I?PathPoint(M.path.points[I-1]):Brass)+High;
        const double Phase=(Local+.001*T.millis)/FMath::Max(1,M.bird.leg(M.path,I));
        Center=FMath::Lerp(From,To,Phase);
        Along=(To-From).GetSafeNormal2D();
        Across=FVector::CrossProduct(FVector::UpVector,Along);
    }
    for(int I=0;I<9;++I){
        FVector At=Center;
        const bool Main=M.pool.selected(I),Other=(Second&(1<<I))!=0;
        bool Show=Project&&Main;
        if(Flying){
            // Preserve the drawn lattice. The two wings share
            // one keel and open out on opposite sides of the joint.
            const double Side=Second?(Main&&Other?0.:Other?-1.:1.):0.;
            const double Width=(I%3-1)*6.+Side*13.;
            const double Lift=Still?0.:FMath::Abs(Width)*.42*FMath::Sin(Time*5.-I/3*.4);
            At+=Across*Width+Along*((1-I/3)*8.)+FVector(0,0,Lift);
            Show=Project&&(Main||Other);
        }else Show=Show&&WaterStar(M.pool.site.east(I),M.pool.site.north(I),At);
        Show=Show&&Visible(Eye,At,nullptr);
        R.Stars[I]->SetVisibility(Show);
        if(!Show)continue;
        R.Stars[I]->SetWorldLocation(At);
        const bool Joint=Flying?(Main&&Other):I==Accent;
        const double Radius=Joint?.072:.041;
        R.Stars[I]->SetRelativeScale3D({Radius,Radius,Flying?.041:.025});
        if(!AnyStar||I==Accent)R.SkyLight->SetWorldLocation(Flying?Center:At);
        AnyStar=true;
    }
    R.SkyLight->SetLightColor(Flying?FLinearColor(1.f,.57f,.19f):FLinearColor(.42f,.82f,1.f));
    R.SkyLight->SetIntensity(Flying?42.f*M.bird.rate():42.f*M.pool.size());
    R.SkyLight->SetVisibility(AnyStar,true);
    R.Shaft->SetVisibility(M.equipped,true);
    for(auto& Nick:R.StaffScar)Nick->SetVisibility(M.equipped&&M.shaft==101);
    R.StaffCore->SetVisibility(M.equipped&&M.stock.parent(41)==Aether::Custody::Staff);
    R.StaffLens->SetVisibility(M.equipped&&M.stock.parent(42)==Aether::Custody::Staff);
    if(!M.mote){
        R.Untrack();
        bool Shown=false;
        if(Connected&&M.guiding()&&M.path.lit()>=0){
            const auto Mark=M.path.points[M.path.lit()];
            const auto At=PathPoint(Mark)+FVector(0,0,Still?30.:30.+3.*FMath::Sin(Time*2.));
            const auto Site=Land.SampleEnvironment(At);
            Shown=Site.bValid&&FMath::Abs(Site.FloorZ-PathPoint(Mark).Z)<=8.&&
                (!Site.Water.Valid||Site.Water.SurfaceZ<=Site.FloorZ)&&Visible(Eye,At,nullptr);
            if(Shown){
                R.Spark->SetWorldLocation(At);
                R.Spark->SetIntensity(95.f);
            }
        }
        R.Spark->SetVisibility(Shown,true);
    }
    if(M.mote){
        const auto Goal=M.mote==2?Socket:
            (R.Escort&&M.mote==1?EscortPoint(Land,*H,R,*C,Tip,Time,Still):Free);
        R.Spark->SetWorldLocation(Visible(Tip,Goal,M.mote==2?Lamp:nullptr)?Goal:Tip);
        R.Spark->SetIntensity(95.f*M.book.light.watts);R.Spark->SetVisibility(true,true);
    }
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
// Receipt / Waymark fixture only. A real site must independently pass
// ReadRunner, both pawn traces, FitsTray, BenchReady and the owner's turn.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherTwinLoad,"Unwritten.Aether.Artifice.TwinLoad",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherTwinLoad::RunTest(const FString&)
{
    auto* Mark=NewObject<UWaymark>();
    Mark->WorldId=FGuid(4,5,6,7);Mark->Recipe.Seed=1166;Mark->TerrainDigest=36;
    const FGuid Lamp(31,32,33,34);
    auto Site=MakeShared<FRiverbank>();
    auto& Trip=Site->Trip;
    if(!Trip.open(1166,FirstLight::Identity(Mark->WorldId),36,FirstLight::Identity(Lamp),
        {{0,0,0},{260,0,0},{260,80,0},{440,0,0}}))return false;
    for(auto Op:{"inspect","sketch","recover","gather 101","assemble","equip","light","aim","cast"})
        if(!Trip.command(Op))return false;
    if(!Trip.tick(10000))return false;
    for(auto Op:{"stow","fit wheel","lay pair","dock pair","crank","crank","crank","turn coil"}){
        const int32 Index=FirstLight::ActionIndex(Op);
        if(Index==INDEX_NONE||!Trip.command(FirstLight::ActionAt(Index)))return false;
    }
    if(!Trip.tick(1000)||Trip.model.twin.added!=3||!Trip.command("align coil")||
       !Trip.command("open lamp")||!Trip.tick(500))return false;
    if(!FirstLight::Encode(Mark->RiverLight,Lamp,Trip.bytes()))return false;
    TArray<uint8> Bytes;
    if(!UGameplayStatics::SaveGameToMemory(Mark,Bytes))return false;
    auto* Copy=Cast<UWaymark>(UGameplayStatics::LoadGameFromMemory(Bytes));
    TSharedPtr<FRiverbank> Restored;
    if(!Copy||!FirstLight::Decode(*Copy,Restored)||!Restored||Restored->Lamp!=Lamp)return false;
    auto& Back=Restored->Trip;
    const auto& M=Back.model;
    if(!Back.tick(1000,false)||M.stock.core.joules!=553||!Back.tick(500)||M.twin.added!=10||
       M.stock.parent(41)!=48||FMath::Abs(M.twin.spent-M.twin.lit-M.twin.lost-10.)>1.e-7)return false;
    return TestTrue(TEXT("Recovered once with isolated lamp"),Back.command("release pair")&&
        !Back.command("release pair")&&!M.leadCm&&M.stock.core.joules==560&&M.stock.complete(101));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherMillSurvey,"Unwritten.Aether.Grimoire.MillSurvey",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherMillSurvey::RunTest(const FString&)
{
    auto* Mark=NewObject<UWaymark>();
    Mark->WorldId=FGuid(4,5,6,7);Mark->Recipe.Seed=1166;Mark->TerrainDigest=36;
    const FGuid Lamp(31,32,33,34);
    auto Site=MakeShared<FRiverbank>();
    const Aether::FallLine::Site Note{FirstLight::Identity(Mark->WorldId),36,FirstLight::Identity(Lamp),
        {1,8,1073,4041},{0,270,-45},{872,789,-449}};
    for(auto Name:{"read falls","sight lip","sight tail","prove wheel","scout left","scout right"})
        if(FirstLight::ActionIndex(Name)==INDEX_NONE)return false;
    if(!Site->Trip.open(1166,Note.world,36,Note.socket,{{0,0,0},{180,-60,0},{180,70,0},{300,0,0}}))return false;
    auto Reload=[&](){
        if(!FirstLight::Encode(Mark->RiverLight,Lamp,Site->Trip.bytes()))return false;
        TArray<uint8> Bytes;
        if(!UGameplayStatics::SaveGameToMemory(Mark,Bytes))return false;
        auto* Copy=Cast<UWaymark>(UGameplayStatics::LoadGameFromMemory(Bytes));
        return Copy&&FirstLight::Decode(*Copy,Site)&&Site&&Site->Lamp==Lamp;
    };
    auto Read=[&](bool Lower,bool Clear){
        auto& Trip=Site->Trip;
        return Trip.gauge(Aether::Custody::Maker,Trip.model.log.size()+1,Note,Lower,
            Lower?Aether::FallLine::Point{900,600,-400}:Aether::FallLine::Point{0,100,-10},
            {Clear,true,true},true).ok;
    };
    if(Read(false,false)||!Read(false,true)||!Reload()||!Read(true,true))return false;
    for(auto Op:{"inspect","sketch","fit wheel","brake"})if(!Site->Trip.command(Op))return false;
    auto Turn=[&](){
        auto& Trip=Site->Trip;
        return Aether::Turbine::prove(Trip,Aether::Custody::Maker,Trip.model.log.size()+1,
            Note,{},true,[&](auto Take){return Take(Note.span);}).ok;
    };
    if(Turn()||!Site->Trip.command("release brake")||!Turn()||!Reload()||Turn())return false;
    const auto& M=Site->Trip.model;
    return TestTrue(TEXT("One surveyed stroke through Waymark"),M.routedMl==1073&&M.race.proof&&
        M.stock.parent(52)==53&&FMath::Abs(M.site.dc.cell.StoredJ-21.6)<1.e-6);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherFirstSteps,"Unwritten.Aether.Grimoire.FirstSteps",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherFirstSteps::RunTest(const FString&)
{
    auto* Mark=NewObject<UWaymark>();
    Mark->WorldId=FGuid(4,5,6,7);Mark->Recipe.Seed=11;Mark->TerrainDigest=13;
    const FGuid Lamp(31,32,33,34);
    auto Site=MakeShared<FRiverbank>();
    if(!Site->Trip.open(11,FirstLight::Identity(Mark->WorldId),13,FirstLight::Identity(Lamp),
        {{0,0,0},{180,-60,0},{180,70,0},{300,0,0}})||!Site->Trip.command("follow hand smooth"))return false;
    auto Press=[&](const char* Expected){
        FirstLight::FollowField(*Site,true);
        if(!Site->Wait||!FirstLight::StillFollowing(*Site))return false;
        const auto Selected=FirstLight::ActionAt(Site->Index);
        return std::string_view(Expected)==Selected&&Site->Trip.command(Selected);
    };
    auto Reload=[&](){
        if(!FirstLight::Encode(Mark->RiverLight,Lamp,Site->Trip.bytes()))return false;
        TArray<uint8> Bytes;
        if(!UGameplayStatics::SaveGameToMemory(Mark,Bytes)||Bytes.Num()>65536)return false;
        auto* Copy=Cast<UWaymark>(UGameplayStatics::LoadGameFromMemory(Bytes));
        return Copy&&FirstLight::Decode(*Copy,Site)&&Site&&Site->Lamp==Lamp&&!Site->Following;
    };
    for(auto Cmd:{"inspect","sketch","recover","gather 102","shape","mount"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Press(Cmd)))return false;
    if(!Reload()||Site->Trip.model.winding.stage!=2)return false;
    for(auto Cmd:{"wind","grip","assemble","equip","light","aim","cast"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Press(Cmd)))return false;
    if(!Site->Trip.tick(2000)||!Site->Trip.command("stow")||!Reload()||
       !Site->Trip.command("study 120"))return false;
    for(auto Cmd:{"equip","light","aim","cast","steer","bind","stow"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Press(Cmd)))return false;
    const auto Receipt=Site->Trip.model.binding;
    if(!Site->Trip.tick(60000)||!Reload())return false;
    const auto& M=Site->Trip.model;
    return TestTrue(TEXT("Same fitted branch and measured burn"),
        M.stock.complete(102)&&M.first.paid==10&&Receipt&&M.binding==Receipt&&M.lamp==120&&
        M.stock.core.joules==350&&Site->Trip.command("unbind")&&M.stock.core.joules==470);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherRibbons,"Unwritten.Aether.Grimoire.Ribbons",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherRibbons::RunTest(const FString&)
{
    for(const auto& Leaf:Aether::Ribbons::leaves)
        if(!TestTrue(UTF8_TO_TCHAR(Leaf.name),FirstLight::ActionIndex(Leaf.name)!=INDEX_NONE))return false;
    auto Bank=MakeUnique<FRiverbank>();
    auto& Trip=Bank->Trip;
    if(!Trip.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","ribbon 1 light","ribbon 2 whisper"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Trip.command(Cmd)))return false;
    FirstLight::DrawRibbon(*Bank,2,true);
    auto& Model=Trip.model;
    if(!TestTrue(TEXT("Journal selects only"),!Model.equipped&&Bank->Wait&&Bank->Bookmark.intent(Model)=="equip"))return false;
    Bank->Forget();
    if(!Bank->Bookmark.intent(Model).empty())return false;
    FirstLight::DrawRibbon(*Bank,2,false);
    if(!Trip.command(FirstLight::ActionAt(Bank->Index)))return false;
    FirstLight::EquippedForLeaf(*Bank);
    if(!TestTrue(TEXT("A second input is required"),Bank->Wait&&!Model.air.left&&
       Bank->Bookmark.intent(Model)==FirstLight::ActionAt(Bank->Index)))return false;
    Aether::Focus Wall;Wall.clear=false;
    if(Trip.command(Bank->Bookmark.intent(Model),Wall)||!Trip.command(Bank->Bookmark.intent(Model))||
       !Trip.tick(2000)||!Trip.command("stow"))return false;
    auto Cold=MakeUnique<FRiverbank>();
    if(!Cold->Trip.read(Trip.bytes(),31,32,33,34))return false;
    auto& M=Cold->Trip.model;
    if(M.ribbon!=2||M.stock.core.joules!=598||!Cold->Bookmark.intent(M).empty())return false;
    FirstLight::DrawRibbon(*Cold,Aether::Ribbons::next(M),false);
    if(!Cold->Trip.command(FirstLight::ActionAt(Cold->Index)))return false;
    FirstLight::EquippedForLeaf(*Cold);
    if(Cold->Bookmark.intent(M)!="light"||!Cold->Trip.command(FirstLight::ActionAt(Cold->Index)))return false;
    for(auto Cmd:{"aim","cast","steer","bind","stow"})if(!Cold->Trip.command(Cmd))return false;
    return TestTrue(TEXT("One paid lantern"),M.bound&&M.lamp==300&&M.stock.core.joules==298);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherSunprint,"Unwritten.Aether.Sunprint",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherSunprint::RunTest(const FString&)
{
    auto Bank=MakeUnique<Aether::Reach>();
    if(!Bank->open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","inscribe Wick 1 1","equip"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    if(!Bank->weave(9,Bank->model.log.size()+1,{},{0,100,-8},"sound pool",[](int,int){return 20;}).ok)return false;
    for(auto Cmd:{"advance 1","light","aim","cast","steer","bind","advance 1","score Amber",
                  "cue 0 lamp 3 2","cue 3 lamp 3 2","cue 6 lamp 3 2","seal score","expose","advance 4"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    auto Reader=MakeUnique<Aether::Reach>();
    if(!Reader->read(Bank->bytes(),31,32,33,34))return false;
    const auto& M=Reader->model;
    TestTrue(TEXT("Lens in workshop"),M.stock.parent(42)==30&&!Reader->command("equip"));
    if(!Reader->tick(4000)||M.atlas.album.size()!=1)return false;
    return TestTrue(TEXT("One plate, lens back"),M.stock.complete(101)&&M.atlas.album.front().received()==6750&&
                    M.stock.core.joules==578&&!Reader->command("end score"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherLanternfall,"Unwritten.Aether.Lanternfall",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherLanternfall::RunTest(const FString&)
{
    auto Site=MakeUnique<Aether::Reach>();
    if(!Site->open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","inscribe Wick 1 1",
        "equip","light","aim","cast","steer","bind","advance 1","score Lanternfall",
        "cue 0 lamp 5 4","cue 0 ring 12 4 1","cue 4 still 3","cue 7 lamp 3 5","seal score"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Site->command(Cmd)))return false;
    if(Site->command("perform",{false})||!Site->command("perform")||
       !Site->command("stow")||!Site->tick(2000))return false;
    auto Reader=MakeUnique<Aether::Reach>();
    if(!Reader->read(Site->bytes(),31,32,33,34))return false;
    const auto Flow=Reader->wind({6,0,0},{2,0,0},1,0,20);
    TestTrue(TEXT("Clockwise ring and lamp"),Flow&&Flow->y<-.99&&Reader->model.lamp==10);
    return TestTrue(TEXT("Single recovery"),Reader->command("end score")&&!Reader->command("end score")&&
        Reader->model.stock.core.joules==569&&!Reader->model.lamp&&!Reader->model.air.left);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherSwallow,"Unwritten.Aether.Swallow",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherSwallow::RunTest(const FString&)
{
    auto Bank=MakeUnique<Aether::Reach>();
    if(!Bank->open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})
        if(!Bank->command(Cmd))return false;
    if(!Aether::Turbine::run(*Bank,{},[](auto Take){
        return Take(Confluence::Stroke{0,1,13501,321});
    },true).ok)return false;
    for(auto Cmd:{"equip","advance 1","pulse slow","advance 1","pulse even","advance 1","pulse quick","sketch even","advance 1"})
        if(!Bank->command(Cmd))return false;
    auto& M=Bank->model;
    for(int X:{200,400,600}){
        if(!Bank->petal(9,M.log.size()+1,{},X,0,[](int,int){return Aether::SurveyPoint{true,false,0};},
            [](auto,auto){return true;}).ok||!Bank->command("advance 1"))return false;
    }
    for(auto Cmd:{"light","aim","cast","steer","bind","advance 20"})
        if(!Bank->command(Cmd))return false;
    auto Draw=[&](const char* Op,bool Clear){
        return Bank->weave(9,M.log.size()+1,{},{600,0,0},Op,[](int,int){return 15;},Clear).ok;
    };
    if(!Draw("sound pool",false)||!Draw("stars1 s2468",false)||!Draw("wing 125",false)||
       !Bank->tick(1000)||!Draw("light pool",false)||Draw("send twins",false)||!Draw("send twins",true)||
       !Bank->command("stow")||!Bank->tick(2000))return false;
    auto Reader=MakeUnique<Aether::Reach>();
    if(!Reader->read(Bank->bytes(),31,32,33,34)||!Reader->tick(3000))return false;
    const auto& End=Reader->model;
    return TestTrue(TEXT("One packet, same binding"),End.bird.delivered==65&&End.bird.socket==M.binding&&
        !End.pool.charge&&End.pool.spent==15&&End.lamp==235);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherPoolglass,"Unwritten.Aether.Poolglass",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherPoolglass::RunTest(const FString&)
{
    auto Bank=MakeUnique<Aether::Reach>();
    if(!Bank->open(31,32,33,34,{{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","equip"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    auto Place=[](Aether::Reach& Trip,const char* Op){
        return Trip.weave(Aether::Custody::Maker,Trip.model.log.size()+1,{},{0,100,-8},
            Op,[](int,int){return 15;}).ok;
    };
    for(auto Cmd:{"sound pool","star 2","star 4","star 6","star 8","ripple"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Place(*Bank,Cmd)))return false;
    if(!Bank->tick(1000)||!Place(*Bank,"light pool")||!Bank->command("stow")||!Bank->tick(5000))return false;
    auto Reader=MakeUnique<Aether::Reach>();
    if(!TestTrue(TEXT("Restore sky"),Reader->read(Bank->bytes(),31,32,33,34)))return false;
    const auto& M=Reader->model;
    TestTrue(TEXT("Original core and owner"),M.pool.source==M.stock.core.item&&
        M.pool.owner==Aether::Custody::Maker&&M.pool.charge==75&&M.pool.spent==25);
    TestTrue(TEXT("One recovery"),Reader->command("equip")&&Place(*Reader,"fold pool")&&
        !Place(*Reader,"fold pool")&&M.stock.core.joules==572&&!M.pool.charge);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherRainwright,"Unwritten.Aether.Rainwright",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherRainwright::RunTest(const FString&)
{
    auto Bank=MakeUnique<Aether::Reach>();
    if(!Bank->open(31,32,33,34,{{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    const auto Fill=Aether::Turbine::run(*Bank,{},[](auto Take){
        return Take(Confluence::Stroke{0,1,13501,321});
    },true);
    if(!TestTrue(TEXT("Fixture stroke"),Fill.ok))return false;
    for(auto Cmd:{"advance 1","equip","pulse slow","advance 1","pulse even","advance 1",
                  "pulse quick","sketch even","advance 1"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    for(auto Cmd:{"inscribe Wick 1 1","light","aim","cast","steer","bind","advance 1",
                  "score Rainwright","cue 0 spire 8","cue 0 lamp 3 8","cue 8 chime 1","cue 9 dew 1",
                  "cue 10 lamp 5 3","seal score","perform","stow","advance 4"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    auto Reader=MakeUnique<Aether::Reach>();
    if(!Reader->read(Bank->bytes(),31,32,33,34))return false;
    const auto& M=Reader->model;
    TestTrue(TEXT("Missing inlet holds"),Reader->tick(8000,false)&&M.works.basinMl==400);
    TestTrue(TEXT("Gravity pays the cup"),Reader->tick(5000)&&M.site.vibrationJ==1&&M.spray.struckJ==1);
    TestTrue(TEXT("One living shoot"),Reader->tick(4000)&&M.works.rootMl==100&&M.site.plot.VolumeCm3==12);
    return TestTrue(TEXT("Whole score paid once"),M.stock.core.joules==548&&M.works.balanced()&&!M.watering());
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherNightwatch,"Unwritten.Aether.Grimoire.Nightwatch",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherNightwatch::RunTest(const FString&)
{
    auto* Mark=NewObject<UWaymark>();
    Mark->WorldId=FGuid(4,5,6,7);Mark->Recipe.Seed=1166;Mark->TerrainDigest=36;
    const FGuid Lamp(31,32,33,34);
    auto Site=MakeShared<FRiverbank>();
    auto& Trip=Site->Trip;
    if(!Trip.open(1166,FirstLight::Identity(Mark->WorldId),36,FirstLight::Identity(Lamp),
        {{0,0,0},{260,0,0},{260,80,0},{440,0,0}}))return false;
    for(auto Op:{"inspect","sketch","recover","gather 101","assemble","equip","light","aim","cast","steer","bind"})
        if(!Trip.command(Op))return false;
    auto Select=[](Aether::Reach& Bank,const char* Name){
        const int32 Index=FirstLight::ActionIndex(Name);
        return Index!=INDEX_NONE&&Bank.command(FirstLight::ActionAt(Index));
    };
    if(Select(Trip,"watch 120")||!Select(Trip,"test bright")||!Trip.tick(4000)||
       !Select(Trip,"test low")||!Trip.tick(4000)||!Select(Trip,"predict split")||!Trip.tick(8000)||
       !Trip.command("stow")||!FirstLight::Encode(Mark->RiverLight,Lamp,Trip.bytes()))return false;
    TArray<uint8> Bytes;
    if(!UGameplayStatics::SaveGameToMemory(Mark,Bytes))return false;
    auto* Copy=Cast<UWaymark>(UGameplayStatics::LoadGameFromMemory(Bytes));
    TSharedPtr<FRiverbank> Restored;
    if(!Copy||!FirstLight::Decode(*Copy,Restored)||!Restored||Restored->Lamp!=Lamp)return false;
    auto& Back=Restored->Trip;
    const auto& M=Back.model;
    if(!M.watch.learned||M.lamp!=252||!Back.command("equip")||!Select(Back,"watch 120")||
       !Back.command("stow")||!Back.tick(30000)||M.burnW()!=1||M.lamp!=102)return false;
    return TestTrue(TEXT("Timed shutter preserves one recoverable reserve"),Back.tick(90000)&&
        M.watch.closed()&&M.lamp==12&&Back.command("unbind")&&M.stock.core.joules==306&&!Back.command("unbind"));
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherRainproof,"Unwritten.Aether.Wandwright.Rainproof",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherRainproof::RunTest(const FString&)
{
    auto Bank=MakeUnique<Aether::Reach>();
    if(!Bank->open(31,32,33,34,{{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Op:{"inspect","sketch","recover","gather 101","assemble","fit wheel","advance 1"})
        if(!Bank->command(Op))return false;
    const auto Fill=Aether::Turbine::run(*Bank,{},[](auto Take){
        return Take(Confluence::Stroke{0,1,1073,4041});
    },true);
    if(!TestTrue(TEXT("Canned high head for registration test"),Fill.ok)||!Bank->tick(1000))return false;
    auto Confirm=[](Aether::Reach& Trip,const char* Name){
        const int32 Index=FirstLight::ActionIndex(Name);
        return Index!=INDEX_NONE&&Trip.command(FirstLight::ActionAt(Index));
    };
    if(!Confirm(*Bank,"strip grip")||!Confirm(*Bank,"wash grip")||!Bank->tick(1000)||
       !Confirm(*Bank,"probe grip")||Confirm(*Bank,"refit grip"))return false;
    auto Back=MakeUnique<Aether::Reach>();
    if(!Back->read(Bank->bytes(),31,32,33,34))return false;
    const auto& M=Back->model;
    if(!TestTrue(TEXT("Isolated 2 mL and no output"),M.works.cuffMl==2&&M.cuff.sampled&&
        M.cuff.output==0&&M.stock.parent(45)==53&&M.stock.core.joules==596))return false;
    if(!Confirm(*Back,"drain cuff")||!Back->tick(1000)||!Confirm(*Back,"probe grip")||
       M.cuff.trace.phase!=45||!Confirm(*Back,"cross wrap")||!Back->tick(1000)||
       !Confirm(*Back,"wash grip")||!Back->tick(1000)||!Confirm(*Back,"probe grip"))return false;
    return TestTrue(TEXT("Service once, with original grip and insulation"),Confirm(*Back,"refit grip")&&
        !Confirm(*Back,"refit grip")&&M.stock.complete(101)&&M.stock.core.joules==588&&
        M.works.balanced()&&M.works.basinMl==100&&M.works.headerMl==973);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherKingfisher,"Unwritten.Aether.Kingfisher",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherKingfisher::RunTest(const FString&)
{
    auto Bank=MakeUnique<Aether::Reach>();
    if(!Bank->open(31,32,33,34,{{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    const auto Fill=Aether::Turbine::run(*Bank,{},[](auto Take){
        return Take(Confluence::Stroke{0,1,13501,321});
    },true);
    if(!TestTrue(TEXT("Fixture stroke"),Fill.ok))return false;
    for(auto Cmd:{"advance 1","equip","pulse slow","advance 1","pulse even","advance 1",
                  "pulse quick","sketch even","advance 1"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    for(auto Cmd:{"spire spray","stow","advance 4"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    auto Restored=MakeUnique<Aether::Reach>();
    if(!TestTrue(TEXT("Read mid-spray"),Restored->read(Bank->bytes(),31,32,33,34)))return false;
    const auto& M=Restored->model;
    TestTrue(TEXT("Cup still winding"),M.works.basinMl==400&&M.spray.left==6&&!Restored->command("ring cup"));
    TestTrue(TEXT("One paid strike"),Restored->command("advance 6")&&Restored->command("ring cup")&&
        M.site.vibrationJ==1&&!Restored->command("ring cup"));
    if(!Restored->command("equip"))return false;
    for(int Stroke=0;Stroke<5;++Stroke)
        if(!Restored->command("return spray")||!Restored->command("advance 1"))return false;
    TestTrue(TEXT("Same water, no extra draw"),!Restored->command("return spray")&&
        M.works.balanced()&&!M.works.basinMl&&M.works.headerMl==13501&&
        M.stock.core.joules==587&&M.spray.paidJ==5&&M.site.vibrationJ==0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherWayfold,"Unwritten.Aether.Wayfold",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherWayfold::RunTest(const FString&)
{
    auto Bank=MakeUnique<Aether::Reach>();
    if(!Bank->open(31,32,33,34,{{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    const auto Fill=Aether::Turbine::run(*Bank,{},[](auto Take){
        return Take(Confluence::Stroke{0,1,13501,321});
    },true);
    if(!TestTrue(TEXT("Fixture stroke"),Fill.ok))return false;
    for(auto Cmd:{"advance 1","equip","pulse slow","advance 1","pulse even","advance 1",
                  "pulse quick","sketch even","advance 1"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    for(int X:{200,400,600}){
        const auto Draw=Bank->petal(Aether::Custody::Maker,Bank->model.log.size()+1,{},X,0,
            [](int,int){return Aether::SurveyPoint{true,false,0};},[](auto,auto){return true;});
        if(!TestTrue(TEXT("Level fixture"),Draw.ok&&Bank->command("advance 1")))return false;
    }
    using FMark=Aether::Afterrain::Mark;
    auto Ground=[](int,int){return Aether::SurveyPoint{true,false,0};};
    auto Clear=[](FMark,FMark){return true;};
    const auto& M=Bank->model;
    auto Refuse=[](FMark){return false;};
    if(!Bank->passage(9,M.log.size()+1,{},FMark{200,0,0},80000,"weave arch",Ground,Clear,Refuse).ok||
       !Bank->tick(4000)||!Bank->command("stow"))return false;
    auto Restored=MakeUnique<Aether::Reach>();
    if(!Restored->read(Bank->bytes(),31,32,33,34)||!Restored->command("equip"))return false;
    const auto& CurrentModel=Restored->model;
    const auto Serial=CurrentModel.log.size()+1;
    if(Restored->passage(9,Serial,{},FMark{200,0,0},80000,"step through",Ground,Clear,Refuse).ok)return false;
    int Moves=0;
    auto Accept=[&](FMark Goal){++Moves;return Goal.x==600;};
    for(int I=0;I<2;++I)
        if(!Restored->passage(9,Serial,{},FMark{200,0,0},80000,"step through",Ground,Clear,Accept).ok)return false;
    return TestTrue(TEXT("One move, paid opening and unused return"),Moves==1&&Restored->command("fold arch")&&
        CurrentModel.stock.core.joules==555);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherAfterrain,"Unwritten.Aether.Afterrain",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherAfterrain::RunTest(const FString&)
{
    auto Bank=MakeUnique<Aether::Reach>();
    if(!Bank->open(31,32,33,34,{{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    const auto Fill=Aether::Turbine::run(*Bank,{},[](auto Take){
        return Take(Confluence::Stroke{0,1,13501,321});
    },true);
    if(!TestTrue(TEXT("Fixture stroke"),Fill.ok))return false;
    for(auto Cmd:{"advance 1","equip","pulse slow","advance 1","pulse even","advance 1",
                  "pulse quick","sketch even","advance 1"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    for(int X:{200,400,600}){
        const auto Draw=Bank->petal(Aether::Custody::Maker,Bank->model.log.size()+1,{},X,0,
            [](int,int){return Aether::SurveyPoint{true,false,0};},[](auto,auto){return true;});
        if(!TestTrue(TEXT("Level fixture"),Draw.ok&&Bank->command("advance 1")))return false;
    }
    for(auto Cmd:{"light","aim","cast","steer","bind","open path","stow","advance 5"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    auto Restored=MakeUnique<Aether::Reach>();
    if(!TestTrue(TEXT("Restore guiding lamp"),Restored->read(Bank->bytes(),31,32,33,34)))return false;
    const auto& M=Restored->model;
    TestTrue(TEXT("Guide reaches first mark"),M.guiding()&&M.path.lit()==0&&M.lamp==270);
    TestTrue(TEXT("Pour once"),Restored->command("equip")&&Restored->command("pour path")&&
        !Restored->command("pour path")&&M.works.rootMl==100&&M.stock.core.joules==281);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherFallStudy,"Unwritten.Aether.FallStudy",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherFallStudy::RunTest(const FString&)
{
    auto Bank=MakeUnique<Aether::Reach>();
    if(!Bank->open(1166,32,35,34,{{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    const auto Fill=Aether::Turbine::run(*Bank,{},[](auto Take){
        return Take(Confluence::Stroke{0,1,13501,321});
    },true);
    if(!TestTrue(TEXT("Fixture stroke"),Fill.ok))return false;
    for(auto Cmd:{"advance 1","equip","pulse slow","advance 1","pulse even","advance 1",
                  "pulse quick","advance 1","sketch even","dew stitch","stow"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    auto Restored=MakeUnique<Aether::Reach>();
    if(!TestTrue(TEXT("Restore marks"),Restored->read(Bank->bytes(),1166,32,35,34)))return false;
    const auto& M=Restored->model;
    TestTrue(TEXT("Probe, model and plot"),M.fall.learned&&M.fall.echo[1]==1590&&
        M.works.balanced()&&M.works.headerMl==13401&&M.works.rootMl==100&&
        M.site.plot.VolumeCm3==12&&M.stock.core.joules==590);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherCoreJourney,"Unwritten.Aether.CoreJourney",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherCoreJourney::RunTest(const FString&)
{
    auto Bank=MakeUnique<Aether::Reach>();
    if(!Bank->open(31,32,33,34,{{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel","equip","feed",
                  "advance 14","stow","gather 102","mount courier 102","detach core","sling core","cross span","advance 1"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank->command(Cmd)))return false;
    auto Reader=MakeUnique<Aether::Reach>();
    if(!TestTrue(TEXT("Restore suspended crystal"),Reader->read(Bank->bytes(),31,32,33,34)))return false;
    TestFalse(TEXT("No docking in transit"),Reader->command("dock core"));
    for(auto Cmd:{"advance 2","dock core","crank","sling core","cross span","advance 3","dock core","seat core","unlash"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Reader->command(Cmd)))return false;
    TestTrue(TEXT("Crystal home and spar recovered"),Reader->model.stock.parent(41)==900&&
        Reader->model.stock.parent(102)==9&&Reader->model.works.buffer==178);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherSpar,"Unwritten.Aether.FieldSpar",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherSpar::RunTest(const FString&)
{
    Aether::Reach Bank;
    if(!Bank.open(31,32,33,34,{{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","fit wheel","equip","feed",
                  "advance 14","stow","gather 102","mount courier 102","sling parcel","cross span","advance 1"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Bank.command(Cmd)))return false;
    Aether::Reach Reader;
    if(!TestTrue(TEXT("Restore paid stroke"),Reader.read(Bank.bytes(),31,32,33,34)))return false;
    TestFalse(TEXT("No removal in flight"),Reader.command("unlash"));
    for(auto Cmd:{"advance 2","receive parcel","cross span","advance 3","unlash"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Reader.command(Cmd)))return false;
    TestTrue(TEXT("One member, one parcel"),Reader.model.stock.parent(102)==9&&
        Reader.model.stock.parent(307)==306&&Reader.model.works.buffer==175);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherRecovery,"Unwritten.Aether.HeatRecovery",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherRecovery::RunTest(const FString&)
{
    Aether::Reach Site;
    if(!Site.open(31,32,33,34,{{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Cmd:{"inspect","sketch","recover","gather 101","assemble","equip","fit wheel","feed",
                  "advance 14","stow","bank soil","pump","gate","fridge","warm plate","advance 3"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Site.command(Cmd)))return false;
    Aether::Reach Reader;
    if(!TestTrue(TEXT("Restore thermal lot"),Reader.read(Site.bytes(),31,32,33,34)))return false;
    TestEqual(TEXT("Plate J"),Reader.model.works.plateJ,15);
    TestTrue(TEXT("Seat the meal"),Reader.command("serve meal"));
    TestFalse(TEXT("No reheating from spent charge"),Reader.command("serve meal"));
    TestEqual(TEXT("Food J"),Reader.model.works.foodHeat,95);
    for(auto Cmd:{"induce","bell","advance 4","sustain bell","damp bell"})
        if(!TestTrue(UTF8_TO_TCHAR(Cmd),Reader.command(Cmd)))return false;
    TestEqual(TEXT("Damped"),Reader.model.site.vibrationJ,0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherFieldEquipment,"Unwritten.Aether.FieldEquipment",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherFieldEquipment::RunTest(const FString&)
{
    // An in-process editor check of the same command and Waymark owners.
    // Capture, possession, actual contact and cold return still need a walk.
    const FGuid World(17,3,4,1),Lamp(93,5,6,8);
    Aether::Reach Bank;
    if(!Bank.open(11,FirstLight::Identity(World),13,FirstLight::Identity(Lamp),
        {{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    for(auto Action:{"inspect","sketch","recover","gather 101","assemble","charge wing"})
        if(!TestTrue(UTF8_TO_TCHAR(Action),Bank.command(Action)))return false;
    TestTrue(TEXT("Staff gross kilograms"),FMath::Abs(Aether::WingCell::payload(Bank.model)-1.01)<1.e-7);
    TestFalse(TEXT("No second winding"),Bank.command("charge wing"));
    if(!Bank.command("release wing")||!Bank.command("prime soles"))return false;
    TestFalse(TEXT("Insufficient stroke"),Bank.model.arrest(100,6,.04,[](auto){return true;}));
    TestTrue(TEXT("Accepted landing reaction"),Bank.model.arrest(100,6,.4,[](auto Hit){
        return FMath::Abs(Hit.impulse-30.)<1.e-7;
    }));
    if(!Bank.command("shed rain")||!Bank.tick(15000)||Bank.model.trail.seconds)return false;
    for(auto Action:{"fit wheel","equip","feed","advance 14","bank soil","fit track","stow",
        "open breaker","rig cabin","load cart","trim cart","close breaker","raise cabin"})
        if(!TestTrue(UTF8_TO_TCHAR(Action),Bank.command(Action)))return false;
    TestTrue(TEXT("No moving save"),Bank.bytes().empty());
    if(!Bank.tick(4000)||!Bank.command("open breaker"))return false;
    auto* Record=NewObject<UWaymark>();
    Record->WorldId=World;Record->Recipe.Seed=11;Record->TerrainDigest=13;
    TSharedPtr<FRiverbank> Reader;
    if(!FirstLight::Encode(Record->RiverLight,Lamp,Bank.bytes())||
       !FirstLight::Decode(*Record,Reader)||!Reader)return false;
    auto& Restored=Reader->Trip;
    const auto& Works=Restored.model.works;
    TestTrue(TEXT("Top latch"),Works.rail.vertical&&Works.rail.stop==4&&Restored.model.stock.parent(307)==54);
    const int32 Before=Works.buffer;
    TestTrue(TEXT("Return without power"),Restored.command("lower cabin")&&Restored.tick(4000)&&
        Works.buffer==Before&&Restored.command("unload cart")&&!Restored.command("unload cart"));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherCistern,"Unwritten.Aether.Cistern",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherCistern::RunTest(const FString&)
{
    // Isolated hydraulic owner check. No generated geography or live grant.
    using namespace Confluence::PortV1;
    const FGuid World(7,5,3,1);
    FStore Header{World,FGuid(11,0,0,0),1,13501000,30000000,.291,1.};
    FStore Basin{World,FGuid(12,0,0,0),1,0,30000000,0.,1.};
    FShaftPort Supply(Header,Basin);
    FRequest Request{World,Header.Id,Basin.Id,1,1,.5,.005,.005,0.,.8};
    const auto Flow=Supply.Advance(1,Header,Basin,Request);
    if(!TestTrue(TEXT("Accepted 2500 mL"),Flow.IsSet()&&Flow->SignedUL==2500000))return false;
    TestTrue(TEXT("Primary first"),Supply.TakeJ(1,10,Header,Basin,1.));
    TestFalse(TEXT("Repeated primary refused"),Supply.TakeJ(1,10,Header,Basin,1.));
    TestTrue(TEXT("Garden pump second"),Supply.TakeJ(1,20,Header,Basin,.30));
    TestTrue(TEXT("Unallocated work"),FMath::Abs(Supply.RemainingJ(1)+1.30-Flow->AvailableJ)<1.e-7);
    TestFalse(TEXT("Old store revision"),Supply.Advance(2,Header,Basin,Request).IsSet());
    TestTrue(TEXT("No additional transfer"),Header.VolumeUL==11001000&&Basin.VolumeUL==2500000);
    TestFalse(TEXT("Old offer expired"),Supply.TakeJ(1,30,Header,Basin,.1));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherRaceGate,"Unwritten.Aether.RaceGate",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherRaceGate::RunTest(const FString&)
{
    const FGuid World(33,15,2,7);
    FRiverbank Site;
    Site.Lamp=FGuid(132,19,13,32);
    auto& Reach=Site.Trip;
    if(!Reach.open(11,FirstLight::Identity(World),13,FirstLight::Identity(Site.Lamp),
        {{0,0,0},{300,0,0},{300,80,0},{480,0,0}}))return false;
    TestFalse(TEXT("No header charge"),FirstLight::TakeStroke(World,Site,34.));
    for(auto Action:{"inspect","sketch","recover","gather 101","assemble","fit wheel","equip",
                     "feed","advance 14","bank soil","pump","stow"})
        if(!TestTrue(UTF8_TO_TCHAR(Action),Reach.command(Action)))return false;
    TestFalse(TEXT("Wrong world"),FirstLight::TakeStroke(FGuid(1,1,1,1),Site,34.));
    const auto Paid=Aether::openRace(Reach,{},[&](double J){return FirstLight::TakeStroke(World,Site,J);});
    if(!TestTrue(TEXT("Wheel accepted"),Paid.ok))return false;
    TestTrue(TEXT("Only unused shaft work remains"),Site.Outlet&&
        FMath::Abs(Site.Outlet->RemainingJ(Site.Stroke)-(.8*Aether::Works::potential-34.))<1.e-7);
    TestFalse(TEXT("No reuse of released water"),FirstLight::TakeStroke(World,Site,34.));
    TestTrue(TEXT("Cell accepts generator output"),FMath::Abs(Reach.model.site.dc.cell.StoredJ-21.6)<1.e-7);
    if(!Reach.command("lay pair")||!Reach.tick(3000))return false;
    TestTrue(TEXT("Lamp received work"),Reach.model.site.dc.light>20.9&&Reach.model.site.dc.cell.StoredJ==0.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAetherWaymarkRoundTrip,"Unwritten.Aether.WaymarkRoundTrip",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAetherWaymarkRoundTrip::RunTest(const FString&)
{
    auto* Mark=NewObject<UWaymark>();
    TSharedPtr<FRiverbank> Reader;
    TestTrue(TEXT("Legacy world"),FirstLight::Decode(*Mark,Reader)&&!Reader);
    Mark->WorldId=FGuid(4,5,6,7);Mark->Recipe.Seed=11;Mark->TerrainDigest=13;
    FGuid Id(31,32,33,34);
    Aether::Reach Trial;
    if(!Trial.open(11,FirstLight::Identity(Mark->WorldId),13,FirstLight::Identity(Id),
        {{0,0,0},{180,-60,0},{180,70,0},{300,0,0}}))return false;
    for(auto Action:{"inspect","sketch","recover","gather 101","assemble","equip","light","aim","cast","steer","bind","stow"})
        if(!TestTrue(UTF8_TO_TCHAR(Action),Trial.command(Action)))return false;
    if(!Trial.tick(20999))return false;
    auto Payload=Trial.bytes();
    if(!FirstLight::Encode(Mark->RiverLight,Id,Payload))return false;
    TArray<uint8> Bytes;
    if(!UGameplayStatics::SaveGameToMemory(Mark,Bytes)||Bytes.Num()>65536)return false;
    auto* Copy=Cast<UWaymark>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if(!Copy||!FirstLight::Decode(*Copy,Reader)||!Reader)return false;
    TestTrue(TEXT("Reflected Waymark before slot creation"),FirstLight::VerifySave(*Mark,Bytes));
    Mark->HomeData.Add(1);
    TestFalse(TEXT("Reject different home image"),FirstLight::VerifySave(*Mark,Bytes));
    Mark->HomeData.Reset();
    Mark->RiverLight.Last()^=1;
    TestFalse(TEXT("Reject different binding image"),FirstLight::VerifySave(*Mark,Bytes));
    Mark->RiverLight.Last()^=1;
    TestTrue(TEXT("Socket and charge"),Reader->Lamp==Id&&Reader->Trip.model.lamp==200);
    TestTrue(TEXT("Remainder"),Reader->Trip.tick(1)&&Reader->Trip.model.lamp==195);
    if(!Reader->Trip.command("natural"))return false;
    TestTrue(TEXT("Protect suspended host but allow ordinary use"),
        Reader->Trip.holdsLantern(true)&&!Reader->Trip.holdsLantern(false));
    if(!Reader->Trip.command("awakening"))return false;
    Copy->RiverLight.Last()^=1;
    TestFalse(TEXT("Reject torn record"),FirstLight::Decode(*Copy,Reader));
    TestTrue(TEXT("Keep live state"),Reader&&Reader->Trip.model.lamp==195);
    return true;
}
#endif
