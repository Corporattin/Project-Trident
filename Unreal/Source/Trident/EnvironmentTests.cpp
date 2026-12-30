#include "WorldStudy.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

bool AStudyPawn::CheckEnvironment()
{
    using namespace Trident;
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectContentDir()/TEXT("WeatherReference.csv")))||
        Lines.Num()!=958)return false;
    const GeoPoint A{-76.85,17.78},B{-79.9,9.55};
    const auto& Provider=Sim->Weather;
    double Worst=0;
    for(int I=0;I<Lines.Num();I++){
        const bool Station=I<479;
        const auto Reading=Provider.Query(A,Epoch+(I%479)*(Station?1800:180),Station?Buoy:Squall);
        const auto& R=Reading.Values;
        if(!Reading.Valid()||!Reading.Wind||Reading.Current||Reading.Visibility||Reading.WindHeight)return false;
        if(!Station&&FMath::Abs(hypot(Reading.WindSeaHs,Reading.SwellHs)-R.Hs)>1.e-8)return false;
        TArray<FString> Values;
        if(Lines[I].ParseIntoArray(Values,TEXT(","),false)!=5)return false;
        const double Actual[]={R.WindFrom,R.Wind,R.Hs,R.Period,R.WaveFrom};
        for(int J=0;J<5;J++){
            double ReferenceValue;
            if(!LexTryParseString(ReferenceValue,*Values[J]))return false;
            double Error=FMath::Abs(Actual[J]-ReferenceValue);
            if(J==0||J==4)Error=FMath::Min(Error,FMath::Abs(Error-360));
            if(!FMath::IsFinite(Error)||Error>.001){
                UE_LOG(LogTemp,Error,TEXT("Replay row %d field %d actual %.8f expected %.8f"),I,J,Actual[J],ReferenceValue);
                return false;
            }
            Worst=FMath::Max(Worst,Error);
        }
    }
    const auto Wrapped=ReplayProvider::Blend({359,1,1,1,1},{1,1,3,1,359},.5);
    if(Wrapped.WindFrom!=0||Wrapped.WaveFrom!=0||FMath::Abs(Wrapped.Hs-sqrt(5.))>1.e-8)return false;
    const auto Here=Provider.Query(A,Epoch,SpatialFixture),There=Provider.Query(B,Epoch,SpatialFixture);
    if(!Here.Current||!There.Current||Here.Current->East==There.Current->East)return false;
    ReplayProvider Empty;
    if(Empty.Query(A,Epoch,Buoy).Valid()||Empty.Install({})||
       Provider.Query(A,Epoch-1,Buoy).Valid()||Provider.Query(A,Epoch+239*3600+1,Buoy).Valid()||
       Provider.Query(A,Epoch+239*360+1,Squall).Valid()||
       Provider.Query(A,Epoch+240*360,Squall,Revision,true).Source!=Quality::Tail||
       Provider.Query(A,Epoch,Buoy,Revision+1).Valid()||Provider.Query({0,91},Epoch,Buoy).Valid())return false;
    int64 Baseline=0;
    for(int RateIndex : {0,2,5}){
        auto Run=*Sim;
        Run.SeaMode=Squall; Run.Rate=RateIndex; Run.Running=true;
        for(int J=0;J<86400/Rates[RateIndex];J++)Run.Advance(1,Track.Last().Z);
        UE_LOG(LogTemp,Display,TEXT("U3 %dx 24-hour replay %d seconds %lld units"),Rates[RateIndex],Run.Seconds,Run.Units);
        if(!Baseline)Baseline=Run.Units;
        if(Run.Units!=Baseline||Run.Seconds!=86400||Run.At(A,Run.Seconds).Source!=Quality::Tail)return false;
    }
    auto End=*Sim;
    End.SeaMode=Buoy; End.Offset=239*3600-1; End.Running=true;
    if(End.Advance(20,Track.Last().Z)!=Simulation::Stop::Coverage||End.Running||End.Seconds!=1)return false;
    UE_LOG(LogTemp,Display,TEXT("U3 atlas 958 samples / 4790 fields max error %.10f | coverage, wrap, spatial, rates passed"),Worst);
    return true;
}

void AStudyPawn::WeatherStep()
{
    const double Now=FPlatformTime::Seconds();
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(!ReadyAt)ReadyAt=Now;
    if(Now-ReadyAt<1.2)return;
    ReadyAt=0;
    auto Key=[this](FKey K){ReadControls(0,K);};
    auto Shot=[](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString(Name),false,false);
    };
    const bool Restart=FParse::Param(FCommandLine::Get(),TEXT("WeatherResume"));
    if(!Restart){
        switch(Step++){
        case 0:
            if(!CheckEnvironment()){Problem=TEXT("Weather reference check failed");return;}
            Key(EKeys::B);
            if(!Probe||ProbeSample().Values.Hs!=4.76){Problem=TEXT("Buoy control failed");return;}
            UE_LOG(LogTemp,Display,TEXT("U3 chart UTC %.0f Hs %.2f"),ProbeSample().ValidUtc,ProbeSample().Values.Hs);
            Shot(TEXT("WeatherBuoy.png"));return;
        case 1:
            Key(EKeys::V);
            if(!Follow||ProbeSample().Values.Hs!=4.76){Problem=TEXT("Follow sample mismatch");return;}
            UE_LOG(LogTemp,Display,TEXT("U3 ship UTC %.0f Hs %.2f"),ProbeSample().ValidUtc,ProbeSample().Values.Hs);
            Shot(TEXT("WeatherShip.png"));return;
        case 2:
            Key(EKeys::G); Key(EKeys::K);
            if(Sim->Seconds!=0||Sim->Units!=0||ProbeSample().Values.Wind!=22){Problem=TEXT("Peak seek failed");return;}
            Shot(TEXT("WeatherPeak.png"));return;
        case 3:
            Key(EKeys::Tab); Key(EKeys::Tab); Key(EKeys::SpaceBar);
            Advance(60.+.5/60); Key(EKeys::SpaceBar); Advance(100);
            Key(EKeys::F5);
            if(Sim->Seconds!=3600||Notice!=TEXT("Checkpoint saved")){Problem=TEXT("Squall save failed");return;}
            Shot(TEXT("WeatherSave.png"));return;
        default:
            UE_LOG(LogTemp,Display,TEXT("U3 weather passed | saved %lld"),Sim->Units);
            FPlatformMisc::RequestExit(false);return;
        }
    }
    switch(Step++){
    case 0:{
        Key(EKeys::F9); Key(EKeys::V);
        auto Expected=*Sim;
        Expected.Seconds=0; Expected.Units=0; Expected.Rate=0; Expected.Running=true;
        Expected.Advance(3600,Track.Last().Z);
        if(Sim->Running||!Probe||Sim->Fraction!=.5||Sim->Seconds!=3600||Sim->Units!=Expected.Units||
            Sim->Rate!=2||Sim->SeaMode!=Trident::Squall||Sim->Offset!=94*360){
            Problem=TEXT("Weather restart mismatch");return;
        }
        Shot(TEXT("WeatherResume.png"));return;
    }
    case 1:{
        Key(EKeys::SpaceBar); Advance(60.-.5/60); Key(EKeys::SpaceBar);
        const auto R=ProbeSample().Values;
        if(FMath::Abs(R.Wind-17.48554)>.001||FMath::Abs(R.Hs-6.50631)>.001){
            Problem=TEXT("Wind and sea lag failed");return;
        }
        Shot(TEXT("WeatherLag.png"));return;
    }
    default:{
        const auto Distance=Sim->Units;
        Key(EKeys::Left); Key(EKeys::Right); Key(EKeys::P);
        if(Probe||Sim->Units!=Distance||Sim->Seconds+Sim->Offset!=114*360){Problem=TEXT("Probe controls failed");return;}
        const FString Bad=FPaths::ProjectSavedDir()/TEXT("Weather.bad");
        const FString Body=TEXT("KCP4 100 1800000 18 0 5 0 99 78192 1705709400 0");
        FFileHelper::SaveStringToFile(Body+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Body)),*Bad);
        if(Restore(Bad)||Sim->Units!=Distance){Problem=TEXT("Weather version guard failed");return;}
        UE_LOG(LogTemp,Display,TEXT("U3 weather passed | resumed, lag and revision guard"));
        FPlatformMisc::RequestExit(false);return;
    }}
}
