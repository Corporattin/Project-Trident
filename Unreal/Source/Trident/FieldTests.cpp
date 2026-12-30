#include "WorldStudy.h"
#include "UnrealClient.h"

void AStudyPawn::FieldStep()
{
    using namespace Trident;
    auto Key=[this](FKey K){ReadControls(0,K);};
    const bool Clip=FParse::Param(FCommandLine::Get(),TEXT("FieldClip"));
    const bool Restart=FParse::Param(FCommandLine::Get(),TEXT("FieldResume"));
    const double Now=FPlatformTime::Seconds();
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(!ReadyAt)ReadyAt=Now;
    if(Now-ReadyAt<(Clip?2.:1.))return;
    if(Clip){
        if(Step>=720){UE_LOG(LogTemp,Display,TEXT("Regional recording passed")); FPlatformMisc::RequestExit(false);return;}
        const int Scene=Step/120;
        const double T=(Step%120)/120.;
        if(Step%120==0){
            Index=0;
            Sim->Seconds=0;Sim->Units=0;Sim->Fraction=0;
            Key(EKeys::M);
            Sim->Running=true;
            Sim->Rate=5;
            Advance(6.);
            Sim->Rate=0;
            if(Scene<3){
                Eye=FVector(-77.6,13.2,640000);
                Follow=false;
                Overlay=Scene==0?0:Scene==1?1:2;
            }else{
                Follow=true;
                if(Scene==3)SelectWeather(Front,15*3600);
                if(Scene==4)Key(EKeys::F);
                if(Scene==5)Key(EKeys::J);
                Sim->Running=true;
            }
        }
        if(Scene<3){Sim->Rate=5;Advance(1./24);}
        else{
            Orbit=Scene==3?122+22*T:Scene==4?58+25*T:154-30*T;
            Range=Scene==4?245:350;
            Elevation=Scene==3?16:7;
            Advance(1./24);
        }
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Regional%03d.png"),++Step),false,false);
        return;
    }
    ReadyAt=0;
    if(Restart){
        if(Step++==0){
            Key(EKeys::F9);
            if(Sim->SeaMode!=Front||Sim->Seconds!=57600||Sim->Running||!Probe){Problem=TEXT("Regional restart failed");return;}
            Key(EKeys::V);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("RegionalResume.png"),false,false);
            return;
        }
        Sim->Rate=5; Sim->Running=true;
        Advance(12);
        if(Sim->Running||DistanceM()<Track.Last().Z){Problem=TEXT("Regional arrival failed");return;}
        UE_LOG(LogTemp,Display,TEXT("Regional test passed arrival %d"),Sim->Seconds);
        FPlatformMisc::RequestExit(false);return;
    }
    if(Step==0){
        const auto& Provider=Sim->Weather;
        auto Read=[&](double X,double Y,double H,int Mode=Front){return Provider.Query({X,Y},Epoch+H*3600,Mode);};
        const auto Peak=Read(-77.6,13.17,16),Early=Read(-77.6,13.17,10);
        const auto Bank=Read(-77.6,13.17,16,Fog),Dry=Read(-77.6,13.17,16,DrySwell);
        if(!Peak.Valid()||!Early.Valid()||!Bank.Valid()||!Dry.Valid()||
            *Peak.Rain<=*Early.Rain||*Peak.Visibility>=*Early.Visibility||
            *Bank.Visibility>500||Dry.Values.Hs<4||*Dry.Rain!=0||*Dry.Visibility<30000||
            Read(-77.3,18.1,16).Valid()||Read(-88,13,16).Valid()||Read(-77,13,721).Valid()){
            Problem=TEXT("Regional boundary or weather cases failed");return;
        }
        double Largest=0;
        for(int I=0;I<240;I++){
            const double X=-80.+I*.02,Y=12.6;
            const auto A=Read(X,Y,16.-1.e-7),B=Read(X+1.e-7,Y,16.+1.e-7);
            if(!A.Valid()||!B.Valid()||!A.Current||!B.Visibility||*A.Gust<A.Values.Wind||
               fabs(A.Current->East-A.Background.East-A.Drift.East)>1.e-9){Problem=TEXT("Invalid field");return;}
            Largest=FMath::Max(Largest,fabs(A.Values.Wind-B.Values.Wind));
        }
        if(Largest>.001||Read(-77.6,13.17,16).Values.Hs!=Peak.Values.Hs){Problem=TEXT("Seam or cache failure");return;}
        UE_LOG(LogTemp,Display,TEXT("Field peak rain %.2f visibility %.1f fog %.1f dry %.1f seam %.8f"),*Peak.Rain,*Peak.Visibility,*Bank.Visibility,*Dry.Visibility,Largest);
        Key(EKeys::M);
        int64 Baseline=0;
        for(int I:{0,2,5}){
            auto Run=*Sim;
            Run.Rate=I;Run.Running=true;
            for(int J=0;J<57600/Rates[I];J++)Run.Advance(1,Track.Last().Z);
            if(I==0)Baseline=Run.Units;
            if(Run.Seconds!=57600||Run.Units!=Baseline){Problem=TEXT("Regional rates failed");return;}
        }
        Sim->Rate=5; Key(EKeys::SpaceBar); Advance(8); Key(EKeys::SpaceBar);
        Key(EKeys::F5);
        if(Notice!=TEXT("Checkpoint saved")||Sim->Units!=Baseline){Problem=TEXT("Regional save failed");return;}
    }
    if(Step>0&&Step<4)Key(EKeys::L);
    if(Step==4)Key(EKeys::V);
    if(Step==5)Key(EKeys::F);
    if(Step==6)Key(EKeys::J);
    if(Step==7)Key(EKeys::C);
    if(Step==8){UE_LOG(LogTemp,Display,TEXT("Regional test passed samples and save"));FPlatformMisc::RequestExit(false);return;}
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Field%d.png"),Step++),false,false);
}
