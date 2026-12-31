#include "WorldStudy.h"
#include "UnrealClient.h"

namespace Wake
{
static bool CheckRules(const Definition& D,const Trident::ReplayProvider& Weather)
{
    const FString Package=Read(FPaths::ProjectContentDir()/TEXT("Campaigns/LongWake.json"));
    Definition Bad;
    for(auto& Pair:TArray<TPair<FString,FString>>{
        {TEXT("2017-10-07"),TEXT("2017-02-31")},{TEXT("T03:00:00Z"),TEXT("T03:00:00")},
        {TEXT("request"),TEXT("assign")},{TEXT("orra.1"),TEXT("other.1")},
        {TEXT("long-wake.ship.sound"),TEXT("long-wake.ship.lantern")},
        {TEXT("end"),TEXT("LW-01")},{TEXT("86400"),TEXT("10")},{TEXT("48000"),TEXT("-1")}}){
        if(Parse(Package.Replace(*Pair.Key,*Pair.Value),Bad).IsEmpty())return false;
    }
    History H; H.Ships=D.Ships;
    if(H.Reserve(D,0,false,true,Offer::Ready).IsEmpty()||!H.Pending.IsEmpty()||
       !H.Reserve(D,0,true,true,Offer::Ready).IsEmpty()||H.Reserve(D,0,true,true,Offer::Ready).IsEmpty())return false;
    if(!H.Settle(D,0,21599,21600,true).IsEmpty()||!H.Receipts[0].Outcome.StartsWith(TEXT("Confirmed")))return false;
    if(H.Settle(D,0,21599,21600,true).IsEmpty()||H.Ships[1].Fuel!=492000||H.Receipts.Num()!=1)return false;
    Order Later=D.Orders[1];
    if(H.Available(Later,Later.Relief))return false;
    Later.Opens=108000;
    if(!H.Available(Later,Later.Relief))return false;
    if(!H.Settle(D,1,129599,129601,true).IsEmpty()||!H.Receipts[1].Outcome.StartsWith(TEXT("Overdue")))return false;
    const FString K=Read(FPaths::ProjectContentDir()/TEXT("Campaigns/Kingston.json"));
    Area A;
    if(!Inspect(K,Weather,A).IsEmpty()||A.Center.Longitude!=-76.85||A.Center.Latitude!=17.78)return false;
    if(!Inspect(K.Replace(TEXT("17.78"),TEXT("18.1")).Replace(TEXT("-76.85"),TEXT("-77")),Weather,A).Contains(TEXT("land")))return false;
    if(Inspect(K.Replace(TEXT("17.78"),TEXT("32")),Weather,A).IsEmpty()||
       Inspect(K.Replace(TEXT("17.78"),TEXT("110")),Weather,A).IsEmpty()||
       Inspect(K,Weather,A,Trident::Epoch+720*3600,1).IsEmpty()||Inspect(TEXT("{"),Weather,A).IsEmpty())return false;
    const double Start=FPlatformTime::Seconds();
    for(int N=0;N<1000;N++){
        Area Tmp;
        if(!Inspect(K,Weather,Tmp).IsEmpty())return false;
    }
    UE_LOG(LogTemp,Display,TEXT("TRIDENT 1000 warm atlas checks %.2f ms"),1000*(FPlatformTime::Seconds()-Start));
    return true;
}
}

void AStudyPawn::CampaignStep()
{
    auto Key=[&](FKey K){ReadControls(0,K);};
    auto Shot=[](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(FString(TEXT("Campaign"))+Name+TEXT(".png")),false,false);
    };
    if(FScreenshotRequest::IsScreenshotRequested())return;
    bool Ok=true;
    auto& H=Command.Copy;
    switch(Step){
    case 0:
        Key(EKeys::SpaceBar);
        Sim->Rate=0;
        Advance(1);
        Key(EKeys::X);
        Ok=Sim->Seconds==1&&Command.Open&&!Sim->Running&&Command.Error.IsEmpty()&&Wake::CheckRules(Command.Campaign,Sim->Weather);
        Shot(TEXT("Opening"));break;
    case 1:
        Key(EKeys::SpaceBar);Key(EKeys::F5);Key(EKeys::A);
        Ok=H.Receipts.Num()==1&&H.Ships[1].Fuel==492000&&!Sim->Running;
        Shot(TEXT("Second"));break;
    case 2:
        Key(EKeys::A);Ok=H.Receipts.Num()==1&&!Command.Message.IsEmpty();
        Key(EKeys::H);Ok=Ok&&H.Receipts.Num()==2&&H.Ships[0].Fuel==554000;
        break;
    case 3:
        Key(EKeys::Tab);Key(EKeys::H);Key(EKeys::A);
        Ok=Command.Theatre&&H.Receipts.Num()==2&&H.Receipts[0].Outcome.StartsWith(TEXT("Uncertain"))&&H.Ships[1].Fuel==444000;
        Shot(TEXT("Theatre"));break;
    case 4:
        for(int N=1;N<=4;N++){
            Key(EKeys::P);
            if(N<3){Key(EKeys::A);Ok=Ok&&H.Receipts.IsEmpty()&&!Command.Message.IsEmpty();}
            Key(EKeys::H);Key(EKeys::A);
            Ok=Ok&&H.Receipts.Num()==(N==2?1:2);
            if(N>2)Ok=Ok&&H.Receipts[0].Outcome.StartsWith(TEXT("Deferred"));
        }
        Key(EKeys::F7);Shot(TEXT("Loss"));break;
    case 5:
        Key(EKeys::K);Ok=Command.Atlas&&Command.Error.IsEmpty();Shot(TEXT("Atlas"));break;
    case 6:
        Key(EKeys::Right);Key(EKeys::Up);
        Ok=Command.Hour==6&&Command.Duration==7&&Command.Error.IsEmpty()&&Command.Study.End.ValidUtc==Trident::Epoch+13*3600;
        Command.Hour=714;Key(EKeys::Right);Ok=Ok&&!Command.Error.IsEmpty();
        Key(EKeys::K);Ok=Ok&&Command.Error.IsEmpty();
        Key(EKeys::I);Ok=Ok&&Command.Atlas;
        Ok=Ok&&Command.Error.IsEmpty()&&Command.Study.Center.Latitude==17.78;Key(EKeys::C);Key(EKeys::X);
        Ok=Ok&&!Command.Open&&!Sim->Running&&Sim->Seconds==1;
        break;
    case 7:
        Shot(TEXT("Bridge"));
        break;
    default:
        UE_LOG(LogTemp,Display,TEXT("TRIDENT campaign checks passed"));
        FPlatformMisc::RequestExit(false);return;
    }
    if(!Ok){
        UE_LOG(LogTemp,Error,TEXT("Campaign failure step %d %s %s"),Step,*Command.Error,*Command.Message);
        FPlatformMisc::RequestExitWithStatus(false,1);return;
    }
    ++Step;
}
