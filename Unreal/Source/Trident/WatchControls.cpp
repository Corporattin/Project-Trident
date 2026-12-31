#include "WorldStudy.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

bool AStudyPawn::LoadDrones()
{
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectContentDir()/TEXT("Drones.csv"))))return false;
    TSet<FString> Names;
    for(const auto& Row:Lines){
        TArray<FString> V;
        if(Row.ParseIntoArray(V,TEXT(","))!=12||Names.Contains(V[1]))return false;
        auto& D=Drones.AddDefaulted_GetRef();
        D.Family=V[0];D.Name=V[1];D.Shape=V[2];D.Job=V[3];D.Handling=V[4];D.Energy=V[5];D.Sensor=V[6];
        if(!LexTryParseString(D.Length,*V[7])||!LexTryParseString(D.Width,*V[8])||!LexTryParseString(D.Hours,*V[9])||
           !LexTryParseString(D.Knots,*V[10])||!LexTryParseString(D.Slots,*V[11])||
           FMath::Min(D.Length,D.Width)<=0||D.Hours<=0||D.Knots<=0||D.Slots<=0)return false;
        Names.Add(D.Name);
    }
    return Drones.Num()==24;
}

void AStudyPawn::ClickWatch(double X,double Y)
{
    for(int I=Buttons.Num()-1;I>=0;I--){
        const auto& B=Buttons[I];
        if(X>=B.Min.X&&Y>=B.Min.Y&&X<B.Max.X&&Y<B.Max.Y){Dispatch(B.Code);return;}
    }
}
void AStudyPawn::Dispatch(int Code)
{
    if(Code>=1&&Code<=4){Desk=Code-1;Page=0;Probe=Desk==3;}
    if(Code==5){Sim->Running=!Sim->Running;Notice=Sim->Running?TEXT("Voyage underway"):TEXT("Space to continue");}
    if(Code==6)Sim->Rate=(Sim->Rate+1)%6;
    if(Code==7)Follow=!Follow;
    if(Code==8)Watch.Antenna=!Watch.Antenna;
    if(Code==9)Watch.Interference=!Watch.Interference;
    if(Code==10)Watch.Receiver=!Watch.Receiver;
    if(Code==11)Watch.Lookout=!Watch.Lookout;
    if(Code==12)Watch.AIS=!Watch.AIS;
    if(Code==13&&Watch.Reports.Num()){
        int I=Watch.Reports.IndexOfByPredicate([&](const auto& R){return Watch.Selected==R.Number;});
        Watch.Selected=Watch.Reports[(I+1)%Watch.Reports.Num()].Number;
    }
    if(Code==14){Centered=true;Follow=false;Eye.Z=34000;}
    if(Code==15)Desk=Desk==2?0:2;
    if(Code==16||Code==17){
        if(Desk==2)Drone=(Drone+(Code==16?1:23))%24;
        else Page=FMath::Max(0,Page+(Code==16?1:-1));
    }
    if(Code==18)Turntable=fmod(Turntable+35,360.);
    if(Code==19){Sim->Nav.Manual=!Sim->Nav.Manual;Sim->Nav.Order=Sim->Nav.Heading;LastForecast=-1;Preview=0;}
    if(Code==20)Sim->Speed=FMath::Max(1,Sim->Speed-1);
    if(Code==21)Sim->Speed=FMath::Min(24,Sim->Speed+1);
    if(Code>=100&&Code<124)Drone=Code-100;
    if(Code>=1000){Watch.Selected=Code-1000;Desk=0;}
    if(Code>=8&&Code<=12){
        Watch.Log(Sim->Seconds,Code==8?(Watch.Antenna?TEXT("Antenna raised"):TEXT("Antenna down")):
            Code==9?(Watch.Interference?TEXT("Interference high"):TEXT("Interference clear")):
            Code==10?(Watch.Receiver?TEXT("Receiver on"):TEXT("Receiver off")):
            Code==11?(Watch.Lookout?TEXT("Lookout posted"):TEXT("Lookout off")):
            Watch.AIS?TEXT("AIS on"):TEXT("AIS off"));
    }
}

void AStudyPawn::WatchStep()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    const double Now=FPlatformTime::Seconds();
    if(!ReadyAt)ReadyAt=Now;
    if(Now-ReadyAt<.7)return;
    ReadyAt=0;
    auto Key=[this](FKey K){ReadControls(0,K);};
    auto Count=[&](EReport Channel){return Watch.Reports.FilterByPredicate([&](const auto& R){return R.Source==Channel;}).Num();};
    if(FParse::Param(FCommandLine::Get(),TEXT("WatchResume"))){
        if(!Step){
            Key(EKeys::F9);
            if(Sim->Seconds!=210||Sim->Running||!Count(EReport::Intercept)||Watch.LastScan!=210){Problem=TEXT("Watch restore failed");return;}
            ++Step;return;
        }
        Sim->Rate=5;Sim->Running=true;
        auto Baseline=*Sim;
        Baseline.Advance(20,Track.Last().Z);
        Advance(20);
        if(Sim->Seconds!=Baseline.Seconds||Sim->Units!=Baseline.Units||DistanceM()<Track.Last().Z||Sim->Running){Problem=TEXT("Watch passage failed");return;}
        UE_LOG(LogTemp,Display,TEXT("Watch passed arrival and restart %d"),Sim->Seconds);
        FPlatformMisc::RequestExit(false);return;
    }
    if(Step==0){
        if(!FWatch::Verify()||Truth||ShowTraffic){Problem=TEXT("Watch geometry failed");return;}
        Key(EKeys::M);
        // Isolate one scripted feeder at the regional front's rain maximum.
        FCivilTraffic Fixture;
        Fixture.Trips.Add(Fleet.Trips[Fleet.ById[400001]]);
        const FVector2D Target(-77.57,13.17);
        Fixture.Active.Add({0,Target,0,12});
        Fixture.Cells.FindOrAdd(FMath::FloorToInt(Target.X*5)+10000*FMath::FloorToInt(Target.Y*5)).Add(0);
        const auto StartFix=Sim->Nav.Fix;
        for(int Wet=0;Wet<2;Wet++){
            SelectWeather(Wet?Trident::Front:Trident::Crosswind,16*3600);
            Sim->Nav.Fix={-77.6,13.17};
            const double Rain=Sim->At(Sim->Nav.Fix,0).Rain.value_or(0);
            Watch={};Watch.Scan(*Sim,Fixture);
            Sim->Nav.Fix=StartFix;
            UE_LOG(LogTemp,Display,TEXT("Watch offshore %.1f mm/h %d visual %d passive"),Rain,Count(EReport::Sight),Count(EReport::Intercept));
            if((Wet&&Rain<20)||Count(EReport::Sight)!=1-Wet||Count(EReport::Intercept)!=1){Problem=TEXT("Rain comparison failed");return;}
        }
        Key(EKeys::C);Watch={};Watch.Scan(*Sim,Fleet);
        UE_LOG(LogTemp,Display,TEXT("Watch clear %d visual %d passive"),Count(EReport::Sight),Count(EReport::Intercept));
        if(!Count(EReport::Sight)||!Count(EReport::Intercept)){Problem=TEXT("Clear reports missing");return;}
        const auto Clear=Watch;
        const auto SavedEye=Eye;
        const int SavedBudget=MeshBudget;
        const bool WasFollowing=Follow;
        Follow=true;SyncFleet();
        Eye+=FVector(10000,20000,80000);MeshBudget=0;SyncFleet();
        Watch={};Watch.Scan(*Sim,Fleet);
        if(Models.Num()||Watch.Encode()!=Clear.Encode()){Problem=TEXT("Render state changed observations");return;}
        Eye=SavedEye;MeshBudget=SavedBudget;Follow=WasFollowing;SyncFleet();
        for(const auto& R:Clear.Reports)if(R.Source==EReport::Intercept&&(R.RangeM>=0||R.Description!=TEXT("Navigation pulses"))){Problem=TEXT("Intercept leaked identity");return;}
        Watch={};Watch.Receiver=false;Watch.Scan(*Sim,Fleet);
        if(Count(EReport::Intercept)){Problem=TEXT("Disabled receiver reported");return;}
        Watch={};Watch.Antenna=false;Watch.Scan(*Sim,Fleet);
        if(Count(EReport::Intercept)){Problem=TEXT("Antenna test failed");return;}
        Watch={};Watch.AIS=true;Watch.Scan(*Sim,Fleet);
        FWatch Copy;
        if(!Copy.Decode(Watch.Encode())||Copy.Encode()!=Watch.Encode()){Problem=TEXT("Report archive failed");return;}
        if(!Count(EReport::Beacon)){Problem=TEXT("Cooperative report absent");return;}
        Watch={};Watch.Interference=true;Watch.Scan(*Sim,Fleet);
        const auto* Jam=Watch.Reports.FindByPredicate([](const auto& R){return R.Source==EReport::Intercept;});
        if(!Jam||Jam->Error<10){Problem=TEXT("Interference failed");return;}
        Watch=Clear;
    }
    if(Step==1){
        Key(EKeys::F); Watch={}; Watch.Scan(*Sim,Fleet);
        UE_LOG(LogTemp,Display,TEXT("Watch fog %d visual %d passive"),Count(EReport::Sight),Count(EReport::Intercept));
        if(Count(EReport::Sight)||!Count(EReport::Intercept)){Problem=TEXT("Fog channel separation failed");return;}
        auto* Pulse=Watch.Reports.FindByPredicate([](const auto& R){return R.Key==400001&&R.Source==EReport::Intercept;});
        if(!Pulse){Problem=TEXT("Scripted signal missing");return;}
        Watch.Selected=Pulse->Number;
    }
    if(Step==2){
        Sim->Running=true;Advance(210);Sim->Running=false;
        auto* R=Watch.Reports.FindByPredicate([](const auto& Row){return Row.Key==400001&&Row.Source==EReport::Intercept;});
        if(!R||R->Time!=105||!R->Stale(210)||R->Spread(210)<=R->Error||Models.Num()){Problem=TEXT("Silence and aging failed");return;}
        Key(EKeys::F5);
        if(Notice!=TEXT("Checkpoint saved")){Problem=TEXT("Watch checkpoint failed");return;}
        Key(EKeys::F2);
    }
    if(Step==3){
        Sim->Running=true;Advance(210);Sim->Running=false;
        if(Watch.Reports.ContainsByPredicate([](const auto& R){return R.Key==400001&&R.Source==EReport::Intercept;})){Problem=TEXT("Report expiry failed");return;}
        Key(EKeys::F3);
    }
    if(Step==4){
        const auto* Hit=Buttons.FindByPredicate([](const auto& B){return B.Code==108;});
        if(!Hit){Problem=TEXT("Catalog hit target absent");return;}
        const auto Middle=(Hit->Min+Hit->Max)*.5;
        ClickWatch(Middle.X,Middle.Y);
        if(Drone!=8){Problem=TEXT("Catalog selection failed");return;}
        Dispatch(110);
    }
    if(Step==5)Dispatch(117);
    if(Step==6){Key(EKeys::F10);if(!Truth){Problem=TEXT("Truth switch failed");return;}}
    if(Step==7){Key(EKeys::F10);Key(EKeys::C);Key(EKeys::V);}
    if(Step==8){Key(EKeys::V);Key(EKeys::F4);}
    if(Step==9){Key(EKeys::F1);Key(EKeys::M);Key(EKeys::Three);}
    if(Step==10){
        Key(EKeys::F1);Key(EKeys::R);
        if(Truth||Watch.Receiver){Problem=TEXT("Bridge controls failed");return;}
        UE_LOG(LogTemp,Display,TEXT("Watch passed reports and controls"));FPlatformMisc::RequestExit(false);return;
    }
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Watch%d.png"),Step++),false,false);
}
