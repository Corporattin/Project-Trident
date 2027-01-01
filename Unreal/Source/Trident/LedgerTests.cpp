#include "WorldStudy.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"

void AStudyPawn::LedgerStep()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    auto Key=[&](FKey K){ReadControls(0,K);};
    auto& D=Command;
    if(Step>0){
        UE_LOG(LogTemp,Display,TEXT("LW recovery passed phase %d"),LedgerPhase);
        FPlatformMisc::RequestExit(false);return;
    }
    Key(EKeys::X);Key(EKeys::J);
    bool Ok=D.Persistent;
    if(Ok)switch(LedgerPhase){
    case 1:{
        auto Stale=D;
        const FString Block=D.Slot(2)+TEXT(".pending");
        auto& Files=IFileManager::Get();
        if(!Files.MakeDirectory(*Block,true))Ok=false;
        Key(EKeys::H);
        Ok=Ok&&D.Generation==1&&D.Assignment.IsEmpty()&&Wake::Read(D.Slot(1))==D.Record();
        if(!Files.DeleteDirectory(*Block,false,false))Ok=false;
        Key(EKeys::H);Key(EKeys::N);
        Ok=Ok&&D.Seconds==3600&&D.Assignment==D.Copy.Ships[0].Id&&D.Generation==3;
        Key(EKeys::A);
        Ok=Ok&&D.Generation==3&&D.Copy.Ships[0].Fuel==650000;
        const FString Previous=Wake::Read(D.Slot(2));
        Stale.Act('A');
        if(Stale.Generation!=1||Previous!=Wake::Read(D.Slot(2))){
            UE_LOG(LogTemp,Error,TEXT("Stale session replaced fallback generation"));
            Ok=false;
        }
        Key(EKeys::M);Key(EKeys::SpaceBar);Key(EKeys::Right);
        Ok=Ok&&Theatre.Hour==28&&!Theatre.Running;
        Key(EKeys::M);
        break;
    }
    case 2:
        Ok=D.Generation==3&&D.Seconds==3600&&D.Assignment==D.Copy.Ships[0].Id;
        Key(EKeys::Enter);Key(EKeys::F);Key(EKeys::N);
        Ok=Ok&&D.Copy.Receipts.Num()==1&&D.Copy.Ships[0].Fuel==602000&&D.ServiceEnd==28800&&D.Seconds==25200;
        break;
    case 3:
        Ok=D.ServiceEnd==28800&&D.Copy.Ships[2].Fuel==900000;
        Key(EKeys::Enter);Key(EKeys::F);
        Ok=Ok&&D.Serviced&&D.Copy.Ships[0].Fuel==627000&&D.Copy.Ships[2].Fuel==875000&&D.Generation==7;
        Key(EKeys::Enter);Key(EKeys::A);
        Ok=Ok&&D.Generation==9&&D.Seconds==86400&&D.Copy.Pending==D.Copy.Ships[1].Id;
        Key(EKeys::Enter);
        Ok=Ok&&D.Generation==10&&D.Copy.Receipts.Num()==2&&D.Copy.Ships[1].Fuel==444000;
        break;
    case 4:
        Ok=D.Generation==9&&D.Copy.Ships[1].Fuel==540000&&D.Message.Contains(TEXT("Recovered"));
        Key(EKeys::Enter);Key(EKeys::Enter);
        Ok=Ok&&D.Generation==10&&D.Copy.Receipts.Num()==2&&D.Copy.Ships[1].Fuel==444000;
        break;
    case 5:{
        Ok=D.Generation==10&&D.Copy.Receipts.Num()==2&&D.Seconds==129600&&D.Copy.Ships[1].Fuel==444000;
        const FString Before=D.Record();
        Key(EKeys::H);Key(EKeys::Enter);
        Ok=Ok&&Before==D.Record();
        Key(EKeys::C);Key(EKeys::Tab);Key(EKeys::J);Key(EKeys::A);Key(EKeys::Enter);Key(EKeys::Enter);
        const int G=D.Generation;
        Key(EKeys::A);
        Ok=Ok&&D.Theatre&&D.Persistent&&D.Seconds==86400&&D.Generation==G&&D.Assignment.IsEmpty();
        Key(EKeys::C);Key(EKeys::J);
        Ok=Ok&&Before==D.Record();
        break;}
    default:Ok=false;
    }
    if(!Ok){
        UE_LOG(LogTemp,Error,TEXT("LW failed phase %d gen %d UTC+%d %s %s"),LedgerPhase,D.Generation,D.Seconds,*D.Journal,*D.Message);
        FPlatformMisc::RequestExitWithStatus(false,1);return;
    }
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Ledger%d.png"),LedgerPhase),false,false);
    ++Step;
}
