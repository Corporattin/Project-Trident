#include "WorldStudy.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

void AStudyPawn::LocalStep()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    auto Key=[&](FKey K,float Dt=0){ReadControls(Dt,K);};
    auto Shot=[](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(FString(TEXT("OrraView"))+Name+TEXT(".png")),false,false);};
    auto& Z=Theatre;
    bool Ok=true;
    if(Step>0&&Step<5&&FPlatformTime::Seconds()<ReadyAt)return;
    ReadyAt=FPlatformTime::Seconds()+.32;
    switch(Step){
    case 0:
        Key(EKeys::X);Key(EKeys::M);
        if(!Z.Open){Ok=false;break;}
        for(int I=0;I<Z.Data.Voyages.Num();++I){
            const auto& V=Z.Data.Voyages[I];
            if(V.Route==0&&V.Dock>27&&V.Dock<31){Z.Hour=V.Dock-.035;Z.Selected=I;break;}
        }
        Key(EKeys::Enter);
        Ok=Z.Local&&Island&&LocalHulls.Num()>0;
        break;
    case 1:Key(EKeys::SpaceBar);Key(EKeys::F12,1);Shot(TEXT("Sea"));break;
    case 2:Key(EKeys::Right,.78);Key(EKeys::E,.25);Shot(TEXT("Coast"));break;
    case 3:Key(EKeys::F8);Key(EKeys::P);Ok=PortView&&PortSites.Num();Shot(TEXT("Port"));break;
    case 4:{
        double Hour=Z.Hour;int Id=Z.Selected;
        Key(EKeys::Enter);
        Ok=!Z.Local&&Z.Hour==Hour&&Z.Selected==Id&&!Island->IsVisible();
        Key(EKeys::Enter);Key(EKeys::Tab);Key(EKeys::X);
        Ok=Ok&&!Z.Local&&!Command.Open&&!Sim->Running&&Sim->Seconds==0;
        break;
    }
    default:
        UE_LOG(LogTemp,Display,TEXT("ORRA local passed"));
        FPlatformMisc::RequestExit(false);return;
    }
    if(!Ok||!Problem.IsEmpty()){
        UE_LOG(LogTemp,Error,TEXT("ORRA local failure %d %s"),Step,*Problem);
        FPlatformMisc::RequestExitWithStatus(false,1);return;
    }
    ++Step;
}
