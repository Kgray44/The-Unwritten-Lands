#include "../../Source/UnwrittenLands/Artisan/IndividualRecipeReceipt.h"
#include "../../Source/UnwrittenLands/Quartermaster/InstalledMembers.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    MemberStack twigs{1,20,1,70,100},fiber{1,21,1,71,10};
    std::array<ItemHistory,112> archive{};
    for(std::size_t i=0;i<100;++i){twigs.Members[i]={{100+i,1000+i}};archive[i]={1,1000+i,100+i,70,1+i,3000+i,4000+i,9,HistoryKind::Gathered};}
    for(std::size_t i=0;i<10;++i){fiber.Members[i]={{200+i,2000+i}};archive[100+i]={1,2000+i,200+i,71,101+i,5000+i,6000+i,9,HistoryKind::Gathered};}
    const std::array<std::uint64_t,1> chosen{{142}};
    RecipeSpec basket{1,50,80,2,{{{70,1},{71,2}}}};
    std::array<CraftStackInput,2> inputs{{{&twigs,PickMembers(twigs,chosen,true),true},{&fiber,RandomMembers(fiber,2,123,true),true}}};
    CraftIdentity id{1,900,800,111,999,9};
    CraftStackAccess access{true,true,true,true,true};
    // Keep large aggregate results in directly constructed heap storage.
    // The /Od main frame must not depend on the executable stack reserve.
    const auto resultOwner=std::unique_ptr<IndividualRecipePlan>(new IndividualRecipePlan(
        PlanIndividualRecipe(basket,id,inputs,{archive.data(),110},access)));
    const auto& result=*resultOwner;
    Check(result.Status==PackResult::Ready&&result.Remaining[0].Count==99&&result.Remaining[1].Count==8,"recipe consumes one handpicked twig and two random fibers");
    Check(result.History.Context==basket.Recipe&&result.History.Count==3&&result.History.Parents[0]==ItemRef{142,1042},"artifact links exact members");
    auto origin=TraceOrigins(result.History,{archive.data(),110},true);
    Check(origin.Status==HistoryStatus::Complete&&origin.Count==3&&origin.Origins[0].NaturalSource==4042,"crafted basket remembers the original physical twig");
    ItemHistory saved;
    Check(DecodeItemHistory(EncodeItemHistory(result.History),1,saved)&&saved==result.History,"craft history persistence");
    const auto receiptOwner=std::unique_ptr<IndividualRecipeReceipt>(new IndividualRecipeReceipt(
        MakeIndividualRecipeReceipt(result,basket,inputs,1001,true)));
    const auto& receipt=*receiptOwner;
    Check(ValidIndividualRecipeReceipt(receipt),"coherent saved recipe receipt");
    auto image=EncodeIndividualRecipeReceipt(receipt);
    auto recoveredOwner=std::make_unique<IndividualRecipeReceipt>();
    auto& recoveredReceipt=*recoveredOwner;
    Check(DecodeIndividualRecipeReceipt(image,1,recoveredReceipt)&&recoveredReceipt.Output==result.History&&
          recoveredReceipt.Used[0]==inputs[0].Selection&&recoveredReceipt.Remaining[1]==result.Remaining[1],"whole mixed recipe after-state and exact inputs persist together");
    auto corrupt=image;corrupt[0]^=1;
    Check(!DecodeIndividualRecipeReceipt(corrupt,1,recoveredReceipt)&&recoveredReceipt.Output==result.History,"corrupt receipt leaves previous coherent state");
    auto wrongReceiptOwner=std::make_unique<IndividualRecipeReceipt>(receipt);
    auto& wrongReceipt=*wrongReceiptOwner;wrongReceipt.Remaining[0]=twigs;
    Check(!ValidIndividualRecipeReceipt(wrongReceipt),"cannot mix old remaining stack with new artifact");
    auto stale=inputs;stale[0].Stack=&result.Remaining[0];
    Check(std::unique_ptr<IndividualRecipePlan>(new IndividualRecipePlan(PlanIndividualRecipe(basket,id,stale,{archive.data(),110},access)))->Status==PackResult::Stale,"cannot silently pick another twig on retry");
    auto denied=access;denied.OutputFresh=false;
    Check(std::unique_ptr<IndividualRecipePlan>(new IndividualRecipePlan(PlanIndividualRecipe(basket,id,inputs,{archive.data(),110},denied)))->Status==PackResult::Denied,"no arbitrary output identity");
    auto wrong=basket;wrong.Inputs[1].Count=3;
    Check(std::unique_ptr<IndividualRecipePlan>(new IndividualRecipePlan(PlanIndividualRecipe(wrong,id,inputs,{archive.data(),110},access)))->Status==PackResult::Invalid,"actual recipe requirements enforced");
    Check(std::unique_ptr<IndividualRecipePlan>(new IndividualRecipePlan(PlanIndividualRecipe(basket,id,inputs,{archive.data(),1},access)))->Status==PackResult::Invalid,"unverifiable source not certified");
    // A refusal after the first stack was processed must still return the
    // original completely empty/default payload, never partially consumed stock.
    const auto EmptyPlan=std::make_unique<IndividualRecipePlan>();
    const auto CheckRefusal=[&](const IndividualRecipePlan& candidate,PackResult status){
        Check(candidate.Status==status&&candidate.Count==EmptyPlan->Count&&
              candidate.Remaining==EmptyPlan->Remaining&&candidate.History==EmptyPlan->History,
              "refused plan has no partial state");
    };
    const auto LateDenied=std::unique_ptr<IndividualRecipePlan>(new IndividualRecipePlan(
        PlanIndividualRecipe(wrong,id,inputs,{archive.data(),110},access)));
    CheckRefusal(*LateDenied,PackResult::Invalid);
    const auto EarlyDenied=std::unique_ptr<IndividualRecipePlan>(new IndividualRecipePlan(
        PlanIndividualRecipe(basket,id,inputs,{archive.data(),110},denied)));
    CheckRefusal(*EarlyDenied,PackResult::Denied);
    auto BadInput=inputs;BadInput[1].LocalAllowed=false;
    const auto EmptyReceipt=std::make_unique<IndividualRecipeReceipt>();
    const auto CheckReceipt=[&](const IndividualRecipeReceipt& candidate){
        Check(candidate.World==EmptyReceipt->World&&candidate.Transaction==EmptyReceipt->Transaction&&
              candidate.Recipe==EmptyReceipt->Recipe&&candidate.Count==EmptyReceipt->Count&&
              candidate.Used==EmptyReceipt->Used&&candidate.Remaining==EmptyReceipt->Remaining&&
              candidate.Output==EmptyReceipt->Output,"refused receipt has no partial state");
    };
    const auto LateReceipt=std::unique_ptr<IndividualRecipeReceipt>(new IndividualRecipeReceipt(
        MakeIndividualRecipeReceipt(result,basket,BadInput,1001,true)));
    CheckReceipt(*LateReceipt);
    const auto EarlyReceipt=std::unique_ptr<IndividualRecipeReceipt>(new IndividualRecipeReceipt(
        MakeIndividualRecipeReceipt(result,basket,inputs,1001,false)));
    CheckReceipt(*EarlyReceipt);
    archive[110]=result.History;
    // A subsequently crafted object inherits the full chain through the basket.
    MemberStack packed{1,22,1,80,1};packed.Members[0]={{800,900}};
    const std::array<std::uint64_t,1> basketId{{800}};
    const std::array<CraftStackInput,1> secondInput{{{&packed,PickMembers(packed,basketId,true),true}}};
    RecipeSpec finished{1,51,81,1,{{{80,1}}}};
    const auto secondOwner=std::unique_ptr<IndividualRecipePlan>(new IndividualRecipePlan(
        PlanIndividualRecipe(finished,{1,901,801,112,1000,9},secondInput,{archive.data(),111},access)));
    const auto& second=*secondOwner;
    Check(second.Status==PackResult::Ready&&second.Remaining[0].Count==0,"second recipe uses actual basket");
    auto deep=TraceOrigins(second.History,{archive.data(),111},true);
    Check(deep.Status==HistoryStatus::Complete&&deep.Count==3&&deep.Origins[0].NaturalSource==4042,"finished object retains multi-generation origin");
    // Recoverable installations use the same original basket identity rather
    // than treating every assembly as destructive crafting.
    InstalledSet furniture{1,990,1};
    const auto mountOwner=std::unique_ptr<InstallationPlan>(new InstallationPlan(
        InstallMember(packed,furniture,secondInput[0].Selection,result.History,
        {1,990,1,1,1,902,112,1000,9},{true,true,true,true})));
    const auto& mount=*mountOwner;
    Check(mount.Status==PackResult::Ready&&mount.Assembly.Members[0].Ref.Item==800,"basket installed in furniture retains object identity");
    const auto demountOwner=std::unique_ptr<InstallationPlan>(new InstallationPlan(
        RemoveMember(mount.Stack,mount.Assembly,mount.Event,{1,990,2,2,1,903,113,1000,9},{true,true,true,true})));
    const auto& demount=*demountOwner;
    Check(demount.Status==PackResult::Ready&&demount.Stack.Members[0].Ref.Item==800,"recover same basket instead of reminting");
    archive[111]=mount.Event;
    auto recovered=TraceOrigins(demount.Event,archive,true);
    Check(recovered.Status==HistoryStatus::Complete&&recovered.Count==3&&recovered.Origins[0].NaturalSource==4042,"removed basket still knows original twig");
    std::puts("PASS Artisan exact-item recipe: mixed manual/random inputs, two generations, durable history and stale recovery");
}
